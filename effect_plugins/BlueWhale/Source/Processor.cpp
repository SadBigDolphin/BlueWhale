#include "Processor.h"

namespace bluewhale
{
using namespace juce;
static AudioProcessorValueTreeState::ParameterLayout layout()
{
    AudioProcessorValueTreeState::ParameterLayout result;
    const auto percent = AudioParameterFloatAttributes()
        .withLabel("%")
        .withStringFromValueFunction([](float v, int) { return String(v * 100, 1); })
        .withValueFromStringFunction([](const String& s) { return .01f * s.getFloatValue(); });
    for (int i = 0; i < 3; ++i)
        result.add(std::make_unique<AudioParameterFloat>(ParameterID{ids[i],1},names[i],
                   NormalisableRange<float>(0,1,.001f),initial[i],percent));
    result.add(std::make_unique<AudioParameterChoice>(ParameterID{ids[3],1},names[3],
               StringArray{"CLASSIC","DEEP","SMOOTH"},0));
    result.add(std::make_unique<AudioParameterBool>(ParameterID{ids[4],1},names[4],false));
    result.add(std::make_unique<AudioParameterChoice>(ParameterID{ids[5],1},names[5],
               StringArray{"OFF","4x","8x"},(int)initial[5]));
    auto continuous = [&](int i, float lo, float hi, float skew, String unit)
    {
        auto attr = AudioParameterFloatAttributes().withLabel(unit)
                    .withStringFromValueFunction([](float v, int) { return String(v,1); });
        result.add(std::make_unique<AudioParameterFloat>(ParameterID{ids[i],1},names[i],
            NormalisableRange<float>(lo,hi,0,skew),initial[i],attr));
    };
    auto amount = [&](int i, float lo = 0)
    {
        result.add(std::make_unique<AudioParameterFloat>(ParameterID{ids[i],1},names[i],
            NormalisableRange<float>(lo,1,.001f),initial[i],percent));
    };
    amount(6,-1);
    result.add(std::make_unique<AudioParameterChoice>(ParameterID{ids[7],1},names[7],
        StringArray{"OFF","INHALE","EXHALE","WAVE"},0));
    continuous(8,20,4000,.4f,"ms");
    amount(9);
    result.add(std::make_unique<AudioParameterChoice>(ParameterID{ids[10],1},names[10],
        StringArray{"OFF","LOW","MID","HIGH","LOW+MID","MID+HIGH","EDGES"},0));
    continuous(11,40,1000,.5f,"Hz");
    continuous(12,1100,14000,.5f,"Hz");
    amount(13);
    return result;
}
Processor::Processor() : AudioProcessor(BusesProperties()
    .withInput("Input", AudioChannelSet::stereo(), true)
    .withOutput("Output", AudioChannelSet::stereo(), true)), state(*this,nullptr,"BlueWhale",layout())
{
    for (size_t i = 0; i < std::size(ids); ++i)
        params[i] = state.getRawParameterValue(ids[i]);
}
Settings Processor::settings() const
{
    return {params[0]->load(), params[1]->load(), params[2]->load(),
            roundToInt(params[3]->load()), params[4]->load() > .5f, roundToInt(params[5]->load()),
            params[6]->load(), roundToInt(params[7]->load()), params[8]->load(), params[9]->load(),
            roundToInt(params[10]->load()), params[11]->load(), params[12]->load(), params[13]->load()};
}
bool Processor::isBusesLayoutSupported(const BusesLayout& b) const
{
    auto s = b.getMainOutputChannelSet();
    return s == b.getMainInputChannelSet() && (s == AudioChannelSet::mono() || s == AudioChannelSet::stereo());
}
void Processor::prepareToPlay(double sr, int n)
{
    setLatencySamples(engine.prepare((float) sr, n, settings()));
    activity.store(0);
}
void Processor::reset()
{
    engine.reset(settings());
    activity.store(0);
}
void Processor::processBlock(AudioBuffer<float>& audio, MidiBuffer&)
{
    ScopedNoDenormals guard;
    if (!audio.getNumSamples()) return;
    const float peak = audio.getMagnitude(0,audio.getNumSamples());
    activity.store(jmax(peak,activity.load()));
    engine.process(audio,settings());
}
void Processor::processBlockBypassed(AudioBuffer<float>& audio, MidiBuffer&)
{
    ScopedNoDenormals guard;
    auto s = settings();
    s.bypass = true;
    engine.process(audio,s);
}
void Processor::getStateInformation(MemoryBlock& data)
{
    if (auto xml = state.copyState().createXml()) copyXmlToBinary(*xml,data);
}
void Processor::setStateInformation(const void* data,int size)
{
    if (auto xml = getXmlFromBinary(data,size); xml && xml->hasTagName(state.state.getType()))
    {
        auto restored = ValueTree::fromXml(*xml);
        for (int i = 0; i < (int)std::size(ids); ++i)
            if (!restored.getChildWithProperty("id", ids[i]).isValid())
                restored.appendChild(ValueTree("PARAM", {{"id",ids[i]}, {"value",i == 5 ? 1.f : initial[i]}}), nullptr);
        state.replaceState(restored);
    }
}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new bluewhale::Processor; }
