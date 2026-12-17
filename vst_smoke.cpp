#include <initializer_list>
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include <windows.h>
#include <cstdio>
#include <cstring>
using namespace Steinberg;
using namespace Steinberg::Vst;
#define CHECK(x) do { if(!(x)){printf("FAIL %s at %d\n",#x,__LINE__);return 1;} }while(0)
int wmain(int argc,wchar_t** argv){
 CHECK(argc==2);
 auto h=LoadLibraryW(argv[1]); CHECK(h);
 auto init=(bool(*)())GetProcAddress(h,"InitDll");
 auto leave=(bool(*)())GetProcAddress(h,"ExitDll");
 auto factory=(IPluginFactory*(*)())GetProcAddress(h,"GetPluginFactory");
 CHECK(init&&leave&&factory&&init());
 auto f=factory(); CHECK(f);
 IComponent* c=nullptr;
 for(int i=0;i<f->countClasses();++i){
    PClassInfo info{};
    CHECK(f->getClassInfo(i,&info)==kResultOk);
    if(!strcmp(info.category,kVstAudioEffectClass)){
      CHECK(f->createInstance(info.cid,IComponent_iid,(void**)&c)==kResultOk);
      printf("Loaded %s\n",info.name);break;
    }
 }
 CHECK(c&&c->initialize(nullptr)==kResultOk);
 IAudioProcessor* p=nullptr;
 CHECK(c->queryInterface(IAudioProcessor_iid,(void**)&p)==kResultOk);
 CHECK(c->activateBus(kAudio,kInput,0,true)==kResultOk);
 CHECK(c->activateBus(kAudio,kOutput,0,true)==kResultOk);
 for(double sr:{44100.,48000.,96000.,192000.}){
    ProcessSetup setup{kRealtime,kSample32,1024,sr};
    CHECK(p->setupProcessing(setup)==kResultOk);
    CHECK(c->setActive(true)==kResultOk);
    CHECK(p->setProcessing(true)==kResultOk);
    float a[1024],b[1024],l[1024],r[1024];
    float* in[]={a,b};float* out[]={l,r};
    AudioBusBuffers input,output;
    input.numChannels=output.numChannels=2;
    input.channelBuffers32=in;output.channelBuffers32=out;
    ProcessData d;d.inputs=&input;d.outputs=&output;d.numInputs=d.numOutputs=1;
    for(int n:{1,64,128,257,512,1024}){
      d.numSamples=n;
      for(int i=0;i<n;++i){a[i]=.0003f*(i+1);b[i]=-.5f*a[i];l[i]=r[i]=0;}
      CHECK(p->process(d)==kResultOk);
      CHECK(!memcmp(a,l,n*4)&&!memcmp(b,r,n*4));
    }
    CHECK(p->setProcessing(false)==kResultOk);
    CHECK(c->setActive(false)==kResultOk);
 }
 p->release();CHECK(c->terminate()==kResultOk);c->release();f->release();
 CHECK(leave());FreeLibrary(h);puts("24 stereo VST3 unity checks passed");
}

