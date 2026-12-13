#pragma once
#include "../palette.h"
#include "surface.h"
struct Art {
 void box(int x,int y,int w,int h,Tint c){rectangle(x,y,w,h,c);}
 void stroke(int x,int y,int X,int Y,Tint c,float size=1.f){segment(x,y,X,Y,c,size);}
 void power(Tint c){arc(736,25,15,15,-55,290,c,1.8f);}
 void label(int x,int y,int w,int h,const wchar_t* s,float size,Tint c=paper,int align=0,bool mono=false){
  lettering(x,y,w,h,s,size,c,align,mono);
 }
 void tag(int x,int y,const wchar_t* s){label(x,y,190,20,s,12,dim,0,true);}
 void logo(){
  constexpr float p=4.8f;
  stroke(34,17,34,38,paper,p);arc(34,31,14,14,180,-91,paper,p);
  stroke(41,45,45,45,paper,p);stroke(28,26,45,26,paper,p);
  stroke(52,24,52,47,paper,p);box(49,15,6,5,paper);
  stroke(62,24,62,47,paper,p);arc(62,26,17,17,180,180,paper,p);
  stroke(79,34,79,47,paper,p);arc(87,26,19,19,44,316,paper,p);stroke(87,35,108,35,paper,p);
 }
};
struct Editor final:View,TineSurface {
 std::atomic<U> refs{1};
 Plugin* plug;
 void* native=nullptr;
 int w=Width,h=Height,drag=-1,hover=-1,fromX=0;
 bool fine=false;
 double fromValue=0;
 explicit Editor(Plugin* p):plug(p){p->addRef();}
 ~Editor(){remove();plug->release();}
 I query(const void* id,void** out)override{
  if(!out)return invalid;
  *out=nullptr;
  if(!eq(id,unknown)&&!eq(id,viewId))return missing;
  *out=static_cast<View*>(this);addRef();return ok;
 }
 U addRef()override{return ++refs;}
 U release()override{U n=--refs;if(!n)delete this;return n;}
 I platform(const char* type)override{return type&&!strcmp(type,"NSView")?ok:no;}
 I attach(void* parent,const char* type)override{
  if(!parent||native||platform(type))return no;
  native=attachPanel(this,parent,w,h);
  return native?ok:no;
 }
 void stop(){
  if(drag<0)return;
  int id=drag;drag=-1;
  if(plug->host)plug->host->end(id);
 }
 I remove()override{
  stop();if(native){auto v=native;native=nullptr;detachPanel(v);}
  return ok;
 }
 I wheel(float)override{return no;}
 I keyDown(W,short,short)override{return no;}
 I keyUp(W,short,short)override{return no;}
 I size(VstRect* r)override{if(!r)return invalid;*r={0,0,w,h};return ok;}
 I resize(VstRect* r)override{
  if(!r||r->right<=r->left||r->bottom<=r->top)return invalid;
  w=r->right-r->left;h=r->bottom-r->top;
  if(native)sizePanel(native,w,h);
  return ok;
 }
 I focus(Bool)override{return ok;}
 I frame(Unknown*)override{return ok;}
 I canResize()override{return ok;}
 I constrain(VstRect* r)override{
  if(!r)return invalid;
  int width=clamp(r->right-r->left,675,1688);
  r->right=r->left+width;r->bottom=r->top+int(round(width*double(Height)/Width));return ok;
 }
 void capture(){} // AppKit sends all drags to the view that received mouseDown.
 bool fineMove(){return fine;}
 void chooseScale(){
  auto s=plug->snapshot();
  showList(native,false,scales,menuOrder,scaleCount,s.mask?scaleCount:s.scale);
 }
 void chooseKey(){showList(native,true,notes,nullptr,12,plug->snapshot().key);}
 void selected(bool key,int index)override{
  if(key)plug->gesture(Key,norm(Key,index));
  else if(index==scaleCount)plug->gesture(Custom,1);
  else{plug->gesture(Scale,norm(Scale,index));plug->gesture(Custom,0);}
 }
 void render()override{Art a;a.box(0,0,Width,Height,bg);drawPanel(a);}
 void pointer(int kind,int x,int y,bool shift)override{
  addRef();fine=shift;hover=kind==Leave?-1:hit(x,y);
  if(kind==Press||kind==DoublePress){stop();press(x,y,kind==DoublePress);}
  else if(kind==Drag)move(x);
  else if(kind==Release)stop();
  release();
 }
#include "../layout.h"
};
View* Plugin::view(const char* type){
 return type&&!strcmp(type,"editor")?new(std::nothrow) Editor(this):nullptr;
}
