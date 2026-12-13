#pragma once
// Keep AppKit and the host's VST types in separate translation units.
struct TineSurface {
 virtual void render()=0;
 virtual void pointer(int kind,int x,int y,bool fine)=0;
 virtual void selected(bool key,int index)=0;
};
enum {Hover,Press,DoublePress,Drag,Release,Leave};
void* attachPanel(TineSurface* owner,void* parent,int w,int h);
void detachPanel(void* view);
void sizePanel(void* view,int w,int h);
void showList(void* view,bool key,const char* const* titles,const int* order,int count,int selected);
void rectangle(int x,int y,int w,int h,unsigned color);
void segment(int x,int y,int x2,int y2,unsigned color,float width);
void arc(int x,int y,int w,int h,double start,double extent,unsigned color,float width);
void lettering(int x,int y,int w,int h,const wchar_t* str,float size,unsigned color,int align,bool mono);
