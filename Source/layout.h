// Common layout and mouse gestures, included inside each platform editor.
 static constexpr int Grid=70;
void header(Art& a,const Settings& s){
 a.logo();a.stroke(130,19,130,45,line);
 a.label(153,17,125,31,L"Drum tuner",17,dim);
 wchar_t b[64];auto v=plug->get(Trim);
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
 a.power(hover==Bypass?paper:c);
 a.stroke(744,22,744,32,c,2);
 a.label(762,20,74,25,s.bypass?L"Bypass":L"Active",15,c);
 a.stroke(0,65,Width,65,line);
}
 void drawPanel(Art& a){
  auto s=plug->snapshot();auto& m=plug->dsp.meters;
  wchar_t b[96];bool live=!s.bypass;Tint active=live?paper:quiet;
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
  auto note=[&](int n){wchar_t t[16];wide(t,notes[(n%12+12)%12]);swprintf(b,96,L"%ls%d",t,n/12-2);};
  if(voiced)note(src);else wcscpy(b,L"\x2014");
  a.label(363,271,76,36,b,27);
  if(voiced){swprintf(b,96,L"%.1f Hz",f);a.label(429,273,106,34,b,13,dim,0,true);}
  if(voiced)note(tgt);else wcscpy(b,L"\x2014");
  a.label(545,271,80,36,b,27,active);
  if(voiced&&live)swprintf(b,96,L"%+.0f ct",m.correction.load());else wcscpy(b,L"\x2014");
  a.label(702,271,121,36,b,21,active,0,true);
  const wchar_t* names[]={L"Tuning",L"Sensitivity"};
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
  if(id==Key){chooseKey();return;}
  if(id>=Count)return;
  if(reset){plug->gesture(id,norm(id,spec[id].init));return;}
  drag=id;fromValue=plug->get(id);fromX=x;capture();
  if(plug->host)plug->host->begin(id);move(x);
 }
 void move(int x){
  if(drag<0)return;
  bool precise=fineMove();
  double v=fromValue+(x-fromX)/1800.;
  if(!precise){
   if(drag==Trim)v=fromX>=618?fromValue+(x-fromX)/150.:(x-482)/135.;
   else v=(x-31-(drag-Amount)*407)/375.;
  }
  if(drag==Trim&&abs(v-.75)<.008)v=.75;
  plug->edit(drag,clamp(v,0.,1.));
 }
