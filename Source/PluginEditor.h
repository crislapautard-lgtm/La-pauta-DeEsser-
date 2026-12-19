#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class LaPautaDeEsserAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit LaPautaDeEsserAudioProcessorEditor(LaPautaDeEsserAudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawMeter(juce::Graphics&, juce::Rectangle<int>, float, juce::Colour, const juce::String&, const juce::String&);
    LaPautaDeEsserAudioProcessor& audio;

    juce::Slider threshold, frequency, depth, release, output;
    juce::ComboBox mode, preset;
    juce::ToggleButton listen, bypass;
    juce::TextButton monitorAudio, monitorSidechain;
    juce::Label title, thresholdCaption, attenCaption, outputCaption, frequencyCaption, sidechainCaption;
    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<Attachment> aThreshold, aFrequency, aDepth, aRelease, aOutput;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> aMode;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> aListen, aBypass;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LaPautaDeEsserAudioProcessorEditor)
};
