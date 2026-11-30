#include "PluginEditor.h"

NIQSTARCHAINAIEditor::NIQSTARCHAINAIEditor(NIQSTARCHAINAIProcessor& p)
    : AudioProcessorEditor(&p), processor(p) {
    setSize(900, 620);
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

    presetLabel.setText("PRESETS DE VOZ", juce::dontSendNotification);
    presetLabel.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    presetLabel.setColour(juce::Label::textColourId, juce::Colour(0, 210, 190));
    addAndMakeVisible(presetLabel);
    presetBox.addItem("Selecciona un preset...", 1);
    presetBox.addItem("Balada pop romantica - inspirado en Luis Fonsi", 2);
    presetBox.addItem("Reggaeton urbano - Daddy Yankee", 3);
    presetBox.addItem("Reggaeton melodico - Farruko", 4);
    presetBox.addItem("Bachata romantica - inspirado en Romeo Santos", 5);
    presetBox.addItem("Cumbia peruana - Agua Marina", 6);
    presetBox.addItem("EDM vocal - inspirado en Alan Walker", 7);
    presetBox.addItem("Huayno peruano cajamarquino", 8);
    presetBox.addItem("Salay peruano", 9);
    presetBox.addItem("Voz limpia de estudio", 10);
    presetBox.addItem("Cumbia sureña femenina - inspirado en Dulce Yoriana", 11);
    presetBox.setSelectedId(1, juce::dontSendNotification);
    presetBox.onChange = [this] { applyPreset(presetBox.getSelectedId()); };
    addAndMakeVisible(presetBox);

    aiPrompt.setMultiLine(false);
    aiPrompt.setReturnKeyStartsNewLine(false);
    aiPrompt.setTextToShowWhenEmpty("Ej.: mejora mi voz para una balada romantica...", juce::Colour(125, 145, 160));
    aiPrompt.setColour(juce::TextEditor::backgroundColourId, juce::Colour(10, 16, 25));
    aiPrompt.setColour(juce::TextEditor::textColourId, juce::Colours::white);
    aiPrompt.setColour(juce::TextEditor::outlineColourId, juce::Colour(0, 150, 140));
    addAndMakeVisible(aiPrompt);

    aiSend.setColour(juce::TextButton::buttonColourId, juce::Colour(0, 135, 125));
    aiSend.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    aiSend.onClick = [this] { askLocalAI(); };
    addAndMakeVisible(aiSend);

    aiStatus.setText("IA LOCAL: requiere Ollama instalado y el modelo llama3.2.", juce::dontSendNotification);
    aiStatus.setFont(juce::Font(juce::FontOptions(11.0f)));
    aiStatus.setColour(juce::Label::textColourId, juce::Colour(145, 170, 185));
    addAndMakeVisible(aiStatus);
}

void NIQSTARCHAINAIEditor::askLocalAI() {
    const auto prompt = aiPrompt.getText().trim();
    if (prompt.isEmpty()) {
        aiStatus.setText("Escribe que quieres mejorar en tu voz.", juce::dontSendNotification);
        return;
    }

    aiSend.setEnabled(false);
    aiStatus.setText("Consultando IA local...", juce::dontSendNotification);
    juce::Component::SafePointer<NIQSTARCHAINAIEditor> safeThis(this);

    juce::Thread::launch([safeThis, prompt]() {
        juce::String error;
        juce::DynamicObject::Ptr request = new juce::DynamicObject();
        request->setProperty("model", "llama3.2");
        request->setProperty("stream", false);
        request->setProperty("format", "json");
        request->setProperty("prompt",
            "Eres un ingeniero de mezcla vocal. Responde SOLO un objeto JSON con claves numericas: "
            "input (-24 a 24), hpf (40 a 180), loweq (-12 a 12), presence (-12 a 12), "
            "threshold (-60 a 0), ratio (1 a 12), saturation (0 a 1), reverb (0 a 1), "
            "delay (0 a 1), output (-24 a 12), y una clave advice con una explicacion breve en espanol. "
            "Ajusta de forma moderada y segura estos parametros segun esta solicitud: " + prompt);

        const auto body = juce::JSON::toString(juce::var(request.get()));
        juce::URL url("http://127.0.0.1:11434/api/generate");
        auto options = juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
                           .withConnectionTimeoutMs(12000)
                           .withHttpRequestCmd("POST")
                           .withExtraHeaders("Content-Type: application/json");
        auto stream = url.withPOSTData(body).createInputStream(options);

        if (stream == nullptr) {
            error = "No conecta con Ollama. Instala/abre Ollama y descarga llama3.2.";
        } else {
            const auto responseText = stream->readEntireStreamAsString();
            const auto envelope = juce::JSON::parse(responseText);
            if (envelope.isObject()) {
                const auto generated = envelope.getProperty("response", {}).toString();
                const auto settings = juce::JSON::parse(generated);
                if (settings.isObject()) {
                    juce::MessageManager::callAsync([safeThis, settings]() {
                        if (safeThis != nullptr) {
                            safeThis->applyAISettings(settings);
                            safeThis->aiSend.setEnabled(true);
                        }
                    });
                    return;
                }
                error = "La IA no devolvio ajustes validos. Intenta otra vez.";
            } else {
                error = "Respuesta no valida. Comprueba que llama3.2 este instalado.";
            }
        }

        juce::MessageManager::callAsync([safeThis, error]() {
            if (safeThis != nullptr) {
                safeThis->aiStatus.setText(error, juce::dontSendNotification);
                safeThis->aiSend.setEnabled(true);
            }
        });
    });
}

void NIQSTARCHAINAIEditor::applyAISettings(const juce::var& settings) {
    const juce::String ids[] = { "input", "hpf", "loweq", "presence", "threshold",
                                 "ratio", "saturation", "reverb", "delay", "output" };
    for (const auto& id : ids) {
        auto* parameter = processor.parameters.getParameter(id);
        if (parameter == nullptr)
            continue;
        const auto value = settings.getProperty(id, juce::var());
        if (value.isVoid() || (!value.isDouble() && !value.isInt()))
            continue;
        const auto normalised = parameter->getNormalisableRange().convertTo0to1((float) value);
        parameter->setValueNotifyingHost(normalised);
    }
    const auto advice = settings.getProperty("advice", "Ajustes aplicados. Escucha y afina a tu gusto.");
    aiStatus.setText("IA LOCAL: " + advice.toString(), juce::dontSendNotification);
}

void NIQSTARCHAINAIEditor::applyPreset(int presetId) {
    if (presetId <= 1)
        return;
    // Valores iniciales orientativos; no son replicas exactas de mezclas comerciales.
    const float presets[][10] = {
        { 0.0f, 85.0f, 1.0f, 2.5f, -20.0f, 2.6f, 0.08f, 0.22f, 0.08f, -1.0f }, // Balada pop
        { 1.0f, 95.0f, 1.5f, 3.5f, -16.0f, 3.8f, 0.18f, 0.10f, 0.24f, -1.5f }, // Reggaeton clasico
        { 0.5f, 100.0f, 1.0f, 3.0f, -17.0f, 3.4f, 0.20f, 0.08f, 0.20f, -1.2f }, // Reggaeton melodico
        { 0.0f, 80.0f, 1.5f, 2.2f, -21.0f, 2.5f, 0.06f, 0.28f, 0.12f, -1.0f }, // Bachata
        { 0.0f, 75.0f, 1.8f, 2.0f, -18.0f, 3.0f, 0.12f, 0.18f, 0.12f, -1.0f }, // Cumbia
        { 0.0f, 100.0f, -0.5f, 2.0f, -22.0f, 2.4f, 0.10f, 0.30f, 0.18f, -1.0f }, // EDM
        { 0.0f, 110.0f, 1.2f, 2.8f, -20.0f, 2.8f, 0.08f, 0.24f, 0.10f, -1.0f }, // Huayno
        { 0.0f, 90.0f, 1.0f, 2.4f, -19.0f, 2.7f, 0.10f, 0.20f, 0.14f, -1.0f }, // Salay
        { 0.0f, 80.0f, 0.0f, 1.5f, -18.0f, 2.5f, 0.03f, 0.08f, 0.0f, -1.0f }, // Voz limpia
        { 0.0f, 105.0f, 1.0f, 3.0f, -21.0f, 2.8f, 0.08f, 0.24f, 0.14f, -1.0f } // Cumbia surena femenina
    };
    const juce::String ids[] = { "input", "hpf", "loweq", "presence", "threshold",
                                 "ratio", "saturation", "reverb", "delay", "output" };
    const int row = juce::jlimit(0, 9, presetId - 2);
    for (int i = 0; i < 10; ++i) {
        if (auto* parameter = processor.parameters.getParameter(ids[i])) {
            const auto normalised = parameter->getNormalisableRange().convertTo0to1(presets[row][i]);
            parameter->setValueNotifyingHost(normalised);
        }
    }
    aiStatus.setText("Preset cargado. Ajusta segun tu voz y microfono.", juce::dontSendNotification);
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
    g.setColour(juce::Colour(20, 29, 42));
    g.fillRoundedRectangle(juce::Rectangle<float>(18.0f, (float) getHeight() - 122.0f, (float) getWidth() - 36.0f, 104.0f), 10.0f);
    g.setColour(juce::Colour(0, 210, 190));
    g.drawFittedText("ASISTENTE INTELIGENTE", 30, getHeight() - 116, getWidth() - 60, 18, juce::Justification::centredLeft, 1);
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
    const int cellH = 164;
    for (int i = 0; i < 10; ++i) {
        const int row = i / 5;
        const int col = i % 5;
        const int x = margin + col * (cellW + gap);
        const int y = 118 + row * 164;
        labels[i]->setBounds(x, y, cellW, 22);
        sliders[i]->setBounds(x + 2, y + 22, cellW - 4, cellH - 24);
    }
    presetLabel.setBounds(30, 84, 105, 24);
    presetBox.setBounds(140, 82, getWidth() - 170, 28);
    aiPrompt.setBounds(30, getHeight() - 91, getWidth() - 280, 28);
    aiSend.setBounds(getWidth() - 238, getHeight() - 91, 208, 28);
    aiStatus.setBounds(30, getHeight() - 58, getWidth() - 60, 24);
}
