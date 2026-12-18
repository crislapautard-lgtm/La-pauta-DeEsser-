#pragma once
#include <JuceHeader.h>
namespace LaPautaPresets {
struct Preset { const char* name; float threshold, frequency, attenuation, release, output; int mode; };
const Preset* getPresets(int& count);
void applyPreset(juce::AudioProcessorValueTreeState& state, int index);
}
