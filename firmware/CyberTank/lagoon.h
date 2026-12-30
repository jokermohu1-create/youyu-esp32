#pragma once
#include "graphics.h"
namespace reef {
// Ambient drawing is kept in the same upright coordinates as the fish.
// The tour uses its own clock; it never commits a preference or a reward.
struct Lagoon {
  int mode=4, tour=-1, guided=0, gx=120,gy=96;
  int pearls=0,parade=0,splash=0,sx=0,sy=0;
  int bite=0,bx=0,by=0;
  unsigned meals[5]={};
  static int decay(int ms,uint32_t dt){return dt>=uint32_t(ms)?0:ms-int(dt);}
  int sky(int hour) const {
    if(tour>=0)return 1+tour/12000;
    if(mode!=4)return mode;
    if(hour<0)return 1;
    return hour<6 || hour>=19?3:hour>=17?2:1;
  }
  bool jellyTime() const {return tour>=0?tour>=24000:parade>0;}
  int planting(unsigned n,bool trial) const {
    return tour>=0?limit((tour-11000)/1500,0,6):limit(int(n)+(trial?1:0),0,6);
  }
  void leave(){
    tour=-1;guided=0;parade=0;splash=0;bite=0;
  }
  void ripple(int x,int y){sx=x;sy=y;splash=820;}
  void lead(int x,int y){
    gx=limit(x,14,225);gy=limit(y,26,163);
    if(!guided)ripple(gx,gy);
    guided=850; // expiry also covers disconnects and missing pointer-up
  }
  void ate(int i,int x,int y,bool first){
    ++meals[i];bx=x;by=y;bite=560;
    if(first && ++pearls==3){pearls=0;parade=10500;}
  }
  void advance(uint32_t ms){
    guided=decay(guided,ms);splash=decay(splash,ms);
    bite=decay(bite,ms);parade=decay(parade,ms);
    if(tour<0)return;
    if(ms>=uint32_t(36000-tour)){tour=-1;guided=0;splash=0;return;}
    int before=tour;tour+=ms;
    if(tour<10600){
      float s=tour*.001f;
      gx=120+int(76*wave(s/6));gy=93+int(45*wave(s/4));
      guided=100;
    }else guided=0;
    if(before<12100 && tour>=12100)ripple(120,66);
  }
  static void glint(Canvas &c,int x,int y,int r,Color color){
    if(r>0){c.rect(x-r,y,2*r+1,1,color);c.rect(x,y-r,1,r*2+1,color);}
    c.dot(x,y,0xfffe);
  }
  // Thin changing bands leave the middle black for prism contrast.
  static void skyLight(Canvas &c,float t,int light){
    if(!light)return;
    bool night=light==3,sunset=light==2;
    Color lightColor=night?0x747f:sunset?0xfc8e:0x475e;
    Color rim=night?0xaebf:sunset?0xff70:0x7ffe;
    for(int i=0;i<7;i++){
      int u=12+i*37+int(5*wave(.13f*t+i*.4f));
      int h=34+(i*23)%42;
      for(int j=0;j<h;j+=2){
        int x=u-j/3+int((3+j*.08f)*wave(t*.08f+i*.22f));
        int w=5+int(3*wave(t*.14f+i*.16f))+j/8;
        int v=(h-j)*(night?21:sunset?34:35)/h;
        if(v>2)c.rect(x,j+6,w,2,shade(lightColor,v));
      }
    }
    // A horizon peeking through the ripples; no large background bitmap.
    int sun=night?182:sunset?65:49;
    int cy=sunset?27:22;
    c.disk(sun,cy,15,shade(lightColor,18));
    c.disk(sun,cy,12,shade(lightColor,48));
    c.disk(sun,cy,9,night?0xabff:sunset?0xfcc9:0xff35);
    if(night)c.disk(sun+4,cy-3,8,0x0022);
    else {
      for(int k=-6;k<=5;k+=3)c.rect(sun-6,cy+k,13,2,k<0?0xffb1:sunset?0xfc0b:0xfea8);
      c.rect(sun-5,cy-5,5,2,0xfffb);
    }
    for(int i=0;i<9;i++){
      int x=sun+int(6*wave(i*.28f+t*.24f));
      c.rect(x-11+i,cy+10+i*2,22-2*i,1,shade(rim,146-14*i));
    }
    // A few distant facets plus luminous plankton in the middle distance.
    for(int i=0;i<43;i++){
      int x=(i*71+int(4*wave(.13f*t+i*.31f))+247)%240;
      int y=4+(i*31)%27;
      c.rect(x,y,1+i%7,1,shade(rim,64+int(39*wave(t*.29f+i*.4f))));
    }
    for(int i=0;i<21;i++){
      int x=(i*43+int(5*wave(t*.16f+i*.37f))+245)%240;
      int y=9+(i*31)%49;
      float glow=wave(t*.36f+i*.36f);
      if(night && glow>.83f)glint(c,x,y,1,rim);
      else c.rect(x,y,night?1:3+i%9,1,shade(rim,55+int(43*glow)));
    }
  }
  // Branch tips represent completed focus sessions. The first branch is a
  // permanent silhouette, only the flower heads and fans depend on progress.
  static void reef(Canvas &c,float t,int light,int flowers){
    if(!light && !flowers)return;
    for(int d=-1;d<=1;d+=2){
      int base=d<0?12:227;
      Color stem=light==2?0xdb2e:light==3?0x547b:0x0657;
      Color bud=light==2?0xff0c:light==3?0xf3fc:0xfacb;
      for(int n=0;n<3;n++){
        bool grown=n*2+(d>0?1:0)<flowers;
        if(!light&&!grown)continue;
        int root=base-d*n*10,h=42-n*10+(grown?15:0),y=210-h;
        int lean=int(2*wave(t*.18f+n*.24f+d*.2f));
        for(int j=0;j<h;j++){
          int x=root+int(2*wave(j*.022f+n*.31f))+j*lean/h;
          c.rect(x-1,210-j,3,1,shade(stem,86+j*125/h));
          if(j%10==6 && j<h-4){
            int f=(j/10)%2?1:-1;
            c.line(x,210-j,x+f*5,207-j,stem);
            c.line(x+f*5,207-j,x+f*5,202-j,bud);
            c.disk(x+f*5,202-j,1,shade(bud,200));
          }
        }
        int x=root+int(2*wave(h*.022f+n*.31f))+lean;
        if(grown){
          for(int k=0;k<5;k++){
            float a=k*.2f+.04f*wave(t*.2f+n*.22f);
            c.disk(x+int(4*wave(a)),y+int(4*wave(a+.25f)),3,bud);
          }
          c.disk(x,y,3,0xfe43);c.disk(x,y,1,0xffff);
          if(wave(t*.7f+n*.21f)>.46f)glint(c,x+6,y-6,1,0xff78);
        }else c.disk(x,y,2,bud);
        if(n<2){
          int sign=d<0?1:-1;
          for(int q=0;q<3;q++){
            int x0=x+sign*(3+q*3),y0=y+7+q*7;
            for(int b=0;b<3;b++){
              int xx=x0+sign*(3+b*2);
              c.line(x,y0,x0,y0-3,stem);c.line(x0,y0-3,xx,y0-6-b*2,bud);
              c.disk(xx,y0-6-b*2,b==2?2:1,bud);
              c.dot(xx,y0-7-b*2,0xffb6);
            }
          }
        }
      }
    }
  }
  static void jelly(Canvas &c,int x,int y,int r,float phase,Color color){
    // Contract the bell before each pulse, with a delayed wave down each arm.
    int w=r+int(2*wave(phase));
    int h=r*2/3+1-int(2*wave(phase));
    for(int arm=-2;arm<=2;arm++){
      int a=x+arm*w/3,b=y;
      for(int j=1;j<=r+12-(arm&1)*4;j++){
        int u=x+arm*w/3+int((1+j*.17f)*wave(phase*.5f+arm*.11f-j*.054f));
        c.line(a,b,u,y+j,shade(color,205-j*5));a=u;b=y+j;
      }
      c.dot(a,b,0xbfff);
    }
    for(int j=0;j<=h;j++){
      int v=0;while((v+1)*(v+1)*h*h+j*j*w*w<=w*w*h*h)++v;
      c.rect(x-v,y-j,2*v+1,1,shade(color,104+105*j/h));
      c.dot(x-v,y-j,color);c.dot(x+v,y-j,color);
      if(j>1 && j<h-1)c.dot(x-v/2,y-j,0xbfff);
    }
    for(int i=-w;i<=w;i++)c.dot(x+i,y+int(1.4f*wave(i*.2f)),0xe7ff);
    c.rect(x-w/3,y-h+2,w/2,1,0xffff);
    c.disk(x,y-3,2,color);
  }
  void visitors(Canvas &c,float t) const {
    if(!jellyTime())return;
    float progress=tour>=0?(tour-24000)/12000.f:1-parade/10500.f;
    for(int n=0;n<5;n++){
      float phase=t*(.55f+.05f*n)+n*.26f;
      int x=24+n*47+int(11*wave(t*.09f+n*.44f));
      int y=224+n*21-int(progress*377)+int(5*wave(phase));
      if(y< -35||y>205)continue;
      jelly(c,x,y,9+n*7%8,phase,n%3==0?0x46ff:n%3==1?0xf3fe:0x37f5);
      c.disk(x+9,y-18,1,0xcfff);
    }
  }
  void surface(Canvas &c,float t) const {
    if(splash>0){
      float p=1-splash/820.f;
      for(int k=0;k<2;k++){
        int radius=int(p*35)-k*8;
        if(radius<=0)continue;
        Color tint=shade(0x87ff,int(225*(1-p)));
        for(int j=0;j<52;j++){
          float a=j/52.f;
          c.dot(sx+int(radius*wave(a)),sy+int(radius*.42f*wave(a+.25f)),tint);
        }
      }
    }
    if(guided){
      int size=10+int(2*wave(t*2));
      for(int n=0;n<8;n++){
        float a=t*.45f+n/8.f;
        c.disk(gx+int(size*wave(a)),gy+int(size*wave(a+.25f)),1,0x4edf);
      }
      c.disk(gx,gy,6,0x04bb);c.disk(gx,gy,5,0x77ff);c.disk(gx-1,gy-1,3,0xffff);
    }
    if(bite>0)for(int j=0;j<5;j++) {
      int r=18-bite/40;
      glint(c,bx+int(r*wave(j*.2f)),by+int(r*wave(j*.2f+.25f)),bite>240?1:0,0xff47);
    }
    if(tour<0 && (pearls||parade))for(int k=0;k<3;k++){
      int x=12+k*9;
      c.disk(x,14,3,0x1b55);c.disk(x,14,2,parade?0x97ff:k<pearls?0xff29:0x0023);
      if(k<pearls||parade)c.dot(x-1,13,0xffff);
    }
  }
};
} // namespace reef
