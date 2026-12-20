#include "../Source/PluginProcessor.h"
#include "../Source/WorkbenchEditor.h"
#include <iostream>
#include <cstdlib>
using namespace mooger::desk;
namespace
{
void check(bool b,const char* s){if(!b){std::cerr<<"FAIL workbench: "<<s<<'\n';std::exit(1);}}
double render(Workbench& w,int count=4096,int block=128)
{
    double e=0;while(count>0){int n=std::min(count,block);juce::AudioBuffer<float> a(2,n);juce::MidiBuffer midi;w.render(a,midi,nullptr);for(int c=0;c<2;++c)for(int i=0;i<n;++i){float f=a.getSample(c,i);check(std::isfinite(f)&&std::abs(f)<=1,"nonfinite output");e+=f*f;}count-=n;}return e;
}
void snapshot(juce::AudioProcessorEditor& e,const char* name){auto im=e.createComponentSnapshot(e.getLocalBounds());auto file=juce::File::getCurrentWorkingDirectory().getChildFile(name);file.deleteFile();auto stream=file.createOutputStream();juce::PNGImageFormat png;check(stream&&png.writeImageToStream(im,*stream),"snapshot");}
}
void runWorkbenchTests()
{
    check(library().size()==84,"catalog does not have 84 real module types");
    const auto index=juce::JSON::parse(juce::File(WORKBENCH_CATALOG_FILE)).getProperty("modules",{});
    check(index.isArray()&&index.getArray()->size()==84,"catalog JSON missing");
    for(auto item:*index.getArray())check(definition(item.getProperty("type",{}).toString().toStdString()),"catalog JSON does not match factories");
    Workbench w;w.prepare(48000);check(w.state().modules.empty(),"startup is not blank");w.playing=true;check(render(w)==0,"empty desk has audio");
    int v=w.add("VCO",17.5f,31.25f),out=w.add("OUT",700,20);check(v>0&&out>0,"add");
    check(render(w)==0,"unpatched source leaks to master");check(w.connect({v,4,out,0}),"connect");check(render(w)>0.01,"VCO to OUT silent");
    w.move(v,377.5f,413.25f);check(w.state().modules[0].x==377.5f&&render(w)>0.01,"free move");
    int dup=w.duplicate(v);check(dup!=v,"duplicate ID");w.setValue(dup,0,12);check(w.state().modules[0].values[0]!=w.state().modules[2].values[0],"shared knobs");
    check(w.replace(v,"OSC"),"replace source");check(w.state().wires.size()==1&&w.state().wires[0].output==4,"named replacement lost MIX");
    auto saved=w.save();auto xml=saved.createXml();check(xml!=nullptr,"save xml");Workbench copy;check(copy.restore(juce::ValueTree::fromXml(*xml)),"XML roundtrip");check(copy.save().isEquivalentTo(saved),"state changed on roundtrip");
    auto invalid=saved.createCopy();invalid.getChild(0).setProperty("type","NOT_REAL",nullptr);check(!copy.restore(invalid)&&copy.save().isEquivalentTo(saved),"invalid load damaged state");
    auto face=w.save();w.setRear(true);check(w.state().rear&&w.state().wires.size()==1,"flip erased patch");
    w.remove(v);check(w.state().wires.empty(),"dangling wire");check(w.undo()&&w.state().wires.size()==1,"undo deletion");
    w.disconnect(out,0);check(w.state().wires.empty(),"disconnect");
    int seq=w.add("STEPSEQ",20,20);auto s=w.state();auto data=s.modules.back().data;data[2]=7;w.setData(seq,data);auto tree=w.save();auto doc=tree.createXml();Workbench seqCopy;check(seqCopy.restore(juce::ValueTree::fromXml(*doc))&&seqCopy.state().modules.back().data[2]==7,"pattern XML roundtrip");
    Workbench midiVoice;midiVoice.prepare(48000);int voice=midiVoice.add("FMVOICE",0,0),midiOut=midiVoice.add("OUT",300,0);midiVoice.connect({voice,0,midiOut,0});midiVoice.keyboardTarget=voice;midiVoice.playing=true;
    juce::AudioBuffer<float> onset(2,128);juce::MidiBuffer notes;notes.addEvent(juce::MidiMessage::noteOn(1,69,0.8f),64);midiVoice.render(onset,notes,nullptr);
    for(int i=0;i<64;++i)check(onset.getSample(0,i)==0,"MIDI started before event offset");check(render(midiVoice)>0.001,"targeted MIDI voice silent");Workbench midiReload;check(midiReload.restore(midiVoice.save())&&midiReload.keyboardTarget.load()==voice,"saved MIDI target lost");
    // Every registered descriptor creates and processes its real DSP implementation.
    for(const auto& d:library())
    {
        Workbench single;single.prepare(48000);int id=single.add(d.type,0,0);check(id>0,"factory add failed");single.impulse=id;single.keyboardTarget=id;single.playing=true;render(single,256,64);
    }
    ANKSModularProcessor p;check(p.isWorkbench()&&p.workbench.state().modules.empty(),"plugin does not start with blank workbench");p.prepareToPlay(48000,128);
    auto e=std::unique_ptr<juce::AudioProcessorEditor>(p.createEditor());check(dynamic_cast<WorkbenchEditor*>(e.get()),"wrong editor");snapshot(*e,"MOOGER-rack-workbench-empty.png");
    int a=p.workbench.add("VCO",40,45),b=p.workbench.add("VCF",370,45),c=p.workbench.add("LFO",40,400),o=p.workbench.add("OUT",710,45);
    p.workbench.connect({a,4,b,0});p.workbench.connect({b,0,o,0});p.workbench.connect({c,0,b,1});
    e.reset(p.createEditor());snapshot(*e,"MOOGER-rack-workbench-front.png");p.workbench.setRear(true);e.reset(p.createEditor());snapshot(*e,"MOOGER-rack-workbench-back.png");
    juce::MemoryBlock memory;p.getStateInformation(memory);p.workbench.clear();p.setStateInformation(memory.getData(),int(memory.getSize()));check(p.isWorkbench()&&p.workbench.state().wires.size()==3,"plugin state reload");
    p.newFreeRack(1);check(!p.isWorkbench(),"V0.6 compatibility switch");p.setStateInformation(memory.getData(),int(memory.getSize()));check(p.isWorkbench(),"restore workbench from legacy");
    std::cout<<"Workbench: 84 DSP factories, blank startup, manual patching, free placement, named replacement, independent controls, undo, XML and plugin roundtrip, front/back GUI OK\n";
}
