#include "PluginEditor.h"
#include "FactoryPresets.h"

namespace
{
    const juce::Colour bg (0xff101820), card (0xff1b2934), card2 (0xff223541);
    const juce::Colour cyan (0xff28d7d0), yellow (0xffffc857), white (0xfff4f7f8), muted (0xff9fb2bd);

    void styleCompactSlider(juce::Slider& s, juce::Slider::SliderStyle style)
    {
        s.setSliderStyle(style);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 42, 13);
        s.setColour(juce::Slider::rotarySliderFillColourId, cyan);
        s.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff435865));
        s.setColour(juce::Slider::thumbColourId, yellow);
        s.setColour(juce::Slider::trackColourId, cyan);
        s.setColour(juce::Slider::backgroundColourId, juce::Colour(0xff344650));
        s.setColour(juce::Slider::textBoxTextColourId, white);
        s.setColour(juce::Slider::textBoxBackgroundColourId, card2);
        s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        s.setNumDecimalPlacesToDisplay(1);
    }

    void styleMiniButton(juce::Button& b)
    {
        b.setColour(juce::TextButton::buttonColourId, card2);
        b.setColour(juce::TextButton::buttonOnColourId, cyan.withAlpha(0.35f));
        b.setColour(juce::TextButton::textColourOffId, white);
        b.setColour(juce::TextButton::textColourOnId, yellow);
    }
}

LaPautaDeEsserAudioProcessorEditor::LaPautaDeEsserAudioProcessorEditor(LaPautaDeEsserAudioProcessor& p)
    : AudioProcessorEditor(&p), audio(p)
{
    styleCompactSlider(threshold, juce::Slider::RotaryHorizontalVerticalDrag);
    styleCompactSlider(frequency, juce::Slider::RotaryHorizontalVerticalDrag);
    styleCompactSlider(depth, juce::Slider::LinearHorizontal);
    styleCompactSlider(release, juce::Slider::LinearHorizontal);
    styleCompactSlider(output, juce::Slider::LinearHorizontal);
    threshold.setName("THRESH");
    frequency.setName("FREQ");
    depth.setName("DEPTH");
    release.setName("RELEASE");
    output.setName("OUTPUT");
    for (auto* s : { &threshold, &frequency, &depth, &release, &output }) addAndMakeVisible(*s);

    mode.addItem("SPLIT", 1); mode.addItem("WIDE", 2);
    mode.setColour(juce::ComboBox::backgroundColourId, card2);
    mode.setColour(juce::ComboBox::textColourId, white);
    mode.setColour(juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible(mode);

    listen.setButtonText("LISTEN"); bypass.setButtonText("BYPASS");
    monitorAudio.setButtonText("AUDIO"); monitorSidechain.setButtonText("S.CHAIN");
    for (auto* b : { static_cast<juce::Button*>(&listen), static_cast<juce::Button*>(&bypass),
                     static_cast<juce::Button*>(&monitorAudio), static_cast<juce::Button*>(&monitorSidechain) })
    { styleMiniButton(*b); addAndMakeVisible(*b); }

    int count = 0; auto* ps = LaPautaPresets::getPresets(count);
    for (int i = 0; i < count; ++i) preset.addItem(ps[i].name, i + 1);
    preset.setTextWhenNothingSelected("PRESETS");
    preset.setColour(juce::ComboBox::backgroundColourId, card2);
    preset.setColour(juce::ComboBox::textColourId, white);
    preset.setColour(juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible(preset);
    preset.onChange = [this] { if (preset.getSelectedId() > 0) LaPautaPresets::applyPreset(audio.state, preset.getSelectedId() - 1); };
    monitorAudio.onClick = [this] { listen.setToggleState(false, juce::sendNotification); };
    monitorSidechain.onClick = [this] { listen.setToggleState(true, juce::sendNotification); };

    auto setupLabel = [this](juce::Label& l, const juce::String& t, float size = 8.0f)
    {
        l.setText(t, juce::dontSendNotification);
        l.setJustificationType(juce::Justification::centred);
        l.setColour(juce::Label::textColourId, muted);
        l.setFont(juce::Font(juce::FontOptions(size, juce::Font::bold)));
        addAndMakeVisible(l);
    };
    setupLabel(title, "LA PAUTA  /  DeEsser", 11.0f);
    setupLabel(thresholdCaption, "THRESHOLD");
    setupLabel(attenCaption, "REDUCTION");
    setupLabel(outputCaption, "OUTPUT");
    setupLabel(frequencyCaption, "FREQUENCY");
    setupLabel(sidechainCaption, "MODE / MONITOR");

    aThreshold = std::make_unique<Attachment>(p.state, "threshold", threshold);
    aFrequency = std::make_unique<Attachment>(p.state, "frequency", frequency);
    aDepth = std::make_unique<Attachment>(p.state, "depth", depth);
    aRelease = std::make_unique<Attachment>(p.state, "release", release);
    aOutput = std::make_unique<Attachment>(p.state, "output", output);
    aMode = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.state, "mode", mode);
    aListen = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state, "listen", listen);
    aBypass = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state, "bypass", bypass);

    // Compact target: approximately 5 x 5 cm at the standard 96-DPI desktop scale.
    setResizable(false, false);
    setSize(190, 190);
    startTimerHz(20);
}

void LaPautaDeEsserAudioProcessorEditor::drawMeter(juce::Graphics& g, juce::Rectangle<int> area,
                                                    float db, juce::Colour fill, const juce::String& label,
                                                    const juce::String& value)
{
    g.setColour(muted);
    g.setFont(juce::Font(juce::FontOptions(7.0f, juce::Font::bold)));
    g.drawText(label, area.removeFromTop(13), juce::Justification::centred);
    auto number = area.removeFromBottom(13);
    auto track = area.reduced(5, 1);
    g.setColour(juce::Colour(0xff0b1117));
    g.fillRoundedRectangle(track.toFloat(), 3.0f);
    const float norm = juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);
    auto active = track.withTop(track.getBottom() - juce::roundToInt(track.getHeight() * norm));
    g.setColour(fill);
    g.fillRoundedRectangle(active.toFloat(), 3.0f);
    g.setColour(white.withAlpha(0.65f));
    g.setFont(juce::Font(juce::FontOptions(6.5f)));
    g.drawText(value, number, juce::Justification::centred);
}

void LaPautaDeEsserAudioProcessorEditor::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.fillAll(bg);
    g.setColour(juce::Colour(0xff263b48));
    g.fillRoundedRectangle(b.reduced(1.5f), 8.0f);
    g.setColour(cyan);
    g.fillRoundedRectangle(juce::Rectangle<float>(7.0f, 7.0f, 3.0f, 15.0f), 1.5f);
    g.setColour(white);
    g.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    g.drawText("LA PAUTA", 14, 5, 78, 17, juce::Justification::centredLeft);
    g.setColour(cyan);
    g.setFont(juce::Font(juce::FontOptions(8.0f, juce::Font::bold)));
    g.drawText("DeEsser", 91, 6, 55, 15, juce::Justification::centredLeft);
    g.setColour(muted);
    g.setFont(juce::Font(juce::FontOptions(6.5f)));
    g.drawText("VOCAL CONTROL", 138, 7, 45, 13, juce::Justification::centredRight);

    g.setColour(card);
    g.fillRoundedRectangle(juce::Rectangle<float>(6, 26, 178, 91), 6);
    g.fillRoundedRectangle(juce::Rectangle<float>(6, 121, 178, 43), 6);
    g.setColour(juce::Colour(0xff38505d));
    g.drawRoundedRectangle(juce::Rectangle<float>(6, 26, 178, 91), 6, 1);
    g.drawRoundedRectangle(juce::Rectangle<float>(6, 121, 178, 43), 6, 1);

    g.setColour(muted);
    g.setFont(juce::Font(juce::FontOptions(7.0f, juce::Font::bold)));
    g.drawText("INPUT", 120, 28, 29, 12, juce::Justification::centred);
    g.drawText("ATTEN", 151, 28, 29, 12, juce::Justification::centred);

    drawMeter(g, { 121, 40, 28, 67 }, audio.inputDb.load(), cyan,
              "IN", juce::String(audio.inputDb.load(), 0));
    drawMeter(g, { 151, 40, 28, 67 }, -audio.reductionDb.load(), yellow,
              "GR", juce::String(audio.reductionDb.load(), 1));

    g.setColour(muted);
    g.setFont(juce::Font(juce::FontOptions(6.5f, juce::Font::bold)));
    g.drawText("DEPTH", 10, 126, 45, 10, juce::Justification::centred);
    g.drawText("RELEASE", 68, 126, 48, 10, juce::Justification::centred);
    g.drawText("OUT", 128, 126, 48, 10, juce::Justification::centred);
    g.setColour(cyan.withAlpha(0.65f));
    g.fillRect(10, 160, 170, 1);
    g.setColour(muted);
    g.setFont(juce::Font(juce::FontOptions(6.0f)));
    g.drawText("PRECISION SIBILANCE CONTROL", 8, 168, 174, 12, juce::Justification::centred);
}

void LaPautaDeEsserAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    title.setBounds(0, 0, 1, 1); // Header is custom-painted.
    frequencyCaption.setBounds(9, 28, 73, 12);
    frequency.setBounds(12, 39, 70, 56);
    thresholdCaption.setBounds(77, 28, 43, 12);
    threshold.setBounds(76, 39, 43, 69);
    attenCaption.setBounds(151, 28, 29, 12);
    outputCaption.setBounds(128, 126, 48, 10);
    sidechainCaption.setBounds(8, 0, 1, 1);

    mode.setBounds(9, 99, 48, 15);
    monitorAudio.setBounds(59, 99, 39, 15);
    monitorSidechain.setBounds(100, 99, 44, 15);
    listen.setBounds(146, 99, 35, 15);
    depth.setBounds(9, 136, 48, 25);
    release.setBounds(68, 136, 48, 25);
    output.setBounds(128, 136, 48, 25);
    preset.setBounds(8, 179, 75, 9);
    bypass.setBounds(110, 177, 72, 12);
}

void LaPautaDeEsserAudioProcessorEditor::timerCallback() { repaint(); }
