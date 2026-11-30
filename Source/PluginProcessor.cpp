#include "PluginProcessor.h"
#include "PluginEditor.h"

NIQSTARCHAINAIProcessor::NIQSTARCHAINAIProcessor()
: AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true).withOutput("Output", juce::AudioChannelSet::stereo(), true)),
  parameters(*this, nullptr, "PARAMETERS", createParameters()) {}

juce::AudioProcessorValueTreeState::ParameterLayout NIQSTARCHAINAIProcessor::createParameters() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    p.push_back(std::make_unique<juce::AudioParameterFloat>("input", "Input", juce::NormalisableRange<float>(-24.f, 24.f, .1f), 0.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("threshold", "Threshold", juce::NormalisableRange<float>(-60.f, 0.f, .1f), -18.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("ratio", "Ratio", juce::NormalisableRange<float>(1.f, 12.f, .1f), 3.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("reverb", "Reverb", juce::NormalisableRange<float>(0.f, 1.f, .01f), .12f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("output", "Output", juce::NormalisableRange<float>(-24.f, 12.f, .1f), 0.f));
    return { p.begin(), p.end() };
}
void NIQSTARCHAINAIProcessor::prepareToPlay(double sr, int block) {
    juce::dsp::ProcessSpec spec{ sr, (juce::uint32)block, (juce::uint32)getTotalNumOutputChannels() };
    chain.prepare(spec);
    chain.get<0>().setRampDurationSeconds(.02);
    chain.get<1>().coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass(sr, 80.0);
    chain.get<2>().setAttack(10.f); chain.get<2>().setRelease(100.f);
}
void NIQSTARCHAINAIProcessor::releaseResources() {}
void NIQSTARCHAINAIProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    auto in = parameters.getRawParameterValue("input")->load();
    auto th = parameters.getRawParameterValue("threshold")->load();
    auto ratio = parameters.getRawParameterValue("ratio")->load();
    auto wet = parameters.getRawParameterValue("reverb")->load();
    auto out = parameters.getRawParameterValue("output")->load();
    chain.get<0>().setGainDecibels(in + out);
    chain.get<2>().setThreshold(th); chain.get<2>().setRatio(ratio);
    juce::dsp::Reverb::Parameters rp; rp.roomSize=.45f; rp.damping=.55f; rp.wetLevel=wet*.35f; rp.dryLevel=1.f-wet*.2f; rp.width=1.f;
    chain.get<3>().setParameters(rp);
    juce::dsp::AudioBlock<float> audioBlock(buffer);
    chain.process(juce::dsp::ProcessContextReplacing<float>(audioBlock));
}
juce::AudioProcessorEditor* NIQSTARCHAINAIProcessor::createEditor() { return new NIQSTARCHAINAIEditor(*this); }
void NIQSTARCHAINAIProcessor::getStateInformation(juce::MemoryBlock& dest) { auto state=parameters.copyState(); std::unique_ptr<juce::XmlElement> xml(state.createXml()); copyXmlToBinary(*xml,dest); }
void NIQSTARCHAINAIProcessor::setStateInformation(const void* data,int size) { std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data,size)); if(xml && xml->hasTagName(parameters.state.getType())) parameters.replaceState(juce::ValueTree::fromXml(*xml)); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new NIQSTARCHAINAIProcessor(); }
