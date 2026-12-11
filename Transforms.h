#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

namespace mvp
{
// Builds the stereo impulse response for one of the 15 Transforms (index into transformNames()).
// Every IR is synthesised procedurally and normalised to unit energy per channel.
juce::AudioBuffer<float> makeTransformIR (int index, double sampleRate);
} // namespace mvp
