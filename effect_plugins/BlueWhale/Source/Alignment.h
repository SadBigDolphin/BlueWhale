#pragma once
#include <juce_dsp/juce_dsp.h>

namespace bluewhale
{
// All internal delays use the host sample rate. Zero length is a passthrough.
struct Alignment
{
    void prepare(int length)
    {
        samples.setSize(2, length);
        reset();
    }
    void reset() { samples.clear(); pos = 0; }
    void process(juce::dsp::AudioBlock<float> block)
    {
        const auto length = samples.getNumSamples();
        if (length == 0) return;
        for (size_t i = 0; i < block.getNumSamples(); ++i)
        {
            for (size_t c = 0; c < block.getNumChannels(); ++c)
                std::swap(block.getChannelPointer(c)[i], samples.getWritePointer((int)c)[pos]);
            if (++pos == length) pos = 0;
        }
    }
    juce::AudioBuffer<float> samples;
    int pos = 0;
};
}
