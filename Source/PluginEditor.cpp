#include "PluginEditor.h"
#include "FactoryPresets.h"

namespace
{
    const juce::Colour panel (0xffd8d8d4), panelLight (0xffeeeeea);
    const juce::Colour ink (0xff17191b), blue (0xff00a9ee), red (0xfff02d18);
    const juce::Colour amber (0xffffa51d), dark (0xff25292d), grey (0xff777b7d);

    void setSmallText(juce::Label& label, const juce::String& text, float size = 7.0f)
    {
        label.setText(text, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setColour(juce::Label::textColourId, ink);
        label.setFont(juce::Font(juce::FontOptions(size, juce::Font::bold)));
    }

    void styleButton(juce::Button& b, bool active = false)
    {
        b.setColour(juce::TextButton::buttonColourId, active ? juce::Colour(0xffc8c82a) : juce::Colour(0xff45494c));
        b.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xffc8c82a));
        b.setColour(juce::TextButton::textColourOffId, active ? ink : panelLight);
        b.setColour(juce::TextButton::textColourOnId, ink);
        b.setColour(juce::ComboBox::backgroundColourId, dark);
    }
}

LaPautaDeEsserAudioProcessorEditor::LaPautaDeEsserAudioProcessorEditor(LaPautaDeEsserAudioProcessor& p)
    : AudioProcessorEditor(&p), audio(p)
{
    // Reference-inspired compact layout: the visible controls are intentionally limited
    // to the original hardware-style workflow. Other parameters remain attached and active.
    threshold.setSliderStyle(juce::Slider::LinearVertical);
    threshold.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 38, 13);
    threshold.setColour(juce::Slider::trackColourId, ink);
    threshold.setColour(juce::Slider::thumbColourId, ink);
    threshold.setColour(juce::Slider::backgroundColourId, juce::Colour(0xffbfc0bd));
    threshold.setColour(juce::Slider::textBoxTextColourId, ink);
    threshold.setColour(juce::Slider::textBoxBackgroundColourId, panelLight);
    threshold.setColour(juce::Slider::textBoxOutlineColourId, ink);
    addAndMakeVisible(threshold);

    frequency.setSliderStyle(juce::Slider::LinearHorizontal);
    frequency.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 39, 14);
    frequency.setColour(juce::Slider::trackColourId, ink);
    frequency.setColour(juce::Slider::thumbColourId, ink);
    frequency.setColour(juce::Slider::textBoxTextColourId, ink);
    frequency.setColour(juce::Slider::textBoxBackgroundColourId, panelLight);
    frequency.setColour(juce::Slider::textBoxOutlineColourId, ink);
    addAndMakeVisible(frequency);

    mode.addItem("SPLIT", 1); mode.addItem("WIDE", 2);
    mode.setColour(juce::ComboBox::backgroundColourId, dark);
    mode.setColour(juce::ComboBox::textColourId, panelLight);
    mode.setColour(juce::ComboBox::outlineColourId, ink);
    addAndMakeVisible(mode);

    listen.setButtonText("LISTEN");
    bypass.setButtonText("BYPASS");
    monitorAudio.setButtonText("AUDIO");
    monitorSidechain.setButtonText("S.CHAIN");
    for (auto* b : { static_cast<juce::Button*>(&listen), static_cast<juce::Button*>(&bypass),
                     static_cast<juce::Button*>(&monitorAudio), static_cast<juce::Button*>(&monitorSidechain) })
    { styleButton(*b); addAndMakeVisible(*b); }

    int count = 0; auto* ps = LaPautaPresets::getPresets(count);
    for (int i = 0; i < count; ++i) preset.addItem(ps[i].name, i + 1);
    preset.setTextWhenNothingSelected("PRESET");
    preset.setColour(juce::ComboBox::backgroundColourId, dark);
    preset.setColour(juce::ComboBox::textColourId, panelLight);
    addChildComponent(preset);

    // Keep all processor parameters connected without crowding the reference layout.
    aThreshold = std::make_unique<Attachment>(p.state, "threshold", threshold);
    aFrequency = std::make_unique<Attachment>(p.state, "frequency", frequency);
    aDepth = std::make_unique<Attachment>(p.state, "depth", depth);
    aRelease = std::make_unique<Attachment>(p.state, "release", release);
    aOutput = std::make_unique<Attachment>(p.state, "output", output);
    aMode = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.state, "mode", mode);
    aListen = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state, "listen", listen);
    aBypass = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state, "bypass", bypass);

    monitorAudio.onClick = [this] { listen.setToggleState(false, juce::sendNotification); };
    monitorSidechain.onClick = [this] { listen.setToggleState(true, juce::sendNotification); };
    setResizable(false, false);
    setSize(190, 190); // ~5 x 5 cm at 96 DPI; host scaling may vary.
    startTimerHz(24);
}

void LaPautaDeEsserAudioProcessorEditor::drawMeter(juce::Graphics& g, juce::Rectangle<int> area,
                                                    float db, juce::Colour fill, const juce::String& label,
                                                    const juce::String& value)
{
    g.setColour(ink);
    g.setFont(juce::Font(juce::FontOptions(6.5f, juce::Font::bold)));
    g.drawText(label, area.removeFromTop(11), juce::Justification::centred);
    auto valueArea = area.removeFromBottom(13);
    auto track = area.reduced(2, 1);
    g.setColour(dark);
    g.fillRect(track);
    g.setColour(juce::Colour(0xff55595b));
    g.drawRect(track, 1);
    const float norm = juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);
    auto active = track.withTop(track.getBottom() - juce::roundToInt(track.getHeight() * norm));
    g.setColour(fill);
    g.fillRect(active);
    g.setColour(ink);
    g.setFont(juce::Font(juce::FontOptions(6.0f)));
    g.drawText(value, valueArea, juce::Justification::centred);
}

void LaPautaDeEsserAudioProcessorEditor::paint(juce::Graphics& g)
{
    auto b = getLocalBounds();
    g.fillAll(panel);
    g.setColour(panelLight);
    g.fillRect(b.removeFromTop(3));
    g.setColour(ink);
    g.fillRect(0, 0, 2, 166);
    g.fillRect(44, 0, 2, 166);
    g.fillRect(132, 0, 2, 166);
    g.fillRect(0, 165, 190, 3);
    g.fillRect(0, 0, 190, 2);

    // Left control column: Audio / Frequency / SideChain / Monitor.
    g.setColour(ink);
    g.setFont(juce::Font(juce::FontOptions(8.0f, juce::Font::bold)));
    g.drawText("AUDIO", 3, 5, 39, 12, juce::Justification::centred);
    g.drawText("FREQUENCY", 2, 48, 41, 12, juce::Justification::centred);
    g.drawText("SIDECHAIN", 2, 91, 41, 12, juce::Justification::centred);
    g.drawText("MONITOR", 2, 128, 41, 12, juce::Justification::centred);

    // Centre: threshold fader, input and gain-reduction meters.
    g.setFont(juce::Font(juce::FontOptions(8.0f, juce::Font::bold)));
    g.drawText("THRESHOLD", 47, 5, 54, 12, juce::Justification::centred);
    g.drawText("ATTEN", 101, 5, 29, 12, juce::Justification::centred);
    g.setColour(juce::Colour(0xffbfc0bd));
    g.fillRoundedRectangle(juce::Rectangle<float>(50, 20, 12, 117), 2.0f);
    g.setColour(ink);
    g.fillRect(55, 24, 2, 109);
    g.setColour(ink);
    g.setFont(juce::Font(juce::FontOptions(6.0f)));
    g.drawText("0", 64, 19, 10, 8);
    g.drawText("-20", 64, 47, 12, 8);
    g.drawText("-40", 64, 78, 12, 8);
    g.drawText("-60", 64, 108, 12, 8);
    g.drawText("-Inf", 64, 128, 12, 8);

    drawMeter(g, { 77, 18, 21, 137 }, audio.inputDb.load(), blue,
              "IN", juce::String(audio.inputDb.load(), 1));
    drawMeter(g, { 103, 18, 25, 137 }, -audio.reductionDb.load(), red,
              "GR", juce::String(audio.reductionDb.load(), 1));

    // Right: stereo output meters.
    g.setFont(juce::Font(juce::FontOptions(8.0f, juce::Font::bold)));
    g.drawText("OUTPUT", 136, 5, 51, 12, juce::Justification::centred);
    drawMeter(g, { 139, 18, 22, 137 }, audio.outputLDb.load(), amber,
              "L", juce::String(audio.outputLDb.load(), 1));
    drawMeter(g, { 165, 18, 22, 137 }, audio.outputRDb.load(), amber,
              "R", juce::String(audio.outputRDb.load(), 1));

    // Bottom brand strip, matching the reference hardware-style fascia.
    g.setColour(juce::Colour(0xff292d31));
    g.fillRect(0, 168, 190, 22);
    g.setColour(juce::Colour(0xff4b5054));
    g.fillRect(0, 168, 190, 1);
    g.setColour(panelLight);
    g.setFont(juce::Font(juce::FontOptions(9.0f, juce::Font::bold)));
    g.drawText("LA PAUTA  DeEsser", 84, 171, 102, 15, juce::Justification::centredRight);
}

void LaPautaDeEsserAudioProcessorEditor::resized()
{
    frequency.setBounds(4, 61, 36, 27);
    mode.setBounds(4, 19, 36, 20);
    monitorAudio.setBounds(4, 141, 36, 13);
    monitorSidechain.setBounds(4, 154, 36, 10);
    threshold.setBounds(46, 18, 30, 137);
    listen.setBounds(4, 113, 36, 13);
    bypass.setBounds(4, 171, 35, 14);
    depth.setBounds(0, 0, 0, 0);
    release.setBounds(0, 0, 0, 0);
    output.setBounds(0, 0, 0, 0);
    preset.setBounds(0, 0, 0, 0);
}

void LaPautaDeEsserAudioProcessorEditor::timerCallback() { repaint(); }
