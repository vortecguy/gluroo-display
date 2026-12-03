# "Hey Gluroo" wake word

Trains the model in `src/voice/hey_gluroo.tflite` with [microWakeWord](https://github.com/kahrendt/microWakeWord).
Everything runs on one Linux machine with an NVIDIA GPU (built on a Tesla P100, Rocky Linux 9, Python 3.11),
in `/opt/gluroo-wake`:

1. `setup.sh`: a virtual environment with microWakeWord, TensorFlow, PyTorch and the
   [Piper sample generator](https://github.com/rhasspy/piper-sample-generator) with its LibriTTS-R voice model.
2. `get_data.py`: room impulse responses, AudioSet and Free Music Archive clips for background noise, and
   microWakeWord's ready-made negative spectrograms (about 26 GB).
3. `gen.sh`: 10,000 samples of the phrase from hundreds of synthetic speakers ("hey gloo roo" is the spelling
   Piper says most like "Gluroo"), and 400 each of near misses such as "hey guru", "hey google", "gloo roo".
4. `train_wake.py`: mixes the samples with noise and echo, makes spectrograms, trains, and writes the quantised
   streaming model to `trained/wakeword/tflite_stream_state_internal_quant/stream_state_internal_quant.tflite`.
   Copy it to `src/voice/hey_gluroo.tflite`.

The training audio comes from sources with mixed licences, so, like microWakeWord's own models, this one is for
non-commercial personal use.

The firmware (src/Wake.cpp) computes the same 40-channel spectrogram with TensorFlow's micro frontend and must use
the same settings as training: 30 ms window, 10 ms step, 125-7500 Hz, and the noise reduction, gain control and
log scale values listed there.
