#pragma once
// 64-bit Windows and macOS ABI subset for a single-component VST3 plug-in.
#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <wchar.h>
#if defined(_WIN32)
#include <intrin.h>
#elif defined(__x86_64__)
#include <xmmintrin.h>
#endif
typedef int32_t I; typedef uint32_t U; typedef int64_t L; typedef uint64_t Mask;
typedef unsigned char Bool;
#if defined(__APPLE__)
// macOS uses UTF-16 for VST strings and the canonical, big-endian UID layout.
typedef char16_t W;
constexpr I ok=0,no=1,missing=-1,invalid=2;
struct Id {unsigned char bytes[16];};
#define TINE_WORD(x) ((x)>>24),(((x)>>16)&255),(((x)>>8)&255),((x)&255)
#define ID(a,b,c,d) {{TINE_WORD(a),TINE_WORD(b),TINE_WORD(c),TINE_WORD(d)}}
#else
typedef wchar_t W;
constexpr I ok=0,no=1,missing=(I)0x80004002,invalid=(I)0x80070057;
struct Id {U a; unsigned short b,c; unsigned char d[8];};
#define ID(a,b,c,d) {a,(b)>>16,(b)&65535,{(c)>>24,((c)>>16)&255,((c)>>8)&255,(c)&255,(d)>>24,((d)>>16)&255,((d)>>8)&255,(d)&255}}
#endif
static_assert(sizeof(Id)==16 && sizeof(W)==2);
const Id unknown=ID(0,0,0xc0000000,0x46),
 f1=ID(0x7A4D811C,0x52114A1F,0xAED9D2EE,0x0B43BF9F),
 f2=ID(0x0007B650,0xF24B4C0B,0xA464EDB9,0xF00B2ABB),
 baseId=ID(0x22888DDB,0x156E45AE,0x8358B348,0x08190625),
 compId=ID(0xE831FF31,0xF2D54301,0x928EBBEE,0x25697802),
 audioId=ID(0x42043F99,0xB7DA453C,0xA569E79D,0x9AAEC33D),
 ctrlId=ID(0xDCD7BBE3,0x7742448D,0xA874AACC,0x979C759E),
 viewId=ID(0x5BC32507,0xD06049EA,0xA6151B52,0x2B755B29);
const Id classId=ID(0x9DA0190C,0x437646A7,0x84982702,0xCB841B53);
#define PRODUCT "Tine"
#define CATEGORY "Fx|Pitch Shift"
inline bool eq(const void* a,const Id& b){return a && !memcmp(a,&b,16);}
struct Unknown {virtual I query(const void*,void**)=0;virtual U addRef()=0;virtual U release()=0;};
struct FactoryInfo {char vendor[64],url[256],email[128]; I flags;};
struct ClassInfo {Id id; I cardinality; char category[32],name[64];};
struct Class2 {ClassInfo info; U flags; char sub[128],vendor[64],version[64],sdk[64];};
struct Factory:Unknown{virtual I info(FactoryInfo*)=0;virtual I count()=0;virtual I identify(I,ClassInfo*)=0;virtual I create(const void*,const void*,void**)=0;virtual I identify2(I,Class2*)=0;};
struct Stream:Unknown{virtual I read(void*,I,I*)=0;virtual I write(void*,I,I*)=0;virtual I seek(L,I,L*)=0;virtual I tell(L*)=0;};
struct Base:Unknown{virtual I init(Unknown*)=0;virtual I terminate()=0;};
struct BusInfo {I media,dir,channels;W name[128];I type;U flags;};
struct Component:Base{
 virtual I controllerId(void*)=0; virtual I io(I)=0; virtual I buses(I,I)=0;
 virtual I bus(I,I,I,BusInfo&)=0;virtual I routing(void*,void*)=0;
 virtual I activate(I,I,I,Bool)=0;virtual I active(Bool)=0;
 virtual I setState(Stream*)=0;virtual I getState(Stream*)=0;
};
struct Setup{I mode,size,maxBlock;double rate;};
struct Buffers{I channels;Mask silent;union{float** f;double** d;};};
struct Queue:Unknown{virtual U param()=0;virtual I count()=0;virtual I point(I,I&,double&)=0;};
struct Changes:Unknown{virtual I count()=0;virtual Queue* queue(I)=0;};
struct Event {I bus,offset;double ppq;unsigned short flags,type;union {struct{short channel,pitch;float tuning,velocity;I length,id;} on;struct{short channel,pitch;float velocity;I id;float tuning;}off;Mask padding[12];};};
struct Events:Unknown{virtual I count()=0;virtual I event(I,Event&)=0;};
struct Context {U flags;double rate;L samples,system,continuous;double beats,bar,start,end,bpm;};
struct Data {I mode,size,n,ni,no;Buffers *in,*out;Changes *automation,*report;Events *midi,*send;Context* context;};
struct Processor:Unknown{
 virtual I arrange(Mask*,I,Mask*,I)=0;virtual I arrangement(I,I,Mask&)=0;virtual I supported(I)=0;
 virtual U latency()=0;virtual I setup(Setup&)=0;virtual I running(Bool)=0;virtual I process(Data&)=0;virtual U tail()=0;
};
struct Handler:Unknown{virtual I begin(U)=0;virtual I perform(U,double)=0;virtual I end(U)=0;virtual I restart(I)=0;};
struct ParamInfo {U id; W title[128],shortName[128],units[128]; I steps;double def;I unit,flags;};
struct VstRect {I left,top,right,bottom;};
struct View:Unknown{
 virtual I platform(const char*)=0;virtual I attach(void*,const char*)=0;virtual I remove()=0;
 virtual I wheel(float)=0;virtual I keyDown(W,short,short)=0;virtual I keyUp(W,short,short)=0;
 virtual I size(VstRect*)=0;virtual I resize(VstRect*)=0;virtual I focus(Bool)=0;
 virtual I frame(Unknown*)=0;virtual I canResize()=0;virtual I constrain(VstRect*)=0;
};
struct Controller:Base{
 virtual I componentState(Stream*)=0;virtual I setState(Stream*)=0;virtual I getState(Stream*)=0;
 virtual I params()=0;virtual I paramInfo(I,ParamInfo&)=0;virtual I asString(U,double,W*)=0;
 virtual I fromString(U,W*,double&)=0;virtual double plain(U,double)=0;virtual double normalized(U,double)=0;
 virtual double get(U)=0;virtual I set(U,double)=0;virtual I handler(Handler*)=0;virtual View* view(const char*)=0;
};
static_assert(sizeof(ParamInfo)==792 && sizeof(BusInfo)==276 && sizeof(Data)==80 && sizeof(Class2)==440,"64-bit ABI");

