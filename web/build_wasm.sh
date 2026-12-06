#!/bin/sh
# Builds web/tresses.wasm from core/ with the WASI SDK (https://github.com/WebAssembly/wasi-sdk).
# Usage: WASI_SDK=/path/to/wasi-sdk sh web/build_wasm.sh && python3 web/build.py tresses
set -e
cd "$(dirname "$0")/../core"
W="${WASI_SDK:?set WASI_SDK to your wasi-sdk folder}"
EXP=""
for f in init out_l out_r set note_on note_off process active_engine; do EXP="$EXP,--export=tr_$f"; done
SRC="tresses_wasm.cc tresses_api.cc $(find plaits/dsp -name '*.cc' | sort | tr '\n' ' ') plaits/resources.cc stmlib/dsp/units.cc stmlib/utils/random.cc"
"$W/bin/clang++" --target=wasm32-wasip1 --sysroot="$W/share/wasi-sysroot" -O3 -ffast-math -fno-exceptions -fno-rtti \
  -I. -DNDEBUG -DTEST -include cstdio -w -mexec-model=reactor -Wl"$EXP" -Wl,--strip-all $SRC -o ../web/tresses.wasm
echo "built web/tresses.wasm"
