#include "PluginEditor.h"
#include "FactoryPresets.h"

namespace
{
    const juce::Colour panel (0xffd0d0cc), ink (0xff17191a), dark (0xff292c2f);
    void styleButton(juce::Button& b)
    {
        b.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff3c4145));
        b.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
        b.setColour(juce::TextButton::textColourOnId, juce::Colour(0xffffdf35));
    }
    void styleSlider(juce::Slider& s, bool vertical)
    {
        s.setSliderStyle(vertical ? juce::Slider::LinearVertical : juce::Slider::LinearHorizontal);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 22);
        s.setColour(juce::Slider::trackColourId, juce::Colour(0xff222629));
        s.setColour(juce::Slider::thumbColourId, juce::Colour(0xffe5e5df));
        s.setColour(juce::Slider::textBoxTextColourId, ink);
        s.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xffeeeeea));
        s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff5a5c5d));
    }
}

LaPautaDeEsserAudioProcessorEditor::LaPautaDeEsserAudioProcessorEditor(LaPautaDeEsserAudioProcessor& p)
    : AudioProcessorEditor(&p), audio(p)
{
    styleSlider(threshold, true);
    styleSlider(frequency, false);
    styleSlider(depth, false);
    styleSlider(release, false);
    styleSlider(output, false);
    threshold.setName("Threshold"); frequency.setName("Frequency"); depth.setName("Atten");
    release.setName("Release"); output.setName("Output");
    for (auto* s : { &threshold, &frequency, &depth, &release, &output }) addAndMakeVisible(*s);

    mode.addItem("Split", 1); mode.addItem("Wide", 2); addAndMakeVisible(mode);
    listen.setButtonText("S. Chain"); bypass.setButtonText("Bypass");
    monitorAudio.setButtonText("Audio"); monitorSidechain.setButtonText("S. Chain");
    for (auto* b : { static_cast<juce::Button*>(&listen), static_cast<juce::Button*>(&bypass),
                     static_cast<juce::Button*>(&monitorAudio), static_cast<juce::Button*>(&monitorSidechain) })
    { styleButton(*b); addAndMakeVisible(*b); }

    int count = 0; auto* ps = LaPautaPresets::getPresets(count);
    for (int i = 0; i < count; ++i) preset.addItem(ps[i].name, i + 1);
    preset.setTextWhenNothingSelected("Factory Presets"); addAndMakeVisible(preset);
    preset.onChange = [this] { if (preset.getSelectedId() > 0) LaPautaPresets::applyPreset(audio.state, preset.getSelectedId() - 1); };\n    monitorAudio.onClick = [this] { listen.setToggleState(false, juce::sendNotification); };\n    monitorSidechain.onClick = [this] { listen.setToggleState(true, juce::sendNotification); };

    auto setupLabel = [this](juce::Label& l, const juce::String& t)
    {
        l.setText(t, juce::dontSendNotification);
        l.setJustificationType(juce::Justification::centred);
        l.setColour(juce::Label::textColourId, ink);
        l.setFont(juce::Font(juce::FontOptions(17.0f, juce::Font::bold)));
        addAndMakeVisible(l);
    };
    setupLabel(title, "LA PAUTA  DeEsser");
    setupLabel(thresholdCaption, "THRESHOLD");
    setupLabel(attenCaption, "ATTEN");
    setupLabel(outputCaption, "OUTPUT");
    setupLabel(frequencyCaption, "FREQUENCY");
    setupLabel(sidechainCaption, "SIDECHAIN / MONITOR");

    aThreshold = std::make_unique<Attachment>(p.state, "threshold", threshold);
    aFrequency = std::make_unique<Attachment>(p.state, "frequency", frequency);
    aDepth = std::make_unique<Attachment>(p.state, "depth", depth);
    aRelease = std::make_unique<Attachment>(p.state, "release", release);
    aOutput = std::make_unique<Attachment>(p.state, "output", output);
    aMode = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.state, "mode", mode);
    aListen = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state, "listen", listen);
    aBypass = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state, "bypass", bypass);

    setResizable(true, true);
    setResizeLimits(520, 470, 1100, 900);
    setSize(760, 620);
    startTimerHz(20);
}

void LaPautaDeEsserAudioProcessorEditor::drawMeter(juce::Graphics& g, juce::Rectangle<int> area,
                                                    float db, juce::Colour fill, const juce::String& label,
                                                    const juce::String& value)
{
    g.setColour(ink); g.setFont(juce::Font(15.0f, juce::Font::bold));
    g.drawText(label, area.removeFromTop(25), juce::Justification::centred);
    auto number = area.removeFromBottom(27);
    auto track = area.reduced(area.getWidth() / 3, 3);
    g.setColour(juce::Colour(0xff26292b)); g.fillRoundedRectangle(track.toFloat(), 4.0f);
    const float norm = juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);
    auto active = track.withTop(track.getBottom() - juce::roundToInt(track.getHeight() * norm));
    g.setColour(fill); g.fillRoundedRectangle(active.toFloat(), 3.0f);
    g.setColour(juce::Colour(0xff777976)); g.drawRect(track, 1);
    g.setColour(ink); g.setFont(juce::Font(15.0f));
    g.fillRect(number.reduced(8, 3)); g.setColour(juce::Colours::white);
    g.drawText(value, number, juce::Justification::centred);
}

void LaPautaDeEsserAudioProcessorEditor::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds();
    g.fillAll(panel);
    g.setColour(juce::Colour(0xff151719)); g.fillRect(bounds.removeFromBottom(48));
    g.setColour(juce::Colours::white); g.setFont(juce::Font(25.0f, juce::Font::bold));
    g.drawText("LA PAUTA  DeEsser", getLocalBounds().removeFromBottom(48).reduced(18, 0), juce::Justification::centredRight);

    auto body = getLocalBounds().withTrimmedBottom(48);
    const int leftW = juce::roundToInt(body.getWidth() * 0.25f);
    const int centerW = juce::roundToInt(body.getWidth() * 0.43f);
    g.setColour(ink); g.drawRect(body.removeFromLeft(leftW), 2);
    g.drawRect(body.removeFromLeft(centerW), 2);
    g.drawRect(body, 2);

    auto meterArea = getLocalBounds().withTrimmedTop(55).withTrimmedBottom(55);
    const int rightX = leftW + centerW;
    const int rightW = getWidth() - rightX;
    const int meterW = rightW / 2;
    const int centerX = leftW;
    const int centerMeterStart = centerX + juce::roundToInt(centerW * 0.40f);
    const int centerMeterW = juce::roundToInt(centerW * 0.30f);
    drawMeter(g, { centerMeterStart, meterArea.getY(), centerMeterW, meterArea.getHeight() },
              audio.inputDb.load(), juce::Colour(0xff168fd0), "INPUT", juce::String(audio.inputDb.load(), 1) + " dB");
    drawMeter(g, { centerMeterStart + centerMeterW, meterArea.getY(), centerMeterW, meterArea.getHeight() },
              -audio.reductionDb.load(), juce::Colour(0xffed3827), "ATTEN", "-" + juce::String(audio.reductionDb.load(), 1) + " dB");
    drawMeter(g, { rightX + 5, meterArea.getY(), meterW - 10, meterArea.getHeight() },
              audio.outputLDb.load(), juce::Colour(0xffe28b20), "OUTPUT L", juce::String(audio.outputLDb.load(), 1) + " dB");
    drawMeter(g, { rightX + meterW + 5, meterArea.getY(), meterW - 10, meterArea.getHeight() },
              audio.outputRDb.load(), juce::Colour(0xffe28b20), "OUTPUT R", juce::String(audio.outputRDb.load(), 1) + " dB");
}

void LaPautaDeEsserAudioProcessorEditor::resized()
{
    auto body = getLocalBounds().withTrimmedTop(8).withTrimmedBottom(48).reduced(10);
    const int leftW = juce::roundToInt(body.getWidth() * 0.25f);
    const int centerW = juce::roundToInt(body.getWidth() * 0.43f);
    auto left = body.removeFromLeft(leftW).reduced(10);
    auto center = body.removeFromLeft(centerW).reduced(12);
    auto right = body.reduced(8);

    title.setBounds(12, getHeight() - 43, getWidth() - 24, 34);
    frequencyCaption.setBounds(left.removeFromTop(27));
    frequency.setBounds(left.removeFromTop(62));
    sidechainCaption.setBounds(left.removeFromTop(30));
    mode.setBounds(left.removeFromTop(34).reduced(2));
    monitorAudio.setBounds(left.removeFromTop(34).reduced(2));
    monitorSidechain.setBounds(left.removeFromTop(34).reduced(2));
    listen.setBounds(left.removeFromTop(34).reduced(2));
    output.setBounds(left.removeFromTop(68));
    release.setBounds(left.removeFromTop(68));
    preset.setBounds(left.removeFromBottom(30));

    thresholdCaption.setBounds(center.removeFromTop(30));
    auto controlRow = center;
    threshold.setBounds(controlRow.removeFromLeft(controlRow.getWidth() * 0.42f).reduced(5));
    auto meters = controlRow.reduced(5);
    attenCaption.setBounds(meters.removeFromTop(30));
    depth.setBounds(meters.removeFromBottom(65));
    bypass.setBounds(meters.removeFromBottom(34).reduced(2));

    outputCaption.setBounds(right.removeFromTop(30));
    // The stereo output meters are drawn in paint; keep the live output gain control in the left panel.
}

void LaPautaDeEsserAudioProcessorEditor::timerCallback() { repaint(); }
