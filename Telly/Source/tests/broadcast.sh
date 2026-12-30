#!/bin/sh
# No remote audio is opened. Inputs are generated from local Biscuit speech.
set -eu
test -s checks/Biscuit.pcm || /bin/sh tests/listen.sh
compiler=c++
if [ -d /Applications/Xcode.app/Contents/Developer ]; then
 export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
 compiler="$(xcrun -find clang++)"
 export SDKROOT="$(xcrun -sdk macosx -show-sdk-path)"
fi
python -I -B - <<'PY'
import hashlib, pathlib
base=pathlib.Path('main/vendor')
assert hashlib.sha256((base/'minimp3.h').read_bytes()).hexdigest()=='fd0653dd2fc64a508013bf1069259a1d83dd225ebbebc2971295f1249603bd4e'
assert hashlib.sha256((base/'LICENSE').read_bytes()).hexdigest()=='6a1ee543e5282cd9061881edf462e6fdab181f328da71fc2c9a6950a80e94d01'
PY
"$compiler" -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Imain tests/broadcast.cpp main/mp3_decoder.cpp main/track.cpp -o checks/broadcast
for set in '16000 1 24k' '22050 1 32k' '24000 1 32k' '44100 2 96k' '44100 2 128k' '44100 2 160k' '48000 2 128k'; do
  set -- $set
  ffmpeg -v error -nostdin -y -f s16le -ar 16000 -ac 1 -i checks/Biscuit.pcm -t 6.5 -f mp3 -ar "$1" -ac "$2" -codec:a libmp3lame -b:a "$3" -write_xing 0 -id3v2_version 0 checks/artificial.mp3
  ffmpeg -v error -nostdin -y -f mp3 -i checks/artificial.mp3 -f s16le checks/reference.pcm
  checks/broadcast checks/artificial.mp3 checks/reference.pcm "$1" "$2"
done
