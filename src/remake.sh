#!/bin/bash
set -eu
cd "$(dirname "$0")"
python3 timeline.py
mv ../verify.raw ../original.raw
export BALA_LZ4="${BALA_LZ4:-/opt/homebrew/lib/liblz4.dylib}"
clang -O2 finish.c "$BALA_LZ4" -o ../finish
../finish
python3 expressions.py
clang -O2 fringe.c -o ../fringe
../fringe < ../verify.raw > ../clean.raw
python3 -c "from pack import *; encode(np.memmap('../clean.raw','u1','r').reshape(-1,480,480,4))"
mv ../verify.raw ../base.raw
python3 extra.py
