#pragma once
#include <array>
#include "PluginProcessor.h"

class NIQSTARCHAINAIEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit NIQSTARCHAINAIEditor(NIQSTARCHAINAIProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    void setupSlider(juce::Slider&, juce::Label&, const juce::String&);
    void scanInstalledPlugins();
    void askLocalAI();
    void askAI();
    void applyAISettings(const juce::var& settings);
    void applyPreset(int presetId);
    void loadPresetPlugins(int presetId);
    void populateRack(const juce::Array<juce::PluginDescription>& descriptions);
    void syncRackPluginIndices();
    void rebuildRack();
    void moveRackSlot(int from, int to);
    void saveChainPreset();
    void loadChainPreset();
    bool updatingRack = false;
    bool rackBuildPending = false;
    juce::String pendingChainTweak;
    static constexpr int rackSlots = 10;
    std::array<juce::ComboBox, rackSlots> rackSelectors;
    std::array<juce::ToggleButton, rackSlots> rackBypass;
    std::array<juce::TextButton, rackSlots> rackOpen;
    std::array<int, rackSlots> rackPluginIndices {};
    std::array<juce::TextButton, rackSlots> rackUp, rackDown;
    NIQSTARCHAINAIProcessor& processor;
    juce::Label title, subtitle, brand, aiStatus, presetLabel, inputMeter;
    juce::ComboBox presetBox;
    juce::TextEditor aiPrompt;
    juce::TextButton aiSend { "APLICAR IA" };
    juce::TextButton autoMixButton { "MEZCLA MI VOZ" };
    void runAutoMix();
    juce::TextButton scanButton { "ESCANEAR VST3" };
    juce::TextButton inventoryButton { "VER PLUGINS" };
    juce::TextButton saveChainButton { "GUARDAR CADENA" };
    juce::TextButton loadChainButton { "CARGAR CADENA" };
    juce::TextEditor pluginInventory;
    juce::KnownPluginList knownPlugins;
    juce::Slider input, hpf, loweq, presence, threshold, ratio, saturation, reverb, delay, output;
    juce::Label inputLabel, hpfLabel, loweqLabel, presenceLabel, thresholdLabel, ratioLabel,
                saturationLabel, reverbLabel, delayLabel, outputLabel;
    std::unique_ptr<Attachment> aInput, aHpf, aLoweq, aPresence, aThreshold, aRatio,
                                aSaturation, aReverb, aDelay, aOutput;
};
