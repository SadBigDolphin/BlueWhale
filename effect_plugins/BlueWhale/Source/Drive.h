#pragma once
#include "Alignment.h"
#include "Circuit.h"

namespace bluewhale
{
struct Settings
{
    float gain=.3f, tone=.42f, level=.5f;
    int mode=0;
    bool bypass=false;
    int quality=1;
    float tide=0;
    int breath=0;
    float time=600, depth=.5f;
    int bubble=0;
    float low=200, high=3600, abyss=0;
};

using Block = juce::dsp::AudioBlock<float>;
using Ramp = juce::SmoothedValue<float>;
struct Frame { float pot, deep, smooth, feedback, protection; };

class Path
{
    using OS = juce::dsp::Oversampling<float>;
    std::unique_ptr<OS> os;
    Circuit stages[2];
    Circuit::Parts parts;
    Alignment pad;
    int ratio=1, delay=0;
public:
    Ramp weight;
    juce::AudioBuffer<float> output;
    int prepare(int power,float sr,int n)
    {
        ratio=1<<power;
        parts.prepare(sr*ratio);
        for (auto& s:stages) s.prepare(sr*ratio);
        output.setSize(2,n);
        weight.reset(sr,.014);
        if (power)
        {
            os=std::make_unique<OS>(2,power,OS::filterHalfBandFIREquiripple,true,true);
            os->initProcessing(n);
            delay=juce::roundToInt(os->getLatencyInSamples());
        }
        return delay;
    }
    void align(int maximum) { pad.prepare(maximum-delay); }
    void reset()
    {
        if (os) os->reset();
        pad.reset();
        for (auto& stage:stages) stage.reset();
    }
    void render(Block input, const Frame* f, const Shunt& diodes)
    {
        const auto n=input.getNumSamples(), channels=input.getNumChannels();
        auto result=Block(output).getSubsetChannelBlock(0,channels).getSubBlock(0,n);
        auto work=os ? os->processSamplesUp(input) : result;
        if (!os) work.copyFrom(input);
        for (size_t i=0; i<n; ++i)
        {
            const auto a=parts.first.at(f[i].pot), b=parts.second.at(f[i].pot);
            for (size_t c=0; c<channels; ++c)
            {
                auto* x=work.getChannelPointer(c)+i*ratio;
                for (int j=0; j<ratio; ++j)
                    x[j]=stages[c].tick(x[j],parts,diodes,a,b,f[i].deep,f[i].smooth,f[i].feedback);
            }
        }
        if (os) os->processSamplesDown(result);
        pad.process(result);
    }
};

struct Motion
{
    float fast=0, slow=0, ramp=0, cycle=0, mod=0, tail=0;
    float attack, release, follow, smooth, fade, sr;
    int lock=0;
    void prepare(float rate)
    {
        *this={};
        sr=rate;
        auto coeff=[rate](float ms){return 1-std::exp(-1000/(rate*ms));};
        attack=coeff(.65f); release=coeff(46); follow=coeff(45);
        smooth=coeff(1.5f); fade=coeff(220);
    }
    float advance(float peak, float tide, int breath, float time, float depth)
    {
        fast+=(peak-fast)*(peak>fast ? attack : release);
        slow+=(fast-slow)*follow;
        if (lock>0) --lock;
        if (fast>.003f && fast>slow*1.65f && !lock)
        {
            ramp=cycle=0;
            lock=(int)(.09f*sr);
        }
        // No indefinitely sustained oscillation from silence or a stopped transport.
        tail+=((fast>.0015f ? 1.f : 0.f)-tail)*(fast>.0015f ? attack : fade);
        const float step=1000/(sr*time);
        ramp=std::min(1.f,ramp+step);
        cycle+=step;
        if (cycle>=1) cycle-=1;
        const float shape=breath==1 ? 2*ramp-1 : breath==2 ? 1-2*ramp :
                          breath==3 ? -std::cos(juce::MathConstants<float>::twoPi*cycle) : 0;
        const float touch=(fast-.078f)/(fast+.078f);
        mod+=smooth*(.64f*tide*touch + .44f*depth*shape - mod);
        return mod;
    }
};

class Drive
{
    struct Channel { RC input, lo, hi; Output post; } ch[2];
    Shunt diodes;
    Motion motion;
    Path paths[3];
    Ramp gain,tone,level,wet,deep,smooth,tide,time,depth,abyss,lo,hi,bands[3];
    Alignment dry, clean;
    juce::AudioBuffer<float> input, remainder;
    std::vector<Frame> frames;
    int capacity=0, latency=0, target=0, prime=0, primeLength=0;
    float sr=0, kIn=0, k[6]{};
    static constexpr float volts=.58f;
    void control(Settings s, bool init)
    {
        auto set=[&](Ramp& r,float v)
        {
            if (init) { r.reset(sr,.014); r.setCurrentAndTargetValue(v); }
            else r.setTargetValue(v);
        };
        set(gain,s.gain); set(tone,s.tone); set(level,s.level);
        set(wet,s.bypass ? 0.f : 1.f);
        set(deep,s.mode==1); set(smooth,s.mode==2);
        set(tide,s.tide); set(time,s.time); set(depth,s.depth);
        set(abyss,s.bypass ? 0.f : s.abyss);
        set(lo,pole(s.low,sr)); set(hi,pole(s.high,sr));
        constexpr int mask[] {7,1,2,4,3,6,5};
        for (int i=0; i<3; ++i) set(bands[i],(mask[s.bubble]>>i)&1);
    }
public:
    int prepare(float rate, int blockSize, Settings s)
    {
        sr=rate;
        capacity=juce::jlimit(64,4096,blockSize);
        input.setSize(2,capacity);
        remainder.setSize(2,capacity);
        frames.resize(capacity);
        latency=0;
        for (int i=0;i<3;++i)
            latency=std::max(latency,paths[i].prepare(i ? i+1 : 0,sr,capacity));
        for (auto& p:paths) p.align(latency);
        dry.prepare(latency);
        clean.prepare(latency);
        primeLength=2*latency+(int)(.012f*sr);
        kIn=pole(16,sr);
        k[0]=pole(4600,sr); k[1]=pole(620,sr); k[2]=pole(10600,sr); k[3]=pole(14,sr);
        k[4]=std::tan(juce::MathConstants<float>::pi*128/sr);
        k[5]=1/(1+k[4]*(.82f+k[4]));
        reset(s);
        return latency;
    }
    void reset(Settings s)
    {
        if (!capacity) return;
        for (auto& c:ch) c={};
        motion.prepare(sr);
        target=s.quality;
        prime=0;
        for (int i=0;i<3;++i)
        {
            paths[i].reset();
            paths[i].weight.setCurrentAndTargetValue(i==target ? 1.f : 0.f);
        }
        dry.reset(); clean.reset();
        control(s,true);
    }
    void process(juce::AudioBuffer<float>& audio,Settings s)
    {
        if (!capacity || !audio.getNumChannels()) return;
        control(s,false);
        if (target!=s.quality)
        {
            target=s.quality;
            prime=0;
            // Hold the current blend while the new path fills. Restart all ramps
            // together, even if the user changes rate in the middle of a fade.
            if (paths[target].weight.getCurrentValue()==0)
            {
                paths[target].reset();
                prime=primeLength;
            }
            for (int i=0;i<3;++i)
            {
                auto& w=paths[i].weight;
                w.setCurrentAndTargetValue(w.getCurrentValue());
                w.setTargetValue(i==target ? 1.f : 0.f);
            }
        }
        for (int i=0;i<audio.getNumSamples();i+=capacity)
            chunk(Block(audio).getSubBlock(i,std::min(capacity,audio.getNumSamples()-i)),s.breath);
    }
private:
    void chunk(Block audio,int breath)
    {
        const auto n=audio.getNumSamples(), channels=audio.getNumChannels();
        auto pre=Block(input).getSubsetChannelBlock(0,channels).getSubBlock(0,n);
        auto rest=Block(remainder).getSubsetChannelBlock(0,channels).getSubBlock(0,n);
        for (size_t i=0;i<n;++i)
        {
            const float l=lo.getNextValue(), h=hi.getNextValue();
            const float a=bands[0].getNextValue(), b=bands[1].getNextValue(), c=bands[2].getNextValue();
            float peak=0;
            for (size_t j=0;j<channels;++j)
            {
                auto& x=audio.getChannelPointer(j)[i];
                if (!std::isfinite(x)) x=0;
                const float v=juce::jlimit(-4.f,4.f,x);
                peak=std::max(peak,std::abs(v));
                // Complementary split: (L, H-L, x-H). All bands = x exactly.
                const float low=ch[j].lo.low(v,l), top=ch[j].hi.low(v,h);
                const float send=(a-b)*low+(b-c)*top+c*v;
                pre.getChannelPointer(j)[i]=ch[j].input.high(volts*send,kIn);
                rest.getChannelPointer(j)[i]=v-send;
            }
            const float mod=motion.advance(peak,tide.getNextValue(),breath,time.getNextValue(),depth.getNextValue());
            const float d=juce::jlimit(0.f,1.f,gain.getNextValue()+mod);
            const float fb=abyss.getNextValue();
            // Lower return level as the gain rises. Saturate inside the loop as well.
            frames[i]={250000*d*d*d,deep.getNextValue(),smooth.getNextValue(),
                       .16f*fb*fb*motion.tail/(1+18*d*d*d),std::min(1.f,fb*10)};
        }
        for (auto& p:paths)
            if (p.weight.getTargetValue()>0 || p.weight.getCurrentValue()>0)
                p.render(pre,frames.data(),diodes);
        dry.process(audio);
        clean.process(rest);
        for (size_t i=0;i<n;++i)
        {
            float sum[2]{};
            for (auto& p:paths)
            {
                const float w=prime ? p.weight.getCurrentValue() : p.weight.getNextValue();
                if (w>0)
                    for (size_t c=0;c<channels;++c) sum[c]+=w*p.output.getReadPointer((int)c)[i];
            }
            if (prime) --prime;
            const float t=tone.getNextValue(), v=level.getNextValue(), mix=wet.getNextValue();
            for (size_t c=0;c<channels;++c)
            {
                const float y=ch[c].post.tick(sum[c],t,frames[i].deep,frames[i].smooth,k);
                float effect=v*v*(.44f*y+4*rest.getChannelPointer(c)[i]);
                // Preserve the full boost range with Abyss off. Fade in a soft
                // ceiling for feedback peaks without touching the bypass path.
                if (frames[i].protection>0 && std::abs(effect)>.80f)
                {
                    const float excess=std::abs(effect)-.80f;
                    const float limited=.80f+.18f*excess/(.18f+excess);
                    effect+=frames[i].protection*(std::copysign(limited,effect)-effect);
                }
                auto& x=audio.getChannelPointer(c)[i];
                x=(1-mix)*x+mix*effect;
            }
        }
    }
};
}
