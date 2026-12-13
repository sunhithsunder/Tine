#define NOMINMAX
#ifdef __APPLE__
#include <dlfcn.h>
#include <cstdlib>
#include <CoreFoundation/CoreFoundation.h>
void withPanelPool(void (*test)(void*),void* context);
void* testParent();
bool testPanel(void* parent);
void removeParent(void* parent);
#else
#include <windows.h>
#endif
#include "abi.h"
#include "engine.h"
#include <vector>
#include <random>
#include <cstdio>
#define CHECK(x) do{if(!(x)){printf("Failed line %d: %s\n",__LINE__,#x);fflush(stdout);exit(1);}}while(0)
#define STUB I query(const void*,void**)override{return missing;}U addRef()override{return 1;}U release()override{return 1;}
struct Memory:Stream{
 STUB char data[1024];int used;
 I read(void* p,I n,I* b)override{n=min(n,used);memcpy(p,data,n);*b=n;return ok;}
 I write(void* p,I n,I* b)override{if(n>sizeof data)return no;memcpy(data,p,n);*b=used=n;return ok;}
 I seek(L,I,L*)override{return no;}I tell(L*)override{return no;}
};
struct Automation:Changes,Queue{STUB
 I count()override{return 1;} Queue* queue(I)override{return this;}U param()override{return Key;}
 I point(I,I& offset,double& v)override{v=7./11;offset=0;return ok;}
};
struct Host{
#ifdef __APPLE__
 void* dll;CFBundleRef module;
#else
 HMODULE dll;
#endif
Factory* factory;Component* c;Processor* p;Controller* ctrl;
 Host(){
#ifdef __APPLE__
  char absolute[4096];CHECK(realpath("Tine.vst3",absolute));
  auto path=CFURLCreateFromFileSystemRepresentation(nullptr,(const UInt8*)absolute,strlen(absolute),true);
  CHECK(path);
  module=CFBundleCreate(nullptr,path);CFRelease(path);CHECK(module);
  puts("Opening VST3 bundle.");
  dll=dlopen("./Tine.vst3/Contents/MacOS/Tine",RTLD_NOW|RTLD_LOCAL);
  if(!dll)puts(dlerror());CHECK(dll);
  auto enter=(bool(*)(void*))dlsym(dll,"bundleEntry");CHECK(enter&&enter(module));
  auto get=(Factory*(*)())dlsym(dll,"GetPluginFactory");CHECK(get);
  const unsigned char expected[]={0x9d,0xa0,0x19,0x0c,0x43,0x76,0x46,0xa7,0x84,0x98,0x27,0x02,0xcb,0x84,0x1b,0x53};
  CHECK(eq(expected,classId));puts("Loading the factory.");
#else
  dll=LoadLibraryW(L".\\Tine.vst3");CHECK(dll);
  auto get=(Factory*(*)())GetProcAddress(dll,"GetPluginFactory");CHECK(get);
  CHECK(((bool(*)())GetProcAddress(dll,"InitDll"))());
#endif
  factory=get();CHECK(factory->count()==1);Class2 info;
  CHECK(!factory->identify2(0,&info));printf("%s  %s  %s\n",info.info.name,info.version,info.sub);
  CHECK(!factory->create(&info.info.id,&compId,(void**)&c));CHECK(!c->init(nullptr));
  CHECK(!c->query(&audioId,(void**)&p));CHECK(!c->query(&ctrlId,(void**)&ctrl));
 }
 ~Host(){
  ctrl->release();p->release();c->terminate();c->release();factory->release();
#ifdef __APPLE__
  auto leave=(bool(*)())dlsym(dll,"bundleExit");CHECK(leave&&leave());
  dlclose(dll);CFRelease(module);
#else
  ((bool(*)())GetProcAddress(dll,"ExitDll"))();FreeLibrary(dll);
#endif
 }
 void params(){
  CHECK(ctrl->params()==Count);Memory m;CHECK(!c->getState(&m));
  for(int i=0;i<Count;i++){
   ParamInfo info;CHECK(!ctrl->paramInfo(i,info));
   W buf[128];double v;CHECK(!ctrl->asString(i,info.def,buf));CHECK(!ctrl->fromString(i,buf,v));
   CHECK(abs(v-info.def)<.00001);
  }
  Data d{};Automation a;d.automation=&a;CHECK(!p->process(d));CHECK(ctrl->get(Key)==7./11);
  CHECK(!c->setState(&m)&&ctrl->get(Key)==0);m.data[0]=0;CHECK(c->setState(&m)==no);
  puts("Parameter names, automation, state restore and malformed state rejection passed.");
 }
 int start(int fs,int bits=0,int channels=2){
  Mask io=channels==2?3:0x80000;CHECK(!p->arrange(&io,1,&io,1));
  Setup s={0,bits,512,double(fs)};CHECK(!p->setup(s));CHECK(!c->active(1));CHECK(!p->running(1));return p->latency();
 }
 void stop(){p->running(0);c->active(0);}
 template<typename T> void play(std::vector<T>& a,std::vector<T>* b=nullptr){
  for(int i=0;i<a.size();){
   T* arr[]={a.data()+i,b?b->data()+i:nullptr};
   Buffers bus={b?2:1,0};bus.f=(float**)arr;
   Data d={0,sizeof(T)==8,min(int(a.size())-i,257),1,1,&bus,&bus};CHECK(!p->process(d));
   i+=d.n;
  }
  for(auto x:a)CHECK(std::isfinite(x)&&fabs(x)<3);
 }
 void fresh(){
  Memory m;LegacyState t;
  for(int i=0;i<6;i++)t.p[i]=norm(i,spec[i].init);
  int bytes=0;CHECK(!m.write(&t,sizeof(t),&bytes));CHECK(!c->setState(&m));
  CHECK(ctrl->get(Custom)==0&&ctrl->params()==8);
 }
 void editor(){
  View* v=ctrl->view("editor");CHECK(v);VstRect r;CHECK(!v->size(&r));
#ifdef __APPLE__
  auto parent=testParent();CHECK(parent);
  CHECK(!v->platform("NSView")&&v->platform("HWND")==no);
  CHECK(!v->attach(parent,"NSView"));CHECK(testPanel(parent));
  CHECK(ctrl->get(Key)==7./11&&abs(ctrl->get(Trim)-.5)<.01);
  CHECK(ctrl->get(Bypass)==0);
  VstRect resized{0,0,1100,540};CHECK(!v->constrain(&resized)&&!v->resize(&resized));
  CHECK(!v->remove()&&!v->attach(parent,"NSView"));CHECK(!v->remove());v->release();
  removeParent(parent);
  puts("AppKit editor drawing, gestures, resize and reattachment passed.");
#else
  HWND parent=CreateWindowExW(0,L"STATIC",L"Test",WS_POPUP,0,0,r.right,r.bottom,nullptr,nullptr,nullptr,nullptr);CHECK(parent);
  CHECK(!v->attach(parent,"HWND"));HWND child=GetWindow(parent,GW_CHILD);CHECK(child);
  HDC dc=CreateCompatibleDC(nullptr);BITMAPINFO info{};auto& bi=info.bmiHeader;
  bi.biSize=40;bi.biWidth=r.right;bi.biHeight=-r.bottom;bi.biPlanes=1;bi.biBitCount=32;
  void* pixels;auto bmp=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&pixels,nullptr,0);CHECK(bmp);
  auto old=SelectObject(dc,bmp);SendMessageW(child,WM_PRINTCLIENT,(WPARAM)dc,0);GdiFlush();
  FILE* f=fopen("Tine.bgra","wb");CHECK(f);fwrite(pixels,4,r.right*r.bottom,f);fclose(f);
  auto click=[&](int x,int y){SendMessageW(child,WM_LBUTTONDOWN,1,MAKELPARAM(x,y));SendMessageW(child,WM_LBUTTONUP,0,MAKELPARAM(x,y));};
  click(91,279);CHECK(ctrl->get(Key)==7./11);click(222,403);CHECK(abs(ctrl->get(Amount)-.51)<.01);
  click(754,32);CHECK(ctrl->get(Bypass)==1);click(754,32);CHECK(ctrl->get(Bypass)==0);
  auto snap=[&](const char* name){
   SendMessageW(child,WM_PRINTCLIENT,(WPARAM)dc,0);GdiFlush();
   FILE* file=fopen(name,"wb");CHECK(file);fwrite(pixels,4,r.right*r.bottom,file);fclose(file);
  };
  click(549,28);CHECK(abs(ctrl->get(Trim)-.5)<.01);ctrl->set(Trim,.75);
  ctrl->set(Custom,1);ctrl->set(Key,2./11);
  click(91,279);CHECK((int(value(Degrees,ctrl->get(Degrees)))&32)==0);
  ctrl->set(Amount,1);snap("Custom.bgra");
  ctrl->set(Custom,0);
  ctrl->set(Scale,norm(Scale,1));snap("Pentatonic.bgra");
  puts("Custom note toggle and header volume passed.");
  VstRect resized{0,0,1100,540};CHECK(!v->constrain(&resized)&&!v->resize(&resized));
  SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);v->remove();v->release();DestroyWindow(parent);
  puts("Editor attachment, draw, key, fader, bypass, scaling and removal passed.");
#endif
 }
};
double amplitude(const std::vector<float>& a,int fs,double f){
 Z sum;int n=0;
 for(int i=fs/4;i<a.size();i++,n++)sum=sum+rot(tau*i*f/fs)*a[i];
 return 2*sqrt(sum.sq())/n;
}
#ifdef __APPLE__
int runTineTests(){
#else
int main(){
#endif
 Host host;host.params();
 for(int fs:{44100,48000,96000,192000}){
  int latency=host.start(fs);
  std::vector<float> l(fs),r(fs);
  for(int i=0;i<fs;i++){l[i]=float(.42*sin(tau*i*55/fs));r[i]=float(.22*sin(tau*i*176/fs));}
  host.play(l,&r);
  double a=amplitude(l,fs,hz(36)),b=amplitude(r,fs,hz(48));
  printf("%d Hz / %d frames / %.2f ms: simultaneous 55 -> 65.41 and 176 -> 130.81 Hz, target amplitudes %.3f and %.3f\n",fs,latency,1000.*latency/fs,a,b);
  CHECK(a>.35&&b>.17);CHECK(amplitude(l,fs,55)<.04&&amplitude(r,fs,176)<.03);
  host.stop();
  host.ctrl->set(Bypass,1);latency=host.start(fs,1,1);
  std::vector<double> x(fs/4);
  for(int i=0;i<x.size();i++)x[i]=sin(tau*100*i/fs);
  auto dry=x;host.play(x);
  for(int i=0;i<x.size();i++)CHECK(x[i]==(i<latency?0:dry[i-latency]));
  host.stop();host.ctrl->set(Bypass,0);
 }
 puts("Sample-exact delayed mono 64-bit bypass passed.");
 constexpr int fs=48000;
 for(int key=0;key<12;key++){
  host.ctrl->set(Key,key/11.);host.start(fs,0,1);std::vector<float> a(fs);
  for(int i=0;i<fs;i++)a[i]=float(.5*sin(tau*i*56/fs));
  host.play(a);double target=hz(key+(key<4?36:24));
  printf("Root %s: %.2f Hz amplitude %.3f\n",notes[key],target,amplitude(a,fs,target));
  CHECK(amplitude(a,fs,target)>.45);host.stop();
 }
 host.ctrl->set(Key,2./11);host.ctrl->set(Scale,.5);
 host.start(fs,0,1);
 std::vector<float> mix(fs);
 for(int i=0;i<fs;i++)mix[i]=float(.44*sin(tau*52*i/fs)+.24*sin(tau*182*i/fs)+.09*sin(tau*6102*i/fs));
 host.play(mix);
 printf("Outputs 49, 55, F, G and unchanged 182 Hz: %.4f %.4f %.4f %.4f %.4f\n",amplitude(mix,fs,49),amplitude(mix,fs,55),amplitude(mix,fs,hz(53)),amplitude(mix,fs,hz(55)),amplitude(mix,fs,182));CHECK(amplitude(mix,fs,55)>.4&&amplitude(mix,fs,hz(53))>.2);
 CHECK(abs(amplitude(mix,fs,6102)-.09)<.003);host.stop();
 puts("D minor on one channel: concurrent 52 and 182 Hz corrected to A and F, 6102 Hz retained.");
 host.ctrl->set(Amount,0);int delay=host.start(fs,0,1);
 auto before=mix;host.play(mix);
 for(int i=delay;i<fs;i++)CHECK(mix[i]==before[i-delay]);
 puts("Zero tuning null test passed.");host.stop();host.ctrl->set(Amount,1);
 host.fresh();
 auto put=[&](int id,double n){CHECK(!host.ctrl->set(id,norm(id,n)));};
 auto tone=[&](double a,double b=0.){
  std::vector<float> x(fs);
  for(int i=0;i<fs;i++)x[i]=float(.35*sin(tau*i*a/fs)+(b?.25*sin(tau*i*b/fs):0));
  host.start(fs,0,1);host.play(x);host.stop();return x;
 };
 put(Custom,1);put(Degrees,1<<9);
 CHECK(amplitude(tone(51),fs,55)>.32);put(Key,2);
 CHECK(amplitude(tone(59),fs,hz(35))>.32);
 puts("Custom pitch mask and transposition passed.");
 host.fresh();put(Amount,0);put(Trim,-6);
 CHECK(abs(amplitude(tone(55),fs,55)-.35*pow(10.,-.3))<.006);
 host.fresh();Memory state;PreviousState previous;int bytes=0;
 previous.p[Scale]=.5;previous.p[Amount]=.91;previous.p[Trim]=.75;
 previous.p[Custom]=1;previous.p[Degrees]=norm(Degrees,0x295);previous.p[9]=1;
 CHECK(!state.write(&previous,sizeof(previous),&bytes)&&!host.c->setState(&state));
 CHECK(host.ctrl->get(Scale)==.5&&host.ctrl->get(Custom)==1&&host.ctrl->get(Amount)==.91);
 CHECK(value(Degrees,host.ctrl->get(Degrees))==0x295);
 CHECK(!host.c->getState(&state)&&state.used==sizeof(State));host.fresh();
 CHECK(!host.c->setState(&state)&&host.ctrl->get(Custom)==1);
 puts("Output gain, 1.0 and 1.1 session migration and new state recall passed.");
 host.fresh();bool seen[scaleCount]{};
 const char* intervals[]={"0","0357A","02479","07","023579A","013578A","023578A","024579A","023578B","024579B","02468A","024679B","0123456789AB"};
 for(int i:menuOrder){
  CHECK(!seen[i]);seen[i]=true;
  W name[128];double v=0;CHECK(!host.ctrl->asString(Scale,norm(Scale,i),name));
  CHECK(!host.ctrl->fromString(Scale,name,v)&&v==norm(Scale,i));
  put(Scale,i);
  for(int j=0;j<12;j++)CHECK(inScale(j,i)==bool(strchr(intervals[i],"0123456789AB"[j])));
  double f=hz(35.84);
  CHECK(amplitude(tone(f),fs,hz(36))>.29);
 }
 puts("All 13 scale names, intervals and audio checks passed.");
 host.fresh();put(Key,2);put(Scale,6);
 host.start(fs,0,1);std::vector<float> loop(fs*2);
 std::mt19937 rng(89);double phase=0;
 for(int i=0;i<loop.size();i++){
  int step=i/12000;double t=(i%12000)/double(fs),n=double(rng())/2147483648.-1;
  double f=step%4==2?179:step==3?125:52;
  phase+=tau*(f+85*exp(-t*60))/fs;
  loop[i]=float((step==1||step==5?.28*n*exp(-t*71):(.65*sin(phase)+n*(step%4==2?.52:.12))*exp(-t*(step%4==2?18:12))));
 }
 host.play(loop);
#ifdef __APPLE__
 withPanelPool([](void* p){static_cast<Host*>(p)->editor();},&host);
#else
 host.editor();
#endif
 host.stop();puts("Passed.");return 0;
}

