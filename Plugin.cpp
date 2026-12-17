#include <juce_audio_utils/juce_audio_utils.h>
#include "Spectrum.h"
#include "Meter.h"
#include <mutex>
#include <map>
#include "Overlap.h"
#include "GroupVotes.h"
using namespace juce;
// Preserve legacy indices. Append new roles only.
static const StringArray names{"Unassigned","Drum","Bass","EG","AG","Piano","Synth","Pad","Strings","Lead","Vocal","Long FX","Master","FX Events"};
struct Mix;
static std::mutex guard;
static std::vector<Mix*> buses;
struct GroupSession;
struct GroupEngine final:Timer {
 std::map<std::pair<int,float>,std::shared_ptr<GroupSession>> sessions;
 GroupSession& session(const Mix&);
 void tick(double now);
 void timerCallback() override;
 ~GroupEngine() override{stopTimer();}
};
struct Mix final:AudioProcessor {
 inline static std::atomic<uint64_t> sequence{0};
 SharedResourcePointer<GroupEngine> engine;
 const uint64_t serial=++sequence;
 AudioProcessorValueTreeState state{*this,nullptr,"PilotBus",{
 std::make_unique<AudioParameterChoice>(ParameterID{"bus",1},"BUS",names,0),
 std::make_unique<AudioParameterFloat>(ParameterID{"trim",1},"Trim",NormalisableRange<float>(-12,6,.1f),0),
 std::make_unique<AudioParameterBool>(ParameterID{"compare",1},"Original",false),
 std::make_unique<AudioParameterChoice>(ParameterID{"group",1},"Monitor group",StringArray{"Local","A","B","C","D","E","F","G","H"},0),
 std::make_unique<AudioParameterFloat>(ParameterID{"hz",1},"hz",NormalisableRange<float>(40,16000,1,0.3),1200),
 std::make_unique<AudioParameterFloat>(ParameterID{"eq",1},"eq",NormalisableRange<float>(-9,9,0.1,1),0),
 std::make_unique<AudioParameterFloat>(ParameterID{"dynamic",1},"dynamic",NormalisableRange<float>(0,9,0.1,1),0),
 std::make_unique<AudioParameterFloat>(ParameterID{"comp",1},"comp",NormalisableRange<float>(0,100,1,1),0),
 std::make_unique<AudioParameterFloat>(ParameterID{"drive",1},"drive",NormalisableRange<float>(0,100,1,1),0),
 std::make_unique<AudioParameterFloat>(ParameterID{"width",1},"width",NormalisableRange<float>(0,150,1,1),100),
 std::make_unique<AudioParameterFloat>(ParameterID{"punch",1},"punch",NormalisableRange<float>(-100,100,1,1),0),
 std::make_unique<AudioParameterFloat>(ParameterID{"match",1},"match",NormalisableRange<float>(0,1,1,1),0),
 std::make_unique<AudioParameterFloat>(ParameterID{"key",1},"key",NormalisableRange<float>(0,1,1,1),0),
 std::make_unique<AudioParameterFloat>(ParameterID{"quality",1},"quality",NormalisableRange<float>(0.4,8,0.1,1),1),
 std::make_unique<AudioParameterFloat>(ParameterID{"hz2",1},"hz2",NormalisableRange<float>(40,16000,1,.3f),300),
 std::make_unique<AudioParameterFloat>(ParameterID{"quality2",1},"quality2",NormalisableRange<float>(.4f,8,.1f),1),
 std::make_unique<AudioParameterFloat>(ParameterID{"eq2",1},"eq2",NormalisableRange<float>(-9,9,.1f),0),
 std::make_unique<AudioParameterFloat>(ParameterID{"hz3",1},"hz3",NormalisableRange<float>(40,16000,1,.3f),5000),
 std::make_unique<AudioParameterFloat>(ParameterID{"quality3",1},"quality3",NormalisableRange<float>(.4f,8,.1f),1),
 std::make_unique<AudioParameterFloat>(ParameterID{"eq3",1},"eq3",NormalisableRange<float>(-9,9,.1f),0),
 std::make_unique<AudioParameterFloat>(ParameterID{"autoHz",1},"Group frequency",NormalisableRange<float>(40,16000,1),1000),
 std::make_unique<AudioParameterFloat>(ParameterID{"autoGain",1},"Group cut",NormalisableRange<float>(-3,0,.1f),0)}};
 std::atomic<float>* role=state.getRawParameterValue("bus");
 std::atomic<float>* trim=state.getRawParameterValue("trim");
 std::atomic<float>* original=state.getRawParameterValue("compare");
 std::atomic<float> rate{48000};
 std::atomic<float>* fx[10]={state.getRawParameterValue("hz"),state.getRawParameterValue("eq"),state.getRawParameterValue("dynamic"),state.getRawParameterValue("comp"),state.getRawParameterValue("drive"),state.getRawParameterValue("width"),state.getRawParameterValue("punch"),state.getRawParameterValue("match"),state.getRawParameterValue("key"),state.getRawParameterValue("quality")};
 std::atomic<float>* extra[6]={state.getRawParameterValue("hz2"),state.getRawParameterValue("quality2"),state.getRawParameterValue("eq2"),state.getRawParameterValue("hz3"),state.getRawParameterValue("quality3"),state.getRawParameterValue("eq3")};
 std::atomic<float>* autoHz=state.getRawParameterValue("autoHz");
 std::atomic<float>* autoGain=state.getRawParameterValue("autoGain");
 std::atomic<int> joined{0};
 bool eligible()const{return role->load()<=10;}
 bool member(int k)const{return k>0&&joined==k&&group->load()==k&&eligible()&&original->load()<.5f&&fx[7]->load()<.5f;}
 Meter meter;
 Spectrum spectrum;
 std::atomic<float>* group=state.getRawParameterValue("group");
 bool includes(const Mix& other)const{
   const int key=int(group->load());
   return this==&other || (key && key==int(other.group->load()) && (other.role->load()>0||other.joined==key));
 }
 static bool editable(int id){return (id>0&&id<11)||id==13;}
 Mix():AudioProcessor(BusesProperties().withInput("In",AudioChannelSet::stereo(),true).withOutput("Out",AudioChannelSet::stereo(),true).withInput("Key",AudioChannelSet::stereo(),false)){
 std::lock_guard<std::mutex> lock(guard);buses.push_back(this);}
 ~Mix()override{std::lock_guard<std::mutex> lock(guard);buses.erase(std::remove(buses.begin(),buses.end(),this),buses.end());}
 bool isBusesLayoutSupported(const BusesLayout& b)const override{return (b.inputBuses.size()<2 || b.inputBuses[1].isDisabled() || b.inputBuses[1]==AudioChannelSet::stereo()) && b.getMainInputChannelSet()==AudioChannelSet::stereo()&&b.getMainOutputChannelSet()==AudioChannelSet::stereo();}
 void prepareToPlay(double sr,int)override{rate=float(sr);meter.prepare(sr);}
 void releaseResources()override{meter.stale.store(true);}
 void processBlock(AudioBuffer<float>& b,MidiBuffer&)override{
 ScopedNoDenormals denorm;
 int id=int(role->load());
 const bool active=editable(id)&&original->load()<.5f;
 const bool key=getChannelCountOfBus(true,1)==2 && b.getNumChannels()>=4;
 Controls c; if(active)c={fx[0]->load(),fx[1]->load(),fx[2]->load(),fx[3]->load(),fx[4]->load(),fx[5]->load(),fx[6]->load(),fx[7]->load(),(key?fx[8]->load():0.f),fx[9]->load()};
 if(active)for(int i=0;i<2;++i)c.extra[i]={extra[i*3]->load(),extra[i*3+1]->load(),extra[i*3+2]->load()};
 if(id<=10&&original->load()<.5f)c.extra[2]={autoHz->load(),4,autoGain->load()};
 meter.process(b.getWritePointer(0),b.getWritePointer(1),b.getNumSamples(),active?trim->load():0.f,c,key?b.getReadPointer(2):nullptr,key?b.getReadPointer(3):nullptr);
 }
 bool hasEditor()const override{return true;}
 AudioProcessorEditor* createEditor()override;
 const String getName()const override{return "MixPilot";}
 bool acceptsMidi()const override{return false;}
 bool producesMidi()const override{return false;}
 bool isMidiEffect()const override{return false;}
 double getTailLengthSeconds()const override{return 0;}
 int getNumPrograms()override{return 1;}
 int getCurrentProgram()override{return 0;}
 void setCurrentProgram(int)override{}
 const String getProgramName(int)override{return "Default";}
 void changeProgramName(int,const String&)override{}
 void getStateInformation(MemoryBlock& b)override{copyXmlToBinary(*state.copyState().createXml(),b);}
 void setStateInformation(const void* b,int size)override{
 if(auto xml=getXmlFromBinary(b,size))if(xml->hasTagName("PilotBus")){
   auto restored=ValueTree::fromXml(*xml);
   if(!restored.getChildWithProperty("id","group").isValid())
     restored.appendChild(ValueTree("PARAM",{{"id","group"},{"value",0}}),nullptr);
   for(auto* p:getParameters()){auto id=static_cast<AudioProcessorParameterWithID*>(p)->paramID; if(!restored.getChildWithProperty("id",id).isValid()) restored.appendChild(ValueTree("PARAM",{{"id",id},{"value",state.getParameter(id)->convertFrom0to1(p->getDefaultValue())}}),nullptr);}
   joined=0;state.replaceState(restored);
 }
 }
};
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Mix();}
#include "GroupPanel.inc"
struct Skin:LookAndFeel_V4{
 void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float p,float a,float b,Slider& s)override{
  float cx=x+w*.5f,cy=y+h*.5f,r=jmin(w,h)*.44f;
  auto arc=[&](float start,float end,Colour c){
   Path path;path.addCentredArc(cx,cy,r,r,0,start,end,true);
   g.setColour(c);g.strokePath(path,PathStrokeType(4,PathStrokeType::curved,PathStrokeType::rounded));
  };
  float angle=a+p*(b-a);
  arc(a,b,Colour(0xff3c4854));
  auto colour=s.findColour(Slider::rotarySliderFillColourId);
  float zero=a+(b-a)*float(s.valueToProportionOfLength(jlimit(s.getMinimum(),s.getMaximum(),0.)));
  arc(jmin(zero,angle),jmax(zero,angle),colour);
  g.setColour(Colour(0xff29333e));g.fillEllipse(cx-r+6,cy-r+6,2*r-12,2*r-12);
  g.setColour(colour);g.drawLine(cx+sin(angle)*7,cy-cos(angle)*7,cx+sin(angle)*(r-9),cy-cos(angle)*(r-9),3);
 }
};
#include "PilotGuide.h"
#include "ComposeView.h"
struct Panel final:AudioProcessorEditor,private Timer{
 Mix& owner;
 Skin skin;
 Colour mint{0xff69e6c1},fog{0xffa4b3c3},blue{0xff81b4ff},gold{0xffffbd81},white{0xfff0f5fa};
 TextButton help{L"圖解教學"};
 PilotGuide guide;
 TextButton compose{L"編曲助手"};
 ComposeView arrangement;
 ComboBox role,group;
 TextButton original{"Original"},freeze{"Freeze"},overlay{"Overlay"},match{"RMS match"},key{"Ext. key"},apply{"Apply"},undo{"Undo"},reset{"Reset FX"};
 ComboBox bandChoice;
 TextButton keep{"Keep"},tryCut{"Try -2 dB"},revert{"Revert"};
 int trial=0;
 float old[3]{},candidate=0,appliedHz=0;
 Slider knobs[9];
 String ids[9]={"trim","hz","quality","eq","dynamic","comp","punch","drive","width"};
 String labels[9]={"Trim","Frequency","Q","Gain","Dynamic","Compress","Attack","Drive","Width"};
 int xs[9]={32,158,256,354,452,578,676,802,900};
 Colour accent(int i){return i==0?mint:i<=4?blue:i<=6?gold:mint;}
 using State=AudioProcessorValueTreeState;
 std::vector<std::unique_ptr<State::SliderAttachment>> sliders;
 std::vector<std::unique_ptr<State::ButtonAttachment>> buttons;
 std::unique_ptr<State::ComboBoxAttachment> ra,ga;
 Spectrum frozen;
 float frozenRate=0;
 int cursor=-1;
 float proposal=0,previous=0;
 bool canUndo=false;
 void set(String id,float v){
  auto* p=owner.state.getParameter(id);p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(v));p->endChangeGesture();
 }
 void selectBand(int n){
  for(int i=1;i<=3;++i){
   sliders[i].reset();
   auto id=ids[i]+(n==1?String():String(n));
   auto& s=knobs[i];
   sliders[i]=std::make_unique<State::SliderAttachment>(owner.state,id,s);
   auto* p=owner.state.getParameter(id);
   s.setDoubleClickReturnValue(true,p->convertFrom0to1(p->getDefaultValue()));
  }
  repaint();
 }
 void audition(){
  if(trial||!candidate)return;
  for(int n:{2,3}){
   if(owner.extra[(n-2)*3+2]->load()!=0)continue;
   trial=n;appliedHz=candidate;
   for(int i=0;i<3;++i)old[i]=owner.extra[(n-2)*3+i]->load();
   set("hz"+String(n),candidate);set("quality"+String(n),4);set("eq"+String(n),-2);
   bandChoice.setSelectedId(n,sendNotificationSync);
   break;
  }
 }
 TextButton join{"Join"},runGroup{"Auto EQ"},undoGroup{"Undo group"},clearLocal{"Clear auto"};
 TextButton pageButton{"1 / 1"};
 int members=0,visibleRows=0,lastGroup=0;
 String scanStatus;
 GroupSession& session(){return owner.engine->session(owner);}
 static void notifyParam(Mix& b,const String& id,float v){GroupSession::notifyParam(b,id,v);}
 void startGroup(double now,bool cancel=false){
  auto& s=session();
  s.startGroup(owner,now,cancel);
  if(s.scanGroup&&!owner.engine->isTimerRunning())owner.engine->startTimerHz(24);
 }
 void restoreGroup(){
  int k=int(owner.group->load());
  if(k&&owner.joined==k)session().restoreGroup(k);
 }
 Panel(Mix& b):AudioProcessorEditor(b),owner(b){
  setSize(1040,752);
  setLookAndFeel(&skin);
  skin.setColour(ComboBox::backgroundColourId,Colour(0xff24303a));
  skin.setColour(ComboBox::outlineColourId,Colour(0xff354351));
  skin.setColour(TextButton::buttonColourId,Colour(0xff26323e));
  skin.setColour(TextButton::buttonOnColourId,mint);
  skin.setColour(TextButton::textColourOnId,Colour(0xff10241f));
  auto place=[&](Component& c,int x,int y,int w){addAndMakeVisible(c);c.setBounds(x,y,w,30);};
  place(compose,374,86,148);
  compose.setColour(TextButton::buttonColourId,Colour(0xff205348));
  addChildComponent(arrangement);arrangement.setBounds(getLocalBounds());
  compose.onClick=[this]{arrangement.setVisible(true);arrangement.toFront(true);timerCallback();};
  place(help,680,20,96);
  addChildComponent(guide);guide.setBounds(getLocalBounds());
  help.onClick=[this]{guide.open(*this);};
  place(join,566,20,104);
  join.onClick=[this]{
   owner.joined=owner.joined.load()==int(owner.group->load())?0:int(owner.group->load());
   scanStatus.clear();timerCallback();
  };
  place(runGroup,646,704,107);place(undoGroup,762,704,118);place(clearLocal,889,704,120);
  runGroup.setColour(TextButton::buttonColourId,mint);runGroup.setColour(TextButton::textColourOffId,Colour(0xff10241f));
  runGroup.onClick=[this]{startGroup(Time::getMillisecondCounterHiRes(),runGroup.getButtonText()=="Cancel");timerCallback();};
  undoGroup.onClick=[this]{restoreGroup();timerCallback();};
  clearLocal.onClick=[this]{set("autoGain",0);timerCallback();};
  role.addItemList(names,1);group.addItemList(b.state.getParameter("group")->getAllValueStrings(),1);
  place(role,257,20,135);place(group,465,20,90);
  ra=std::make_unique<State::ComboBoxAttachment>(b.state,"bus",role);
  ga=std::make_unique<State::ComboBoxAttachment>(b.state,"group",group);
  place(original,906,20,105);place(match,786,20,110);
  place(freeze,640,86,78);place(overlay,548,86,82);place(key,431,446,90);
  for(auto* t:{&original,&match,&freeze,&overlay,&key})t->setClickingTogglesState(true);
  overlay.setToggleState(true,dontSendNotification);
  overlay.onClick=[this]{if(owner.group->load())session().overlay=overlay.getToggleState();};
  place(pageButton,886,82,62);
  pageButton.onClick=[this]{auto& s=session();s.page=(s.page+1)%jmax(1,(visibleRows+4)/5);repaint();};
  for(auto pair:{std::make_pair("compare",&original),std::make_pair("match",&match),std::make_pair("key",&key)})
   buttons.emplace_back(std::make_unique<State::ButtonAttachment>(b.state,pair.first,*pair.second));
  freeze.onClick=[this]{frozen=owner.spectrum;frozenRate=owner.rate.load();};
  place(apply,778,371,105);place(undo,893,371,95);place(reset,910,606,100);
  apply.setColour(TextButton::buttonColourId,mint);apply.setColour(TextButton::textColourOffId,Colour(0xff10241f));
  apply.onClick=[this]{previous=owner.trim->load();canUndo=true;set("trim",proposal);};
  undo.onClick=[this]{set("trim",previous);canUndo=false;};
  reset.onClick=[this]{set("autoGain",0);trial=0;for(int n:{2,3})for(int i=1;i<=3;++i){auto id=ids[i]+String(n);auto* p=owner.state.getParameter(id);set(id,p->convertFrom0to1(p->getDefaultValue()));}for(int i=1;i<9;++i){auto* p=owner.state.getParameter(ids[i]);set(ids[i],p->convertFrom0to1(p->getDefaultValue()));}set("match",0);set("key",0);};
  for(int i=0;i<9;++i){
   auto& s=knobs[i];addAndMakeVisible(s);s.setBounds(xs[i],501,96,92);
   s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);s.setTextBoxStyle(Slider::TextBoxBelow,false,92,22);
   s.setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);s.setColour(Slider::textBoxTextColourId,accent(i));
   s.setColour(Slider::rotarySliderFillColourId,accent(i));
   sliders.emplace_back(std::make_unique<State::SliderAttachment>(b.state,ids[i],s));
   auto* param=b.state.getParameter(ids[i]);s.setDoubleClickReturnValue(true,param->convertFrom0to1(param->getDefaultValue()));
   s.setTextValueSuffix(i==1?" Hz":i==2?"":i>=5?" %":" dB");
  }
  bandChoice.addItemList({"Band 1","Band 2","Band 3"},1);
  bandChoice.setSelectedId(1,dontSendNotification);
  bandChoice.onChange=[this]{selectBand(bandChoice.getSelectedId());};
  place(bandChoice,279,444,115);
  place(keep,590,606,80);keep.onClick=[this]{trial=0;timerCallback();};
  place(tryCut,678,606,112);place(revert,797,606,96);
  tryCut.onClick=[this]{audition();timerCallback();};
  revert.onClick=[this]{
   if(!trial)return;
   for(int i=0;i<3;++i)set(ids[i+1]+String(trial),old[i]);
   trial=0;
  };
  timerCallback();startTimerHz(24);
 }
 ~Panel()override{stopTimer();setLookAndFeel(nullptr);}
 void mouseMove(const MouseEvent& e)override{cursor=e.y>=132&&e.y<=375?e.x:-1;}
 void mouseExit(const MouseEvent&)override{cursor=-1;}
 std::map<uint64_t,PairHistory> histories;
 SharedPeak shared;
 // Called on the message thread while the bus registry is locked.
 void compareBuses(double now){
  shared={};
  const int key=int(owner.group->load()),id=int(owner.role->load());
  if(!overlay.getToggleState()||freeze.getToggleState()||!key||!Mix::editable(id)){
   histories.clear();return;
  }
  std::map<uint64_t,PairHistory> active;
  for(auto* b:buses){
   int peer=int(b->role->load());
   if(b==&owner||!owner.includes(*b)||!Mix::editable(peer)||owner.rate.load()!=b->rate.load())continue;
   auto node=histories.extract(b->serial);
   if(node)active.insert(std::move(node));
   auto& h=active[b->serial];
   h.update(owner.spectrum,b->spectrum,owner.rate.load(),now,id,peer,key);
   if(h.best.score>shared.score)shared=h.best;
  }
  histories.swap(active);
 }
 void timerCallback()override{
  int k=int(owner.group->load());
  auto& state=session();
  if(k==0 && lastGroup!=0)overlay.setToggleState(true,dontSendNotification);
  lastGroup=k;
  if(k)overlay.setToggleState(state.overlay,dontSendNotification);
  const bool scanGroup=state.scanGroup!=0;
  {
   std::lock_guard<std::mutex> lock(guard);
   auto now=Time::getMillisecondCounterHiRes();
   for(auto* b:buses)if(b==&owner||((overlay.getToggleState()||arrangement.isVisible())&&owner.includes(*b)))b->spectrum.refresh(b->meter,now);
   if(arrangement.isVisible())arrangement.update(owner,now,scanGroup);
   compareBuses(now);
   state.prune(k,owner.rate.load());
   scanStatus=state.scanStatus;
   visibleRows=0;
   for(auto* b:buses)if(owner.includes(*b))++visibleRows;
   state.page=jmin(state.page,jmax(0,(visibleRows-1)/5));
   members=0;
   for(auto* b:buses)if(b->member(int(owner.group->load()))&&b->rate.load()==owner.rate.load())++members;
  }
  pageButton.setVisible(visibleRows>5);
  pageButton.setButtonText(String(state.page+1)+" / "+String((visibleRows+4)/5));
  if(owner.joined!=k||!owner.eligible())owner.joined=0;
  join.setEnabled(k&&owner.eligible()&&!scanGroup);
  join.setButtonText(owner.joined?"Leave":"Join");
  runGroup.setButtonText(scanGroup?"Cancel":"Auto EQ");
  runGroup.setEnabled(owner.member(k)&&(scanGroup||(state.entries.empty()&&members>=2)));
  undoGroup.setEnabled(k&&owner.joined==k&&!scanGroup&&!state.entries.empty());
  clearLocal.setEnabled(!scanGroup&&owner.autoGain->load()!=0);
  bool enabled=Mix::editable(int(owner.role->load()));
  for(auto& s:knobs)s.setEnabled(enabled);
  for(auto* t:{&match,&original,&reset})t->setEnabled(enabled);
  original.setEnabled(enabled||owner.autoGain->load()!=0);
  key.setEnabled(enabled&&owner.getChannelCountOfBus(true,1)==2);
  if(trial){
   auto p=owner.extra+3*(trial-2);
   if(std::abs(p[0]->load()-appliedHz)>.51f||std::abs(p[1]->load()-4)>.01f||std::abs(p[2]->load()+2)>.01f)trial=0;
  }
  auto& spec=freeze.getToggleState()?frozen:owner.spectrum;
  candidate=spec.ready?spec.prominentHz(freeze.getToggleState()?frozenRate:owner.rate.load()):0;
  tryCut.setEnabled(enabled&&!trial&&candidate>0&&!original.getToggleState()&&
    (owner.extra[2]->load()==0||owner.extra[5]->load()==0));
  keep.setEnabled(trial!=0);
  revert.setEnabled(trial!=0);
  float peak=0;
  if(owner.spectrum.ready)for(auto& f:owner.spectrum.history)peak=jmax(peak,std::abs(f.outL),std::abs(f.outR));
  proposal=jmax(-12.f,owner.trim->load()-jmax(0.f,Decibels::gainToDecibels(peak)+1));
  apply.setEnabled(enabled&&!original.getToggleState()&&!match.getToggleState()&&proposal<owner.trim->load()-.05f);
  undo.setEnabled(enabled&&canUndo);repaint();
 }
 float xAt(float hz){return 73+210*std::log10(hz/20);}
 void trace(Graphics& g,const Spectrum& spec,float rate,bool post,Colour c,float w,bool fill=false){
  if(!spec.ready)return;
  const auto& db=post?spec.output:spec.input;
  Path path;float start=0,last=0;
  for(int i=1;i<Meter::N/2;++i){
   float hz=i*rate/Meter::N;if(hz<20)continue;if(hz>20000)break;
   float x=xAt(hz),peak=db[i];
   while(i+1<Meter::N/2 && (i+1)*rate/Meter::N<=20000 && xAt((i+1)*rate/Meter::N)<x+3.5f)
     peak=jmax(peak,db[++i]);
   float y=133-2.5f*jlimit(-96.f,0.f,peak);
   if(!start){path.startNewSubPath(x,y);start=x;}else path.lineTo(x,y);last=x;
  }
  g.setColour(c);g.strokePath(path,PathStrokeType(w,PathStrokeType::curved));
  if(fill&&start){path.lineTo(last,373);path.lineTo(start,373);path.closeSubPath();
   g.setGradientFill(ColourGradient(c.withAlpha(.4f),0,150,c.withAlpha(.015f),0,373,false));g.fillPath(path);}
 }
 void paint(Graphics& g)override;
};
AudioProcessorEditor* Mix::createEditor(){return new Panel(*this);}
void Panel::paint(Graphics& g){
 g.fillAll(Colour(0xff10151c));
 auto text=[&](String s,int x,int y,int w,float size,Colour c,bool bold=false,bool centre=false){
  g.setColour(c);g.setFont(Font(FontOptions(size,bold?Font::bold:Font::plain)));
  g.drawText(s,x,y,w,22,centre?Justification::centred:Justification::centredLeft);
 };
 auto box=[&](float x,float y,float w,float h){g.setColour(Colour(0xff19212b));g.fillRoundedRectangle(x,y,w,h,12);};
 for(int i=0;i<5;++i){float h=std::array<float,5>{10,21,30,17,9}[i];g.setColour(mint);g.fillRoundedRectangle(28+i*6,35-h/2,4,h,2);}
 text("MixPilot",70,23,120,26,white,true);text("BUS",217,24,40,13,fog,true);text("GROUP",407,24,55,13,fog,true);
 text(String(owner.rate.load()/1000,1)+" kHz",70,46,100,11,fog);
 box(24,70,715,350);box(753,70,263,194);box(753,277,263,143);
 text("Spectrum",46,90,130,20,white,true);
 text("INPUT",202,90,80,13,fog,true);text("OUTPUT",284,90,90,13,mint,true);
 for(int db=0;db<=96;db+=12){
  int y=133+int(db*2.5);g.setColour(fog.withAlpha(.12f));g.drawHorizontalLine(y,73,703);
  text(String(-db),39,y-11,32,12,fog,false,true);
 }
 for(int hz:{20,50,100,200,500,1000,2000,5000,10000,20000}){
  int x=int(xAt(float(hz)));g.setColour(fog.withAlpha(.12f));g.drawVerticalLine(x,133,373);
  text(hz<1000?String(hz):String(hz/1000)+"k",x-21,380,42,13,fog,false,true);
 }
 bool hold=freeze.getToggleState();
 const auto& spec=hold?frozen:owner.spectrum;
 float sr=hold?frozenRate:owner.rate.load();
 int bin=roundToInt(20*std::pow(10.,(cursor-73)/210.)*Meter::N/sr);
 bool inspect=cursor>=73&&cursor<=703&&spec.ready&&bin>0&&bin<Meter::N/2;
 int matches=0,row=0;
 text("Bus monitor",770,87,114,17,white,true);text("TRIM",947,87,56,12,fog,true);
 {
 std::lock_guard<std::mutex> lock(guard);
 auto draw=[&](Mix* b){
  int id=int(b->role->load());
  Colour c=std::array<Colour,5>{mint,gold,blue,Colour(0xffbc9efa),Colour(0xffef8caa)}[row%5];
  if(b!=&owner&&!hold&&overlay.getToggleState()){
   trace(g,b->spectrum,b->rate.load(),true,c.withAlpha(.68f),1.3f);
   if(inspect&&b->spectrum.ready&&sr==b->rate.load()&&spec.output[bin]>-72&&b->spectrum.output[bin]>-72&&std::abs(spec.output[bin]-b->spectrum.output[bin])<=6)++matches;
  }
  if(row/5==session().page){
   int y=119+(row%5)*27;
   if(b==&owner){g.setColour(mint.withAlpha(.1f));g.fillRoundedRectangle(767.f,float(y-1),236.f,24.f,5.f);}
   g.setColour(c);g.fillEllipse(778,y+7,8,8);
   text((id?names[id]:String("Bus ")+String((int)b->serial))+(b->autoGain->load()!=0?" *":""),799,y,127,16,c,true);
   text(!id?String("--"):!Mix::editable(id)?String("LOCK"):String(b->original->load()>.5f?0.f:b->trim->load(),1)+" dB",919,y,84,15,white);
  }
  ++row;
 };
 for(auto* b:buses)if(owner.includes(*b))draw(b);
 }
 text("GROUP EQ",40,708,113,14,mint,true);
 String status=scanStatus;
 if(status.isEmpty())status=!owner.eligible()?"Role excluded":!owner.group->load()?"Select A-H per song":!owner.joined?"Join to include this bus":!owner.member(int(owner.group->load()))?"Disable Original / RMS match":"Play a busy section";
 text(String(members)+" joined    /    "+status,155,708,325,15,white);
 if(owner.autoGain->load()!=0)text(String(owner.autoHz->load(),0)+" Hz  "+String(owner.autoGain->load(),1)+" dB",477,708,162,14,mint);
 else if(owner.role->load()==GroupVotes::leadRole)text("Lead protected",477,708,162,14,mint);
 box(24,650,992,39);
 text("SHARED BAND",40,658,132,14,blue,true);
 if(shared.role&&!hold){
  float x=xAt(float(shared.lo)),end=xAt(float(shared.hi));
  g.setColour(blue.withAlpha(.13f));g.fillRect(x,133.f,end-x,240.f);
  g.setColour(blue);g.fillRect(x,133.f,end-x,2.f);
  text(names[shared.role]+"   /   "+String(shared.lo)+" - "+String(shared.hi)+" Hz    /    "+String(shared.seconds,1)+" s",180,658,345,16,white,true);
  text("Local vs peer at shared bin: "+String(shared.delta,1)+" dB    /    Check by ear",530,658,463,15,fog);
 }else{
  text(hold?"Paused while frozen":!overlay.getToggleState()?"Enable Overlay to compare buses":!owner.group->load()?"Choose a shared group for this song":histories.empty()?"Waiting for another instrument bus in this group":"Listening for sustained overlap...",180,658,795,15,fog);
 }
 trace(g,spec,sr,false,fog.withAlpha(.72f),1.4f);trace(g,spec,sr,true,mint,1.8f,true);
 if(!spec.ready)text("Waiting for audio",200,225,380,19,fog,false,true);
 if(inspect){
  g.setColour(white);g.drawVerticalLine(cursor,133,373);
  text(String(bin*sr/Meter::N,1)+" Hz   "+String(spec.output[bin],1)+" dB",360,90,183,14,white);
 }
 text("Peak assistant",777,291,215,18,white,true);
 text(apply.isEnabled()?"Try "+String(proposal,1)+" dB trim":!Mix::editable(int(owner.role->load()))?"Processing locked":!owner.spectrum.ready?"Waiting for audio":match.getToggleState()||original.getToggleState()?"Comparison active":"Keep current trim",777,321,220,17,apply.isEnabled()?gold:mint,true);
 text("Sample peak target   -1 dBFS",777,342,220,14,fog);
 int edges[]={24,150,570,794,1016};
 for(int i=0;i<4;++i)box(edges[i],434,edges[i+1]-edges[i]-(i==3?0:8),166);
 text("BALANCE",42,448,94,14,mint,true);text("CLARITY",172,448,120,14,blue,true);
 text("DYNAMICS",591,448,140,14,gold,true);text("CHARACTER",816,448,150,14,mint,true);
 for(int i=0;i<9;++i)text(i==4?String("Dynamic 1"):labels[i],xs[i],480,96,15,white,false,true);
 text(trial?"Band "+String(trial)+"   /   "+String(appliedHz,0)+" Hz   /   Q 4   /   -2 dB applied. Keep or revert before closing.":candidate&&tryCut.isEnabled()&&!matches?"Local peak "+String(candidate,0)+" Hz   /   Try cuts this peak only at Q 4.":matches?String(matches)+" other buses within 6 dB at cursor":row>5?String(row)+" buses. Use the page button in Bus monitor.":!Mix::editable(int(owner.role->load()))?"Group EQ accepts Unassigned. Select a role for manual FX.":"Double-click a dial to reset.   /   Use different groups for different songs.",30,611,552,15,fog);
}






