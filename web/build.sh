#!/usr/bin/env sh
# Copyright (c) 2026 Timur Maisuradze, SIA SixStarAudio
# SPDX-License-Identifier: MIT
# Builds web/space-enhancer.wasm: a standalone module the AudioWorklet instantiates itself.
set -e
cd "$(dirname "$0")"
em++ -O3 -std=c++17 -fno-exceptions -I../dsp ../dsp/space_enhancer.cpp bindings.cpp \
    --no-entry -sSTANDALONE_WASM=1 -sINITIAL_MEMORY=1MB -sALLOW_MEMORY_GROWTH=0 -sSTACK_SIZE=64KB \
    -sEXPORTED_FUNCTIONS=_se_create,_se_destroy,_se_set,_se_process,_se_level,_se_reduction,_malloc,_free \
    -o space-enhancer.wasm
echo "built web/space-enhancer.wasm"
