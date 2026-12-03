// The FNK0104N's ES8311 codec and speaker amplifier: plays the voice clips in a background task.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "Speech.h"

namespace audio {

bool begin();                    // after touch::begin() (shares its I2C bus)
void setVolume(uint8_t percent); // 0 = silent
bool say(const speech::Sentence& s);  // false when already speaking or the codec is missing
bool speaking();
void setMic(bool on);  // powers the ADC path up (0 dB) or mutes it
// Microphone: stereo 16-bit frames at 16 kHz from the codec's ADC. Returns the frames read.
size_t readMic(int16_t* stereo, size_t frames, uint32_t waitMs);

}  // namespace audio
