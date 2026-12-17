#pragma once
#include <juce_dsp/juce_dsp.h>

namespace bluewhale
{
struct RC
{
    float z = 0;
    float low(float x, float k)
    {
        const float v = (x-z)*k;
        z += 2*v;
        return z-v;
    }
    float high(float x, float k) { return x-low(x,k); }
};

inline float pole(float hz, float sr)
{
    const float g = std::tan(juce::MathConstants<float>::pi * std::min(.44f,hz/sr));
    return g/(1+g);
}

// Tabulate the implicit shunt equation v + R * 2 Is sinh(v / (2 nVt)) = vin.
// Each polarity has two series silicon junctions. Build away from the audio thread.
struct Shunt
{
    std::array<float,4097> table;
    Shunt()
    {
        double v = 0;
        for (size_t i=0; i<table.size(); ++i)
        {
            for (int j=0; j<4; ++j)
            {
                constexpr double vt=.089, a=2*15000*2.5e-9;
                v -= (v + a*std::sinh(v/vt) - i/1024.)/(1 + a/vt*std::cosh(v/vt));
            }
            table[i]=(float)v;
        }
    }
    float operator()(float x) const
    {
        const float index = std::min(std::abs(x)*1024,4095.999f);
        const int i = (int)index;
        return std::copysign(table[i]+(index-i)*(table[i+1]-table[i]),x);
    }
};

// Non-inverting discrete amplifier. Backward Euler companion for Rf || Cf
// and series Rg,Cg. Solve the feedback divider at the actual rail-limited
// output so overdrive also changes the charge stored by the two capacitors.
struct Network
{
    float ground, charge, cap, offset;
    void prepare(float sr, float rg, float cg, float cf, float fixed)
    {
        ground = 1/(rg + 1/(sr*cg));
        charge = ground/(sr*cg);
        cap = cf*sr;
        offset = fixed;
    }
    struct Coefficients { float beta, memory, closed; };
    Coefficients at(float pot) const
    {
        const float gf = cap + 1/(offset+pot);
        const float beta = gf/(gf+ground);
        return {beta,cap/(gf+ground),1/(beta+1.f/650)};
    }
};
struct Amplifier
{
    float groundV=0, feedbackV=0;
    float tick(float x, const Network& n, Network::Coefficients k, float asym)
    {
        const float history = (1-k.beta)*groundV-k.memory*feedbackV;
        const float request = (x-history)*k.closed;
        const float rail = 2.85f + (request>0 ? asym : -asym);
        const float u = request/rail;
        // Smooth, fairly abrupt JFET/PNP headroom knee with unity slope at zero.
        const float y = request / std::sqrt(std::sqrt(1+u*u*u*u));
        const float minus = k.beta*y + history;
        groundV += n.charge*(minus-groundV);
        feedbackV = y-minus;
        return y;
    }
};

struct Circuit
{
    struct Parts
    {
        Network first, second;
        float bass, treble, coupling, returnLo, returnHi;
        void prepare(float sr)
        {
            first.prepare(sr,1500,150e-9f,47e-12f,22000);
            second.prepare(sr,2200,1.e-6f,100e-12f,33000);
            bass=pole(188,sr);
            treble=pole(2192,sr);
            coupling=pole(72,sr);
            returnLo=pole(180,sr);
            returnHi=pole(2450,sr);
        }
    };
    Amplifier a,b;
    RC bass, treble, coupling, fbLow, fbHigh;
    std::vector<float> delay;
    size_t cursor=0;
    void prepare(float sr)
    {
        delay.resize(std::max(1,juce::roundToInt(.0067f*sr)));
        reset();
    }
    void reset()
    {
        a={}; b={}; bass={}; treble={}; coupling={}; fbLow={}; fbHigh={};
        std::fill(delay.begin(),delay.end(),0.f);
        cursor=0;
    }
    float tick(float x, const Parts& p, const Shunt& diodes, Network::Coefficients k1,
               Network::Coefficients k2, float deep, float smooth, float feedback)
    {
        const float send = a.tick(x + feedback*delay[cursor],p.first,k1,.21f);
        // Reduced fixed stack: low shelf and parallel treble bypass around the mid loss.
        const float stack = .105f*send + (.36f+.17f*deep)*bass.low(send,p.bass)
                            + (.095f-.055f*smooth)*treble.high(send,p.treble);
        const float inter = coupling.high(diodes(stack),p.coupling);
        const float y = b.tick(inter,p.second,k2,-.16f);
        const float band = fbLow.low(fbHigh.high(y,p.returnLo),p.returnHi);
        delay[cursor] = band/std::sqrt(1+band*band);
        if (++cursor==delay.size()) cursor=0;
        return y;
    }
};

// Passive tone approximation, then a state-variable resonant boost at 128 Hz.
struct Output
{
    RC dc, tone, contour, roll;
    float integrator=0, low=0;
    float tick(float x, float t, float deep, float smooth, const float* k)
    {
        const float bright = contour.low(x,k[0])*.55f + x*.45f;
        const float dark = tone.low(bright,k[1]);
        const float voice = dark + (bright-dark)*(.04f+1.23f*t*t)*(1-.47f*smooth);
        const float v = dc.high(roll.low(voice,k[2]),k[3]);
        const float band = (integrator+k[4]*(v-low))*k[5];
        const float lp = low+k[4]*band;
        integrator = 2*band-integrator;
        low = 2*lp-low;
        return v+(.76f+.55f*deep)*band;
    }
};
}
