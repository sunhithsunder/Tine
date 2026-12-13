#pragma once
#include <objidl.h>
#include <gdiplus.h>
#include <cmath>
#pragma comment(lib,"gdiplus.lib")

// Draw a two-bar groove in a fixed coordinate system. Each piece has its own
// attack and decay. The drumhead kicks out, cymbals settle around their pins.
struct DrumArt {
    ULONG_PTR token=0;
    DrumArt(){
        Gdiplus::GdiplusStartupInput init;
        Gdiplus::GdiplusStartup(&token,&init,nullptr);
    }
    ~DrumArt(){if(token)Gdiplus::GdiplusShutdown(token);}
    void draw(HDC dc,const RECT& r,double seconds) const {
        if(!token)return;
        using namespace Gdiplus;
        int w=r.right-r.left,h=r.bottom-r.top;
        if(w<=0||h<=0)return;
        Bitmap frame(w,h,PixelFormat32bppPARGB);
        Graphics g(&frame);
        g.Clear(Color(19,20,21));
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        float scale=std::min(w/560.f,h/212.f);
        g.TranslateTransform(w*.5f,h*.5f);
        g.ScaleTransform(scale,scale);g.TranslateTransform(0.f,-106.f);
        float step=float(fmod(seconds*3.5,16.));
        auto age=[&](unsigned rhythm){
            for(int i=0;i<16;i++)if(rhythm&(1u<<((int(step)-i+16)%16)))return i+step-floorf(step);
            return 16.f;
        };
        auto impulse=[&](unsigned rhythm){return expf(-4.6f*age(rhythm));};
        float kick=impulse(0x0991),snare=impulse(0x4444),hat=impulse(0x3fff);
        float tom1=impulse(0x2000),tom2=impulse(0x4000),floor=impulse(0x8000);
        Color whiteInk(235,234,228),steel(144,149,151),dark(25,26,27);
        Pen wire(steel,1.6f),rim(whiteInk,2.f),thin(Color(81,84,86),1.f);
        SolidBrush head(dark),paper(whiteInk),chrome(steel);
        auto leg=[&](int x,int y){
            g.DrawLine(&wire,x,y,x,193);
            g.DrawLine(&wire,x,167,x-19,192);g.DrawLine(&wire,x,167,x+19,192);
            g.DrawLine(&rim,x-2,146,x+2,146);
        };
        g.DrawLine(&thin,-245,194,245,194);
        leg(-148,42);leg(152,46);leg(-97,119);leg(-182,85);
        g.DrawLine(&wire,85,133,79,191);g.DrawLine(&wire,134,133,141,191);
        g.DrawLine(&rim,0,72,0,122);
        auto cymbal=[&](float x,float y,float angle,unsigned rhythm,float width){
            auto st=g.Save();g.TranslateTransform(x,y);
            float t=age(rhythm);
            g.RotateTransform(angle+12.f*expf(-1.25f*t)*sinf(12*t));
            g.FillEllipse(&paper,-width,-3.f,width*2.f,6.f);
            g.FillEllipse(&paper,-11.f,-7.f,22.f,10.f);
            g.DrawLine(&rim,0,-12,0,-5);
            g.Restore(st);
        };
        cymbal(-148,47,9,0x0001,59);cymbal(152,50,-10,0x1110,66);
        g.DrawLine(&rim,-182,68,-182,86);
        g.DrawLine(&rim,-217,85,-147,85);
        g.FillEllipse(&paper,-217.f,75.f+hat*4,70.f,5.f);
        auto shell=[&](float x,float y,int width,int height,float angle,float hit){
            auto st=g.Save();g.TranslateTransform(x,y+2*hit);g.RotateTransform(angle);
            int a=-width/2;
            SolidBrush body(Color(255,BYTE(44+hit*82),BYTE(46+hit*82),BYTE(48+hit*78)));
            g.FillRectangle(&body,a,0,width,height);
            g.DrawRectangle(&wire,a,0,width,height);
            g.DrawLine(&rim,a-1,0,-a+1,0);g.DrawLine(&rim,a-1,height,-a+1,height);
            g.DrawLine(&thin,a,5,-a,5);g.DrawLine(&thin,a,height-5,-a,height-5);
            for(int i:{a+7,0,-a-7}){
                g.DrawLine(&wire,i,0,i,height);
                g.FillRectangle(&paper,i-2,3,4,5);g.FillRectangle(&paper,i-2,height-8,4,5);
            }
            g.Restore(st);
        };
        shell(-97,101,78,27,3,snare);shell(106,95,72,58,-3,floor);
        shell(-39,46,60,39,-9,tom1);shell(36,43,66,42,9,tom2);
        g.DrawLine(&rim,-50,158,-70,193);g.DrawLine(&rim,50,158,70,193);
        auto st=g.Save();g.TranslateTransform(0.f,134.f);
        g.ScaleTransform(1.f+.046f*kick,1.f+.046f*kick);
        g.FillEllipse(&head,-59,-59,118,118);g.DrawEllipse(&rim,-59,-59,118,118);
        g.DrawEllipse(&wire,-54,-54,108,108);
        for(int i=0;i<10;i++){
            g.FillRectangle(&chrome,-2,-61,4,7);g.RotateTransform(36.f);
        }
        g.TranslateTransform(-55.f,-26.f);g.ScaleTransform(.81f,.81f);
        Pen logo(whiteInk,5.f);
        g.DrawLine(&logo,34,17,34,38);g.DrawArc(&logo,34,31,14,14,180.f,-91.f);g.DrawLine(&logo,41,45,45,45);
        g.DrawLine(&logo,28,26,45,26);g.DrawLine(&logo,52,24,52,47);g.FillRectangle(&paper,49,15,6,5);
        g.DrawLine(&logo,62,24,62,47);g.DrawArc(&logo,62,26,17,17,180.f,180.f);
        g.DrawLine(&logo,79,34,79,47);g.DrawArc(&logo,87,26,19,19,44.f,316.f);g.DrawLine(&logo,87,35,108,35);
        g.Restore(st);
        Graphics out(dc);out.DrawImage(&frame,r.left,r.top,w,h);
    }
};
