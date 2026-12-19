#include "PluginEditor.h"

namespace
{
    const juce::Colour panel(0xffd3d3ce);
    const juce::Colour panelLine(0xff7c8384);
    const juce::Colour ink(0xff111111);
    const juce::Colour track(0xff202628);
    const juce::Colour cyan(0xff139fe0);
    const juce::Colour red(0xffda2024);
    const juce::Colour amber(0xffffa20a);

    void styleVerticalSlider(juce::Slider& slider, juce::Colour fill)
    {
        slider.setSliderStyle(juce::Slider::LinearVertical);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 66, 24);
        slider.setColour(juce::Slider::backgroundColourId, track);
        slider.setColour(juce::Slider::trackColourId, fill);
        slider.setColour(juce::Slider::thumbColourId, juce::Colours::transparentBlack);
        slider.setColour(juce::Slider::textBoxTextColourId, juce::Colours::black);
        slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xffddddda));
        slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff777777));
        slider.setNumDecimalPlacesToDisplay(1);
    }

    void styleButton(juce::TextButton& button)
    {
        button.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff41484b));
        button.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff20272a));
        button.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
        button.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    }

    void drawText(juce::Graphics& g, const juce::String& text,
                  juce::Rectangle<float> area, float size)
    {
        g.setColour(ink);
        g.setFont(juce::Font(juce::FontOptions(size, juce::Font::plain)));
        g.drawText(text, area.toNearestInt(), juce::Justification::centred);
    }

    void drawFaderTrack(juce::Graphics& g, juce::Rectangle<float> area,
                        juce::Colour fill, float normalised)
    {
        g.setColour(juce::Colour(0xff171b1d));
        g.fillRoundedRectangle(area, 3.0f);
        g.setColour(juce::Colour(0xff080a0b));
        g.drawRoundedRectangle(area, 3.0f, 2.0f);

        const float height = area.getHeight() * juce::jlimit(0.0f, 1.0f, normalised);
        auto active = area.withTop(area.getBottom() - height);
        g.setColour(fill);
        g.fillRoundedRectangle(active, 3.0f);
        g.setColour(fill.brighter(0.25f));
        g.drawRoundedRectangle(area, 3.0f, 1.0f);

        g.setColour(juce::Colour(0xffbfc7c8).withAlpha(0.65f));
        for (int i = 0; i <= 24; ++i)
        {
            float y = area.getY() + area.getHeight() * i / 24.0f;
            float length = i % 6 == 0 ? 7.0f : (i % 3 == 0 ? 5.0f : 3.0f);
            g.drawLine(area.getX() - length, y, area.getX() - 1.0f, y, 1.0f);
        }
    }

    void drawMeter(juce::Graphics& g, juce::Rectangle<float> area,
                   float db, juce::Colour fill)
    {
        g.setColour(track);
        g.fillRoundedRectangle(area, 2.0f);
        g.setColour(juce::Colour(0xff090b0c));
        g.drawRoundedRectangle(area, 2.0f, 1.5f);

        const float normalised = juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);
        const float height = area.getHeight() * normalised;
        auto active = area.withTop(area.getBottom() - height);
        g.setColour(fill);
        g.fillRoundedRectangle(active, 2.0f);

        g.setColour(juce::Colour(0xffdfe0dc).withAlpha(0.42f));
        for (int i = 0; i <= 30; ++i)
        {
            float y = area.getY() + area.getHeight() * i / 30.0f;
            g.drawHorizontalLine(juce::roundToInt(y), area.getX(), area.getRight());
        }
    }

}

LaPautaDeEsserAudioProcessorEditor::LaPautaDeEsserAudioProcessorEditor(LaPautaDeEsserAudioProcessor& p)
    : AudioProcessorEditor(&p), audio(p)
{
    styleVerticalSlider(threshold, cyan);
    styleVerticalSlider(depth, red);
    addAndMakeVisible(threshold);
    addAndMakeVisible(depth);

    frequency.setSliderStyle(juce::Slider::LinearHorizontal);
    frequency.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 82, 30);
    frequency.setColour(juce::Slider::textBoxTextColourId, juce::Colours::black);
    frequency.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xffd7d7d3));
    frequency.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff686868));
    frequency.setNumDecimalPlacesToDisplay(0);
    frequency.setVisible(true);
    addAndMakeVisible(frequency);

    mode.addItem("Split", 1);
    mode.addItem("Wide", 2);
    mode.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff454c50));
    mode.setColour(juce::ComboBox::textColourId, juce::Colours::white);
    mode.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff202426));
    addAndMakeVisible(mode);

    monitorAudio.setButtonText("Audio");
    monitorSidechain.setButtonText("S Chain");
    sidechainLeft.setButtonText("<");
    sidechainRight.setButtonText(">");
    listen.setButtonText("Listen");
    bypass.setButtonText("Bypass");
    listen.setVisible(false);
    bypass.setVisible(false);

    for (auto* button : { &monitorAudio, &monitorSidechain, &sidechainLeft, &sidechainRight })
    {
        styleButton(*button);
        addAndMakeVisible(*button);
    }

    monitorAudio.onClick = [this] {
        listen.setToggleState(false, juce::sendNotification);
    };
    monitorSidechain.onClick = [this] {
        listen.setToggleState(true, juce::sendNotification);
    };
    sidechainLeft.onClick = [this] {
        frequency.setValue(juce::jlimit(2000.0, 16000.0, frequency.getValue() - 500.0),
                           juce::sendNotification);
    };
    sidechainRight.onClick = [this] {
        frequency.setValue(juce::jlimit(2000.0, 16000.0, frequency.getValue() + 500.0),
                           juce::sendNotification);
    };

    aThreshold = std::make_unique<Attachment>(p.state, "threshold", threshold);
    aFrequency = std::make_unique<Attachment>(p.state, "frequency", frequency);
    aDepth = std::make_unique<Attachment>(p.state, "depth", depth);
    aMode = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.state, "mode", mode);
    aListen = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state, "listen", listen);
    aBypass = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state, "bypass", bypass);

    setResizable(true, true);
    setResizeLimits(760, 620, 1520, 1240);
    setSize(760, 620);
    startTimerHz(24);
}

void LaPautaDeEsserAudioProcessorEditor::paint(juce::Graphics& g)
{
    const float sx = getWidth() / 760.0f;
    const float sy = getHeight() / 620.0f;

    g.fillAll(juce::Colour(0xff8b9699));
    g.setColour(juce::Colour(0xff15191b));
    g.fillRect(0, juce::roundToInt(620.0f * sy - 76.0f * sy),
               getWidth(), juce::roundToInt(76.0f * sy));

    g.setColour(juce::Colour(0xff050708));
    g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(3.0f), 4.0f);

    auto body = juce::Rectangle<float>(0, 0, getWidth(), getHeight() - 62.0f * sy);
    g.setColour(panel);
    g.fillRect(body);

    g.setColour(panelLine);
    g.drawVerticalLine(juce::roundToInt(205.0f * sx), 0.0f, body.getBottom());
    g.drawVerticalLine(juce::roundToInt(540.0f * sx), 0.0f, body.getBottom());
    g.drawHorizontalLine(juce::roundToInt(180.0f * sy),
                         0.0f, 205.0f * sx);
    g.drawHorizontalLine(juce::roundToInt(350.0f * sy),
                         0.0f, 205.0f * sx);
    g.drawHorizontalLine(juce::roundToInt(465.0f * sy),
                         0.0f, 205.0f * sx);

    drawText(g, "Audio", { 0, 28.0f * sy, 205.0f * sx, 28.0f * sy }, 24.0f * sx);
    drawText(g, "Frequency", { 0, 188.0f * sy, 205.0f * sx, 28.0f * sy }, 22.0f * sx);
    drawText(g, "SideChain", { 0, 316.0f * sy, 205.0f * sx, 28.0f * sy }, 22.0f * sx);
    drawText(g, "Monitor", { 0, 430.0f * sy, 205.0f * sx, 28.0f * sy }, 20.0f * sx);

    drawText(g, "Threshold", { 205.0f * sx, 20.0f * sy, 170.0f * sx, 35.0f * sy }, 20.0f * sx);
    drawText(g, "Atten", { 375.0f * sx, 20.0f * sy, 165.0f * sx, 35.0f * sy }, 20.0f * sx);
    drawText(g, "Output", { 540.0f * sx, 20.0f * sy, 220.0f * sx, 35.0f * sy }, 20.0f * sx);

    auto thresholdArea = juce::Rectangle<float>(205.0f * sx + 54.0f * sx,
                                                70.0f * sy,
                                                42.0f * sx,
                                                475.0f * sy);
    drawFaderTrack(g, thresholdArea, cyan,
                   juce::jlimit(0.0f, 1.0f, (static_cast<float>(threshold.getValue()) + 80.0f) / 80.0f));

    auto attenArea = juce::Rectangle<float>(375.0f * sx + 64.0f * sx,
                                            70.0f * sy,
                                            42.0f * sx,
                                            475.0f * sy);
    drawFaderTrack(g, attenArea, red,
                   juce::jlimit(0.0f, 1.0f, static_cast<float>(depth.getValue()) / 24.0f));

    g.setColour(ink);
    g.setFont(juce::Font(juce::FontOptions(17.0f * sx)));
    for (int db = 0; db <= 80; db += 20)
    {
        float y = thresholdArea.getBottom() - thresholdArea.getHeight() * db / 80.0f;
        g.drawText(db == 80 ? "-80" : juce::String(db == 0 ? "0" : juce::String(db * -1)),
                   juce::roundToInt(thresholdArea.getRight() + 8.0f * sx),
                   juce::roundToInt(y - 10.0f * sy),
                   juce::roundToInt(45.0f * sx),
                   juce::roundToInt(20.0f * sy),
                   juce::Justification::left);
    }
    for (int db = 0; db <= 24; db += 3)
    {
        float y = attenArea.getBottom() - attenArea.getHeight() * db / 24.0f;
        juce::String label;
        if (db == 0) label = "0";
        else if (db == 24) label = "-Inf";
        else label = juce::String(-db);
        g.drawText(label,
                   juce::roundToInt(attenArea.getRight() + 8.0f * sx),
                   juce::roundToInt(y - 10.0f * sy),
                   juce::roundToInt(55.0f * sx),
                   juce::roundToInt(20.0f * sy),
                   juce::Justification::left);
    }

    const float outputTop = 78.0f * sy;
    const float outputHeight = 485.0f * sy;
    const float meterGap = 16.0f * sx;
    const float meterWidth = 46.0f * sx;
    const float outputLeft = 590.0f * sx;

    drawMeter(g, { outputLeft, outputTop, meterWidth, outputHeight },
              audio.outputLDb.load(), amber);
    drawMeter(g, { outputLeft + meterWidth + meterGap, outputTop, meterWidth, outputHeight },
              audio.outputRDb.load(), amber);

    g.setColour(ink);
    g.setFont(juce::Font(juce::FontOptions(17.0f * sx)));
    for (int db = 0; db >= -30; db -= 6)
    {
        float y = outputTop + outputHeight - outputHeight * (db + 30.0f) / 30.0f;
        g.drawText(db == 0 ? "0" : juce::String(db),
                   juce::roundToInt(outputLeft - 47.0f * sx),
                   juce::roundToInt(y - 10.0f * sy),
                   juce::roundToInt(38.0f * sx),
                   juce::roundToInt(20.0f * sy),
                   juce::Justification::right);
    }

    g.setColour(juce::Colour(0xff263a48));
    g.fillRect(0, juce::roundToInt(getHeight() - 62.0f * sy),
               getWidth(), juce::roundToInt(62.0f * sy));
    g.setColour(juce::Colour(0xffe7ecee));
    g.setFont(juce::Font(juce::FontOptions(30.0f * sx, juce::Font::plain)));
    g.drawText("DeEsser",
               juce::roundToInt(getWidth() - 210.0f * sx),
               juce::roundToInt(getHeight() - 57.0f * sy),
               juce::roundToInt(180.0f * sx),
               juce::roundToInt(48.0f * sy),
               juce::Justification::centredRight);
}

void LaPautaDeEsserAudioProcessorEditor::resized()
{
    const float sx = getWidth() / 760.0f;
    const float sy = getHeight() / 620.0f;

    mode.setBounds(juce::roundToInt(38.0f * sx), juce::roundToInt(78.0f * sy),
                   juce::roundToInt(130.0f * sx), juce::roundToInt(58.0f * sy));
    frequency.setBounds(juce::roundToInt(38.0f * sx), juce::roundToInt(224.0f * sy),
                        juce::roundToInt(130.0f * sx), juce::roundToInt(38.0f * sy));
    sidechainLeft.setBounds(juce::roundToInt(38.0f * sx), juce::roundToInt(354.0f * sy),
                            juce::roundToInt(50.0f * sx), juce::roundToInt(48.0f * sy));
    sidechainRight.setBounds(juce::roundToInt(118.0f * sx), juce::roundToInt(354.0f * sy),
                             juce::roundToInt(50.0f * sx), juce::roundToInt(48.0f * sy));
    monitorAudio.setBounds(juce::roundToInt(38.0f * sx), juce::roundToInt(468.0f * sy),
                           juce::roundToInt(64.0f * sx), juce::roundToInt(48.0f * sy));
    monitorSidechain.setBounds(juce::roundToInt(104.0f * sx), juce::roundToInt(468.0f * sy),
                               juce::roundToInt(64.0f * sx), juce::roundToInt(48.0f * sy));

    threshold.setBounds(juce::roundToInt(245.0f * sx), juce::roundToInt(68.0f * sy),
                        juce::roundToInt(66.0f * sx), juce::roundToInt(502.0f * sy));
    depth.setBounds(juce::roundToInt(418.0f * sx), juce::roundToInt(68.0f * sy),
                    juce::roundToInt(66.0f * sx), juce::roundToInt(502.0f * sy));
}

void LaPautaDeEsserAudioProcessorEditor::timerCallback()
{
    repaint();
}
