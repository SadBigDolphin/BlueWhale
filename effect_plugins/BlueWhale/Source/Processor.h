#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Drive.h"

namespace bluewhale
{
inline constexpr const char* ids[] {"gain", "tone", "level", "mode", "bypass", "oversampling", "tide", "breath", "breathTime", "breathDepth", "bubble", "bubbleLow", "bubbleHigh", "abyss"};
inline constexpr const char* names[] {"Gain", "Tone", "Level", "Mode", "Bypass", "Oversampling", "Tide", "Breath", "Breath Time", "Breath Depth", "Bubble", "Bubble Low", "Bubble High", "Abyss"};
inline constexpr float initial[] {0.3f, 0.42f, 0.5f, 0, 0, 1, 0, 0, 600, 0.5f, 0, 200, 3600, 0};

class Processor final : public juce::AudioProcessor
{
public:
    Processor();
    juce::AudioProcessorValueTreeState state;
    std::atomic<float> activity{0};
    Settings settings() const;
    void prepareToPlay(double,int) override;
    void reset() override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return state.getParameter(ids[4]); }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*,int) override;
private:
    Drive engine;
    std::atomic<float>* params[std::size(ids)]{};
};
}
