// Copyright (c) 2026 Timur Maisuradze, SIA SixStarAudio
// SPDX-License-Identifier: MIT
#include "Processor.h"
#include "Editor.h"

namespace {

juce::AudioProcessorValueTreeState::ParameterLayout layout() {
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    l.add(std::make_unique<AudioParameterFloat>(ParameterID { "intensity", 1 }, "Intensity",
                                                NormalisableRange<float>(0.f, 1.f), 0.2f,
                                                AudioParameterFloatAttributes().withStringFromValueFunction(
                                                    [](float v, int) { return String(juce::roundToInt(v * 100)) + "%"; })));
    l.add(std::make_unique<AudioParameterChoice>(ParameterID { "type", 1 }, "Type", StringArray { "A", "B", "C" }, 0));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID { "mix", 1 }, "Mix", NormalisableRange<float>(0.f, 1.f), 1.f,
                                                AudioParameterFloatAttributes().withStringFromValueFunction(
                                                    [](float v, int) { return String(juce::roundToInt(v * 100)) + "%"; })));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID { "output", 1 }, "Output", NormalisableRange<float>(-12.f, 12.f), 0.f,
                                                AudioParameterFloatAttributes().withStringFromValueFunction(
                                                    [](float v, int) { return (v > 0 ? "+" : "") + String(v, 1) + " dB"; })));
    return l;
}

} // namespace

Processor::Processor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      state(*this, nullptr, "SpaceEnhancer", layout()) {
    intensity_ = state.getRawParameterValue("intensity");
    type_ = state.getRawParameterValue("type");
    mix_ = state.getRawParameterValue("mix");
    output_ = state.getRawParameterValue("output");
}

bool Processor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    const auto out = layouts.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono())
        && layouts.getMainInputChannelSet() == out;
}

void Processor::prepareToPlay(double sampleRate, int maxBlock) {
    mono_.assign((size_t)juce::jmax(1, maxBlock), 0.f);
    dsp_ = {};
    dsp_.setSampleRate((float)sampleRate);
    lastType_ = -1;
    lastIntensity_ = -1.f;
}

void Processor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    const int type = juce::roundToInt(type_->load());
    const float intensity = intensity_->load();
    if (type != lastType_) dsp_.setType((space_enhancer::Type)(lastType_ = type));
    if (intensity != lastIntensity_) dsp_.setIntensity(lastIntensity_ = intensity);
    dsp_.setMix(mix_->load());
    dsp_.setOutputDb(output_->load());

    const int n = buffer.getNumSamples();
    float* left = buffer.getWritePointer(0);
    if (buffer.getNumChannels() > 1) {
        dsp_.process(left, buffer.getWritePointer(1), n);
    } else {
        if ((int)mono_.size() < n) mono_.resize((size_t)n);
        std::copy(left, left + n, mono_.begin());
        dsp_.process(left, mono_.data(), n);
    }
    outputLevel = dsp_.outputLevel();
    gainReduction = dsp_.gainReductionDb();
}

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor(*this); }

void Processor::getStateInformation(juce::MemoryBlock& data) {
    if (auto xml = state.copyState().createXml()) copyXmlToBinary(*xml, data);
}

void Processor::setStateInformation(const void* data, int size) {
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(state.state.getType())) state.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processor(); }
