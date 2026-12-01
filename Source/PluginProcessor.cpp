#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace {
class NIQHostedPluginWindow final : public juce::DocumentWindow {
public:
    explicit NIQHostedPluginWindow(const juce::String& name)
        : juce::DocumentWindow(name, juce::Colour(12, 18, 28), juce::DocumentWindow::allButtons) {
        setUsingNativeTitleBar(true);
        setResizable(true, true);
    }
    void closeButtonPressed() override { setVisible(false); }
};
}

NIQSTARCHAINAIProcessor::NIQSTARCHAINAIProcessor()
: AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                  .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
  parameters(*this, nullptr, "PARAMETERS", createParameters()) {
    externalFormatManager.addDefaultFormats();
}

juce::AudioProcessorValueTreeState::ParameterLayout NIQSTARCHAINAIProcessor::createParameters() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    p.push_back(std::make_unique<juce::AudioParameterFloat>("input", "Input", juce::NormalisableRange<float>(-24.f, 24.f, .1f), 0.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("hpf", "HPF", juce::NormalisableRange<float>(40.f, 180.f, 1.f), 80.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("loweq", "Low EQ", juce::NormalisableRange<float>(-12.f, 12.f, .1f), 0.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("presence", "Presence", juce::NormalisableRange<float>(-12.f, 12.f, .1f), 0.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("threshold", "Threshold", juce::NormalisableRange<float>(-60.f, 0.f, .1f), -18.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("ratio", "Ratio", juce::NormalisableRange<float>(1.f, 12.f, .1f), 3.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("saturation", "Saturation", juce::NormalisableRange<float>(0.f, 1.f, .01f), 0.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("reverb", "Reverb", juce::NormalisableRange<float>(0.f, 1.f, .01f), .12f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("delay", "Delay", juce::NormalisableRange<float>(0.f, 1.f, .01f), 0.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("output", "Output", juce::NormalisableRange<float>(-24.f, 12.f, .1f), 0.f));
    return { p.begin(), p.end() };
}

void NIQSTARCHAINAIProcessor::prepareToPlay(double sr, int block) {
    currentSampleRate = sr;
    currentBlockSize = block;
    juce::dsp::ProcessSpec spec { sr, (juce::uint32) block, (juce::uint32) getTotalNumOutputChannels() };
    chain.prepare(spec);
    {
        const juce::ScopedLock lock(externalPluginLock);
        for (auto& plugin : externalPlugins) {
            if (plugin != nullptr) {
                plugin->releaseResources();
                plugin->setRateAndBufferSizeDetails(sr, block);
                plugin->prepareToPlay(sr, block);
            }
        }
    }
    chain.get<0>().setRampDurationSeconds(.02);
    chain.get<1>().coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass(sr, 80.0);
    chain.get<2>().coefficients = juce::dsp::IIR::Coefficients<float>::makeLowShelf(sr, 250.0, 0.707, 1.0);
    chain.get<3>().coefficients = juce::dsp::IIR::Coefficients<float>::makePeakFilter(sr, 3500.0, 0.8, 1.0);
    chain.get<4>().setAttack(12.f);
    chain.get<4>().setRelease(100.f);
    chain.get<5>().setParameters(juce::dsp::Reverb::Parameters{});
    outputGain.prepare(spec);
    outputGain.setRampDurationSeconds(0.03);
    outputLimiter.prepare(spec);
    outputLimiter.setThreshold(-1.0f);
    outputLimiter.setRelease(80.0f);

    const int channels = juce::jmax(1, getTotalNumOutputChannels());
    delayBuffer.setSize(channels, juce::jmax(2, (int) std::ceil(sr * 1.5)), false, true, true);
    delayBuffer.clear();
    delayWritePosition = 0;
}

void NIQSTARCHAINAIProcessor::releaseResources() {
    delayBuffer.setSize(0, 0);
}

void NIQSTARCHAINAIProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear(ch, 0, buffer.getNumSamples());

    // Medicion de la señal ANTES del procesamiento para que MEZCLA MI VOZ
    // pueda diagnosticar el nivel real que entra desde el canal de FL Studio.
    double inputSquares = 0.0;
    float inputPeak = 0.0f;
    int clippedSamples = 0;
    const int inputChannels = juce::jmax(1, getTotalNumInputChannels());
    const int measuredSamples = juce::jmax(1, buffer.getNumSamples() * inputChannels);
    for (int ch = 0; ch < getTotalNumInputChannels(); ++ch) {
        const auto* samples = buffer.getReadPointer(ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i) {
            const float value = samples[i];
            const float magnitude = std::abs(value);
            inputSquares += (double)value * (double)value;
            inputPeak = juce::jmax(inputPeak, magnitude);
            if (magnitude >= 0.999f) ++clippedSamples;
        }
    }
    const float measuredRms = (float)std::sqrt(inputSquares / (double)measuredSamples);
    const float rmsDb = juce::jlimit(-60.0f, 0.0f, juce::Decibels::gainToDecibels(measuredRms, -60.0f));
    const float peakDb = juce::jlimit(-60.0f, 0.0f, juce::Decibels::gainToDecibels(inputPeak, -60.0f));
    inputRmsDb.store(rmsDb, std::memory_order_relaxed);
    inputPeakDb.store(peakDb, std::memory_order_relaxed);
    inputClipPercent.store(100.0f * (float)clippedSamples / (float)measuredSamples, std::memory_order_relaxed);
    inputCrestFactorDb.store(juce::jlimit(0.0f, 60.0f, peakDb - rmsDb), std::memory_order_relaxed);

    const float inputDb = parameters.getRawParameterValue("input")->load();
    const float hpfHz = parameters.getRawParameterValue("hpf")->load();
    const float lowDb = parameters.getRawParameterValue("loweq")->load();
    const float presenceDb = parameters.getRawParameterValue("presence")->load();
    const float thresholdDb = parameters.getRawParameterValue("threshold")->load();
    const float compRatio = parameters.getRawParameterValue("ratio")->load();
    const float saturationAmount = parameters.getRawParameterValue("saturation")->load();
    const float reverbAmount = parameters.getRawParameterValue("reverb")->load();
    const float delayAmount = parameters.getRawParameterValue("delay")->load();
    const float outputDb = parameters.getRawParameterValue("output")->load();

    // Ahora los controles que usa la IA y MEZCLA MI VOZ procesan audio de verdad.
    // La cadena interna es una base util incluso si el usuario no tiene VST3 externos.
    chain.get<0>().setGainDecibels(inputDb);
    // Recalcular coeficientes solo cuando cambia el control: nunca asignar memoria
    // nueva en cada bloque de audio.
    if (std::abs(hpfHz - lastHpfHz) > 0.01f) {
        chain.get<1>().coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass(currentSampleRate, hpfHz);
        lastHpfHz = hpfHz;
    }
    if (std::abs(lowDb - lastLowDb) > 0.01f) {
        chain.get<2>().coefficients = juce::dsp::IIR::Coefficients<float>::makeLowShelf(
            currentSampleRate, 250.0, 0.707, juce::Decibels::decibelsToGain(lowDb));
        lastLowDb = lowDb;
    }
    if (std::abs(presenceDb - lastPresenceDb) > 0.01f) {
        chain.get<3>().coefficients = juce::dsp::IIR::Coefficients<float>::makePeakFilter(
            currentSampleRate, 3500.0, 0.85, juce::Decibels::decibelsToGain(presenceDb));
        lastPresenceDb = presenceDb;
    }
    chain.get<4>().setThreshold(thresholdDb);
    chain.get<4>().setRatio(compRatio);
    chain.get<4>().setAttack(12.0f);
    chain.get<4>().setRelease(110.0f);
    auto reverbParams = juce::dsp::Reverb::Parameters();
    reverbParams.roomSize = 0.45f;
    reverbParams.damping = 0.55f;
    reverbParams.wetLevel = reverbAmount * 0.35f;
    reverbParams.dryLevel = 1.0f - reverbAmount * 0.15f;
    reverbParams.width = 1.0f;
    chain.get<5>().setParameters(reverbParams);

    juce::dsp::AudioBlock<float> block(buffer);
    chain.process(juce::dsp::ProcessContextReplacing<float>(block));

    // VST3 externos se procesan en serie, respetando el orden y el bypass del rack.
    {
        juce::MidiBuffer emptyMidi;
        const juce::ScopedTryLock pluginGuard(externalPluginLock);
        if (pluginGuard.isLocked()) {
            for (size_t i = 0; i < externalPlugins.size(); ++i) {
                if (externalPlugins[i] != nullptr && i < externalPluginEnabled.size() && externalPluginEnabled[i])
                    externalPlugins[i]->processBlock(buffer, emptyMidi);
            }
        }
    }

    // Saturacion suave controlada como respaldo si no hay saturador VST3.
    if (saturationAmount > 0.001f) {
        const float drive = 1.0f + saturationAmount * 3.0f;
        const float blend = saturationAmount * 0.35f;
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
            auto* samples = buffer.getWritePointer(ch);
            for (int i = 0; i < buffer.getNumSamples(); ++i) {
                const float dry = samples[i];
                const float saturated = std::tanh(dry * drive) / std::tanh(drive);
                samples[i] = dry + (saturated - dry) * blend;
            }
        }
    }

    // Delay corto con realimentacion moderada para no embarrar la voz.
    if (delayAmount > 0.001f && delayBuffer.getNumSamples() > 2) {
        const int capacity = delayBuffer.getNumSamples();
        const int delaySamples = juce::jlimit(1, capacity - 1, (int)(currentSampleRate * 0.28));
        const float wet = delayAmount * 0.30f;
        for (int i = 0; i < buffer.getNumSamples(); ++i) {
            const int readPosition = (delayWritePosition + capacity - delaySamples) % capacity;
            for (int ch = 0; ch < juce::jmin(buffer.getNumChannels(), delayBuffer.getNumChannels()); ++ch) {
                const float dry = buffer.getSample(ch, i);
                const float delayed = delayBuffer.getSample(ch, readPosition);
                delayBuffer.setSample(ch, delayWritePosition, dry + delayed * 0.22f);
                buffer.setSample(ch, i, dry * (1.0f - wet) + delayed * wet);
            }
            delayWritePosition = (delayWritePosition + 1) % capacity;
        }
    }

    outputGain.setGainDecibels(outputDb);
    juce::dsp::AudioBlock<float> finalBlock(buffer);
    outputGain.process(juce::dsp::ProcessContextReplacing<float>(finalBlock));
    outputLimiter.process(juce::dsp::ProcessContextReplacing<float>(finalBlock));
}

juce::String NIQSTARCHAINAIProcessor::loadExternalPluginChain(
    const juce::Array<juce::PluginDescription>& descriptions, int presetId,
    const juce::Array<bool>& enabled, const juce::Array<juce::String>& pluginStates) {
    std::vector<std::unique_ptr<juce::AudioPluginInstance>> newChain;
    std::vector<bool> newEnabled;
    juce::StringArray loadedNames;
    juce::StringArray errors;

    for (int descriptionIndex = 0; descriptionIndex < juce::jmin(descriptions.size(), 5); ++descriptionIndex) {
        const auto& description = descriptions.getReference(descriptionIndex);
        juce::String error;
        auto instance = externalFormatManager.createPluginInstance(
            description, currentSampleRate, currentBlockSize, error);
        if (instance == nullptr) {
            errors.add(description.name + ": " + (error.isEmpty() ? "no se pudo crear la instancia" : error));
            continue;
        }

        // El rack procesa audio estereo. Solicita una configuracion estereo real
        // antes de preparar cada VST3; asi evitamos pasarle buffers incompatibles.
        auto layout = instance->getBusesLayout();
        if (layout.inputBuses.isEmpty() || layout.outputBuses.isEmpty()) {
            errors.add(description.name + ": no es un efecto de audio estandar");
            continue;
        }
        layout.inputBuses.getReference(0) = juce::AudioChannelSet::stereo();
        layout.outputBuses.getReference(0) = juce::AudioChannelSet::stereo();
        if (!instance->setBusesLayout(layout) ||
            instance->getTotalNumInputChannels() != 2 ||
            instance->getTotalNumOutputChannels() != 2) {
            errors.add(description.name + ": no admite entrada/salida estereo");
            continue;
        }

        const auto pluginName = (description.name + " " + description.category).toLowerCase();
        const bool isCompressor = pluginName.contains("compress") || pluginName.contains("r-vox") ||
                                  pluginName.contains("cla-76") || pluginName.contains("pro-c") ||
                                  pluginName.contains("1176") || pluginName.contains("la-2a");
        const bool isEq = pluginName.contains("equal") || pluginName.contains("pro-q") ||
                          pluginName.contains("renaissance eq");
        const bool isDeEsser = pluginName.contains("de-ess") || pluginName.contains("deess") ||
                               pluginName.contains("sibil");
        const bool isTune = pluginName.contains("tune") || pluginName.contains("pitch") ||
                            pluginName.contains("melodyne") || pluginName.contains("graillon") ||
                            pluginName.contains("antares") || pluginName.contains("revoice");
        const bool isSaturation = pluginName.contains("satur") || pluginName.contains("exciter") ||
                                  pluginName.contains("tape");

        // Ajustes iniciales conservadores por nombres de controles habituales.
        // Se conserva el estado de bypass/power del propio plugin: no se fuerza a ciegas.
        for (int parameterIndex = 0; parameterIndex < instance->getParameters().size(); ++parameterIndex) {
            auto* parameter = instance->getParameters()[parameterIndex];
            if (parameter == nullptr || !parameter->isAutomatable())
                continue;
            const auto parameterName = parameter->getName(64).toLowerCase();
            float value = parameter->getValue();
            bool shouldSet = false;

            // Los valores cambian por estilo: no se aplica una cadena con los mismos
            // ajustes a todos los presets. Son puntos de partida, no copias de artistas.
            const bool urban = presetId == 3 || presetId == 4 || presetId == 7;
            const bool acoustic = presetId == 2 || presetId == 5 || presetId == 10;
            const bool cumbia = presetId == 6 || presetId == 11;
            const bool christian = presetId >= 12;
            if (parameterName.contains("threshold") && isCompressor) {
                value = urban ? 0.66f : (cumbia ? 0.56f : (christian ? 0.50f : 0.54f)); shouldSet = true;
            } else if (parameterName.contains("ratio") && isCompressor) {
                value = urban ? 0.42f : (cumbia ? 0.34f : (christian ? 0.28f : 0.24f)); shouldSet = true;
            } else if (parameterName.contains("attack") && isCompressor) {
                value = urban ? 0.10f : (cumbia ? 0.20f : (christian ? 0.28f : 0.34f)); shouldSet = true;
            } else if (parameterName.contains("release") && isCompressor) {
                value = urban ? 0.55f : (cumbia ? 0.42f : (christian ? 0.48f : 0.38f)); shouldSet = true;
            } else if ((parameterName.contains("reduction") || parameterName.contains("amount")) && isDeEsser) {
                value = urban ? 0.36f : (cumbia ? 0.30f : 0.24f); shouldSet = true;
            } else if ((parameterName.contains("speed") || parameterName.contains("retune") ||
                        parameterName.contains("tuning speed") || parameterName.contains("correction speed")) && isTune) {
                value = urban ? 0.12f : (cumbia ? 0.30f : (christian ? 0.42f : 0.55f));
                shouldSet = true;
            } else if (parameterName.contains("human") && isTune) {
                value = urban ? 0.22f : (christian ? 0.68f : 0.58f); shouldSet = true;
            } else if ((parameterName.contains("drive") || parameterName.contains("amount")) && isSaturation) {
                value = urban ? 0.28f : (cumbia ? 0.22f : 0.12f); shouldSet = true;
            }

            if (shouldSet)
                parameter->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, value));
        }

        if (descriptionIndex < pluginStates.size() && pluginStates[descriptionIndex].isNotEmpty()) {
            juce::MemoryBlock savedState;
            if (savedState.fromBase64Encoding(pluginStates[descriptionIndex]))
                instance->setStateInformation(savedState.getData(), (int) savedState.getSize());
        }
        instance->setRateAndBufferSizeDetails(currentSampleRate, currentBlockSize);
        instance->prepareToPlay(currentSampleRate, currentBlockSize);
        loadedNames.add(description.name);
        newEnabled.push_back(descriptionIndex >= enabled.size() ? true : enabled[descriptionIndex]);
        newChain.push_back(std::move(instance));
    }

    const int loadedCount = (int) loadedNames.size();
    {
        // Cerrar los editores en el hilo de interfaz antes de sustituir instancias.
        juce::MessageManagerLock messageLock;
        if (!messageLock.lockWasGained())
            return "No se pudo actualizar el rack: interfaz ocupada.";
        const juce::ScopedLock lock(externalPluginLock);
        for (auto& window : pluginEditorWindows)
            window.reset();
        externalPlugins.swap(newChain);
        externalPluginEnabled.swap(newEnabled);
    }

    if (loadedCount == 0) {
        const auto detail = errors.isEmpty() ? juce::String("No hay VST3 compatibles en esta cadena.")
                                             : errors.joinIntoString(" | ");
        return "No se cargo ningun VST3. " + detail;
    }

    auto message = "CADENA EXTERNA ACTIVA (" + juce::String(loadedCount) +
                   "): " + loadedNames.joinIntoString(" -> ");
    if (!errors.isEmpty())
        message += " | Omitidos: " + errors.joinIntoString("; ");
    return message;
}

juce::String NIQSTARCHAINAIProcessor::getExternalPluginStateBase64(int slot) {
    const juce::ScopedLock lock(externalPluginLock);
    if (slot < 0 || (size_t) slot >= externalPlugins.size() || externalPlugins[(size_t) slot] == nullptr)
        return {};
    juce::MemoryBlock state;
    externalPlugins[(size_t) slot]->getStateInformation(state);
    return state.toBase64Encoding();
}

juce::Array<juce::PluginDescription> NIQSTARCHAINAIProcessor::getExternalPluginDescriptions() {
    juce::Array<juce::PluginDescription> descriptions;
    const juce::ScopedLock lock(externalPluginLock);
    for (const auto& plugin : externalPlugins)
        if (plugin != nullptr)
            descriptions.add(plugin->getPluginDescription());
    return descriptions;
}

bool NIQSTARCHAINAIProcessor::getExternalPluginEnabled(int slot) {
    const juce::ScopedLock lock(externalPluginLock);
    return slot >= 0 && (size_t) slot < externalPluginEnabled.size()
        ? externalPluginEnabled[(size_t) slot] : false;
}

bool NIQSTARCHAINAIProcessor::openExternalPluginEditor(int slot) {
    if (!juce::MessageManager::getInstance()->isThisTheMessageThread() || slot < 0 || slot >= 5)
        return false;
    const juce::ScopedLock lock(externalPluginLock);
    if ((size_t) slot >= externalPlugins.size() || externalPlugins[(size_t) slot] == nullptr)
        return false;
    auto& window = pluginEditorWindows[(size_t) slot];
    if (window != nullptr) {
        window->setVisible(true);
        window->toFront(true);
        return true;
    }
    auto* pluginEditor = externalPlugins[(size_t) slot]->createEditorIfNeeded();
    if (pluginEditor == nullptr)
        return false;
    auto newWindow = std::make_unique<NIQHostedPluginWindow>(externalPlugins[(size_t) slot]->getName());
    newWindow->setContentOwned(pluginEditor, true);
    newWindow->centreWithSize(juce::jmax(420, (int) pluginEditor->getWidth()),
                              juce::jmax(300, (int) pluginEditor->getHeight()));
    newWindow->setVisible(true);
    newWindow->toFront(true);
    window = std::move(newWindow);
    return true;
}


juce::String NIQSTARCHAINAIProcessor::applyExternalChainTweak(const juce::String& rawRequest) {
    const auto request = rawRequest.toLowerCase();
    const bool moreSpace = request.contains("mas reverb") || request.contains("más reverb") ||
                           request.contains("mas espacio") || request.contains("más espacio");
    const bool lessSpace = request.contains("menos reverb") || request.contains("seca") ||
                           request.contains("sin reverb");
    const bool moreDelay = request.contains("mas delay") || request.contains("más delay") ||
                           request.contains("mas eco") || request.contains("más eco");
    const bool lessDelay = request.contains("menos delay") || request.contains("menos eco");
    const bool brighter = request.contains("mas brillante") || request.contains("más brillante") ||
                          request.contains("mas presencia") || request.contains("más presencia");
    const bool warmer = request.contains("mas cuerpo") || request.contains("más cuerpo") ||
                        request.contains("mas calida") || request.contains("más cálida");
    const bool moreCompression = request.contains("mas compresion") || request.contains("más compresión") ||
                                 request.contains("controla picos") || request.contains("voz pareja");
    const bool moreSaturation = request.contains("saturacion") || request.contains("saturación") ||
                                request.contains("mas calida") || request.contains("más cálida");
    const bool any = moreSpace || lessSpace || moreDelay || lessDelay || brighter ||
                     warmer || moreCompression || moreSaturation;
    if (!any) return "No se detectó un ajuste directo para los VST3 cargados.";

    const juce::ScopedLock lock(externalPluginLock);
    int changed = 0;
    juce::StringArray touched;
    for (auto& plugin : externalPlugins) {
        if (plugin == nullptr) continue;
        const auto identity = (plugin->getName() + " " +
            plugin->getPluginDescription().category).toLowerCase();
        const bool isReverb = identity.contains("reverb") || identity.contains("verb") ||
                              identity.contains("room") || identity.contains("plate");
        const bool isDelay = identity.contains("delay") || identity.contains("echo") ||
                             identity.contains("tap");
        const bool isCompressor = identity.contains("compress") || identity.contains("1176") ||
                                  identity.contains("la-2a") || identity.contains("vocal rider");
        const bool isEq = identity.contains("equal") || identity.contains("pro-q") ||
                          identity.contains("channel eq") || identity.contains("filter");
        const bool isSaturator = identity.contains("satur") || identity.contains("exciter") ||
                                 identity.contains("tape") || identity.contains("distort");

        for (int i = 0; i < plugin->getParameters().size(); ++i) {
            auto* parameter = plugin->getParameters()[i];
            if (parameter == nullptr || !parameter->isAutomatable()) continue;
            const auto name = parameter->getName(64).toLowerCase();
            float delta = 0.0f;
            bool apply = false;
            if ((moreSpace || lessSpace) && isReverb &&
                (name.contains("mix") || name.contains("wet"))) {
                delta = moreSpace ? 0.12f : -0.15f; apply = true;
            } else if ((moreDelay || lessDelay) && isDelay &&
                       (name.contains("mix") || name.contains("wet"))) {
                delta = moreDelay ? 0.10f : -0.12f; apply = true;
            } else if (brighter && isEq &&
                       (name.contains("high") || name.contains("treble") ||
                        name.contains("presence") || name.contains("air"))) {
                delta = 0.07f; apply = true;
            } else if (warmer && isEq &&
                       (name.contains("low") || name.contains("bass") ||
                        name.contains("body") || name.contains("warm"))) {
                delta = 0.06f; apply = true;
            } else if (moreCompression && isCompressor &&
                       (name.contains("threshold") || name.contains("ratio"))) {
                delta = name.contains("threshold") ? -0.07f : 0.07f; apply = true;
            } else if (moreSaturation && isSaturator &&
                       (name.contains("drive") || name.contains("amount") ||
                        name.contains("saturation"))) {
                delta = 0.05f; apply = true;
            }
            if (apply) {
                const float next = juce::jlimit(0.0f, 1.0f, parameter->getValue() + delta);
                parameter->setValueNotifyingHost(next);
                ++changed;
                if (!touched.contains(plugin->getName())) touched.add(plugin->getName());
            }
        }
    }
    if (changed == 0)
        return "No encontré controles compatibles en los VST3 cargados para esa orden. Abre el plugin y ajusta su interfaz.";
    return "Ajuste aplicado a " + juce::String(changed) + " control(es) de: " +
           touched.joinIntoString(", ") + ". Revisa el resultado al escuchar.";
}

juce::AudioProcessorEditor* NIQSTARCHAINAIProcessor::createEditor() {
    return new NIQSTARCHAINAIEditor(*this);
}

void NIQSTARCHAINAIProcessor::getStateInformation(juce::MemoryBlock& dest) {
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    xml->setAttribute("currentPresetId", currentPresetId.load());
    auto* savedChain = xml->createNewChildElement("NIQ_EXTERNAL_CHAIN");
    {
        const juce::ScopedLock lock(externalPluginLock);
        for (size_t i = 0; i < externalPlugins.size(); ++i) {
            if (externalPlugins[i] == nullptr) continue;
            const auto description = externalPlugins[i]->getPluginDescription();
            auto* node = savedChain->createNewChildElement("PLUGIN");
            auto descriptionXml = description.createXml();
            node->addChildElement(descriptionXml.release());
            node->setAttribute("enabled", i >= externalPluginEnabled.size() ? true : externalPluginEnabled[i]);
            juce::MemoryBlock pluginState;
            externalPlugins[i]->getStateInformation(pluginState);
            node->setAttribute("state", pluginState.toBase64Encoding());
        }
    }
    copyXmlToBinary(*xml, dest);
}

void NIQSTARCHAINAIProcessor::setStateInformation(const void* data, int size) {
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (xml == nullptr || !xml->hasTagName(parameters.state.getType()))
        return;

    currentPresetId.store(juce::jlimit(1, 15, xml->getIntAttribute("currentPresetId", 1)));
    auto parameterState = juce::ValueTree::fromXml(*xml);
    parameterState.removeChild(parameterState.getChildWithName("NIQ_EXTERNAL_CHAIN"), nullptr);
    parameters.replaceState(parameterState);

    juce::Array<juce::PluginDescription> descriptions;
    juce::Array<bool> enabled;
    juce::Array<juce::String> states;
    if (auto* savedChain = xml->getChildByName("NIQ_EXTERNAL_CHAIN")) {
        for (auto* node = savedChain->getFirstChildElement(); node != nullptr; node = node->getNextElement()) {
            if (!node->hasTagName("PLUGIN")) continue;
            juce::PluginDescription description;
            auto* descriptionXml = node->getChildByName("PLUGIN");
            if (descriptionXml == nullptr || !description.loadFromXml(*descriptionXml))
                continue;
            descriptions.add(description);
            enabled.add(node->getBoolAttribute("enabled", true));
            states.add(node->getStringAttribute("state"));
        }
    }
    if (!descriptions.isEmpty())
        loadExternalPluginChain(descriptions, 2, enabled, states);
    else {
        const juce::ScopedLock lock(externalPluginLock);
        externalPlugins.clear();
        externalPluginEnabled.clear();
        for (auto& window : pluginEditorWindows) window.reset();
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new NIQSTARCHAINAIProcessor();
}
