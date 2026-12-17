#pragma once
#include "Arrangement.h"

struct ComposeView final : Component {
    Arrangement stats;
    TextButton a{L"量測 A  加入前"}, b{L"量測 B  加入後"}, reset{L"清除"}, close{L"關閉"};
    int key=0,role=-1;
    float rate=0;
    std::map<Arrangement::Id,String> labels;
    String title,message;
    bool available=false;

    ComposeView(){
        for(auto button:{&a,&b,&reset,&close})addAndMakeVisible(button);
        a.setBounds(130,584,166,38);b.setBounds(310,584,166,38);
        reset.setBounds(494,584,98,38);close.setBounds(816,103,94,34);
        a.onClick=[this]{message.clear();stats.begin(false);buttons();};
        b.onClick=[this]{message.clear();stats.begin(true);buttons();};
        reset.onClick=[this]{if(stats.mode==Arrangement::captureB){stats.cancel();buttons();}else clear();};
        close.onClick=[this]{dismiss();};
        setWantsKeyboardFocus(true);
    }
    void clear(){
        stats=Arrangement{};labels.clear();message.clear();available=false;buttons();
    }
    void dismiss(){if(stats.mode!=Arrangement::review)stats.cancel();setVisible(false);}
    bool keyPressed(const KeyPress& k)override{
        if(k!=KeyPress::escapeKey)return false;
        dismiss();return true;
    }
    void buttons(){
        bool busy=stats.mode==Arrangement::captureA||stats.mode==Arrangement::captureB;
        a.setEnabled(available&&!busy);
        b.setEnabled(available&&!busy&&stats.before.frames);
        reset.setButtonText(busy?L"取消量測":L"清除");
        repaint();
    }
    static String nameOf(Mix& m){
        return names[int(m.role->load())]+" #"+String((int)m.serial);
    }
    // Called under the registry lock. No processor pointers survive this call.
    void update(Mix& owner,double now,bool scanning){
        int k=int(owner.group->load()),id=int(owner.role->load());
        float sr=owner.rate.load();
        if(key!=k||rate!=sr||role!=id){
            clear();key=k;rate=sr;role=id;
        }
        title=nameOf(owner);
        if(!owner.member(k)||scanning){
            if(stats.mode!=Arrangement::review)stats.cancel();
            available=false;
            message=scanning?L"請等 Auto EQ 完成後再量測。":L"請先選 A–H 並按 Join，關閉 Original 和 RMS match。";
            buttons();return;
        }
        Arrangement::Sources peers;
        for(auto* m:buses)if(m!=&owner && m->member(k)&&m->rate.load()==sr){
            peers[m->serial]=&m->spectrum;
            labels[m->serial]=nameOf(*m);
        }
        auto result=stats.observe(owner.spectrum,sr,peers,now);
        available=stats.mode==Arrangement::review || (stats.last>=0&&now-stats.last<=180);
        if(result==Arrangement::interrupted)message=L"播放中斷或成員改變，請重新量測。";
        else if(result==Arrangement::quiet)message=L"主聲部發聲太短，請換一段重測。";
        else if(!available && !message.startsWith(String(L"播放中斷")) && !message.startsWith(String(L"主聲部發聲")))message=L"等待播放。請確認所有已加入的 BUS 都有在處理音訊。";
        else if(available && (message.startsWith(String(L"等待"))||message.startsWith(String(L"請先"))||message.startsWith(String(L"請等"))))message.clear();
        buttons();
    }
    void paint(Graphics& g)override{
        const Colour mint(0xff69e6c1),blue(0xff8abfff),white(0xffeef4fa),fog(0xffb6c6d5),gold(0xffffc189);
        auto text=[&](String s,int x,int y,int w,int size,Colour c){
            g.setColour(c);g.setFont(Font(FontOptions("Microsoft JhengHei UI",float(size),Font::plain)));
            g.drawText(s,x,y,w,30,Justification::centredLeft);
        };
        g.fillAll(Colour(0xe6080e16));g.setColour(Colour(0xff17212c));g.fillRoundedRectangle(96,78,848,596,18);
        text(L"編曲助手",130,102,160,26,white);
        text(String(L"關注聲部   /   ")+title,292,105,478,19,mint);
        text(L"先播放同一段主旋律測 A，再加入新樂器重播測 B。其他音量保持不變。",130,147,788,18,white);
        bool review=stats.mode==Arrangement::review;
        bool capturing=stats.mode==Arrangement::captureA||stats.mode==Arrangement::captureB;
        auto& r=review?stats.after:stats.live;
        auto& t=r.total;
        auto& base=stats.before.total;
        bool hasA=stats.before.frames!=0;
        String state=review?L"B 已固定":stats.mode==Arrangement::captureA?L"量測 A":capturing?L"量測 B":L"即時";
        text(state+"   "+String(r.frames)+" / 96",130,191,200,18,mint);
        text(hasA?String(L"A 已記錄   ·   ")+String(int(stats.before.peers.size())+1)+L" 個 BUS":String(L"A 尚未記錄"),335,191,245,17,blue);
        text(String(L"本次  ")+String(int(r.peers.size())+1)+L" 個 BUS   /   主聲部發聲 "+String(t.active)+L" 次",572,191,340,17,fog);
        text(L"同頻比例    Hz",130,235,320,17,fog);
        text(L"藍 A    綠 本次",375,235,160,16,fog);
        const char* range[]={"60–160","160–350","350–800","800–2k","2k–5k","5k–12k"};
        for(int i=0;i<6;++i){
            int y=271+32*i;
            text(String::fromUTF8(range[i]),130,y,100,16,white);
            g.setColour(Colour(0xff303e4b));g.fillRoundedRectangle(225,y+7,224,16,3);
            auto bar=[&](int n,int dy,Colour c){
                if(n){g.setColour(c);g.fillRoundedRectangle(225.f,float(y+dy),2.24f*n,6.f,2.f);}
            };
            if(hasA)bar(base.percent(base.bands[i]),7,blue);
            int pct=t.percent(t.bands[i]);bar(pct,17,mint);
            text(t.active?String(pct)+"%":String("--"),462,y,64,16,white);
        }
        auto metric=[&](String s,int n,int prior,int y){
            text(s,537,y,190,17,fog);
            String val=hasA?String(base.percent(prior))+L"%  →  ":String();
            text(val+(t.active?String(t.percent(n))+"%":String("--")),725,y,185,19,white);
        };
        metric(L"同時發聲",t.together,base.together,235);
        metric(L"有同頻重疊",t.shared,base.shared,274);
        metric(L"同頻對方高 ≥3 dB",t.louder,base.louder,313);
        text(L"與主聲部重疊最多",537,360,360,16,fog);
        auto top=r.top();
        text(t.shared&&top?labels.at(top)+"    "+String(t.percent(r.peers.at(top).shared))+"%":String(L"未測到同頻重疊"),537,393,355,21,mint);
        String hint=message;
        if(hint.isEmpty()){
            if(t.active>0 && t.active<12)hint=L"主聲部樣本還少，請繼續播放。";
            else if(!t.active)hint=L"播放主聲部有旋律的段落，等候頻譜更新。";
            else if(r.peers.empty())hint=L"目前只有本機。可先測 A，再讓同組其他樂器 Join 後測 B。";
            else if(t.louder*4>=t.active)hint=L"先將重疊樂器降低 3 dB 試聽，確認主旋律能否更清楚。";
            else if(t.shared*3>=t.active && t.peak()<3)hint=L"試著縮短低中頻聲部的尾音，再用較薄的音色重播比較。";
            else if(t.shared*3>=t.active)hint=L"試把副旋律移高或移低八度，再聽主旋律是否更容易跟唱。";
            else if(t.together*4>=3*t.active)hint=L"若聽起來忙亂，讓副旋律只在主旋律停頓時回答，再聽一次。";
            else hint=L"試著靜音新聲部。若少了情緒或推進感，可先保留，再比較音量。";
        }
        text(hint,130,475,785,19,gold);
        text(L"百分比以主聲部發聲時為分母。同頻指另一 BUS 在相同頻點達到主聲部電平減 6 dB 的門檻。",130,513,790,16,fog);
        text(L"只分析已加入、同組同取樣率的插件輸出。重疊不代表遮蔽，請用耳朵確認。",130,541,790,16,fog);
        if(review){
            int best=0,diff=0;
            for(int i=0;i<6;++i){
                int d=t.percent(t.bands[i])-base.percent(base.bands[i]);
                if(std::abs(d)>std::abs(diff)){best=i;diff=d;}
            }
            String delta=String::fromUTF8(range[best])+" Hz   "+(diff>0?"+":"")+String(diff)+L" 個百分點";
            text(diff?delta:String(L"各頻段比例無明顯變化"),620,588,298,16,mint);
        }else text(L"僅供觀察  ·  不改聲音  ·  不錄音",632,588,285,16,mint);
    }
};
