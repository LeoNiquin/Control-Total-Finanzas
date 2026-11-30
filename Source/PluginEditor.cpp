#include "PluginEditor.h"

NIQSTARCHAINAIEditor::NIQSTARCHAINAIEditor(NIQSTARCHAINAIProcessor& p): AudioProcessorEditor(&p), processor(p) {
    setSize(620,360); title.setText("NIQ STAR CHAIN AI", juce::dontSendNotification); title.setFont(juce::Font(juce::FontOptions(26.f,juce::Font::bold))); title.setJustificationType(juce::Justification::centred); addAndMakeVisible(title);
    setupSlider(input,"INPUT dB"); setupSlider(threshold,"THRESHOLD"); setupSlider(ratio,"RATIO"); setupSlider(reverb,"REVERB"); setupSlider(output,"OUTPUT dB");
    auto& v=processor.parameters; aInput=std::make_unique<Attachment>(v,"input",input); aThreshold=std::make_unique<Attachment>(v,"threshold",threshold); aRatio=std::make_unique<Attachment>(v,"ratio",ratio); aReverb=std::make_unique<Attachment>(v,"reverb",reverb); aOutput=std::make_unique<Attachment>(v,"output",output);
}
void NIQSTARCHAINAIEditor::setupSlider(juce::Slider& s,const juce::String& name){ s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,72,20); s.setName(name); addAndMakeVisible(s); }
void NIQSTARCHAINAIEditor::paint(juce::Graphics& g){ g.fillAll(juce::Colour(18,22,31)); g.setColour(juce::Colour(0,210,190)); g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(8),14.f); g.setColour(juce::Colour(18,22,31)); g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(11),12.f); g.setColour(juce::Colour(0,210,190)); g.drawFittedText("VOCAL PROCESSOR  •  VST3", 20,48,getWidth()-40,22,juce::Justification::centred,1); }
void NIQSTARCHAINAIEditor::resized(){ title.setBounds(20,12,getWidth()-40,34); juce::Component* c[]={&input,&threshold,&ratio,&reverb,&output}; int w=(getWidth()-40)/5; for(int i=0;i<5;++i)c[i]->setBounds(20+i*w,100,w-8,190); }
