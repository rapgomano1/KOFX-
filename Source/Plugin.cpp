#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
using namespace juce; using APVTS=AudioProcessorValueTreeState;
static const char* keys[5]={"on","mix","a","b","mode"};
static String id(int f,int k){return String(kofx::names[f])+"_"+keys[k];}
static APVTS::ParameterLayout layout(){ APVTS::ParameterLayout l;
  auto add=[&](String i,float lo,float hi,float def,float step){l.add(std::make_unique<AudioParameterFloat>(ParameterID{i,1},i,NormalisableRange<float>(lo,hi,step),def));};
  for(int f=0;f<kofx::NFX;f++){add(id(f,0),0,1,0,1);add(id(f,1),0,1,1,0);add(id(f,2),0,1,.5f,0);add(id(f,3),0,1,.3f,0);add(id(f,4),0,2,0,1);}
  for(int i=0;i<10;i++) add("eq"+String(i),-12,12,0,0);
  add("out",-60,6,0,0); add("bypass",0,1,0,1); return l; }
struct Proc:AudioProcessor{
  APVTS state{*this,nullptr,"KOFX",layout()}; kofx::Engine engine; std::atomic<float> scope[256]{}; int sp=0;
  std::atomic<float>* v[kofx::NFX][5]; std::atomic<float>* eq[10];
  Proc():AudioProcessor(BusesProperties().withInput("In",AudioChannelSet::stereo()).withOutput("Out",AudioChannelSet::stereo())){
    for(int f=0;f<kofx::NFX;f++)for(int k=0;k<5;k++)v[f][k]=state.getRawParameterValue(id(f,k));
    for(int i=0;i<10;i++)eq[i]=state.getRawParameterValue("eq"+String(i)); }
  void prepareToPlay(double sr,int) override{engine.prepare(sr);}
  void releaseResources() override{}
  bool isBusesLayoutSupported(const BusesLayout& b) const override{return b.getMainInputChannelSet()==AudioChannelSet::stereo()&&b.getMainOutputChannelSet()==AudioChannelSet::stereo();}
  void processBlock(AudioBuffer<float>& buf,MidiBuffer&) override{ ScopedNoDenormals nd;
    if(*state.getRawParameterValue("bypass")>.5f) return;
    kofx::Params P; for(int f=0;f<kofx::NFX;f++)for(int k=0;k<5;k++)P.p[f][k]=*v[f][k];
    for(int i=0;i<10;i++)P.eq[i]=*eq[i]; P.out=*state.getRawParameterValue("out");
    double bpm=120; if(auto* h=getPlayHead()) if(auto pos=h->getPosition()) if(auto b=pos->getBpm()) bpm=*b;
    engine.process(buf.getWritePointer(0),buf.getWritePointer(1),buf.getNumSamples(),P,bpm);
    for(int i=0;i<buf.getNumSamples();i+=32){scope[sp]=buf.getSample(0,i);sp=(sp+1)%256;} }
  void set(const String& i,float x){auto* p=state.getParameter(i);p->setValueNotifyingHost(p->convertTo0to1(x));}
  void load(int n){auto P=kofx::preset(n); for(int f=0;f<kofx::NFX;f++){ if(!P.p[f][0]){set(id(f,0),0);continue;} for(int k=0;k<5;k++)set(id(f,k),P.p[f][k]);}
    for(int i=0;i<10;i++)set("eq"+String(i),P.eq[i]); set("out",P.out);}
  void getStateInformation(MemoryBlock& d) override{if(auto x=state.copyState().createXml())copyXmlToBinary(*x,d);}
  void setStateInformation(const void* d,int n) override{if(auto x=getXmlFromBinary(d,n))state.replaceState(ValueTree::fromXml(*x));}
  AudioProcessorEditor* createEditor() override; bool hasEditor() const override{return true;}
  const String getName() const override{return "KO FX";}
  bool acceptsMidi() const override{return false;} bool producesMidi() const override{return false;}
  double getTailLengthSeconds() const override{return 4;}
  int getNumPrograms() override{return 1;} int getCurrentProgram() override{return 0;} void setCurrentProgram(int) override{}
  const String getProgramName(int) override{return {};} void changeProgramName(int,const String&) override{}
};
struct Look:LookAndFeel_V4{ Look(){ Colour g(0xff7dff1a);
  setColour(Slider::rotarySliderFillColourId,g);setColour(Slider::thumbColourId,Colours::silver);setColour(Slider::trackColourId,g);
  setColour(ToggleButton::tickColourId,g);setColour(ComboBox::outlineColourId,g);setColour(ComboBox::backgroundColourId,Colours::black);
  setColour(TextButton::buttonColourId,Colours::black);}};
struct Editor:AudioProcessorEditor,Timer{
  Proc& p; Look look; OwnedArray<Component> all; std::vector<std::unique_ptr<APVTS::SliderAttachment>> sa; std::vector<std::unique_ptr<APVTS::ButtonAttachment>> ba; std::vector<std::unique_ptr<APVTS::ComboBoxAttachment>> ca;
  ComboBox presets; TextButton gen{"GENERATE"},save{"GUARDAR"},open{"ABRIR"}; ToggleButton bypass{"BYPASS"}; std::unique_ptr<FileChooser> fc;
  template<class T> T* make(Rectangle<int> r){auto* c=new T();all.add(c);addAndMakeVisible(c);c->setBounds(r);return c;}
  void knob(const String& i,Rectangle<int> r,const String& tip){auto* s=make<Slider>(r);s->setSliderStyle(Slider::RotaryHorizontalVerticalDrag);s->setTextBoxStyle(Slider::TextBoxBelow,false,60,14);
    sa.push_back(std::make_unique<APVTS::SliderAttachment>(p.state,i,*s));s->setTooltip(tip);s->setTextValueSuffix(" "+tip);}
  Editor(Proc& pr):AudioProcessorEditor(pr),p(pr){ setLookAndFeel(&look);
    for(int f=0;f<kofx::NFX;f++){int x=(f%8)*140+8,y=60+(f/8)*270;
      auto* t=make<ToggleButton>({x,y,132,22});t->setButtonText(kofx::names[f]);ba.push_back(std::make_unique<APVTS::ButtonAttachment>(p.state,id(f,0),*t));
      auto* m=make<ComboBox>({x,y+26,132,22});m->addItemList({"Modo 1","Modo 2","Modo 3"},1);ca.push_back(std::make_unique<APVTS::ComboBoxAttachment>(p.state,id(f,4),*m));
      knob(id(f,2),{x,y+54,66,80},"A");knob(id(f,3),{x+66,y+54,66,80},"B");knob(id(f,1),{x+33,y+140,66,80},"MIX");}
    for(int i=0;i<10;i++)knob("eq"+String(i),{8+i*80,600,76,80},"dB"); knob("out",{1040,600,80,80},"OUT");
    addAndMakeVisible(presets);presets.setBounds(150,14,300,28);
    for(int c=0;c<16;c++){PopupMenu m;for(int i=0;i<kofx::PER_CAT;i++){int n=c*kofx::PER_CAT+i;m.addItem(n+1,kofx::presetName(n));}presets.getRootMenu()->addSubMenu(kofx::cats[c],m);}
    presets.onChange=[this]{if(presets.getSelectedId()>0)p.load(presets.getSelectedId()-1);};
    int x=470; for(Button* b:{(Button*)&gen,(Button*)&save,(Button*)&open,(Button*)&bypass}){addAndMakeVisible(b);b->setBounds(x,14,100,28);x+=108;}
    ba.push_back(std::make_unique<APVTS::ButtonAttachment>(p.state,"bypass",bypass));
    gen.onClick=[this]{presets.setSelectedId(1+Random::getSystemRandom().nextInt(kofx::NPRESETS));};
    save.onClick=[this]{choose(true);}; open.onClick=[this]{choose(false);};
    setSize(1130,690); startTimerHz(30); }
  ~Editor() override{setLookAndFeel(nullptr);}
  void choose(bool saving){fc=std::make_unique<FileChooser>("Preset KO FX",File::getSpecialLocation(File::userDocumentsDirectory),"*.kofx");
    fc->launchAsync(saving?FileBrowserComponent::saveMode|FileBrowserComponent::warnAboutOverwriting:FileBrowserComponent::openMode,[this,saving](const FileChooser& c){auto f=c.getResult();if(f==File())return;
      if(saving){if(auto x=p.state.copyState().createXml())x->writeTo(f.withFileExtension("kofx"));}
      else if(auto x=parseXML(f))if(x->hasTagName("KOFX"))p.state.replaceState(ValueTree::fromXml(*x));});}
  void timerCallback() override{repaint(860,8,260,42);}
  void paint(Graphics& g) override{g.fillAll(Colour(0xff0b0d0b));Colour gr(0xff7dff1a);g.setColour(gr);g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(2),10,2);
    g.setFont(30.f);g.drawText("KO FX",16,10,130,36,Justification::left);
    Path w;for(int i=0;i<256;i++){float y=29-20*p.scope[i].load();if(i==0)w.startNewSubPath(860,y);else w.lineTo(860.f+i,y);}g.strokePath(w,PathStrokeType(1.5f));}
};
AudioProcessorEditor* Proc::createEditor(){return new Editor(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Proc();}
