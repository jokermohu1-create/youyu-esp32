#pragma once
#include "aquarium.h"

namespace reef {
struct Stories {
  int number=0;
  uint32_t age=0,wait=1200000;
  bool playing=false,quiet=false;
  void end(){playing=false;age=0;}
  void start(int n){number=n;playing=true;age=0;}
  void advance(uint32_t ms,Random &rng,bool theater,bool busy){
    if(playing) {
      if(ms<10000-age){age+=ms;return;}
      if(theater)start((number+1)%3);else end();
      return;
    }
    if(quiet || busy)return;
    if(ms<wait){wait-=ms;return;}
    start((number+1+rng.get(2))%3);
    wait=1200000u+uint32_t(rng.get(1200001));
  }
  void draw(const Aquarium &a,Canvas &c,float time) const {
    float s=age*.001f;
    float blend=limit((s<5?s:10-s)*.7f,0.f,1.f);
    Fish f=a.fish[0];
    float x=120,y=124;
    int dir=1;
    if(number==0) {
      // Hide in the tall grass, snooze, then hurry back into formation.
      float q=limit((s-2.f)*.55f,0.f,1.f),r=limit((s-6.6f)*.75f,0.f,1.f);
      x=104+57*q-91*r; y=108+56*q-69*r;
      dir=s<6.6f?1:-1;
      if(s>3.6f && s<6.6f) {
        f.phase=.4f;
        for(int i=0;i<3;i++) {
          int u=152+i*14,v=116-i*14+int(4*wave(s*.5f));
          int n=5+i*2;
          c.rect(u,v,n,2,0xbfff);c.line(u+n,v,u,v+n,0xbfff);c.rect(u,v+n,n,2,0xbfff);
        }
      }
    } else if(number==1) {
      float q=s*.27f;
      x=120+51*wave(q);y=111+36*wave(q+.25f);
      dir=wave(q+.25f)>0?1:-1;
      for(int i=1;i<9;i++){
        float u=q-i*.025f;
        c.disk(120+int(51*wave(u)),111+int(36*wave(u+.25f)),i<4?2:1,shade(0xff2c,248-i*21));
      }
      if(s>6.f)for(int i=0;i<3;i++){
        int px=int(x+27*wave(s*.6f+i*.333f)),py=int(y-37+5*wave(s*.6f+i*.333f+.25f));
        c.rect(px-3,py,7,1,0xffc4);c.rect(px,py-3,1,7,0xffc4);
      }
    } else {
      x=85+10*wave(s*.19f);y=136+9*wave(s*.26f);
      for(int i=0;i<4;i++){
        float q=s*.31f+i*.25f;q-=int(q);
        int u=125+int(34*q+7*wave(q)),v=132-int(q*108);
        for(int j=0;j<6;j++)c.rect(u-6+j,v+j,12-2*j,1,0xfb96);
        c.disk(u-3,v-1,3,0xfc33);c.disk(u+3,v-1,3,0xfc33);
      }
    }
    f.x+=(x-f.x)*blend;f.y+=(y-f.y)*blend;
    if(blend>.4f)f.facing=dir;
    a.sprite(c,0,f);
    if(number==0)for(int i=0;i<10;i++) {
      int h=int(blend*(71+i*37%44));
      for(int j=0;j<h;j+=2) {
        int u=145+i*6+int(5*wave(time*.25f+j*.012f+i*.02f));
        int w=5-j*5/h;
        c.rect(u-w,220-j,w*2,2,shade(i%2?0x3751:0x1613,108+j*147/h));
      }
    }
  }
};
}
