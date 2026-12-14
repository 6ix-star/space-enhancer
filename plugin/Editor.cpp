// Copyright (c) 2026 Timur Maisuradze, SIA SixStarAudio
// SPDX-License-Identifier: MIT
#include "Editor.h"

namespace {
const juce::Colour kBackground { 0xff0e1117 }, kPanel { 0xff161a23 }, kLine { 0xff262c3a },
                   kInk { 0xffeceff5 }, kMuted { 0xff8b93a5 }, kAccent { 0xff7c9cff };
}

Look::Look() {
    setColour(juce::Slider::textBoxTextColourId, kInk);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::TextButton::textColourOffId, kMuted);
    setColour(juce::TextButton::textColourOnId, kBackground);
}

void Look::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) {
    const auto bounds = juce::Rectangle<float>((float)x, (float)y, (float)w, (float)h).reduced(6);
    const float r = juce::jmin(bounds.getWidth(), bounds.getHeight()) / 2;
    const auto c = bounds.getCentre();
    const float thick = juce::jmax(3.f, r * 0.09f);
    const float angle = start + pos * (end - start);

    juce::Path track, value;
    track.addCentredArc(c.x, c.y, r - thick, r - thick, 0, start, end, true);
    value.addCentredArc(c.x, c.y, r - thick, r - thick, 0, start, angle, true);
    g.setColour(kLine);
    g.strokePath(track, juce::PathStrokeType(thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(kAccent);
    g.strokePath(value, juce::PathStrokeType(thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float body = r - thick * 2.6f;
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff222837), c.x, c.y - body, juce::Colour(0xff12151c), c.x, c.y + body, false));
    g.fillEllipse(c.x - body, c.y - body, body * 2, body * 2);
    g.setColour(kInk);
    const auto tip = c.getPointOnCircumference(body * 0.78f, angle);
    g.drawLine(juce::Line<float>(c.getPointOnCircumference(body * 0.35f, angle), tip), juce::jmax(2.f, r * 0.04f));
}

void Look::drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool) {
    const auto r = b.getLocalBounds().toFloat().reduced(1);
    g.setColour(b.getToggleState() ? kAccent : over ? kLine : kPanel);
    g.fillRoundedRectangle(r, 6);
}

Editor::Editor(Processor& p) : AudioProcessorEditor(p), processor_(p) {
    setLookAndFeel(&look_);
    configure(intensity_, true);
    configure(mix_, false);
    configure(output_, false);
    intensityAttach_ = std::make_unique<SliderAttachment>(p.state, "intensity", intensity_);
    mixAttach_ = std::make_unique<SliderAttachment>(p.state, "mix", mix_);
    outputAttach_ = std::make_unique<SliderAttachment>(p.state, "output", output_);

    for (int i = 0; i < 3; ++i) {
        types_[i].setButtonText(juce::String::charToString((juce::juce_wchar)('A' + i)));
        types_[i].setClickingTogglesState(false);
        types_[i].onClick = [this, i] { setType(i); };
        addAndMakeVisible(types_[i]);
    }
    link_.setFont(juce::FontOptions(12.f), false, juce::Justification::centredRight);
    link_.setColour(juce::HyperlinkButton::textColourId, kMuted);
    addAndMakeVisible(link_);

    setSize(360, 420);
    timerCallback();
    startTimerHz(30);
}

Editor::~Editor() { setLookAndFeel(nullptr); }

void Editor::configure(juce::Slider& s, bool big) {
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, big ? 22 : 18);
    s.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    s.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    s.setColour(juce::Slider::textBoxTextColourId, big ? kInk : kMuted);
    addAndMakeVisible(s);
}

void Editor::setType(int t) {
    if (auto* param = processor_.state.getParameter("type"))
        param->setValueNotifyingHost(param->convertTo0to1((float)t));
}

void Editor::timerCallback() {
    const int type = juce::roundToInt(processor_.state.getRawParameterValue("type")->load());
    for (int i = 0; i < 3; ++i) types_[i].setToggleState(i == type, juce::dontSendNotification);
    level_ = processor_.outputLevel.load();
    repaint(0, 0, getWidth(), 6);
}

void Editor::paint(juce::Graphics& g) {
    g.fillAll(kBackground);
    g.setColour(kAccent.withAlpha(0.85f));
    g.fillRect(0.f, 0.f, getWidth() * juce::jlimit(0.f, 1.f, level_), 3.f);

    g.setColour(kInk);
    g.setFont(juce::FontOptions(17.f, juce::Font::bold));
    g.drawText("SPACE ENHANCER", 24, 22, 220, 22, juce::Justification::left);
    g.setColour(kMuted);
    g.setFont(juce::FontOptions(12.f));
    g.drawText("fat, upfront, bright", 24, 44, 220, 16, juce::Justification::left);

    g.setFont(juce::FontOptions(11.f, juce::Font::bold));
    g.drawText("INTENSITY", 0, 74, getWidth(), 14, juce::Justification::centred);
    g.drawText("TYPE", 24, 330, 100, 14, juce::Justification::left);
    g.drawText("MIX", 196, 330, 64, 14, juce::Justification::centred);
    g.drawText("OUTPUT", 272, 330, 64, 14, juce::Justification::centred);
}

void Editor::resized() {
    intensity_.setBounds(getWidth() / 2 - 105, 88, 210, 232);
    for (int i = 0; i < 3; ++i) types_[i].setBounds(24 + i * 50, 352, 44, 34);
    mix_.setBounds(196, 344, 64, 70);
    output_.setBounds(272, 344, 64, 70);
    link_.setBounds(getWidth() - 140, 22, 120, 20);
}
