#include "PluginEditor.h"

NIQSTARCHAINAIEditor::NIQSTARCHAINAIEditor(NIQSTARCHAINAIProcessor& p)
    : AudioProcessorEditor(&p), processor(p) {
    setSize(860, 500);
    title.setText("NIQ STAR CHAIN AI", juce::dontSendNotification);
    title.setFont(juce::Font(juce::FontOptions(27.0f, juce::Font::bold)));
    title.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(title);

    brand.setText("DOBLE N RECORDS", juce::dontSendNotification);
    brand.setFont(juce::Font(juce::FontOptions(12.0f, juce::Font::bold)));
    brand.setColour(juce::Label::textColourId, juce::Colour(0, 220, 195));
    brand.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(brand);

    subtitle.setText("VOCAL STUDIO  |  INPUT  •  TONE  •  DYNAMICS  •  SPACE", juce::dontSendNotification);
    subtitle.setFont(juce::Font(juce::FontOptions(12.0f)));
    subtitle.setColour(juce::Label::textColourId, juce::Colour(150, 170, 185));
    subtitle.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(subtitle);

    setupSlider(input, inputLabel, "INPUT");
    setupSlider(hpf, hpfLabel, "HPF");
    setupSlider(loweq, loweqLabel, "LOW EQ");
    setupSlider(presence, presenceLabel, "PRESENCE");
    setupSlider(threshold, thresholdLabel, "THRESHOLD");
    setupSlider(ratio, ratioLabel, "RATIO");
    setupSlider(saturation, saturationLabel, "SATURATION");
    setupSlider(reverb, reverbLabel, "REVERB");
    setupSlider(delay, delayLabel, "DELAY");
    setupSlider(output, outputLabel, "OUTPUT");

    auto& v = processor.parameters;
    aInput = std::make_unique<Attachment>(v, "input", input);
    aHpf = std::make_unique<Attachment>(v, "hpf", hpf);
    aLoweq = std::make_unique<Attachment>(v, "loweq", loweq);
    aPresence = std::make_unique<Attachment>(v, "presence", presence);
    aThreshold = std::make_unique<Attachment>(v, "threshold", threshold);
    aRatio = std::make_unique<Attachment>(v, "ratio", ratio);
    aSaturation = std::make_unique<Attachment>(v, "saturation", saturation);
    aReverb = std::make_unique<Attachment>(v, "reverb", reverb);
    aDelay = std::make_unique<Attachment>(v, "delay", delay);
    aOutput = std::make_unique<Attachment>(v, "output", output);
}

void NIQSTARCHAINAIEditor::setupSlider(juce::Slider& slider, juce::Label& label, const juce::String& name) {
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 66, 19);
    slider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0, 210, 190));
    slider.setColour(juce::Slider::thumbColourId, juce::Colour(235, 245, 250));
    addAndMakeVisible(slider);
    label.setText(name, juce::dontSendNotification);
    label.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    label.setColour(juce::Label::textColourId, juce::Colour(190, 210, 220));
    label.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(label);
}

void NIQSTARCHAINAIEditor::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour(12, 17, 26));
    g.setColour(juce::Colour(0, 210, 190));
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(8.0f), 14.0f, 2.0f);
    g.setColour(juce::Colour(20, 29, 42));
    g.fillRoundedRectangle(juce::Rectangle<float>(18.0f, 82.0f, (float) getWidth() - 36.0f, (float) getHeight() - 100.0f), 10.0f);
    g.setColour(juce::Colour(0, 210, 190));
    g.drawFittedText("VOCAL PROCESSING CHAIN", 24, 66, getWidth() - 48, 18, juce::Justification::centred, 1);
}

void NIQSTARCHAINAIEditor::resized() {
    title.setBounds(20, 12, getWidth() - 40, 34);
    brand.setBounds(getWidth() - 205, 13, 175, 22);
    subtitle.setBounds(20, 43, getWidth() - 40, 20);
    juce::Slider* sliders[] = { &input, &hpf, &loweq, &presence, &threshold,
                                &ratio, &saturation, &reverb, &delay, &output };
    juce::Label* labels[] = { &inputLabel, &hpfLabel, &loweqLabel, &presenceLabel, &thresholdLabel,
                              &ratioLabel, &saturationLabel, &reverbLabel, &delayLabel, &outputLabel };
    const int margin = 28;
    const int gap = 8;
    const int cellW = (getWidth() - margin * 2 - gap * 4) / 5;
    const int cellH = 184;
    for (int i = 0; i < 10; ++i) {
        const int row = i / 5;
        const int col = i % 5;
        const int x = margin + col * (cellW + gap);
        const int y = 104 + row * 184;
        labels[i]->setBounds(x, y, cellW, 22);
        sliders[i]->setBounds(x + 2, y + 22, cellW - 4, cellH - 24);
    }
}
