// Copyright (c) 2026 Timur Maisuradze, SIA SixStarAudio
// SPDX-License-Identifier: MIT
// C entry points for the AudioWorklet build: the same DSP the plugin runs.
#include "space_enhancer.h"
#include <emscripten/emscripten.h>

using space_enhancer::SpaceEnhancer;

extern "C" {

EMSCRIPTEN_KEEPALIVE SpaceEnhancer* se_create(float sampleRate) {
    auto* s = new SpaceEnhancer();
    s->setSampleRate(sampleRate);
    return s;
}

EMSCRIPTEN_KEEPALIVE void se_destroy(SpaceEnhancer* s) { delete s; }

EMSCRIPTEN_KEEPALIVE void se_set(SpaceEnhancer* s, float intensity, int type, float mix, float outputDb) {
    s->setType((space_enhancer::Type)type);
    s->setIntensity(intensity);
    s->setMix(mix);
    s->setOutputDb(outputDb);
}

EMSCRIPTEN_KEEPALIVE void se_process(SpaceEnhancer* s, float* left, float* right, int n) { s->process(left, right, n); }

EMSCRIPTEN_KEEPALIVE float se_level(SpaceEnhancer* s) { return s->outputLevel(); }
EMSCRIPTEN_KEEPALIVE float se_reduction(SpaceEnhancer* s) { return s->gainReductionDb(); }

}
