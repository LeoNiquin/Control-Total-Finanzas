#pragma once
#include <JuceHeader.h>
#include <juce_dsp/juce_dsp.h>
#include <array>

class NIQSTARCHAINAIProcessor : public juce::AudioProcessor {
public:
    NIQSTARCHAINAIProcessor();
    ~NIQSTARCHAINAIProcessor() override = default;
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "NIQ STAR CHAIN AI"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    void setCurrentPresetId(int id) noexcept { currentPresetId.store(juce::jlimit(1, 15, id)); }
    int getCurrentPresetId() const noexcept { return currentPresetId.load(); }
    float getInputRmsDb() const noexcept { return inputRmsDb.load(); }
    float getInputPeakDb() const noexcept { return inputPeakDb.load(); }
    float getInputClipPercent() const noexcept { return inputClipPercent.load(); }
    float getInputCrestFactorDb() const noexcept { return inputCrestFactorDb.load(); }
    juce::String loadExternalPluginChain(const juce::Array<juce::PluginDescription>& descriptions, int presetId,
                                         const juce::Array<bool>& enabled = {}, const juce::Array<juce::String>& pluginStates = {});
    juce::String getExternalPluginStateBase64(int slot);
    juce::Array<juce::PluginDescription> getExternalPluginDescriptions();
    bool getExternalPluginEnabled(int slot);
    bool openExternalPluginEditor(int slot);
    juce::String applyExternalChainTweak(const juce::String& request);
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameters();

private:
    using Filter = juce::dsp::IIR::Filter<float>;
    juce::dsp::ProcessorChain<
        juce::dsp::Gain<float>,
        Filter,
        Filter,
        Filter,
        juce::dsp::Compressor<float>,
        juce::dsp::Reverb
    > chain;

    juce::dsp::Gain<float> outputGain;
    juce::dsp::Limiter<float> outputLimiter;
    juce::AudioBuffer<float> delayBuffer;
    int delayWritePosition = 0;
    float lastHpfHz = -1.0f;
    float lastLowDb = 999.0f;
    float lastPresenceDb = 999.0f;
    double currentSampleRate = 44100.0;
    int currentBlockSize = 512;
    juce::AudioPluginFormatManager externalFormatManager;
    juce::CriticalSection externalPluginLock;
    std::vector<std::unique_ptr<juce::AudioPluginInstance>> externalPlugins;
    std::vector<bool> externalPluginEnabled;
    std::array<std::unique_ptr<juce::DocumentWindow>, 10> pluginEditorWindows;
    std::atomic<int> currentPresetId { 1 };
    std::atomic<float> inputRmsDb { -60.0f };
    std::atomic<float> inputPeakDb { -60.0f };
    std::atomic<float> inputClipPercent { 0.0f };
    std::atomic<float> inputCrestFactorDb { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NIQSTARCHAINAIProcessor)
};
