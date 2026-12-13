#pragma once
#include <objidl.h>
#include <gdiplus.h>
#include <windowsx.h>
#include <string>
#pragma comment(lib,"gdiplus.lib")
#pragma comment(lib,"user32.lib")
#pragma comment(lib,"gdi32.lib")
constexpr int Width=844,Height=452;
using Tint=unsigned;
constexpr Tint bg=0xff101112,paper=0xffe5e4df,dim=0xff9b9d9f,line=0xff373839,ink=0xff171819,quiet=0xff6a6d70;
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
 I size(Rect* r)override{if(!r)return invalid;*r={0,0,w,h};return ok;}
 I resize(Rect* r)override{if(!r||r->right<=r->left||r->bottom<=r->top)return invalid;
  w=r->right-r->left;h=r->bottom-r->top;if(win)MoveWindow(win,0,0,w,h,TRUE);return ok;}
 I focus(Bool)override{return ok;}I frame(Unknown*)override{return ok;}
 I canResize()override{return ok;}
 I constrain(Rect* r)override{if(!r)return invalid;int x=clamp(r->right-r->left,675,1688);
  r->right=r->left+x;r->bottom=r->top+int(round(x*double(Height)/Width));return ok;}
 static constexpr int Grid=70;
void header(Art& a,const Settings& s){
 a.logo();a.stroke(130,19,130,45,line);
 a.label(153,17,125,31,L"Drum tuner",17,dim);
 W b[64];auto v=plug->get(Trim);
 swprintf(b,64,L"%+.1f dB",value(Trim,v));
 a.label(414,18,68,27,L"VOLUME",12,dim,0,true);
 a.label(621,18,74,27,b,14,paper,2,true);
 int x=482,width=135,t=int(round(width*v));
 a.box(x,26,width,3,line);a.box(x,26,t,3,paper);
 a.box(x+t-2,20,5,15,hover==Trim||drag==Trim?0xffffffff:paper);
 double db=20*log10(max(1.e-6f,plug->dsp.meters.out.load()));
 for(int j=0;j<34;j++)a.box(x+j*4,39,3,3,j*1.3<db+44?(db>0&&j>31?0xffed9375:dim):line);
 a.stroke(712,19,712,45,line);
 Tint c=s.bypass?quiet:paper;
 Gdiplus::Pen p(hover==Bypass?paper:c,1.8f);a.g.DrawArc(&p,736,25,15,15,-55.f,290.f);
 a.stroke(744,22,744,32,c,2);
 a.label(762,20,74,25,s.bypass?L"Bypass":L"Active",15,c);
 a.stroke(0,65,Width,65,line);
}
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
 void draw(HDC dc){
  Art a(dc,w,h);auto s=plug->snapshot();auto& m=plug->dsp.meters;
  W b[96];bool live=!s.bypass;Tint active=live?paper:quiet;
  header(a,s);
  a.stroke(0,330,Width,330,line);a.stroke(332,89,332,306,line);
  a.tag(30,87,L"KEY");a.tag(149,87,L"SCALE");
  wide(b,notes[s.key]);a.label(26,106,117,82,b,76,paper);
  a.box(148,121,153,50,hover==Scale?line:0xff222325);
  wide(b,s.mask?"Custom":scales[s.scale]);a.label(158,121,114,50,b,wcslen(b)>12?14.f:wcslen(b)>9?17.f:20.f);
  a.stroke(276,144,281,149,paper,1.6f);a.stroke(281,149,286,144,paper,1.6f);
  if(s.mask)a.label(30,175,280,23,L"Toggle notes below. Click the key to transpose.",12,dim);
  for(int i=0;i<12;i++){
   int x=30+i%6*46,y=208+i/6*51;bool selected=s.mask?allowed(i,s):s.key==i;
   a.box(x,y,41,46,selected?paper:hover==Grid+i?0xff393b3d:0xff202123);
   wide(b,notes[i]);a.label(x,y,41,46,b,16,selected?bg:paper,1,true);
   if(!selected&&!s.mask&&inScale(i-s.key,s.scale))a.box(x+17,y+38,7,2,dim);
  }
  a.tag(364,87,L"HIT MONITOR");
  int hit=clamp(m.kind.load(),0,7);wide(b,sounds[hit]);
  a.label(660,84,154,26,b,16,hit?paper:dim,2);
  int left=364,right=814,cy=177;
  a.box(left,121,450,112,0xff151617);
  for(int i=0;i<=30;i++){
   int x=left+i*15;
   if(i%5==0)for(int y=123;y<=232;y+=5)a.box(x,y,1,2,line);
   else a.box(x,121,1,4,quiet);
  }
  a.stroke(left,cy,right,cy,0xff4a4b4c);
  unsigned head=m.head.load();
  for(int i=0;i<450;i++){
   unsigned q=m.wave[(head-450+i)%Meters::length].load();
   int v=int(49*pow((q&65535)/65535.,.61));
   if(v)a.box(left+i,cy-v,1,v*2+1,live?0xffbdbeba:quiet);
   if(q&65536){a.box(left+i,121,1,112,0x66888888);a.box(left+i-1,121,3,8,paper);}
  }
  a.tag(364,249,L"DETECTED");a.tag(546,249,L"TARGET");a.tag(703,249,L"SHIFT");
  float f=m.input.load();bool voiced=hit&&f>0;
  int src=voiced?int(round(midi(f))):0,tgt=voiced?int(m.target.load()):0;
  auto note=[&](int n){W t[16];wide(t,notes[(n%12+12)%12]);swprintf(b,96,L"%s%d",t,n/12-2);};
  if(voiced)note(src);else wcscpy(b,L"\x2014");
  a.label(363,271,76,36,b,27);
  if(voiced){swprintf(b,96,L"%.1f Hz",f);a.label(429,273,106,34,b,13,dim,0,true);}
  if(voiced)note(tgt);else wcscpy(b,L"\x2014");
  a.label(545,271,80,36,b,27,active);
  if(voiced&&live)swprintf(b,96,L"%+.0f ct",m.correction.load());else wcscpy(b,L"\x2014");
  a.label(702,271,121,36,b,21,active,0,true);
  const W* names[]={L"Tuning",L"Sensitivity"};
  for(int j=0;j<2;j++){
   int id=Amount+j,x=31+j*407;double v=plug->get(id);
   if(j)a.stroke(x-20,356,x-20,423,line);
   a.label(x,352,138,26,names[j],18);
   swprintf(b,96,id==Trim?L"%+.1f dB":L"%.0f%%",value(id,v));
   a.label(x+271,352,104,26,b,15,paper,2,true);
   for(int k=0;k<=20;k++)a.box(x+int(375*k/20.),415,1,k%5?3:7,k%5?line:quiet);
   int t=int(round(v*375));a.box(x,402,375,2,line);a.box(x,402,t,2,active);
   a.box(x+t-3,394,6,18,id==drag||hover==id?0xffffffff:paper);
  }
 }
 void paint(){
  PAINTSTRUCT ps;HDC dc=BeginPaint(win,&ps),mem=CreateCompatibleDC(dc);
  HBITMAP image=CreateCompatibleBitmap(dc,w,h);auto old=SelectObject(mem,image);
  draw(mem);BitBlt(dc,0,0,w,h,mem,0,0,SRCCOPY);SelectObject(mem,old);
  DeleteObject(image);DeleteDC(mem);EndPaint(win,&ps);
 }
 int hit(int x,int y){
  if(y>=9&&y<59){
   if(x>=723)return Bypass;
   if(x>=473&&x<700)return Trim;
  }
  if(y>=120&&y<=173&&x>=148&&x<=302)return Scale;
  if(x>=30&&x<306&&y>=208&&y<310)return Grid+(x-30)/46+(y-208)/51*6;
  if(x>=26&&x<=143&&y>=108&&y<192)return Key;
  if(y>=346&&y<432&&x>=12&&x<826)return x<420?Amount:Sense;
  return -1;
 }
 void press(int x,int y,bool reset){
  int id=hit(x,y);if(id<0)return;
  if(id>=Grid&&id<Grid+12){
   int note=id-Grid;auto s=plug->snapshot();
   if(!s.mask)plug->gesture(Key,norm(Key,note));
   else{
    int next=s.mask^(1<<((note-s.key+12)%12));
    if(next)plug->gesture(Degrees,norm(Degrees,next));
   }
   return;
  }
  if(id==Bypass){plug->gesture(id,1-plug->get(id));return;}
  if(id==Scale){chooseScale();return;}
  if(id==Key){
   HMENU menu=CreatePopupMenu();W b[128];
   for(int i=0;i<12;i++){
    wide(b,notes[i]);AppendMenuW(menu,value(Key,plug->get(Key))==i?MF_CHECKED:0,i+1,b);
   }
   int choice=pickMenu(menu,30,175)-1;
   if(choice>=0)plug->gesture(Key,norm(Key,choice));return;
  }
  if(id>=Count)return;
  if(reset){plug->gesture(id,norm(id,spec[id].init));return;}
  drag=id;fromValue=plug->get(id);fromX=x;SetCapture(win);
  if(plug->host)plug->host->begin(id);move(x);
 }
 void move(int x){
  if(drag<0)return;
  bool precise=GetKeyState(VK_SHIFT)<0;
  double v=fromValue+(x-fromX)/1800.;
  if(!precise){
   if(drag==Trim)v=fromX>=618?fromValue+(x-fromX)/150.:(x-482)/135.;
   else v=(x-31-(drag-Amount)*407)/375.;
  }
  if(drag==Trim&&abs(v-.75)<.008)v=.75;
  plug->edit(drag,clamp(v,0.,1.));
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
