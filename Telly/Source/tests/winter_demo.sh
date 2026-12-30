#!/bin/sh
# Run in the source directory. All inputs are bundled illustrations and audio.
set -eu
mkdir -p checks
compiler="${CXX:-c++}"
if [ -d /Applications/Xcode.app/Contents/Developer ]; then
    export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
    compiler="$(xcrun -find clang++)"
    export SDKROOT="$(xcrun -sdk macosx -show-sdk-path)"
fi
"$compiler" -std=c++17 -Wall -Wextra -Werror -O2 -Imain main/world.cpp main/pose.cpp main/paint.cpp tests/winter_demo.cpp -o checks/winter
checks/winter | ffmpeg -v error -y -f rawvideo -pixel_format rgb565le -video_size 480x320 -framerate 50 -i - -vf scale=960:640:flags=lanczos -c:v libx264 -pix_fmt yuv420p -crf 15 -preset veryfast checks/winter.mp4
ffmpeg -v error -y -i checks/winter.mp4 -f s16le -ar 16000 -ac 1 -i checks/winter.pcm -c:v copy -c:a aac -b:a 90k -ar 32000 -movflags +faststart checks/Telly-1.6.mp4
ffmpeg -v error -y -i checks/Telly-1.6.mp4 -t 7.8 -c:v libx264 -pix_fmt yuv420p -crf 16 -preset veryfast -c:a aac -b:a 90k -movflags +faststart checks/Radio-stop.mp4
python3 -I -B - <<'PY'
from pathlib import Path
from subprocess import check_output
from json import loads
p=Path("checks")
s=loads(check_output(["ffprobe","-v","error","-show_entries","stream=codec_name,duration","-of","json",str(p/"Telly-1.6.mp4")]))["streams"]
assert {item["codec_name"] for item in s}=={"aac","h264"}
duration=(p/"winter.pcm").stat().st_size/32000
assert duration>20 and all(abs(float(item["duration"])-duration)<.05 for item in s)
print("PASS synchronized renderer and audio, %.2f seconds." % duration)
PY
