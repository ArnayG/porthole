#!/bin/sh
set -eu
mkdir -p checks
compiler="${CXX:-c++}"
if [ -d /Applications/Xcode.app/Contents/Developer ]; then
 export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
 compiler="$(xcrun -find clang++)"
 export SDKROOT="$(xcrun -sdk macosx -show-sdk-path)"
fi
"$compiler" -std=c++17 -O2 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Imain tests/listen.cpp main/world.cpp -o checks/listen
checks/listen
for file in Biscuit Rain joins; do
 ffmpeg -nostdin -loglevel error -y -f s16le -ar 16000 -ac 1 -i "checks/$file.pcm" "checks/$file.wav"
done
python -I -B - <<'PY'
import struct, pathlib,re,audioop
from pathlib import Path
h=Path("main/words.hpp").read_text()
items=[tuple(map(int,p)) for p in re.findall(r"\{(\d+),(\d+)\}",h)]
data=Path('main/words.bin').read_bytes()
assert len(items)>=300
pcm=Path("checks/decoded.pcm").read_bytes()
for offset,n in items[:-1]:
    ref=audioop.adpcm2lin(data[offset:offset+n],2,None)[0]
    assert pcm[4*offset:4*(offset+n)]==ref
    assert audioop.rms(ref,2)>1350 and audioop.max(ref,2)>4200
assert len(pcm)==4*items[-1][0]
print("Checked",len(items)-1,"IMA speech segments against independent decoder.")
PY
