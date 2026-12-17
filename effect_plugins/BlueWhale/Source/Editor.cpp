#include "Processor.h"
#include "Artwork.h"

namespace bluewhale::ui
{
using APVTS=AudioProcessorValueTreeState;
struct Key final : Button
{
    Key(): Button("") { setMouseCursor(MouseCursor::PointingHandCursor); }
    bool blue=false;
    void paintButton(Graphics& g,bool over,bool down) override
    {
        const auto box=getLocalBounds().toFloat().reduced(1.5f);
        const auto accent=blue?aqua:gold;
        const bool selected=getToggleState() || down;
        g.setColour(selected ? accent : over ? Colour(0xff254964) : Colour(0xff091d35));
        g.fillRoundedRectangle(box,4);
        g.setColour(over || hasKeyboardFocus(true) ? cream : muted.withAlpha(.33f));
        g.drawRoundedRectangle(box,4,1);
        print(g,getName(),0,0,getWidth(),getHeight(),getHeight()>33 ? 15.f : 13.5f,
              selected ? ink : cream,.02f);
    }
};

struct Row final : Component
{
    Key keys[7];
    std::unique_ptr<ParameterAttachment> link;
    int count=0;
    void bind(Component& parent, APVTS& state,int param,int x,int y,int w,int h)
    {
        auto& p=*state.getParameter(ids[param]);
        count=p.getNumSteps();
        jassert(count<=7);
        for (int i=0;i<count;++i)
        {
            auto& k=keys[i];
            k.blue=param>=6;
            k.setName(p.getText((float)i/(count-1),32));
            k.setTitle(String(names[param])+" "+k.getName());
            k.onClick=[this,i]{link->setValueAsCompleteGesture((float)i);};
            addAndMakeVisible(k);
        }
        link=std::make_unique<ParameterAttachment>(p,[this](float value)
        {
            for (int i=0;i<count;++i) keys[i].setToggleState(i==roundToInt(value),dontSendNotification);
        });
        link->sendInitialUpdate();
        setBounds(x,y,w,h);
        parent.addAndMakeVisible(*this);
    }
    void resized() override
    {
        for (int i=0;i<count;++i)
        {
            int n=count==7 ? (i<4?4:3) : count, index=i%n;
            if (count==7 && i>=4) index=i-4;
            int h=count==7?getHeight()/2:getHeight();
            int x=getWidth()*index/n;
            keys[i].setBounds(x,i>=4?h:0,getWidth()*(index+1)/n-x,h);
        }
    }
};

struct Fader final : Slider
{
    std::unique_ptr<APVTS::SliderAttachment> link;
    int param=0;
    bool bubble() const { return param==11 || param==12; }
    void bind(Component& parent,APVTS& state,int id,int y)
    {
        param=id;
        setName(names[id]);
        setSliderStyle(LinearHorizontal);
        setTextBoxStyle(NoTextBox,false,0,0);
        setMouseCursor(MouseCursor::LeftRightResizeCursor);
        setBounds(23,y,332,bubble()?38:49);
        parent.addAndMakeVisible(*this);
        link=std::make_unique<APVTS::SliderAttachment>(state,ids[id],*this);
        setDoubleClickReturnValue(true,initial[id]);
    }
    void paint(Graphics& g) override
    {
        const float x=10.f+312.f*(float)valueToProportionOfLength(getValue());
        const float y=bubble()?19.f:36.f;
        const auto colour=param==13 ? gold:aqua;
        const float start=param==6?166.f:10.f;
        if (!bubble())
        {
            print(g,getName().toUpperCase(),0,0,150,20,14,cream,.08f);
            print(g,param==8? String(roundToInt(getValue()))+" ms" : String(roundToInt(getValue()*100))+"%",
                  250,0,82,20,16,colour);
            g.setColour(Colour(0xff274968)); g.fillRoundedRectangle(9,y-2,314,4,2);
            g.setColour(colour); g.fillRoundedRectangle(std::min(start,x),y-2,std::abs(x-start),4,2);
            glint(g,x,y,7,colour);
        }
        else
        {
            g.setColour(Colour(0xff375976)); g.drawLine(10,y,322,y,1);
            glint(g,x,y,10,colour);
            const auto hz=String(roundToInt(getValue()))+" Hz";
            print(g,hz,roundToInt(x)+(x<166?14:-96),0,82,38,15,cream);
        }
    }
    static void glint(Graphics& g,float x,float y,float r,Colour colour)
    {
        disc(g,x,y,r+1,ink);
        disc(g,x,y,r,colour);
        disc(g,x,y,r-2,Colour(0xff185374));
        disc(g,x-2,y-2,2,cream);
    }
};

struct Dive final : Component
{
    Row breath,bubble;
    Fader tide,time,depth,low,high,abyss;
    Key reset;
    explicit Dive(APVTS& state)
    {
        setSize(378,748);
        tide.bind(*this,state,6,89);
        breath.bind(*this,state,7,22,218,334,34);
        time.bind(*this,state,8,264);
        depth.bind(*this,state,9,320);
        bubble.bind(*this,state,10,22,432,334,68);
        low.bind(*this,state,11,511);
        high.bind(*this,state,12,552);
        abyss.bind(*this,state,13,650);
        reset.setName("RESET FX");
        reset.setBounds(252,16,104,33);
        reset.onClick=[&state]
        {
            for (int i=6;i<(int)std::size(ids);++i)
            {
                auto& p=*state.getParameter(ids[i]);
                p.beginChangeGesture();
                p.setValueNotifyingHost(p.getDefaultValue());
                p.endChangeGesture();
            }
        };
        addAndMakeVisible(reset);
    }
    void paint(Graphics& g) override
    {
        bevel(g,0,0,378,748,16,0xff102e4d,0xff061321);
        print(g,"UNDERWATER",14,16,212,33,21,gold,.16f);
        for (int y:{59,174,385,602})
        {
            g.setColour(muted.withAlpha(.4f)); g.drawLine(22.f,(float)y,356.f,(float)y);
        }
        print(g,"01   /   PICK DYNAMICS",22,62,334,22,13,muted,.11f);
        print(g,"REVERSE",21,140,78,19,12,muted);
        print(g,"NATURAL",131,140,116,19,12,cream);
        print(g,"DYNAMIC",275,140,83,19,12,muted);
        print(g,"02   /   BREATH",20,181,338,31,18,aqua,.14f);
        print(g,"03   /   BUBBLE",20,393,338,31,18,aqua,.14f);
        print(g,"04   /   FILTERED FEEDBACK",20,613,338,25,13,muted,.11f);
        print(g,"LOW",20,500,59,15,12,muted);
        print(g,"HIGH",20,541,59,15,12,muted);
        print(g,"6.7 ms    /    RESONANT RETURN",22,708,334,18,12,muted,.12f);
    }
};

struct Panel final : Component, private Timer
{
    Processor& processor;
    Image background=chassis();
    Knob knobs[3];
    Row modes,quality;
    Treadle foot;
    Key dive;
    std::unique_ptr<APVTS::SliderAttachment> links[3];
    std::unique_ptr<APVTS::ButtonAttachment> bypass;
    explicit Panel(Processor& p): processor(p), foot(p.state)
    {
        setSize(448,748);
        setOpaque(true);
        const int cx[]{350,224,98};
        for (int i=0;i<3;++i)
        {
            auto& k=knobs[i];
            k.setName(names[i]);
            k.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
            k.setTextBoxStyle(Slider::NoTextBox,false,0,0);
            int r=i==1?48:56;
            k.setBounds(cx[i]-r,(i==1?129:111)-r,2*r,2*r);
            addAndMakeVisible(k);
            links[i]=std::make_unique<APVTS::SliderAttachment>(p.state,ids[i],k);
            k.setDoubleClickReturnValue(true,initial[i]);
            k.onValueChange=[this]{updatePose();};
        }
        foot.setBounds(25,319,398,341);
        addAndMakeVisible(foot);
        bypass=std::make_unique<APVTS::ButtonAttachment>(p.state,"bypass",foot);
        foot.onStateChange=[this]{repaint(190,5,115,53); updatePose();};
        modes.bind(*this,p.state,3,73,181,302,30);
        quality.bind(*this,p.state,5,42,672,215,34);
        dive.setName("DIVE  >>");
        dive.setClickingTogglesState(true);
        dive.blue=true;
        dive.setBounds(276,672,130,34);
        addAndMakeVisible(dive);
        processor.activity.store(0);
        updatePose();
        startTimerHz(30);
    }
    ~Panel() override {stopTimer();}
    void updatePose()
    {
        const float d=(float)knobs[0].getValue()+.08f*foot.energy;
        foot.pose=d<.47f?1:d<.78f?2:3;
        foot.repaint();
    }
    void timerCallback() override
    {
        const float peak=processor.activity.exchange(0);
        const float next=foot.getToggleState()?0:juce::jlimit(0.f,1.f,peak*4.3f);
        foot.energy+=(next>foot.energy?.66f:.17f)*(next-foot.energy);
        foot.phase=std::fmod(foot.phase+.058f,10*pi);
        updatePose();
    }
    void paint(Graphics& g) override
    {
        g.setImageResamplingQuality(Graphics::highResamplingQuality);
        g.drawImage(background,getLocalBounds().toFloat());
        lamp(g,!foot.getToggleState());
    }
};

struct Editor final : AudioProcessorEditor
{
    Panel panel;
    Dive extra;
    explicit Editor(Processor& p): AudioProcessorEditor(p), panel(p), extra(p.state)
    {
        addAndMakeVisible(panel);
        addChildComponent(extra);
        setResizable(true,true);
        panel.dive.onClick=[this]{open(panel.dive.getToggleState());};
        open(false);
    }
    void open(bool visible)
    {
        const int h=getHeight()>0?getHeight():748;
        extra.setVisible(visible);
        panel.dive.setName(visible?"<<  CLOSE":"DIVE  >>");
        const int width=visible?832:448;
        getConstrainer()->setFixedAspectRatio(width/748.);
        setResizeLimits(roundToInt(width*.7),524,width*2,1496);
        setSize(roundToInt(h*width/748.),h);
    }
    void resized() override
    {
        const float scale=getHeight()/748.f;
        panel.setTransform(AffineTransform::scale(scale));
        extra.setTransform(AffineTransform::translation(454,0).scaled(scale));
    }
    void paint(Graphics& g) override {g.fillAll(Colour(0xff10151c));}
};
}
juce::AudioProcessorEditor* bluewhale::Processor::createEditor() {return new ui::Editor(*this);}
