#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root"
: "${IDF_PATH:?Install ESP-IDF 5.3 or later and export IDF_PATH}"
source "$IDF_PATH/export.sh"
idf.py -C ports/esp_idf set-target esp32s3
idf.py -C ports/esp_idf build
