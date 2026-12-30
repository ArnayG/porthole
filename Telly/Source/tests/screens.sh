#!/bin/sh
set -eu
for input in checks/*.raw
do
 ffmpeg -y -nostdin -v error -f rawvideo -pixel_format rgb565le -video_size 480x320 -i "$input" -frames:v 1 "${input%.raw}.png"
done
