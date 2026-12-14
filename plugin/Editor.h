// Copyright (c) 2026 Timur Maisuradze, SIA SixStarAudio
// SPDX-License-Identifier: MIT
#pragma once

#include "Processor.h"

struct Fonts {
    Fonts();
    juce::Typeface::Ptr display, text, textBold;
    juce::Font orbitron(float size) const { return juce::Font(juce::FontOptions(display).withHeight(size)); }
    juce::Font geist(float size, bool bold = false) const { return juce::Font(juce::FontOptions(bold ? textBold : text).withHeight(size)); }
};

class Look final : public juce::LookAndFeel_V4 {
public:
    explicit Look(const Fonts& f) : fonts_(f) {}
    void drawLinearSlider(juce::Graphics&, int x, int y, int w, int h, float pos, float, float,
                          juce::Slider::SliderStyle, juce::Slider&) override;

private:
    const Fonts& fonts_;
};

// The big INTENSITY control: an arc around a glowing core, dragged up and down.
class Dial final : public juce::Slider {
public:
    Dial(const Fonts& f, std::atomic<float>& level) : fonts_(f), level_(level) {
        setSliderStyle(RotaryVerticalDrag);
        setTextBoxStyle(NoTextBox, true, 0, 0);
        setMouseDragSensitivity(220);
    }
    void paint(juce::Graphics&) override;
    void tick() { phase_ += 0.004f; glow_ += (level_.load() - glow_) * 0.25f; repaint(); }

private:
    const Fonts& fonts_;
    std::atomic<float>& level_;
    float phase_ = 0.f, glow_ = 0.f;
};

class TypeRow final : public juce::Component {
public:
    TypeRow(const Fonts& f, juce::String title, juce::String detail) : fonts_(f), title_(title), detail_(detail) {}
    void paint(juce::Graphics&) override;
    void mouseUp(const juce::MouseEvent&) override { if (onClick) onClick(); }
    void mouseEnter(const juce::MouseEvent&) override { repaint(); }
    void mouseExit(const juce::MouseEvent&) override { repaint(); }
    void setSelected(bool s) { if (s != selected_) { selected_ = s; repaint(); } }
    std::function<void()> onClick;

private:
    const Fonts& fonts_;
    juce::String title_, detail_;
    bool selected_ = false;
};

class Editor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit Editor(Processor&);
    ~Editor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;

    Processor& processor_;
    Fonts fonts_;
    Look look_ { fonts_ };
    Dial dial_;
    juce::Slider mix_, output_;
    std::unique_ptr<TypeRow> rows_[3];
    std::unique_ptr<Attachment> dialAttach_, mixAttach_, outputAttach_;
    juce::HyperlinkButton link_ { "sixstaraudio.com", juce::URL("https://sixstaraudio.com/free-vst-plugins") };
    int type_ = 0;

    void timerCallback() override;
    void setType(int t);
};
