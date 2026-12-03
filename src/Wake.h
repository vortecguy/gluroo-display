// "Hey Gluroo": listens on the board's microphone for the wake word, entirely on the device. Nothing is recorded or
// sent anywhere; audio goes straight into the detector and is dropped. Off unless the microphone setting is on.
#pragma once

#include <stdint.h>

namespace wake {

bool begin();                // after audio::begin(); loads the model (does not start listening)
void setEnabled(bool on);    // the microphone setting
bool enabled();
bool heard();                // true once per detection
uint32_t lastHeardMs();      // millis() of the last detection, 0 = never

}  // namespace wake
