#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
#include <string>
namespace kofx {
using i64=long long;
enum Fx {DIST,COMP,EQ,REVERB,CHORUS,DELAY,FILTER,STUTTER,HALF,RESAMPLE,MOVE,DRIVE,FREEZE,GATE,TAPE,PITCH,NFX};
inline const char* names[NFX]={"Distortion","Compressor","EQ10","Reverb","Chorus","Delay","Filter","Stutter","Halftime","Resample","Movement","Drive","Freeze","Gate","TapeStop","Pitch"};
struct Params { float p[NFX][5]={}; float eq[10]={}; float out=0; }; // on,mix,a,b,mode(0..2)
constexpr float PI=3.14159265f;
struct Ring { std::vector<float> d; i64 w=0;
  void init(int n){d.assign(n,0);w=0;}
  void push(float x){d[w++%d.size()]=x;}
  float at(double pos) const { if(pos<0) return 0; i64 i=(i64)pos; float f=float(pos-i); i64 n=(i64)d.size(); return d[i%n]*(1-f)+d[(i+1)%n]*f; }
  float back(double s) const { return at(w-1-s); } };
struct Biquad { float b0=1,b1=0,b2=0,a1=0,a2=0,z1[2]={},z2[2]={};
  void peak(float f,float sr,float db){float A=std::pow(10.f,db/40),w=2*PI*std::min(f,sr*.45f)/sr,al=std::sin(w)/2.8f,a0=1+al/A;
    b0=(1+al*A)/a0;b1=a1=-2*std::cos(w)/a0;b2=(1-al*A)/a0;a2=(1-al/A)/a0;}
  float run(float x,int c){float y=b0*x+z1[c];z1[c]=b1*x-a1*y+z2[c];z2[c]=b2*x-a2*y;return y;} };
class Engine {
  float sr=44100; Ring in[NFX][2], dl[2], comb[2][4], ap[2][2]; Biquad bq[10];
  float g[NFX]={},env=0,lp[2]={},bp[2]={},damp[2][4]={},held[2]={},hc=0,gain=1; i64 t=0,frz=0; bool wasFrz=false; double tp[2]={};
public:
  void prepare(double s){ sr=(float)s; int n=(int)(s*8);
    for(auto& f:in) for(auto& r:f) r.init(n);
    for(int c=0;c<2;c++){ dl[c].init(n);
      const int cl[4]={1557,1617,1491,1422}, al[2]={556,441};
      for(int i=0;i<4;i++) comb[c][i].init(int((cl[i]+c*23)*s/44100));
      for(int i=0;i<2;i++) ap[c][i].init(int((al[i]+c*23)*s/44100)); }
    for(auto& b:bq) b=Biquad(); for(auto& v:g) v=0; env=hc=0; t=0; gain=1; wasFrz=false;
    for(int c=0;c<2;c++){lp[c]=bp[c]=held[c]=0;tp[c]=0;for(auto& d:damp[c])d=0;} }
  void process(float* L,float* R,int n,const Params& P,double bpm){
    float* io[2]={L,R}; const i64 beat=std::max(i64(64),std::min(i64(sr*60/std::max(40.0,bpm)),i64(sr*2)));
    for(int i=0;i<10;i++) bq[i].peak(31.25f*(1<<i),sr,P.eq[i]);
    const float sm=1-std::exp(-1/(.01f*sr)), target=std::pow(10.f,P.out/20);
    for(int s=0;s<n;s++,t++){
      float x[2]={L[s],R[s]};
      for(int f=0;f<NFX;f++){
        const float* p=P.p[f]; const float a=p[2],b=p[3]; const int m=(int)p[4];
        g[f]+=sm*((p[0]>.5f?p[1]:0)-g[f]);
        const float det=std::max(std::fabs(x[0]),std::fabs(x[1]));
        if(f==COMP) env+=(det-env)*(det>env?.01f:1/(sr*(.03f+b*.4f)));
        if(f==RESAMPLE) hc-=1;
        const bool hold=f==RESAMPLE&&hc<=0; if(hold) hc+=1+a*40;
        if(f==FREEZE){ bool on=p[0]>.5f; if(on&&!wasFrz) frz=in[f][0].w; wasFrz=on; }
        for(int c=0;c<2;c++){
          const float d=x[c]; float y=d; Ring& r=in[f][c]; if(!(f==FREEZE&&p[0]>.5f)) r.push(d);
          switch(f){
          case DIST: { float k=d*(1+a*40); y=m==0?std::tanh(k):m==1?std::max(-1.f,std::min(1.f,k)):std::sin(k); y*=1-.6f*b; } break;
          case COMP: { float th=std::pow(10.f,-a*40/20), ratio=m==0?2.f:m==1?4.f:12.f; if(env>th) y=d*std::pow(env/th,1/ratio-1); y*=1+b; } break;
          case EQ: for(auto& q:bq) y=q.run(y,c); break;
          case REVERB: { float sum=0, fb=.7f+a*.27f+m*.005f;
              for(int k=0;k<4;k++){Ring& q=comb[c][k]; float o=q.d[q.w%q.d.size()]; damp[c][k]=o+(damp[c][k]-o)*b*.8f; q.push(d*.25f+damp[c][k]*fb); sum+=o;}
              for(auto& q:ap[c]){float o=q.d[q.w%q.d.size()]; q.push(sum+o*.5f); sum=o-sum*.5f;} y=sum; } break;
          case CHORUS: { float ph=2*PI*(t/sr)*(.1f+b*4)+c*1.6f; y=r.back(sr*(.012+.008*a*std::sin(ph))); if(m>0) y=.5f*(y+r.back(sr*(.019-.007*a*std::sin(ph*1.3f)))); if(m==2) y=.7f*y+.3f*r.back(sr*.027); } break;
          case DELAY: { double len=beat*(m==0?.5:m==1?.75:1.0); y=dl[c].back(len-1); float fbk=dl[m==2?1-c:c].back(len-1); lp[c]+=(fbk-lp[c])*(1-b*.9f); dl[c].push(d+lp[c]*a*.9f); } break;
          case FILTER: { float cut=40*std::pow(300.f,a), fc=2*std::sin(PI*std::min(cut,sr/7)/sr), q=1.6f-b*1.5f;
              float& lo=held[c]; lo+=fc*bp[c]; float hi=d-lo-q*bp[c]; bp[c]+=fc*hi; y=m==0?lo:m==1?hi:bp[c]; } break;
          case STUTTER: { i64 len=beat>>(m+1), ph=t%len, sl=std::max(i64(32),i64(len*(1-a*.75f))); i64 st=r.w-1-ph; y=r.at(double(st+ph%sl)); float e=std::min(1.f,std::min(ph%sl,sl-ph%sl)/(.002f*sr)); y*=e; } break;
          case HALF: { i64 len=beat<<m, ph=t%len; y=r.at(double(r.w-1-ph)+ph*.5); y*=std::min(1.f,std::min(ph,len-ph)/(.003f*sr)); } break;
          case RESAMPLE: { static const int bits[3]={12,8,5}; float st=std::pow(2.f,bits[m]-1-b*3); if(hold) crush[c]=std::round(d*st)/st; y=crush[c]; } break;
          case MOVE: { float ph=2*PI*(float(t%(beat*4))/(beat*4))*(1<<int(b*4)); float l=std::sin(ph); y= m==0?d*(1-a*(.5f+.5f*l)) : m==1?d*(1+a*l*(c?-1:1)) : float(r.back(sr*.004*(1+a*l))+d)*.6f; } break;
          case DRIVE: { float k=1+a*8; y=m==0?std::tanh(d*k)/std::tanh(k):m==1?(d*k)/(1+std::fabs(d*k)):std::tanh(d*k+.3f)-.291f; y*=1-.4f*b; } break;
          case FREEZE: { i64 len=i64(sr*(.05f+a*.5f)); i64 ph=t%len; float e=std::min(1.f,std::min(ph,len-ph)/(.005f*sr)); y=r.at(double(frz-len+ph))*e; } break;
          case GATE: { i64 len=beat>>(m+1); float ph=float(t%len)/len, duty=1-a*.85f, fade=.01f+b*.1f; y=d*std::max(0.f,std::min(1.f,std::min(ph,duty-ph)/fade)); } break;
          case TAPE: { i64 len=beat<<(m+1), ph=t%len; double u=double(ph)/len, k=1+a*3; double pos=ph-len*std::pow(u,k+1)/(k+1); y=r.at(double(r.w-1-ph)+pos)*float(std::min(1.0,(1-u)*30))*float(std::min(1.0,ph/(.003*sr))); } break;
          case PITCH: { float ratio=std::pow(2.f,std::round(a*24-12)/12); float W=sr*(.03f+b*.05f); double ph=std::fmod(t*(1.0-ratio)/W,1.0); if(ph<0)ph+=1; double q=std::fmod(ph+.5,1.0); float e=std::sin(PI*(float)ph); e*=e; y=r.back(ph*W)*e+r.back(q*W)*(1-e); } break;
          }
          if(!std::isfinite(y)) y=0;
          x[c]=d+(y-d)*g[f];
        }
      }
      gain+=sm*(target-gain);
      for(int c=0;c<2;c++) io[c][s]=std::max(-1.f,std::min(1.f,x[c]*gain));
    } }
private: float crush[2]={};
};
inline const char* cats[16]={"Reverb","Delay","Distortion","Chorus","Stutter","Movement","Voces","Instrumentos","Experimental","Multi","Halftime","LoFi","Filtro","Gate","Pitch","Dinamica"};
constexpr int PER_CAT=51, NPRESETS=16*PER_CAT;
inline std::string presetName(int i){ return std::string(cats[i/PER_CAT])+" "+std::to_string(i%PER_CAT+1); }
inline Params preset(int i){
  static const std::vector<int> chain[16]={{REVERB},{DELAY},{DIST},{CHORUS},{STUTTER},{MOVE},{COMP,EQ,REVERB},{EQ,CHORUS,DELAY},{FREEZE,PITCH,RESAMPLE},{DRIVE,FILTER,DELAY,REVERB},{HALF,REVERB},{RESAMPLE,FILTER},{FILTER},{GATE},{PITCH},{COMP,DRIVE}};
  unsigned s=2654435761u*(i+1); auto rnd=[&]{s^=s<<13;s^=s>>17;s^=s<<5;return (s%1000)/999.f;};
  Params P; int c=i/PER_CAT;
  for(int f:chain[c]){ float* p=P.p[f]; p[0]=1; p[1]=.3f+.6f*rnd(); p[2]=.15f+.75f*rnd(); p[3]=rnd()*.8f; p[4]=float(int(rnd()*2.99f));
    if(f==EQ) for(float& e:P.eq) e=rnd()*12-6; }
  P.out=-3; return P; }
}
