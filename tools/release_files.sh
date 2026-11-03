#!/bin/bash
# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 Jan Althaus (JPPeterson-lab)
# Baut und signiert die Firmware und legt die vier Dateien fuer den Web-Installer und die Updates nach docs/firmware/.
#   bash tools/release_files.sh
set -e
cd "$(dirname "$0")/.."
OUT="$(pwd)/build"
arduino-cli compile --fqbn "esp32:esp32:esp32s3:PSRAM=opi,FlashSize=16M,PartitionScheme=custom" --output-dir "$OUT" .
# Signatur fuer Updates (fw_signatur.c): haengt an die Firmware einen Anhang mit der Signatur an. Der private Schluessel liegt nur auf dem Rechner
# des Herausgebers (~/.wettercube-signatur/). Ohne ihn bleibt die Firmware unsigniert: per USB flashbar, als Update nehmen die Geraete sie nicht an.
SIG="$(cd .. && pwd)/WetterCube Website/tools/firmware-signieren.py"
if [ -f "$SIG" ]; then python3 "$SIG" "$OUT/WetterCubePlus.ino.bin" || echo "WARNUNG: Firmware ist NICHT signiert (Geraete nehmen sie als Update nicht an, Veroeffentlichen wird abgelehnt)"
else echo "WARNUNG: $SIG fehlt, Firmware ist NICHT signiert"; fi
BOOTAPP0=$(ls ~/Library/Arduino15/packages/esp32/hardware/esp32/*/tools/partitions/boot_app0.bin ~/.arduino15/packages/esp32/hardware/esp32/*/tools/partitions/boot_app0.bin 2>/dev/null | tail -1)
mkdir -p docs/firmware
cp "$OUT/WetterCubePlus.ino.bin"            docs/firmware/firmware.bin
cp "$OUT/WetterCubePlus.ino.bootloader.bin" docs/firmware/bootloader.bin
cp "$OUT/WetterCubePlus.ino.partitions.bin" docs/firmware/partitions.bin
cp "$BOOTAPP0"                              docs/firmware/boot_app0.bin
echo "Dateien nach docs/firmware/ kopiert. Version pruefen: bash bump_version.sh --check"
