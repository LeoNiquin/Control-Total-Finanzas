#pragma once
#include "PluginProcessor.h"

class NIQSTARCHAINAIEditor : public juce::AudioProcessorEditor {
public:
    explicit NIQSTARCHAINAIEditor(NIQSTARCHAINAIProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    void setupSlider(juce::Slider&, const juce::String&);
    NIQSTARCHAINAIProcessor& processor;
    juce::Label title;
    juce::Slider input, threshold, ratio, reverb, output;
    std::unique_ptr<Attachment> aInput, aThreshold, aRatio, aReverb, aOutput;
};
