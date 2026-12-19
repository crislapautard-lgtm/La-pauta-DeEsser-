#pragma once
#include <JuceHeader.h>

// Aspecto metalico gris/negro del DeEsser (botones, cajas de valor, combos y el fader de Threshold).
// Todo se dibuja a partir de medidas de diseno (arte de referencia de 1308 px de ancho) multiplicadas
// por `scale`, asi la interfaz se redimensiona sin perder proporciones.
class LaPautaLookAndFeel : public juce::LookAndFeel_V4
{
public:
    LaPautaLookAndFeel();

    // Pixeles reales por unidad de diseno. Lo actualiza el editor en resized().
    float scale = 480.0f / 1308.0f;

    juce::Font font (float designHeight, bool bold = false) const;

    // Cara metalica compartida por botones y cajas de valor. `area` ya esta en pixeles.
    void drawMetalFace (juce::Graphics&, juce::Rectangle<float> area, bool lit, bool olive, bool pressed) const;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;

    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;

    juce::Slider::SliderLayout getSliderLayout (juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LaPautaLookAndFeel)
};

// Caja oscura con un valor numerico que se cambia arrastrando arriba/abajo (como "5506" en la referencia).
class ValueBoxSlider : public juce::Slider
{
public:
    ValueBoxSlider (LaPautaLookAndFeel& lookAndFeelToUse, std::function<juce::String (double)> formatter, float designFontHeight)
        : lnf (lookAndFeelToUse), format (std::move (formatter)), fontHeight (designFontHeight)
    {
        setSliderStyle (juce::Slider::LinearBarVertical);
        setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        setSliderSnapsToMousePosition (false);
        setMouseDragSensitivity (220);
        setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    }

    void paint (juce::Graphics& g) override
    {
        lnf.drawMetalFace (g, getLocalBounds().toFloat().reduced (1.0f), false, false, isMouseButtonDown());
        g.setFont (lnf.font (fontHeight));
        const auto area = getLocalBounds().toFloat().reduced (4.0f * lnf.scale, 0.0f);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawText (format (getValue()), area.translated (0.0f, 1.2f * lnf.scale), juce::Justification::centred, false);
        g.setColour (juce::Colour (0xfff2f2f2));
        g.drawText (format (getValue()), area, juce::Justification::centred, false);
    }

private:
    LaPautaLookAndFeel& lnf;
    std::function<juce::String (double)> format;
    float fontHeight;
};
