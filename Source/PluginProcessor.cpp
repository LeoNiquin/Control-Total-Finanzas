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

    // Medicion real de la señal entrante para el asistente de mezcla.
    double inputSquares = 0.0;
    float inputPeak = 0.0f;
    const int measuredSamples = juce::jmax(1, buffer.getNumSamples() * juce::jmax(1, getTotalNumInputChannels()));
    for (int ch = 0; ch < getTotalNumInputChannels(); ++ch) {
        const auto* samples = buffer.getReadPointer(ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i) {
            const float value = samples[i];
            inputSquares += (double) value * (double) value;
            inputPeak = juce::jmax(inputPeak, std::abs(value));
        }
    }
    const float measuredRms = (float) std::sqrt(inputSquares / (double) measuredSamples);
    const float rmsDb = juce::Decibels::gainToDecibels(measuredRms, -60.0f);
    const float peakDb = juce::Decibels::gainToDecibels(inputPeak, -60.0f);
    inputRmsDb.store(juce::jlimit(-60.0f, 0.0f, rmsDb), std::memory_order_relaxed);
    inputPeakDb.store(juce::jlimit(-60.0f, 0.0f, peakDb), std::memory_order_relaxed);

    const auto input = parameters.getRawParameterValue("input")->load();
    const auto hpf = parameters.getRawParameterValue("hpf")->load();
    const auto low = parameters.getRawParameterValue("loweq")->load();
    const auto presence = parameters.getRawParameterValue("presence")->load();
    const auto threshold = parameters.getRawParameterValue("threshold")->load();
    const auto ratio = parameters.getRawParameterValue("ratio")->load();
    const auto saturation = parameters.getRawParameterValue("saturation")->load();
    const auto wet = parameters.getRawParameterValue("reverb")->load();
    const auto delayWet = parameters.getRawParameterValue("delay")->load();
    const auto output = parameters.getRawParameterValue("output")->load();

    // El control INPUT debe alimentar los VST3 del rack; antes se aplicaba
    // despues del rack, por lo que los plugins externos recibian un nivel sin ajustar.
    chain.get<0>().setGainDecibels(input);
    chain.get<1>().coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass(currentSampleRate, (double) hpf);
    chain.get<2>().coefficients = juce::dsp::IIR::Coefficients<float>::makeLowShelf(currentSampleRate, 250.0, 0.707,
                                             juce::Decibels::decibelsToGain(low));
    chain.get<3>().coefficients = juce::dsp::IIR::Coefficients<float>::makePeakFilter(currentSampleRate, 3500.0, 0.8,
                                             juce::Decibels::decibelsToGain(presence));
    chain.get<4>().setThreshold(threshold);
    chain.get<4>().setRatio(ratio);
    juce::dsp::Reverb::Parameters rp;
    rp.roomSize = .48f;
    rp.damping = .55f;
    rp.wetLevel = wet * .35f;
    rp.dryLevel = 1.0f - wet * .25f;
    rp.width = 1.0f;
    chain.get<5>().setParameters(rp);
    outputGain.setGainDecibels(output);

    // Etapa INPUT real antes del rack: los VST3 reciben la señal al nivel elegido.
    juce::dsp::AudioBlock<float> block(buffer);
    auto context = juce::dsp::ProcessContextReplacing<float>(block);
    chain.get<0>().process(context);

    // Cada VST3 recibe la salida del anterior, respetando el orden visible del rack.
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

    // El tono y la dinamica internos se aplican despues de los inserts externos.
    chain.get<1>().process(context);
    chain.get<2>().process(context);
    chain.get<3>().process(context);
    chain.get<4>().process(context);
    chain.get<5>().process(context);

    // Gentle post-chain saturation with a dry/wet blend.
    if (saturation > 0.001f) {
        const float drive = 1.0f + saturation * 4.0f;
        const float norm = std::tanh(drive);
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
            auto* data = buffer.getWritePointer(ch);
            for (int i = 0; i < buffer.getNumSamples(); ++i) {
                const float shaped = std::tanh(data[i] * drive) / norm;
                data[i] = data[i] * (1.0f - saturation * .5f) + shaped * saturation * .5f;
            }
        }
    }

    // Tempo-independent stereo echo; the control blends the delayed signal.
    if (delayBuffer.getNumSamples() > 1 && delayWet > 0.001f) {
        const int delaySamples = juce::jlimit(1, delayBuffer.getNumSamples() - 1,
                                               (int) (currentSampleRate * 0.28));
        for (int i = 0; i < buffer.getNumSamples(); ++i) {
            const int readPosition = (delayWritePosition - delaySamples + delayBuffer.getNumSamples())
                                     % delayBuffer.getNumSamples();
            for (int ch = 0; ch < juce::jmin(buffer.getNumChannels(), delayBuffer.getNumChannels()); ++ch) {
                const float dry = buffer.getSample(ch, i);
                const float delayed = delayBuffer.getSample(ch, readPosition);
                delayBuffer.setSample(ch, delayWritePosition, dry + delayed * .28f);
                buffer.setSample(ch, i, dry * (1.0f - delayWet * .45f) + delayed * delayWet * .45f);
            }
            delayWritePosition = (delayWritePosition + 1) % delayBuffer.getNumSamples();
        }
    }

    // Procesamiento interno posterior al rack y proteccion final de pico.
    juce::dsp::AudioBlock<float> finalBlock(buffer);
    outputGain.process(juce::dsp::ProcessContextReplacing<float>(finalBlock));
    outputLimiter.process(juce::dsp::ProcessContextReplacing<float>(finalBlock));
}


juce::String NIQSTARCHAINAIProcessor::loadExternalPluginChain(
    const juce::Array<juce::PluginDescription>& descriptions, int presetId,
    const juce::Array<bool>& enabled, const juce::Array<juce::String>& pluginStates) {
    std::vector<std::unique_ptr<juce::AudioPluginInstance>> newChain;
    juce::StringArray loadedNames;
    juce::StringArray errors;

    for (int descriptionIndex = 0; descriptionIndex < descriptions.size(); ++descriptionIndex) {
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
        const bool isReverb = pluginName.contains("reverb") || pluginName.contains("verb");
        const bool isDelay = pluginName.contains("delay") || pluginName.contains("echo");
        const bool isTune = pluginName.contains("tune") || pluginName.contains("pitch") ||
                            pluginName.contains("melodyne");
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
            const float reverbMix = urban ? 0.12f : (cumbia ? 0.18f : (christian ? 0.27f : (acoustic ? 0.30f : 0.22f)));
            const float delayMix = urban ? 0.24f : (cumbia ? 0.18f : (christian ? 0.12f : (acoustic ? 0.08f : 0.16f)));
            if (parameterName.contains("mix") || parameterName == "wet" || parameterName.contains("wet level")) {
                value = isReverb ? reverbMix : (isDelay ? delayMix : 0.12f); shouldSet = true;
            } else if (parameterName.contains("dry") && (isReverb || isDelay)) {
                value = isReverb ? 1.0f - reverbMix : 1.0f - delayMix; shouldSet = true;
            } else if (parameterName.contains("threshold") && isCompressor) {
                value = urban ? 0.66f : (cumbia ? 0.56f : (christian ? 0.50f : 0.54f)); shouldSet = true;
            } else if (parameterName.contains("ratio") && isCompressor) {
                value = urban ? 0.42f : (cumbia ? 0.34f : (christian ? 0.28f : 0.24f)); shouldSet = true;
            } else if (parameterName.contains("attack") && isCompressor) {
                value = urban ? 0.10f : (cumbia ? 0.20f : (christian ? 0.28f : 0.34f)); shouldSet = true;
            } else if (parameterName.contains("release") && isCompressor) {
                value = urban ? 0.55f : (cumbia ? 0.42f : (christian ? 0.48f : 0.38f)); shouldSet = true;
            } else if ((parameterName.contains("reduction") || parameterName.contains("amount")) && isDeEsser) {
                value = urban ? 0.36f : (cumbia ? 0.30f : 0.24f); shouldSet = true;
            } else if ((parameterName.contains("speed") || parameterName.contains("retune")) && isTune) {
                value = urban ? 0.12f : (cumbia ? 0.30f : (christian ? 0.42f : 0.55f));
                shouldSet = true;
            } else if (parameterName.contains("human") && isTune) {
                value = urban ? 0.22f : (christian ? 0.68f : 0.58f); shouldSet = true;
            } else if (parameterName.contains("feedback") && isDelay) {
                value = urban ? 0.34f : (cumbia ? 0.28f : 0.18f); shouldSet = true;
            } else if (parameterName.contains("size") && isReverb) {
                value = christian ? 0.68f : (acoustic ? 0.58f : (urban ? 0.30f : 0.46f)); shouldSet = true;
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
        instance->prepareToPlay(currentSampleRate, currentBlockSize);
        loadedNames.add(description.name);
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
        externalPluginEnabled.clear();
        for (int i = 0; i < (int) externalPlugins.size(); ++i)
            externalPluginEnabled.push_back(i >= enabled.size() ? true : enabled[i]);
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

bool NIQSTARCHAINAIProcessor::openExternalPluginEditor(int slot) {
    if (!juce::MessageManager::getInstance()->isThisTheMessageThread() || slot < 0 || slot >= 10)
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

juce::AudioProcessorEditor* NIQSTARCHAINAIProcessor::createEditor() {
    return new NIQSTARCHAINAIEditor(*this);
}

void NIQSTARCHAINAIProcessor::getStateInformation(juce::MemoryBlock& dest) {
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, dest);
}

void NIQSTARCHAINAIProcessor::setStateInformation(const void* data, int size) {
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (xml && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new NIQSTARCHAINAIProcessor();
}
