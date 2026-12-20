#include "WorkbenchEditor.h"
#include "PluginProcessor.h"
#include "Workbench.h"
#include <functional>
using namespace mooger::desk;
namespace
{
const juce::Colour bg(0xff10151c), panel(0xff1a222e), line(0xff344154), ink(0xffeef0eb), muted(0xffa4b0bf), accent(0xffe6b35a);
juce::String u(const char* s){return juce::String::fromUTF8(s);}
juce::String text(const std::string& s){return juce::String::fromUTF8(s.c_str());}
bool audioPort(const std::string& p){return p=="L"||p=="R"||p=="IN"||p=="OUT"||p=="SAW"||p=="SQR"||p=="TRI"||p=="SIN"||p=="MIX"||p=="WHITE"||p=="PINK"||p=="RED"||p=="AUX";}
juce::Colour portColour(const std::string& p,const std::string& type={}){auto* d=definition(type);if(d&&((d->category=="Modulation"&&type!="VCA")||d->category=="Sequenceurs"))return (p=="TRIG"||p=="GATE")?juce::Colour(0xffe57487):juce::Colour(0xff70cbd0);return audioPort(p)?juce::Colour(0xffe6b35a):(p=="TRIG"||p=="GATE"?juce::Colour(0xffe57487):juce::Colour(0xff70cbd0));}
const Module* module(const State& s,int id){for(auto& m:s.modules)if(m.id==id)return &m;return nullptr;}
int textHeight(const juce::String& s,int width)
{
    juce::AttributedString a;a.setFont(juce::Font(juce::FontOptions(13)));a.append(s);
    juce::TextLayout layout;layout.createLayout(a,float(width));return int(std::ceil(layout.getHeight()))+18;
}
struct Skin : juce::LookAndFeel_V4
{
    Skin(){setColour(juce::TextButton::buttonColourId,panel);setColour(juce::TextButton::buttonOnColourId,juce::Colour(0xff566047));setColour(juce::TextButton::textColourOffId,ink);setColour(juce::Label::textColourId,ink);setColour(juce::ComboBox::backgroundColourId,panel);setColour(juce::ComboBox::textColourId,ink);setColour(juce::ComboBox::outlineColourId,line);setColour(juce::TextEditor::backgroundColourId,panel);setColour(juce::TextEditor::textColourId,ink);setColour(juce::TextEditor::outlineColourId,line);setColour(juce::ListBox::backgroundColourId,bg);setColour(juce::Slider::thumbColourId,accent);setColour(juce::Slider::trackColourId,accent);setColour(juce::Slider::backgroundColourId,line);setColour(juce::Slider::textBoxTextColourId,ink);setColour(juce::Slider::textBoxOutlineColourId,line);}
};
struct Control : juce::Component
{
    juce::Label label;juce::Slider slider;juce::ComboBox choice;int moduleId=0,paramIndex=0;
    void sync(const State& s){if(auto* m=module(s,moduleId)){if(paramIndex<int(m->values.size())&&!slider.isMouseButtonDown()){auto* d=definition(m->type);float v=m->values[size_t(paramIndex)];slider.setValue(v,juce::dontSendNotification);if(choice.getNumItems())choice.setSelectedId(int(std::lround(v-d->parameters[size_t(paramIndex)].minimum))+1,juce::dontSendNotification);}}}
    Control(Workbench& w,int id,int p,const Parameter& d,float v,bool compact=false)
    {
        moduleId=id;paramIndex=p;
        label.setText(text(d.label)+(d.unit.empty()?juce::String():u(" · ")+text(d.unit)),juce::dontSendNotification);label.setFont(compact?11.0f:12.0f);addAndMakeVisible(label);
        if(!d.choices.empty())
        {
            for(size_t i=0;i<d.choices.size();++i)choice.addItem(text(d.choices[i]),int(i)+1);
            choice.setSelectedId(std::clamp(int(std::lround(v-d.minimum))+1,1,int(d.choices.size())),juce::dontSendNotification);
            choice.onChange=[&w,id,p,this,d]{w.checkpoint();w.setValue(id,p,d.minimum+float(choice.getSelectedId()-1));};addAndMakeVisible(choice);
        }
        else
        {
            double interval=d.steps>1?(d.maximum-d.minimum)/double(d.steps-1):0.0;
            slider.setRange(d.minimum,d.maximum,interval);if(d.minimum>0&&d.maximum/d.minimum>=20)slider.setSkewFactorFromMidPoint(std::sqrt(d.minimum*d.maximum));
            slider.setValue(v,juce::dontSendNotification);slider.setSliderStyle(compact?juce::Slider::RotaryHorizontalVerticalDrag:juce::Slider::LinearHorizontal);slider.setTextBoxStyle(juce::Slider::TextBoxRight,false,compact?48:76,22);slider.setNumDecimalPlacesToDisplay(d.steps>1||d.maximum>100?0:3);
            slider.onDragStart=[&w]{w.checkpoint();};slider.onValueChange=[&w,id,p,this]{w.setValue(id,p,float(slider.getValue()));};
            // Rebuilding a preset/engine is deferred until the gesture ends.
            if(d.rebuild){slider.onValueChange=nullptr;slider.onDragEnd=[&w,id,p,this]{w.setValue(id,p,float(slider.getValue()));};}
            addAndMakeVisible(slider);
        }
    }
    void resized()override{label.setBounds(0,0,getWidth(),18);slider.setBounds(0,19,getWidth(),getHeight()-19);choice.setBounds(0,22,getWidth(),28);}
};
}
struct WorkbenchEditor::Impl : juce::Timer, juce::ListBoxModel
{
    struct Canvas;struct Card;
    WorkbenchEditor& editor;ANKSModularProcessor& processor;Workbench& work;
    Skin skin;juce::TooltipWindow tips {&editor,650};
    juce::TextButton add{"POSER"},fresh{"NOUVEAU"},undo{"ANNULER"},save{"ENREGISTRER"},open{"OUVRIR"},flip{"FACE ARRIERE"},play{"ECOUTER"},learn{"APPRENDRE"},minus{u("−")},plus{"+"};
    juce::TextEditor search;juce::ComboBox category;juce::ListBox bank;juce::Viewport viewport,details;
    juce::Label title,bankTitle,status,bpmLabel,volumeLabel,infoTitle,help,guide;
    juce::Slider bpm,volume;
    juce::Component inspector;
    std::unique_ptr<Canvas> canvas;
    std::vector<std::unique_ptr<Control>> controls;
    std::vector<std::unique_ptr<juce::Slider>> steps;
    std::vector<std::unique_ptr<juce::TextButton>> gates;
    std::unique_ptr<juce::FileChooser> chooser;
    std::vector<const Definition*> filtered;
    int selected=-1,seen=-1;float zoom=1;bool lesson=true;
    Impl(WorkbenchEditor& e,ANKSModularProcessor& p);
    ~Impl()override{stopTimer();editor.setLookAndFeel(nullptr);}
    void timerCallback()override;
    void filter();void inspect();void refresh();void select(int);void addType(const std::string&,float,float);void file(bool writing);
    int getNumRows()override{return int(filtered.size());}
    void paintListBoxItem(int i,juce::Graphics& g,int width,int height,bool chosen)override
    {if(i<0||i>=int(filtered.size()))return;if(chosen)g.fillAll(line);auto& d=*filtered[size_t(i)];g.setColour(ink);g.setFont(14);g.drawText(text(d.type),12,2,width-24,20,juce::Justification::centredLeft);g.setColour(muted);g.setFont(10);g.drawText(text(d.origin),12,22,width-24,height-23,juce::Justification::centredLeft);}
    void listBoxItemDoubleClicked(int i,const juce::MouseEvent&)override;
    void selectedRowsChanged(int)override{if(bank.getSelectedRow()>=0&&bank.getSelectedRow()<int(filtered.size())){const auto& d=*filtered[size_t(bank.getSelectedRow())];status.setText(text(d.type)+" : "+text(d.help),juce::dontSendNotification);}}
    juce::var getDragSourceDescription(const juce::SparseSet<int>& rows)override{return rows.size()&&rows[0]<int(filtered.size())?juce::var(text(filtered[size_t(rows[0])]->type)):juce::var();}
};
struct WorkbenchEditor::Impl::Card : juce::Component
{
    Canvas& canvas;Impl& host;Module m;bool rear=false;juce::Point<int> start;
    juce::TextButton remove{u("×")},copy{u("2×")},trigger{"IMPULSION"},midi{"MIDI"};
    std::vector<std::unique_ptr<Control>> knobs;
    Card(Canvas&,Impl&,const Module&,bool);
    juce::Point<float> socket(bool output,int p)const{return {output?float(getWidth()-14):14.0f,75.0f+float(p)*23.0f};}
    void paint(juce::Graphics&)override;void resized()override;
    void mouseDown(const juce::MouseEvent&)override;void mouseDrag(const juce::MouseEvent&)override;void mouseUp(const juce::MouseEvent&)override;
};
struct WorkbenchEditor::Impl::Canvas : juce::Component,juce::DragAndDropTarget
{
    Impl& host;State s;std::vector<std::unique_ptr<Card>> cards;int source=-1,port=-1;juce::Point<float> mouse;
    explicit Canvas(Impl& h):host(h){setComponentID("workbench-canvas");setSize(2200,1600);}
    void sync()
    {
        s=host.work.state();bool same=cards.size()==s.modules.size();
        if(same)for(size_t i=0;i<cards.size();++i)if(cards[i]->m.id!=s.modules[i].id||cards[i]->m.type!=s.modules[i].type||cards[i]->rear!=s.rear)same=false;
        if(!same){cards.clear();for(const auto& m:s.modules){auto c=std::make_unique<Card>(*this,host,m,s.rear);addAndMakeVisible(*c);cards.push_back(std::move(c));}}
        int width=2200,height=1600;for(size_t i=0;i<cards.size();++i){auto& c=*cards[i];c.m=s.modules[i];c.setBounds(int(c.m.x),int(c.m.y),244,286);width=std::max(width,c.getRight()+300);height=std::max(height,c.getBottom()+300);c.repaint();}
        setSize(width,height);if(!module(s,source)){source=-1;port=-1;}repaint();
    }
    bool isInterestedInDragSource(const SourceDetails& d)override{return definition(d.description.toString().toStdString())!=nullptr;}
    void itemDropped(const SourceDetails& d)override{host.addType(d.description.toString().toStdString(),float(d.localPosition.x),float(d.localPosition.y));}
    juce::Point<float> socket(int id,bool out,int p)const{for(auto& c:cards)if(c->m.id==id)return c->getPosition().toFloat()+c->socket(out,p);return {};}
    void paint(juce::Graphics& g)override
    {
        g.fillAll(bg);g.setColour(juce::Colour(0xff27303c));for(int x=20;x<getWidth();x+=24)for(int y=20;y<getHeight();y+=24)g.fillRect(x,y,1,1);
        if(s.modules.empty()){g.setColour(ink);g.setFont(28);g.drawText("Votre laboratoire commence ici.",50,60,650,42,juce::Justification::left);g.setFont(16);g.setColour(muted);g.drawText(u("Glissez un module depuis la bibliothèque."),50,112,650,30,juce::Justification::left);g.drawText(u("APPRENDRE vous accompagne, un branchement à la fois."),50,145,700,30,juce::Justification::left);}
    }
    void paintOverChildren(juce::Graphics& g)override
    {
        if(!s.rear)return;
        auto cable=[&](juce::Point<float> a,juce::Point<float> b,juce::Colour colour){juce::Path p;p.startNewSubPath(a);float dx=std::max(45.0f,std::abs(a.x-b.x)*0.4f);p.cubicTo(a.x+dx,a.y+25,b.x-dx,b.y+25,b.x,b.y);g.setColour(bg.withAlpha(0.9f));g.strokePath(p,juce::PathStrokeType(6));g.setColour(colour);g.strokePath(p,juce::PathStrokeType(2.4f));};
        for(auto& w:s.wires){const auto* m=module(s,w.source);if(m)cable(socket(w.source,true,w.output),socket(w.destination,false,w.input),portColour(definition(m->type)->outputs[size_t(w.output)],m->type));}
        if(source>=0)cable(socket(source,true,port),mouse,accent);
    }
    void wire(int id,bool out,int p,juce::Point<float> at)
    {
        if(out){source=id;port=p;mouse=at;host.status.setText(u("Choisissez une entrée. Échap annule le câble."),juce::dontSendNotification);}
        else if(source>=0){host.work.connect({source,port,id,p});source=port=-1;host.refresh();}
        else{host.work.disconnect(id,p);host.refresh();}repaint();
    }
    void mouseMove(const juce::MouseEvent& e)override{mouse=e.position;repaint();}
    void mouseDown(const juce::MouseEvent&)override{source=port=-1;repaint();}
};
WorkbenchEditor::Impl::Card::Card(Canvas& c,Impl& h,const Module& mod,bool r):canvas(c),host(h),m(mod),rear(r)
{
    setComponentID("workbench-module-"+juce::String(m.id));
    for(auto* b:{&remove,&copy})addAndMakeVisible(b);
    remove.setTooltip(u("Retirer ce module et ses câbles"));copy.setTooltip(u("Dupliquer les réglages, sans les câbles"));
    remove.onClick=[this]{host.work.remove(m.id);};copy.onClick=[this]{host.work.duplicate(m.id);};
    if(!rear)
    {
        addAndMakeVisible(trigger);addAndMakeVisible(midi);trigger.onClick=[this]{host.work.impulse=m.id;host.work.playing=true;};midi.onClick=[this]{host.work.keyboardTarget=m.id;host.select(m.id);};midi.setTooltip(u("Les notes MIDI pilotent les prises PITCH / GATE / TRIG non câblées de ce module"));
        auto* d=definition(m.type);int n=0;for(size_t i=0;i<d->parameters.size()&&n<4;++i)if(!d->parameters[i].hidden){auto k=std::make_unique<Control>(host.work,m.id,int(i),d->parameters[i],m.values[i],true);addAndMakeVisible(*k);knobs.push_back(std::move(k));++n;}
    }
}
void WorkbenchEditor::Impl::Card::resized(){remove.setBounds(getWidth()-30,8,24,24);copy.setBounds(getWidth()-64,8,30,24);for(size_t i=0;i<knobs.size();++i)knobs[i]->setBounds(12+int(i%2)*116,66+int(i/2)*83,108,76);trigger.setBounds(12,getHeight()-38,130,26);midi.setBounds(152,getHeight()-38,80,26);}
void WorkbenchEditor::Impl::Card::paint(juce::Graphics& g)
{
    g.setColour(panel);g.fillRoundedRectangle(getLocalBounds().toFloat(),8);g.setColour(host.selected==m.id?accent:line);g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(1),8,host.selected==m.id?2.0f:1.0f);
    g.setColour(ink);g.setFont(17);g.drawText(text(m.type)+" #"+juce::String(m.id),12,8,getWidth()-85,24,juce::Justification::left);g.setFont(10);g.setColour(muted);g.drawText(text(definition(m.type)->origin),12,35,getWidth()-24,18,juce::Justification::left);
    if(rear){auto* d=definition(m.type);for(int o=0;o<2;++o){const auto& ports=o?d->outputs:d->inputs;for(size_t i=0;i<ports.size();++i){auto p=socket(o!=0,int(i));g.setColour(portColour(ports[i],m.type));g.drawEllipse(p.x-5,p.y-5,10,10,2.4f);g.setFont(10);g.setColour(ink);g.drawText(text(ports[i]),o?getWidth()/2:27,int(p.y)-8,getWidth()/2-28,16,o?juce::Justification::right:juce::Justification::left);}}}
}
void WorkbenchEditor::Impl::Card::mouseDown(const juce::MouseEvent& e)
{
    host.select(m.id);
    if(e.mods.isPopupMenu())
    {
        juce::PopupMenu menu;menu.addItem(1,"Dupliquer");menu.addItem(2,"Retirer");
        int row=host.bank.getSelectedRow();const bool can=row>=0&&row<int(host.filtered.size());
        menu.addItem(3,can?("Remplacer par "+text(host.filtered[size_t(row)]->type)):u("Choisissez un type dans la bibliothèque"),can);
        juce::Component::SafePointer<WorkbenchEditor> safe(&host.editor);int id=m.id;
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),[safe,id](int result){if(!safe||!safe->impl)return;auto& h=*safe->impl;if(result==1)h.work.duplicate(id);if(result==2)h.work.remove(id);if(result==3){int r=h.bank.getSelectedRow();if(r>=0&&r<int(h.filtered.size()))h.work.replace(id,h.filtered[size_t(r)]->type);}h.refresh();});return;
    }
    start=getPosition();if(e.y<56){host.work.checkpoint();return;}
    if(rear){auto* d=definition(m.type);for(int o=0;o<2;++o){auto& p=o?d->outputs:d->inputs;for(size_t i=0;i<p.size();++i)if(socket(o!=0,int(i)).getDistanceFrom(e.position)<12){canvas.wire(m.id,o!=0,int(i),getPosition().toFloat()+e.position);return;}}}
}
void WorkbenchEditor::Impl::Card::mouseDrag(const juce::MouseEvent& e)
{
    if(e.getMouseDownY()<56){auto point=start+e.getOffsetFromDragStart();setTopLeftPosition(std::max(0,point.x),std::max(0,point.y));canvas.repaint();}
    else if(rear){canvas.mouse=getPosition().toFloat()+e.position;canvas.repaint();}
}
void WorkbenchEditor::Impl::Card::mouseUp(const juce::MouseEvent& e)
{
    if(e.getMouseDownY()<56){host.work.move(m.id,float(getX()),float(getY()));return;}
    if(!rear||canvas.source<0||!e.mouseWasDraggedSinceMouseDown())return;
    auto point=getPosition().toFloat()+e.position;
    for(auto& card:canvas.cards){auto* d=definition(card->m.type);for(size_t i=0;i<d->inputs.size();++i)if(canvas.socket(card->m.id,false,int(i)).getDistanceFrom(point)<14){canvas.wire(card->m.id,false,int(i),point);return;}}
}
WorkbenchEditor::Impl::Impl(WorkbenchEditor& e,ANKSModularProcessor& p):editor(e),processor(p),work(p.workbench)
{
    editor.setLookAndFeel(&skin);canvas=std::make_unique<Canvas>(*this);
    for(auto* c:std::vector<juce::Component*>{&add,&fresh,&undo,&save,&open,&flip,&play,&learn,&minus,&plus,&search,&category,&bank,&viewport,&details,&title,&bankTitle,&status,&bpmLabel,&volumeLabel,&bpm,&volume})editor.addAndMakeVisible(c);
    details.setViewedComponent(&inspector,false);inspector.addAndMakeVisible(infoTitle);inspector.addAndMakeVisible(help);inspector.addAndMakeVisible(guide);details.setScrollBarsShown(true,false);
    viewport.setViewedComponent(canvas.get(),false);viewport.setScrollBarsShown(true,true);
    title.setText("MOOGER  /  ATELIER MODULAIRE",juce::dontSendNotification);title.setFont(20);title.setColour(juce::Label::textColourId,accent);
    bankTitle.setText(juce::String(int(library().size()))+u(" MODULES · BIBLIOTHÈQUE"),juce::dontSendNotification);bankTitle.setFont(12);
    category.addItem("Toutes les fonctions",1);int i=2;for(auto* name:{"Sequenceurs","Sources","Batteries","Filtres","Modulation","Effets","Sortie"})category.addItem(name,i++);category.setSelectedId(1);category.onChange=[this]{filter();};
    search.setTextToShowWhenEmpty(u("Rechercher un module…"),muted);search.onTextChange=[this]{filter();};bank.setModel(this);bank.setRowHeight(44);bank.setMultipleSelectionEnabled(false);bank.setComponentID("workbench-library");filter();
    add.onClick=[this]{int row=bank.getSelectedRow();if(row>=0&&row<int(filtered.size())){auto pos=viewport.getViewPosition();addType(filtered[size_t(row)]->type,float(pos.x)/zoom+50,float(pos.y)/zoom+60);}};
    fresh.onClick=[this]{work.clear();selected=-1;refresh();};undo.onClick=[this]{work.undo();refresh();};save.onClick=[this]{file(true);};open.onClick=[this]{file(false);};
    flip.onClick=[this]{work.setRear(!work.state().rear);refresh();};play.onClick=[this]{work.playing=!work.playing.load();};learn.onClick=[this]{lesson=!lesson;inspect();};
    auto zoomTo=[this](float z){zoom=std::clamp(z,0.5f,1.5f);canvas->setTransform(juce::AffineTransform::scale(zoom));viewport.resized();};minus.onClick=[this,zoomTo]{zoomTo(zoom-0.1f);};plus.onClick=[this,zoomTo]{zoomTo(zoom+0.1f);};
    bpmLabel.setText("TEMPO",juce::dontSendNotification);volumeLabel.setText("SORTIE",juce::dontSendNotification);bpm.setRange(20,300,1);bpm.setValue(work.tempo.load());bpm.setSliderStyle(juce::Slider::LinearHorizontal);bpm.setTextBoxStyle(juce::Slider::TextBoxRight,false,45,22);bpm.onValueChange=[this]{work.tempo=float(bpm.getValue());};
    volume.setRange(0,1,0.001);volume.setValue(work.volume.load());volume.setSliderStyle(juce::Slider::LinearHorizontal);volume.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);volume.onValueChange=[this]{work.volume=float(volume.getValue());};
    status.setFont(12);status.setColour(juce::Label::textColourId,muted);status.setText(u("Déposez un module. Rien ne se câble sans votre geste."),juce::dontSendNotification);infoTitle.setFont(17);guide.setFont(13);guide.setJustificationType(juce::Justification::topLeft);guide.setColour(juce::Label::textColourId,muted);help.setFont(13);help.setJustificationType(juce::Justification::topLeft);help.setColour(juce::Label::textColourId,muted);
    refresh();startTimerHz(12);
}
void WorkbenchEditor::Impl::filter(){filtered.clear();auto needle=search.getText();for(auto& d:library())if((category.getSelectedId()==1||text(d.category)==category.getText())&&(needle.isEmpty()||(text(d.type)+" "+text(d.help)+" "+text(d.origin)).containsIgnoreCase(needle)))filtered.push_back(&d);bank.updateContent();bank.repaint();}
void WorkbenchEditor::Impl::listBoxItemDoubleClicked(int i,const juce::MouseEvent&){if(i>=0&&i<int(filtered.size())){auto p=viewport.getViewPosition();addType(filtered[size_t(i)]->type,float(p.x)/zoom+50,float(p.y)/zoom+60);}}
void WorkbenchEditor::Impl::addType(const std::string& type,float x,float y){selected=work.add(type,x,y);if(selected<0)status.setText(u("Capacité atteinte : 64 modules, dont 4 moteurs complets MS1/RESO au maximum."),juce::dontSendNotification);else status.setText(text(type)+u(" prêt. Sélectionnez-le pour lire son rôle et régler ses paramètres."),juce::dontSendNotification);refresh();}
void WorkbenchEditor::Impl::select(int id){if(selected!=id){selected=id;inspect();canvas->repaint();}}
void WorkbenchEditor::Impl::refresh(){seen=work.revision.load();canvas->sync();if(!module(canvas->s,selected))selected=-1;flip.setButtonText(canvas->s.rear?"FACE AVANT":"FACE ARRIERE");inspect();}
void WorkbenchEditor::Impl::timerCallback(){if(seen!=work.revision.load())refresh();auto model=work.state();for(auto& c:controls)c->sync(model);for(auto& card:canvas->cards)for(auto& c:card->knobs)c->sync(model);play.setButtonText(work.playing.load()?u("ARRÊTER"):"ECOUTER");play.setToggleState(work.playing.load(),juce::dontSendNotification);editor.repaint(0,editor.getHeight()-35,editor.getWidth(),35);}
void WorkbenchEditor::Impl::inspect()
{
    controls.clear();steps.clear();gates.clear();auto s=work.state();auto* m=module(s,selected);int width=std::max(230,details.getWidth()-18);infoTitle.setBounds(12,12,width-24,28);int y=50;
    juce::String message;
    if(m){auto* d=definition(m->type);infoTitle.setText(text(d->type)+"  #"+juce::String(m->id),juce::dontSendNotification);message=text(d->help)+"\n\nOrigine : "+text(d->origin)+"\n\n";
        if(s.rear){message+=u("ENTRÉES\n");for(auto& p:d->inputs)message+=u("• ")+text(p)+"\n";message+="\nSORTIES\n";for(auto& p:d->outputs)message+=u("• ")+text(p)+"\n";message+=u("\nCliquez une sortie puis une entrée, ou tirez un câble. Cliquez une entrée seule pour la débrancher. Orange : audio ; rose : gate/déclenchement ; bleu : hauteur/modulation.\n\nPITCH : une unité représente une octave. Les branchements expérimentaux sont autorisés.");}
        else message+=u("Réglez les commandes ci-dessous. Retournez le plan pour câbler. MIDI affecte le clavier à ce module ; IMPULSION déclenche ses prises non câblées.");
    }else{infoTitle.setText("CONSTRUIRE UN SON",juce::dontSendNotification);message=u("Un module est une fonction. Un oscillateur crée une vibration, un filtre change son timbre et un VCA règle son amplitude. Les câbles définissent le trajet.\n\nLe plan est vide au départ. Glissez les modules, puis déplacez-les par leur titre. Aucun générateur ne choisit votre instrument à votre place.");}
    const auto explanation=message;
    message.clear();
    if(lesson)
    {
        auto typeId=[&](const char* t){for(auto& a:s.modules)if(a.type==t)return a.id;return -1;};
        auto linked=[&](const char* a,int o,const char* b,int in){for(auto& w:s.wires){auto* x=module(s,w.source);auto* z=module(s,w.destination);if(x&&z&&x->type==a&&z->type==b&&w.output==o&&w.input==in)return true;}return false;};
        auto step=[&](bool done,const juce::String& t){return juce::String(done?u("✓ "):u("○ "))+t+"\n\n";};
        message+=u("\n\nPARCOURS 1 · PREMIÈRE VIBRATION\n\n");
        message+=step(typeId("VCO")>0,"1. Posez un VCO : il produit une onde continue.");
        message+=step(typeId("OUT")>0,"2. Posez OUT : c'est votre sortie vers le son du logiciel.");
        message+=step(linked("VCO",4,"OUT",0),u("3. Face arrière : VCO MIX → OUT IN. Cliquez ECOUTER."));
        message+=u("PARCOURS 2 · SCULPTER\n\n");
        message+=step(linked("VCO",4,"VCF",0)&&linked("VCF",0,"OUT",0),u("4. Ajoutez VCF entre les deux : VCO MIX → VCF IN, puis VCF OUT → OUT IN. Le filtre retire des fréquences."));
        message+=step(linked("LFO",0,"VCF",1),u("5. Posez LFO : LFO OUT → VCF CV. Le timbre bouge tout seul ; CVAMT règle la profondeur."));
        message+=u("ENSUITE · UNE NOTE AU LIEU D'UN DRONE\n\nSTEPSEQ GATE → ADSR GATE ; ADSR ENV → VCA CV ; VCF OUT → VCA IN ; VCA OUT → OUT IN ; STEPSEQ PITCH → VCO PITCH.\n\nLa hauteur, le déclenchement et l'audio ont chacun leur câble.\n\nEXPLORER LA FM\n\nFMVOICE est une voix FM complète. Pour construire une FM avec deux VCO : la sortie SIN du premier va dans FM du second ; montez FMAMT sur le second, puis envoyez son MIX vers OUT.\n\nEFFETS\n\nInsérez DELAY, REVERB ou un effet Surge entre votre voix et OUT. Une prise L seule est généralement traitée comme une entrée mono ; raccordez R pour conserver la stéréo.");
    }
    const auto lessonText=message;
    int helpHeight=std::max(180,textHeight(explanation,width-30));help.setText(explanation,juce::dontSendNotification);help.setBounds(12,y,width-24,helpHeight);y+=helpHeight+16;
    if(m&&!s.rear)
    {
        auto* d=definition(m->type);for(size_t p=0;p<d->parameters.size();++p)if(!d->parameters[p].hidden){auto k=std::make_unique<Control>(work,m->id,int(p),d->parameters[p],m->values[p]);inspector.addAndMakeVisible(*k);k->setBounds(12,y,width-24,58);y+=66;controls.push_back(std::move(k));}
        if(m->type=="STEPSEQ"||m->type=="TRIGSEQ"||m->type=="STEPLFO")
        {
            // Editing one step preserves all the other note/condition data.
            for(int i=0;i<16;++i){auto v=std::make_unique<juce::Slider>();v->setName("Pas "+juce::String(i+1));v->setSliderStyle(juce::Slider::LinearHorizontal);v->setTextBoxStyle(juce::Slider::TextBoxRight,false,65,22);int index=m->type=="STEPSEQ"?2+i*4:1+i;
                v->setRange(m->type=="STEPSEQ"?-24.0:(m->type=="STEPLFO"?-1.0:0.0),m->type=="STEPSEQ"?24.0:1.0,m->type=="STEPSEQ"?1.0:0.01);v->setValue(index<int(m->data.size())?m->data[size_t(index)]:0,juce::dontSendNotification);
                auto* raw=v.get();v->onDragEnd=[this,id=m->id,index,raw]{auto s=work.state();if(auto* a=module(s,id)){auto d=a->data;if(index<int(d.size())){d[size_t(index)]=float(raw->getValue());work.setData(id,d);}}};inspector.addAndMakeVisible(*v);v->setBounds(60,y,width-72,30);steps.push_back(std::move(v));
                auto b=std::make_unique<juce::TextButton>(juce::String(i+1));if(m->type=="STEPSEQ"){int gate=1+i*4;b->setToggleState(m->data[size_t(gate)]>0,juce::dontSendNotification);b->onClick=[this,id=m->id,gate]{auto s=work.state();if(auto* a=module(s,id)){auto d=a->data;d[size_t(gate)]=d[size_t(gate)]>0?0:1;work.setData(id,d);}};}else b->setEnabled(false);inspector.addAndMakeVisible(*b);b->setBounds(12,y,43,27);gates.push_back(std::move(b));y+=34;}
        }
    }
    int guideHeight=lesson?textHeight(lessonText,width-30):0;
    guide.setText(lessonText,juce::dontSendNotification);guide.setBounds(12,y,width-24,guideHeight);
    inspector.setSize(width,y+guideHeight+20);
}
void WorkbenchEditor::Impl::file(bool writing)
{
    chooser=std::make_unique<juce::FileChooser>(writing?"Enregistrer l'atelier":"Ouvrir un atelier",juce::File(),"*.mooger");juce::Component::SafePointer<WorkbenchEditor> safe(&editor);
    chooser->launchAsync(writing?(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles|juce::FileBrowserComponent::warnAboutOverwriting):(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles),[safe,writing](const juce::FileChooser& f){if(!safe||!safe->impl)return;auto file=f.getResult();if(file==juce::File())return;auto& h=*safe->impl;if(writing){if(auto xml=h.work.save().createXml())if(!file.withFileExtension("mooger").replaceWithText(xml->toString()))h.status.setText(u("Impossible d'écrire ce fichier."),juce::dontSendNotification);}else{auto xml=file.getSize()<4000000?juce::XmlDocument::parse(file):nullptr;if(!xml||!h.work.restore(juce::ValueTree::fromXml(*xml)))h.status.setText(u("Fichier d'atelier invalide. Le plan actuel est conservé."),juce::dontSendNotification);else{h.bpm.setValue(h.work.tempo.load(),juce::dontSendNotification);h.volume.setValue(h.work.volume.load(),juce::dontSendNotification);h.refresh();}}});
}
WorkbenchEditor::WorkbenchEditor(ANKSModularProcessor& p):AudioProcessorEditor(p),impl(std::make_unique<Impl>(*this,p)){setResizable(true,true);setResizeLimits(1100,720,2400,1600);setSize(1500,940);setWantsKeyboardFocus(true);}
WorkbenchEditor::~WorkbenchEditor()=default;
void WorkbenchEditor::paint(juce::Graphics& g){g.fillAll(bg);g.setColour(panel);g.fillRect(0,0,getWidth(),112);g.fillRect(getWidth()-328,112,328,getHeight()-144);g.setColour(line);g.drawVerticalLine(238,112,float(getHeight()-32));g.setColour(accent);g.fillRect(getWidth()-132,getHeight()-19,int(115*impl->work.meter.load()),5);}
void WorkbenchEditor::resized()
{
    auto& h=*impl;int w=getWidth(),height=getHeight();h.title.setBounds(14,8,430,35);h.fresh.setBounds(14,55,96,32);h.undo.setBounds(118,55,96,32);h.save.setBounds(250,55,132,32);h.open.setBounds(390,55,85,32);h.flip.setBounds(495,55,140,32);h.minus.setBounds(650,55,32,32);h.plus.setBounds(687,55,32,32);h.learn.setBounds(w-312,55,142,32);h.play.setBounds(w-160,55,142,32);h.bpmLabel.setBounds(465,12,65,25);h.bpm.setBounds(520,12,145,25);h.volumeLabel.setBounds(w-310,12,65,25);h.volume.setBounds(w-245,12,225,25);
    h.bankTitle.setBounds(12,124,218,25);h.search.setBounds(12,158,214,30);h.category.setBounds(12,196,214,30);h.bank.setBounds(12,238,214,height-326);h.add.setBounds(12,height-78,214,32);h.viewport.setBounds(242,116,w-578,height-152);h.details.setBounds(w-324,116,320,height-152);h.status.setBounds(12,height-31,w-170,28);h.inspect();
}
bool WorkbenchEditor::keyPressed(const juce::KeyPress& k){if(k.getModifiers().isCommandDown()&&k.getKeyCode()=='Z'){impl->work.undo();impl->refresh();return true;}if(k==juce::KeyPress::escapeKey){impl->canvas->source=-1;impl->canvas->repaint();return true;}if(k==juce::KeyPress::deleteKey&&impl->selected>0){impl->work.remove(impl->selected);impl->refresh();return true;}return false;}
