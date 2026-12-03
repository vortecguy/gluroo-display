// The FNK0104N's ES8311 codec and speaker amplifier: plays the voice clips in a background task.
#pragma once

#include <stdint.h>

#include "Speech.h"

namespace audio {

bool begin();                    // after touch::begin() (shares its I2C bus)
void setVolume(uint8_t percent); // 0 = silent
bool say(const speech::Sentence& s);  // false when already speaking or the codec is missing
bool speaking();

}  // namespace audio
