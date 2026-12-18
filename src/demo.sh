#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
clang -O2 -DBALA_BLEND demo.c -o ../demo
../demo | ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s 960x540 -r 60 -i - -c:v libx264 -crf 17 -pix_fmt yuv420p -movflags +faststart ../media/bala.mp4
ffmpeg -v error -y -i ../media/bala.mp4 -filter_complex "[0:v]trim=end=4.8,setpts=PTS-STARTPTS[a];[0:v]trim=start=5.9:end=10.6,setpts=PTS-STARTPTS[b];[a][b]concat=n=2:v=1:a=0,fps=16,scale=640:-1:flags=lanczos,split[s][t];[s]palettegen[p];[t][p]paletteuse=dither=bayer:bayer_scale=4" -loop 0 ../media/bala.gif
