#pragma once
#include <objidl.h>
#include <gdiplus.h>
#include <windowsx.h>
#include <string>
#pragma comment(lib,"gdiplus.lib")
#pragma comment(lib,"user32.lib")
#pragma comment(lib,"gdi32.lib")
#include "palette.h"
struct Art {
 Gdiplus::Graphics g;
 Gdiplus::FontFamily sans{L"Bahnschrift"},mono{L"Cascadia Mono"},fallback{L"Consolas"};
 Art(HDC dc,int w,int h):g(dc){
  g.ScaleTransform(float(w)/Width,float(h)/Height);
  g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
  g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
  g.Clear(Gdiplus::Color(bg));
 }
 void box(int x,int y,int w,int h,Tint co){
  Gdiplus::SolidBrush b(co);g.FillRectangle(&b,x,y,w,h);
 }
 void stroke(int x,int y,int X,int Y,Tint co,float width=1){
  Gdiplus::Pen p(co,width);g.DrawLine(&p,x,y,X,Y);
 }
 void label(int x,int y,int w,int h,const wchar_t* s,float size,Tint co=paper,int align=0,bool tech=false){
  auto& family=tech?(mono.IsAvailable()?mono:fallback):sans;
  Gdiplus::Font f(family.IsAvailable()?&family:Gdiplus::FontFamily::GenericSansSerif(),size,0,Gdiplus::UnitPixel);
  Gdiplus::StringFormat fmt(Gdiplus::StringFormat::GenericTypographic());
  fmt.SetAlignment(Gdiplus::StringAlignment(align));fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
  fmt.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap|Gdiplus::StringFormatFlagsNoClip);
  Gdiplus::SolidBrush brush(co);g.DrawString(s,-1,&f,Gdiplus::RectF(float(x),float(y),float(w),float(h)),&fmt,&brush);
 }
 void tag(int x,int y,const W* s){label(x,y,190,20,s,12,dim,0,true);}
 void power(Tint c){Gdiplus::Pen p(c,1.8f);g.DrawArc(&p,736,25,15,15,-55.f,290.f);}
 void logo(){
  Gdiplus::Pen p(paper,4.8f);
  g.DrawLine(&p,34,17,34,38);g.DrawArc(&p,34,31,14,14,180.f,-91.f);g.DrawLine(&p,41,45,45,45);
  g.DrawLine(&p,28,26,45,26);g.DrawLine(&p,52,24,52,47);box(49,15,6,5,paper);
  g.DrawLine(&p,62,24,62,47);g.DrawArc(&p,62,26,17,17,180.f,180.f);
  g.DrawLine(&p,79,34,79,47);g.DrawArc(&p,87,26,19,19,44.f,316.f);g.DrawLine(&p,87,35,108,35);
 }
};
struct Editor:View {
 long refs=1;Plugin* plug;HWND win=nullptr;WNDPROC original=nullptr;
 ULONG_PTR token=0;int w=Width,h=Height,drag=-1,hover=-1,fromX=0;double fromValue=0;
 Editor(Plugin* p):plug(p){
  p->addRef();Gdiplus::GdiplusStartupInput args;
  Gdiplus::GdiplusStartup(&token,&args,nullptr);
 }
 ~Editor(){remove();if(token)Gdiplus::GdiplusShutdown(token);plug->release();}
 I query(const void* id,void** p)override{
  if(!p)return invalid;*p=nullptr;
  if(eq(id,viewId)||eq(id,unknown)){*p=this;addRef();return ok;}return missing;
 }
 U addRef()override{return InterlockedIncrement(&refs);}
 U release()override{auto r=InterlockedDecrement(&refs);if(!r)delete this;return r;}
 I platform(const char* k)override{return k&&!strcmp(k,"HWND")?ok:no;}
 I attach(void* parent,const char* k)override{
  if(!token||!parent||win||platform(k))return no;
  win=CreateWindowExW(0,L"STATIC",L"Tine",WS_CHILD|WS_CLIPSIBLINGS|SS_NOTIFY,0,0,w,h,(HWND)parent,nullptr,instance,nullptr);
  if(!win)return no;
  SetWindowLongPtrW(win,GWLP_USERDATA,(LONG_PTR)this);
  original=(WNDPROC)SetWindowLongPtrW(win,GWLP_WNDPROC,(LONG_PTR)proc);
  ShowWindow(win,SW_SHOW);SetTimer(win,845,40,nullptr);return ok;
 }
 void stop(){if(drag<0)return;int id=drag;drag=-1;if(GetCapture()==win)ReleaseCapture();if(plug->host)plug->host->end(id);}
 I remove()override{if(win){stop();KillTimer(win,845);DestroyWindow(win);win=nullptr;}return ok;}
 I wheel(float)override{return no;}
 I keyDown(W,short,short)override{return no;}
 I keyUp(W,short,short)override{return no;}
 I size(VstRect* r)override{if(!r)return invalid;*r={0,0,w,h};return ok;}
 I resize(VstRect* r)override{if(!r||r->right<=r->left||r->bottom<=r->top)return invalid;
  w=r->right-r->left;h=r->bottom-r->top;if(win)MoveWindow(win,0,0,w,h,TRUE);return ok;}
 I focus(Bool)override{return ok;}I frame(Unknown*)override{return ok;}
 I canResize()override{return ok;}
 I constrain(VstRect* r)override{if(!r)return invalid;int x=clamp(r->right-r->left,675,1688);
  r->right=r->left+x;r->bottom=r->top+int(round(x*double(Height)/Width));return ok;}
#include "layout.h"
int pickMenu(HMENU menu,int x,int y){
 POINT pt={x*w/Width,y*h/Height};ClientToScreen(win,&pt);
 int v=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,win,nullptr);
 DestroyMenu(menu);return v;
}
 void chooseScale(){
  HMENU menu=CreatePopupMenu();W name[128];
  bool custom=plug->get(Custom)>.5;
  int current=int(value(Scale,plug->get(Scale)));
  for(int i:menuOrder){
   wide(name,scales[i]);
   AppendMenuW(menu,!custom&&i==current?MF_CHECKED:MF_STRING,i+1,name);
  }
  AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
  AppendMenuW(menu,custom?MF_CHECKED:MF_STRING,scaleCount+1,L"Custom");
  int choice=pickMenu(menu,148,173)-1;
  if(choice<0)return;
  if(choice==scaleCount)plug->gesture(Custom,1);
  else{plug->gesture(Scale,norm(Scale,choice));plug->gesture(Custom,0);}
 }
 void draw(HDC dc){Art a(dc,w,h);drawPanel(a);}
 void capture(){SetCapture(win);}
 bool fineMove(){return GetKeyState(VK_SHIFT)<0;}
 void chooseKey(){
  HMENU menu=CreatePopupMenu();W b[128];
  for(int i=0;i<12;i++){
   wide(b,notes[i]);AppendMenuW(menu,value(Key,plug->get(Key))==i?MF_CHECKED:0,i+1,b);
  }
  int choice=pickMenu(menu,30,175)-1;
  if(choice>=0)plug->gesture(Key,norm(Key,choice));
 }
 void paint(){
  PAINTSTRUCT ps;HDC dc=BeginPaint(win,&ps),mem=CreateCompatibleDC(dc);
  HBITMAP image=CreateCompatibleBitmap(dc,w,h);auto old=SelectObject(mem,image);
  draw(mem);BitBlt(dc,0,0,w,h,mem,0,0,SRCCOPY);SelectObject(mem,old);
  DeleteObject(image);DeleteDC(mem);EndPaint(win,&ps);
 }
 static LRESULT CALLBACK proc(HWND wnd,UINT msg,WPARAM a,LPARAM b){
  auto* e=(Editor*)GetWindowLongPtrW(wnd,GWLP_USERDATA);if(!e)return DefWindowProcW(wnd,msg,a,b);
  int x=GET_X_LPARAM(b)*Width/e->w,y=GET_Y_LPARAM(b)*Height/e->h;
  switch(msg){
   case WM_PRINTCLIENT:if(a)e->draw((HDC)a);return 0;
   case WM_PAINT:e->paint();return 0;case WM_ERASEBKGND:return 1;
   case WM_TIMER:if(a==845)InvalidateRect(wnd,nullptr,FALSE);return 0;
   case WM_LBUTTONDOWN:case WM_LBUTTONDBLCLK:e->press(x,y,msg==WM_LBUTTONDBLCLK);InvalidateRect(wnd,nullptr,FALSE);return 0;
   case WM_MOUSEMOVE:{
    e->hover=e->hit(x,y);if(e->drag>=0)e->move(x);
    TRACKMOUSEEVENT ev={sizeof(ev),TME_LEAVE,wnd,0};TrackMouseEvent(&ev);
    SetCursor(LoadCursorW(nullptr,MAKEINTRESOURCEW(e->hover>=0?32649:32512)));return 0;
   }
   case WM_MOUSELEAVE:e->hover=-1;return 0;
   case WM_LBUTTONUP:case WM_CAPTURECHANGED:e->stop();return 0;
   case WM_NCDESTROY:e->win=nullptr;break;
  }
  return CallWindowProcW(e->original,wnd,msg,a,b);
 }
};
View* Plugin::view(const char* kind){return kind&&!strcmp(kind,"editor")?new(std::nothrow) Editor(this):nullptr;}
