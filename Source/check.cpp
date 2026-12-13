#define NOMINMAX
#include <windows.h>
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
 HMODULE dll;Factory* factory;Component* c;Processor* p;Controller* ctrl;
 Host(){
  dll=LoadLibraryW(L".\\Tine.vst3");CHECK(dll);
  auto get=(Factory*(*)())GetProcAddress(dll,"GetPluginFactory");CHECK(get);
  CHECK(((bool(*)())GetProcAddress(dll,"InitDll"))());
  factory=get();CHECK(factory->count()==1);Class2 info;
  CHECK(!factory->identify2(0,&info));printf("%s  %s  %s\n",info.info.name,info.version,info.sub);
  CHECK(!factory->create(&info.info.id,&compId,(void**)&c));CHECK(!c->init(nullptr));
  CHECK(!c->query(&audioId,(void**)&p));CHECK(!c->query(&ctrlId,(void**)&ctrl));
 }
 ~Host(){
  ctrl->release();p->release();c->terminate();c->release();factory->release();
  ((bool(*)())GetProcAddress(dll,"ExitDll"))();FreeLibrary(dll);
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
  for(auto x:a)CHECK(isfinite(x)&&fabs(x)<3);
 }
 void fresh(){
  Memory m;LegacyState t;
  for(int i=0;i<6;i++)t.p[i]=norm(i,spec[i].init);
  int bytes=0;CHECK(!m.write(&t,sizeof(t),&bytes));CHECK(!c->setState(&m));
  CHECK(ctrl->get(Custom)==0&&ctrl->get(Manual)==0);
 }
 void editor(){
  View* v=ctrl->view("editor");CHECK(v);Rect r;CHECK(!v->size(&r));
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
  click(282,33);
  click(642,174);CHECK(ctrl->get(route(0))==norm(route(0),Relative));
  SendMessageW(child,WM_LBUTTONDOWN,1,MAKELPARAM(642,174));
  SendMessageW(child,WM_MOUSEMOVE,1,MAKELPARAM(655,174));
  SendMessageW(child,WM_LBUTTONUP,0,MAKELPARAM(655,174));
  CHECK(abs(value(fine(0),ctrl->get(fine(0)))-130)<1.);
  ctrl->set(tagId(0),norm(tagId(0),1));ctrl->set(fine(0),.5);
  ctrl->set(route(0),norm(route(0),FirstNote+33-MinMidi));
  ctrl->set(route(2),norm(route(2),Relative));ctrl->set(fine(2),norm(fine(2),-65));
  ctrl->set(tagId(2),norm(tagId(2),2));
  SendMessageW(child,WM_MOUSELEAVE,0,0);snap("Kit.bgra");
  click(45,174);std::vector<float> clip(9000);play(clip);
  CHECK(*std::max_element(clip.begin(),clip.end())>.15f);
  puts("Custom note toggle, volume, kit tab, relative pitch gesture and recorded audio preview passed.");
  click(731,96);CHECK(ctrl->get(Manual)==1);click(601,96);CHECK(ctrl->get(Manual)==0);
  click(159,30);ctrl->set(Custom,0);
  Rect resized{0,0,1100,540};CHECK(!v->constrain(&resized)&&!v->resize(&resized));
  SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);v->remove();v->release();DestroyWindow(parent);
  puts("Editor attachment, draw, key, fader, bypass, scaling and removal passed.");
 }
};
double amplitude(const std::vector<float>& a,int fs,double f){
 Z sum;int n=0;
 for(int i=fs/4;i<a.size();i++,n++)sum=sum+rot(tau*i*f/fs)*a[i];
 return 2*sqrt(sum.sq())/n;
}
int main(){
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
 host.fresh();put(Manual,1);
 auto dryMix=tone(55,175);
 CHECK(amplitude(dryMix,fs,55)>.32&&amplitude(dryMix,fs,175)>.22);
 Memory kitState;CHECK(!host.c->getState(&kitState));
 State t;memcpy(&t,kitState.data,sizeof t);
 for(unsigned id:t.rows)if(id)printf("Learned %.1f Hz %s\n",Signature::freq(id),Signature::describe(id));
 CHECK(abs(Signature::freq(t.rows[0])-55)<1&&abs(Signature::freq(t.rows[1])-175)<1&&!t.rows[2]);
 put(route(0),FirstNote+36-MinMidi);put(Hold,1);put(tagId(0),1);
 auto editMix=tone(55,175);
 CHECK(amplitude(editMix,fs,hz(36))>.32&&amplitude(editMix,fs,175)>.22);
 put(route(1),Relative);put(fine(1),200);
 CHECK(!host.c->getState(&kitState));host.fresh();
 CHECK(!host.c->setState(&kitState));
 auto restored=tone(55,175);
 CHECK(amplitude(restored,fs,hz(36))>.32&&amplitude(restored,fs,175*exp2(2./12))>.22);
 CHECK(host.ctrl->get(tagId(0))==norm(tagId(0),1));
 put(route(0),Untuned);put(route(1),Untuned);
 CHECK(amplitude(tone(55,175),fs,55)>.32);
 put(Trim,-6);CHECK(abs(amplitude(tone(55),fs,55)-.35*pow(10.,-.3))<.006);
 puts("Two co-occurring pitches, manual-only, isolated note override, offset, dry, gain, 1.0 migration and kit recall passed.");
 host.fresh();tone(0);CHECK(!host.c->getState(&kitState));memcpy(&t,kitState.data,sizeof t);
 CHECK(!t.rows[0]);puts("Silence produced no rows.");
 host.fresh();put(Manual,1);
 auto top=tone(6000);CHECK(!host.c->getState(&kitState));memcpy(&t,kitState.data,sizeof t);
 CHECK(Signature::texture(t.rows[0])==2&&Signature::freq(t.rows[0])==0);
 put(route(0),Relative);put(fine(0),-1200);
 auto moved=tone(6000);
 CHECK(amplitude(moved,fs,3000)>.11&&amplitude(top,fs,6000)>.3);
 puts("Bright hit left unpitched, then high band shifted down one octave by hand.");
 host.fresh();put(Key,2);put(Scale,2);
 host.start(fs,0,1);std::vector<float> loop(fs*2);
 std::mt19937 rng(89);double phase=0;
 for(int i=0;i<loop.size();i++){
  int step=i/12000;double t=(i%12000)/double(fs),n=double(rng())/2147483648.-1;
  double f=step%4==2?179:step==3?125:52;
  phase+=tau*(f+85*exp(-t*60))/fs;
  loop[i]=float((step==1||step==5?.28*n*exp(-t*71):(.65*sin(phase)+n*(step%4==2?.52:.12))*exp(-t*(step%4==2?18:12))));
 }
 host.play(loop);host.editor();host.stop();puts("Passed.");return 0;
}

