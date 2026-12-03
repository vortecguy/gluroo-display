# Host-side screen previews. Run `pio pkg install` once first so the libraries are in .pio/libdeps.
ROOT := ../..
LIBS := $(ROOT)/.pio/libdeps/fnk0104n
GFX := $(LIBS)/Adafruit GFX Library
U8 := $(LIBS)/U8g2_for_Adafruit_GFX/src
CXX ?= c++
CXXFLAGS := -DARDUINO=100 -std=c++17 -O1 -Wall -Wno-unused-function -Istubs -I"$(GFX)" -I"$(U8)" -I$(ROOT)/src -I$(ROOT)/include

.PHONY: preview
preview: build/preview
	./build/preview
	cd build && for f in *.ppm; do sips -s format png "$$f" --out "$${f%.ppm}.png" >/dev/null; done

build/preview: preview.cpp $(ROOT)/src/Render.cpp $(ROOT)/src/Render.h $(ROOT)/src/Glucose.h $(ROOT)/src/Treatments.h | build
	cc -O1 -I"$(U8)" -c "$(U8)/u8g2_fonts.c" -o build/u8g2_fonts.o
	$(CXX) $(CXXFLAGS) preview.cpp $(ROOT)/src/Render.cpp "$(GFX)/Adafruit_GFX.cpp" "$(U8)/U8g2_for_Adafruit_GFX.cpp" build/u8g2_fonts.o -o $@

build:
	mkdir -p build

# Spoken answers as WAV files (needs src/voice/voice.bin from tools/voice/make_voice.py).
.PHONY: speech
speech: build/speech
	./build/speech

build/speech: speech.cpp $(ROOT)/src/Speech.h $(ROOT)/src/Adpcm.h $(ROOT)/src/VoiceClips.h $(ROOT)/src/voice/voice.bin | build
	$(CXX) -std=c++17 -O1 -Wall -Istubs -I$(ROOT)/src speech.cpp -o $@
