#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#ifdef _WIN32
#include <windows.h>
#endif
#include <cstdlib>
#include <cctype>
#include "abi.h"
#include "engine.h"
#include <new>
template<class Char> static void wide(Char* dest,const char* src,int len=128){while(--len>0&&*src)*dest++=*src++;*dest=0;}
#ifdef _WIN32
static HINSTANCE instance;
BOOL WINAPI DllMain(HINSTANCE h,DWORD why,LPVOID){if(why==DLL_PROCESS_ATTACH)instance=h;return TRUE;}
#endif
static bool sameText(const W* a,const W* b){
 for(int i=0;i<128;++i){
  if(a[i]>127||b[i]>127||std::tolower(a[i])!=std::tolower(b[i]))return false;
  if(!a[i])return true;
 }
 return false;
}
// Flush subnormal samples while processing and restore the host FP environment.
struct AudioFP {
#if defined(__aarch64__)
 uint64_t saved;
 AudioFP(){
  __asm__ volatile("mrs %0, fpcr":"=r"(saved));
  uint64_t value=saved|(1ULL<<24);
  __asm__ volatile("msr fpcr, %0"::"r"(value):"memory");
 }
 ~AudioFP(){__asm__ volatile("msr fpcr, %0"::"r"(saved):"memory");}
#else
 U saved=_mm_getcsr();
 AudioFP(){_mm_setcsr(saved|0x8040);}
 ~AudioFP(){_mm_setcsr(saved);}
#endif
};
struct Plugin:Component,Processor,Controller{
 std::atomic<U> refs{1};Handler* host=nullptr;Engine dsp;
 std::atomic<double> p[Count];Mask layout=3;
 Plugin(){for(int i=0;i<Count;i++)p[i]=norm(i,spec[i].init);}
 ~Plugin(){handler(nullptr);}
 I query(const void* id,void** obj)override{
  if(!obj)return invalid;*obj=nullptr;
  if(eq(id,compId)||eq(id,unknown)||eq(id,baseId))*obj=static_cast<Component*>(this);
  if(eq(id,audioId))*obj=static_cast<Processor*>(this);
  if(eq(id,ctrlId))*obj=static_cast<Controller*>(this);
  if(!*obj)return missing;addRef();return ok;
 }
 U addRef()override{return ++refs;}
 U release()override{U r=--refs;if(!r)delete this;return r;}
 I init(Unknown*)override{return ok;}
 I terminate()override{handler(nullptr);return ok;}
 I controllerId(void*)override{return no;}
 I io(I)override{return ok;}
 I buses(I media,I dir)override{return media==0&&(dir==0||dir==1);}
 I bus(I m,I d,I i,BusInfo& b)override{
  if(i||!buses(m,d))return invalid;b={};b.media=m;b.dir=d;b.flags=1;
  b.channels=layout==3?2:1;wide(b.name,d?"Output":"Drums");return ok;
 }
 I routing(void*,void*)override{return no;}
 I activate(I m,I d,I i,Bool)override{return !i&&buses(m,d)?ok:invalid;}
 I active(Bool a)override{if(a)dsp.clear();return ok;}
 I setState(Stream* s)override{
  if(!s)return no;
  PreviousState t{};I bytes=0;
  // Some streams report a short read when loading smaller, newer state.
  s->read(&t,sizeof(t),&bytes);
  if(t.tag!=State{}.tag)return no;
  if(t.version==1&&bytes==sizeof(LegacyState)){
   for(int i=6;i<Count;i++)t.p[i]=norm(i,spec[i].init);
  }else if(!(t.version==2&&bytes==sizeof(t))&&!(t.version==3&&bytes==sizeof(State)))return no;
  for(int i=0;i<Count;i++)if(!(t.p[i]>=0&&t.p[i]<=1))return no;
  for(int i=0;i<Count;i++)set(i,t.p[i]);
  return ok;
 }
 I getState(Stream* s)override{
  I bytes=0;State t;for(int i=0;i<Count;i++)t.p[i]=get(i);
  return s&&!s->write(&t,sizeof(t),&bytes)&&bytes==sizeof(t)?ok:no;
 }
 I componentState(Stream* s)override{return setState(s);}
 I arrange(Mask* in,I ni,Mask* out,I nout)override{
  if(ni!=1||nout!=1||!in||!out||*in!=*out||(*out!=3&&*out!=0x80000))return no;
  layout=*out;return ok;
 }
 I arrangement(I d,I i,Mask& a)override{if(i||!buses(0,d))return invalid;a=layout;return ok;}
 I supported(I s)override{return s==0||s==1?ok:no;}
 U latency()override{return dsp.delay;}
 I setup(Setup& s)override{
  if(supported(s.size)||!(s.rate>=22050&&s.rate<=192000))return no;
  dsp.reset(s.rate);return ok;
 }
 I running(Bool a)override{if(!a)dsp.clear();return ok;}
 U tail()override{return dsp.delay+int(dsp.rate*.06);}
 Settings snapshot(){
  Settings settings{int(value(Key,get(Key))),int(value(Scale,get(Scale))),float(get(Amount)),float(get(Sense)),
    float(pow(10.,value(Trim,get(Trim))/20)),get(Bypass)>.5};
  settings.mask=get(Custom)>.5?int(value(Degrees,get(Degrees))):0;
  return settings;
 }
 I process(Data& d)override{
  if(d.automation)for(int i=0,n=d.automation->count();i<n;i++){
   auto* q=d.automation->queue(i);if(!q)continue;int off=0;double v=0;
   if(q->count()>0&&!q->point(q->count()-1,off,v))set(q->param(),v);
  }
  if(d.n<=0||!d.out||d.no<1||!d.out->f||d.out->channels<1)return ok;
  AudioFP fp;
  auto s=snapshot();auto& out=d.out[0];out.silent=0;
  Buffers* in=d.ni>0&&d.in&&d.in->channels&&d.in->f?d.in:nullptr;
  double peak=0;
  for(int i=0;i<d.n;i++){
   double l=0,r=0;
   if(in){
    int j=in->channels>1;
    if(d.size){l=in->d[0][i];r=in->d[j][i];}
    else {l=in->f[0][i];r=in->f[j][i];}
    if(in->silent&1)l=0;if(in->silent&(1<<j))r=0;
    if(!(l>=-64&&l<=64))l=0;if(!(r>=-64&&r<=64))r=0;
   }
   dsp.tick(l,r,s);peak=max(peak,max(abs(l),abs(r)));
   if(d.size){out.d[0][i]=l;if(out.channels>1)out.d[1][i]=r;}
   else{out.f[0][i]=float(l);if(out.channels>1)out.f[1][i]=float(r);}
  }
  dsp.meters.out=float(max(peak,dsp.meters.out.load()*exp(-d.n/(.22*dsp.rate))));
  return ok;
 }
 I params()override{return Count;}
 I paramInfo(I i,ParamInfo& a)override{
  if(i<0||i>=Count)return invalid;a={};a.id=i;auto x=spec[i];
  wide(a.title,x.name);wide(a.shortName,x.name);wide(a.units,x.unit);
  a.steps=x.steps;a.def=norm(i,x.init);a.flags=1|(i==Bypass?65536:i<2?8:0);return ok;
 }
 I asString(U i,double v,W* buf)override{
  if(i>=Count||!buf||!(v>=0&&v<=1))return invalid;
  double x=value(i,v);int j=int(x);
  if(i==Key||i==Scale)wide(buf,i==Key?notes[j]:scales[j]);
  else if(i==Bypass||i==Custom)wide(buf,j?"On":"Off");
  else {char text[48];snprintf(text,sizeof text,i==Trim?"%+.1f":"%.0f",x);wide(buf,text);}
  return ok;
 }
 I fromString(U i,W* buf,double& v)override{
  if(i>=Count||!buf)return invalid;
  if(spec[i].steps&&i!=Degrees){
   for(int k=0;k<=spec[i].steps;k++){W str[128];asString(i,norm(i,k),str);
    if(sameText(buf,str)){v=norm(i,k);return ok;}}return no;
  }
  char text[129]{};
  for(int j=0;j<128&&buf[j]&&buf[j]<128;j++)text[j]=char(buf[j]);
  char* end;double x=strtod(text,&end);if(end==text||!std::isfinite(x))return no;v=norm(i,x);return ok;
 }
 double plain(U i,double v)override{return i<Count?value(i,v):0;}
 double normalized(U i,double v)override{return i<Count?norm(i,v):0;}
 double get(U i)override{return i<Count?p[i].load():0;}
 I set(U i,double v)override{if(i>=Count||!(v>=0&&v<=1))return invalid;p[i]=norm(i,value(i,v));return ok;}
 void edit(int i,double v){set(i,v);if(host)host->perform(i,get(i));}
 void gesture(int i,double v){if(host)host->begin(i);edit(i,v);if(host)host->end(i);}
 I handler(Handler* h)override{if(h)h->addRef();if(host)host->release();host=h;return ok;}
 View* view(const char*)override;
};
#ifdef NO_EDITOR
View* Plugin::view(const char*){return nullptr;}
#elif defined(__APPLE__)
#include "mac/editor.h"
#else
#include "editor.h"
#endif
#include "factory.h"
