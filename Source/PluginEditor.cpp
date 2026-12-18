#include "PluginEditor.h"
#include "FactoryPresets.h"
LaPautaDeEsserAudioProcessorEditor::LaPautaDeEsserAudioProcessorEditor(LaPautaDeEsserAudioProcessor& p):AudioProcessorEditor(&p),audio(p){
 auto setup=[&](juce::Slider& s,const juce::String& name){s.setSliderStyle(juce::Slider::LinearVertical);s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,48,15);s.setName(name);addAndMakeVisible(s);};
 setup(threshold,"Threshold");setup(frequency,"Frequency");setup(depth,"Atten");setup(release,"Release");setup(output,"Output");
 mode.addItem("Split",1);mode.addItem("Wide",2);addAndMakeVisible(mode);listen.setButtonText("Listen");bypass.setButtonText("Bypass");addAndMakeVisible(listen);addAndMakeVisible(bypass);
 int count=0;auto* ps=LaPautaPresets::getPresets(count);for(int i=0;i<count;++i)preset.addItem(ps[i].name,i+1);preset.setTextWhenNothingSelected("Presets");addAndMakeVisible(preset);
 title.setText("LA PAUTA  DeEsser",juce::dontSendNotification);title.setJustificationType(juce::Justification::centred);title.setColour(juce::Label::textColourId,juce::Colours::white);title.setFont(juce::Font(juce::FontOptions(13,juce::Font::bold)));addAndMakeVisible(title);
 aThreshold=std::make_unique<Attachment>(p.state,"threshold",threshold);aFrequency=std::make_unique<Attachment>(p.state,"frequency",frequency);aDepth=std::make_unique<Attachment>(p.state,"depth",depth);aRelease=std::make_unique<Attachment>(p.state,"release",release);aOutput=std::make_unique<Attachment>(p.state,"output",output);
 aMode=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.state,"mode",mode);aListen=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state,"listen",listen);aBypass=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state,"bypass",bypass);
 preset.onChange=[this]{if(preset.getSelectedId()>0)LaPautaPresets::applyPreset(audio.state,preset.getSelectedId()-1);};
 setResizable(true,true);setResizeLimits(189,189,360,360);setSize(189,189);startTimerHz(15);
}
void LaPautaDeEsserAudioProcessorEditor::paint(juce::Graphics& g){
 auto r=getLocalBounds().toFloat();g.fillAll(juce::Colour(0xffb9b9b5));g.setColour(juce::Colour(0xff222426));g.fillRect(r.removeFromTop(5));g.setColour(juce::Colour(0xff151719));g.drawRect(getLocalBounds(),2);
 g.setColour(juce::Colour(0xff34383b));g.fillRect(0,getHeight()-20,getWidth(),20);g.setColour(juce::Colours::white);g.setFont(juce::Font(juce::FontOptions(10,juce::Font::bold)));g.drawText("DeEsser  •  INPUT / GR / OUTPUT",4,getHeight()-18,getWidth()-8,16,juce::Justification::centredRight);
 g.setColour(juce::Colour(0xff777777));g.drawLine(5,32,(float)getWidth()-5,32,1);g.drawLine(5,132,(float)getWidth()-5,132,1);
 auto meter=[&](int x,float val,juce::Colour c){g.setColour(juce::Colour(0xff242628));g.fillRoundedRectangle((float)x,39,9,83,2);float h=juce::jmap(juce::jlimit(-60.0f,0.0f,val),-60.0f,0.0f,0.0f,81.0f);g.setColour(c);g.fillRoundedRectangle((float)x,120-h,9,h,2);};
 meter(7,audio.inputDb.load(),juce::Colour(0xff18a9e8));meter(getWidth()-17,-audio.reductionDb.load()*2.5f,juce::Colour(0xffef3b25));
 g.setColour(juce::Colours::black);g.setFont(juce::Font(juce::FontOptions(8)));g.drawText("IN",4,24,18,9,juce::Justification::centred);g.drawText("GR",getWidth()-22,24,18,9,juce::Justification::centred);
}
void LaPautaDeEsserAudioProcessorEditor::resized(){
 auto b=getLocalBounds().reduced(5);title.setBounds(b.removeFromTop(17));b.removeFromTop(2);
 auto top=b.removeFromTop(96);auto col=top.getWidth()/5;
 threshold.setBounds(top.removeFromLeft(col));frequency.setBounds(top.removeFromLeft(col));depth.setBounds(top.removeFromLeft(col));release.setBounds(top.removeFromLeft(col));output.setBounds(top);
 auto bottom=b.removeFromTop(24);mode.setBounds(bottom.removeFromLeft(48));listen.setBounds(bottom.removeFromLeft(48));bypass.setBounds(bottom.removeFromLeft(48));preset.setBounds(b.removeFromTop(22));
}
void LaPautaDeEsserAudioProcessorEditor::timerCallback(){repaint();}
