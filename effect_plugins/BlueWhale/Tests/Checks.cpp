#include "../Source/Processor.h"
#include "../Source/Artwork.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <iostream>
using namespace juce;
using namespace bluewhale;
static void check(bool ok, String msg)
{
    if (!ok) throw std::runtime_error(msg.toStdString());
}
static void saveImage(File f, Image image)
{
    FileOutputStream stream(f);
    stream.setPosition(0);
    stream.truncate();
    check(PNGImageFormat().writeImageToStream(image,stream),"PNG");
}
static void manifest(Processor& p,File path)
{
    auto doc = JSON::parse(path);
    auto* params = doc["parameters"].getArray();
    check(doc["plugin"].toString() == p.getName() && doc["version"].toString() == JucePlugin_VersionString
          && params && params->size() == p.getParameters().size(),"Manifest");
    StringArray seen;
    for (int i=0; i<params->size(); ++i)
    {
        auto item = params->getReference(i);
        auto* q = p.state.getParameter(item["id"].toString());
        check(q && p.getParameters()[i] == q && q->getName(64) == item["name"].toString(),"Name/ID");
        check(!seen.contains(q->getName(64),true),"Duplicate name");
        seen.add(q->getName(64));
        auto range = q->getNormalisableRange();
        auto close = [](float a, float b) { return std::abs(a-b)<.0001f; };
        const float expected=item["default"];
        check(std::abs(q->convertFrom0to1(q->getDefaultValue())-expected)<
              std::max(.0001f,std::abs(expected)*1.e-6f),"Default "+q->getName(64));
        if (auto* choices = item["choices"].getArray())
        {
            check(q->getNumSteps() == choices->size(),"Choice count");
            for (int n=0; n<choices->size(); ++n)
            {
                check(q->getText(q->convertTo0to1((float)n),64) == (*choices)[n].toString(),"Choice text");
                check(q->convertFrom0to1(float(n)/(choices->size()-1))==n,"Choice mapping");
            }
        }
        else if (item["type"].toString()=="bool") check(q->isBoolean(),"Bool");
        else check(close(range.start,item["min"]) && close(range.end,item["max"]) &&
                   close(range.skew,item["skew"]) && close(range.interval,item["step"]) &&
                   q->getLabel() == item["unit"].toString(),"Range");
        for (float t : {0.f,.5f,1.f})
            if (item["type"].toString()=="float" || t != .5f)
                check(close(q->convertTo0to1(q->convertFrom0to1(t)),t),"Round trip "+q->getName(64));
    }
    auto previous=p.state.copyState();
    previous.removeChild(previous.getChildWithProperty("id","oversampling"),nullptr);
    MemoryBlock bytes;
    AudioProcessor::copyXmlToBinary(*previous.createXml(),bytes);
    p.state.getParameter("oversampling")->setValueNotifyingHost(0);
    p.setStateInformation(bytes.getData(),(int)bytes.getSize());
    check(p.settings().quality==1, "Missing oversampling should recover 4x");
}
constexpr int rate = 48000;
// Identical automation events split into different host buffer lengths.
static void partitions()
{
    auto render = [](int block)
    {
        Settings s{.4f,.3f,.5f,1,false,0};
        Drive fx;
        fx.prepare(rate,127,s);
        AudioBuffer<float> data(2,8192);
        Random noise(1983);
        for (int i=0; i<data.getNumSamples(); ++i)
            for (int c=0; c<2; ++c) data.setSample(c,i,noise.nextFloat()*.2f-.1f);
        for (int i=0; i<8192; i+=block)
        {
            s.quality = (i/1024)%3;
            s.mode = (i/1024+1)%3;
            s.bubble=(i/1024)%7; s.abyss=.72f; s.tide=-.5f; s.breath=3;
            s.gain = .15f + (i/1024)*.12f;
            s.bypass = (i/1024)==3;
            AudioBuffer<float> sub(data.getArrayOfWritePointers(),2,i,block);
            fx.process(sub,s);
        }
        return data;
    };
    auto a = render(32), b = render(1024);
    for (int c=0; c<2; ++c)
        for (int i=0; i<8192; ++i)
            check(std::abs(a.getSample(c,i) - b.getSample(c,i)) < .00002f,"Block-size dependent output");
}
static void demo(Processor& p,File f)
{
    // Short synthetic plucked-string riff. Repeat the exact same input for A/B.
    constexpr int beat = 12000, size = 12 * beat;
    AudioBuffer<float> riff(1,size);
    riff.clear();
    Random rnd(74);
    auto pluck = [&](int start,int note,int length,float gain,bool muted)
    {
        const int n = roundToInt(rate / MidiMessage::getMidiNoteInHertz(note) - .5);
        std::vector<float> ring(n);
        for (auto& v:ring) v = rnd.nextFloat()-.5f;
        float z=0;
        for (int i=0; i<length; ++i)
        {
            auto& s = ring[i%n];
            float current = s;
            s = (muted ? .91f : .993f)*.5f*(s + ring[(i+1)%n]);
            z += .24f*(current-z);
            float env = jmin(1.f,i/55.f,(length-i)/850.f);
            riff.addSample(0,start+i,z*gain*env);
        }
    };
    for (int i : {0,1,2,4,5,6,8})
    {
        int root = i == 2 ? 43 : i == 6 ? 45 : 40;
        bool muted = i%4 < 2;
        for (int s=0; s<3; ++s)
            pluck(i*beat+90*s,root+s*7-(s==2 ? 2 : 0),muted ? 9300 : i == 8 ? 42000 : 23000,.42f,muted);
    }
    AudioBuffer<float> result(1,size*8);
    int j = 0;
    for (float v : {-1.f,.12f,.45f,.94f,.4f,.3f,.55f,.45f})
    {
        AudioBuffer<float> audio(riff);
        if (v >= 0)
        {
            p.state.getParameter(ids[0])->setValueNotifyingHost(v);
            p.state.getParameter(ids[4])->setValueNotifyingHost(0);
            p.state.getParameter("mode")->setValueNotifyingHost(0);
            p.state.getParameter("tide")->setValueNotifyingHost(j==4?0.f:.5f);
            p.state.getParameter("breath")->setValueNotifyingHost(j==5?1.f/3:0.f);
            p.state.getParameter("breathDepth")->setValueNotifyingHost(.9f);
            p.state.getParameter("bubble")->setValueNotifyingHost(j==6?5.f/6:0.f);
            p.state.getParameter("abyss")->setValueNotifyingHost(j==7?.8f:0.f);
            p.prepareToPlay(rate,257);
            MidiBuffer m;
            p.processBlock(audio,m);
        }
        auto rms = audio.getRMSLevel(0,0,size);
        std::cout << "Drive " << v << " RMS " << rms << std::endl;
        check(rms > .005f,"Demo silent");
        audio.applyGain(jmin(.85f / audio.getMagnitude(0,size),.105f / rms));
        result.copyFrom(0,j++*size,audio,0,0,size);
    }
    auto file = f.createOutputStream();
    check(file && file->setPosition(0) && file->truncate().wasOk(),"WAV file");
    std::unique_ptr<OutputStream> stream(std::move(file));
    auto writer = WavAudioFormat().createWriterFor(stream,AudioFormatWriterOptions()
                 .withSampleRate(rate).withNumChannels(1).withBitsPerSample(24));
    check(writer && writer->writeFromAudioSampleBuffer(result,0,result.getNumSamples()),"WAV");
}


static Button* findKey(Component& parent,String name)
{
    for (auto* c:parent.getChildren())
    {
        if (auto* b=dynamic_cast<Button*>(c); b && b->getName()==name) return b;
        if (auto* b=findKey(*c,name)) return b;
    }
    return nullptr;
}
static void views(File out)
{
    Processor p;
    std::unique_ptr<AudioProcessorEditor> editor(p.createEditor());
    auto save=[&](String name)
    {
        saveImage(out.getChildFile(name+".png"),editor->createComponentSnapshot(editor->getLocalBounds()));
    };
    save("BlueWhale");
    auto click=[&](String name)
    {
        auto* b=findKey(*editor,name);
        check(b && b->isVisible(),"Button "+name);
        if (b->getClickingTogglesState()) b->setToggleState(!b->getToggleState(),sendNotificationSync);
        else b->onClick();
    };
    click("DIVE  >>");
    check(editor->getWidth()>700,"Expanded");
    click("MID+HIGH"); click("INHALE"); click("8x"); click("DEEP");
    auto s=p.settings();
    check(s.bubble==5 && s.breath==1 && s.quality==2 && s.mode==1,"Selection");
    p.state.getParameter("gain")->setValueNotifyingHost(.89f);
    p.state.getParameter("abyss")->setValueNotifyingHost(.7f);
    p.state.getParameter("tide")->setValueNotifyingHost(.12f);
    auto* foot=dynamic_cast<ui::Treadle*>(findKey(*editor,"Bypass"));
    check(foot!=nullptr,"Treadle");
    auto motion=[&](float y)
    {
        return MouseEvent(Desktop::getInstance().getMainMouseSource(),{121.f,y},
               ModifierKeys(ModifierKeys::leftButtonModifier),1,0,0,0,0,foot,foot,
               Time::getCurrentTime(),{121.f,110.f},Time::getCurrentTime(),1,true);
    };
    foot->mouseDown(motion(110));
    foot->mouseDrag(motion(75));
    foot->mouseUp(motion(75));
    check(!p.settings().bypass && p.settings().time>900,"Spout drag should not switch bypass");
    foot->energy=1;
    save("Dive");
    foot->energy=0;
    click("RESET FX");
    check(p.settings().abyss==0 && p.settings().bubble==0 && p.settings().breath==0 &&
          p.settings().tide==0 && p.settings().mode==1,"Reset FX");
    click("<<  CLOSE");
    click("Bypass");
    check(p.settings().bypass && editor->getWidth()==448,"Bypass / close");
    save("Sleeping");
    editor.reset();
    p.state.getParameter("level")->setValueNotifyingHost(.861f);
    editor.reset(p.createEditor());
    int count=0;
    for (auto* c:editor->getChildComponent(0)->getChildren())
        if (auto* knob=dynamic_cast<Slider*>(c))
        {
            auto* q=p.state.getParameter(ids[count++]);
            check(std::abs(knob->getValue()-q->getValue())<.001,"Reopen");
            knob->setValue(.648,sendNotificationSync);
            check(std::abs(q->getValue()-.648f)<.001,"Knob");
        }
    check(count==3,"Three main dials");
}
static void switching()
{
    Settings s{.32f,.5f,.75f,1,false,0};
    Drive fx;
    fx.prepare(rate,32,s);
    float last=0, maxStep=0;
    int sample=0;
    for (int n : {2048,432,400,544,768,960,2048})
    {
        AudioBuffer<float> b(1,n);
        for (int i=0;i<n;++i)
            b.setSample(0,i,.16f*std::sin(MathConstants<double>::twoPi*(sample+i)*100/rate));
        fx.process(b,s);
        for (int i=0;i<n;++i)
        {
            const float y=b.getSample(0,i);
            if (sample) maxStep=jmax(maxStep,std::abs(y-last));
            last=y;
        }
        sample+=n;
        s.quality=(s.quality+1)%3;
    }
    check(maxStep<.04f,"Switching transient");
    std::cout<<"100 Hz rapid switch max step "<<maxStep<<std::endl;
}
static void circuit()
{
    Shunt shunt;
    for (int i=-3500;i<=3500;++i)
    {
        double v=shunt(i*.001f);
        check(std::abs(v+7.5e-5*std::sinh(v/.089)-i*.001)<.0001,"Diode residual");
    }
    Motion motion;
    motion.prepare(rate);
    for (int i=0;i<4800;++i) motion.advance(.21f,1,0,200,.5f);
    check(motion.mod>.1f,"Tide positive");
    for (int i=0;i<4800;++i) motion.advance(.21f,-1,0,200,.5f);
    check(motion.mod<-.1f,"Tide reverse");
    for (int m:{1,2,3})
    {
        motion.prepare(rate);
        for (int i=0;i<500;++i) motion.advance(.17f,0,m,200,1);
        float onset=motion.mod;
        for (int i=500;i<(m==3?4800:9600);++i) motion.advance(.17f,0,m,200,1);
        check((motion.mod-onset)*(m==2?-1:1)>.65f,"Breath contour");
    }
    for (int q=0;q<3;++q)
    {
        Drive fx;
        Settings s{.1f,.5f,1,1,true,q};
        int latency=fx.prepare(rate,70,s);
        AudioBuffer<float> b(1,8192);
        b.clear();
        b.setSample(0,0,.75f);
        fx.process(b,s);
        for (int i=0;i<8192;++i)
            check(b.getSample(0,i)==(i==latency?.75f:0.f),"Bypass alignment");
        s.bypass=false;
        auto response = [&](int hz,float amplitude)
        {
            fx.reset(s);
            for (int i=0;i<8192;++i)
                b.setSample(0,i,amplitude*std::sin(MathConstants<double>::twoPi*i*hz/rate));
            fx.process(b,s);
            return b.getRMSLevel(0,4096,4096);
        };
        s.mode=0; const auto classic=response(100,.002f);
        s.mode=1; const auto deep=response(100,.002f);
        s.mode=2; const auto smooth=response(5000,.002f);
        s.mode=0;
        check(deep>classic && response(5000,.002f)>smooth,"Mode direction");
        s.tone=0; const auto dark=response(6000,.01f);
        s.tone=1; check(response(6000,.01f)>dark*2,"Tone");
        s.gain=0; s.tone=.5f;
        const auto clean=response(700,.001f);
        const auto soft=response(700,.1f);
        s.gain=1;
        const auto hot=response(700,.1f);
        std::cout<<"rate option "<<q<<" clean/soft/hot "<<clean<<" "<<soft<<" "<<hot<<std::endl;
        check(response(700,.001f)>3*clean && hot<soft*4,"Gain compression");
        s.level=0; check(response(700,.5f)==0,"Mute");
        s.level=.5f; s.gain=.45f;
        s.bubble=1; const auto bass=response(90,.01f);
        s.bubble=3; check(response(90,.01f)<bass,"Bubble split");
        s.bubble=0;
        const auto dry=response(440,.04f);
        s.abyss=1;
        const auto echo=response(440,.04f);
        check(std::abs(dry-echo)>.0001f,"Abyss");
        s.mode=1; s.depth=1; s.breath=3; s.time=20; s.tide=-1;
        for (int j=0;j<20;++j)
        {
            b.clear();
            fx.process(b,s);
            for (int i=0;i<8192;++i)
                check(std::isfinite(b.getSample(0,i)) && std::abs(b.getSample(0,i))<1,"Unbounded tail");
        }
        check(b.getMagnitude(0,8192)<.00001f,"Tail did not decay");
    }
}
static void stress()
{
    for (int hz:{44100,48000,96000})
    {
        Settings s;
        s.level=s.abyss=s.depth=1;
        s.time=20;
        Drive fx;
        fx.prepare((float)hz,63,s);
        Random gen(24);
        AudioBuffer<float> data(2,137);
        float peak=0;
        for (int n=0;n<720;++n)
        {
            s.mode=(n/7)%3;
            s.quality=(n/23)%3;
            s.bubble=(n/9)%7;
            s.tide=n%46<23 ? -1.f:1.f;
            s.gain=n%60<30 ? 0.f:1.f;
            s.breath=(n/41)%4;
            s.low=n%34<17 ? 40.f:1000.f;
            s.high=n%56<28 ? 1100.f:14000.f;
            for (int i=0;i<data.getNumSamples();++i)
            {
                data.setSample(0,i,4*gen.nextFloat()-2);
                data.setSample(1,i,.5f*std::sin(.062f*(n*137+i)));
            }
            if (n==50) data.setSample(0,0,std::numeric_limits<float>::quiet_NaN());
            fx.process(data,s);
            for (int c=0;c<2;++c)
                for (int i=0;i<data.getNumSamples();++i)
                {
                    const float v=data.getSample(c,i);
                    check(std::isfinite(v) && std::abs(v)<.981f,"Feedback peak");
                    peak=std::max(peak,std::abs(v));
                }
        }
        check(peak>.8f,"Feedback stress signal too weak");
        std::cout<<hz<<" Hz stress peak "<<peak<<std::endl;
    }
}
int main(int argc,char** argv) try
{
    ScopedJuceInitialiser_GUI gui;
    check(argc==2,"Pass project directory");
    const auto root=File::getCurrentWorkingDirectory().getChildFile(argv[1]);
    const auto out=File::getSpecialLocation(File::currentExecutableFile).getSiblingFile("checks");
    check(out.createDirectory().wasOk(),"Output dir");
    Processor p;
    check(p.state.getRawParameterValue("oversampling")->load()==0, "Oversampling must start off");
    manifest(p,root.getChildFile("parameters.json"));
    views(out);
    partitions();
    switching();
    circuit();
    stress();
    demo(p,out.getChildFile("BlueWhale.wav"));
    std::cout<<"All checks passed"<<std::endl;
    return 0;
}
catch (const std::exception& e) { std::cerr<<e.what()<<std::endl; return 1; }
