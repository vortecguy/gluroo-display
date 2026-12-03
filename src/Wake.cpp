// Wake word detection with a microWakeWord streaming model (tools/wake) on TensorFlow Lite Micro.
// Audio: 16 kHz from the ES8311 ADC -> the TFLite micro frontend (40 mel channels, 30 ms window, 10 ms step; the
// same settings microWakeWord trains with) -> int8 features -> the model, 3 feature frames per inference.
#include "Wake.h"

#include <Arduino.h>

#include <tensorflow/lite/micro/micro_allocator.h>
#include <tensorflow/lite/micro/micro_interpreter.h>
#include <tensorflow/lite/micro/micro_mutable_op_resolver.h>
#include <tensorflow/lite/micro/micro_resource_variable.h>
#include <tensorflow/lite/experimental/microfrontend/lib/frontend.h>
#include <tensorflow/lite/experimental/microfrontend/lib/frontend_util.h>

#include "Audio.h"

extern const uint8_t wake_model_start[] asm("_binary_src_voice_hey_gluroo_tflite_start");

namespace wake {
namespace {

constexpr int FEATURES = 40;          // mel channels
constexpr int STRIDE = 3;             // feature frames per inference (the model's input)
constexpr int STEP_SAMPLES = 160;     // 10 ms
constexpr size_t ARENA = 32 * 1024;     // the model uses about 21 KB
constexpr size_t VAR_ARENA = 2 * 1024;
constexpr int WINDOW = 5;             // inferences averaged before deciding
constexpr uint8_t CUTOFF = 133;       // average probability (0-255) that counts as the wake word: 0.52, about 10% missed
                                      // and 0.19 false accepts an hour in training's tests (tools/wake)
constexpr uint32_t QUIET_AFTER_MS = 2000;   // after a detection
constexpr uint32_t QUIET_SPEECH_MS = 600;   // after the display stops talking (its own voice in the room)
constexpr int WARMUP = 100;           // inferences ignored after a reset while the model's state fills

FrontendState frontend;
tflite::MicroInterpreter* interp = nullptr;
tflite::MicroResourceVariables* vars = nullptr;
TfLiteTensor* input = nullptr;
TfLiteTensor* output = nullptr;
float inScale = 1;
int inZero = 0;

volatile bool on = false;
volatile bool flag = false;
volatile uint32_t heardMs = 0;
TaskHandle_t task = nullptr;

void resetState() {
    FrontendReset(&frontend);
    if (vars) vars->ResetAll();
}

int8_t quantise(uint16_t v) {
    // Training divides the frontend's output by 25.6 (pymicro-features); the model's input tensor has its own
    // int8 scale and zero point.
    const float real = v / 25.6f;
    int q = (int)lroundf(real / inScale) + inZero;
    return (int8_t)(q < -128 ? -128 : q > 127 ? 127 : q);
}

void listen(void*) {
    static int16_t stereo[STEP_SAMPLES * 2];
    static int16_t mono[STEP_SAMPLES];
    uint8_t recent[WINDOW] = {0};
    int frames = 0, inferences = 0, slot = 0;
    uint32_t quietUntil = 0;
    bool wasOn = false;
    for (;;) {
        if (!on) {
            wasOn = false;
            vTaskDelay(pdMS_TO_TICKS(200));
            continue;
        }
        const size_t got = audio::readMic(stereo, STEP_SAMPLES, 100);
        if (got != STEP_SAMPLES) continue;
        if (!wasOn || audio::speaking()) {
            if (audio::speaking()) quietUntil = millis() + QUIET_SPEECH_MS;
            if (!wasOn || frames || inferences) {
                resetState();
                frames = inferences = 0;
                memset(recent, 0, sizeof recent);
            }
            wasOn = true;
            continue;
        }
        for (int i = 0; i < STEP_SAMPLES; i++) mono[i] = stereo[2 * i];
        size_t used = 0;
        const FrontendOutput out = FrontendProcessSamples(&frontend, mono, STEP_SAMPLES, &used);
        if (out.size != FEATURES) continue;
        int8_t* dst = input->data.int8 + frames * FEATURES;
        for (int i = 0; i < FEATURES; i++) dst[i] = quantise(out.values[i]);
        if (++frames < STRIDE) continue;
        frames = 0;
        if (interp->Invoke() != kTfLiteOk) continue;
        recent[slot] = output->data.uint8[0];
        slot = (slot + 1) % WINDOW;
        if (++inferences < WARMUP || (int32_t)(millis() - quietUntil) < 0) continue;
        int sum = 0;
        for (uint8_t p : recent) sum += p;
        static uint32_t lastNearMs = 0;
        if (sum / WINDOW >= 80 && sum / WINDOW < CUTOFF && millis() - lastNearMs > 1000) {
            lastNearMs = millis();
            Serial.printf("[wake] close (average %d of %d needed)\n", sum / WINDOW, CUTOFF);
        }
        if (sum / WINDOW >= CUTOFF) {
            heardMs = millis();
            flag = true;
            quietUntil = millis() + QUIET_AFTER_MS;
            memset(recent, 0, sizeof recent);
            Serial.printf("[wake] heard (average %d)\n", sum / WINDOW);
        }
    }
}

}  // namespace

bool begin() {
    FrontendConfig cfg;
    cfg.window.size_ms = 30;
    cfg.window.step_size_ms = 10;
    cfg.filterbank.num_channels = FEATURES;
    cfg.filterbank.lower_band_limit = 125.0f;
    cfg.filterbank.upper_band_limit = 7500.0f;
    cfg.noise_reduction.smoothing_bits = 10;
    cfg.noise_reduction.even_smoothing = 0.025f;
    cfg.noise_reduction.odd_smoothing = 0.06f;
    cfg.noise_reduction.min_signal_remaining = 0.05f;
    cfg.pcan_gain_control.enable_pcan = 1;
    cfg.pcan_gain_control.strength = 0.95f;
    cfg.pcan_gain_control.offset = 80.0f;
    cfg.pcan_gain_control.gain_bits = 21;
    cfg.log_scale.enable_log = 1;
    cfg.log_scale.scale_shift = 6;
    if (!FrontendPopulateState(&cfg, &frontend, 16000)) return false;

    const tflite::Model* model = tflite::GetModel(wake_model_start);
    if (model->version() != TFLITE_SCHEMA_VERSION) return false;
    static tflite::MicroMutableOpResolver<20> ops;
    ops.AddCallOnce();
    ops.AddVarHandle();
    ops.AddReadVariable();
    ops.AddAssignVariable();
    ops.AddReshape();
    ops.AddStridedSlice();
    ops.AddConcatenation();
    ops.AddConv2D();
    ops.AddDepthwiseConv2D();
    ops.AddMul();
    ops.AddAdd();
    ops.AddMean();
    ops.AddFullyConnected();
    ops.AddLogistic();
    ops.AddQuantize();
    ops.AddAveragePool2D();
    ops.AddMaxPool2D();
    ops.AddPad();
    ops.AddPack();
    ops.AddSplitV();
    // Internal RAM keeps inference fast; the arenas are small.
    uint8_t* arena = (uint8_t*)heap_caps_malloc(ARENA, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    uint8_t* varArena = (uint8_t*)heap_caps_malloc(VAR_ARENA, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (!arena || !varArena) return false;
    tflite::MicroAllocator* varAlloc = tflite::MicroAllocator::Create(varArena, VAR_ARENA);
    vars = tflite::MicroResourceVariables::Create(varAlloc, 20);
    static tflite::MicroInterpreter interpreter(model, ops, arena, ARENA, vars);
    interp = &interpreter;
    if (interp->AllocateTensors() != kTfLiteOk) return false;
    input = interp->input(0);
    output = interp->output(0);
    if (input->type != kTfLiteInt8 || input->bytes != STRIDE * FEATURES || output->type != kTfLiteUInt8) return false;
    inScale = input->params.scale;
    inZero = input->params.zero_point;
    Serial.printf("[wake] model ok, arena %u bytes used\n", (unsigned)interp->arena_used_bytes());
    xTaskCreatePinnedToCore(listen, "wake", 8192, nullptr, 3, &task, 0);
    return true;
}

void setEnabled(bool v) { on = v && interp != nullptr; }
bool enabled() { return on; }

bool heard() {
    if (!flag) return false;
    flag = false;
    return true;
}

uint32_t lastHeardMs() { return heardMs; }

}  // namespace wake
