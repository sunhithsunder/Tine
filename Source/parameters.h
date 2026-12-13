#pragma once
enum {Key,Scale,Amount,Sense,Trim,Bypass,Custom,Degrees,Count};
const char* const notes[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
// Preserve normalized values 0, .25, .50, .75, 1 in older projects and automation.
constexpr const char* scales[]={
 "Root","Minor pentatonic","Major pentatonic","Root + 5th","Dorian","Phrygian",
 "Minor","Mixolydian","Harmonic minor","Major","Whole tone","Lydian","Chromatic"
};
constexpr int masks[]={1,0x4a9,0x295,129,0x6ad,0x5ab,0x5ad,0x6b5,0x9ad,0xab5,0x555,0xad5,4095};
constexpr int menuOrder[]={0,3,9,6,2,1,4,5,11,7,8,10,12};
constexpr int scaleCount=sizeof(masks)/sizeof(*masks);
static_assert(scaleCount==sizeof(scales)/sizeof(*scales)&&scaleCount==sizeof(menuOrder)/sizeof(int));
const char* const sounds[]={"Listening","Low tone","Sub tone","Tonal","Tone + noise","Bright hit","Bright tail","Unclear"};
struct Parameter {const char* name;double lo,hi,init;int steps;const char* unit;};
inline constexpr Parameter spec[Count]={{"Key",0,11,0,11,""},{"Scale",0,scaleCount-1,0,scaleCount-1,""},{"Tuning",0,100,100,0,"%"},
  {"Sensitivity",0,100,55,0,"%"},{"Output",-18,6,0,0,"dB"},{"Bypass",0,1,0,1,""},
  {"Custom scale",0,1,0,1,""},{"Scale intervals",1,4095,0x5ad,4094,""}};
inline double value(int i,double v){
 auto p=spec[i];double x=p.lo+v*(p.hi-p.lo);return p.steps?round(x):x;
}
inline double norm(int i,double x){auto p=spec[i];return clamp((x-p.lo)/(p.hi-p.lo),0.,1.);}
struct Settings {
 int key=0,scale=0;float amount=1,sense=.55f,gain=1;bool bypass=false;
 int mask=0;
};
struct LegacyState {uint32_t tag=0x31454e54,version=1;double p[6];};
struct PreviousState {uint32_t tag=0x31454e54,version=2;double p[58];uint32_t retired[16];};
struct State {uint32_t tag=0x31454e54,version=3;double p[Count];};
