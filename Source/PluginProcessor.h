#pragma once
#include <JuceHeader.h>
class LaPautaDeEsserAudioProcessor : public juce::AudioProcessor {
public:
 LaPautaDeEsserAudioProcessor();
 void prepareToPlay(double,int) override; void releaseResources() override;
 bool isBusesLayoutSupported(const BusesLayout&) const override;
 void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
 juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override{return true;}
 const juce::String getName() const override{return JucePlugin_Name;}
 bool acceptsMidi() const override{return false;} bool producesMidi() const override{return false;} bool isMidiEffect() const override{return false;}
 double getTailLengthSeconds() const override{return 0.0;} int getNumPrograms() override{return 1;} int getCurrentProgram() override{return 0;}
 void setCurrentProgram(int) override{} const juce::String getProgramName(int) override{return {};} void changeProgramName(int,const juce::String&) override{}
 void getStateInformation(juce::MemoryBlock&) override; void setStateInformation(const void*,int) override;
 juce::AudioProcessorValueTreeState state;
 std::atomic<float> inputDb{-80.0f}, reductionDb{0.0f}, outputDb{-80.0f}, outputLDb{-80.0f}, outputRDb{-80.0f};
 static juce::AudioProcessorValueTreeState::ParameterLayout createParameters();
private:
 juce::dsp::StateVariableTPTFilter<float> bandL,bandR;
 float envL=0,envR=0; double sr=44100.0;
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LaPautaDeEsserAudioProcessor)
};
