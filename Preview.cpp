#include "Plugin.cpp"
int windowless(){
 auto a=std::make_unique<Mix>(),b=std::make_unique<Mix>();
 for(auto* m:{a.get(),b.get()}){
  m->prepareToPlay(48000,512);Panel::notifyParam(*m,"group",3);m->joined=3;
 }
 {
  Panel window(*a);
  window.runGroup.onClick();
  if(!window.session().scanGroup)return 21;
 }
 AudioBuffer<float> block(2,512);MidiBuffer midi;
 auto begin=Time::getMillisecondCounterHiRes();
 for(int t=0;t<600;++t){
  for(auto* m:{a.get(),b.get()}){
   for(int i=0;i<512;++i){
    float v=(m==a.get()?.25f:.17f)*std::sin(2*3.141592653589793*i/64);
    for(int c=0;c<2;++c)block.setSample(c,i,v);
   }
   m->processBlock(block,midi);
  }
  Timer::callPendingTimersSynchronously();
  Thread::sleep(jmax(1,int(begin+(t+1)*512./48-Time::getMillisecondCounterHiRes())));
 }
 Panel reopened(*b);
 if(!reopened.undoGroup.isEnabled()||a->autoGain->load()!=-1.5f)return 22;
 reopened.undoGroup.onClick();
 if(a->autoGain->load()!=0)return 23;
 puts("Six-second JUCE timer with all editors closed and undo on another bus passed");
 return 0;
}
int checkRecall(){
 auto b=std::make_unique<Mix>();
 auto set=[&](String id,float x){Panel::notifyParam(*b,id,x);};
 set("bus",5);set("trim",-4);set("eq2",2);set("autoGain",-1.5f);set("autoHz",750);
 auto old=b->state.copyState();
 for(int i=old.getNumChildren()-1;i>=0;--i){
  String id=old.getChild(i)["id"].toString();
  if(id!="bus"&&id!="trim"&&id!="compare")old.removeChild(i,nullptr);
 }
 MemoryBlock blob;
 AudioProcessor::copyXmlToBinary(*old.createXml(),blob);
 b->setStateInformation(blob.getData(),int(blob.getSize()));
 if(b->role->load()!=5||b->trim->load()!=-4||b->group->load()!=0||
    b->autoGain->load()!=0||b->extra[2]->load()!=0)return 31;
 set("autoGain",-1.5f);set("autoHz",750);
 auto future=b->state.copyState();
 future.appendChild(ValueTree("Analysis",{{"schema",77},{"model","missing"}}),nullptr);
 blob.reset();AudioProcessor::copyXmlToBinary(*future.createXml(),blob);
 auto other=std::make_unique<Mix>();
 other->setStateInformation(blob.getData(),int(blob.getSize()));
 if(other->autoGain->load()!=-1.5f||other->autoHz->load()!=750)return 32;
 AudioBuffer<float> a(2,512),c(2,512);MidiBuffer midi;
 b->prepareToPlay(48000,512);other->prepareToPlay(48000,512);
 for(int ch=0;ch<2;++ch)for(int i=0;i<512;++i)a.setSample(ch,i,float(.3*std::sin(i*.1)));
 c.makeCopyOf(a);
 b->processBlock(a,midi);other->processBlock(c,midi);
 for(int ch=0;ch<2;++ch)if(std::memcmp(a.getReadPointer(ch),c.getReadPointer(ch),512*sizeof(float)))return 33;
 puts("Legacy state and unknown optional metadata recall passed");
 return 0;
}
int main(){
 ScopedJuceInitialiser_GUI gui;
 if(auto result=checkRecall())return result;
 if(auto result=windowless())return result;
 std::vector<std::unique_ptr<Mix>> band;
 for(int id:{6,5,8,2,10}){
  auto& b=*band.emplace_back(std::make_unique<Mix>());
  b.prepareToPlay(48000,512);
  auto set=[&](String id,float v){auto p=b.state.getParameter(id);p->setValueNotifyingHost(p->convertTo0to1(v));};
  set("bus",float(id));set("group",1);set("trim",id==6?-2.5f:-id*.4f);
  if(id==6){set("hz",820);set("eq",-3);set("dynamic",2);set("comp",24);set("width",112);set("drive",12);}
 }
 for(auto& b:band)b->joined=1;
 Panel panel(*band[0]);
 juce::Random noise(72);
 for(int frame=0;frame<30;++frame){
 for(auto& b:band){
  AudioBuffer<float> audio(2,512);MidiBuffer midi;
  int id=int(b->role->load());double lp=0;
  for(int t=0;t<4;++t){
   for(int i=0;i<512;++i){
    double time=(2048*frame+512*t+i)/48000.;
    lp+=.15*(noise.nextDouble()-.5-lp);
    double sample=lp*.31+((id==5||id==6)?.12*std::sin(6.2831853*670*time):0);
    for(double f:{55.,82.4,123.47,164.81})for(int h=1;h<=26;++h)
     sample+=.062*std::sin(6.2831853*(id*.42*f*h*time+h*.13))/std::pow(h,.85);
    for(int c=0;c<2;++c)audio.setSample(c,i,float(sample));
   }
   b->processBlock(audio,midi);
  }
  b->spectrum.refresh(b->meter,b->spectrum.pollTime+2048./48);
 }
 panel.compareBuses(band[0]->spectrum.pollTime);
 }
 if(panel.shared.role!=5)return 7;
 panel.timerCallback();
 std::vector<Spectrum> savedSpec;
 for(auto& m:band)savedSpec.push_back(m->spectrum);
 panel.compose.onClick();
 auto& view=panel.arrangement;
 if(!view.isVisible())return 51;
 for(auto& m:band){m->spectrum.ready=true;m->spectrum.output.fill(-160);}
 view.clear();
 for(int part=0;part<2;++part){
  if(part)view.b.onClick();else view.a.onClick();
  for(int j=0;j<96;++j){
   double now=1000+(part*96+j)*42.;
   for(auto& m:band)m->spectrum.dataTime=now;
   band[0]->spectrum.output[128]=-20;
   band[1]->spectrum.output[128]=j<(part?72:12)?-17:-160;
   view.update(*band[0],now,false);
  }
 }
 if(view.stats.before.total.shared!=12||view.stats.after.total.shared!=72)return 52;
 {
  FileOutputStream png(File::getCurrentWorkingDirectory().getChildFile("build/compose.png"));
  png.setPosition(0);png.truncate();
  if(!PNGImageFormat().writeImageToStream(panel.createComponentSnapshot(panel.getLocalBounds()),png))return 53;
 }
 view.close.onClick();
 if(view.isVisible())return 54;
 for(size_t j=0;j<band.size();++j)band[j]->spectrum=savedSpec[j];
 panel.timerCallback();
 auto image=panel.createComponentSnapshot(panel.getLocalBounds());
 FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("build/MixPilot-rc5.png"));
 out.setPosition(0);out.truncate();
 if(!PNGImageFormat().writeImageToStream(image,out))return 1;
 auto& b=*band[0];
 panel.help.onClick();
 for(int i=0;i<7;++i){
  if(!panel.guide.isVisible()||panel.guide.index!=i)return 41;
  auto shot=panel.createComponentSnapshot(panel.getLocalBounds());
  FileOutputStream png(File::getCurrentWorkingDirectory().getChildFile("build/guide-"+String(i)+".png"));
  png.setPosition(0);png.truncate();
  if(!PNGImageFormat().writeImageToStream(shot,png))return 42;
  panel.guide.next.onClick();
 }
 if(panel.guide.isVisible())return 43;
 if(!panel.tryCut.isEnabled())return 2;
 panel.tryCut.onClick();
 if(panel.trial!=2||b.extra[2]->load()!=-2)return 3;
 MemoryBlock saved;b.getStateInformation(saved);
 panel.revert.onClick();
 if(b.extra[2]->load()!=0||b.extra[0]->load()!=300)return 4;
 b.setStateInformation(saved.getData(),int(saved.getSize()));
 if(b.extra[2]->load()!=-2)return 5;
 panel.set("eq3",1);
 panel.audition();
 if(panel.trial||b.extra[5]->load()!=1)return 6;
 panel.freeze.setToggleState(true,dontSendNotification);
 panel.compareBuses(b.spectrum.pollTime);
 if(panel.shared.role||!panel.histories.empty())return 9;
 panel.freeze.setToggleState(false,dontSendNotification);
 panel.set("group",2);
 panel.compareBuses(b.spectrum.pollTime);
 if(panel.shared.role||!panel.histories.empty())return 8;
 const double base=b.spectrum.pollTime+1000;
 panel.set("group",1);panel.set("bus",0);
 for(int i=0;i<5;++i){
  auto& m=*band[i];m.joined=1;
  if(i==2)Panel::notifyParam(m,"bus",12);
  if(i==3)Panel::notifyParam(m,"group",2);
  if(i==4)Panel::notifyParam(m,"bus",13);
  m.prepareToPlay(48000,512);
  m.spectrum.refresh(m.meter,base);
 }
 auto peer=std::make_unique<Panel>(*band[1]);
 if(&peer->session()!=&panel.session()||&panel.session()==&b.engine->session(*band[3]))return 16;
 {
  auto more=std::make_unique<Mix>();
  Panel::notifyParam(*more,"group",1);
  more->joined=1;
  auto last=std::make_unique<Mix>();
  Panel::notifyParam(*last,"group",1);
  last->joined=1;
  peer->timerCallback();
  if(peer->visibleRows!=6)return 25;
  peer->pageButton.onClick();
  panel.timerCallback();
  if(panel.pageButton.getButtonText()!="2 / 2")return 26;
 }
 panel.timerCallback();
 if(panel.session().page!=0)return 27;
 peer->overlay.setToggleState(false,sendNotificationSync);
 panel.timerCallback();
 if(panel.overlay.getToggleState())return 24;
 peer->startGroup(base);
 panel.timerCallback();
 if(panel.runGroup.getButtonText()!="Cancel")return 17;
 panel.startGroup(base,true);
 if(peer->session().scanGroup)return 18;
 peer->startGroup(base);
 peer.reset();
 if(panel.session().entries.size()!=2)return 10;
 AudioBuffer<float> block(2,512);MidiBuffer midi;
 auto feed=[&](int i){
  for(int j=0;j<512;++j){
   float v=(i?.22f:.25f)*std::sin(2*3.141592653589793*j/64);
   for(int c=0;c<2;++c)block.setSample(c,j,v);
  }
  band[i]->processBlock(block,midi);
 };
 for(int frame=1;frame<=141;++frame){
  for(int i=0;i<2;++i)for(int t=0;t<4;++t)feed(i);
  b.engine->tick(base+frame*2048./48);
 }
 printf("status %s hz %f gain %.9f a %f b %f n %zu\n",panel.session().scanStatus.toRawUTF8(),b.autoHz->load(),b.autoGain->load(),b.spectrum.output[128],band[1]->spectrum.output[128],panel.session().entries.size());
 if(panel.session().scanGroup||std::abs(b.autoHz->load()-750)>1||b.autoGain->load()!=-1.5f)return 11;
 for(int i=1;i<5;++i)if(band[i]->autoGain->load()!=0)return 12;
 for(int t=0;t<20;++t)feed(0);
 if(std::abs(block.getSample(0,16)-.25*std::pow(10.,-1.5/20))>.0001)return 13;
 MemoryBlock snapshot;b.getStateInformation(snapshot);
 peer=std::make_unique<Panel>(*band[1]);
 if(!peer->undoGroup.isEnabled())return 19;
 peer->restoreGroup();
 panel.timerCallback();
 if(panel.undoGroup.isEnabled())return 20;
 puts("Shared controller, cancellation, reopen, cross-window undo and group isolation passed");
 if(b.autoGain->load()!=0||b.autoHz->load()!=1000)return 14;
 b.setStateInformation(snapshot.getData(),int(snapshot.getSize()));
 if(b.joined||b.autoGain->load()!=-1.5f)return 15;
 puts("Generic group 750 Hz -1.5 dB audio, exclusions, undo and saved state passed");
 puts("Group separation and sustained overlap passed");
 puts("Editor trial, revert, recall and occupied band checks passed");
 return 0;
}
 








