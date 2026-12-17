#pragma once
struct PilotGuide final : Component {
 struct Step { const char *title,*a,*b,*c; Rectangle<int> area,focus; };
 const Step steps[7]={
  {"先把樂器分到不同 BUS","在 Studio One 把同類樂器送到同一個立體聲 BUS，先調好音量。",
   "每個要比較的 BUS 最後一格各放一個 MixPilot，至少需要兩個 BUS。",
   "避免把子軌和它的 BUS 同時加入。Master 和殘響回送也請留在組外。",{},{}},
  {"保護主奏","在主奏的視窗打開 BUS 選單，選 Lead。主奏仍會參與比較。",
   "Lead 會阻止新的自動削減。要移除舊削減，請按右下角 Clear auto。",
   "其他樂器可以保留 Unassigned。Vocal 不會自動啟用主奏保護。",{204,10,202,50},{257,20,135,30}},
  {"讓插件彼此看見","同一首歌的 BUS 都選相同的 GROUP，例如 A。不同歌曲請選不同組。",
   "在每個視窗按 Join，看到 Leave 就表示已加入。重開工程後需重新加入。",
   "確認底部 joined 數量。若不足，檢查取樣率，並關閉 Original 和 RMS match。",{399,10,278,50},{465,20,205,30}},
  {"播放一段，再按 Auto EQ","關閉宿主自動化寫入，播放樂器齊全的段落。在任一已加入的視窗按一次。",
   "保持播放約六秒。分析中可按 Cancel 取消，關閉教學不會停止分析。",
   "每個 BUS 最多新增一處 −1.5 dB 削減。No new cuts 表示本輪沒有新增。",{468,694,300,50},{646,704,107,30}},
  {"聽聽主旋律和厚度","看 BUS 清單的星號，找出有自動削減的軌道。Original 只切換本機。",
   "若整組聽起來變薄，按 Undo group 還原本輪未被改動的削減。",
   "Clear auto 只清除本機的自動 EQ。儲存會保留處理，重開後無法整組復原。",{637,694,382,50},{762,704,247,30}},
  {"單獨試聽突出頻率","選擇可手動調整的樂器角色。播放時若偵測到突出峰值，可按 Try -2 dB。",
   "反覆聽同一段，用 Keep 保留或 Revert 還原。關閉插件視窗前先做決定。",
   "這是本機手動試聽，和整組 Auto EQ 分開。沒有候選時不必強行調整。",{580,596,323,50},{590,606,303,30}},
  {"加入副旋律前後，有什麼差別？","先讓主奏和伴奏加入同組，在主奏視窗按「編曲助手」。播放一段並按量測 A。",
   "等 A 記錄完成，再讓副旋律 Join。從同一位置重播並按量測 B，等到 96 次。",
   "藍條是 A，綠條是本次。聽聽主奏有沒有變模糊，再決定要調音量或改寫節奏。",{360,76,178,50},{374,86,148,30}}
 };
 TextButton back{L"上一步"},next{L"下一步"},close{L"關閉"};
 Image screen;
 int index=0;
 PilotGuide(){
  for(auto b:{&back,&next,&close})addAndMakeVisible(b);
  back.setBounds(620,542,104,36);next.setBounds(736,542,112,36);close.setBounds(752,166,96,32);
  back.onClick=[this]{showPage(index-1);};
  next.onClick=[this]{if(index==6)dismiss();else showPage(index+1);};
  close.onClick=[this]{dismiss();};
  setWantsKeyboardFocus(true);
 }
 void dismiss(){setVisible(false);screen={};}
 bool keyPressed(const KeyPress& k) override{
  if(k==KeyPress::escapeKey){dismiss();return true;}return false;
 }
 void showPage(int page){
  index=page;back.setEnabled(page>0);next.setButtonText(page==6?L"完成":L"下一步");repaint();
 }
 void open(Component& panel){
  screen=panel.createComponentSnapshot(panel.getLocalBounds());
  showPage(0);setVisible(true);toFront(true);
 }
 void paint(Graphics& g) override{
  auto& s=steps[index];Colour mint(0xff69e6c1),white(0xffeff5fb),muted(0xffb2c4d4);
  g.fillAll(Colour(0xdf080d13));g.setColour(Colour(0xff17212c));g.fillRoundedRectangle(160,140,720,470,18);
  auto label=[&](String str,int x,int y,int w,float size,Colour col){
   g.setColour(col);g.setFont(Font(FontOptions("Microsoft JhengHei UI",size,Font::plain)));
   g.drawText(str,x,y,w,34,Justification::centredLeft);
  };
  label(L"MixPilot    /    圖解教學     0"+String(index+1)+"   /   07",192,166,500,17,mint);
  label(String::fromUTF8(s.title),192,210,655,28,white);
  g.setColour(Colour(0xff0e151d));g.fillRoundedRectangle(192,261,656,108,10);
  if(index==0){
   for(int i=0;i<2;++i){
    int y=272+44*i;
    label(i?L"主奏樂器":L"鼓組",228,y,100,18,white);
    g.setColour(muted);g.drawArrow(Line<float>(330,y+17,382,y+17),2,9,9);
    label(i?"Lead BUS":"Drum BUS",406,y,120,18,white);
    g.setColour(muted);g.drawArrow(Line<float>(525,y+17,580,y+17),2,9,9);
    g.setColour(Colour(0xff22443f));g.fillRoundedRectangle(600,y,204,34,6);
    label("MixPilot   /   Group A",620,y,180,17,mint);
   }
  }else{
   float scale=jmin(2.f,630.f/s.area.getWidth()),x=520-scale*s.area.getWidth()/2,y=315-scale*25;
   g.drawImage(screen.getClippedImage(s.area),Rectangle<float>(x,y,s.area.getWidth()*scale,50*scale));
   g.setColour(mint);g.drawRoundedRectangle(s.focus.translated(-s.area.getX(),-s.area.getY()).toFloat()*scale
     +Point<float>(x,y),7,2);
  }
  int row=386;
  for(auto str:{s.a,s.b,s.c}){label(String::fromUTF8(str),192,row,656,17,white);row+=41;}
  for(int i=0;i<7;i++){g.setColour(index==i?mint:Colour(0xff405262));g.fillRoundedRectangle(192+i*34,557,26,5,2);}
 }
};
