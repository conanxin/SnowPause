#!/usr/bin/env bash
# Regenerate the five weather pictures for the panel (needs Python with Pillow).
set -eu
cd "$(dirname "$0")/.."
cc -std=c11 -O3 qa/weather_preview.c -lm -o /tmp/snowpause-sky
for q in "0 0 4.2" "1 1 5.2" "2 2 4.0" "3 3 6.4" "4 0 4.6"; do
  set -- $q
  /tmp/snowpause-sky "$1" "$2" "$3" -1 30 4 | python3 -c "
import sys
from PIL import Image
Image.frombytes('RGBA', (1440, 520), sys.stdin.buffer.read()).resize((720, 260), Image.LANCZOS).save(
    'prototype/src/sky$1.webp', quality=88, method=6)"
done
