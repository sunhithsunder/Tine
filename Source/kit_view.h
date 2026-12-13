// Member functions of Editor. All coordinates are in the original 844 x 452 layout.
enum { TunerTab=60,KitTab,ClearKit,NextRows,PrevRows,Grid=70,Play=100,Label=120,Mode=140,Pitch=160 };
bool kitPage=false;
int first=0;
int rowCount()const{
 int n=0;for(auto& r:plug->dsp.kit.row)if(r.key.load())n++;
 return n;
}
void noteName(W* b,int note){
 swprintf(b,32,L"%hs%d",notes[(note%12+12)%12],note/12-2);
}
void button(Art& a,int x,int y,int width,const W* text,int id,bool selected=false){
 a.box(x,y,width,30,selected?paper:hover==id?line:0xff222325);
 a.label(x,y,width,30,text,14,selected?bg:paper,1);
}
void header(Art& a,const Settings& s){
 a.logo();a.stroke(130,19,130,45,line);
 a.label(153,17,103,31,L"Drum tuner",17,kitPage&&hover!=TunerTab?dim:paper);
 a.label(277,17,90,31,L"Kit",17,!kitPage&&hover!=KitTab?dim:paper);
 a.box(kitPage?277:153,62,kitPage?24:85,3,paper);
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
void drawKit(Art& a,const Settings& s){
 auto& k=plug->dsp.kit;int count=rowCount();
 if(first>=count)first=0;
 W b[96],tmp[48];
 swprintf(b,96,L"%02d / %02d",count,Slots);
 a.label(29,84,90,30,b,14,paper,0,true);
 button(a,120,84,108,s.hold?L"Resume scan":L"Pause scan",Hold);
 button(a,236,84,70,L"Clear",ClearKit);
 button(a,573,84,108,L"Auto + edits",Manual,!s.manual);
 button(a,683,84,131,L"Manual only",Manual,s.manual);
 if(!count){
  a.stroke(30,136,814,136,line);
  a.label(25,191,794,42,s.hold?L"Scan paused":L"Play a loop or tap a pad",25,paper,1);
  a.label(25,243,794,25,s.hold?L"Resume the scan to collect hits.":L"Tine groups similar hits as they play. Solo a pad to capture it on its own.",16,dim,1);
  a.label(25,273,794,25,L"Listen to each hit before giving it a name or changing its pitch.",16,dim,1);
  return;
 }
 a.tag(30,127,L"HEAR");a.tag(137,127,L"SOUND");a.tag(302,127,L"SOURCE");
 a.tag(451,127,L"TARGET");a.tag(596,127,L"OFFSET");a.tag(774,127,L"HITS");
 for(int j=0;j<5;j++){
  int i=first+j,y=151+j*49,cy=y+24;
  a.stroke(30,y,814,y,line);
  if(i>=count)continue;
  auto& row=k.row[i];unsigned code=row.key.load();double f=Signature::freq(code);
  bool hasClip=row.length>0;auto r=s.rule[i];
  Tint colour=hasClip?paper:quiet;
  if(k.last==i&&plug->dsp.meters.age<60)a.box(21,cy-8,2,16,paper);
  if(k.playing==i)a.box(34,cy-5,10,10,paper);
  else for(int z=0;z<10;z++)a.box(34+z,cy-6+z*6/10,1,13-2*(z*6/10),colour);
  a.stroke(54,cy,120,cy,line);
  if(hasClip)for(int x=0;x<33;x++){
   int t=int(14*sqrt(min(1.f,row.level[x*40/33].load())));
   if(t)a.box(54+2*x,cy-t,1,t*2,hover==Play+i?paper:dim);
  }
  int hint=row.hint;
  if(r.label)wide(b,tags[r.label]);
  else if(hint)swprintf(b,96,L"%hs ?",tags[hint]);
  else wide(b,Signature::describe(code));
  a.label(137,y,132,49,b,16,hover==Label+i?paper:r.label?paper:dim);
  a.stroke(263,cy-2,267,cy+2,dim);a.stroke(267,cy+2,271,cy-2,dim);
  if(f){
   noteName(b,int(round(midi(f))));
   a.label(302,y,49,49,b,16);
   swprintf(b,96,L"%.1f Hz",f);a.label(351,y,90,49,b,12,dim,0,true);
   if(r.mode==Follow){
    if(s.manual)wcscpy(b,L"Dry");
    else{noteName(tmp,nearest(midi(f),s));swprintf(b,96,L"Auto  %s",tmp);}
   }else if(r.mode==Untuned)wcscpy(b,L"Dry");
   else if(r.mode==Relative)wcscpy(b,L"Offset");
   else noteName(b,r.mode-FirstNote+MinMidi);
   a.box(449,cy-15,119,30,hover==Mode+i?line:0xff222325);
   a.label(459,y,98,49,b,15);
   a.stroke(550,cy-2,554,cy+2,paper);a.stroke(554,cy+2,558,cy-2,paper);
  }else{
   a.label(302,y,145,49,L"No clear pitch",14,dim);
   bool air=Signature::texture(code)==2;
   a.label(458,y,290,49,air?L"High band":L"Unchanged",14,dim);
  }
  if(f||Signature::texture(code)==2){
   int x=598;bool edited=r.mode>=Relative;
   a.box(x,cy-1,90,2,line);
   a.box(x+45,cy-7,1,14,quiet);
   a.box(x+43+int(round(45.*r.cents/1200)),cy-6,5,12,edited||hover==fine(i)?paper:quiet);
   swprintf(b,96,L"%+d ct",edited?r.cents:0);
   a.label(690,y,74,49,b,12,edited?paper:dim,2,true);
  }
  swprintf(b,96,L"%u",row.hits.load());a.label(771,y,43,49,b,13,dim,2,true);
 }
 a.stroke(30,396,814,396,line);
 const W* hint=k.overflow?L"Kit full. Clear it to scan a new set of sounds.":L"A ? marks a suggestion. Listen, then click the sound to label it.";
 if(hover>=Play&&hover<Play+Slots)hint=k.row[hover-Play].length?L"Listen to the original hit with any overlapping sounds.":L"Replay that sound to refresh its preview.";
 if(hover>=FirstSlot&&hover<Count)hint=L"Shift-drag for fine tuning. Double-click to reset the offset.";
 if(hover>=FirstSlot&&hover<Count&&Signature::texture(k.row[(hover-FirstSlot)/3].key)==2)
  hint=L"Pitch the high band by ear. Other bright sounds can overlap.";
 if(hover>=Label&&hover<Label+Slots)hint=L"Choose a label after listening. Labels do not affect tuning.";
 if(hover==Manual)hint=L"Manual only leaves unmatched sounds and Auto rows dry.";
 if(hover==Hold)hint=L"Pause to keep matching these sounds without adding rows.";
 if(hover==ClearKit)hint=L"Clear all detected sounds and their tuning edits.";
 a.label(30,407,611,30,hint,14,dim);
 swprintf(b,96,L"%d / %d",first/5+1,(count+4)/5);
 a.label(694,407,74,30,b,14,paper,1,true);
 button(a,651,407,40,L"<",PrevRows);button(a,774,407,40,L">",NextRows);
}
int kitHit(int x,int y){
 if(y>=82&&y<=116){
  if(x>=120&&x<228)return Hold;
  if(x>=236&&x<=306)return ClearKit;
  if(x>=573&&x<=814)return Manual;
 }
 if(y>=407&&y<=438){
  if(x>=651&&x<692)return PrevRows;
  if(x>=774&&x<=814)return NextRows;
 }
 if(y>=151&&y<396){
  int i=first+(y-151)/49;
  if(i>=rowCount())return -1;
  if(x>=26&&x<127)return Play+i;
  if(x>=132&&x<280)return Label+i;
  if(Signature::texture(plug->dsp.kit.row[i].key)==2&&x>=588&&x<767)return fine(i);
  if(Signature::freq(plug->dsp.kit.row[i].key)>0){
   if(x>=444&&x<=574)return Mode+i;
   if(x>=588&&x<767)return fine(i);
  }
 }
 return -1;
}
int pickMenu(HMENU menu,int x,int y){
 POINT pt={x*w/Width,y*h/Height};ClientToScreen(win,&pt);
 int v=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,win,nullptr);
 DestroyMenu(menu);return v;
}
void chooseScale(){
 HMENU menu=CreatePopupMenu();W name[128];
 for(int i=0;i<=4;i++){
  plug->asString(Scale,norm(Scale,i),name);
  AppendMenuW(menu,(!plug->get(Custom)&&value(Scale,plug->get(Scale))==i)?MF_CHECKED:0,i+1,name);
 }
 AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
 AppendMenuW(menu,plug->get(Custom)?MF_CHECKED:0,6,L"Custom");
 HMENU presets=CreatePopupMenu();
 const W* labels[]={L"Minor pentatonic",L"Major pentatonic",L"Dorian",L"Phrygian",L"Mixolydian",L"Harmonic minor",L"Whole tone",L"Root only"};
 const int masks[]={0x4a9,0x295,0x6ad,0x5ab,0x6b5,0x9ad,0x555,1};
 for(int i=0;i<8;i++)AppendMenuW(presets,MF_STRING,10+i,labels[i]);
 AppendMenuW(menu,MF_POPUP,(UINT_PTR)presets,L"Edit a scale");
 int action=pickMenu(menu,148,173);if(!action)return;
 if(action<=5){plug->gesture(Custom,0);plug->gesture(Scale,norm(Scale,action-1));}
 else{
  if(action>=10&&action<=17)plug->gesture(Degrees,norm(Degrees,masks[action-10]));
  plug->gesture(Custom,1);
 }
}
void chooseTarget(int i,int x,int y){
 W b[64];int old=int(value(route(i),plug->get(route(i))));
 HMENU menu=CreatePopupMenu();
 for(int j=0;j<3;j++)AppendMenuW(menu,j==old?MF_CHECKED:0,j+1,j==0?L"Auto":j==1?L"Dry":L"Offset");
 AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
 double freq=Signature::freq(plug->dsp.kit.row[i].key);if(freq<=0){DestroyMenu(menu);return;}
 int center=int(round(midi(freq)));
 for(int o=MinMidi/12;o<=MaxMidi/12;o++){
  HMENU octave=CreatePopupMenu();
  int lo=max<int>(o*12,MinMidi),hi=min<int>(o*12+11,MaxMidi);
  for(int n=lo;n<=hi;n++){
   noteName(b,n);int v=n-MinMidi+FirstNote;
   AppendMenuW(octave,v==old?MF_CHECKED:0,v+1,b);
  }
  W low[32],high[32];noteName(low,lo);noteName(high,hi);
  swprintf(b,64,L"%s - %s%s",low,high,center/12==o?L"    (source)":L"");
  AppendMenuW(menu,MF_POPUP,(UINT_PTR)octave,b);
 }
 int v=pickMenu(menu,x,y)-1;
 if(v>=0&&v!=old){plug->gesture(fine(i),.5);plug->gesture(route(i),norm(route(i),v));}
}
bool kitPress(int id,int x,int y){
 auto& k=plug->dsp.kit;
 if(id==Hold)plug->gesture(Hold,1-plug->get(Hold));
 else if(id==Manual)plug->gesture(Manual,x>=682?1:0);
 else if(id==PrevRows)first=max(0,first-5);
 else if(id==NextRows){if(first+5<rowCount())first+=5;}
 else if(id==ClearKit){
  if(rowCount()&&MessageBoxW(win,L"Clear all learned sounds, labels and pitch edits?",L"Tine",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)==IDYES){
   plug->gesture(Hold,1);
   for(int i=FirstSlot;i<Count;i++)if(plug->get(i)!=norm(i,spec[i].init))plug->gesture(i,norm(i,spec[i].init));
   k.invalidate();first=0;plug->gesture(Hold,0);
  }
 }
 else if(id>=Play&&id<Play+Slots){if(k.row[id-Play].length)k.request=id-Play;}
 else if(id>=Label&&id<Label+Slots){
  int row=id-Label;HMENU menu=CreatePopupMenu();W label[64];
  for(int i=0;i<16;i++){
   wide(label,tags[i]);AppendMenuW(menu,value(tagId(row),plug->get(tagId(row)))==i?MF_CHECKED:0,i+1,label);
  }
  int choice=pickMenu(menu,x,y)-1;if(choice>=0)plug->gesture(tagId(row),norm(tagId(row),choice));
 }else if(id>=Mode&&id<Mode+Slots)chooseTarget(id-Mode,x,y);
 else return false;
 return true;
}

