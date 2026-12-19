#include "PluginProcessor.h"
#include "PluginEditor.h"

LaPautaDeEsserAudioProcessor::LaPautaDeEsserAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "PARAMETERS", createParameters())
{
    pThreshold = state.getRawParameterValue ("threshold");
    pFrequency = state.getRawParameterValue ("frequency");
    pDepth     = state.getRawParameterValue ("depth");
    pRelease   = state.getRawParameterValue ("release");
    pOutput    = state.getRawParameterValue ("output");
    pMode      = state.getRawParameterValue ("mode");
    pListen    = state.getRawParameterValue ("listen");
    pBypass    = state.getRawParameterValue ("bypass");
    pScFilter  = state.getRawParameterValue ("scfilter");
}

juce::AudioProcessorValueTreeState::ParameterLayout LaPautaDeEsserAudioProcessor::createParameters()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    // Los identificadores no cambian respecto a versiones anteriores: los proyectos guardados siguen cargando.
    p.push_back (std::make_unique<AudioParameterFloat> ("threshold", "Threshold", NormalisableRange<float> (-80.0f, 0.0f, 0.1f), -36.0f));
    p.push_back (std::make_unique<AudioParameterFloat> ("frequency", "Frequency", NormalisableRange<float> (2000.0f, 16000.0f, 1.0f, 0.45f), 5506.0f));
    p.push_back (std::make_unique<AudioParameterFloat> ("depth", "Atten", NormalisableRange<float> (0.0f, 24.0f, 0.1f), 8.0f));
    p.push_back (std::make_unique<AudioParameterFloat> ("release", "Release", NormalisableRange<float> (20.0f, 500.0f, 1.0f, 0.5f), 120.0f));
    p.push_back (std::make_unique<AudioParameterFloat> ("output", "Output", NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f));
    p.push_back (std::make_unique<AudioParameterChoice> ("mode", "Mode", StringArray { "Split", "Wide" }, 0));
    p.push_back (std::make_unique<AudioParameterBool> ("listen", "Listen", false));
    p.push_back (std::make_unique<AudioParameterBool> ("bypass", "Bypass", false));
    // Nuevo: filtro del SideChain (como en la referencia). Va al final para no alterar el orden anterior.
    p.push_back (std::make_unique<AudioParameterChoice> ("scfilter", "SideChain", StringArray { "HighPass", "BandPass" }, 0));

    return { p.begin(), p.end() };
}

void LaPautaDeEsserAudioProcessor::prepareToPlay (double sampleRate, int)
{
    dsp.prepare (sampleRate);
}

void LaPautaDeEsserAudioProcessor::releaseResources() {}

void LaPautaDeEsserAudioProcessor::reset()
{
    dsp.reset();
}

bool LaPautaDeEsserAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void LaPautaDeEsserAudioProcessor::storeMax (std::atomic<float>& target, float value) noexcept
{
    float current = target.load (std::memory_order_relaxed);
    while (value > current && ! target.compare_exchange_weak (current, value, std::memory_order_relaxed)) {}
}

void LaPautaDeEsserAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    if (numSamples == 0 || buffer.getNumChannels() < 2)
        return;

    LaPautaDSP::DeEsser::Params p;
    p.thresholdDb = pThreshold->load();
    p.frequency   = pFrequency->load();
    p.rangeDb     = pDepth->load();
    p.releaseMs   = pRelease->load();
    p.outputDb    = pOutput->load();
    p.split       = static_cast<int> (pMode->load() + 0.5f) == 0;
    p.listen      = pListen->load() > 0.5f;
    p.bypass      = pBypass->load() > 0.5f;
    p.bandPass    = static_cast<int> (pScFilter->load() + 0.5f) == 1;

    const auto m = dsp.process (buffer.getWritePointer (0), buffer.getWritePointer (1), numSamples, p);

    storeMax (energyDb, m.energyDb);
    storeMax (reductionDb, m.reductionDb);
    storeMax (peakL, m.peakL);
    storeMax (peakR, m.peakR);
}

void LaPautaDeEsserAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto copy = state.copyState();
    std::unique_ptr<juce::XmlElement> xml (copy.createXml());
    copyXmlToBinary (*xml, destData);
}

void LaPautaDeEsserAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (state.state.getType()))
        state.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* LaPautaDeEsserAudioProcessor::createEditor()
{
    return new LaPautaDeEsserAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LaPautaDeEsserAudioProcessor();
}
