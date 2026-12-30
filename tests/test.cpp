#include "../Source/Engine.h"
#include <cstdio>
using namespace kofx;
static double run(const Params& P,bool& ok){ static Engine e; e.prepare(44100); double diff=0; float L[512],R[512],D[512];
  for(int b=0;b<260;b++){ for(int i=0;i<512;i++) D[i]=L[i]=R[i]=.5f*std::sin((b*512+i)*.0313f)*((b*512+i)%11025<6000);
    e.process(L,R,512,P,120); for(int i=0;i<512;i++){ if(!std::isfinite(L[i])||std::fabs(L[i])>1) ok=false; diff+=std::fabs(L[i]-D[i]); } } return diff; }
int main(){ bool ok=true; int bad=0;
  for(int f=0;f<NFX;f++){ Params P; float v[5]={1,1,.8f,.5f,0}; std::copy(v,v+5,P.p[f]); if(f==EQ) P.eq[3]=P.eq[4]=9; double d=run(P,ok); if(d<1){bad++; printf("SIN EFECTO %s\n",names[f]);} }
  int mute=0; for(int i=0;i<NPRESETS;i++) if(run(preset(i),ok)<1) mute++;
  printf("efectos sin cambio=%d presets=%d sin cambio=%d finito=%d\n",bad,NPRESETS,mute,ok); return bad||mute||!ok; }
