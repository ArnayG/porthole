#!/bin/sh
# From the Source directory, generate the five offline voice cards from model files.
set -eu
mkdir -p checks/voices
if [ "$#" -gt 0 ]; then
    python3 -B tools/auditions.py "$1" checks/voices
else
    source="../Voice samples/Younger voices"
    n=0
    for name in Cubby Kit Sunny Roo Tuck; do
        n=$((n+1))
        cp "$source/encoded/$name.ima" "checks/voices/$name.ima"
        cp "$source/$n-$name.wav" "checks/voices/$name.wav"
    done
fi
compiler="${CXX:-c++}"
if [ -d /Applications/Xcode.app/Contents/Developer ]; then
    export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
    compiler="$(xcrun -find clang++)"
    export SDKROOT="$(xcrun -sdk macosx -show-sdk-path)"
fi
"$compiler" -std=c++17 -O2 -Wall -Wextra -Werror -Imain main/world.cpp main/pose.cpp tests/voice_reel.cpp -o checks/audition
checks/audition | ffmpeg -v error -y -f rawvideo -pixel_format rgb565le -video_size 480x320 -framerate 20 -i - -vf scale=960:640:flags=lanczos -an -c:v libx264 -pix_fmt yuv420p -crf 14 -preset veryfast checks/voices/picture.mp4
ffmpeg -v error -y -i checks/voices/picture.mp4 -f s16le -ar 16000 -ac 1 -i checks/voices/voices.pcm -c:v copy -c:a aac -b:a 72k -movflags +faststart checks/voices/Telly-voices.mp4
ffmpeg -v error -y -f s16le -ar 16000 -ac 1 -i checks/voices/voices.pcm checks/voices/All-five.wav
