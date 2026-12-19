#pragma once
#include <JuceHeader.h>
#include "DeEsserDSP.h"

class LaPautaDeEsserAudioProcessor : public juce::AudioProcessor
{
public:
    LaPautaDeEsserAudioProcessor();

    void prepareToPlay (double, int) override;
    void releaseResources() override;
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState state;

    // Medidores para la interfaz. El audio acumula el maximo desde la ultima lectura y la
    // interfaz los lee con exchange(), asi no se pierden picos aunque el bloque sea pequeno.
    std::atomic<float> energyDb { -120.0f };   // energia del SideChain (dBFS)
    std::atomic<float> reductionDb { 0.0f };   // atenuacion (dB, >= 0)
    std::atomic<float> peakL { 0.0f };         // pico de salida izquierdo (lineal)
    std::atomic<float> peakR { 0.0f };         // pico de salida derecho (lineal)

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameters();

private:
    static void storeMax (std::atomic<float>& target, float value) noexcept;

    LaPautaDSP::DeEsser dsp;
    std::atomic<float>* pThreshold = nullptr;
    std::atomic<float>* pFrequency = nullptr;
    std::atomic<float>* pDepth = nullptr;
    std::atomic<float>* pRelease = nullptr;
    std::atomic<float>* pOutput = nullptr;
    std::atomic<float>* pMode = nullptr;
    std::atomic<float>* pListen = nullptr;
    std::atomic<float>* pBypass = nullptr;
    std::atomic<float>* pScFilter = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LaPautaDeEsserAudioProcessor)
};
