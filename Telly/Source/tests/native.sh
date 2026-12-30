#!/bin/sh
set -eu
mkdir -p checks
compiler="${CXX:-c++}"
if [ -d /Applications/Xcode.app/Contents/Developer ]; then
 export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
 compiler="$(xcrun -find clang++)"
 export SDKROOT="$(xcrun -sdk macosx -show-sdk-path)"
fi
"$compiler" -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Imain main/world.cpp main/pose.cpp main/paint.cpp tests/native.cpp -o checks/native
checks/native

"$compiler" -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Itests/pref_stubs -Imain main/preferences.cpp main/world.cpp main/pose.cpp tests/preferences.cpp -o checks/preferences
checks/preferences

"$compiler" -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Imain main/world.cpp main/pose.cpp main/paint.cpp tests/slides.cpp -o checks/slides
checks/slides

"$compiler" -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Imain main/world.cpp main/pose.cpp main/paint.cpp tests/cub.cpp -o checks/cub
checks/cub

"$compiler" -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Imain tests/wake.cpp -o checks/wake
checks/wake

"$compiler" -std=c++17 -O2 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Imain tests/duplex.cpp -o checks/duplex
checks/duplex

"$compiler" -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Imain tests/timer_words.cpp -o checks/timer_words
checks/timer_words

"$compiler" -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Imain tests/timer_replay.cpp -o checks/timer_replay
checks/timer_replay

"$compiler" -std=c++17 -O2 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Imain tests/intent.cpp -o checks/intent
checks/intent

"$compiler" -std=c++17 -O2 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Imain tests/power.cpp -o checks/power
checks/power
cjson="${IDF_PATH:?Source the ESP-IDF environment first}/components/json/cJSON"
"$compiler" -x c -std=c11 -Wno-deprecated-declarations -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -I"$cjson" -c "$cjson/cJSON.c" -o checks/cjson.o
"$compiler" -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Imain -I"$cjson" main/weather.cpp main/track.cpp tests/weather.cpp checks/cjson.o -o checks/weather
checks/weather "$@"
