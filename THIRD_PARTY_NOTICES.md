# Third-party notices

Gluroo Display's own code is MIT licensed (see [LICENSE](LICENSE)). The firmware also contains the open-source components below, compiled in from their original sources. Each full license text is in the [LICENSES](LICENSES) folder.

## Libraries

| Component | Version | Copyright | License | Full text |
|---|---|---|---|---|
| [Adafruit GFX Library](https://github.com/adafruit/Adafruit-GFX-Library) | 1.13.0 | © 2012 Adafruit Industries | BSD | [Adafruit-GFX.txt](LICENSES/Adafruit-GFX.txt) |
| [Adafruit BusIO](https://github.com/adafruit/Adafruit_BusIO) (needed by Adafruit GFX) | 1.17.4 | © 2017 Adafruit Industries | MIT | [Adafruit-BusIO.txt](LICENSES/Adafruit-BusIO.txt) |
| [U8g2 for Adafruit GFX](https://github.com/olikraus/U8g2_for_Adafruit_GFX) | 1.8.0 | © 2018 olikraus | BSD 2-Clause | [U8g2-for-Adafruit-GFX-and-X11-fonts.txt](LICENSES/U8g2-for-Adafruit-GFX-and-X11-fonts.txt) |
| [ArduinoJson](https://arduinojson.org/) | 7.4.3 | © 2014-2026 Benoit Blanchon | MIT | [ArduinoJson.txt](LICENSES/ArduinoJson.txt) |
| [WiFiManager](https://github.com/tzapu/WiFiManager) | 2.0.17 | © 2015 tzapu | MIT | [WiFiManager.txt](LICENSES/WiFiManager.txt) |

## Voice

The spoken clips in `src/voice/voice.bin` were synthesised with [OmniVoice](https://huggingface.co/k2-fsa/OmniVoice) (k2-fsa) through [VoiceStudio](https://github.com/debpalash/VoiceStudio), as a designed voice (no real person's voice was cloned). OmniVoice's code is Apache 2.0, but its trained model is licensed **CC BY-NC 4.0** because of its training data. The clips are therefore offered for **non-commercial use only**, like the rest of this project. Generating them again with another synthesiser (`tools/voice/make_voice.py`) removes that restriction. The clips were checked with [faster-whisper](https://github.com/SYSTRAN/faster-whisper) (MIT) and OpenAI's Whisper small.en model (MIT); neither is part of the firmware.

## Fonts (through U8g2)

| Font | Used for | Copyright | License | Full text |
|---|---|---|---|---|
| X11 Helvetica (helvR, helvB) | Labels, values and messages | © 1984-1989, 1994 Adobe Systems Inc.; © 1988, 1994 Digital Equipment Corp. | X11 font permission notice | [U8g2-for-Adafruit-GFX-and-X11-fonts.txt](LICENSES/U8g2-for-Adafruit-GFX-and-X11-fonts.txt) |
| [Logisoso](http://openfontlibrary.org/font/logisoso) | The large glucose digits and the clock | Mathieu Gabiot, 2009 | SIL Open Font License 1.1 | [Logisoso-OFL-1.1.txt](LICENSES/Logisoso-OFL-1.1.txt) |

## ESP32 platform

| Component | Copyright | License | Full text |
|---|---|---|---|
| [Arduino core for the ESP32](https://github.com/espressif/arduino-esp32) 2.0.17 (PlatformIO espressif32 6.11.0) | Espressif Systems and contributors | GNU LGPL 2.1 | [LGPL-2.1.txt](LICENSES/LGPL-2.1.txt) |
| [ESP-IDF](https://github.com/espressif/esp-idf) 4.4 (bootloader, WiFi, system libraries, part of the core) | © 2015-2024 Espressif Systems (Shanghai) | Apache 2.0 | [Apache-2.0.txt](LICENSES/Apache-2.0.txt) |
| [Mbed TLS](https://github.com/Mbed-TLS/mbedtls) (HTTPS and SHA-1, part of ESP-IDF) | © The Mbed TLS Contributors | Apache 2.0 | [Apache-2.0.txt](LICENSES/Apache-2.0.txt) |
| [lwIP](https://savannah.nongnu.org/projects/lwip/) (TCP/IP, part of ESP-IDF) | © 2001-2004 Swedish Institute of Computer Science | BSD 3-Clause | [lwIP.txt](LICENSES/lwIP.txt) |

The Arduino core is under the LGPL. Gluroo Display's complete source and build configuration are in this repository, and `pio run` rebuilds the firmware against the core from its published source. So the firmware can be relinked with a modified core, as the LGPL requires. ESP-IDF bundles further components under their own permissive licenses; see its repository for the full list.

## Hardware reference

The ST77922 panel start-up sequence in `src/Panel.cpp` and the touch controller's register map in `src/Touch.cpp` follow Freenove's FNK0104N driver in [Freenove_ESP32_S3_Display](https://github.com/Freenove/Freenove_ESP32_S3_Display) (Libraries/FNK0104N/TFT_eSPI), © Freenove Creative Technology Co., Ltd., released under the [Creative Commons Attribution-NonCommercial-ShareAlike 3.0 Unported License](http://creativecommons.org/licenses/by-nc-sa/3.0/). The transfer, drawing and touch-handling code is Gluroo Display's own.

The ES8311 audio codec set-up in `src/Audio.cpp` follows Espressif's es8311 driver (© 2015-2022 Espressif Systems (Shanghai) Co., Ltd., Apache 2.0, [LICENSES/Apache-2.0.txt](LICENSES/Apache-2.0.txt)); the board's audio pins come from Freenove's FNK0104N examples.

## Certificates

The firmware contains public root CA certificates (`include/RootCAs.h`): Amazon Root CA 1, Starfield Services Root Certificate Authority G2, and ISRG Root X1 and X2. Their owners publish them for anyone to install and redistribute.
