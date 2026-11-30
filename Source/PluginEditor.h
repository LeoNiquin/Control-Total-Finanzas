#pragma once
#include "PluginProcessor.h"

class NIQSTARCHAINAIEditor : public juce::AudioProcessorEditor {
public:
    explicit NIQSTARCHAINAIEditor(NIQSTARCHAINAIProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    void setupSlider(juce::Slider&, juce::Label&, const juce::String&);
    NIQSTARCHAINAIProcessor& processor;
    juce::Label title, subtitle, brand;
    juce::Slider input, hpf, loweq, presence, threshold, ratio, saturation, reverb, delay, output;
    juce::Label inputLabel, hpfLabel, loweqLabel, presenceLabel, thresholdLabel, ratioLabel,
                saturationLabel, reverbLabel, delayLabel, outputLabel;
    std::unique_ptr<Attachment> aInput, aHpf, aLoweq, aPresence, aThreshold, aRatio,
                                aSaturation, aReverb, aDelay, aOutput;
};
