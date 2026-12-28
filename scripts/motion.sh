#!/bin/sh
# From the project root. Videos contain no sounds or pre-rendered game assets.
set -eu
mkdir -p .build docs
"${CXX:-c++}" -std=c++17 -O3 -Icore tests/motion.cpp core/world.cpp core/paint.cpp core/render.cpp core/games.cpp -o .build/motion
for scene in orbit flight; do
  .build/motion "$scene" | ffmpeg -nostdin -loglevel error -y -f rawvideo -pixel_format rgb565le -video_size 480x320 -framerate 25 -i pipe:0 -vf 'scale=960:640:flags=lanczos' -an -c:v libx264 -preset medium -crf 16 -pix_fmt yuv420p -movflags +faststart "docs/$scene-idle.mp4"
  test "$(ffprobe -v error -select_streams v -show_entries stream=nb_frames -of csv=p=0 "docs/$scene-idle.mp4")" = 510
done
