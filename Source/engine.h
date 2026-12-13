#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
using std::min;
using std::max;
using std::clamp;
constexpr double tau=6.283185307179586;
#include <cstdio>
#include "kit.h"
struct Meters {
 static constexpr int length=512;
 std::atomic<unsigned> wave[length]{},head{0};
 std::atomic<int> kind{0},age{10000};
 std::atomic<float> input{0},target{0},correction{0},out{0};
 void reset(){for(auto& a:wave)a=0;head=0;kind=0;age=10000;input=target=correction=out=0;}
};
struct Z {
 double x=0,y=0;
 Z operator+(Z b)const{return {x+b.x,y+b.y};}
 Z operator-(Z b)const{return {x-b.x,y-b.y};}
 Z operator*(Z b)const{return {x*b.x-y*b.y,x*b.y+y*b.x};}
 Z operator*(double b)const{return {x*b,y*b};}
 Z conj()const{return {x,-y};}
 double sq()const{return x*x+y*y;}
};
inline Z rot(double r){return {cos(r),sin(r)};}
inline double midi(double f){return 69+12*log2(f/440);}
inline double hz(double n){return 440*exp2((n-69)/12);}
inline bool inScale(int pitch,int scale){
 static constexpr int masks[]={1,129,0x5ad,0xab5,4095};
 return (masks[scale]>>((pitch%12+12)%12))&1;
}
inline bool allowed(int pitch,const Settings& s){
 int degree=(pitch-s.key+120)%12;
 return s.mask?bool((s.mask>>degree)&1):inScale(degree,s.scale);
}
inline int nearest(double n,const Settings& s){
 int best=int(round(n));double d=100;
 for(int k=best-7,stop=best+7;k<=stop;k++)if(allowed(k,s)&&abs(n-k)<d){d=abs(n-k);best=k;}
 return best;
}
// Stereo, phase-coherent sinusoidal residual processor.
// Each hop fits a small number of stable partials. Subtract only the fitted
// sinusoid and add it back with a continuous phase offset. Noise stays dry.
struct Engine {
 static constexpr int F=512,H=16,R=160,Max=6,Cap=16384;
 struct Voice {
  double f=0,strength=0,phase=0,delta=0,confidence=0,meanNote=0;
  Z a[2]; int age=0,target=0,map=-1,slot=-1;
  double goal=0;int stable=0;
 };
 struct Peak {double f,p,quality;Z a[2];};
 struct Filter {
  double u=0,v=0;
  double tick(double x,double b,double c,double d){
   double y=b*x+u;u=2*b*x-c*y+v;v=b*x-d*y;return y;
  }
 } lp[2][2];
 Voice voice[Max];Z tw[F/2],bins[F];
 double ring[2][Cap]{},band[2][F]{},add[2][1024]{},hann[2*R+1]{},power[F/2]{};
 int reverse[F]{},dec=12,hop=192,cursor=0,bpos=0,idx=0,delay=0;
 double rate=48000,sr=4000,b0,c1,c2,gain=1,smooth=0;
 double peak=0,energy=0,treble=0,prevL=0,prevR=0,env=0,brightEnv=0;
 int since=10000;double highSum=0,totalSum=0;
 bool brightHit=false;double brightness=0,body=0;
 Meters meters;
 Kit kit;
 int hitTexture=0;
 bool pending=false;
 struct Evidence{double f=0,weight=0;int frames=0;double highest=0;};
 Evidence evidence[2]{};
 int limit=0;
 double currentEnergy=0,recent=0;
 int earlyColour=0,brightSlot=-1;
 double air[2][Cap]{},bass[2]{},phaseAir=0,airMix=0,airStep=0,airScale=0;
 // A bright hit has no target note. Only an explicit relative edit shifts
 // its high band. Two complementary windows share a stereo read position.
 void shiftAir(int read,double& left,double& right){
  airMix+=smooth*(airScale-airMix);
  if(airMix<.00001)return;
  const double span=.016*rate;
  double offset=phaseAir*span;
  double other=offset+(phaseAir>=0?-.5:.5)*span;
  double w=.5+.5*cos(tau*phaseAir);
  for(int c=0;c<2;c++){
   auto tap=[&](double d){
    int di=int(floor(d));double u=d-di;
    return air[c][(read+di)&(Cap-1)]*(1-u)+air[c][(read+di+1)&(Cap-1)]*u;
   };
   double changed=w*tap(offset)+(1-w)*tap(other);
   (c?right:left)+=airMix*(changed-air[c][read]);
  }
  phaseAir+=airStep/span;phaseAir-=floor(phaseAir+.5);
 }
 void airTarget(const Settings& s){
  if(since==0){
   // The dry stream is delayed by 44 ms. The next 24 ms are available now.
   double total=0,high=0;
   for(int c=0;c<2;c++){
    int start=cursor-delay-hop;
    double prev=ring[c][(start-1)&(Cap-1)];
    for(int j=0;j<6*hop;j++){
     double z=ring[c][(start+j)&(Cap-1)];
     total+=z*z;high+=(z-prev)*(z-prev);prev=z;
    }
   }
   double bright=pow(rate/48000,1.65)*high/(total+1e-12);
   earlyColour=clamp(int(round(3*log2(1+8*bright))),0,15);
   brightSlot=bright>.21?kit.match(0,2,earlyColour):-1;
   phaseAir=0;
  }
  airScale=0;
  if(brightSlot>=0&&kit.row[brightSlot].key&&since<200){
   auto r=s.rule[brightSlot];
   if(r.mode==Relative&&r.cents!=0){
    airStep=exp2(r.cents/1200.)-1;airScale=1;
   }
  }
 }
 void closeHit(const Settings& s){
  if(!pending)return;
  pending=false;
  double bright=brightness/(body+1e-15);
  bool strongTone=evidence[0].frames>=9&&evidence[0].f<300;
  bool hiss=highSum>.21*totalSum&&bright>.31&&!strongTone;
  int n=0;
  for(auto& a:evidence){
   if(&a==&evidence[1]&&evidence[0].f>0&&a.f>0){
    double ratio=max(a.f,evidence[0].f)/min(a.f,evidence[0].f);
    if(abs(ratio-round(ratio))<.085||a.frames<7)continue;
   }
   if((a.frames<4&&!(a.f<90&&a.frames>=3&&a.weight>.1))||a.weight<=0||hiss)continue;
   int id=kit.capture(a.f,hitTexture,0,s.hold);
   if(id>=0){
    ++n;
    // Hints are deliberately separate from confirmed tags. A pitched
    // transient alone doesn't prove it's a specific instrument.
    double edge=highSum/(totalSum+1e-14);
    int hint=0;
    if(a.frames>=8&&a.f<60&&bright<.01&&edge<.03)hint=1;
    if(a.frames>=8&&a.f>=130&&a.f<=260&&bright>.03&&bright<.70&&edge>.023)hint=2;
    if(a.frames>=10&&a.f>=88&&a.f<=260&&a.highest>a.f*1.04&&bright<.006&&edge<.03&&currentEnergy<totalSum*.045)hint=3;
    kit.row[id].hint=hint;
   }
  }
  if(((n==0&&evidence[0].frames<4)||hiss)&&
      (highSum>.001*totalSum||totalSum>.05)){

   int colour=earlyColour;
   int id=kit.capture(0,hiss?2:3,colour,s.hold);
   if(id>=0&&hiss&&since>=32){
    double decay=currentEnergy/(totalSum+1.e-15);
    kit.row[id].hint=decay<.00004?6:decay>.012?8:0;
   }
  }
 }
 void collect(Peak* peaks,int count,const int* assignment,const Settings& s){
  if(!pending)return;
  if(since>=6&&since<=35){
   hitTexture=brightness>.014*body?1:0;
   int found=0;
   for(int k=0;k<count&&found<2;k++){
    int j=0;while(j<Max&&assignment[j]!=k)j++;
    if(j==Max)continue;
    auto& v=voice[j];
    if(v.age<5||v.confidence<.71||v.stable<3||v.age>since+11||
       peaks[k].quality<.56||peaks[k].p<max(1.e-7,currentEnergy*.15))continue;
    if(k>0&&peaks[k].p<peaks[0].p*.32)continue;
    if(found){
     double ratio=max(evidence[0].f,v.f)/min(evidence[0].f,v.f);
     if(peaks[k].p<peaks[0].p*.26||ratio<1.16||abs(ratio-round(ratio))<.045)continue;
    }
    auto& a=evidence[found++];
    if(!a.frames||abs(v.f-a.f)>a.f*.085)a={v.f,0,0};
    a.highest=max(a.highest,v.f);
    a.f+=.32*(v.f-a.f);a.weight+=peaks[k].p;++a.frames;
   }
  }
  if(since==35)closeHit(s);
 }
 Engine(){reset(44100);}
 void reset(double fs){
  if(fs!=rate)for(auto& row:kit.row)row.length=0;
  limit=min(SampleCapacity,int(fs*.16));
  rate=fs;dec=max(1,int(round(fs/4000)));sr=fs/dec;hop=H*dec;
  delay=(R+H)*dec;
  double k=tan(.5*tau*1120/rate),den=1+sqrt(2.)*k+k*k;
  b0=k*k/den;c1=2*(k*k-1)/den;c2=(1-sqrt(2.)*k+k*k)/den;
  smooth=1-exp(-1/(.003*fs));
  for(int i=0;i<F/2;i++)tw[i]=rot(-tau*i/F);
  for(int i=0;i<F;i++){int j=0;for(int t=i,m=F;m>1;m/=2,t/=2)j=2*j+(t&1);reverse[i]=j;}
  for(int i=-R;i<=R;i++)hann[i+R]=(1+cos(tau*i/(2*R)))/R;
  clear();
 }
 void clear(){
  kit.transport();pending=false;recent=0;brightSlot=-1;
  memset(air,0,sizeof(air));bass[0]=bass[1]=phaseAir=airMix=airStep=airScale=0;
  for(auto& v:voice)v={};
  for(auto& pair:lp)for(auto& f:pair)f={};
  memset(ring,0,sizeof ring);memset(band,0,sizeof band);memset(add,0,sizeof add);
  idx=cursor=bpos=0;peak=energy=treble=prevL=prevR=env=brightEnv=0;since=10000;
  highSum=totalSum=brightness=body=0;brightHit=false;gain=1;meters.reset();
 }
 void transform(){
  for(int n=2;n<=F;n*=2)for(int k=0;k<F;k+=n)for(int j=0;j<n/2;j++){
   Z a=bins[k+j],b=bins[k+j+n/2]*tw[j*(F/n)];
   bins[k+j]=a+b;bins[k+j+n/2]=a-b;
  }
 }
 // The short onset detector runs on the latency-aligned dry signal.
 void observe(double l,double r){
  double e=.5*(l*l+r*r);
  peak=max(peak,max(abs(l),abs(r)));energy+=e;
  treble+=.5*((l-prevL)*(l-prevL)+(r-prevR)*(r-prevR));prevL=l;prevR=r;
 }
 void hit(const Settings& s){
  double e=energy/hop,h=treble/hop*pow(rate/48000,1.65);
  since=min(10000,since+1);
  double floor=pow(10.,-3.5-4.5*s.sense);
  recent=max(e,recent*.966);
  bool start=since>10&&(since>=15||h>.012*e)&&e>floor&&e>recent*.015&&(e>env*(4.6-3.15*s.sense)||
     (h>floor&&h>brightEnv*(6-3*s.sense)&&h>.025*e));
  env=max(e,env*.83);brightEnv=max(h,brightEnv*.77);
  currentEnergy=e;
  if(start){
   closeHit(s);kit.finish();pending=true;hitTexture=0;evidence[0]=evidence[1]={};
   // Recover the first aligned hop, including the leading edge.
   for(int j=hop;j>0;j--){
    int at=(cursor-delay-j)&(Cap-1);
    kit.record(ring[0][at],ring[1][at],limit);
   }
   since=0;totalSum=highSum=brightness=body=0;brightHit=h>.19*e;
   meters.input=meters.target=meters.correction=0;
   meters.kind=7;
  }
  if(since<14){totalSum+=e;highSum+=h;}
  if(since>2&&since<25){body+=e;brightness+=h;}
  if(since==9||since==28||since==57){
   double rel=highSum/(totalSum+1e-12);
   if(meters.input.load()<1||rel>.23&&brightness>.37*body){
    meters.input=meters.target=meters.correction=0;
    if(rel>.24)meters.kind=since>=57&&e>max(floor,totalSum*.0003)?6:5;
    else meters.kind=7;
   }
  }
  if(since>490)meters.kind=0;
  meters.age=since;
  unsigned w=meters.head.load();
  meters.wave[w%Meters::length]=unsigned(min(1.,peak)*65535)|(start?65536:0);
  meters.head=w+1;
  peak=energy=treble=0;
 }
 int analyse(Peak* peaks,const Settings& s){
  int center=(bpos-R-1)&(F-1);
  double sum[2]{};
  for(int c=0;c<2;c++)for(int j=-R;j<=R;j++){
   double x=band[c][(center+j)&(F-1)];sum[c]+=x*x*hann[j+R];
  }
  int ch=sum[1]>sum[0];if(sum[ch]<1e-10)return 0;
  std::fill_n(bins,F,Z{});
  // A complex FFT packs two real channels. Summing the powers at +/- k
  // avoids cancellation on wide stereo material or hard-panned drums.
  for(int j=-R;j<=R;j++){
   int k=(center+j)&(F-1);
   bins[reverse[j&(F-1)]]={hann[j+R]*band[0][k],hann[j+R]*band[1][k]};
  }
  transform();
  int end=int(920*F/sr);
  for(int i=0;i<=end+8;i++)power[i]=.5*(bins[i].sq()+bins[(-i)&(F-1)].sq());
  int count=0;
  for(int i=3;i<=end;i++){
   double p=power[i];
   if(p<=power[i-1]||p<power[i+1]||p<(sum[0]+sum[1])*(.065-.061*s.sense)||p<2.e-9)continue;
   double a=log(power[i-1]+1.e-25),b=log(p),c=log(power[i+1]+1.e-25);
   double off=clamp(.5*(a-c)/(a-2*b+c),-.5,.5),f=(i+off)*sr/F;
   if(f<25||f>900)continue;
   double sides=0;
   for(int j=3;j<=6;j++)sides+=power[abs(i-j)]+power[i+j];
   double q=clamp(1.14-(sides/8/p)*(4.4-2.5*s.sense),0.,1.);
   if(q<.18)continue;
   int pos=count;
   while(pos>0&&peaks[pos-1].p<p){if(pos<Max)peaks[pos]=peaks[pos-1];--pos;}
   if(pos<Max){peaks[pos]={f,p,q};count=min(Max,count+1);}
  }
  for(int k=0;k<count;k++){
   auto& t=peaks[k];Z z=rot(tau*t.f*R/sr),step=rot(-tau*t.f/sr);
   for(int j=-R;j<=R;j++){
    for(int c=0;c<2;c++)t.a[c]=t.a[c]+z*(hann[j+R]*band[c][(center+j)&(F-1)]);
    z=z*step;
   }
   // Undo both low-pass sections and align the first synthesis sample.
   Z u=rot(-tau*t.f/rate),one={1,0},b=(one+u)*(one+u)*b0;
   Z inv=(one+u*c1+u*u*c2)*b.conj()*(1./b.sq());
   for(auto& a:t.a)a=a*inv*inv*u.conj();
  }
  return count;
 }
 void render(Voice& v,Peak* p,const Settings& s){
  double dt=hop/rate;
  if(!p&&v.age==0)return;
  bool fresh=!v.age;
  if(fresh){v.f=p->f;v.a[0]=p->a[0];v.a[1]=p->a[1];}
  double f=p?p->f:v.f;
  if(p&&!fresh){
   Z z=p->a[0]*v.a[0].conj()+p->a[1]*v.a[1].conj();
   z=z*rot(-tau*f*dt);
   double df=atan2(z.y,z.x)/(tau*dt);
   if(abs(df)<min(9.,f*.09))f+=df*.88;
  }
  double n=midi(f);
  v.meanNote=fresh?n:.7*v.meanNote+.3*n;
  int map=(s.mask*5+s.scale)*12+s.key,t=nearest(n,s);
  if(fresh||map!=v.map||abs(n-t)+.34<abs(n-v.target)||v.age<4)v.target=t;
  // Re-evaluate after the leading edge has cleared the analysis window.
  // This avoids locking to the wrong side of a scale boundary on attack.
  if(v.age>=12&&abs(n-v.meanNote)<.025){
   int candidate=nearest(v.meanNote,s);
   if(abs(v.meanNote-candidate)+.02<abs(v.meanNote-v.target))v.target=candidate;
  }
  v.map=map;
  double deviation=abs(12*log2(f/v.f));
  double confidence=p?p->quality*clamp(1.45-deviation*1.65,0.,1.):0;
  v.confidence+=.4*(confidence-v.confidence);
  double level=p?clamp((v.confidence-.36)*2.2,0.,1.)*clamp((v.age-2)/3.,0.,1.):0;
  if(since<3&&v.age<16)level=0;
  if(env<1.e-10||since>2000&&env<1.e-8)level=0;
  if(p&&p->p>env*12)level=0;
  if(brightness>.37*body&&highSum>.23*totalSum&&p&&p->p<env*.32)level=0;
  if(f>260&&brightness>.37*body&&highSum>.23*totalSum)level=0;
  if(since<3&&p&&p->p>2*(v.a[0].sq()+v.a[1].sq()))level=0;
  double newStrength=v.strength+clamp(level-v.strength,-.36,.43);
  if(!p)newStrength=0;
  v.stable=deviation<.38?min(20000,v.stable+1):0;
  // Match measured components, not guessed instrument names. Retain a match
  // through a small downward pitch envelope, but never across a new attack.
  if(since==0||fresh)v.slot=-1;
  if(p&&since>=3&&v.stable>=2){
   int texture=brightness>.014*body;
   int found=kit.match(f,texture);
   if(found>=0)v.slot=found;
   if(v.slot>=0){
    auto id=kit.row[v.slot].key.load();
    if(!id||abs(f-Signature::freq(id))>.12*f||
       (since<23&&Signature::texture(id)!=texture))v.slot=-1;
   }
  }
  Rule rule=v.slot<0?Rule{}:s.rule[v.slot];
  bool dry=rule.mode==Untuned||(s.manual&&rule.mode==Follow);
  double goal=n+(v.target-n)*s.amount;
  if(rule.mode==Relative)goal=n+rule.cents*.01;
  if(rule.mode>=FirstNote)goal=MinMidi+rule.mode-FirstNote+rule.cents*.01;
  if(dry)goal=n;
  v.goal=goal;
  double target=hz(goal);
  double delta=target-f;
  if(abs(delta)<.015)delta=0;
  if(v.strength==0){v.phase=0;v.delta=delta;}
  double change=.5*(delta+v.delta);
  if(dry||(s.amount==0&&rule.mode==Follow))newStrength=max(0.,v.strength-.4);
  double omega=tau*.5*(v.f+f)/rate;
  Z step=rot(omega),move=rot(tau*change/rate),spin=rot(v.phase);
  Z back=rot(-omega*hop),a[2],inc[2];
  for(int c=0;c<2;c++){
   a[c]=v.a[c]*v.strength;
   Z end=p?p->a[c]*back*newStrength:Z{};
   inc[c]=(end-a[c])*(1./hop);
  }
  if(v.strength>0||newStrength>0){
   Z osc={1,0};
   for(int i=0;i<hop;i++){
    Z d=osc*(spin-Z{1,0});
    for(int c=0;c<2;c++){add[c][i]+=a[c].x*d.x-a[c].y*d.y;a[c]=a[c]+inc[c];}
    osc=osc*step;spin=spin*move;
   }
  }
  if(!p){v={};return;}
  v.phase=remainder(v.phase+tau*change*dt,tau);v.delta=delta;v.f=f;
  v.strength=newStrength;v.a[0]=p->a[0];v.a[1]=p->a[1];v.age=min(v.age+1,20000);
 }
 void frame(const Settings& s){
  if(kit.revision!=kit.epoch.load()){pending=false;brightSlot=-1;for(auto& v:voice)v.slot=-1;}
  kit.sync();kit.startPreview();
  hit(s);airTarget(s);Peak peaks[Max]{};int count=analyse(peaks,s);
  for(auto& a:add)std::fill_n(a,hop,0.);
  int assignment[Max];std::fill_n(assignment,Max,-1);
  for(int k=0;k<count;k++){
   int match=-1;double best=1;
   for(int i=0;i<Max;i++)if(assignment[i]<0&&voice[i].age){
    double d=abs(voice[i].f-peaks[k].f)/clamp(peaks[k].f*.105,6.,23.);
    if(d<best){best=d;match=i;}
   }
   if(match>=0)assignment[match]=k;
  }
  for(int k=0;k<count;k++)if(std::find(assignment,assignment+Max,k)==assignment+Max)
   for(int i=0;i<Max;i++)if(assignment[i]<0&&!voice[i].age){assignment[i]=k;break;}
  int best=Max;Voice* lead=nullptr;
  for(int i=0;i<Max;i++){
   int k=assignment[i];Voice& v=voice[i];render(v,k<0?nullptr:&peaks[k],s);
   if(k>=0&&k<best&&v.age>=5&&v.confidence>.63&&(!brightHit||since>8||v.age<since+4)){
    best=k;lead=&v;
   }
  }
  collect(peaks,count,assignment,s);
  if(lead&&since>=5&&since<460){
   auto& v=*lead;
   double rel=highSum/(totalSum+1e-14);
   bool old=brightHit&&v.age>since+6;
   if(!old&&((!brightHit||rel<.28||peaks[best].p>.06*totalSum)&&!(rel>.23&&brightness>.37*body)||
      (evidence[0].frames>=9&&v.f<300&&abs(v.f-evidence[0].f)<v.f*.05))){
    if(since<30||meters.input.load()==0||abs(12*log2(v.f/meters.input.load()))<1.3){
     meters.input=float(v.f);meters.target=float(round(v.goal));
     meters.correction=float((v.goal-midi(v.f))*100);
     meters.kind=v.f<81?(since>65&&v.f<73?2:1):(v.f>=115&&brightness>.013*body?4:v.f<440?3:7);
    }
   }
  }
 }
 void tick(double& l,double& r,const Settings& s){
  ring[0][cursor]=l;ring[1][cursor]=r;
  for(int c=0;c<2;c++){
   double input=c?r:l;
   bass[c]+=min(.6,tau*1350/rate)*(input-bass[c]);
   air[c][cursor]=input-bass[c];
   double a=lp[c][0].tick(c?r:l,b0,c1,c2);
   a=lp[c][1].tick(a,b0,c1,c2);
   if(idx%dec==dec-1)band[c][bpos]=a;
  }
  if(idx%dec==dec-1)bpos=(bpos+1)&(F-1);
  int read=(cursor-delay)&(Cap-1);cursor=(cursor+1)&(Cap-1);
  l=ring[0][read];r=ring[1][read];observe(l,r);
  if(kit.recording>0)kit.record(l,r,limit);
  gain+=smooth*(s.gain-gain);
  if(!s.bypass){
   shiftAir(read,l,r);
   l=(l+add[0][idx])*gain;r=(r+add[1][idx])*gain;
   kit.preview(l,r,gain,rate);
  }
  if(++idx==hop){idx=0;frame(s);}
 }
};


