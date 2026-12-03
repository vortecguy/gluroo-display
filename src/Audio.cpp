// ES8311 set-up follows Espressif's es8311 component (esp-bsp / esp-idf examples, Apache-2.0): reset, MCLK from
// its pin at 256 x 16 kHz, slave I2S with 16-bit words, DAC and output stage powered. The I2S side uses the
// legacy driver of the Arduino ESP32 core 2.x.
#include "Audio.h"

#include <Arduino.h>
#include <Wire.h>
#include <driver/i2s.h>

#include "Adpcm.h"

extern const uint8_t voice_bin_start[] asm("_binary_src_voice_voice_bin_start");

namespace audio {
namespace {

constexpr uint8_t CODEC = 0x18;
constexpr int PIN_MCLK = 17, PIN_BCLK = 18, PIN_WS = 21, PIN_DOUT = 15, PIN_DIN = 16;
constexpr int PIN_AMP = 1;  // speaker amplifier, low = on
constexpr i2s_port_t PORT = I2S_NUM_0;
constexpr uint32_t RATE = 16000;
constexpr int WORD_GAP_MS = 70, SENTENCE_GAP_MS = 380;

bool ready = false;
uint8_t volume = 70;
TaskHandle_t task = nullptr;
volatile bool busy = false;
volatile bool micOn = false;
speech::Sentence pending;

// DAC volume (register 0x32, 0.5 dB steps, 0xBF = 0 dB): 100% is 0 dB, each percent 0.3 dB less (1% = -30 dB).
uint8_t volumeReg(uint8_t percent) { return percent == 0 ? 0 : 0xBF - (100 - percent) * 60 / 100; }

bool write(uint8_t reg, uint8_t v) {
    Wire.beginTransmission(CODEC);
    Wire.write(reg);
    Wire.write(v);
    return Wire.endTransmission() == 0;
}

uint8_t read(uint8_t reg) {
    Wire.beginTransmission(CODEC);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0 || Wire.requestFrom(CODEC, (uint8_t)1) != 1) return 0;
    return Wire.read();
}

bool codecInit() {
    if (!write(0x00, 0x1F)) return false;  // reset
    delay(20);
    write(0x00, 0x00);
    write(0x00, 0x80);  // power on, slave mode
    write(0x01, 0x3F);  // all clocks on, MCLK from the MCLK pin
    // Clock dividers for MCLK 4.096 MHz, 16 kHz: pre_div 1, x1, adc/dac div 1, single speed, LRCK 256, BCLK /4.
    write(0x02, (read(0x02) & 0x07) | (0 << 5) | (0 << 3));
    write(0x03, 0x10);
    write(0x04, 0x10);
    write(0x05, 0x00);
    write(0x06, (read(0x06) & 0xC0) | 0x03);  // SCLK not inverted, BCLK divider 4
    write(0x07, read(0x07) & 0xC0);
    write(0x08, 0xFF);
    write(0x09, 0x0C);  // serial in: I2S, 16-bit
    write(0x0A, 0x0C);  // serial out: I2S, 16-bit
    write(0x0D, 0x01);  // analog power up
    write(0x0E, 0x02);  // PGA and ADC modulator on
    write(0x12, 0x00);  // DAC on
    write(0x13, 0x10);  // output to the headphone/amp driver
    write(0x1C, 0x6A);  // ADC: equaliser bypass, DC offset removed
    write(0x37, 0x08);  // DAC equaliser bypass
    write(0x14, 0x1A);  // analog microphone in, PGA on
    write(0x16, 0x07);  // microphone gain 42 dB
    write(0x17, 0x00);  // ADC muted until the microphone is turned on
    return true;
}

void writeSilence(int ms) {
    static int16_t zeros[256 * 2] = {0};
    int frames = RATE * ms / 1000;
    while (frames > 0) {
        const int n = frames > 256 ? 256 : frames;
        size_t done;
        i2s_write(PORT, zeros, n * 4, &done, portMAX_DELAY);
        frames -= n;
    }
}

void playClip(Clip c) {
    const uint8_t* bin = voice_bin_start;
    const uint16_t count = bin[4] | (bin[5] << 8);
    if ((int)c >= count) return;
    const uint8_t* entry = bin + 8 + 8 * (int)c;
    const uint32_t offset = entry[0] | (entry[1] << 8) | (entry[2] << 16) | ((uint32_t)entry[3] << 24);
    const uint32_t samples = entry[4] | (entry[5] << 8) | (entry[6] << 16) | ((uint32_t)entry[7] << 24);
    const uint8_t* data = bin + offset;
    adpcm::Decoder d;
    static int16_t buf[256 * 2];
    uint32_t i = 0;
    while (i < samples) {
        int n = 0;
        while (n < 256 && i < samples) {
            const uint8_t b = data[i / 2];
            const int16_t v = d.next((i & 1) ? (b >> 4) : (b & 0x0F));
            buf[2 * n] = buf[2 * n + 1] = v;
            n++;
            i++;
        }
        size_t done;
        i2s_write(PORT, buf, n * 4, &done, portMAX_DELAY);
    }
}

void player(void*) {
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        digitalWrite(PIN_AMP, LOW);
        writeSilence(60);  // let the amplifier wake before the first word
        for (size_t k = 0; k < pending.count; k++) {
            const Clip c = pending.clips[k];
            if (c == speech::PAUSE) {
                writeSilence(SENTENCE_GAP_MS - WORD_GAP_MS);
                continue;
            }
            playClip(c);
            writeSilence(WORD_GAP_MS);
        }
        writeSilence(150);  // flush the DMA buffers before the amplifier goes off
        digitalWrite(PIN_AMP, HIGH);
        i2s_zero_dma_buffer(PORT);
        busy = false;
    }
}

}  // namespace

bool begin() {
    pinMode(PIN_AMP, OUTPUT);
    digitalWrite(PIN_AMP, HIGH);
    if (memcmp(voice_bin_start, "GDV1", 4) != 0) return false;

    i2s_config_t cfg = {};
    cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_RX);
    cfg.sample_rate = RATE;
    cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
    cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
    cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
    cfg.intr_alloc_flags = 0;
    cfg.dma_buf_count = 6;
    cfg.dma_buf_len = 256;
    cfg.use_apll = false;
    cfg.tx_desc_auto_clear = true;
    cfg.mclk_multiple = I2S_MCLK_MULTIPLE_256;
    if (i2s_driver_install(PORT, &cfg, 0, nullptr) != ESP_OK) return false;
    i2s_pin_config_t pins = {};
    pins.mck_io_num = PIN_MCLK;
    pins.bck_io_num = PIN_BCLK;
    pins.ws_io_num = PIN_WS;
    pins.data_out_num = PIN_DOUT;
    pins.data_in_num = PIN_DIN;
    if (i2s_set_pin(PORT, &pins) != ESP_OK) return false;
    delay(10);  // MCLK running before the codec is set up

    if (!codecInit()) return false;
    write(0x32, volumeReg(volume));
    write(0x17, micOn ? 0xBF : 0x00);
    xTaskCreatePinnedToCore(player, "voice", 4096, nullptr, 2, &task, 0);
    ready = true;
    return true;
}

void setVolume(uint8_t percent) {
    volume = percent > 100 ? 100 : percent;
    if (ready) write(0x32, volumeReg(volume));
}

bool say(const speech::Sentence& s) {
    if (!ready || busy || volume == 0) return false;
    pending = s;
    busy = true;
    xTaskNotifyGive(task);
    return true;
}

bool speaking() { return busy; }

void setMic(bool on) {
    micOn = on;
    if (ready) write(0x17, on ? 0xBF : 0x00);  // ADC volume 0 dB, or muted
}

size_t readMic(int16_t* stereo, size_t frames, uint32_t waitMs) {
    if (!ready || !micOn) return 0;
    size_t got = 0;
    i2s_read(PORT, stereo, frames * 4, &got, pdMS_TO_TICKS(waitMs));
    return got / 4;
}

}  // namespace audio
