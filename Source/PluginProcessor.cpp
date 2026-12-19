#include "PluginProcessor.h"
#include "PluginEditor.h"
LaPautaDeEsserAudioProcessor::LaPautaDeEsserAudioProcessor()
: AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)),state(*this,nullptr,"PARAMETERS",createParameters()) {}
juce::AudioProcessorValueTreeState::ParameterLayout LaPautaDeEsserAudioProcessor::createParameters(){
 using namespace juce; std::vector<std::unique_ptr<RangedAudioParameter>> p;
 p.push_back(std::make_unique<AudioParameterFloat>("threshold","Threshold",NormalisableRange<float>(-80,0,0.1f),-36));
 p.push_back(std::make_unique<AudioParameterFloat>("frequency","Frequency",NormalisableRange<float>(2000,16000,1,0.45f),5506));
 p.push_back(std::make_unique<AudioParameterFloat>("depth","Atten",NormalisableRange<float>(0,24,0.1f),8));
 p.push_back(std::make_unique<AudioParameterFloat>("release","Release",NormalisableRange<float>(20,500,1,0.5f),120));
 p.push_back(std::make_unique<AudioParameterFloat>("output","Output",NormalisableRange<float>(-12,12,0.1f),0));
 p.push_back(std::make_unique<AudioParameterChoice>("mode","Mode",StringArray{"Split","Wide"},0));
 p.push_back(std::make_unique<AudioParameterBool>("listen","Listen",false));
 p.push_back(std::make_unique<AudioParameterBool>("bypass","Bypass",false));
 return {p.begin(),p.end()};
}
void LaPautaDeEsserAudioProcessor::prepareToPlay(double rate,int){
 sr=rate; juce::dsp::ProcessSpec spec{rate,512,1}; bandL.prepare(spec);bandR.prepare(spec); bandL.setType(juce::dsp::StateVariableTPTFilterType::bandpass); bandR.setType(juce::dsp::StateVariableTPTFilterType::bandpass); bandL.setResonance(0.8f); bandR.setResonance(0.8f);
 envL=envR=0;
}
void LaPautaDeEsserAudioProcessor::releaseResources(){}
bool LaPautaDeEsserAudioProcessor::isBusesLayoutSupported(const BusesLayout& l) const{return l.getMainInputChannelSet()==juce::AudioChannelSet::stereo()&&l.getMainOutputChannelSet()==juce::AudioChannelSet::stereo();}
void LaPautaDeEsserAudioProcessor::processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer&){
 juce::ScopedNoDenormals no; auto n=b.getNumSamples(); if(n==0)return;
 const float threshold=state.getRawParameterValue("threshold")->load(),freq=state.getRawParameterValue("frequency")->load(),depth=state.getRawParameterValue("depth")->load(),rel=state.getRawParameterValue("release")->load(),out=state.getRawParameterValue("output")->load();
 const int mode=(int)state.getRawParameterValue("mode")->load(); const bool listen=state.getRawParameterValue("listen")->load()>0.5f,bypass=state.getRawParameterValue("bypass")->load()>0.5f;
 bandL.setCutoffFrequency(freq); bandR.setCutoffFrequency(freq);
 const float releaseC=std::exp(-1.0f/(float)(sr*rel*0.001)); const float attackC=std::exp(-1.0f/(float)(sr*0.002)); const float outGain=juce::Decibels::decibelsToGain(out);
 float peakIn=0,peakOut=0,peakL=0,peakR=0,maxRed=0;
 for(int i=0;i<n;++i){ for(int ch=0;ch<2;++ch){
  float x=b.getSample(ch,i); peakIn=juce::jmax(peakIn,std::abs(x));
  float band=ch==0?bandL.processSample(0,x):bandR.processSample(0,x); float& env=ch==0?envL:envR;
  float a=std::abs(band); env=a>env?attackC*env+(1-attackC)*a:releaseC*env+(1-releaseC)*a;
  float db=juce::Decibels::gainToDecibels(env+1.0e-9f); float over=juce::jmax(0.0f,db-threshold);
  float reduction=juce::jmin(depth,over*0.72f); maxRed=juce::jmax(maxRed,reduction);
  float gain=juce::Decibels::decibelsToGain(-reduction);
  float y=listen?band:(mode==0?x-band+band*gain:x*gain);
  if(bypass)y=x; y*=outGain; b.setSample(ch,i,y); peakOut=juce::jmax(peakOut,std::abs(y)); if(ch==0) peakL=juce::jmax(peakL,std::abs(y)); else peakR=juce::jmax(peakR,std::abs(y));
 }}
 inputDb.store(juce::Decibels::gainToDecibels(peakIn+1.0e-9f)); outputDb.store(juce::Decibels::gainToDecibels(peakOut+1.0e-9f)); outputLDb.store(juce::Decibels::gainToDecibels(peakL+1.0e-9f)); outputRDb.store(juce::Decibels::gainToDecibels(peakR+1.0e-9f)); reductionDb.store(bypass?0.0f:maxRed);
}
void LaPautaDeEsserAudioProcessor::getStateInformation(juce::MemoryBlock& d){auto x=state.copyState();std::unique_ptr<juce::XmlElement> xml(x.createXml());copyXmlToBinary(*xml,d);}
void LaPautaDeEsserAudioProcessor::setStateInformation(const void* data,int size){std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data,size));if(xml&&xml->hasTagName(state.state.getType()))state.replaceState(juce::ValueTree::fromXml(*xml));}
juce::AudioProcessorEditor* LaPautaDeEsserAudioProcessor::createEditor(){ return new LaPautaDeEsserAudioProcessorEditor(*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new LaPautaDeEsserAudioProcessor();}
