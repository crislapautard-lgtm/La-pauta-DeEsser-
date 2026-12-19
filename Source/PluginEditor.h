#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "LaPautaLookAndFeel.h"

// Interfaz de LA PAUTA DeEsser. El arte esta construido en coordenadas de "diseno" (1308 x 1181) y se
// escala al tamano real de la ventana. El fondo se dibuja una sola vez en una imagen en cache; solo los
// medidores y los numeros se repintan, a 30 Hz y unicamente cuando su valor cambia.
class LaPautaDeEsserAudioProcessorEditor : public juce::AudioProcessorEditor,
                                           private juce::Timer
{
public:
    explicit LaPautaDeEsserAudioProcessorEditor (LaPautaDeEsserAudioProcessor&);
    ~LaPautaDeEsserAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void rebuildBackground (float pixelScale);
    void paintBackground (juce::Graphics&) const;   // coordenadas de diseno
    void paintMeters (juce::Graphics&) const;       // coordenadas de diseno
    void repaintDesignArea (float x, float y, float w, float h);

    LaPautaDeEsserAudioProcessor& audio;
    LaPautaLookAndFeel lnf;
    juce::ComponentBoundsConstrainer constrainer;

    // Panel izquierdo
    juce::TextButton modeButton;                    // Split / Wide
    ValueBoxSlider frequencyBox;
    juce::ComboBox scFilterBox;
    juce::TextButton audioMonitorButton { "Audio" };
    juce::TextButton scMonitorButton { "S Chain" };

    // Panel central
    juce::Slider thresholdSlider;

    // Franja inferior (controles que ya existian: presets, release, rango, salida y bypass)
    juce::ComboBox presetBox;
    ValueBoxSlider releaseBox, rangeBox, outputBox;
    juce::TextButton bypassButton { "Bypass" };

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> thresholdAttach, frequencyAttach, releaseAttach, rangeAttach, outputAttach;
    std::unique_ptr<ComboAttachment> scFilterAttach;
    std::unique_ptr<ButtonAttachment> bypassAttach;
    juce::ParameterAttachment modeAttach, listenAttach;
    bool isWide = false;

    // Medidores (valores mostrados, con caida suave)
    float energyShown = -120.0f, attenShown = 0.0f, outLShown = -120.0f, outRShown = -120.0f;
    juce::String energyText, attenText, outLText, outRText;
    float energyY = 0.0f, attenY = 0.0f, outLY = 0.0f, outRY = 0.0f;
    juce::String centerKey, rightKey;

    juce::Image background;
    float backgroundScale = 0.0f;
    float s = 480.0f / 1308.0f;   // pixeles por unidad de diseno

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LaPautaDeEsserAudioProcessorEditor)
};
