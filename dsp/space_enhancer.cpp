// Copyright (c) 2026 Timur Maisuradze, SIA SixStarAudio
// SPDX-License-Identifier: MIT
#include "space_enhancer.h"

namespace space_enhancer {

namespace {

constexpr float kPi = 3.14159265358979f;
constexpr float kButterworthQ = 0.70710678f;

struct Voicing {
    float crossover[2];
    float comp[3][5];       // per band: threshold, ratio, knee, attack, release
    float makeup[3];        // linear gain at full intensity
    int saturation;         // 0 triode (even harmonics), 1 tape (soft, darker), 2 pentode (odd)
    float saturationMix, lowDrive;
    float presenceHz, presenceDb, airHz, airDb;
};

const Voicing kVoicings[3] = {
    { { 200.f, 3000.f }, { { -18.f, 4.0f, 10.f, 30.f, 180.f }, {  -8.f, 3.0f,  6.f, 10.f, 120.f }, { -26.f, 3.0f, 16.f,  4.f,  90.f } },
      { 1.9953f, 1.5849f, 2.8184f }, 0, 0.30f, 1.2f, 3000.f, 3.2f, 10000.f, 4.8f },
    { { 250.f, 2500.f }, { { -20.f, 3.0f, 12.f, 40.f, 260.f }, { -16.f, 2.5f, 10.f, 25.f, 240.f }, { -24.f, 2.0f, 14.f, 15.f, 200.f } },
      { 3.1623f, 1.2589f, 1.3335f }, 1, 0.38f, 1.4f, 2000.f, 1.6f, 12000.f, 3.0f },
    { { 180.f, 3500.f }, { { -16.f, 4.0f,  8.f, 10.f, 120.f }, { -18.f, 4.0f,  6.f,  3.f,  80.f }, { -28.f, 4.0f, 10.f,  2.f,  60.f } },
      { 1.5849f, 2.2387f, 3.1623f }, 2, 0.34f, 1.0f, 4000.f, 4.5f, 10000.f, 6.0f },
};

void highShelf(Biquad& l, Biquad& r, float hz, float db, float sr) {
    const float A = std::pow(10.f, db / 40.f), sqA = std::sqrt(A);
    const float w0 = 2.f * kPi * hz / std::max(sr, 1.f), cw = std::cos(w0), a = std::sin(w0) / 1.41421356f;
    const float inv = 1.f / ((A + 1) - (A - 1) * cw + 2 * sqA * a);
    l.b0 = r.b0 = A * ((A + 1) + (A - 1) * cw + 2 * sqA * a) * inv;
    l.b1 = r.b1 = -2 * A * ((A - 1) + (A + 1) * cw) * inv;
    l.b2 = r.b2 = A * ((A + 1) + (A - 1) * cw - 2 * sqA * a) * inv;
    l.a1 = r.a1 = 2 * ((A - 1) - (A + 1) * cw) * inv;
    l.a2 = r.a2 = ((A + 1) - (A - 1) * cw - 2 * sqA * a) * inv;
}

// Linear below the knee, then bending towards the ceiling with a slope of exactly 1
// where it starts, so the join itself adds no harmonics.
inline float softCeiling(float x, float ceiling, float knee) {
    const float a = std::fabs(x);
    if (a <= knee) return x;
    const float room = ceiling - knee;
    const float y = knee + room * std::tanh((a - knee) / room);
    return x < 0.f ? -y : y;
}

} // namespace

void LR4::lowpass(float fc, float sr) {
    const float w0 = 2.f * kPi * fc / sr, cw = std::cos(w0), a = std::sin(w0) / (2.f * kButterworthQ);
    const float inv = 1.f / (1.f + a), b0 = (1.f - cw) * 0.5f * inv;
    s1.b0 = s2.b0 = b0; s1.b1 = s2.b1 = (1.f - cw) * inv; s1.b2 = s2.b2 = b0;
    s1.a1 = s2.a1 = -2.f * cw * inv; s1.a2 = s2.a2 = (1.f - a) * inv;
}

void LR4::highpass(float fc, float sr) {
    const float w0 = 2.f * kPi * fc / sr, cw = std::cos(w0), a = std::sin(w0) / (2.f * kButterworthQ);
    const float inv = 1.f / (1.f + a), b0 = (1.f + cw) * 0.5f * inv;
    s1.b0 = s2.b0 = b0; s1.b1 = s2.b1 = -(1.f + cw) * inv; s1.b2 = s2.b2 = b0;
    s1.a1 = s2.a1 = -2.f * cw * inv; s1.a2 = s2.a2 = (1.f - a) * inv;
}

void SpaceEnhancer::setSampleRate(float sr) {
    sr_ = sr;
    setType((Type)type_);
}

void SpaceEnhancer::setType(Type t) {
    type_ = std::clamp((int)t, 0, 2);
    const Voicing& v = kVoicings[type_];
    for (int b = 0; b < 3; ++b) {
        comp_[b].threshold = v.comp[b][0];
        comp_[b].ratio = v.comp[b][1];
        comp_[b].knee = v.comp[b][2];
        comp_[b].attack = v.comp[b][3];
        comp_[b].release = v.comp[b][4];
        comp_[b].prepare(sr_);
    }
    toneCoef_ = 1.f - std::exp(-2.f * kPi * 7000.f / std::max(sr_, 1.f));
    updateFilters();
    updateShelves();
}

void SpaceEnhancer::setIntensity(float v) {
    // The knob's full turn drives the chain to 1.25 internally.
    intensity_ = std::clamp(v, 0.f, 1.f) * 1.25f;
    updateShelves();
}

void SpaceEnhancer::updateFilters() {
    const float* fc = kVoicings[type_].crossover;
    for (int i = 0; i < 2; ++i) {
        lowL_[i].lowpass(fc[i], sr_);
        highL_[i].highpass(fc[i], sr_);
        lowR_[i].lowpass(fc[i], sr_);
        highR_[i].highpass(fc[i], sr_);
    }
}

void SpaceEnhancer::updateShelves() {
    const Voicing& v = kVoicings[type_];
    highShelf(presL_, presR_, v.presenceHz, v.presenceDb * intensity_, sr_);
    highShelf(airL_, airR_, std::min(v.airHz, 0.45f * sr_), v.airDb * intensity_, sr_);
}

float SpaceEnhancer::saturate(float x, float drive, float& dcIn, float& dcOut, float& tone) {
    float y;
    if (type_ == 1) {
        const float d = 1.f + drive * 3.f;
        y = std::tanh(x * d * 0.8f) / (d * 0.8f);
        tone += toneCoef_ * (y - tone);
        y = tone;
    } else if (type_ == 2) {
        const float d = 1.f + drive * 6.f;
        y = std::tanh(x * d) / d;
    } else {
        const float d = 1.f + drive * 4.f, bias = 0.18f;
        y = (std::tanh(x * d + bias) - std::tanh(bias)) / d;
    }
    const float out = y - dcIn + 0.9995f * dcOut;
    dcIn = y;
    dcOut = out;
    return out;
}

void SpaceEnhancer::process(float* left, float* right, int n) {
    const Voicing& v = kVoicings[type_];
    const float out = std::pow(10.f, outputDb_ / 20.f);
    const float satMix = v.saturationMix * intensity_;
    const float drive = 0.25f + 0.75f * intensity_;
    const float wet = std::min(1.f, intensity_ / 1.25f);
    constexpr float kCeiling = 0.966f, kKnee = 0.5f;   // -0.3 dBFS, linear below -6 dBFS

    for (int i = 0; i < n; ++i) {
        const float dl = left[i], dr = right[i];

        const float l1 = highL_[0].tick(dl), r1 = highR_[0].tick(dr);
        const float bl[3] = { lowL_[0].tick(dl), lowL_[1].tick(l1), highL_[1].tick(l1) };
        const float br[3] = { lowR_[0].tick(dr), lowR_[1].tick(r1), highR_[1].tick(r1) };
        float ol = 0.f, orr = 0.f, lowL = 0.f, lowR = 0.f, reduction = 0.f;
        for (int b = 0; b < 3; ++b) {
            const float level = std::max(std::fabs(bl[b]), std::fabs(br[b]));
            const float g = 1.f + wet * (comp_[b].gain(level) * v.makeup[b] - 1.f);
            if (b == 0) {
                lowL = bl[b] * g;
                lowR = br[b] * g;
                lowL += wet * (std::tanh(v.lowDrive * lowL) / v.lowDrive - lowL);
                lowR += wet * (std::tanh(v.lowDrive * lowR) / v.lowDrive - lowR);
            } else {
                ol += bl[b] * g;
                orr += br[b] * g;
            }
            reduction = std::min(reduction, comp_[b].reductionDb * wet);
        }

        // Saturation stays off the lows: even harmonics of 80-200 Hz land where a voice turns muddy.
        ol = ol * (1.f - satMix) + saturate(ol, drive, dcInL_, dcOutL_, toneL_) * satMix + lowL;
        orr = orr * (1.f - satMix) + saturate(orr, drive, dcInR_, dcOutR_, toneR_) * satMix + lowR;

        ol = airL_.tick(presL_.tick(ol));
        orr = airR_.tick(presR_.tick(orr));
        ol = softCeiling(ol, kCeiling, kKnee) * out;
        orr = softCeiling(orr, kCeiling, kKnee) * out;

        left[i] = dl * (1.f - mix_) + ol * mix_;
        right[i] = dr * (1.f - mix_) + orr * mix_;

        const float peak = std::max(std::fabs(left[i]), std::fabs(right[i]));
        outLevel_ += (peak - outLevel_) * (peak > outLevel_ ? 0.3f : 0.002f);
        reduction_ += (reduction - reduction_) * 0.05f;
    }
}

} // namespace space_enhancer
