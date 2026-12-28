#!/bin/sh
# Host render of the same 480×320 framebuffer sent to the LCD.
set -eu
mkdir -p .build/art docs
"${CXX:-c++}" -std=c++17 -O3 -Icore tests/sheets.cpp core/world.cpp core/games.cpp core/paint.cpp core/render.cpp -o .build/screens
.build/screens
for name in orbit-lcd sky-lcd loop hello games catch echo ring options board sound bluetooth pair link usb; do
  ffmpeg -v error -nostdin -y -i ".build/art/$name.ppm" -frames:v 1 -pix_fmt rgb24 -update 1 "docs/$name.png"
done
