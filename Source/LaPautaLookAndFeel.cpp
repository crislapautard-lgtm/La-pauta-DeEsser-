#include "LaPautaLookAndFeel.h"

using juce::Colour;
using juce::Rectangle;

LaPautaLookAndFeel::LaPautaLookAndFeel()
{
    setColour (juce::ComboBox::textColourId, Colour (0xfff2f2f2));
    setColour (juce::PopupMenu::backgroundColourId, Colour (0xff2b2d2f));
    setColour (juce::PopupMenu::textColourId, Colour (0xffeeeeee));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Colour (0xfff2e600));
    setColour (juce::PopupMenu::highlightedTextColourId, Colour (0xff1b1b00));
}

juce::Font LaPautaLookAndFeel::font (float designHeight, bool bold) const
{
    return juce::Font (juce::FontOptions ("Tahoma", designHeight * scale, bold ? juce::Font::bold : juce::Font::plain));
}

void LaPautaLookAndFeel::drawMetalFace (juce::Graphics& g, Rectangle<float> r, bool lit, bool olive, bool pressed) const
{
    const float corner = 10.0f * scale;

    Colour top, mid, bottomTop, bottom;
    if (lit)        { top = Colour (0xfffffa3c); mid = Colour (0xfff0ea00); bottomTop = Colour (0xffd9d300); bottom = Colour (0xffb8b300); }
    else if (olive) { top = Colour (0xffa3a37c); mid = Colour (0xff8d8d69); bottomTop = Colour (0xff77775a); bottom = Colour (0xff5f5f47); }
    else            { top = Colour (0xff66686a); mid = Colour (0xff535557); bottomTop = Colour (0xff3d3e40); bottom = Colour (0xff2c2d2f); }

    if (pressed)
    {
        top = top.darker (0.25f); mid = mid.darker (0.25f);
        bottomTop = bottomTop.darker (0.25f); bottom = bottom.darker (0.25f);
    }

    juce::ColourGradient grad (top, 0.0f, r.getY(), bottom, 0.0f, r.getBottom(), false);
    grad.addColour (0.46, mid);
    grad.addColour (0.5, bottomTop);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, corner);

    // brillo superior fino
    g.setColour (juce::Colours::white.withAlpha (lit ? 0.35f : 0.18f));
    g.drawLine (r.getX() + corner, r.getY() + 2.0f * scale, r.getRight() - corner, r.getY() + 2.0f * scale, 1.5f * scale);

    g.setColour (juce::Colours::black);
    g.drawRoundedRectangle (r.reduced (1.2f * scale), corner, 2.8f * scale);
}

void LaPautaLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const Colour&, bool, bool down)
{
    const bool monitor = b.getProperties()["role"].toString() == "monitor";
    const bool lit = monitor && b.getToggleState();
    drawMetalFace (g, b.getLocalBounds().toFloat().reduced (0.5f), lit, monitor && ! lit, down);
}

juce::Font LaPautaLookAndFeel::getTextButtonFont (juce::TextButton& b, int)
{
    const auto size = (float) (double) b.getProperties().getWithDefault ("fontSize", 40.0);
    return font (size);
}

void LaPautaLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    const bool monitor = b.getProperties()["role"].toString() == "monitor";
    const bool dark = monitor; // en monitor (encendido u opaco) el texto es oscuro sobre amarillo/oliva
    const auto area = b.getLocalBounds().toFloat();

    g.setFont (getTextButtonFont (b, b.getHeight()));
    if (! dark)
    {
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawText (b.getButtonText(), area.translated (0.0f, 1.5f * scale), juce::Justification::centred, false);
    }
    g.setColour (dark ? Colour (0xff222200) : Colour (0xfff2f2f2));
    g.drawText (b.getButtonText(), area, juce::Justification::centred, false);
}

void LaPautaLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                                       int, int, int, int, juce::ComboBox& box)
{
    const auto r = Rectangle<float> (0.0f, 0.0f, (float) width, (float) height);
    drawMetalFace (g, r.reduced (0.5f), false, false, isButtonDown);

    const bool isFilter = box.getProperties()["kind"].toString() == "filter";
    const Colour ink (0xfff2f2f2);

    if (isFilter)
    {
        // Divisoria entre el icono del filtro y la flecha del menu
        const float splitX = r.getWidth() * 0.63f;
        g.setColour (juce::Colours::black);
        g.fillRect (splitX - 1.5f * scale, r.getY() + 3.0f * scale, 3.0f * scale, r.getHeight() - 6.0f * scale);

        // Icono de la curva: HighPass (subida y meseta) o BandPass (campana)
        const float ix = r.getX() + r.getWidth() * 0.11f, iy = r.getY() + r.getHeight() * 0.28f;
        const float iw = r.getWidth() * 0.38f, ih = r.getHeight() * 0.44f;
        juce::Path curve;
        if (box.getSelectedItemIndex() == 1)
        {
            curve.startNewSubPath (ix, iy + ih);
            curve.lineTo (ix + iw * 0.12f, iy + ih);
            curve.cubicTo (ix + iw * 0.36f, iy + ih, ix + iw * 0.36f, iy, ix + iw * 0.5f, iy);
            curve.cubicTo (ix + iw * 0.64f, iy, ix + iw * 0.64f, iy + ih, ix + iw * 0.88f, iy + ih);
            curve.lineTo (ix + iw, iy + ih);
        }
        else
        {
            curve.startNewSubPath (ix, iy + ih);
            curve.quadraticTo (ix + iw * 0.45f, iy + ih, ix + iw * 0.62f, iy);
            curve.lineTo (ix + iw, iy);
        }
        g.setColour (ink);
        g.strokePath (curve, juce::PathStrokeType (3.6f * scale, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float cx = splitX + (r.getWidth() - splitX) * 0.5f, cy = r.getCentreY();
        juce::Path arrow;
        arrow.addTriangle (cx - 11.0f * scale, cy - 6.0f * scale, cx + 11.0f * scale, cy - 6.0f * scale, cx, cy + 8.0f * scale);
        g.fillPath (arrow);
    }
    else
    {
        const float cx = r.getRight() - 24.0f * scale, cy = r.getCentreY();
        juce::Path arrow;
        arrow.addTriangle (cx - 9.0f * scale, cy - 5.0f * scale, cx + 9.0f * scale, cy - 5.0f * scale, cx, cy + 7.0f * scale);
        g.setColour (ink);
        g.fillPath (arrow);
    }
}

void LaPautaLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    if (box.getProperties()["kind"].toString() == "filter")
    {
        label.setBounds (0, 0, 0, 0);
        return;
    }

    label.setBounds (juce::roundToInt (12.0f * scale), 0, box.getWidth() - juce::roundToInt (52.0f * scale), box.getHeight());
    label.setFont (getComboBoxFont (box));
}

juce::Font LaPautaLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return font (30.0f);
}

juce::Font LaPautaLookAndFeel::getPopupMenuFont()
{
    return juce::Font (juce::FontOptions ("Tahoma", juce::jmax (13.0f, 34.0f * scale), juce::Font::plain));
}

juce::Slider::SliderLayout LaPautaLookAndFeel::getSliderLayout (juce::Slider& s)
{
    // Sin caja de texto y sin sangrado: el recorrido del fader coincide exactamente con la escala del medidor.
    // La propiedad "inset" deja margen arriba/abajo para que el asa no quede recortada en los extremos.
    juce::Slider::SliderLayout layout;
    const int inset = (int) s.getProperties().getWithDefault ("inset", 0);
    layout.sliderBounds = s.getLocalBounds().reduced (0, inset);
    layout.textBoxBounds = {};
    return layout;
}

void LaPautaLookAndFeel::drawLinearSlider (juce::Graphics& g, int, int y, int, int height,
                                           float sliderPos, float, float, juce::Slider::SliderStyle, juce::Slider& s)
{
    const float cx = 86.0f * scale; // centro del carril dentro del componente

    // Canal hundido
    const float troughTop = (float) y - 10.0f * scale;
    const float troughBottom = (float) (y + height) + 15.0f * scale;
    const Rectangle<float> trough (cx - 31.5f * scale, troughTop, 63.0f * scale, troughBottom - troughTop);
    g.setColour (juce::Colours::black.withAlpha (0.13f));
    g.fillRoundedRectangle (trough, 10.0f * scale);

    // Carril negro
    const Rectangle<float> track (cx - 8.0f * scale, (float) y + 10.0f * scale, 16.0f * scale, (float) height - 5.0f * scale);
    g.setColour (Colour (0xff070707));
    g.fillRoundedRectangle (track, 8.0f * scale);

    // Asa con el valor
    const float cy = juce::jlimit ((float) y, (float) (y + height), sliderPos);
    const Rectangle<float> thumb (8.0f * scale, cy - 34.0f * scale, 145.0f * scale, 68.0f * scale);
    drawMetalFace (g, thumb, false, false, s.isMouseButtonDown());

    // Agarre (tres rayas verticales a la izquierda)
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    for (int i = 0; i < 3; ++i)
        g.fillRect (thumb.getX() + (14.0f + 7.0f * (float) i) * scale, cy - 17.0f * scale, 3.0f * scale, 34.0f * scale);

    g.setFont (font (40.0f));
    const auto textArea = thumb.withTrimmedLeft (38.0f * scale);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawText (juce::String (s.getValue(), 1), textArea.translated (0.0f, 1.2f * scale), juce::Justification::centred, false);
    g.setColour (Colour (0xfff2f2f2));
    g.drawText (juce::String (s.getValue(), 1), textArea, juce::Justification::centred, false);

    // Flecha que apunta al medidor
    juce::Path arrow;
    const float ax = thumb.getRight() + 3.0f * scale;
    arrow.addTriangle (ax, cy - 17.0f * scale, ax, cy + 17.0f * scale, ax + 21.0f * scale, cy);
    g.setColour (Colour (0xffcfcfcb));
    g.fillPath (arrow);
    g.setColour (Colour (0xff262626));
    g.strokePath (arrow, juce::PathStrokeType (2.0f * scale));
}
