#pragma once
#include "PluginProcessor.h"
class NIQSTARCHAINAIEditor : public juce::AudioProcessorEditor {
public:
    explicit NIQSTARCHAINAIEditor(NIQSTARCHAINAIProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    NIQSTARCHAINAIProcessor& processor;
    juce::Slider input, threshold, ratio, reverb, output;
    juce::Label title;
    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<Attachment> aInput, aThreshold, aRatio, aReverb, aOutput;
    void setupSlider(juce::Slider&, const juce::String&);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NIQSTARCHAINAIEditor)
};
