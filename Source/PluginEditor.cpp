
#include "PluginEditor.h"

namespace {
class NIQMetalKnobLookAndFeel final : public juce::LookAndFeel_V4 {
public:
    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h,
                          float pos, float start, float end, juce::Slider&) override {
        const float s = (float) juce::jmin(w, h) * 0.76f;
        const float cx = x + w * 0.5f, cy = y + h * 0.46f, r = s * 0.5f;
        const float faceR = r * 0.84f, angle = start + pos * (end - start);
        g.setColour(juce::Colours::black.withAlpha(0.58f));
        g.fillEllipse(cx-r+1.5f, cy-r+5.0f, s, s);
        juce::ColourGradient rim(juce::Colour(225,245,248),cx-r,cy-r,
                                 juce::Colour(35,53,68),cx+r,cy+r,false);
        rim.addColour(0.48,juce::Colour(82,112,128));
        g.setGradientFill(rim); g.fillEllipse(cx-r,cy-r,s,s);
        juce::ColourGradient face(juce::Colour(72,91,108),cx,cy-faceR,
                                  juce::Colour(12,20,31),cx,cy+faceR,false);
        face.addColour(0.38,juce::Colour(38,53,68));
        g.setGradientFill(face); g.fillEllipse(cx-faceR,cy-faceR,faceR*2,faceR*2);
        const float ar = r * 0.94f;
        juce::Path track; track.addCentredArc(cx,cy,ar,ar,0,start,end,true);
        g.setColour(juce::Colour(70,91,105).withAlpha(0.9f));
        g.strokePath(track,juce::PathStrokeType(3.2f));
        juce::Path active; active.addCentredArc(cx,cy,ar,ar,0,start,angle,true);
        g.setColour(juce::Colour(0,235,205));
        g.strokePath(active,juce::PathStrokeType(3.8f));
        juce::Path pointer; pointer.addRoundedRectangle(-2.2f,-faceR*0.73f,4.4f,faceR*0.40f,2.0f);
        g.fillPath(pointer,juce::AffineTransform::rotation(angle).translated(cx,cy));
        g.setColour(juce::Colours::white.withAlpha(0.13f));
        g.drawEllipticalArc(cx-faceR*0.68f,cy-faceR*0.70f,faceR*1.36f,faceR*1.36f,
                            juce::MathConstants<float>::pi*1.18f,
                            juce::MathConstants<float>::pi*1.82f,2.0f);
    }
    void drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour& colour,
                              bool highlighted, bool down) override {
        auto r = b.getLocalBounds().toFloat().reduced(1.0f);
        auto base = down ? colour.darker(0.35f) : highlighted ? colour.brighter(0.22f) : colour;
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.fillRoundedRectangle(r.translated(0,2.5f),7.0f);
        juce::ColourGradient grad(base.brighter(0.5f),r.getX(),r.getY(),
                                  base.darker(0.65f),r.getX(),r.getBottom(),false);
        g.setGradientFill(grad); g.fillRoundedRectangle(r,7.0f);
        g.setColour(base.brighter(0.7f).withAlpha(0.65f)); g.drawRoundedRectangle(r,7.0f,1.0f);
    }
};
NIQMetalKnobLookAndFeel& niqMetalLook() { static NIQMetalKnobLookAndFeel look; return look; }
}

NIQSTARCHAINAIEditor::NIQSTARCHAINAIEditor(NIQSTARCHAINAIProcessor& p)
    : AudioProcessorEditor(&p), processor(p) {
    setSize(1000, 720);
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
    presetBox.addItem("Musica cristiana - voz de alabanza", 12);
    presetBox.addItem("Musica cristiana - inspirado en Talento Divino", 13);
    presetBox.addItem("Musica cristiana - inspirado en Rey de Paz", 14);
    presetBox.addItem("Musica cristiana - inspirado en Los Corintios", 15);
    presetBox.setSelectedId(1, juce::dontSendNotification);
    presetBox.onChange = [this] { applyPreset(presetBox.getSelectedId()); };
    addAndMakeVisible(presetBox);

    aiMode.addItem("IA LOCAL", 1);
    aiMode.addItem("IA ONLINE", 2);
    aiMode.setSelectedId(1, juce::dontSendNotification);
    addAndMakeVisible(aiMode);

    apiKey.setMultiLine(false);
    apiKey.setPasswordCharacter(0x2022);
    apiKey.setTextToShowWhenEmpty("API KEY (solo online)", juce::Colour(125, 145, 160));
    apiKey.setColour(juce::TextEditor::backgroundColourId, juce::Colour(10, 16, 25));
    apiKey.setColour(juce::TextEditor::textColourId, juce::Colours::white);
    apiKey.setColour(juce::TextEditor::outlineColourId, juce::Colour(0, 150, 140));
    addAndMakeVisible(apiKey);

    aiPrompt.setMultiLine(false);
    aiPrompt.setReturnKeyStartsNewLine(false);
    aiPrompt.setTextToShowWhenEmpty("Ej.: mejora mi voz para una balada romantica...", juce::Colour(125, 145, 160));
    aiPrompt.setColour(juce::TextEditor::backgroundColourId, juce::Colour(10, 16, 25));
    aiPrompt.setColour(juce::TextEditor::textColourId, juce::Colours::white);
    aiPrompt.setColour(juce::TextEditor::outlineColourId, juce::Colour(0, 150, 140));
    addAndMakeVisible(aiPrompt);

    aiSend.setColour(juce::TextButton::buttonColourId, juce::Colour(0, 135, 125));
    aiSend.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    aiSend.onClick = [this] { askAI(); };
    addAndMakeVisible(aiSend);

    scanButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0, 105, 100));
    scanButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    scanButton.onClick = [this] { scanInstalledPlugins(); };
    addAndMakeVisible(scanButton);

    pluginInventory.setMultiLine(true);
    pluginInventory.setReadOnly(true);
    pluginInventory.setScrollbarsShown(true);
    pluginInventory.setColour(juce::TextEditor::backgroundColourId, juce::Colour(10, 16, 25));
    pluginInventory.setColour(juce::TextEditor::textColourId, juce::Colour(180, 220, 215));
    pluginInventory.setColour(juce::TextEditor::outlineColourId, juce::Colour(0, 120, 115));
    pluginInventory.setText("Plugins VST3 detectados apareceran aqui. Pulsa ESCANEAR VST3.", juce::dontSendNotification);
    addAndMakeVisible(pluginInventory);

    aiStatus.setText("IA local: llama.cpp (sin Ollama). IA online: requiere API key de OpenAI.", juce::dontSendNotification);
    aiStatus.setFont(juce::Font(juce::FontOptions(11.0f)));
    aiStatus.setColour(juce::Label::textColourId, juce::Colour(145, 170, 185));
    addAndMakeVisible(aiStatus);
}


void NIQSTARCHAINAIEditor::scanInstalledPlugins() {
    scanButton.setEnabled(false);
    pluginInventory.setText("Buscando plugins VST3 instalados en Windows...", juce::dontSendNotification);
    juce::Component::SafePointer<NIQSTARCHAINAIEditor> safeThis(this);

    juce::Thread::launch([safeThis]() {
        juce::AudioPluginFormatManager manager;
        manager.addDefaultFormats();
        juce::KnownPluginList discovered;
        juce::String report;
        int total = 0;

        for (int formatIndex = 0; formatIndex < manager.getNumFormats(); ++formatIndex) {
            auto* format = manager.getFormat(formatIndex);
            if (format == nullptr || !format->getName().containsIgnoreCase("VST3"))
                continue;

            juce::FileSearchPath locations = format->getDefaultLocationsToSearch();
            juce::PluginDirectoryScanner scanner(discovered, *format, locations, true,
                juce::File::getSpecialLocation(juce::File::tempDirectory)
                    .getChildFile("NIQ_STAR_CHAIN_AI_ScanDeadMansPedal"));

            juce::String currentFile;
            while (scanner.scanNextFile(true, currentFile)) {}
        }

        auto descriptions = discovered.getTypes();
        total = descriptions.size();
        report << "ESCANEO TERMINADO: " << total << " plugin(s) VST3 encontrados.\n\n";
        for (const auto& desc : descriptions)
            report << desc.name << "  |  " << desc.manufacturerName
                   << "  |  " << desc.category << "\n";

        if (total == 0)
            report << "No se encontraron VST3. Comprueba que esten instalados en las carpetas VST3 de Windows.";

        juce::MessageManager::callAsync([safeThis, report, descriptions]() {
            if (safeThis != nullptr) {
                safeThis->knownPlugins.clear();
                for (const auto& description : descriptions)
                    safeThis->knownPlugins.addType(description);
                safeThis->pluginInventory.setText(report, juce::dontSendNotification);
                safeThis->scanButton.setEnabled(true);
                safeThis->aiStatus.setText("Plugins detectados. Selecciona un preset para intentar cargar su cadena VST3.", juce::dontSendNotification);
            }
        });
    });
}

void NIQSTARCHAINAIEditor::askAI() {
    if (aiMode.getSelectedId() == 2)
        askOnlineAI();
    else
        askLocalAI();
}

void NIQSTARCHAINAIEditor::askLocalAI() {
    const auto prompt = aiPrompt.getText().trim();
    if (prompt.isEmpty()) {
        aiStatus.setText("Escribe que quieres mejorar en tu voz.", juce::dontSendNotification);
        return;
    }

    aiSend.setEnabled(false);
    aiStatus.setText("Conectando con el motor local llama.cpp...", juce::dontSendNotification);
    juce::Component::SafePointer<NIQSTARCHAINAIEditor> safeThis(this);

    juce::Thread::launch([safeThis, prompt]() {
        juce::String error;
        juce::DynamicObject::Ptr request = new juce::DynamicObject();
        request->setProperty("model", "local-model");
        request->setProperty("temperature", 0.2);
        request->setProperty("max_tokens", 512);

        juce::Array<juce::var> messages;
        juce::DynamicObject::Ptr systemMessage = new juce::DynamicObject();
        systemMessage->setProperty("role", "system");
        systemMessage->setProperty("content",
            "Eres un ingeniero profesional de mezcla vocal. Devuelve SOLO un objeto JSON valido con claves numericas: "
            "input (-24 a 24), hpf (40 a 180), loweq (-12 a 12), presence (-12 a 12), "
            "threshold (-60 a 0), ratio (1 a 12), saturation (0 a 1), reverb (0 a 1), "
            "delay (0 a 1), output (-24 a 12), y advice con una explicacion breve en espanol. "
            "Ajusta de forma moderada y segura estos parametros segun la solicitud del usuario.");
        messages.add(juce::var(systemMessage.get()));

        juce::DynamicObject::Ptr userMessage = new juce::DynamicObject();
        userMessage->setProperty("role", "user");
        userMessage->setProperty("content", prompt);
        messages.add(juce::var(userMessage.get()));
        request->setProperty("messages", messages);

        const auto body = juce::JSON::toString(juce::var(request.get()));
        juce::URL url("http://127.0.0.1:8080/v1/chat/completions");
        auto options = juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
                           .withConnectionTimeoutMs(120000)
                           .withHttpRequestCmd("POST")
                           .withExtraHeaders("Content-Type: application/json");
        auto stream = url.withPOSTData(body).createInputStream(options);

        if (stream == nullptr) {
            error = "No conecta con llama.cpp. Inicia llama-server.exe con un modelo GGUF en el puerto 8080.";
        } else {
            const auto responseText = stream->readEntireStreamAsString();
            const auto envelope = juce::JSON::parse(responseText);
            if (envelope.isObject()) {
                const auto choices = envelope.getProperty("choices", {});
                if (choices.isArray() && choices.getArray()->size() > 0) {
                    const auto content = choices.getArray()->getReference(0)
                        .getProperty("message", {}).getProperty("content", {}).toString();
                    const auto settings = juce::JSON::parse(content);
                    if (settings.isObject()) {
                        juce::MessageManager::callAsync([safeThis, settings]() {
                            if (safeThis != nullptr) {
                                safeThis->applyAISettings(settings);
                                safeThis->aiSend.setEnabled(true);
                            }
                        });
                        return;
                    }
                }
                const auto apiError = envelope.getProperty("error", {}).getProperty("message", {}).toString();
                error = apiError.isNotEmpty() ? "llama.cpp: " + apiError
                                              : "La IA local no devolvio JSON valido. Intenta otra vez.";
            } else {
                error = "Respuesta local no valida. Comprueba llama.cpp y el modelo GGUF.";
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

void NIQSTARCHAINAIEditor::askOnlineAI() {
    const auto prompt = aiPrompt.getText().trim();
    const auto key = apiKey.getText().trim();
    if (prompt.isEmpty()) {
        aiStatus.setText("Escribe que quieres mejorar en tu voz.", juce::dontSendNotification);
        return;
    }
    if (key.isEmpty()) {
        aiStatus.setText("Para IA online necesitas pegar tu API key de OpenAI.", juce::dontSendNotification);
        return;
    }
    aiSend.setEnabled(false);
    aiStatus.setText("Consultando IA online...", juce::dontSendNotification);
    juce::Component::SafePointer<NIQSTARCHAINAIEditor> safeThis(this);
    juce::Thread::launch([safeThis, prompt, key]() {
        juce::String error;
        juce::DynamicObject::Ptr request = new juce::DynamicObject();
        request->setProperty("model", "gpt-4o-mini");
        request->setProperty("temperature", 0.2);
        juce::Array<juce::var> messages;
        juce::DynamicObject::Ptr systemMessage = new juce::DynamicObject();
        systemMessage->setProperty("role", "system");
        systemMessage->setProperty("content",
            "Eres un ingeniero de mezcla vocal. Devuelve SOLO JSON valido con claves numericas: "
            "input (-24 a 24), hpf (40 a 180), loweq (-12 a 12), presence (-12 a 12), "
            "threshold (-60 a 0), ratio (1 a 12), saturation (0 a 1), reverb (0 a 1), "
            "delay (0 a 1), output (-24 a 12), y advice con una explicacion breve en espanol. "
            "Ajusta moderadamente los parametros para la peticion del usuario.");
        messages.add(juce::var(systemMessage.get()));
        juce::DynamicObject::Ptr userMessage = new juce::DynamicObject();
        userMessage->setProperty("role", "user");
        userMessage->setProperty("content", prompt);
        messages.add(juce::var(userMessage.get()));
        request->setProperty("messages", messages);
        const auto body = juce::JSON::toString(juce::var(request.get()));
        juce::URL url("https://api.openai.com/v1/chat/completions");
        auto options = juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
                           .withConnectionTimeoutMs(20000)
                           .withHttpRequestCmd("POST")
                           .withExtraHeaders("Content-Type: application/json\r\nAuthorization: Bearer " + key);
        auto stream = url.withPOSTData(body).createInputStream(options);
        if (stream == nullptr) {
            error = "No se pudo conectar. Revisa Internet y tu API key.";
        } else {
            const auto responseText = stream->readEntireStreamAsString();
            const auto envelope = juce::JSON::parse(responseText);
            if (envelope.isObject()) {
                const auto choices = envelope.getProperty("choices", {});
                if (choices.isArray() && choices.getArray()->size() > 0) {
                    const auto content = choices.getArray()->getReference(0)
                        .getProperty("message", {}).getProperty("content", {}).toString();
                    auto settings = juce::JSON::parse(content);
                    if (settings.isObject()) {
                        juce::MessageManager::callAsync([safeThis, settings]() {
                            if (safeThis != nullptr) {
                                safeThis->applyAISettings(settings);
                                safeThis->aiSend.setEnabled(true);
                            }
                        });
                        return;
                    }
                }
                const auto apiError = envelope.getProperty("error", {}).getProperty("message", {}).toString();
                error = apiError.isNotEmpty() ? "OpenAI: " + apiError : "La IA online devolvio una respuesta no valida.";
            } else {
                error = "Respuesta online no valida. Revisa tu API key.";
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
    aiStatus.setText(advice.toString(), juce::dontSendNotification);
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
        { 0.0f, 105.0f, 1.0f, 3.0f, -21.0f, 2.8f, 0.08f, 0.24f, 0.14f, -1.0f }, // Cumbia surena femenina
        { 0.0f, 85.0f, 0.5f, 2.2f, -20.0f, 2.6f, 0.04f, 0.32f, 0.10f, -1.0f }, // Musica cristiana - voz de alabanza
        { 0.0f, 90.0f, 0.8f, 2.4f, -20.0f, 2.8f, 0.05f, 0.30f, 0.12f, -1.0f }, // Talento Divino - inspiracion cristiana
        { 0.0f, 80.0f, 0.3f, 2.0f, -21.0f, 2.5f, 0.03f, 0.36f, 0.08f, -1.0f }, // Rey de Paz - inspiracion cristiana
        { 0.0f, 95.0f, 0.7f, 2.6f, -19.0f, 2.9f, 0.06f, 0.28f, 0.14f, -1.0f }  // Los Corintios - inspiracion cristiana
    };
    const juce::String ids[] = { "input", "hpf", "loweq", "presence", "threshold",
                                 "ratio", "saturation", "reverb", "delay", "output" };
    const int row = juce::jlimit(0, 13, presetId - 2);
    for (int i = 0; i < 10; ++i) {
        if (auto* parameter = processor.parameters.getParameter(ids[i])) {
            const auto normalised = parameter->getNormalisableRange().convertTo0to1(presets[row][i]);
            parameter->setValueNotifyingHost(normalised);
        }
    }
    aiStatus.setText("Preset DSP aplicado. Buscando VST3 compatibles para armar la cadena...", juce::dontSendNotification);
    loadPresetPlugins(presetId);
}


void NIQSTARCHAINAIEditor::loadPresetPlugins(int presetId) {
    const auto available = knownPlugins.getTypes();
    if (available.isEmpty()) {
        aiStatus.setText("Primero pulsa ESCANEAR VST3. El preset interno ya esta activo.", juce::dontSendNotification);
        return;
    }

    juce::StringArray roleKeywords;
    roleKeywords.add("eq|equalizer|pro-q|renaissance eq");
    roleKeywords.add("compress|comp|cla-76|pro-c|renaissance compressor");
    roleKeywords.add("de-ess|deess|sibilance|sibil");
    roleKeywords.add("auto-tune|autotune|melodyne|waves tune|pitch");
    roleKeywords.add("reverb|room|verb");
    if (presetId == 3 || presetId == 4 || presetId == 7 || presetId == 9 || presetId == 11)
        roleKeywords.add("delay|echo");
    if (presetId == 3 || presetId == 4 || presetId == 7)
        roleKeywords.add("satur|exciter|tape");

    juce::Array<juce::PluginDescription> selected;
    juce::StringArray usedIds;
    for (const auto& role : roleKeywords) {
        juce::StringArray terms;
        terms.addTokens(role, "|", "");
        for (const auto& description : available) {
            const auto identity = description.fileOrIdentifier + "|" + description.name;
            if (usedIds.contains(identity))
                continue;
            const auto searchable = (description.name + " " + description.category + " " +
                                     description.manufacturerName).toLowerCase();
            bool matches = false;
            for (const auto& term : terms)
                if (searchable.contains(term.toLowerCase())) { matches = true; break; }
            if (matches) {
                selected.add(description);
                usedIds.add(identity);
                break;
            }
        }
    }

    if (selected.isEmpty()) {
        aiStatus.setText("No encontre VST3 de EQ/compresion/efectos con nombres reconocibles. Sigue activo el procesamiento interno.", juce::dontSendNotification);
        return;
    }

    scanButton.setEnabled(false);
    aiStatus.setText("Cargando " + juce::String(selected.size()) + " VST3 en la cadena...", juce::dontSendNotification);
    juce::Component::SafePointer<NIQSTARCHAINAIEditor> safeThis(this);
    auto* processorPtr = &processor;
    juce::Thread::launch([safeThis, processorPtr, selected, presetId]() {
        const auto result = processorPtr->loadExternalPluginChain(selected, presetId);
        juce::MessageManager::callAsync([safeThis, result]() {
            if (safeThis != nullptr) {
                safeThis->aiStatus.setText(result, juce::dontSendNotification);
                safeThis->scanButton.setEnabled(true);
            }
        });
    });
}

void NIQSTARCHAINAIEditor::setupSlider(juce::Slider& slider, juce::Label& label, const juce::String& name) {
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setLookAndFeel(&niqMetalLook());
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 66, 19);
    slider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(225, 245, 248));
    slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(8, 15, 24));
    slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0, 150, 140));
    slider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0, 235, 205));
    slider.setColour(juce::Slider::thumbColourId, juce::Colour(235, 245, 250));
    addAndMakeVisible(slider);
    label.setText(name, juce::dontSendNotification);
    label.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    label.setColour(juce::Label::textColourId, juce::Colour(190, 210, 220));
    label.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(label);
}

void NIQSTARCHAINAIEditor::paint(juce::Graphics& g) {
    const auto bounds = getLocalBounds().toFloat();
    const juce::Colour top(10, 16, 27);
    const juce::Colour bottom(16, 25, 39);
    g.setGradientFill(juce::ColourGradient(top, 0.0f, 0.0f, bottom,
                                           0.0f, (float) getHeight(), false));
    g.fillAll();

    // Borde exterior y acentos de identidad.
    g.setColour(juce::Colour(0, 220, 195).withAlpha(0.75f));
    g.drawRoundedRectangle(bounds.reduced(7.0f), 15.0f, 1.5f);
    g.setColour(juce::Colour(0, 220, 195));
    g.fillRoundedRectangle(juce::Rectangle<float>(22.0f, 9.0f, 5.0f, 53.0f), 2.0f);
    g.setColour(juce::Colour(0, 220, 195).withAlpha(0.18f));
    g.fillRoundedRectangle(juce::Rectangle<float>(31.0f, 10.0f,
        (float) getWidth() - 62.0f, 54.0f), 9.0f);

    // Panel principal de procesamiento con dos filas de controles.
    const auto panel = juce::Rectangle<float>(18.0f, 82.0f,
        (float) getWidth() - 36.0f, 376.0f);
    g.setColour(juce::Colour(22, 32, 47));
    g.fillRoundedRectangle(panel, 12.0f);
    g.setColour(juce::Colour(75, 105, 125).withAlpha(0.45f));
    g.drawRoundedRectangle(panel, 12.0f, 1.0f);
    g.setColour(juce::Colour(0, 210, 190));
    g.drawFittedText("VOCAL PROCESSING  /  CONTROL CENTER", 28, 66,
                     getWidth() - 56, 18, juce::Justification::centred, 1);

    // Separador visual entre las etapas de entrada y tratamiento.
    g.setColour(juce::Colour(0, 210, 190).withAlpha(0.28f));
    g.drawLine(28.0f, 280.0f, (float) getWidth() - 28.0f, 280.0f, 1.0f);

    // Zona de exploracion de plugins.
    const auto rack = juce::Rectangle<float>(18.0f, 466.0f,
        (float) getWidth() - 36.0f, 126.0f);
    g.setColour(juce::Colour(19, 29, 43));
    g.fillRoundedRectangle(rack, 11.0f);
    g.setColour(juce::Colour(75, 105, 125).withAlpha(0.45f));
    g.drawRoundedRectangle(rack, 11.0f, 1.0f);
    g.setColour(juce::Colour(0, 210, 190));
    g.drawFittedText("PLUGIN SCANNER  /  VST3 RACK", 28, 455,
                     getWidth() - 56, 18, juce::Justification::centred, 1);

    // Consola del asistente IA.
    const auto assistant = juce::Rectangle<float>(18.0f,
        (float) getHeight() - 122.0f, (float) getWidth() - 36.0f, 104.0f);
    g.setColour(juce::Colour(19, 29, 43));
    g.fillRoundedRectangle(assistant, 11.0f);
    g.setColour(juce::Colour(0, 210, 190).withAlpha(0.55f));
    g.drawRoundedRectangle(assistant, 11.0f, 1.0f);
    g.setColour(juce::Colour(0, 220, 195));
    g.drawFittedText("AI VOCAL ENGINE  /  DOBLE N RECORDS", 30,
        getHeight() - 116, getWidth() - 60, 18,
        juce::Justification::centredLeft, 1);

    // Firma inferior discreta.
    g.setColour(juce::Colour(145, 170, 185).withAlpha(0.75f));
    g.setFont(juce::Font(juce::FontOptions(9.0f)));
    g.drawText("NIQ AUDIO TECHNOLOGY", 0, getHeight() - 14,
               getWidth() - 18, 10, juce::Justification::centredRight);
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
    scanButton.setBounds(30, 474, 150, 28);
    pluginInventory.setBounds(190, 474, getWidth() - 220, 112);
    aiMode.setBounds(30, getHeight() - 91, 112, 28);
    aiPrompt.setBounds(150, getHeight() - 91, 285, 28);
    apiKey.setBounds(443, getHeight() - 91, 235, 28);
    aiSend.setBounds(686, getHeight() - 91, getWidth() - 716, 28);
    aiStatus.setBounds(30, getHeight() - 58, getWidth() - 60, 24);
}
