// Copyright (c) 2026 Timur Maisuradze, SIA SixStarAudio
// SPDX-License-Identifier: MIT
#include "Editor.h"
#include "BinaryData.h"

namespace {

const juce::Colour kBg { 0xff0b0e13 }, kPanel { 0xff0e1218 }, kLine { 0xff1d232c }, kInk { 0xfff2f5fa },
                   kText { 0xffc9d0db }, kMuted { 0xff7f8898 }, kCyan { 0xff32d4ff }, kViolet { 0xff8b7bff },
                   kSelected { 0xff0f2731 };

constexpr int kWidth = 980, kHeight = 540, kHeader = 64, kSide = 264, kSplit = 372;

const char* const kTypes[3][3] = {
    { "Type A", "Fat, present, bright", "FAT \xc2\xb7 PRESENT \xc2\xb7 BRIGHT" },
    { "Type B", "Smooth, warm, thick", "SMOOTH \xc2\xb7 WARM \xc2\xb7 THICK" },
    { "Type C", "Hard, upfront, gritty", "HARD \xc2\xb7 UPFRONT \xc2\xb7 GRITTY" },
};

// Fixed points on three tilted orbits, so the sky looks the same every time it opens.
struct Speck { float orbit, angle, size, violet; };
const Speck kSpecks[] = {
    { 0.34f, 0.3f, 2.2f, 0 }, { 0.34f, 2.1f, 1.8f, 1 }, { 0.34f, 4.0f, 2.0f, 0 }, { 0.34f, 5.2f, 1.6f, 0 },
    { 0.55f, 0.9f, 2.6f, 0 }, { 0.55f, 2.6f, 2.0f, 1 }, { 0.55f, 3.5f, 2.4f, 0 }, { 0.55f, 4.7f, 1.8f, 1 },
    { 0.55f, 5.9f, 2.2f, 0 }, { 0.78f, 0.2f, 2.6f, 0 }, { 0.78f, 1.6f, 2.0f, 1 }, { 0.78f, 3.1f, 2.8f, 0 },
    { 0.78f, 4.3f, 2.0f, 0 }, { 0.78f, 5.5f, 2.4f, 1 }, { 1.00f, 1.1f, 2.2f, 0 }, { 1.00f, 3.9f, 2.6f, 0 },
};

void tracked(juce::Graphics& g, const juce::Font& font, const juce::String& text, float x, float y, float spacing, juce::Colour c) {
    juce::GlyphArrangement ga;
    ga.addLineOfText(font, text, x, y);
    for (int i = 0; i < ga.getNumGlyphs(); ++i) ga.getGlyph(i).moveBy(spacing * (float)i, 0);
    g.setColour(c);
    ga.draw(g);
}

} // namespace

Fonts::Fonts()
    : display(juce::Typeface::createSystemTypefaceFor(BinaryData::OrbitronBlack_ttf, BinaryData::OrbitronBlack_ttfSize)),
      text(juce::Typeface::createSystemTypefaceFor(BinaryData::GeistRegular_ttf, BinaryData::GeistRegular_ttfSize)),
      textBold(juce::Typeface::createSystemTypefaceFor(BinaryData::GeistSemiBold_ttf, BinaryData::GeistSemiBold_ttfSize)) {}

void Look::drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                            juce::Slider::SliderStyle, juce::Slider&) {
    const float cy = (float)y + (float)h * 0.5f;
    g.setColour(kLine.brighter(0.15f));
    g.fillRoundedRectangle((float)x, cy - 2.f, (float)w, 4.f, 2.f);
    g.setColour(kCyan);
    g.fillRoundedRectangle((float)x, cy - 2.f, pos - (float)x, 4.f, 2.f);
    g.setColour(juce::Colours::black.withAlpha(0.4f));
    g.fillEllipse(pos - 9.f, cy - 8.f, 18.f, 18.f);
    g.setColour(juce::Colours::white);
    g.fillEllipse(pos - 9.f, cy - 9.f, 18.f, 18.f);
}

void Dial::paint(juce::Graphics& g) {
    const auto b = getLocalBounds().toFloat();
    const auto c = b.getCentre();
    const float r = juce::jmin(b.getWidth() * 0.5f, b.getHeight() * 0.5f) - 18.f;
    const float v = (float)valueToProportionOfLength(getValue());
    const float start = juce::MathConstants<float>::pi * -0.78f, end = juce::MathConstants<float>::pi * 0.78f;
    const float angle = start + v * (end - start);

    // orbits and the specks travelling on them
    for (int i = 0; i < 3; ++i) {
        const float w = r * (1.5f + 0.75f * (float)i), h = r * (0.62f + 0.22f * (float)i);
        g.setColour(kCyan.withAlpha(0.05f - 0.012f * (float)i));
        g.drawEllipse(c.x - w, c.y - h, w * 2, h * 2, 1.f);
    }
    for (const auto& s : kSpecks) {
        const float a = s.angle + phase_ * (1.3f - s.orbit);
        const juce::Point<float> p(c.x + std::cos(a) * r * (0.25f + s.orbit * 1.25f), c.y + std::sin(a) * r * (0.12f + s.orbit * 0.42f));
        g.setColour((s.violet > 0 ? kViolet : kCyan).withAlpha(0.35f + 0.5f * v));
        g.fillEllipse(p.x - s.size, p.y - s.size, s.size * 2, s.size * 2);
    }

    // the core: brighter and larger with the knob, breathing with the output
    const float core = r * (0.22f + 0.12f * v) * (1.f + 0.12f * glow_);
    juce::ColourGradient halo(kCyan.withAlpha(0.28f + 0.25f * v), c.x, c.y, kCyan.withAlpha(0.f), c.x + core * 3.2f, c.y, true);
    g.setGradientFill(halo);
    g.fillEllipse(c.x - core * 3.2f, c.y - core * 3.2f, core * 6.4f, core * 6.4f);
    juce::ColourGradient body(juce::Colours::white, c.x - core * 0.2f, c.y - core * 0.25f, juce::Colour(0xff0f9fd0), c.x + core, c.y + core, true);
    body.addColour(0.35, kCyan.brighter(0.4f));
    g.setGradientFill(body);
    g.fillEllipse(c.x - core, c.y - core, core * 2, core * 2);

    // ticks, track and value arc
    for (int i = 0; i <= 24; ++i) {
        const float a = start + (end - start) * (float)i / 24.f;
        const bool major = i % 6 == 0;
        const float r0 = r + 8.f, r1 = r + (major ? 17.f : 12.f);
        g.setColour((a <= angle ? kCyan : kMuted).withAlpha(major ? 0.8f : 0.45f));
        g.drawLine(c.x + std::sin(a) * r0, c.y - std::cos(a) * r0, c.x + std::sin(a) * r1, c.y - std::cos(a) * r1, major ? 1.6f : 1.f);
    }
    juce::Path track, value;
    track.addCentredArc(c.x, c.y, r, r, 0, start, end, true);
    g.setColour(juce::Colour(0xff1b2029));
    g.strokePath(track, juce::PathStrokeType(4.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (v > 0.001f) {
        value.addCentredArc(c.x, c.y, r, r, 0, start, angle, true);
        const auto p0 = c.getPointOnCircumference(r, start), p1 = c.getPointOnCircumference(r, angle);
        for (int i = 3; i >= 1; --i) {
            g.setGradientFill(juce::ColourGradient(kViolet.withAlpha(0.07f), p0.x, p0.y, kCyan.withAlpha(0.12f), p1.x, p1.y, false));
            g.strokePath(value, juce::PathStrokeType(4.f + 5.f * (float)i, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        g.setGradientFill(juce::ColourGradient(kViolet, p0.x, p0.y, kCyan, p1.x, p1.y, false));
        g.strokePath(value, juce::PathStrokeType(4.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    const auto dot = c.getPointOnCircumference(r, angle);
    g.setColour(kCyan.withAlpha(0.35f));
    g.fillEllipse(dot.x - 11.f, dot.y - 11.f, 22.f, 22.f);
    g.setColour(juce::Colours::white);
    g.fillEllipse(dot.x - 6.f, dot.y - 6.f, 12.f, 12.f);
}

void TypeRow::paint(juce::Graphics& g) {
    const auto b = getLocalBounds().toFloat();
    if (selected_) g.fillAll(kSelected);
    else if (isMouseOver()) g.fillAll(juce::Colours::white.withAlpha(0.025f));
    g.setColour(kLine);
    g.drawHorizontalLine(getHeight() - 1, 0.f, b.getWidth());
    g.setColour(kCyan);
    g.fillEllipse(24.f, b.getCentreY() - 3.5f, 7.f, 7.f);
    g.setColour(kInk);
    g.setFont(fonts_.geist(15.5f, true));
    g.drawText(title_, 46, 8, getWidth() - 90, 22, juce::Justification::left);
    g.setColour(kText.withAlpha(0.75f));
    g.setFont(fonts_.geist(13.5f));
    g.drawText(detail_, 46, 28, getWidth() - 90, 20, juce::Justification::left);
    if (selected_) {
        const float cx = b.getWidth() - 34.f, cy = b.getCentreY();
        g.setColour(kCyan);
        g.fillEllipse(cx - 9.f, cy - 9.f, 18.f, 18.f);
        juce::Path tick;
        tick.startNewSubPath(cx - 4.f, cy);
        tick.lineTo(cx - 1.f, cy + 3.f);
        tick.lineTo(cx + 4.5f, cy - 3.5f);
        g.setColour(kBg);
        g.strokePath(tick, juce::PathStrokeType(2.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

Editor::Editor(Processor& p)
    : AudioProcessorEditor(p), processor_(p), dial_(fonts_, p.outputLevel) {
    setLookAndFeel(&look_);
    addAndMakeVisible(dial_);
    dialAttach_ = std::make_unique<Attachment>(p.state, "intensity", dial_);

    for (auto* s : { &mix_, &output_ }) {
        s->setSliderStyle(juce::Slider::LinearHorizontal);
        s->setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
        addAndMakeVisible(*s);
    }
    mixAttach_ = std::make_unique<Attachment>(p.state, "mix", mix_);
    outputAttach_ = std::make_unique<Attachment>(p.state, "output", output_);
    for (auto* s : { &mix_, &output_ }) s->onValueChange = [this] { repaint(0, kHeight - 110, kSide, 110); };
    dial_.onValueChange = [this] { repaint(kSide, kSplit, kWidth - kSide, kHeight - kSplit); };

    for (int i = 0; i < 3; ++i) {
        rows_[i] = std::make_unique<TypeRow>(fonts_, kTypes[i][0], kTypes[i][1]);
        rows_[i]->onClick = [this, i] { setType(i); };
        addAndMakeVisible(*rows_[i]);
    }
    link_.setFont(fonts_.geist(13.f), false, juce::Justification::centredRight);
    link_.setColour(juce::HyperlinkButton::textColourId, kMuted);
    addAndMakeVisible(link_);

    setSize(kWidth, kHeight);
    type_ = -1;
    timerCallback();
    startTimerHz(30);
}

Editor::~Editor() { setLookAndFeel(nullptr); }

void Editor::setType(int t) {
    if (auto* param = processor_.state.getParameter("type"))
        param->setValueNotifyingHost(param->convertTo0to1((float)t));
}

void Editor::timerCallback() {
    const int t = juce::roundToInt(processor_.state.getRawParameterValue("type")->load());
    if (t != type_) {
        type_ = t;
        for (int i = 0; i < 3; ++i) rows_[i]->setSelected(i == type_);
        repaint();
    }
    dial_.tick();
}

void Editor::paint(juce::Graphics& g) {
    g.fillAll(kBg);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff11222c), 0, 0, juce::Colour(0xff0d141b), 0, (float)kHeader, false));
    g.fillRect(0, 0, kWidth, kHeader);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff0f1a22), (float)(kSide + kWidth) * 0.5f, (float)kHeader + 160.f,
                                           kBg, (float)kWidth, (float)kHeader, true));
    g.fillRect(kSide, kHeader, kWidth - kSide, kSplit - kHeader);
    g.setColour(kPanel);
    g.fillRect(0, kHeader, kSide, kHeight - kHeader);
    g.setColour(kLine);
    g.drawHorizontalLine(kHeader, 0.f, (float)kWidth);
    g.drawVerticalLine(kSide, (float)kHeader, (float)kHeight);
    g.drawHorizontalLine(kSplit, (float)kSide, (float)kWidth);

    g.setColour(kInk);
    g.setFont(fonts_.orbitron(25.f));
    g.drawText("SPACE ENHANCER", 24, 0, 300, kHeader, juce::Justification::centredLeft);
    tracked(g, fonts_.orbitron(11.f), "TYPE " + juce::String::charToString((juce::juce_wchar)('A' + type_)),
            318.f, (float)kHeader * 0.5f + 4.f, 2.2f, kMuted);

    tracked(g, fonts_.geist(12.f, true), "CHARACTER", 24.f, (float)kHeader + 32.f, 2.6f, kMuted);
    tracked(g, fonts_.geist(11.5f, true), juce::String::fromUTF8(kTypes[type_][2]), (float)kSide + 22.f,
            (float)kHeader + 28.f, 0.6f, kMuted);

    g.setFont(fonts_.geist(15.f));
    const struct { const char* name; juce::Slider* s; juce::String value; } rows[] = {
        { "Mix", &mix_, juce::String(juce::roundToInt(mix_.getValue() * 100)) + "%" },
        { "Output", &output_, (output_.getValue() > 0.05 ? "+" : "") + juce::String(output_.getValue(), 1) + " dB" },
    };
    for (const auto& row : rows) {
        const auto r = row.s->getBounds();
        g.setColour(kText);
        g.drawText(row.name, 24, r.getY(), 80, r.getHeight(), juce::Justification::centredLeft);
        g.setColour(kInk);
        g.drawText(row.value, r.getRight() + 8, r.getY(), kSide - r.getRight() - 30, r.getHeight(), juce::Justification::centredRight);
    }

    const int pct = juce::roundToInt(dial_.getValue() * 100);
    g.setColour(kInk);
    g.setFont(fonts_.orbitron(54.f));
    g.drawText(juce::String(pct), kSide, kSplit + 34, kWidth - kSide, 64, juce::Justification::centred);
    tracked(g, fonts_.geist(12.5f, true), "INTENSITY", (float)(kSide + (kWidth - kSide) / 2) - 40.f, (float)kSplit + 128.f, 2.6f, kMuted);
}

void Editor::resized() {
    for (int i = 0; i < 3; ++i) rows_[i]->setBounds(0, kHeader + 50 + i * 56, kSide, 56);
    mix_.setBounds(104, kHeight - 104, 84, 36);
    output_.setBounds(104, kHeight - 60, 84, 36);
    dial_.setBounds(kSide + 140, kHeader + 34, kWidth - kSide - 280, kSplit - kHeader - 40);
    link_.setBounds(kWidth - 200, 0, 176, kHeader);
}
