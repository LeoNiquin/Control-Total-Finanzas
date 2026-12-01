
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
        juce::Path highlight;
        highlight.addArc(cx-faceR*0.68f,cy-faceR*0.70f,faceR*1.36f,faceR*1.36f,
                         juce::MathConstants<float>::pi*1.18f,
                         juce::MathConstants<float>::pi*1.82f);
        g.setColour(juce::Colours::white.withAlpha(0.13f));
        g.strokePath(highlight,juce::PathStrokeType(2.0f));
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
juce::File getPluginCacheFile() {
    auto folder = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("NIQStarChainAI");
    folder.createDirectory();
    return folder.getChildFile("VST3Cache.xml");
}
}

NIQSTARCHAINAIEditor::NIQSTARCHAINAIEditor(NIQSTARCHAINAIProcessor& p)
    : AudioProcessorEditor(&p), processor(p) {
    setSize(860, 620);
    setResizable(true, true);
    setResizeLimits(760, 560, 1100, 800);
    startTimerHz(12);
    // Cargar inventario persistente: abrir/cambiar presets no debe volver a escanear.
    const auto cacheFile = getPluginCacheFile();
    if (cacheFile.existsAsFile()) {
        std::unique_ptr<juce::XmlElement> cacheXml(juce::XmlDocument::parse(cacheFile));
        if (cacheXml != nullptr) knownPlugins.recreateFromXml(*cacheXml);
    }
    title.setText("NIQ STAR CHAIN AI", juce::dontSendNotification);
    title.setFont(juce::Font(juce::FontOptions(27.0f, juce::Font::bold)));
    title.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(title);

    brand.setText("DOBLE N RECORDS", juce::dontSendNotification);
    brand.setFont(juce::Font(juce::FontOptions(12.0f, juce::Font::bold)));
    brand.setColour(juce::Label::textColourId, juce::Colour(0, 220, 195));
    brand.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(brand);

    subtitle.setText("VOCAL STUDIO  |  INPUT  •  TONE  •  DYNAMICS  •  SPACE", juce::dontSendNotification);
    subtitle.setFont(juce::Font(juce::FontOptions(12.0f)));
    subtitle.setColour(juce::Label::textColourId, juce::Colour(150, 170, 185));
    subtitle.setJustificationType(juce::Justification::centredLeft);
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

    // La consola nueva controla los efectos desde los VST3 insertados.
    // Los antiguos controles DSP se mantienen ocultos por compatibilidad de proyectos.
    for (auto* control : std::array<juce::Component*, 20> {
        &input, &hpf, &loweq, &presence, &threshold, &ratio, &saturation, &reverb, &delay, &output,
        &inputLabel, &hpfLabel, &loweqLabel, &presenceLabel, &thresholdLabel, &ratioLabel,
        &saturationLabel, &reverbLabel, &delayLabel, &outputLabel
    })
        control->setVisible(false);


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
    presetBox.setSelectedId(juce::jlimit(1, 15, processor.getCurrentPresetId()), juce::dontSendNotification);
    presetBox.onChange = [this] { applyPreset(presetBox.getSelectedId()); };
    addAndMakeVisible(presetBox);

    aiPrompt.setMultiLine(false);
    aiPrompt.setReturnKeyStartsNewLine(false);
    aiPrompt.setTextToShowWhenEmpty("Describe el resultado: voz al frente, calida, clara, potente, natural...", juce::Colour(125, 145, 160));
    aiPrompt.setColour(juce::TextEditor::backgroundColourId, juce::Colour(10, 16, 25));
    aiPrompt.setColour(juce::TextEditor::textColourId, juce::Colours::white);
    aiPrompt.setColour(juce::TextEditor::outlineColourId, juce::Colour(0, 150, 140));
    addAndMakeVisible(aiPrompt);

    autoMixButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0, 165, 145));
    autoMixButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    autoMixButton.onClick = [this] { runAutoMix(); };
    addAndMakeVisible(autoMixButton);

    aiSend.setColour(juce::TextButton::buttonColourId, juce::Colour(0, 135, 125));
    aiSend.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    aiSend.onClick = [this] { askAI(); };
    addAndMakeVisible(aiSend);

    scanButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0, 105, 100));
    scanButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    scanButton.onClick = [this] { scanInstalledPlugins(); };
    addAndMakeVisible(scanButton);

    inventoryButton.setColour(juce::TextButton::buttonColourId, juce::Colour(40, 65, 82));
    inventoryButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    inventoryButton.onClick = [this] {
        const auto report = pluginInventory.getText().isEmpty()
            ? juce::String("Todavia no has escaneado plugins VST3.") : pluginInventory.getText();
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon,
            "Plugins VST3 detectados", report, "Cerrar", this);
    };
    addAndMakeVisible(inventoryButton);

    saveChainButton.setColour(juce::TextButton::buttonColourId, juce::Colour(42, 92, 112));
    saveChainButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    saveChainButton.onClick = [this] { saveChainPreset(); };
    addAndMakeVisible(saveChainButton);
    loadChainButton.setColour(juce::TextButton::buttonColourId, juce::Colour(42, 92, 112));
    loadChainButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    loadChainButton.onClick = [this] { loadChainPreset(); };
    addAndMakeVisible(loadChainButton);

    inputMeter.setText("DIAGNOSTICO DE ENTRADA | esperando señal...", juce::dontSendNotification);
    inputMeter.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    inputMeter.setColour(juce::Label::textColourId, juce::Colour(0, 225, 195));
    addAndMakeVisible(inputMeter);

    pluginInventory.setVisible(false);
    for (int slot = 0; slot < rackSlots; ++slot) {
        auto& selector = rackSelectors[(size_t) slot];
        selector.setTextWhenNothingSelected("Selecciona plugin...");
        selector.setColour(juce::ComboBox::backgroundColourId, juce::Colour(7, 16, 25));
        selector.setColour(juce::ComboBox::textColourId, juce::Colour(230, 241, 246));
        selector.setColour(juce::ComboBox::outlineColourId, juce::Colour(76, 116, 137));
        selector.setColour(juce::ComboBox::arrowColourId, juce::Colour(0, 220, 195));
        selector.addItem("— VACIO —", 1);
        selector.setSelectedId(1, juce::dontSendNotification);
        selector.onChange = [this] { if (!updatingRack) rebuildRack(); };
        addAndMakeVisible(selector);
        auto& bypass = rackBypass[(size_t) slot];
        bypass.setButtonText("ACTIVO");
        bypass.setColour(juce::ToggleButton::textColourId, juce::Colour(218, 235, 240));
        bypass.setColour(juce::ToggleButton::tickColourId, juce::Colour(0, 220, 195));
        bypass.setColour(juce::ToggleButton::tickDisabledColourId, juce::Colour(80, 100, 112));
        bypass.setToggleState(true, juce::dontSendNotification);
        bypass.onClick = [this] { if (!updatingRack) rebuildRack(); };
        addAndMakeVisible(bypass);
        auto& open = rackOpen[(size_t) slot];
        open.setButtonText("ABRIR");
        open.setColour(juce::TextButton::buttonColourId, juce::Colour(0, 111, 105));
        open.setColour(juce::TextButton::textColourOffId, juce::Colour(242, 250, 252));
        open.setColour(juce::TextButton::buttonColourId, juce::Colour(0, 110, 105));
        open.onClick = [this, slot] {
            const int pluginIndex = rackPluginIndices[(size_t) slot];
            if (pluginIndex < 0 || !processor.openExternalPluginEditor(pluginIndex))
                aiStatus.setText("No se pudo abrir el editor: verifica que el espacio tenga un VST3 cargado y que el plugin tenga interfaz.", juce::dontSendNotification);
        };
        addAndMakeVisible(open);
        auto& up = rackUp[(size_t) slot];
        up.setButtonText("UP");
        up.onClick = [this, slot] { moveRackSlot(slot, slot - 1); };
        addAndMakeVisible(up);
        auto& down = rackDown[(size_t) slot];
        down.setButtonText("DN");
        down.onClick = [this, slot] { moveRackSlot(slot, slot + 1); };
        addAndMakeVisible(down);
    }

    // Al cerrar y volver a abrir la ventana, reconstruir los selectores
    // desde los VST3 que siguen cargados en el procesador.
    const auto activeDescriptions = processor.getExternalPluginDescriptions();
    if (!knownPlugins.getTypes().isEmpty() && !activeDescriptions.isEmpty()) {
        populateRack(activeDescriptions);
        for (int slot = 0; slot < juce::jmin(rackSlots, activeDescriptions.size()); ++slot)
            rackBypass[(size_t) slot].setToggleState(processor.getExternalPluginEnabled(slot), juce::dontSendNotification);
        syncRackPluginIndices();
    }
    aiStatus.setText("NIQ SMART ENGINE: motor integrado. Sin Llama, Internet ni API Key.", juce::dontSendNotification);
    aiStatus.setFont(juce::Font(juce::FontOptions(11.0f)));
    aiStatus.setColour(juce::Label::textColourId, juce::Colour(145, 170, 185));
    addAndMakeVisible(aiStatus);
    // Solo el primer uso (sin cache) realiza el escaneo inicial; queda guardado en disco.
    if (knownPlugins.getTypes().isEmpty()) scanInstalledPlugins();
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
            // Agregar ubicaciones VST3 habituales de Windows ademas de las rutas JUCE.
            const juce::String extraPaths[] = {
                "C:\\Program Files\\Common Files\\VST3",
                "C:\\Program Files (x86)\\Common Files\\VST3",
                juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                    .getChildFile("Programs").getChildFile("Common").getChildFile("VST3").getFullPathName()
            };
            for (const auto& path : extraPaths) {
                const juce::File folder(path);
                if (folder.isDirectory())
                    locations.add(folder.getFullPathName());
            }
            juce::PluginDirectoryScanner scanner(discovered, *format, locations, true,
                juce::File::getSpecialLocation(juce::File::tempDirectory)
                    .getChildFile("NIQ_STAR_CHAIN_AI_ScanDeadMansPedal"));

            juce::String currentFile;
            while (scanner.scanNextFile(true, currentFile)) {}
        }

        auto descriptions = discovered.getTypes();
        if (auto cacheXml = discovered.createXml()) cacheXml->writeTo(getPluginCacheFile());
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
                const auto restoredRack = safeThis->processor.getExternalPluginDescriptions();
                safeThis->populateRack(restoredRack);
                for (int slot = 0; slot < juce::jmin(safeThis->rackSlots, restoredRack.size()); ++slot)
                    safeThis->rackBypass[(size_t) slot].setToggleState(
                        safeThis->processor.getExternalPluginEnabled(slot), juce::dontSendNotification);
                safeThis->pluginInventory.setText(report, juce::dontSendNotification);
                safeThis->scanButton.setEnabled(true);
                safeThis->aiStatus.setText("Plugins detectados. Preparando la cadena del preset seleccionado...", juce::dontSendNotification);
                const int activePreset = safeThis->presetBox.getSelectedId();
                if (activePreset > 1 && !descriptions.isEmpty()) {
                    safeThis->loadPresetPlugins(activePreset);
                } else if (activePreset > 1) {
                    auto* processorPtr = &safeThis->processor;
                    juce::Thread::launch([processorPtr, activePreset]() {
                        processorPtr->loadExternalPluginChain({}, activePreset);
                    });
                    safeThis->aiStatus.setText("No se encontraron plugins VST3. Se limpio cualquier cadena anterior; sigue activo el procesamiento interno.", juce::dontSendNotification);
                }
            }
        });
    });
}

void NIQSTARCHAINAIEditor::askAI() {
    askLocalAI();
}

void NIQSTARCHAINAIEditor::askLocalAI() {
    const auto prompt = aiPrompt.getText().trim();
    if (prompt.isEmpty()) {
        aiStatus.setText("Escribe que quieres mejorar en tu voz.", juce::dontSendNotification);
        return;
    }

    aiSend.setEnabled(false);
    const auto request = prompt.toLowerCase();

    // NIQ SMART ENGINE: motor de reglas integrado. No usa red, modelos ni procesos externos.
    int presetId = 0;
    if (request.contains("balada") || request.contains("romantica") || request.contains("luis fonsi")) presetId = 2;
    else if (request.contains("daddy yankee") || request.contains("reggaeton clasico") || request.contains("reguetón clásico")) presetId = 3;
    else if (request.contains("farruko") || request.contains("reggaeton melodico") || request.contains("reguetón melódico")) presetId = 4;
    else if (request.contains("bachata") || request.contains("romeo santos")) presetId = 5;
    else if (request.contains("cumbia") || request.contains("agua marina")) presetId = 6;
    else if (request.contains("edm") || request.contains("alan walker") || request.contains("electronica")) presetId = 7;
    else if (request.contains("huayno")) presetId = 8;
    else if (request.contains("salay")) presetId = 9;
    else if (request.contains("voz limpia") || request.contains("natural")) presetId = 10;
    else if (request.contains("dulce yoriana") || request.contains("cumbia surena") || request.contains("cumbia sureña")) presetId = 11;
    else if (request.contains("talento divino")) presetId = 13;
    else if (request.contains("rey de paz")) presetId = 14;
    else if (request.contains("corintios")) presetId = 15;
    else if (request.contains("cristiana") || request.contains("alabanza") || request.contains("adoracion")) presetId = 12;

    if (presetId > 0) {
        presetBox.setSelectedId(presetId, juce::dontSendNotification);
        applyPreset(presetId);
    }

    juce::DynamicObject::Ptr settings = new juce::DynamicObject();
    const juce::String ids[] = { "input", "hpf", "loweq", "presence", "threshold",
                                 "ratio", "saturation", "reverb", "delay", "output" };
    for (const auto& id : ids) {
        if (auto* value = processor.parameters.getRawParameterValue(id))
            settings->setProperty(id, value->load());
    }

    juce::StringArray actions;
    auto set = [&](const juce::String& id, float value) { settings->setProperty(id, value); };

    if (request.contains("mas brillante") || request.contains("más brillante") ||
        request.contains("mas presencia") || request.contains("más presencia") || request.contains("voz apagada")) {
        set("presence", 3.0f); actions.add("presencia +3 dB");
    }
    if (request.contains("menos brillante") || request.contains("menos aguda") || request.contains("suaviza")) {
        set("presence", -1.5f); actions.add("agudos suavizados");
    }
    if (request.contains("mas cuerpo") || request.contains("más cuerpo") || request.contains("voz delgada")) {
        set("loweq", 2.0f); actions.add("cuerpo +2 dB");
    }
    if (request.contains("menos grave") || request.contains("retumbe") || request.contains("voz boomy")) {
        set("loweq", -2.5f); set("hpf", 110.0f); actions.add("graves controlados");
    }
    if (request.contains("mas compresion") || request.contains("más compresión") ||
        request.contains("voz pareja") || request.contains("controla picos")) {
        set("threshold", -22.0f); set("ratio", 3.5f); actions.add("compresión reforzada");
    }
    if (request.contains("mas reverb") || request.contains("más reverb") ||
        request.contains("mas espacio") || request.contains("más espacio")) {
        set("reverb", 0.32f); actions.add("reverb aumentada");
    }
    if (request.contains("menos reverb") || request.contains("seca") || request.contains("sin reverb")) {
        set("reverb", 0.03f); actions.add("reverb reducida");
    }
    if (request.contains("delay") || request.contains("eco")) {
        set("delay", 0.18f); actions.add("eco sutil");
    }
    if (request.contains("mas calida") || request.contains("más cálida") ||
        request.contains("saturacion") || request.contains("saturación")) {
        set("saturation", 0.12f); actions.add("calidez armonica");
    }
    if (request.contains("mas volumen") || request.contains("más volumen") || request.contains("mas fuerte")) {
        set("output", 1.0f); actions.add("nivel de salida +1 dB");
    }
    if (request.contains("mas limpia") || request.contains("más limpia") || request.contains("limpia la voz")) {
        set("hpf", 95.0f); set("loweq", -0.5f); set("reverb", 0.08f);
        actions.add("limpieza tonal moderada");
    }

    juce::String advice = "NIQ SMART ENGINE: ajustes internos aplicados al procesamiento de audio. Escucha el resultado y afina a tu gusto.";
    if (request.contains("afinacion") || request.contains("afinación") ||
        request.contains("autotune") || request.contains("desafina")) {
        advice += " La correccion de notas requiere un VST3 de pitch correction compatible en el rack; no se inventa una afinacion si no existe ese plugin.";
    }
    if (request.contains("ruido") || request.contains("noise") || request.contains("respiraciones")) {
        advice += " La reduccion avanzada de ruido requiere un VST3 especializado.";
    }
    if (presetId == 0 && actions.isEmpty()) {
        advice = "No reconoci esa orden. Prueba: mas brillante, mas cuerpo, controla picos, mas reverb, menos reverb, delay, voz limpia o el nombre de un estilo.";
    } else if (!actions.isEmpty()) {
        advice = "NIQ SMART ENGINE: " + actions.joinIntoString(", ") + ". " + advice;
    }

    settings->setProperty("advice", advice);
    juce::var settingsValue(settings.get());
    applyAISettings(settingsValue);

    if (presetId > 0) {
        pendingChainTweak = prompt;
        aiStatus.setText("Ajustes DSP aplicados. Cargando la cadena VST3 del estilo; luego ajustare los plugins compatibles...", juce::dontSendNotification);
    } else {
        const auto tweakResult = processor.applyExternalChainTweak(prompt);
        if (tweakResult.startsWith("No se detecto") || tweakResult.startsWith("No se detectó") ||
            tweakResult.startsWith("No encontre") || tweakResult.startsWith("No encontré"))
            aiStatus.setText(advice, juce::dontSendNotification);
        else
            aiStatus.setText(advice + " | " + tweakResult, juce::dontSendNotification);
    }
    aiSend.setEnabled(true);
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
    processor.setCurrentPresetId(presetId);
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
    aiStatus.setText("Preset DSP aplicado. Usando inventario VST3 guardado; sin nuevo escaneo.", juce::dontSendNotification);
    loadPresetPlugins(presetId);
}


void NIQSTARCHAINAIEditor::loadPresetPlugins(int presetId) {
    if (presetId <= 1)
        return;

    const auto available = knownPlugins.getTypes();
    if (available.isEmpty()) {
        aiStatus.setText("No hay inventario VST3. Pulsa ESCANEAR VST3 una vez; luego los presets usaran la lista guardada.", juce::dontSendNotification);
        return;
    }

    struct PluginRole {
        juce::String label;
        juce::String keywords;
        bool optionalForStyle;
    };

    // Cadena seca para voz: afinacion, EQ, De-Esser, compresion y saturacion.
    // Reverb y Delay se trabajan por envios en el mixer, nunca en esta cadena.
    juce::Array<PluginRole> roles;
    roles.add({ "Afinacion", "autotune|auto-tune|antares|melodyne|waves tune|waves real-time|pitch correction|pitch-correction|graillon|pitcher|revoice|mautopitch|m-auto-pitch|meta tune|metatune|crispytuner|crispy tuner|bx_crispytuner|auburn sounds|tuner|pitch shifter", false });
    roles.add({ "EQ", "pro-q|equalizer|equaliser|renaissance eq|fabfilter eq|waves q|f6|parametric eq|channel eq", false });
    roles.add({ "De-Esser", "de-esser|deesser|deess|sibilance|pro-ds|waves sibilance", false });
    roles.add({ "Compresor", "compressor|compress|cla-76|cla-2a|r-vox|renaissance vox|pro-c|1176|la-2a|ssl comp|api-2500|waves vocal", false });
    roles.add({ "Saturacion", "saturator|saturation|exciter|decapitator|saturn|j37|tape", true });

    juce::Array<juce::PluginDescription> selected;
    juce::StringArray usedIds;
    juce::StringArray roleReport;

    for (const auto& role : roles) {
        juce::StringArray terms;
        terms.addTokens(role.keywords, "|", "");
        int bestScore = 0;
        int bestIndex = -1;

        for (int i = 0; i < available.size(); ++i) {
            const auto& description = available.getReference(i);
            if (description.isInstrument)
                continue;

            const auto identity = description.fileOrIdentifier + "|" + description.name;
            if (usedIds.contains(identity))
                continue;

            const auto name = description.name.toLowerCase();
            const auto searchable = (description.name + " " + description.category + " " +
                                     description.manufacturerName).toLowerCase();
            int score = 0;
            for (const auto& term : terms) {
                const auto key = term.toLowerCase();
                if (name == key) score = juce::jmax(score, 120);
                else if (name.contains(key)) score = juce::jmax(score, 90);
                else if (searchable.contains(key)) score = juce::jmax(score, 55);
            }

            // Preferir procesadores conocidos por su funcion, sin depender de una marca concreta.
            if (role.label == "EQ" && (name.contains("pro-q") || name.contains("equalizer"))) score += 15;
            if (role.label == "Compresor" && (name.contains("compressor") || name.contains("cla-76"))) score += 15;
            if (role.label == "Afinacion" && (name.contains("autotune") || name.contains("auto-tune") || name.contains("melodyne") || name.contains("waves tune") || name.contains("graillon") || name.contains("mautopitch") || name.contains("crispytuner"))) score += 25;

            if (score > bestScore) {
                bestScore = score;
                bestIndex = i;
            }
        }

        if (bestIndex >= 0 && bestScore > 0) {
            const auto& chosen = available.getReference(bestIndex);
            selected.add(chosen);
            usedIds.add(chosen.fileOrIdentifier + "|" + chosen.name);
            roleReport.add(role.label + ": " + chosen.name);
        } else {
            // No ocultar silenciosamente que falta un efecto: el usuario debe saber
            // por que no escucha afinacion, EQ, compresion o espacio de ese preset.
            roleReport.add("FALTA " + role.label + " - no se encontro un VST3 compatible");
        }
    }

    populateRack(selected);

    // Siempre sustituir la cadena anterior, incluso cuando este preset no encuentre
    // efectos compatibles. Asi nunca queda sonando por accidente la cadena del preset previo.
    scanButton.setEnabled(false);
    const auto plannedChain = selected.isEmpty()
        ? juce::String("No se encontraron VST3 compatibles. El rack quedara vacio hasta instalar y escanear efectos VST3.")
        : "Cargando " + juce::String(selected.size()) + " efectos VST3 para este estilo: " + roleReport.joinIntoString("  |  ");
    aiStatus.setText(plannedChain, juce::dontSendNotification);
    juce::Component::SafePointer<NIQSTARCHAINAIEditor> safeThis(this);
    auto* processorPtr = &processor;
    juce::Thread::launch([safeThis, processorPtr, selected, presetId, roleReport]() {
        const auto result = processorPtr->loadExternalPluginChain(selected, presetId);
        juce::MessageManager::callAsync([safeThis, result, roleReport]() {
            if (safeThis != nullptr) {
                safeThis->syncRackPluginIndices();
                juce::String finalStatus = result;
                if (safeThis->pendingChainTweak.isNotEmpty()) {
                    const auto tweakResult = safeThis->processor.applyExternalChainTweak(safeThis->pendingChainTweak);
                    finalStatus += " | " + tweakResult;
                    safeThis->pendingChainTweak.clear();
                }
                safeThis->aiStatus.setText(finalStatus, juce::dontSendNotification);
                safeThis->pluginInventory.setText("CADENA DEL PRESET\n" +
                    (roleReport.isEmpty() ? juce::String("Sin efectos VST3 compatibles; no se aplico una cadena externa.")
                                          : roleReport.joinIntoString("\n")) +
                    "\n\nPlugins VST3 detectados: " +
                    juce::String(safeThis->knownPlugins.getTypes().size()),
                    juce::dontSendNotification);
                safeThis->scanButton.setEnabled(true);
            }
        });
    });
}

void NIQSTARCHAINAIEditor::populateRack(const juce::Array<juce::PluginDescription>& descriptions) {
    updatingRack = true;
    const auto available = knownPlugins.getTypes();
    for (int slot = 0; slot < rackSlots; ++slot) {
        auto& selector = rackSelectors[(size_t) slot];
        selector.clear(juce::dontSendNotification);
        selector.addItem("— VACIO —", 1);
        for (int i = 0; i < available.size(); ++i) {
            const auto& d = available.getReference(i);
            selector.addItem(d.name + " [" + d.manufacturerName + "]", i + 2);
        }
        selector.setSelectedId(1, juce::dontSendNotification);
        rackBypass[(size_t) slot].setToggleState(true, juce::dontSendNotification);
        rackUp[(size_t) slot].setEnabled(slot > 0);
        rackDown[(size_t) slot].setEnabled(slot < rackSlots - 1);
    }
    for (int slot = 0; slot < juce::jmin(rackSlots, descriptions.size()); ++slot) {
        const auto& wanted = descriptions.getReference(slot);
        for (int i = 0; i < available.size(); ++i) {
            const auto& candidate = available.getReference(i);
            if (candidate.fileOrIdentifier == wanted.fileOrIdentifier && candidate.name == wanted.name) {
                rackSelectors[(size_t) slot].setSelectedId(i + 2, juce::dontSendNotification);
                break;
            }
        }
    }
    rackPluginIndices.fill(-1);
    int processorIndex = 0;
    for (int slot = 0; slot < rackSlots; ++slot)
        if (rackSelectors[(size_t) slot].getSelectedId() > 1)
            rackPluginIndices[(size_t) slot] = processorIndex++;
    updatingRack = false;
}

void NIQSTARCHAINAIEditor::syncRackPluginIndices() {
    rackPluginIndices.fill(-1);
    const auto available = knownPlugins.getTypes();
    const auto loaded = processor.getExternalPluginDescriptions();
    std::vector<bool> used((size_t) loaded.size(), false);
    for (int slot = 0; slot < rackSlots; ++slot) {
        const int itemId = rackSelectors[(size_t) slot].getSelectedId();
        if (itemId <= 1 || itemId - 2 >= available.size()) continue;
        const auto& wanted = available.getReference(itemId - 2);
        for (int index = 0; index < loaded.size(); ++index) {
            if (!used[(size_t) index] &&
                loaded.getReference(index).fileOrIdentifier == wanted.fileOrIdentifier &&
                loaded.getReference(index).name == wanted.name) {
                rackPluginIndices[(size_t) slot] = index;
                used[(size_t) index] = true;
                break;
            }
        }
    }
}

void NIQSTARCHAINAIEditor::rebuildRack() {
    if (rackBuildPending)
        return;

    juce::Array<juce::PluginDescription> selected;
    juce::Array<bool> enabled;
    juce::Array<int> oldIndices;
    const auto available = knownPlugins.getTypes();
    const auto oldDescriptions = processor.getExternalPluginDescriptions();

    // Capturar solo datos ligeros de la interfaz. Leer estados VST3 puede ser
    // costoso y se hace en el worker, nunca en el hilo de la ventana.
    for (int slot = 0; slot < rackSlots; ++slot) {
        const int oldIndex = rackPluginIndices[(size_t) slot];
        const int itemId = rackSelectors[(size_t) slot].getSelectedId();
        if (itemId <= 1 || itemId - 2 >= available.size())
            continue;

        const auto& description = available.getReference(itemId - 2);
        selected.add(description);
        oldIndices.add(oldIndex);
        enabled.add(rackBypass[(size_t) slot].getToggleState());
    }

    const int presetId = juce::jmax(2, presetBox.getSelectedId());
    rackBuildPending = true;
    aiStatus.setText("Preparando plugin en segundo plano; la interfaz seguirá disponible...", juce::dontSendNotification);
    for (int slot = 0; slot < rackSlots; ++slot) {
        rackSelectors[(size_t) slot].setEnabled(false);
        rackBypass[(size_t) slot].setEnabled(false);
    }

    juce::Component::SafePointer<NIQSTARCHAINAIEditor> safeThis(this);
    auto* processorPtr = &processor;
    juce::Thread::launch([safeThis, processorPtr, selected, enabled, oldDescriptions, oldIndices, presetId]() {
        juce::Array<juce::String> states;
        for (int i = 0; i < selected.size(); ++i) {
            juce::String state;
            for (int old = 0; old < oldIndices.size(); ++old) {
                const int oldIndex = oldIndices[old];
                if (oldIndex >= 0 && oldIndex < oldDescriptions.size() &&
                    oldDescriptions.getReference(oldIndex).fileOrIdentifier == selected.getReference(i).fileOrIdentifier) {
                    state = processorPtr->getExternalPluginStateBase64(oldIndices[old]);
                    break;
                }
            }
            states.add(state);
        }

        const auto result = processorPtr->loadExternalPluginChain(selected, presetId, enabled, states);
        juce::MessageManager::callAsync([safeThis, result]() {
            if (safeThis != nullptr) {
                safeThis->rackBuildPending = false;
                safeThis->syncRackPluginIndices();
                for (int slot = 0; slot < safeThis->rackSlots; ++slot) {
                    safeThis->rackSelectors[(size_t) slot].setEnabled(true);
                    safeThis->rackBypass[(size_t) slot].setEnabled(true);
                }
                safeThis->aiStatus.setText(result, juce::dontSendNotification);
            }
        });
    });
}

void NIQSTARCHAINAIEditor::moveRackSlot(int from, int to) {
    if (to < 0 || to >= rackSlots || from < 0 || from >= rackSlots) return;
    updatingRack = true;
    const int a = rackSelectors[(size_t) from].getSelectedId();
    const int b = rackSelectors[(size_t) to].getSelectedId();
    const bool ea = rackBypass[(size_t) from].getToggleState();
    const bool eb = rackBypass[(size_t) to].getToggleState();
    rackSelectors[(size_t) from].setSelectedId(b, juce::dontSendNotification);
    rackSelectors[(size_t) to].setSelectedId(a, juce::dontSendNotification);
    rackBypass[(size_t) from].setToggleState(eb, juce::dontSendNotification);
    rackBypass[(size_t) to].setToggleState(ea, juce::dontSendNotification);
    updatingRack = false;
    rebuildRack();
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
    const float w = (float)getWidth(), h = (float)getHeight();
    const juce::Colour bg(7, 12, 19), panel(16, 27, 40), muted(145, 166, 181);
    const juce::Colour cyan(0, 225, 196), white(238, 246, 250);
    const juce::Colour bayColours[] = {
        juce::Colour(0, 190, 180), juce::Colour(91, 145, 255),
        juce::Colour(224, 157, 65), juce::Colour(174, 112, 224)
    };
    const juce::String bayNames[] = {
        "01  AFINACION", "02  TONO Y EQ", "03  DINAMICA", "04  COLOR VOCAL"
    };
    g.fillAll(bg);
    juce::ColourGradient background(juce::Colour(29, 44, 60), 0, 0, bg, 0, h, false);
    g.setGradientFill(background);
    g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(5), 18.0f);

    auto header = juce::Rectangle<float>(18, 14, w - 36, 72);
    juce::ColourGradient hg(juce::Colour(43, 62, 80), 0, 14, juce::Colour(12, 21, 32), 0, 86, false);
    g.setGradientFill(hg); g.fillRoundedRectangle(header, 12);
    g.setColour(juce::Colour(105, 142, 162).withAlpha(.65f)); g.drawRoundedRectangle(header, 12, 1);
    g.setColour(cyan); g.fillRoundedRectangle(juce::Rectangle<float>(29, 25, 4, 48), 2);
    auto brandPlate = juce::Rectangle<float>(w - 256, 29, 220, 40);
    g.setColour(juce::Colour(5, 14, 22)); g.fillRoundedRectangle(brandPlate, 8);
    g.setColour(cyan.withAlpha(.5f)); g.drawRoundedRectangle(brandPlate, 8, 1);

    auto objective = juce::Rectangle<float>(18, 98, w - 36, 94);
    juce::ColourGradient og(juce::Colour(31, 48, 64), 0, 98, panel, 0, 192, false);
    g.setGradientFill(og); g.fillRoundedRectangle(objective, 11);
    g.setColour(juce::Colour(91, 126, 147).withAlpha(.55f)); g.drawRoundedRectangle(objective, 11, 1);
    g.setColour(cyan); g.setFont(juce::Font(juce::FontOptions(11, juce::Font::bold)));
    g.drawText("TU OBJETIVO DE PRODUCCION", 32, 104, 330, 18, juce::Justification::centredLeft);
    g.setColour(muted); g.setFont(juce::Font(juce::FontOptions(9)));
    g.drawText("Describe el sonido que buscas. NIQ organiza el tratamiento y utiliza tus VST3 instalados.", 32, 171, 760, 13, juce::Justification::centredLeft);

    auto meter = juce::Rectangle<float>(18, 204, w - 36, 58);
    g.setColour(panel); g.fillRoundedRectangle(meter, 10);
    g.setColour(cyan.withAlpha(.4f)); g.drawRoundedRectangle(meter, 10, 1);
    g.setColour(cyan); g.setFont(juce::Font(juce::FontOptions(10, juce::Font::bold)));
    g.drawText("DIAGNOSTICO DE ENTRADA", 32, 211, 280, 15, juce::Justification::centredLeft);
    g.setColour(muted); g.setFont(juce::Font(juce::FontOptions(9)));
    g.drawText("MEDICION RMS / PICO EN TIEMPO REAL", (int)w - 300, 211, 260, 15, juce::Justification::centredRight);
    const float level = juce::jlimit(0.0f, 1.0f, (processor.getInputPeakDb() + 60.0f) / 60.0f);
    auto track = juce::Rectangle<float>(32, 249, w - 64, 6);
    g.setColour(juce::Colour(5, 13, 21)); g.fillRoundedRectangle(track, 4);
    juce::ColourGradient mg(cyan, 32, 0, juce::Colour(0, 115, 139), w - 32, 0, false);
    g.setGradientFill(mg);
    if (level > .001f) g.fillRoundedRectangle(juce::Rectangle<float>(32, 249, (w - 64) * level, 6), 3);

    const float gap = 12.0f;
    const float bayW = (w - 36.0f - gap * 3.0f) / 4.0f;
    const float bayY = 274.0f, bayH = h - 424.0f;
    for (int b = 0; b < 4; ++b) {
        const float x = 18.0f + b * (bayW + gap);
        auto bay = juce::Rectangle<float>(x, bayY, bayW, bayH);
        juce::ColourGradient bgBay(bayColours[b].withAlpha(.19f), x, bayY,
                                   panel.withAlpha(.98f), x, bayY + bayH, false);
        g.setGradientFill(bgBay); g.fillRoundedRectangle(bay, 11);
        g.setColour(bayColours[b].withAlpha(.75f)); g.drawRoundedRectangle(bay, 11, 1.2f);
        g.setColour(bayColours[b]); g.fillRoundedRectangle(juce::Rectangle<float>(x + 12, bayY + 12, 4, 25), 2);
        g.setColour(white); g.setFont(juce::Font(juce::FontOptions(12, juce::Font::bold)));
        g.drawText(bayNames[b], (int)x + 25, (int)bayY + 12, (int)bayW - 38, 24, juce::Justification::centredLeft);
        g.setColour(muted); g.setFont(juce::Font(juce::FontOptions(8)));
        const juce::String descriptions[] = {
            "Correccion de afinacion", "Limpieza y presencia",
            "Control de picos y nivel", "Saturacion y caracter"
        };
        g.drawText(descriptions[b], (int)x + 14, (int)bayY + 42, (int)bayW - 28, 18, juce::Justification::centredLeft);
        g.setColour(bayColours[b].withAlpha(.35f));
        g.drawHorizontalLine((int)bayY + 68, x + 12, x + bayW - 12);
        const int counts[] = {2, 3, 3, 2};
        g.setColour(muted); g.setFont(juce::Font(juce::FontOptions(8, juce::Font::bold)));
        g.drawText(juce::String(counts[b]) + " ESPACIOS VST3", (int)x + 14, (int)bayY + (int)bayH - 25,
                   (int)bayW - 28, 14, juce::Justification::centredLeft);
    }

    auto dock = juce::Rectangle<float>(18, h - 139, w - 36, 119);
    juce::ColourGradient dockGrad(juce::Colour(30, 50, 66), 0, h - 139, juce::Colour(8, 16, 25), 0, h - 20, false);
    g.setGradientFill(dockGrad); g.fillRoundedRectangle(dock, 12);
    g.setColour(cyan.withAlpha(.58f)); g.drawRoundedRectangle(dock, 12, 1);
    g.setColour(cyan); g.setFont(juce::Font(juce::FontOptions(11, juce::Font::bold)));
    g.drawText("NIQ  |  ASISTENTE DE PRODUCCION VOCAL", 32, (int)h - 133, 600, 18, juce::Justification::centredLeft);
    g.setColour(muted); g.setFont(juce::Font(juce::FontOptions(9)));
    g.drawText("Cadena seca de inserts. Reverb y Delay se trabajan por envios.", 32, (int)h - 29, 620, 13, juce::Justification::centredLeft);
}

void NIQSTARCHAINAIEditor::resized() {
    // Diseno base 1280x920 escalado proporcionalmente para ocupar menos pantalla.
    const float sx = (float) getWidth() / 1280.0f;
    const float sy = (float) getHeight() / 920.0f;
    auto place = [sx, sy](juce::Component& c, int x, int y, int w, int h) {
        c.setBounds(juce::roundToInt(x * sx), juce::roundToInt(y * sy),
                    juce::jmax(1, juce::roundToInt(w * sx)),
                    juce::jmax(1, juce::roundToInt(h * sy)));
    };
    place(title, 48, 20, 520, 36);
    place(subtitle, 50, 57, 560, 17);
    place(brand, 1020, 37, 210, 22);
    place(presetLabel, 34, 119, 100, 24);
    place(presetBox, 142, 115, 1100, 31);
    place(scanButton, 34, 150, 136, 25);
    place(inventoryButton, 177, 150, 118, 25);
    place(saveChainButton, 302, 150, 138, 25);
    place(loadChainButton, 447, 150, 132, 25);
    place(inputMeter, 32, 226, 1216, 18);
    const int groupStarts[] = {0, 2, 5, 8};
    const int groupCounts[] = {2, 3, 3, 2};
    const int gap = 12;
    const int bayW = (1280 - 36 - gap * 3) / 4;
    for (int group = 0; group < 4; ++group) {
        const int x = 18 + group * (bayW + gap) + 10;
        const int innerW = bayW - 20;
        for (int local = 0; local < groupCounts[group]; ++local) {
            const int slot = groupStarts[group] + local;
            const int y = 356 + local * 112;
            place(rackSelectors[(size_t)slot], x, y, innerW - 2, 25);
            place(rackBypass[(size_t)slot], x, y + 31, 58, 23);
            place(rackOpen[(size_t)slot], x + 62, y + 31, 55, 23);
            place(rackUp[(size_t)slot], x + innerW - 46, y + 31, 21, 23);
            place(rackDown[(size_t)slot], x + innerW - 22, y + 31, 21, 23);
        }
    }
    place(autoMixButton, 32, 817, 130, 29);
    place(aiPrompt, 174, 817, 596, 29);
    place(aiSend, 956, 817, 112, 29);
    place(aiStatus, 32, 850, 1216, 25);
}
void NIQSTARCHAINAIEditor::timerCallback() {
    const float rms = processor.getInputRmsDb();
    const float peak = processor.getInputPeakDb();
    const float clips = processor.getInputClipPercent();
    const float crest = processor.getInputCrestFactorDb();
    const auto diagnosis = clips > 0.01f || peak > -1.0f ? "CLIPPING / PICO EXCESIVO"
        : (rms < -55.0f ? "ESPERANDO VOZ / NIVEL BAJO"
        : (crest > 18.0f ? "TRANSITORIOS MUY MARCADOS" : "SEÑAL DETECTADA"));
    inputMeter.setText("ENTRADA | RMS " + juce::String(rms, 1) + " dBFS | PICO " +
        juce::String(peak, 1) + " dBFS | CRESTA " + juce::String(crest, 1) +
        " dB | CLIP " + juce::String(clips, 3) + "% | " + diagnosis,
        juce::dontSendNotification);
    inputMeter.setColour(juce::Label::textColourId, clips > 0.01f || peak > -1.0f
        ? juce::Colour(255, 105, 90) : juce::Colour(0, 225, 195));
}

void NIQSTARCHAINAIEditor::runAutoMix() {
    const float rms = processor.getInputRmsDb();
    const float peak = processor.getInputPeakDb();
    const float clips = processor.getInputClipPercent();
    const float crest = processor.getInputCrestFactorDb();
    if (rms < -55.0f && peak < -45.0f) {
        aiStatus.setText("No detecto una voz con nivel suficiente. Reproduce unos segundos y vuelve a pulsar MEZCLA MI VOZ.", juce::dontSendNotification);
        return;
    }
    auto setValue = [this](const juce::String& id, float value) {
        if (auto* parameter = processor.parameters.getParameter(id)) {
            const auto normalised = parameter->getNormalisableRange().convertTo0to1(value);
            parameter->setValueNotifyingHost(normalised);
        }
    };

    setValue("hpf", 85.0f);
    setValue("loweq", 0.0f);
    setValue("presence", 1.5f);
    setValue("threshold", -20.0f);
    setValue("ratio", 2.8f);
    setValue("saturation", 0.05f);
    setValue("output", -1.0f);

    juce::String diagnosis = "nivel de entrada dentro del rango inicial";
    if (clips > 0.01f || peak > -1.0f) {
        setValue("input", -6.0f);
        setValue("threshold", -24.0f);
        setValue("ratio", 3.2f);
        setValue("presence", 0.5f);
        diagnosis = "picos excesivos: reduje la ganancia de entrada; si la grabacion ya viene distorsionada, baja el previo y vuelve a grabar";
    } else if (rms < -35.0f) {
        setValue("input", 6.0f);
        setValue("threshold", -24.0f);
        setValue("ratio", 2.5f);
        diagnosis = "senal baja: aumente la ganancia de entrada con moderacion";
    } else if (rms > -15.0f) {
        setValue("input", -3.0f);
        setValue("threshold", -24.0f);
        setValue("ratio", 3.5f);
        setValue("presence", 0.5f);
        diagnosis = "senal caliente: reduje nivel y reforcé el control dinamico";
    } else {
        setValue("input", 0.0f);
    }
    if (crest > 18.0f)
        diagnosis += " | crest alto: revisa golpes/transitorios y distancia al microfono";

    aiStatus.setText("DIAGNOSTICO DE ENTRADA | RMS " + juce::String(rms, 1) +
        " dBFS | Pico " + juce::String(peak, 1) + " dBFS | Cresta " +
        juce::String(crest, 1) + " dB | muestras en clip " +
        juce::String(clips, 3) + "% | " + diagnosis +
        ". Ajuste inicial; escucha y termina de afinar segun la voz y la cancion.",
        juce::dontSendNotification);
}


void NIQSTARCHAINAIEditor::saveChainPreset() {
    auto chooserPtr = std::make_shared<juce::FileChooser>("Guardar cadena NIQ", juce::File::getSpecialLocation(
        juce::File::userDocumentsDirectory).getChildFile("NIQ Chain.xml"), "*.xml");
    auto safeThis = juce::Component::SafePointer<NIQSTARCHAINAIEditor>(this);
    chooserPtr->launchAsync(juce::FileBrowserComponent::saveMode |
                        juce::FileBrowserComponent::canSelectFiles |
                        juce::FileBrowserComponent::warnAboutOverwriting,
        [safeThis, chooserPtr](const juce::FileChooser&) {
            if (safeThis == nullptr) return;
            const auto file = chooserPtr->getResult();
            if (!file.getFullPathName().isNotEmpty()) return;
            juce::XmlElement root("NIQ_CHAIN");
            root.setAttribute("version", 1);
            const auto available = safeThis->knownPlugins.getTypes();
            for (int slot = 0; slot < rackSlots; ++slot) {
                const int itemId = safeThis->rackSelectors[(size_t) slot].getSelectedId();
                if (itemId <= 1 || itemId - 2 >= available.size()) continue;
                const auto& d = available.getReference(itemId - 2);
                auto* node = root.createNewChildElement("PLUGIN");
                node->setAttribute("name", d.name);
                node->setAttribute("manufacturer", d.manufacturerName);
                node->setAttribute("identifier", d.fileOrIdentifier);
                node->setAttribute("format", d.pluginFormatName);
                node->setAttribute("enabled", safeThis->rackBypass[(size_t) slot].getToggleState());
                const int pluginIndex = safeThis->rackPluginIndices[(size_t) slot];
                if (pluginIndex >= 0)
                    node->setAttribute("state", safeThis->processor.getExternalPluginStateBase64(pluginIndex));
            }
            if (root.writeTo(file))
                safeThis->aiStatus.setText("Cadena guardada: " + file.getFileName(), juce::dontSendNotification);
            else
                safeThis->aiStatus.setText("No se pudo guardar la cadena. Revisa permisos y ruta.", juce::dontSendNotification);
        });
}

void NIQSTARCHAINAIEditor::loadChainPreset() {
    auto chooserPtr = std::make_shared<juce::FileChooser>("Cargar cadena NIQ", juce::File::getSpecialLocation(
        juce::File::userDocumentsDirectory), "*.xml");
    auto safeThis = juce::Component::SafePointer<NIQSTARCHAINAIEditor>(this);
    chooserPtr->launchAsync(juce::FileBrowserComponent::openMode |
                        juce::FileBrowserComponent::canSelectFiles,
        [safeThis, chooserPtr](const juce::FileChooser&) {
            if (safeThis == nullptr) return;
            const auto file = chooserPtr->getResult();
            if (!file.existsAsFile()) return;
            std::unique_ptr<juce::XmlElement> root(juce::XmlDocument::parse(file));
            if (root == nullptr || !root->hasTagName("NIQ_CHAIN")) {
                safeThis->aiStatus.setText("Archivo no valido: selecciona una cadena NIQ en formato XML.", juce::dontSendNotification);
                return;
            }
            const auto available = safeThis->knownPlugins.getTypes();
            if (available.isEmpty()) {
                safeThis->aiStatus.setText("Primero escanea tus VST3 una vez. El inventario quedara guardado para futuras cargas.", juce::dontSendNotification);
                return;
            }
            juce::Array<juce::PluginDescription> selected;
            juce::Array<bool> enabled;
            juce::Array<juce::String> pluginStates;
            for (auto* node = root->getFirstChildElement(); node != nullptr; node = node->getNextElement()) {
                if (!node->hasTagName("PLUGIN")) continue;
                const auto identifier = node->getStringAttribute("identifier");
                const auto name = node->getStringAttribute("name");
                const auto manufacturer = node->getStringAttribute("manufacturer");
                bool found = false;
                for (const auto& d : available) {
                    if (d.fileOrIdentifier == identifier && d.name == name &&
                        d.manufacturerName == manufacturer) {
                        selected.add(d);
                        enabled.add(node->getBoolAttribute("enabled", true));
                        pluginStates.add(node->getStringAttribute("state"));
                        found = true;
                        break;
                    }
                }
                if (!found)
                    safeThis->aiStatus.setText("Falta instalar o escanear el plugin: " + name, juce::dontSendNotification);
            }
            safeThis->populateRack(selected);
            for (int i = 0; i < juce::jmin(enabled.size(), rackSlots); ++i)
                safeThis->rackBypass[(size_t) i].setToggleState(enabled[i], juce::dontSendNotification);
            safeThis->aiStatus.setText("Restaurando plugins y parametros guardados...", juce::dontSendNotification);
            const int presetId = juce::jmax(2, safeThis->presetBox.getSelectedId());
            auto selectedCopy = selected;
            auto enabledCopy = enabled;
            auto statesCopy = pluginStates;
            juce::Component::SafePointer<NIQSTARCHAINAIEditor> loadSafe = safeThis;
            auto* processorPtr = &safeThis->processor;
            juce::Thread::launch([loadSafe, processorPtr, selectedCopy, enabledCopy, statesCopy, presetId]() {
                const auto result = processorPtr->loadExternalPluginChain(selectedCopy, presetId, enabledCopy, statesCopy);
                juce::MessageManager::callAsync([loadSafe, result]() {
                    if (loadSafe != nullptr) loadSafe->aiStatus.setText(result, juce::dontSendNotification);
                });
            });
        });
}
