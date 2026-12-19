#include "PluginEditor.h"
#include "FactoryPresets.h"

namespace
{
    const juce::Colour bg        (0xff080e14);
    const juce::Colour panel     (0xff121d27);
    const juce::Colour panelHi   (0xff1a2a37);
    const juce::Colour edge      (0xff315064);
    const juce::Colour cyan      (0xff00cfff);
    const juce::Colour blue      (0xff168dff);
    const juce::Colour red       (0xffff493c);
    const juce::Colour amber     (0xffffb52e);
    const juce::Colour white     (0xfff2f7fa);
    const juce::Colour muted     (0xff9bb0bd);

    void styleSlider(juce::Slider& s, juce::Slider::SliderStyle style, bool compact = false)
    {
        s.setSliderStyle(style);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false,
                          compact ? 48 : 68, compact ? 15 : 20);
        s.setColour(juce::Slider::trackColourId, cyan);
        s.setColour(juce::Slider::thumbColourId, juce::Colour(0xffffd36a));
        s.setColour(juce::Slider::backgroundColourId, juce::Colour(0xff263b49));
        s.setColour(juce::Slider::rotarySliderFillColourId, cyan);
        s.setColour(juce::Slider::rotarySliderOutlineColourId, edge);
        s.setColour(juce::Slider::textBoxTextColourId, white);
        s.setColour(juce::Slider::textBoxBackgroundColourId, panelHi);
        s.setColour(juce::Slider::textBoxOutlineColourId, edge);
        s.setNumDecimalPlacesToDisplay(1);
    }

    void styleButton(juce::Button& b)
    {
        b.setColour(juce::TextButton::buttonColourId, panelHi);
        b.setColour(juce::TextButton::buttonOnColourId, cyan.withAlpha(0.32f));
        b.setColour(juce::TextButton::textColourOffId, white);
        b.setColour(juce::TextButton::textColourOnId, cyan);
    }

    void drawPanel(juce::Graphics& g, juce::Rectangle<float> r)
    {
        g.setColour(panel);
        g.fillRoundedRectangle(r, 5.0f);
        g.setColour(edge.withAlpha(0.9f));
        g.drawRoundedRectangle(r, 5.0f, 1.0f);
        g.setColour(cyan.withAlpha(0.10f));
        g.fillRoundedRectangle(r.withHeight(2.0f), 1.0f);
    }

    void drawMeterInternal(juce::Graphics& g, juce::Rectangle<int> area, float db,
                   juce::Colour fill, const juce::String& label, const juce::String& value)
    {
        g.setColour(muted);
        g.setFont(juce::Font(juce::FontOptions(juce::jmax(7.0f, area.getWidth() * 0.22f), juce::Font::bold)));
        g.drawText(label, area.removeFromTop(16), juce::Justification::centred);
        auto valueArea = area.removeFromBottom(17);
        auto track = area.reduced(juce::jmax(3, area.getWidth() / 4), 2);
        g.setColour(juce::Colour(0xff071018));
        g.fillRoundedRectangle(track.toFloat(), 3.0f);
        const float norm = juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);
        auto active = track.withTop(track.getBottom() - juce::roundToInt(track.getHeight() * norm));
        g.setColour(fill);
        g.fillRoundedRectangle(active.toFloat(), 3.0f);
        g.setColour(fill.brighter(0.45f).withAlpha(0.65f));
        g.drawRoundedRectangle(track.toFloat(), 3.0f, 1.0f);
        g.setColour(white);
        g.setFont(juce::Font(juce::FontOptions(juce::jmax(7.0f, area.getWidth() * 0.22f))));
        g.drawText(value, valueArea, juce::Justification::centred);
    }
}

LaPautaDeEsserAudioProcessorEditor::LaPautaDeEsserAudioProcessorEditor(LaPautaDeEsserAudioProcessor& p)
    : AudioProcessorEditor(&p), audio(p)
{
    styleSlider(threshold, juce::Slider::LinearVertical, true);
    styleSlider(frequency, juce::Slider::RotaryHorizontalVerticalDrag, true);
    styleSlider(depth, juce::Slider::LinearHorizontal, true);
    styleSlider(release, juce::Slider::LinearHorizontal, true);
    styleSlider(output, juce::Slider::LinearHorizontal, true);

    mode.addItem("SPLIT", 1);
    mode.addItem("WIDE", 2);
    mode.setColour(juce::ComboBox::backgroundColourId, panelHi);
    mode.setColour(juce::ComboBox::textColourId, white);
    mode.setColour(juce::ComboBox::outlineColourId, edge);
    addAndMakeVisible(mode);

    listen.setButtonText("LISTEN");
    bypass.setButtonText("BYPASS");
    monitorAudio.setButtonText("AUDIO");
    monitorSidechain.setButtonText("S.CHAIN");
    for (auto* b : { static_cast<juce::Button*>(&listen), static_cast<juce::Button*>(&bypass),
                     static_cast<juce::Button*>(&monitorAudio), static_cast<juce::Button*>(&monitorSidechain) })
    {
        styleButton(*b);
        addAndMakeVisible(*b);
    }

    int count = 0;
    auto* ps = LaPautaPresets::getPresets(count);
    for (int i = 0; i < count; ++i)
        preset.addItem(ps[i].name, i + 1);
    preset.setTextWhenNothingSelected("PRESETS");
    preset.setColour(juce::ComboBox::backgroundColourId, panelHi);
    preset.setColour(juce::ComboBox::textColourId, white);
    preset.setColour(juce::ComboBox::outlineColourId, edge);
    addAndMakeVisible(preset);
    preset.onChange = [this]
    {
        if (preset.getSelectedId() > 0)
            LaPautaPresets::applyPreset(audio.state, preset.getSelectedId() - 1);
    };

    monitorAudio.onClick = [this]
    {
        listen.setToggleState(false, juce::sendNotification);
    };
    monitorSidechain.onClick = [this]
    {
        listen.setToggleState(true, juce::sendNotification);
    };

    aThreshold = std::make_unique<Attachment>(p.state, "threshold", threshold);
    aFrequency = std::make_unique<Attachment>(p.state, "frequency", frequency);
    aDepth = std::make_unique<Attachment>(p.state, "depth", depth);
    aRelease = std::make_unique<Attachment>(p.state, "release", release);
    aOutput = std::make_unique<Attachment>(p.state, "output", output);
    aMode = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.state, "mode", mode);
    aListen = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state, "listen", listen);
    aBypass = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state, "bypass", bypass);

    // 190 x 190 px is the compact starting point (about 5 x 5 cm at 96 DPI).
    // The user can freely resize the window; all controls and meters follow the layout.
    setResizable(true, true);
    setResizeLimits(190, 190, 1200, 900);
    setSize(190, 190);
    startTimerHz(24);
}

void LaPautaDeEsserAudioProcessorEditor::paint(juce::Graphics& g)
{
    const auto w = getWidth();
    const auto h = getHeight();
    const float sx = w / 760.0f;
    const float sy = h / 620.0f;
    g.fillAll(bg);

    // Premium metal-style frame and header.
    g.setColour(juce::Colour(0xff354957));
    g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(1.0f), 8.0f);
    g.setColour(juce::Colour(0xff05090d));
    g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(3.0f), 7.0f);
    g.setColour(cyan.withAlpha(0.9f));
    g.fillRect(juce::Rectangle<float>(8.0f * sx, 7.0f * sy, w - 16.0f * sx, 2.0f * sy));

    auto header = juce::Rectangle<float>(8.0f * sx, 10.0f * sy, w - 16.0f * sx, 66.0f * sy);
    drawPanel(g, header);
    g.setColour(white);
    g.setFont(juce::Font(juce::FontOptions(juce::jmax(11.0f, 31.0f * sx), juce::Font::bold)));
    g.drawText("LA PAUTA", juce::Rectangle<int>(juce::roundToInt(24*sx), juce::roundToInt(18*sy),
              juce::roundToInt(230*sx), juce::roundToInt(38*sy)), juce::Justification::centredLeft);
    g.setColour(cyan);
    g.setFont(juce::Font(juce::FontOptions(juce::jmax(10.0f, 29.0f * sx), juce::Font::bold)));
    g.drawText("DeEsser", juce::Rectangle<int>(juce::roundToInt(245*sx), juce::roundToInt(18*sy),
              juce::roundToInt(190*sx), juce::roundToInt(38*sy)), juce::Justification::centredLeft);
    g.setColour(muted);
    g.setFont(juce::Font(juce::FontOptions(juce::jmax(7.0f, 13.0f * sx))));
    g.drawText("REDUCE LAS SIBILANCIAS", juce::Rectangle<int>(juce::roundToInt(455*sx),
              juce::roundToInt(24*sy), juce::roundToInt(275*sx), juce::roundToInt(25*sy)),
              juce::Justification::centredRight);

    const float top = 84.0f * sy;
    const float bottom = h - 43.0f * sy;
    const float bodyH = bottom - top;
    const float leftW = w * 0.255f;
    const float centerW = w * 0.445f;
    const float rightW = w - leftW - centerW - 24.0f * sx;
    auto left = juce::Rectangle<float>(8.0f*sx, top, leftW - 4.0f*sx, bodyH);
    auto center = juce::Rectangle<float>(left.getRight() + 6.0f*sx, top, centerW, bodyH);
    auto right = juce::Rectangle<float>(center.getRight() + 6.0f*sx, top, rightW, bodyH);
    drawPanel(g, left);
    drawPanel(g, center);
    drawPanel(g, right);

    auto label = [&](const juce::String& t, juce::Rectangle<float> r, float size)
    {
        g.setColour(muted);
        g.setFont(juce::Font(juce::FontOptions(juce::jmax(7.0f, size*sx), juce::Font::bold)));
        g.drawText(t, r.toNearestInt(), juce::Justification::centred);
    };

    label("AUDIO", left.withHeight(24.0f*sy).translated(0, 5.0f*sy), 16);
    label("FREQUENCY", juce::Rectangle<float>(left.getX(), left.getY()+112*sy, left.getWidth(), 22*sy), 14);
    label("SIDECHAIN", juce::Rectangle<float>(left.getX(), left.getY()+250*sy, left.getWidth(), 22*sy), 13);
    label("MONITOR", juce::Rectangle<float>(left.getX(), left.getBottom()-118*sy, left.getWidth(), 20*sy), 13);

    label("THRESHOLD", juce::Rectangle<float>(center.getX(), center.getY()+5*sy, center.getWidth()*0.48f, 25*sy), 15);
    label("ATTEN", juce::Rectangle<float>(center.getX()+center.getWidth()*0.53f, center.getY()+5*sy,
          center.getWidth()*0.42f, 25*sy), 15);
    label("OUTPUT  L / R", juce::Rectangle<float>(right.getX(), right.getY()+5*sy, right.getWidth(), 25*sy), 15);

    // Tick marks and scale beside the threshold fader.
    const float tickX = center.getX() + center.getWidth()*0.43f;
    const float tickTop = center.getY()+47*sy;
    const float tickBottom = center.getBottom()-42*sy;
    g.setColour(muted.withAlpha(0.65f));
    for (int i=0; i<=12; ++i)
    {
        const float y = tickTop + (tickBottom-tickTop)*i/12.0f;
        g.drawLine(tickX, y, tickX + (i%3==0 ? 10.0f*sx : 5.0f*sx), y, 1.0f);
    }
    g.setColour(cyan.withAlpha(0.20f));
    g.drawRoundedRectangle(juce::Rectangle<float>(center.getX()+center.getWidth()*0.08f,
        tickTop-5*sy, center.getWidth()*0.26f, tickBottom-tickTop+10*sy), 5.0f, 1.0f);

    const int meterTop = juce::roundToInt(right.getY()+43*sy);
    const int meterHeight = juce::roundToInt(bodyH-86*sy);
    const int meterGap = juce::roundToInt(10*sx);
    const int meterWidth = juce::jmax(14, juce::roundToInt((right.getWidth()-meterGap-24*sx)/2.0f));
    drawMeterInternal(g, {juce::roundToInt(right.getX()+8*sx), meterTop, meterWidth, meterHeight},
              audio.outputLDb.load(), amber, "L", juce::String(audio.outputLDb.load(),1));
    drawMeterInternal(g, {juce::roundToInt(right.getX()+right.getWidth()-meterWidth-8*sx), meterTop,
              meterWidth, meterHeight}, audio.outputRDb.load(), amber, "R",
              juce::String(audio.outputRDb.load(),1));

    // Central live input and gain-reduction meters.
    const int cmw = juce::jmax(14, juce::roundToInt(center.getWidth()*0.17f));
    const int cmh = juce::roundToInt(bodyH-82*sy);
    const int cmx = juce::roundToInt(center.getX()+center.getWidth()*0.54f);
    const int cmy = juce::roundToInt(center.getY()+42*sy);
    drawMeterInternal(g, {cmx, cmy, cmw, cmh}, audio.inputDb.load(), blue,
              "IN", juce::String(audio.inputDb.load(),1));
    drawMeterInternal(g, {cmx+cmw+juce::roundToInt(9*sx), cmy, cmw, cmh},
              -audio.reductionDb.load(), red, "GR", juce::String(audio.reductionDb.load(),1));

    // Footer branding.
    auto footer = juce::Rectangle<float>(8.0f*sx, h-36.0f*sy, w-16.0f*sx, 27.0f*sy);
    g.setColour(panelHi);
    g.fillRoundedRectangle(footer, 4.0f);
    g.setColour(edge);
    g.drawRoundedRectangle(footer, 4.0f, 1.0f);
    g.setColour(cyan.withAlpha(0.75f));
    g.fillRect(footer.getX()+10*sx, footer.getCentreY(), footer.getWidth()-20*sx, 1.0f);
    g.setColour(white);
    g.setFont(juce::Font(juce::FontOptions(juce::jmax(7.0f, 12.0f*sx), juce::Font::bold)));
    g.drawText("LA PAUTA STUDIO", footer.toNearestInt(), juce::Justification::centredRight);
}

void LaPautaDeEsserAudioProcessorEditor::resized()
{
    const float sx = getWidth() / 760.0f;
    const float sy = getHeight() / 620.0f;
    const int leftX = juce::roundToInt(18.0f*sx);
    const int leftW = juce::roundToInt(getWidth()*0.225f);
    const int top = juce::roundToInt(110.0f*sy);
    const int gap = juce::jmax(2, juce::roundToInt(8.0f*sx));
    const int buttonH = juce::jmax(13, juce::roundToInt(30.0f*sy));

    mode.setBounds(leftX, top, leftW, buttonH);
    frequency.setBounds(leftX, top+buttonH+juce::roundToInt(55*sy), leftW,
                        juce::jmax(34, juce::roundToInt(75*sy)));
    monitorAudio.setBounds(leftX, getHeight()-juce::roundToInt(112*sy), leftW/2-gap/2, buttonH);
    monitorSidechain.setBounds(leftX+leftW/2+gap/2, getHeight()-juce::roundToInt(112*sy),
                               leftW/2-gap/2, buttonH);
    listen.setBounds(leftX, getHeight()-juce::roundToInt(77*sy), leftW/2-gap/2, buttonH);
    bypass.setBounds(leftX+leftW/2+gap/2, getHeight()-juce::roundToInt(77*sy),
                     leftW/2-gap/2, buttonH);

    const int centerX = juce::roundToInt(getWidth()*0.285f);
    const int centerW = juce::roundToInt(getWidth()*0.445f);
    threshold.setBounds(centerX+juce::roundToInt(centerW*0.06f),
                        top+juce::roundToInt(12*sy),
                        juce::jmax(22, juce::roundToInt(centerW*0.25f)),
                        juce::jmax(70, getHeight()-juce::roundToInt(190*sy)));

    const int lowerY = getHeight()-juce::roundToInt(94*sy);
    const int controlW = juce::jmax(42, juce::roundToInt(centerW*0.27f));
    depth.setBounds(centerX+juce::roundToInt(centerW*0.05f), lowerY, controlW, buttonH+8);
    release.setBounds(centerX+juce::roundToInt(centerW*0.36f), lowerY, controlW, buttonH+8);
    output.setBounds(centerX+juce::roundToInt(centerW*0.67f), lowerY, controlW, buttonH+8);

    preset.setBounds(leftX, getHeight()-juce::roundToInt(39*sy), leftW, juce::jmax(12, buttonH-3));
}

void LaPautaDeEsserAudioProcessorEditor::timerCallback()
{
    repaint();
}
