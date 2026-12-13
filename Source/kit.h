#pragma once
#include <memory>

// Only measured pitch, spectral class and adjustments go into the session.
// Audio excerpts are transient, non-persistent and owned by the audio thread.
constexpr int Slots=16, SampleCapacity=32000;
enum {Key,Scale,Amount,Sense,Trim,Bypass,Custom,Degrees,Hold,Manual,FirstSlot,Count=FirstSlot+Slots*3};
constexpr int route(int i){return FirstSlot+3*i;}
constexpr int fine(int i){return route(i)+1;}
constexpr int tagId(int i){return route(i)+2;}
enum {Follow=0,Untuned=1,Relative=2,FirstNote=3,MinMidi=19,MaxMidi=93};
const char* const tags[]={"Measured","Kick","Snare","Tom","Low tom","High tom","Hi-hat","Open hat","Cymbal","Ride","Crash","Clap","Rim","Shaker","Sub","Percussion"};
const char* const notes[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
const char* const scales[]={"Root","Root + 5th","Minor","Major","Chromatic"};
const char* const sounds[]={"Listening","Low tone","Sub tone","Tonal","Tone + noise","Bright hit","Bright tail","Unclear"};
struct Parameter {const char* name;double lo,hi,init;int steps;const char* unit;};
struct Parameters {
 Parameter items[Count]={{"Key",0,11,0,11,""},{"Scale",0,4,0,4,""},{"Tuning",0,100,100,0,"%"},
  {"Sensitivity",0,100,55,0,"%"},{"Output",-18,6,0,0,"dB"},{"Bypass",0,1,0,1,""},
  {"Custom scale",0,1,0,1,""},{"Scale intervals",1,4095,0x5ad,4094,""},
  {"Hold kit",0,1,0,1,""},{"Manual only",0,1,0,1,""}};
 char names[Slots][3][32]{};
 Parameters(){
  for(int i=0;i<Slots;i++){
   auto& n=names[i];
   snprintf(n[0],32,"Hit %02d target",i+1);snprintf(n[1],32,"Hit %02d cents",i+1);
   snprintf(n[2],32,"Hit %02d label",i+1);
   items[route(i)]={n[0],0,FirstNote+MaxMidi-MinMidi,0,FirstNote+MaxMidi-MinMidi,""};
   items[fine(i)]={n[1],-1200,1200,0,0,"ct"};
   items[tagId(i)]={n[2],0,15,0,15,""};
  }
 }
 const Parameter& operator[](int i)const{return items[i];}
};
inline const Parameters spec;
inline double value(int i,double v){
 auto p=spec[i];double x=p.lo+v*(p.hi-p.lo);return p.steps?round(x):x;
}
inline double norm(int i,double x){auto p=spec[i];return clamp((x-p.lo)/(p.hi-p.lo),0.,1.);}
struct Rule {int mode=0,cents=0,label=0;};
struct Settings {
 int key=0,scale=0;float amount=1,sense=.55f,gain=1;bool bypass=false;
 int mask=0;bool hold=false,manual=false;
 Rule rule[Slots]{};
};
struct Signature {
 // Low 14 bits are tenths of a Hz. Texture 0/1 = tone / tone with noise.
 // Texture 2/3 = bright / unresolved. No frequency is guessed for these.
 static unsigned make(double f,int texture,int colour=0){
  return unsigned(round(f*10))|(unsigned(texture)<<14)|(unsigned(colour)<<16);
 }
 static int texture(unsigned k){return (k>>14)&3;}
 static double freq(unsigned k){return .1*(k&16383);}
 static bool valid(unsigned k){
  if(!k)return true;
  if(texture(k)>=2)return !(k&16383)&&(k>>16)<=15;
  return !(k>>16)&&freq(k)>=25&&freq(k)<=900;
 }
 static const char* describe(unsigned k){
  switch(texture(k)){
   case 0:return freq(k)<80?"Low tone":"Tonal";
   case 1:return "Tone + noise";
   case 2:return "Bright hit";
   default:return "Unclear";
  }
 }
};
struct Kit {
 struct Row {
  std::atomic<int> hint{0};
  std::atomic<unsigned> key{0},hits{0},length{0};
  std::atomic<float> level[40]{};
 };
 Row row[Slots];
 std::atomic<int> request{-1},playing{-1},last{-1};
 std::atomic<unsigned> epoch{1},overflow{0};
 // Stereo dry material is used for auditioning the hit, never as a trigger.
 struct Clip {float left[SampleCapacity],right[SampleCapacity];};
 std::unique_ptr<Clip[]> clips{new(std::nothrow) Clip[Slots+1]};
 int recording=0,assigned[2]={-1,-1},num=0,listen=-1,position=0;
 unsigned revision=0;
 void invalidate(){
  epoch.fetch_add(1);request=-1;last=-1;overflow=0;
  for(auto& r:row){r.key=0;r.hits=0;r.length=0;r.hint=0;}
 }
 void transport(){
  listen=-1;playing=-1;request=-1;num=recording=0;last=-1;
 }
 void sync(){
  unsigned current=epoch.load();
  if(revision!=current){revision=current;transport();}
 }
 int match(double f,int texture,int colour=0)const{
  int best=-1;double distance=1.;
  for(int i=0;i<Slots;i++){
   unsigned k=row[i].key.load();if(!k||Signature::texture(k)!=texture)continue;
   if(!f){if((k>>16)==unsigned(colour))return i;continue;}
   double ref=Signature::freq(k),d=abs(f-ref)/max(.45,ref*.037);
   if(d<distance){best=i;distance=d;}
  }
  return best;
 }
 int capture(double f,int texture,int colour,bool hold){
  if(f&&(!(f>=25&&f<=900)))return -1;
  int i=match(f,texture,colour);
  if(i<0&&!hold){
   for(int j=0;j<Slots;j++)if(!row[j].key.load()){
    i=j;row[j].key=Signature::make(f,texture,colour);break;
   }
   if(i<0)overflow=1;
  }
  if(i>=0){
   for(int j=0;j<num;j++)if(assigned[j]==i)return i;
   row[i].hits.fetch_add(1);last=i;
   if(!row[i].length&&num<2)assigned[num++]=i;
  }
  return i;
 }
 void finish(){
  if(clips&&recording>0)for(int j=0;j<num;j++){
   int i=assigned[j];auto& r=row[i];
   if(r.length||!r.key)continue;
   auto& dst=clips[i];auto& src=clips[Slots];
   float hi[40]{};
   for(int n=0;n<recording;n++){
    dst.left[n]=src.left[n];dst.right[n]=src.right[n];
    int col=n*40/recording;
    hi[col]=max(hi[col],max(abs(src.left[n]),abs(src.right[n])));
   }
   for(int a=0;a<40;a++)r.level[a]=hi[a];
   r.length=recording;
  }
  num=recording=0;
 }
 void record(double l,double r,int limit){
  if(!clips||recording>=limit)return;
  clips[Slots].left[recording]=float(l);clips[Slots].right[recording]=float(r);
  ++recording;
  if(recording==limit)finish();
 }
 void startPreview(){
  int i=request.exchange(-1);
  if(i>=0&&i<Slots&&clips&&row[i].length){
   listen=i;position=0;playing=i;
  }
 }
 void preview(double& l,double& r,double gain,double fs){
  if(listen<0)return;
  int n=int(row[listen].length.load());
  if(position>=n){listen=-1;playing=-1;return;}
  double fade=clamp(min(position+1,n-position)/(.0015*fs),0.,1.);
  const auto& c=clips[listen];
  l+=(c.left[position]*gain-l)*fade;r+=(c.right[position]*gain-r)*fade;
  ++position;
 }
};
struct LegacyState {uint32_t tag=0x31454e54,version=1;double p[6];};
struct State {uint32_t tag=0x31454e54,version=2;double p[Count];uint32_t rows[Slots];};
