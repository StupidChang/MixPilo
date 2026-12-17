// One live session per group and sample rate. No editor or processor pointers retained.
struct GroupSession {
 bool overlay=true;
 int page=0;
 struct Entry {
  uint64_t serial;
  int role;
  float rate,oldHz,oldGain;
  GroupVotes votes;
  int applied=0;
 };
 std::vector<Entry> entries;
 int scanGroup=0;
 double started=0;
 String scanStatus;
 static void notifyParam(Mix& b,const String& id,float v){
  auto* p=b.state.getParameter(id);
  p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(v));p->endChangeGesture();
 }
 void startGroup(Mix& owner,double now,bool cancel){
  std::lock_guard<std::mutex> lock(guard);
  if(!owner.member(int(owner.group->load())))return;
  if(scanGroup){if(!cancel)return;scanGroup=0;entries.clear();scanStatus="Cancelled";return;}
  if(cancel||!entries.empty())return;
  int key=int(owner.group->load());
  if(!owner.member(key))return;
  for(auto* b:buses)if(b->member(key)&&b->rate.load()==owner.rate.load())
    entries.push_back({b->serial,int(b->role->load()),b->rate.load(),b->autoHz->load(),b->autoGain->load()});
  if(entries.size()<2){entries.clear();scanStatus="Join at least two buses";return;}
  started=now;scanGroup=key;scanStatus="Listening...";
 }
 static Mix* findEntry(const Entry& e){
  for(auto* b:buses)if(b->serial==e.serial)return b;
  return nullptr;
 }
 void observeGroup(double now){
  if(!scanGroup)return;
  size_t count=0;
  for(auto* b:buses)if(b->member(scanGroup)&&b->rate.load()==entries.front().rate)++count;
  if(count!=entries.size()){
   scanGroup=0;entries.clear();scanStatus="Members changed. Run again.";return;
  }
  std::vector<const Spectrum*> peers;
  for(auto& e:entries){
   auto* b=findEntry(e);
   if(!b||!b->member(scanGroup)||b->role->load()!=e.role||b->rate.load()!=e.rate||
      b->autoGain->load()!=e.oldGain||b->autoHz->load()!=e.oldHz){
    scanGroup=0;scanStatus="Setup changed. Run again.";entries.clear();return;
   }
   b->spectrum.refresh(b->meter,now);
   peers.push_back(&b->spectrum);
  }
  for(size_t i=0;i<entries.size();++i)
   if(now-peers[i]->dataTime<120)entries[i].votes.observe(*peers[i],entries[i].rate,peers);
  scanStatus="Listening   "+String(jmax(0.,6-(now-started)*.001),1)+" s";
  if(now-started<6000)return;
  int changed=0;
  for(auto& e:entries){
   if(e.oldGain!=0)continue;
   e.applied=e.votes.suggestionForRole(e.role);
   if(!e.applied)continue;
   auto& b=*findEntry(e);
   notifyParam(b,"autoHz",float(e.applied));notifyParam(b,"autoGain",-1.5f);
   ++changed;
  }
  scanGroup=0;
  if(!changed)entries.clear();
  scanStatus=changed?String(changed)+" adjusted at -1.5 dB":"No new cuts";
 }
 void restoreGroup(int key){
  std::lock_guard<std::mutex> lock(guard);
  if(scanGroup)return;
  int restored=0;
  for(auto& e:entries)if(e.applied){
   auto* b=findEntry(e);
   if(!b||b->joined!=key||b->group->load()!=key||b->rate.load()!=e.rate||b->role->load()!=e.role||b->autoGain->load()!=-1.5f||std::abs(b->autoHz->load()-e.applied)>.51f)continue;
   notifyParam(*b,"autoGain",e.oldGain);notifyParam(*b,"autoHz",e.oldHz);++restored;
  }
  entries.clear();scanStatus=String(restored)+" restored";
 }

 void prune(int key,float rate){
  if(scanGroup)return;
  if(!entries.empty()){
   for(const auto& e:entries)if(e.applied){
    auto* b=findEntry(e);
    if(b&&b->joined==key&&b->group->load()==key&&b->rate.load()==rate&&
       b->role->load()==e.role&&b->autoGain->load()==-1.5f&&std::abs(b->autoHz->load()-e.applied)<.51f)return;
   }
   entries.clear();scanStatus.clear();
  }
 }
};

GroupSession& GroupEngine::session(const Mix& m){
 auto& p=sessions[{int(m.group->load()),m.rate.load()}];
 if(!p)p=std::make_shared<GroupSession>();
 return *p;
}
void GroupEngine::tick(double now){
 std::lock_guard<std::mutex> lock(guard);
 bool busy=false;
 for(auto& item:sessions){
  auto& s=*item.second;
  if(s.scanGroup)s.observeGroup(now);
  busy|=s.scanGroup!=0;
 }
 if(!busy)stopTimer();
}
void GroupEngine::timerCallback(){tick(Time::getMillisecondCounterHiRes());}
