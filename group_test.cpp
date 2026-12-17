#include <vector>
#include "GroupVotes.h"
#include <cassert>
#include <cstdio>
int main(){
 static Spectrum a,b;
 for(float sr:{44100,48000,96000,192000}){
  int i=int(std::round(750*Spectrum::N/sr));
  for(int mode=0;mode<8;++mode){
   a.ready=b.ready=true;a.output.fill(-160);b.output.fill(-160);
   GroupVotes votes;
   for(int n=1;n<=140;n++){
    a.dataTime=n*42;b.dataTime=a.dataTime-(mode==2?90:0);
    a.output[i]=-20;
    b.output[i]=mode==1?-160:mode==3?-20:mode==4?-30:mode==5&&n>40?-160:-23;
    if(mode==6)a.output[i+4]=-21;
    if(mode==7)b.ready=false;
    votes.observe(a,sr,{&a,&b});votes.observe(a,sr,{&a,&b});
   }
   assert(votes.frames==140);
   assert(votes.suggestionForRole(9)==0);
   for(int role=0;role<=10;++role)if(role!=9)assert(votes.suggestionForRole(role)==votes.suggestion());
   if(!mode)assert(std::abs(votes.suggestion()-750)<14);
   else assert(votes.suggestion()==0);
  }
 }
 puts("Group EQ positive, stale, silent, short, broad and level controls passed");
}
