// Copyright (c) 2026 Timur Maisuradze, SIA SixStarAudio
// SPDX-License-Identifier: MIT
#pragma once

#include "Processor.h"

class Look final : public juce::LookAndFeel_V4 {
public:
    Look();
    void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
};

class Editor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit Editor(Processor&);
    ~Editor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;

    Processor& processor_;
    Look look_;
    juce::Slider intensity_, mix_, output_;
    juce::TextButton types_[3];
    juce::HyperlinkButton link_ { "sixstaraudio.com", juce::URL("https://sixstaraudio.com/free-vst-plugins") };
    std::unique_ptr<SliderAttachment> intensityAttach_, mixAttach_, outputAttach_;
    float level_ = 0.f;

    void timerCallback() override;
    void setType(int t);
    void configure(juce::Slider&, bool big);
};
