#include <juce_audio_utils/juce_audio_utils.h>
#include "Pilot.h"
using namespace juce;
class Mix final : public AudioProcessor {
 Pilot dsp;
 AudioProcessorValueTreeState state{*this,nullptr,"MixPilot",{
 std::make_unique<AudioParameterChoice>(ParameterID{"mode",1},"模式",StringArray{"自動","確認後套用","教學"},2),
 std::make_unique<AudioParameterChoice>(ParameterID{"source",1},"參考軌",StringArray{"純伴奏","導唱或旋律","人聲"},0),
 std::make_unique<AudioParameterBool>(ParameterID{"apply",1},"允許動態處理",false),
 std::make_unique<AudioParameterFloat>(ParameterID{"amount",1},"強度 %",0.f,100.f,50.f)}};
 std::atomic<float> suggestion{0},actual{0};
 struct Editor : AudioProcessorEditor, private Timer {
 Mix& mix;
 GenericAudioProcessorEditor controls;
 Label hint;
 Editor(Mix& p):AudioProcessorEditor(p),mix(p),controls(p){
 addAndMakeVisible(controls);addAndMakeVisible(hint);
 hint.setJustificationType(Justification::centred);
 setSize(510,controls.getHeight()+95);startTimerHz(10);
 }
 void resized() override{
 auto area=getLocalBounds();hint.setBounds(area.removeFromBottom(95));controls.setBounds(area);
 }
 void timerCallback() override{
 float s=mix.suggestion.load();
 hint.setText(String("MixPilot   /   J-Pop     1.5 - 4 kHz\n建議衰減 ")+String(s,2)+" dB     實際衰減 "+String(mix.actual.load(),2)+" dB\n"+
 (s>.05f?"試聽咬字是否更清楚。若吉他失去輪廓，降低強度。":"確認參考軌與側鏈。兩邊中高頻同時活躍才建議衰減。"),dontSendNotification);
 }
 };
public:
 Mix():AudioProcessor(BusesProperties().withInput("Music",AudioChannelSet::stereo(),true)
 .withInput("Vocal",AudioChannelSet::stereo(),false).withOutput("Output",AudioChannelSet::stereo(),true)){}
 bool isBusesLayoutSupported(const BusesLayout& x)const override{
 auto sc=x.getChannelSet(true,1);
 return x.getMainInputChannelSet()==AudioChannelSet::stereo()&&x.getMainOutputChannelSet()==AudioChannelSet::stereo()&&(sc.isDisabled()||sc==AudioChannelSet::mono()||sc==AudioChannelSet::stereo());
 }
 void prepareToPlay(double rate,int)override{dsp.prepare(rate);}
 void releaseResources()override{}
 void processBlock(AudioBuffer<float>& audio,MidiBuffer&)override{
 ScopedNoDenormals guard;
 auto main=getBusBuffer(audio,true,0);
 auto side=getBusBuffer(audio,true,1);
 auto n=side.getNumChannels();
 auto mode=int(state.getRawParameterValue("mode")->load());
 auto source=int(state.getRawParameterValue("source")->load());
 bool ok=state.getRawParameterValue("apply")->load()>.5f;
 auto amount=state.getRawParameterValue("amount")->load()*.01;
 auto l=main.getWritePointer(0),r=main.getWritePointer(1);
 for(int i=0;i<audio.getNumSamples();++i)
 dsp.tick(l[i],r[i],n?side.getSample(0,i):0,n?side.getSample(n-1,i):0,mode,source,ok,amount);
 suggestion.store(float(dsp.suggest));actual.store(float(dsp.cut));
 }
 bool hasEditor()const override{return true;}
 AudioProcessorEditor* createEditor()override{return new Editor(*this);}
 const String getName()const override{return "MixPilot";}
 bool acceptsMidi()const override{return false;}
 bool producesMidi()const override{return false;}
 bool isMidiEffect()const override{return false;}
 double getTailLengthSeconds()const override{return 0;}
 int getNumPrograms()override{return 1;}
 int getCurrentProgram()override{return 0;}
 void setCurrentProgram(int)override{}
 const String getProgramName(int)override{return {};}
 void changeProgramName(int,const String&)override{}
 void getStateInformation(MemoryBlock& b)override{copyXmlToBinary(*state.copyState().createXml(),b);}
 void setStateInformation(const void* b,int size)override{
 if(auto xml=getXmlFromBinary(b,size))if(xml->hasTagName("MixPilot"))state.replaceState(ValueTree::fromXml(*xml));
 }
};
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Mix();}
