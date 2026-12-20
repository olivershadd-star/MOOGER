#include "Workbench.h"
#include "../Vendor/RandomizerX/Source/Core/Modules.h"
#include "../Vendor/RandomizerX/Source/Engines/Engines.h"
#include <array>
#include <numeric>
#include <set>

namespace mooger::desk
{
const std::vector<Definition>& library()
{
    static const auto bank = []
    {
        rr::engines::registerAll();
        std::vector<Definition> v;
        for (const auto& d : rr::catalog())
        {
            Definition e; e.type = d.type; e.category = d.category; e.help = d.help;
            e.inputs = d.ins; e.outputs = d.outs;
            e.origin = "ANKS Labs";
            const std::string surge = " FILTER OSC BITCRUSH SLEWER TREEMONSTER AUTOWAH COMP MORPHEQ TILTEQ STRINGRES RES4 SHORTDELAY MICROGATE WIDENER REVERB1 REVERB2 SDELAY SCHORUS FLANGER FMFILTER FREQSHIFT NOISEAM PHASEMOD SPHASER RINGMOD SHEPARD TREMOLO FM3 SHAPER ";
            if (surge.find (" " + d.type + " ") != std::string::npos) e.origin = "Surge XT";
            if (d.type == "PLAITS") e.origin = "Mutable Instruments";
            if (d.type == "TONE" || d.type == "KIT" || d.type == "MFX" || d.type == "SCATTER") e.origin = "ANKS / RMC7";
            if (d.type == "MS1" || d.type == "FXR") e.origin = "ANKS / MS1";
            const std::string modular = " EXCITER RESONATOR GRANULAR FREEZE SEMI WTABLE COMBULATOR RESO ";
            if (modular.find (" " + d.type + " ") != std::string::npos) e.origin = "ANKS / MODULAR";
            if (d.type == "FRAGMENT") e.origin = "ANKS / FRAGMENT";
            for (const auto& p : d.params)
            {
                Parameter q; q.name = p.name; q.label = p.label ? p.label : p.name; q.unit = p.unit;
                q.minimum = p.min; q.maximum = p.max; q.initial = p.def; q.steps = p.steps;
                q.hidden = p.hidden || (d.type == "OUT" && (q.name == "SENDA" || q.name == "SENDB" || q.name == "DUCK")); q.rebuild = p.rebuild;
                for (auto* c : p.choices) q.choices.emplace_back (c);
                e.parameters.push_back (std::move (q));
            }
            v.push_back (std::move (e));
        }
        return v;
    }();
    return bank;
}
const Definition* definition (const std::string& type)
{ for (const auto& d : library()) if (d.type == type) return &d; return nullptr; }
namespace
{
constexpr int maxNodes = 64, maxWires = 256, maxControls = 64;
float bound (float v, float lo, float hi) { return std::isfinite (v) ? std::clamp (v, lo, hi) : lo; }
Module* find (State& s, int id) { for (auto& m : s.modules) if (m.id == id) return &m; return nullptr; }
const Module* find (const State& s, int id) { for (auto& m : s.modules) if (m.id == id) return &m; return nullptr; }
bool heavy (const std::string& t) { return t == "MS1" || t == "RESO"; }
std::vector<float> pattern (const std::string& t)
{
    if (t == "STEPSEQ") { std::vector<float> d (257, 0); d[0] = 16; for (int i = 0; i < 16; i += 4) { d[1+i*4] = 1; d[2+i*4] = float (i/4*2); } return d; }
    if (t == "TRIGSEQ") { std::vector<float> d (193, 0); d[0] = 16; for (int i = 0; i < 16; i += 4) d[1+i] = 1; return d; }
    if (t == "STEPLFO") { std::vector<float> d (17, 0); d[0] = 16; for (int i=0;i<16;++i) d[1+i]=std::sin (float(i)*rr::kTwoPi/16); return d; }
    if (t == "HARMONY") return { 4, 2, 0, 3, 5, 4 };
    if (t == "RANDOM") { std::vector<float> d(33,0);d[0]=16;for(int i=0;i<16;++i){d[1+2*i]=float(i%5);d[2+2*i]=1;}return d; }
    return {};
}
bool valid (const State& s)
{
    if (s.modules.size()>maxNodes || s.wires.size()>maxWires || s.nextId<=0) return false;
    std::set<int> ids;
    int heavyCount=0;
    for (const auto& m : s.modules)
    {
        const auto* d=definition(m.type);
        if (!d || m.id<=0 || m.id>=s.nextId || !ids.insert(m.id).second || !std::isfinite(m.x) || !std::isfinite(m.y)
            || m.x<0 || m.y<0 || m.x>12000 || m.y>12000 || m.values.size()!=d->parameters.size() || m.values.size()>maxControls || m.data.size()>512) return false;
        if (heavy(m.type) && ++heavyCount>4) return false;
        for(size_t p=0;p<m.values.size();++p) if(!std::isfinite(m.values[p]) || m.values[p]<d->parameters[p].minimum || m.values[p]>d->parameters[p].maximum) return false;
        for(float f:m.data) if(!std::isfinite(f)||std::abs(f)>10000) return false;
    }
    std::set<std::pair<int,int>> occupied;
    for(const auto& w:s.wires)
    {
        const auto* a=find(s,w.source);const auto* b=find(s,w.destination);
        if(!a||!b || w.output<0 || w.input<0 || w.output>=int(definition(a->type)->outputs.size()) || w.input>=int(definition(b->type)->inputs.size()) || !occupied.insert({w.destination,w.input}).second) return false;
    }
    return true;
}
struct Node
{
    int id; std::unique_ptr<rr::Module> dsp;
    std::array<std::atomic<float>,maxControls> controls {};
    float previous[rr::kMaxOut][rr::kBlock] {};
};
struct Graph
{
    std::vector<std::unique_ptr<Node>> nodes;
    struct Edge { int src, output, dst, input; bool feedback; };
    std::vector<Edge> edges;
    std::vector<int> order, outputs;
    explicit Graph(const State& s,double sr)
    {
        for(const auto& m:s.modules)
        {
            auto n=std::make_unique<Node>(); n->id=m.id;
            auto* d=rr::findModule(m.type); n->dsp=d->make(); n->dsp->desc=d; n->dsp->p=m.values; n->dsp->data=m.data;
            for(size_t p=0;p<m.values.size();++p) n->controls[p].store(m.values[p]);
            n->dsp->prepare(sr); if(m.type=="OUT")outputs.push_back(int(nodes.size())); nodes.push_back(std::move(n));
        }
        auto index=[&](int id){for(size_t i=0;i<nodes.size();++i)if(nodes[i]->id==id)return int(i);return -1;};
        std::vector<int> degree(nodes.size(),0);
        for(const auto& w:s.wires) {int a=index(w.source),b=index(w.destination); edges.push_back({a,w.output,b,w.input,false});++degree[size_t(b)];nodes[size_t(b)]->dsp->connected[w.input]=true;}
        std::vector<bool> used(nodes.size(),false);
        for(size_t k=0;k<nodes.size();++k) {int pick=-1;for(size_t i=0;i<nodes.size();++i)if(!used[i]&&degree[i]==0){pick=int(i);break;}if(pick<0)break;used[size_t(pick)]=true;order.push_back(pick);for(auto& e:edges)if(e.src==pick)--degree[size_t(e.dst)];}
        for(size_t i=0;i<nodes.size();++i)if(!used[i])order.push_back(int(i));
        std::vector<int> rank(nodes.size());for(size_t i=0;i<order.size();++i)rank[size_t(order[i])]=int(i);
        for(auto& e:edges)e.feedback=rank[size_t(e.src)]>=rank[size_t(e.dst)];
    }
    void render(rr::Ctx& c,int n,float* left,float* right,int keyboard,float pitch,float gate,bool trig,int impulse)
    {
        for(int ix:order)
        {
            auto& node=*nodes[size_t(ix)];auto& m=*node.dsp;
            for(size_t p=0;p<m.p.size();++p) m.p[p]=node.controls[p].load(std::memory_order_relaxed);
            for(auto& input:m.in)std::fill_n(input,n,0.0f);
            bool injected[rr::kMaxIn] {};
            if(node.id==keyboard || node.id==impulse)
                for(size_t p=0;p<m.desc->ins.size();++p) if(!m.connected[p])
                {
                    const auto& name=m.desc->ins[p];
                    if(name=="PITCH"){std::fill_n(m.in[p],n,pitch);injected[p]=true;}
                    if(name=="GATE"){std::fill_n(m.in[p],n,node.id==impulse?1.0f:gate);injected[p]=true;}
                    if(name=="TRIG"){m.in[p][0]=(trig||node.id==impulse)?1.0f:0.0f;injected[p]=true;}
                    if(injected[p])m.connected[p]=true;
                }
            for(const auto& e:edges)if(e.dst==ix) for(int i=0;i<n;++i)
            {
                const auto& a=*nodes[size_t(e.src)]; const float f=e.feedback?a.previous[e.output][i]:a.dsp->out[e.output][i];
                m.in[e.input][i]=std::isfinite(f)?std::clamp(f,-32.0f,32.0f):0.0f;
            }
            m.process(c,n);
            for(int p=0;p<rr::kMaxIn;++p)if(injected[p])m.connected[p]=false;
            for(auto& out:m.out)for(int i=0;i<n;++i)if(!std::isfinite(out[i]))out[i]=0;else out[i]=std::clamp(out[i],-32.0f,32.0f);
        }
        for(int i=0;i<n;++i){left[i]=right[i]=0;for(int ix:outputs){left[i]+=nodes[size_t(ix)]->dsp->out[0][i];right[i]+=nodes[size_t(ix)]->dsp->out[1][i];}}
        for(auto& node:nodes)for(int p=0;p<rr::kMaxOut;++p){std::copy_n(node->dsp->out[p],n,node->previous[p]);std::fill(node->previous[p]+n,node->previous[p]+rr::kBlock,0);}
    }
};
}
struct Workbench::Impl
{
    mutable juce::CriticalSection lock;
    State model;
    std::vector<State> history;
    double sr=48000, pos=0;
    std::vector<std::unique_ptr<Graph>> owned;
    std::atomic<Graph*> published {nullptr}, reader {nullptr};
    std::array<int,128> held {}; int serial=0, note=60; float velocity=0;
    float gain=0, dcX[2]{}, dcY[2]{};
    void checkpoint(){history.push_back(model);if(history.size()>32)history.erase(history.begin());}
    void build()
    {
        auto g=std::make_unique<Graph>(model,sr);auto* p=g.get();owned.push_back(std::move(g));published.store(p,std::memory_order_seq_cst);
        // Hazard pointer: the audio callback only dereferences a graph after rechecking publication.
        const auto* busy=reader.load(std::memory_order_seq_cst);
        owned.erase(std::remove_if(owned.begin(),owned.end(),[&](const auto& x){return x.get()!=p&&x.get()!=busy;}),owned.end());
    }
};
Workbench::Workbench():impl(std::make_unique<Impl>()){library();impl->build();}
Workbench::~Workbench()=default;
void Workbench::prepare(double sr){const juce::ScopedLock l(impl->lock);impl->sr=std::max(8000.0,sr);impl->pos=0;impl->held.fill(0);impl->velocity=0;impl->gain=0;std::fill_n(impl->dcX,2,0);std::fill_n(impl->dcY,2,0);impl->build();}
State Workbench::state()const{const juce::ScopedLock l(impl->lock);return impl->model;}
void Workbench::checkpoint(){const juce::ScopedLock l(impl->lock);impl->checkpoint();}
int Workbench::add(const std::string& type,float x,float y)
{
    const juce::ScopedLock l(impl->lock);auto* d=definition(type);if(!d||impl->model.modules.size()>=maxNodes)return -1;
    if(heavy(type)){int n=0;for(auto& m:impl->model.modules)n+=heavy(m.type);if(n>=4)return -1;}
    impl->checkpoint();Module m;m.id=impl->model.nextId++;m.type=type;m.x=bound(x,0,12000);m.y=bound(y,0,12000);for(auto& p:d->parameters)m.values.push_back(p.initial);m.data=pattern(type);
    const int id=m.id;impl->model.modules.push_back(std::move(m));impl->build();++revision;return id;
}
int Workbench::duplicate(int id){auto s=state();const auto* m=find(s,id);if(!m)return -1;int n=add(m->type,m->x+40,m->y+40);if(n<0)return n;const juce::ScopedLock l(impl->lock);auto* copy=find(impl->model,n);copy->values=m->values;copy->data=m->data;impl->build();return n;}
void Workbench::remove(int id){const juce::ScopedLock l(impl->lock);if(!find(impl->model,id))return;impl->checkpoint();if(keyboardTarget.load()==id)keyboardTarget=-1;auto& s=impl->model;s.modules.erase(std::remove_if(s.modules.begin(),s.modules.end(),[&](auto& m){return m.id==id;}),s.modules.end());s.wires.erase(std::remove_if(s.wires.begin(),s.wires.end(),[&](auto& w){return w.source==id||w.destination==id;}),s.wires.end());impl->build();++revision;}
bool Workbench::replace(int id,const std::string& type)
{
    const juce::ScopedLock l(impl->lock);auto* m=find(impl->model,id);auto* nd=definition(type);if(!m||!nd)return false;
    if(heavy(type)){int n=0;for(auto& a:impl->model.modules)if(a.id!=id)n+=heavy(a.type);if(n>=4)return false;}
    impl->checkpoint();auto* od=definition(m->type);std::vector<float> v;for(auto& p:nd->parameters){auto it=std::find_if(od->parameters.begin(),od->parameters.end(),[&](auto& q){return q.name==p.name;});v.push_back(it==od->parameters.end()?p.initial:bound(m->values[size_t(it-od->parameters.begin())],p.minimum,p.maximum));}
    auto remap=[](int& p,const auto& a,const auto& b){auto it=std::find(b.begin(),b.end(),a[size_t(p)]);if(it==b.end())return false;p=int(it-b.begin());return true;};
    auto& wires=impl->model.wires;wires.erase(std::remove_if(wires.begin(),wires.end(),[&](auto& w){bool ok=true;if(w.source==id)ok&=remap(w.output,od->outputs,nd->outputs);if(w.destination==id)ok&=remap(w.input,od->inputs,nd->inputs);return !ok;}),wires.end());
    m->type=type;m->values=std::move(v);m->data=pattern(type);impl->build();++revision;return true;
}
void Workbench::move(int id,float x,float y){const juce::ScopedLock l(impl->lock);if(auto* m=find(impl->model,id)){m->x=bound(x,0,12000);m->y=bound(y,0,12000);++revision;}}
bool Workbench::connect(Wire w){const juce::ScopedLock l(impl->lock);auto s=impl->model;s.wires.erase(std::remove_if(s.wires.begin(),s.wires.end(),[&](auto& c){return c.destination==w.destination&&c.input==w.input;}),s.wires.end());s.wires.push_back(w);if(!valid(s))return false;impl->checkpoint();impl->model=std::move(s);impl->build();++revision;return true;}
void Workbench::disconnect(int id,int input){const juce::ScopedLock l(impl->lock);auto& w=impl->model.wires;impl->checkpoint();w.erase(std::remove_if(w.begin(),w.end(),[&](auto& c){return c.destination==id&&c.input==input;}),w.end());impl->build();++revision;}
void Workbench::setValue(int id,int p,float v)
{
    const juce::ScopedLock l(impl->lock);auto* m=find(impl->model,id);if(!m||p<0||p>=int(m->values.size()))return;
    auto& d=definition(m->type)->parameters[size_t(p)];v=bound(v,d.minimum,d.maximum);if(d.steps>0 && d.maximum>d.minimum){float step=(d.maximum-d.minimum)/float(d.steps-1>0?d.steps-1:1);v=d.minimum+std::round((v-d.minimum)/step)*step;}m->values[size_t(p)]=v;
    if(d.rebuild)impl->build();else if(auto* g=impl->published.load())for(auto& n:g->nodes)if(n->id==id)n->controls[size_t(p)].store(v);
}
void Workbench::setData(int id,const std::vector<float>& data){const juce::ScopedLock l(impl->lock);auto s=impl->model;auto* m=find(s,id);if(!m)return;m->data=data;if(!valid(s))return;impl->checkpoint();impl->model=std::move(s);impl->build();++revision;}
void Workbench::clear(){const juce::ScopedLock l(impl->lock);impl->checkpoint();impl->model=State{};playing=false;keyboardTarget=-1;impulse=-1;impl->build();++revision;}
void Workbench::setRear(bool b){const juce::ScopedLock l(impl->lock);impl->model.rear=b;++revision;}
bool Workbench::undo(){const juce::ScopedLock l(impl->lock);if(impl->history.empty())return false;impl->model=std::move(impl->history.back());impl->history.pop_back();impl->build();++revision;return true;}
juce::ValueTree Workbench::save()const
{
    const juce::ScopedLock l(impl->lock);juce::ValueTree root("Workbench");root.setProperty("schema",1,nullptr);root.setProperty("nextId",impl->model.nextId,nullptr);root.setProperty("rear",impl->model.rear,nullptr);root.setProperty("keyboardTarget",keyboardTarget.load(),nullptr);root.setProperty("tempo",tempo.load(),nullptr);root.setProperty("volume",volume.load(),nullptr);
    for(auto& m:impl->model.modules){juce::ValueTree t("Module");t.setProperty("id",m.id,nullptr);t.setProperty("type",juce::String(m.type),nullptr);t.setProperty("x",m.x,nullptr);t.setProperty("y",m.y,nullptr);for(size_t i=0;i<m.values.size();++i)t.setProperty("p"+juce::String(int(i)),m.values[i],nullptr);t.setProperty("dataCount",int(m.data.size()),nullptr);for(size_t i=0;i<m.data.size();++i)t.setProperty("d"+juce::String(int(i)),m.data[i],nullptr);root.appendChild(t,nullptr);}
    for(auto& w:impl->model.wires){juce::ValueTree t("Wire");t.setProperty("source",w.source,nullptr);t.setProperty("output",w.output,nullptr);t.setProperty("destination",w.destination,nullptr);t.setProperty("input",w.input,nullptr);root.appendChild(t,nullptr);}return root;
}
bool Workbench::restore(const juce::ValueTree& root)
{
    if(!root.hasType("Workbench")||int(root.getProperty("schema"))!=1||root.getNumChildren()>maxNodes+maxWires)return false;
    State s;s.nextId=int(root.getProperty("nextId"));s.rear=bool(root.getProperty("rear"));
    for(auto t:root){if(t.hasType("Module")){Module m;m.id=int(t.getProperty("id"));m.type=t.getProperty("type").toString().toStdString();m.x=float(t.getProperty("x"));m.y=float(t.getProperty("y"));const auto* d=definition(m.type);if(!d)return false;for(size_t p=0;p<d->parameters.size();++p){auto k="p"+juce::String(int(p));if(!t.hasProperty(k))return false;m.values.push_back(float(t.getProperty(k)));}int count=int(t.getProperty("dataCount"));if(count<0||count>512)return false;for(int i=0;i<count;++i){auto k="d"+juce::String(i);if(!t.hasProperty(k))return false;m.data.push_back(float(t.getProperty(k)));}s.modules.push_back(std::move(m));}else if(t.hasType("Wire"))s.wires.push_back({int(t.getProperty("source")),int(t.getProperty("output")),int(t.getProperty("destination")),int(t.getProperty("input"))});else return false;}
    const int midiTarget=int(root.getProperty("keyboardTarget",-1));if(!valid(s)||(midiTarget!=-1&&!find(s,midiTarget)))return false;const juce::ScopedLock l(impl->lock);impl->model=std::move(s);tempo=bound(float(root.getProperty("tempo",120)),20,300);volume=bound(float(root.getProperty("volume",0.2f)),0,1);playing=false;keyboardTarget=midiTarget;impulse=-1;impl->history.clear();impl->build();++revision;return true;
}
void Workbench::render(juce::AudioBuffer<float>& audio,const juce::MidiBuffer& midi,juce::AudioPlayHead* head)
{
    Graph* graph;
    do{graph=impl->published.load(std::memory_order_seq_cst);impl->reader.store(graph,std::memory_order_seq_cst);}while(graph!=impl->published.load(std::memory_order_seq_cst));
    audio.clear();if(!graph){impl->reader.store(nullptr);return;}
    rr::Ctx c;c.sr=impl->sr;c.bpm=tempo.load();c.playing=playing.load();c.pos16=impl->pos;c.liberty=0;c.scale=rr::Scale::byIndex(0);
    if(head)if(auto p=head->getPosition()){if(auto b=p->getBpm())c.bpm=std::clamp(*b,20.0,300.0);if(p->getIsPlaying()){c.playing=true;if(auto q=p->getPpqPosition())c.pos16=*q*4;}}
    c.inc16=c.playing?c.bpm/60.0*4.0/impl->sr:0;
    auto event=midi.cbegin();int offset=0;float pk=0;bool trig=false;int tap=impulse.exchange(-1);const int target=keyboardTarget.load();
    while(offset<audio.getNumSamples())
    {
        while(event!=midi.cend()&&(*event).samplePosition<=offset){auto e=*event;if(e.numBytes>=3){int kind=e.data[0]&0xf0,n=e.data[1]&127;if(kind==0x90&&e.data[2]>0){impl->held[size_t(n)]=++impl->serial;impl->note=n;impl->velocity=e.data[2]/127.0f;trig=true;}else if(kind==0x80||(kind==0x90&&e.data[2]==0)){impl->held[size_t(n)]=0;int last=0;for(int i=0;i<128;++i)if(impl->held[size_t(i)]>last){last=impl->held[size_t(i)];impl->note=i;}if(last==0)impl->velocity=0;}else if(kind==0xb0&&(n==120||n==123)){impl->held.fill(0);impl->velocity=0;}}++event;}
        int n=std::min(rr::kBlock,audio.getNumSamples()-offset);if(event!=midi.cend())n=std::min(n,std::max(1,(*event).samplePosition-offset));
        float left[rr::kBlock]{},right[rr::kBlock]{};graph->render(c,n,left,right,target,float(impl->note)/12.0f,impl->velocity>0?1.0f:0.0f,trig,tap);trig=false;tap=-1;
        const float wanted=c.playing?volume.load():0.0f;const float coef=1.0f-std::exp(-1.0f/float(impl->sr*0.005));
        for(int i=0;i<n;++i){impl->gain+=coef*(wanted-impl->gain);float out[2]{left[i],right[i]};for(int ch=0;ch<2;++ch){float x=std::isfinite(out[ch])?out[ch]:0;float y=x-impl->dcX[ch]+0.9987f*impl->dcY[ch];impl->dcX[ch]=x;impl->dcY[ch]=y;out[ch]=std::tanh(y*impl->gain);pk=std::max(pk,std::abs(out[ch]));}if(audio.getNumChannels()==1)audio.setSample(0,offset+i,(out[0]+out[1])*0.5f);else{if(audio.getNumChannels()>0)audio.setSample(0,offset+i,out[0]);if(audio.getNumChannels()>1)audio.setSample(1,offset+i,out[1]);}}
        offset+=n;c.pos16+=n*c.inc16;
    }
    impl->pos=c.playing?c.pos16:0;meter.store(pk);impl->reader.store(nullptr,std::memory_order_seq_cst);
}
}
