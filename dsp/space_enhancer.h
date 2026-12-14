// Copyright (c) 2026 Timur Maisuradze, SIA SixStarAudio
// SPDX-License-Identifier: MIT
// Space Enhancer: one knob that makes a vocal thick, upfront and bright.
#pragma once

#include <algorithm>
#include <cmath>

namespace space_enhancer {

struct Biquad {
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    float x1 = 0, x2 = 0, y1 = 0, y2 = 0;

    float tick(float x) {
        const float y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
        x2 = x1; x1 = x;
        y2 = y1; y1 = y;
        return y;
    }
};

// Linkwitz-Riley crossover half: two identical second-order Butterworth sections.
struct LR4 {
    Biquad s1, s2;
    float tick(float x) { return s2.tick(s1.tick(x)); }
    void lowpass(float fc, float sr);
    void highpass(float fc, float sr);
};

// Feed-forward band compressor with a soft knee, stereo-linked by its caller.
struct Compressor {
    float threshold = -24, ratio = 3, knee = 6, attack = 20, release = 150;   // dB, :1, dB, ms, ms
    float reductionDb = 0;

    void prepare(float sr) {
        attackCoef_ = std::exp(-1.f / (attack * 0.001f * sr));
        releaseCoef_ = std::exp(-1.f / (release * 0.001f * sr));
    }

    float gain(float level) {
        const float over = 20.f * std::log10(level + 1e-9f) - threshold;
        const float slope = 1.f / ratio - 1.f;
        float target;
        if (2.f * over <= -knee) target = 0.f;
        else if (2.f * over >= knee) target = slope * over;
        else { const float t = over + 0.5f * knee; target = slope * t * t / (2.f * knee); }
        const float c = target < reductionDb ? attackCoef_ : releaseCoef_;
        reductionDb = c * reductionDb + (1.f - c) * target;
        return std::pow(10.f, reductionDb / 20.f);
    }

private:
    float attackCoef_ = 0, releaseCoef_ = 0;
};

enum class Type { A, B, C };   // A: fat, present, bright. B: smooth. C: upfront.

// The chain: three-band glue compression (each band blended with itself compressed,
// so the knob scales depth, not shape), a gentle odd saturation on the lows, parallel
// saturation on the mids and highs, an upper-mid shelf, an air shelf and a soft ceiling.
class SpaceEnhancer {
public:
    void setSampleRate(float sr);
    void setType(Type t);
    void setIntensity(float v);   // 0..1
    void setMix(float v) { mix_ = std::clamp(v, 0.f, 1.f); }
    void setOutputDb(float db) { outputDb_ = db; }
    void process(float* left, float* right, int n);

    float outputLevel() const { return outLevel_; }        // 0..1, smoothed peak
    float gainReductionDb() const { return reduction_; }   // <= 0

private:
    float sr_ = 44100.f;
    int type_ = 0;
    float intensity_ = 0.25f, mix_ = 1.f, outputDb_ = 0.f;

    LR4 lowL_[2], highL_[2], lowR_[2], highR_[2];
    Compressor comp_[3];
    Biquad presL_, presR_, airL_, airR_;
    float dcInL_ = 0, dcOutL_ = 0, dcInR_ = 0, dcOutR_ = 0;
    float toneL_ = 0, toneR_ = 0, toneCoef_ = 0;
    float outLevel_ = 0, reduction_ = 0;

    void updateFilters();
    void updateShelves();
    float saturate(float x, float drive, float& dcIn, float& dcOut, float& tone);
};

} // namespace space_enhancer
