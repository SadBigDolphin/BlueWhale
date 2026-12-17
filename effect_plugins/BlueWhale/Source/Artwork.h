#pragma once
#include <WhaleArt.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace bluewhale::ui
{
using namespace juce;
inline const Colour cream(0xffffefd1), gold(0xffffd273), aqua(0xff79e6f5), ink(0xff06131e), muted(0xff9ab9d1);
constexpr float pi=MathConstants<float>::pi;

inline void print(Graphics& g, String s, int x,int y,int w,int h,float size, Colour colour=cream,
                  float tracking=.05f, int style=Font::bold, String face="Arial")
{
    g.setFont(Font(FontOptions(face,size,style)).withExtraKerningFactor(tracking));
    g.setColour(colour);
    g.drawText(s,x,y,w,h,Justification::centred);
}
inline void disc(Graphics& g, float x,float y,float r,Colour colour)
{
    g.setColour(colour);
    g.fillEllipse(x-r,y-r,r*2,r*2);
}
inline void bevel(Graphics& g, float x,float y,float w,float h,float r,
                  uint32_t top,uint32_t bottom)
{
    g.setGradientFill(ColourGradient(Colour(top),x,y,Colour(bottom),x,y+h,false));
    g.fillRoundedRectangle(x,y,w,h,r);
}
inline void metal(Graphics& g,float x,float w)
{
    ColourGradient gradient(Colour(0xff37414a),x,0,Colour(0xff283540),x+w,0,false);
    gradient.addColour(.18,Colour(0xfff2efdf));
    gradient.addColour(.42,Colour(0xff75858d));
    gradient.addColour(.74,Colour(0xfff7f4e9));
    g.setGradientFill(gradient);
}
inline void lamp(Graphics& g,bool on)
{
    disc(g,224,31,12,ink);
    metal(g,214,20); g.fillEllipse(214,21,20,20);
    disc(g,224,31,9,Colour(0xff390710));
    if (on)
    {
        g.setGradientFill(ColourGradient(Colour(0xffff1b07),224,31,Colour(0x00ff1b07),253,31,true));
        g.fillEllipse(195,2,58,58);
    }
    g.setGradientFill(ColourGradient(Colour(on?0xffffe88e:0xff974646),222,28,
                                     Colour(on?0xffff2405:0xff330509),228,36,true));
    g.fillEllipse(217,24,14,14);
    disc(g,222,28,2,cream.withAlpha(.75f));
}
inline void grain(Graphics& g,Rectangle<int> area,float amount)
{
    Image texture(Image::ARGB,area.getWidth()*2,area.getHeight()*2,true);
    Image::BitmapData data(texture,Image::BitmapData::writeOnly);
    Random rnd(3131);
    for (int y=0;y<data.height;++y)
        for (int x=0;x<data.width;++x)
            data.setPixelColour(x,y,(rnd.nextBool()?Colours::white:Colours::black).withAlpha(amount*rnd.nextFloat()));
    g.drawImage(texture,area.toFloat());
}
inline Image chassis()
{
    Image image(Image::RGB,896,1496,true);
    Graphics g(image);
    g.addTransform(AffineTransform::scale(2));
    g.fillAll(Colour(0xff10151c));
    bevel(g,4,1,440,745,28,0xff92caf8,0xff021130);
    bevel(g,7,4,434,734,25,0xff204a9f,0xff07215c);
    bevel(g,11,5,426,724,22,0xff3983ed,0xff0c3889);
    bevel(g,16,7,416,713,20,0xff2364ce,0xff174bae);
    bevel(g,24,12,400,209,15,0xff03143a,0xff93c8ff);
    bevel(g,26,15,396,203,13,0xff071939,0xff154a99);
    bevel(g,32,21,384,194,10,0xff0a285b,0xff123d83);
    grain(g,{17,15,414,701},.115f);
    print(g,"CHECK",239,22,57,18,12,gold,.07f);
    print(g,"LEVEL",42,32,112,24,19,gold);
    print(g,"GAIN",294,32,112,24,19,gold);
    print(g,"TONE",169,58,110,22,16,gold);
    print(g,"OUTPUT",51,225,84,20,15,gold);
    print(g,"INPUT",322,225,68,20,15,gold);
    for (float x : {40.f,310.f})
    {
        juce::Path tri; tri.addTriangle(x,235,x+10,229,x+10,241);
        g.setColour(gold); g.fillPath(tri);
    }
    for (int d=0;d<2;++d)
    {
        float x=d ? 413.f : 9.f;
        bevel(g,x,225,26,90,5,0xff14337b,0xff528ee3);
        bevel(g,x+3,228,20,83,4,0xff123578,0xff0e285f);
        for (int j=0;j<12;++j)
            bevel(g,x+4,232+j*6.4f,18,4,1,0xff2f6bca,0xff081c4c);
    }
    for (int i=0;i<2;++i)
        print(g,"Blue Whale",30+i,239-i*2,388,56,54,i?gold:Colour(0xff07265a),-.045f,Font::bold|Font::italic,"Arial Black");
    print(g,"BLUES OVERDRIVE",40,293,368,22,16,cream,.27f);
    // Chassis ears, transverse hinge and the captive battery compartment screw.
    bevel(g,8,320,432,36,8,0xff001638,0xff001028);
    bevel(g,16,325,416,20,4,0xffa1cfff,0xff052863);
    for (float x:{11.f,394.f})
    {
        bevel(g,x,318,43,39,8,0xff679eea,0xff0d2863);
        bevel(g,x+3,321,37,31,6,0xff3276df,0xff10439c);
        metal(g,x+11,21); g.fillEllipse(x+11,327,21,21);
        disc(g,x+21.5f,337.5f,7,ink);
        disc(g,x+21.5f,337.5f,4,Colour(0xff344252));
    }
    bevel(g,24,349,400,320,18,0xff021536,0xff051433);
    bevel(g,174,712,100,36,9,0xff08215d,0xff030c20);
    bevel(g,189,715,70,31,6,0xff494f58,0xff090a0f);
    for (int j=0;j<15;++j)
        bevel(g,193+j*4.2f,717,2,26,1,0xff707682,0xff1a1b21);
    return image;
}

struct Knob final : Slider
{
    void paint(Graphics& g) override
    {
        g.addTransform(AffineTransform::scale(getWidth()/112.f).translated(getWidth()/2.f,getHeight()/2.f));
        const float angle=((float)getValue()-.5f)*4.8f;
        for (int j=0;j<=20;++j)
        {
            const float a=(j-10)*.24f, x=std::sin(a), y=-std::cos(a);
            const float r=j%5==0?54.f:49.f;
            g.setColour(j%5==0 ? gold : cream);
            g.drawLine(44*x,44*y,r*x,r*y,j%5==0?2.5f:1.4f);
        }
        for (int i=0;i<7;++i) disc(g,1,5,39.f+i,Colours::black.withAlpha(.105f));
        disc(g,0,0,41,Colour(0xff02060a));
        for (int i=0;i<60;++i)
        {
            const float a=i*pi/30+angle;
            const float x=std::sin(a), y=-std::cos(a);
            g.setColour(Colour(0xff272831).brighter(.6f-.4f*y-.2f*x));
            g.drawLine(34*x,34*y,40*x,40*y,1.9f);
        }
        disc(g,0,0,36,Colour(0xff01030a));
        g.setGradientFill(ColourGradient(Colour(0xff494d54),-20,-30,Colour(0xff101114),15,30,false));
        g.fillEllipse(-34,-34,68,68);
        disc(g,0,0,28,Colour(0xff090b10));
        g.setGradientFill(ColourGradient(Colour(0xff303338),-10,-19,Colour(0xff14151a),18,24,false));
        g.fillEllipse(-26,-26,52,52);
        g.setColour(cream);
        g.drawLine(0,0,35*std::sin(angle),-35*std::cos(angle),4.5f);
        disc(g,0,0,3,cream);
        if (isMouseOverOrDragging() || hasKeyboardFocus(true))
        {
            g.setColour(ink.withAlpha(.94f)); g.fillRoundedRectangle(-33,-14,66,28,5);
            print(g,String(getValue()*100,1)+"%",-33,-14,66,28,16,gold);
        }
    }
    void mouseEnter(const MouseEvent& e) override { Slider::mouseEnter(e); repaint(); }
    void mouseExit(const MouseEvent& e) override { Slider::mouseExit(e); repaint(); }
};

struct Treadle final : Button
{
    Image rubber{Image::RGB,724,546,true}, whales[4];
    RangedAudioParameter& time;
    RangedAudioParameter& breath;
    bool dragging=false;
    float origin=0;
    int pose=1;
    float energy=0, phase=0;
    explicit Treadle(AudioProcessorValueTreeState& state) : Button("Bypass"),
        time(*state.getParameter("breathTime")), breath(*state.getParameter("breath"))
    {
        setClickingTogglesState(true);
        setMouseCursor(MouseCursor::PointingHandCursor);
        auto sheet=ImageCache::getFromMemory(WhaleArt::Whales_png,WhaleArt::Whales_pngSize);
        const int w=sheet.getWidth()/2,h=sheet.getHeight()/2;
        for (int i=0;i<4;++i) whales[i]=sheet.getClippedImage({(i%2)*w,(i/2)*h,w,h});
        Graphics g(rubber);
        g.addTransform(AffineTransform::scale(2));
        bevel(g,0,0,362,273,0,0xff192431,0xff090e15);
        for (int j=0;j<44;++j)
            bevel(g,0,5+j*6,362,4,0,0xff28323e,0xff050a10);
        bevel(g,17,12,328,248,11,0xff0a121c,0xff2b3841);
        bevel(g,19,14,324,244,10,0xff101d2a,0xff07111d);
        grain(g,{0,0,362,273},.11f);
        for (auto p : {Point<float>(47,107),{232,48},{256,61},{74,54},{311,134}})
        {
            juce::Path star;
            star.addStar(p,4,2,7);
            g.setColour(gold); g.fillPath(star);
        }
        print(g,"MELANCHOLY DOLPHIN",18,218,326,33,16,cream,.18f);
    }
    ~Treadle() override { if (dragging) time.endChangeGesture(); }
    void mouseDown(const MouseEvent& e) override
    {
        origin=time.getValue();
        Button::mouseDown(e);
    }
    void mouseDrag(const MouseEvent& e) override
    {
        const int dy=e.getDistanceFromDragStartY();
        if (!dragging && breath.getValue()>0 && std::abs(dy)>5 &&
            Rectangle<int>(61,45,140,99).contains(e.getMouseDownPosition()))
        {
            dragging=true;
            time.beginChangeGesture();
            setState(buttonNormal);
        }
        if (dragging)
            time.setValueNotifyingHost(jlimit(0.f,1.f,origin-dy/200.f));
        else Button::mouseDrag(e);
    }
    void mouseUp(const MouseEvent& e) override
    {
        if (dragging)
        {
            dragging=false;
            time.endChangeGesture();
            setState(buttonNormal);
            repaint();
        }
        else Button::mouseUp(e);
    }
    void paintButton(Graphics& g,bool over,bool down) override
    {
        if (down) g.addTransform(AffineTransform::scale(1,.988f).translated(0,6));
        bevel(g,41,1,316,39,8,0xff7ab7ff,0xff08205a);
        bevel(g,44,4,310,28,6,0xff3476d7,0xff19479e);
        bevel(g,2,25,394,313,14,0xff84bbff,0xff09205a);
        bevel(g,5,28,388,304,12,0xff215dbe,0xff154294);
        bevel(g,12,38,374,289,12,0xff001537,0xff588fe3);
        bevel(g,15,41,368,282,11,0xff323c49,0xff030810);
        g.setImageResamplingQuality(Graphics::highResamplingQuality);
        g.drawImage(rubber,Rectangle<float>(18,45,362,273));
        if (over || hasKeyboardFocus(true))
        {
            g.setColour(aqua.withAlpha(.75f)); g.drawRoundedRectangle(14,40,370,285,11,1.5f);
        }
        const float y=91-9*energy+2*std::sin(phase);
        for (int j=0;j<4;++j)
        {
            juce::Path wave;
            for (int i=0;i<=300;++i)
            {
                float h=228+j*8+(3+energy*3)*std::sin(.093f*i+phase+j);
                if (i) wave.lineTo(49.f+i,h); else wave.startNewSubPath(49,h);
            }
            g.setColour(aqua.withAlpha(.55f-.1f*j)); g.strokePath(wave,PathStrokeType(1.6f));
        }
        const float spray=dragging ? .2f+.8f*time.getValue() : energy;
        if (!getToggleState() && spray>.01f)
        {
            for (int j=-4;j<=4;++j)
            {
                for (int i=0;i<8;++i)
                {
                    const float u=std::fmod(.125f*i+phase*.8f+j*.23f+2,1.f);
                    const float x=127+u*j*(5+spray*10);
                    const float h=4*u*(1-u)*spray*(55-std::abs(j)*4);
                    disc(g,x,y+29-h,(1-u)*2.5f+1,aqua.withAlpha(.88f-u*.55f));
                }
            }
        }
        g.setOpacity(1);
        g.drawImage(whales[getToggleState()?0:pose],Rectangle<float>(60,y,278,185.33f));
        if (dragging)
            print(g,time.getCurrentValueAsText()+" ms",206,65,119,24,17,gold);
        for (int i=0;i<3;++i)
        {
            g.setColour(aqua.withAlpha(.65f));
            const float r=3.f+i;
            g.drawEllipse(57+i*8.f,172-i*15.f+4*std::sin(phase+i),2*r,2*r,1.5f);
        }
    }
};
}
