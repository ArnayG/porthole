#!/bin/sh
# Silent display capture from the shared renderer.
set -eu
mkdir -p checks
compiler="${CXX:-c++}"
if [ -d /Applications/Xcode.app/Contents/Developer ]; then
    export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
    compiler="$(xcrun -find clang++)"
    export SDKROOT="$(xcrun -sdk macosx -show-sdk-path)"
fi
"$compiler" -std=c++17 -Wall -Wextra -Werror -O2 -Imain main/world.cpp main/pose.cpp main/paint.cpp tests/radio_demo.cpp -o checks/dial-demo
checks/dial-demo | ffmpeg -v error -y -f rawvideo -pixel_format rgb565le -video_size 480x320 -framerate 40 -i - -vf scale=960:640:flags=lanczos -an -c:v libx264 -pix_fmt yuv420p -crf 15 -preset veryfast -movflags +faststart checks/Radio-favorites.mp4
python3 -I -B - <<'PY'
from subprocess import check_output
from json import loads
s=loads(check_output(["ffprobe","-v","error","-show_entries","stream=codec_name,duration","-of","json","checks/Radio-favorites.mp4"]))["streams"]
assert len(s)==1 and s[0]["codec_name"]=="h264" and 14<float(s[0]["duration"])<23
print("Verified %.2f seconds, silent." % float(s[0]["duration"]))
PY
