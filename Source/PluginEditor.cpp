#include "PluginEditor.h"
#include "FactoryPresets.h"

using juce::Colour;
using juce::Rectangle;

namespace
{
    // ---- Medidas del arte de referencia (1308 x 1181) -------------------------------------------------
    constexpr float kDesignW = 1308.0f, kDesignH = 1181.0f;

    constexpr float kBarW = 62.0f, kBarTop = 122.0f, kBarH = 793.0f;       // canal de cada medidor
    constexpr float kInnerTop = 128.0f, kInnerBottom = 909.0f;             // zona luminosa dentro del canal
    constexpr float kBlueX = 521.0f, kRedX = 702.0f, kOutLX = 977.0f, kOutRX = 1182.0f;

    // Energia del SideChain: 0 dB arriba, -80 dB abajo (la misma escala del fader Threshold).
    float energyToY (float db)  { return 132.0f + (-juce::jlimit (-80.0f, 0.0f, db)) * 9.6f; }

    // Salida: 0 dB arriba, -30 dB abajo.
    float outputToY (float db)  { return 128.0f + (-juce::jlimit (-30.0f, 0.0f, db)) * (775.0f / 30.0f); }

    // Atenuacion: escala no lineal de la referencia (0, -3, -6, -12, -18, Inf).
    float attenToY (float reductionDb)
    {
        static constexpr float db[] = { 0.0f, 3.0f, 6.0f, 12.0f, 18.0f, 40.0f };
        static constexpr float ys[] = { 132.0f, 216.0f, 320.0f, 520.0f, 722.0f, 902.0f };
        const float r = juce::jlimit (0.0f, 40.0f, reductionDb);
        for (int i = 1; i < 6; ++i)
            if (r <= db[i])
                return juce::jmap (r, db[i - 1], db[i], ys[i - 1], ys[i]);
        return ys[5];
    }

    juce::Font designFont (float height, bool bold = false)
    {
        return juce::Font (juce::FontOptions ("Tahoma", height, bold ? juce::Font::bold : juce::Font::plain));
    }

    float textWidth (const juce::Font& f, const juce::String& t)
    {
        juce::GlyphArrangement ga;
        ga.addLineOfText (f, t, 0.0f, 0.0f);
        return ga.getBoundingBox (0, -1, true).getWidth();
    }

    juce::String levelText (float db)
    {
        if (db <= -90.0f) return "-inf";
        if (std::abs (db) < 0.05f) return "0.0";
        return juce::String (db, 1);
    }

    juce::String fmtFreq (double v)    { return juce::String ((int) std::lround (v)); }
    juce::String fmtRelease (double v) { return "Rel " + juce::String ((int) std::lround (v)) + " ms"; }
    juce::String fmtRange (double v)   { return "Range " + juce::String (v, 1) + " dB"; }
    juce::String fmtOutput (double v)  { return "Out " + juce::String (v >= 0.0 ? "+" : "") + juce::String (v, 1) + " dB"; }
}

LaPautaDeEsserAudioProcessorEditor::LaPautaDeEsserAudioProcessorEditor (LaPautaDeEsserAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audio (p),
      frequencyBox (lnf, fmtFreq, 40.0f),
      releaseBox (lnf, fmtRelease, 28.0f),
      rangeBox (lnf, fmtRange, 28.0f),
      outputBox (lnf, fmtOutput, 28.0f),
      modeAttach (*p.state.getParameter ("mode"),
                  [this] (float v)
                  {
                      isWide = v >= 0.5f;
                      modeButton.setButtonText (isWide ? "Wide" : "Split");
                      modeButton.repaint();
                  }),
      listenAttach (*p.state.getParameter ("listen"),
                    [this] (float v)
                    {
                        const bool sideChain = v >= 0.5f;
                        audioMonitorButton.setToggleState (! sideChain, juce::dontSendNotification);
                        scMonitorButton.setToggleState (sideChain, juce::dontSendNotification);
                    })
{
    setLookAndFeel (&lnf);

    // --- Panel izquierdo ---
    modeButton.setButtonText ("Split");
    modeButton.getProperties().set ("fontSize", 40.0);
    modeButton.onClick = [this] { modeAttach.setValueAsCompleteGesture (isWide ? 0.0f : 1.0f); };
    addAndMakeVisible (modeButton);

    addAndMakeVisible (frequencyBox);
    frequencyAttach = std::make_unique<SliderAttachment> (p.state, "frequency", frequencyBox);

    scFilterBox.addItem ("High Pass", 1);
    scFilterBox.addItem ("Band Pass", 2);
    scFilterBox.getProperties().set ("kind", "filter");
    addAndMakeVisible (scFilterBox);
    scFilterAttach = std::make_unique<ComboAttachment> (p.state, "scfilter", scFilterBox);

    for (auto* b : { &audioMonitorButton, &scMonitorButton })
    {
        b->getProperties().set ("role", "monitor");
        b->getProperties().set ("fontSize", 38.0);
        addAndMakeVisible (*b);
    }
    audioMonitorButton.onClick = [this] { listenAttach.setValueAsCompleteGesture (0.0f); };
    scMonitorButton.onClick = [this] { listenAttach.setValueAsCompleteGesture (1.0f); };

    // --- Panel central ---
    thresholdSlider.setSliderStyle (juce::Slider::LinearVertical);
    thresholdSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    thresholdSlider.setSliderSnapsToMousePosition (false);
    addAndMakeVisible (thresholdSlider);
    thresholdAttach = std::make_unique<SliderAttachment> (p.state, "threshold", thresholdSlider);

    // --- Franja inferior: lo que ya existia (presets, release, rango maximo, salida, bypass) ---
    int numPresets = 0;
    const auto* presets = LaPautaPresets::getPresets (numPresets);
    for (int i = 0; i < numPresets; ++i)
        presetBox.addItem (presets[i].name, i + 1);
    presetBox.setTextWhenNothingSelected ("Presets");
    presetBox.onChange = [this]
    {
        if (presetBox.getSelectedId() > 0)
            LaPautaPresets::applyPreset (audio.state, presetBox.getSelectedId() - 1);
    };
    addAndMakeVisible (presetBox);

    addAndMakeVisible (releaseBox);
    addAndMakeVisible (rangeBox);
    addAndMakeVisible (outputBox);
    releaseAttach = std::make_unique<SliderAttachment> (p.state, "release", releaseBox);
    rangeAttach = std::make_unique<SliderAttachment> (p.state, "depth", rangeBox);
    outputAttach = std::make_unique<SliderAttachment> (p.state, "output", outputBox);

    bypassButton.setClickingTogglesState (true);
    bypassButton.getProperties().set ("role", "monitor");
    bypassButton.getProperties().set ("fontSize", 28.0);
    addAndMakeVisible (bypassButton);
    bypassAttach = std::make_unique<ButtonAttachment> (p.state, "bypass", bypassButton);

    // --- Ventana: proporcion fija igual a la referencia, redimensionable ---
    constrainer.setFixedAspectRatio ((double) kDesignW / (double) kDesignH);
    constrainer.setSizeLimits (360, 325, 960, 867);
    setConstrainer (&constrainer);
    setResizable (true, true);
    setSize (480, 433);

    modeAttach.sendInitialUpdate();
    listenAttach.sendInitialUpdate();

    startTimerHz (30);
}

LaPautaDeEsserAudioProcessorEditor::~LaPautaDeEsserAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

// ------------------------------------------------------------------------------------------------
void LaPautaDeEsserAudioProcessorEditor::resized()
{
    s = (float) getWidth() / kDesignW;
    lnf.scale = s;

    auto area = [this] (float x, float y, float w, float h)
    {
        return Rectangle<float> (x * s, y * s, w * s, h * s).toNearestInt();
    };

    modeButton.setBounds (area (62, 130, 184, 68));
    frequencyBox.setBounds (area (62, 395, 184, 68));
    scFilterBox.setBounds (area (62, 575, 184, 67));
    audioMonitorButton.setBounds (area (62, 828, 184, 66));
    scMonitorButton.setBounds (area (62, 896, 184, 66));

    thresholdSlider.getProperties().set ("inset", juce::roundToInt (40.0f * s));
    thresholdSlider.setBounds (area (342, 92, 180, 848));
    thresholdSlider.setMouseDragSensitivity (juce::jmax (50, juce::roundToInt (768.0f * s)));

    presetBox.setBounds (area (24, 1072, 210, 62));
    releaseBox.setBounds (area (244, 1072, 160, 62));
    rangeBox.setBounds (area (414, 1072, 160, 62));
    outputBox.setBounds (area (584, 1072, 150, 62));
    bypassButton.setBounds (area (744, 1072, 100, 62));

    background = juce::Image();
}

// ------------------------------------------------------------------------------------------------
void LaPautaDeEsserAudioProcessorEditor::rebuildBackground (float pixelScale)
{
    backgroundScale = pixelScale;
    background = juce::Image (juce::Image::ARGB,
                              juce::jmax (1, juce::roundToInt ((float) getWidth() * pixelScale)),
                              juce::jmax (1, juce::roundToInt ((float) getHeight() * pixelScale)),
                              true);
    juce::Graphics g (background);
    g.addTransform (juce::AffineTransform::scale (pixelScale * s));
    paintBackground (g);
}

void LaPautaDeEsserAudioProcessorEditor::paint (juce::Graphics& g)
{
    const float ps = g.getInternalContext().getPhysicalPixelScaleFactor();
    if (background.isNull() || std::abs (ps - backgroundScale) > 0.01f)
        rebuildBackground (ps);

    g.drawImage (background, getLocalBounds().toFloat());

    g.addTransform (juce::AffineTransform::scale (s));
    paintMeters (g);
}

// ------------------------------------------------------------------------------------------------
void LaPautaDeEsserAudioProcessorEditor::paintBackground (juce::Graphics& g) const
{
    g.fillAll (Colour (0xff101010));

    // Paneles metalicos gris claro con el sombreado superior de la referencia
    auto panel = [&g] (Rectangle<float> r)
    {
        juce::ColourGradient grad (Colour (0xff8d8d8a), 0.0f, r.getY(), Colour (0xffc9c9c5), 0.0f, r.getBottom(), false);
        grad.addColour (0.035, Colour (0xffd9d9d5));
        grad.addColour (0.55, Colour (0xffd4d4d0));
        g.setGradientFill (grad);
        g.fillRect (r);
    };
    panel ({ 0.0f, 0.0f, 312.0f, 266.0f });
    panel ({ 0.0f, 272.0f, 312.0f, 431.0f });
    panel ({ 0.0f, 709.0f, 312.0f, 323.0f });
    panel ({ 320.0f, 0.0f, 585.0f, 1032.0f });
    panel ({ 915.0f, 0.0f, 393.0f, 1032.0f });

    // --- Etiquetas ---
    const Colour ink (0xff1e1e1e);
    g.setColour (ink);
    g.setFont (designFont (42.0f));
    auto label = [&g] (const juce::String& text, float cx, float cy, float w = 260.0f)
    {
        g.drawText (text, Rectangle<float> (cx - w * 0.5f, cy - 25.0f, w, 50.0f), juce::Justification::centred, false);
    };
    label ("Audio", 152.0f, 75.0f);
    label ("Frequency", 152.0f, 340.0f);
    label ("SideChain", 152.0f, 520.0f);
    label ("Monitor", 152.0f, 772.0f);
    label ("Threshold", 506.0f, 75.0f);
    label ("Atten", 732.0f, 75.0f, 160.0f);
    label ("Output", 1112.0f, 75.0f, 170.0f);

    // Corchetes de Threshold y Output
    g.setColour (Colour (0xff4a4a4a));
    auto bracket = [&g] (float x0, float x1, float yTop, bool leftSide)
    {
        juce::Path p;
        if (leftSide) { p.startNewSubPath (x0, yTop + 11.0f); p.lineTo (x0, yTop); p.lineTo (x1, yTop); }
        else          { p.startNewSubPath (x0, yTop); p.lineTo (x1, yTop); p.lineTo (x1, yTop + 11.0f); }
        g.strokePath (p, juce::PathStrokeType (3.0f));
    };
    bracket (378.0f, 408.0f, 80.0f, true);
    bracket (610.0f, 640.0f, 80.0f, false);
    bracket (978.0f, 1032.0f, 80.0f, true);
    bracket (1190.0f, 1244.0f, 80.0f, false);

    // --- Canales de los medidores ---
    auto trough = [&g] (float x)
    {
        const Rectangle<float> bar (x, kBarTop, kBarW, kBarH);
        g.setColour (Colour (0xff060606));
        g.fillRoundedRectangle (bar.expanded (3.0f), 10.0f);
        const Rectangle<float> inner (x + 6.0f, kInnerTop, kBarW - 12.0f, kInnerBottom - kInnerTop);
        juce::ColourGradient grad (Colour (0xff1b1b1b), inner.getX(), 0.0f, Colour (0xff1f1f1f), inner.getRight(), 0.0f, false);
        grad.addColour (0.3, Colour (0xff4f4f4f));
        grad.addColour (0.55, Colour (0xff343434));
        g.setGradientFill (grad);
        g.fillRoundedRectangle (inner, 4.0f);
    };
    trough (kBlueX);
    trough (kRedX);
    trough (kOutLX);
    trough (kOutRX);

    // --- Escala de energia (azul): 0 a 80 ---
    g.setFont (designFont (38.0f));
    for (int db = 0; db <= 80; db += 2)
    {
        const float y = 132.0f + (float) db * 9.6f;
        const bool major = db % 20 == 0;
        const float len = major ? 24.0f : (db % 10 == 0 ? 18.0f : 11.0f);
        g.setColour (major ? Colour (0xff2b2b2b) : Colour (0xff7b7b78));
        g.fillRect (594.0f, y - 1.0f, len, 2.0f);
        if (major)
        {
            g.setColour (ink);
            g.drawText (juce::String (db), Rectangle<float> (624.0f, y - 20.0f, 70.0f, 40.0f), juce::Justification::centredLeft, false);
        }
    }

    // --- Escala de atenuacion (rojo): 0, -3, -6, -12, -18, Inf ---
    for (int r = 0; r <= 18; ++r)
    {
        const bool major = (r == 0 || r == 3 || r == 6 || r == 12 || r == 18);
        const float y = attenToY ((float) r);
        g.setColour (major ? Colour (0xff2b2b2b) : Colour (0xff7b7b78));
        g.fillRect (774.0f, y - 1.0f, major ? 24.0f : 11.0f, 2.0f);
        if (major)
        {
            g.setColour (ink);
            g.drawText (r == 0 ? juce::String ("0") : "-" + juce::String (r),
                        Rectangle<float> (806.0f, y - 20.0f, 90.0f, 40.0f), juce::Justification::centredLeft, false);
        }
    }
    g.setColour (Colour (0xff2b2b2b));
    g.fillRect (774.0f, 901.0f, 24.0f, 2.0f);
    g.setColour (ink);
    g.drawText ("Inf", Rectangle<float> (806.0f, 882.0f, 90.0f, 40.0f), juce::Justification::centredLeft, false);

    // --- Escala de salida (naranja): 0 a -30 dB entre los dos medidores ---
    for (int db = 0; db <= 30; ++db)
    {
        const float y = outputToY ((float) -db);
        const bool major = db % 6 == 0;
        const float len = major ? 26.0f : 12.0f;
        g.setColour (major ? Colour (0xff2b2b2b) : Colour (0xff7b7b78));
        g.fillRect (1047.0f, y - 1.0f, len, 2.0f);
        g.fillRect (1175.0f - len, y - 1.0f, len, 2.0f);
        if (major)
        {
            g.setColour (ink);
            g.drawText (db == 0 ? juce::String ("0") : "-" + juce::String (db),
                        Rectangle<float> (1075.0f, y - 20.0f, 72.0f, 40.0f), juce::Justification::centred, false);
        }
    }

    // --- Cajas de valores numericos ---
    auto valueFrame = [&g] (Rectangle<float> r)
    {
        g.setColour (Colour (0xffdcdcd8));
        g.fillRect (r);
        g.setColour (Colour (0xff252525));
        g.drawRect (r, 2.5f);
    };
    valueFrame ({ 488.0f, 945.0f, 127.0f, 50.0f });
    valueFrame ({ 668.0f, 945.0f, 127.0f, 50.0f });
    valueFrame ({ 977.0f, 945.0f, 125.0f, 50.0f });
    valueFrame ({ 1117.0f, 945.0f, 126.0f, 50.0f });

    // --- Franja inferior oscura con el nombre ---
    {
        const Rectangle<float> strip (0.0f, 1032.0f, kDesignW, kDesignH - 1032.0f);
        juce::ColourGradient grad (Colour (0xff0b0c0d), 0.0f, strip.getY(), Colour (0xff25272a), 0.0f, strip.getBottom(), false);
        grad.addColour (0.05, Colour (0xff0b0c0d));
        grad.addColour (0.10, Colour (0xff5d6063));
        grad.addColour (0.32, Colour (0xff3a3d40));
        g.setGradientFill (grad);
        g.fillRect (strip);

        const auto big = designFont (50.0f, true);
        const auto small = designFont (34.0f, true);
        const float wBig = textWidth (big, "DeEsser") + 6.0f;
        const float wSmall = textWidth (small, "LA PAUTA") + 6.0f;
        const float right = 1284.0f, gap = 16.0f;
        const float cy = 1106.0f;

        g.setFont (big);
        g.setColour (Colour (0xff000000).withAlpha (0.6f));
        g.drawText ("DeEsser", Rectangle<float> (right - wBig + 1.5f, cy - 40.0f + 2.0f, wBig, 80.0f), juce::Justification::centredRight, false);
        g.setColour (Colour (0xfff0f1f2));
        g.drawText ("DeEsser", Rectangle<float> (right - wBig, cy - 40.0f, wBig, 80.0f), juce::Justification::centredRight, false);

        g.setFont (small);
        g.setColour (Colour (0xff000000).withAlpha (0.6f));
        g.drawText ("LA PAUTA", Rectangle<float> (right - wBig - gap - wSmall + 1.5f, cy - 40.0f + 2.0f, wSmall, 80.0f), juce::Justification::centredRight, false);
        g.setColour (Colour (0xffffd400));
        g.drawText ("LA PAUTA", Rectangle<float> (right - wBig - gap - wSmall, cy - 40.0f, wSmall, 80.0f), juce::Justification::centredRight, false);
    }
}

// ------------------------------------------------------------------------------------------------
void LaPautaDeEsserAudioProcessorEditor::paintMeters (juce::Graphics& g) const
{
    auto fillBar = [&g] (float barX, float y0, float y1, Colour edge, Colour centre)
    {
        if (y1 - y0 < 0.5f)
            return;
        const float x0 = barX + 6.0f, w = kBarW - 12.0f;
        juce::ColourGradient grad (edge, x0, 0.0f, edge, x0 + w, 0.0f, false);
        grad.addColour (0.38, centre);
        g.setGradientFill (grad);
        g.fillRect (x0, y0, w, y1 - y0);
    };

    // Energia del SideChain (azul): sube desde abajo
    if (energyY < kInnerBottom)
        fillBar (kBlueX, energyY, kInnerBottom, Colour (0xff0a5fae), Colour (0xff3fb6ff));

    // Atenuacion (rojo): baja desde arriba
    if (attenY > kInnerTop + 0.5f)
        fillBar (kRedX, kInnerTop, attenY, Colour (0xffb01200), Colour (0xffff4b2b));

    // Salida L / R (naranja)
    if (outLY < kInnerBottom)
        fillBar (kOutLX, outLY, kInnerBottom, Colour (0xffc26200), Colour (0xffffa82a));
    if (outRY < kInnerBottom)
        fillBar (kOutRX, outRY, kInnerBottom, Colour (0xffc26200), Colour (0xffffa82a));

    // Numeros
    g.setFont (designFont (36.0f));
    g.setColour (Colour (0xff1b1b1b));
    g.drawText (energyText, Rectangle<float> (488.0f, 945.0f, 127.0f, 50.0f), juce::Justification::centred, false);
    g.drawText (attenText,  Rectangle<float> (668.0f, 945.0f, 127.0f, 50.0f), juce::Justification::centred, false);
    g.drawText (outLText,   Rectangle<float> (977.0f, 945.0f, 125.0f, 50.0f), juce::Justification::centred, false);
    g.drawText (outRText,   Rectangle<float> (1117.0f, 945.0f, 126.0f, 50.0f), juce::Justification::centred, false);
}

void LaPautaDeEsserAudioProcessorEditor::repaintDesignArea (float x, float y, float w, float h)
{
    repaint (Rectangle<float> (x * s, y * s, w * s, h * s).getSmallestIntegerContainer());
}

// ------------------------------------------------------------------------------------------------
void LaPautaDeEsserAudioProcessorEditor::timerCallback()
{
    constexpr float dt = 1.0f / 30.0f;

    // Maximos acumulados por el hilo de audio desde la ultima lectura
    const float energy = audio.energyDb.exchange (-120.0f);
    const float reduction = audio.reductionDb.exchange (0.0f);
    const float pl = audio.peakL.exchange (0.0f);
    const float pr = audio.peakR.exchange (0.0f);

    // Subida inmediata, caida suave
    energyShown = juce::jmax (energy, energyShown - 70.0f * dt, -120.0f);
    attenShown  = juce::jmax (reduction, attenShown - 45.0f * dt, 0.0f);
    outLShown   = juce::jmax (juce::Decibels::gainToDecibels (pl, -120.0f), outLShown - 30.0f * dt, -120.0f);
    outRShown   = juce::jmax (juce::Decibels::gainToDecibels (pr, -120.0f), outRShown - 30.0f * dt, -120.0f);

    energyY = energyShown > -80.0f ? energyToY (energyShown) : 910.0f;
    attenY  = attenShown > 0.05f ? attenToY (attenShown) : kInnerTop;
    outLY   = outLShown > -30.0f ? outputToY (outLShown) : 910.0f;
    outRY   = outRShown > -30.0f ? outputToY (outRShown) : 910.0f;

    energyText = levelText (energyShown);
    attenText  = attenShown < 0.05f ? juce::String ("0.0") : "-" + juce::String (attenShown, 1);
    outLText   = levelText (outLShown);
    outRText   = levelText (outRShown);

    // Solo se repinta lo que cambio
    const auto newCenter = energyText + "|" + attenText + "|" + juce::String (juce::roundToInt (energyY)) + "|" + juce::String (juce::roundToInt (attenY));
    if (newCenter != centerKey)
    {
        centerKey = newCenter;
        repaintDesignArea (480.0f, 115.0f, 330.0f, 895.0f);
    }

    const auto newRight = outLText + "|" + outRText + "|" + juce::String (juce::roundToInt (outLY)) + "|" + juce::String (juce::roundToInt (outRY));
    if (newRight != rightKey)
    {
        rightKey = newRight;
        repaintDesignArea (970.0f, 115.0f, 285.0f, 895.0f);
    }
}
