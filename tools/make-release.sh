#!/bin/sh
# Builds the firmware and merges bootloader, partition table and app into one image that flashes at
# address 0x0: release/gluroo-display-<version>.bin (for esptool or a browser-based flasher).
set -e
cd "$(dirname "$0")/.."
PIO="${PIO:-$(command -v pio || echo .venv/bin/pio)}"
"$PIO" run -e fnk0104n
VERSION=$(sed -n 's/.*-DGLUROO_DISPLAY_VERSION=\\"\([^\\]*\)\\".*/\1/p' platformio.ini)
B=.pio/build/fnk0104n
APP0="${PLATFORMIO_CORE_DIR:-$HOME/.platformio}/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin"
mkdir -p release
OUT=release/gluroo-display-$VERSION.bin
"$PIO" pkg exec -p tool-esptoolpy -- esptool.py --chip esp32s3 merge_bin -o "$OUT" \
    --flash_mode dio --flash_freq 80m --flash_size 16MB \
    0x0 "$B/bootloader.bin" 0x8000 "$B/partitions.bin" 0xe000 "$APP0" 0x10000 "$B/firmware.bin"
shasum -a 256 "$OUT" | tee "$OUT.sha256"
