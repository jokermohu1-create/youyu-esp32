#pragma once
#include "graphics.h"
#include "bed_motion.h"

namespace reef {
// Anchors are the bottom centre of each animal, in the upright scene.
struct Seabed {
  static void eyes(Canvas &c,int x,int y,int dx,float t){
    for(int d=-1;d<=1;d+=2){
      int u=x+d*dx;
      if((int(t*12)%57)==0) {c.rect(u-2,y,5,1,0x1067);continue;}
      c.disk(u,y,3,0xfffc);c.disk(u,y+1,2,0x0865);c.dot(u-1,y,0xffff);
    }
  }
  static void crab(Canvas &c,int x,int y,float t,float cheer){
    const Color red=0xfa05,orange=0xfc05;
    const int lift=int(1.3f*wave(t*2));
    for(int d=-1;d<=1;d+=2){
      for(int k=0;k<3;k++){
        int u=x+d*(10+k*3),v=y-6+k;
        float gait=(x-120)*.06666667f+k*.3333f+(d<0?.5f:0);
        int end=u+d*3+BedMotion::roundPixel(3*wave(gait));
        int foot=y-int(3*limit(wave(gait+.25f),0.f,1.f));
        for(int w=0;w<2;w++){
          c.line(x+6*d,y-6+w,u,v-2+w,red);
          c.line(u,v-2+w,end,foot+w-1,k==0?red:orange);
        }
      }
      int grab=int(4*wave(t*.75f+d*.19f)-cheer*7);
      int u=x+d*18,v=y-16+grab;
      for(int w=-1;w<=1;w++)c.line(x+d*8,y-9+w,u,v+2+w,red);
      c.disk(u,v,5,red);c.disk(u,v-1,4,orange);
      // Open the space between the two tips as each claw rises.
      c.rect(u-5,v-6,3,6,0xff0a);c.rect(u+2,v-6,3,6,0xfc26);
      if(grab>0)c.rect(u-3,v-5,6,2,red);
    }
    int v=y-10+lift;
    c.rect(x-10,v-5,21,12,red);c.rect(x-8,v-7,17,15,red);
    c.rect(x-11,v-3,23,7,0xff45);c.rect(x-9,v-5,19,8,0xfc67);
    c.rect(x-7,v+3,15,3,0xff0c);
    eyes(c,x,v-6,5,t);
    c.rect(x-2,v+1,5,1,0x5805);c.dot(x-3,v,0x5805);c.dot(x+3,v,0x5805);
    c.rect(x-9,v,3,2,0xfb10);c.rect(x+7,v,3,2,0xfb10);
  }
  static void star(Canvas &c,int x,int y,float t,float spin){
    int v=y-14;
    for(int arm=0;arm<5;arm++){
      float a=arm*.2f+(x-120)*.006f+.035f*wave(t/3.f)+spin;
      for(int j=13;j>=0;j--){
        float bend=.04f*wave(t*.75f+arm*.2f)*j/13;
        int u=x+int(j*wave(a+bend)),w=v-int(j*wave(a+bend+.25f));
        int r=1+(13-j)*4/13;
        c.disk(u,w+1,r,0xe227);c.disk(u,w,r,j<6?0xfd22:0xfe05);
        if(j%3==1)c.disk(u,w,j>8?0:1,0xfff4);
      }
    }
    c.disk(x,v,6,0xfba8);c.disk(x,v,4,0x063b);c.disk(x,v,2,0x8ffb);
    c.dot(x-1,v-1,0xffff);
  }
  static void octopus(Canvas &c,int x,int y,float t,float cheer){
    float jet=BedMotion::thrust(t*.5f);
    int v=y-14-BedMotion::roundPixel(10*jet+3*cheer);
    // Eight flexible arms with an outward curl and two rows of suckers.
    for(int i=0;i<8;i++){
      for(int j=0;j<10;j++){
        float phase=t*.67f+i*.125f+j*.05f;
        int u=x+(2*i-7)*(8+j-int(5*jet))/8+int(j*.36f*wave(phase));
        int w=v+3+j+int(j*(jet*.49f-wave(phase+.25f)*.23f));
        c.disk(u,w,2,i%2?0x8a1d:0xc317);
        if(j>=6 && !(j%3))c.disk(u,w,1,0xfdfb);
      }
    }
    for(int d=-1;d<=1;d+=2){
      int u=x+d*11;
      c.disk(u,v-6+int(2*wave(t*.79f)),4,0x96ff);
      c.disk(u,v-5,3,0x737e);
    }
    c.disk(x,v-3,11,0x891c);c.disk(x,v-5,10,0xb45f);
    c.disk(x-3,v-9,4,0xd59f);c.rect(x-6,v-11,4,2,0xffdf);
    c.rect(x-10,v,21,4,0xc45f);
    eyes(c,x,v-2,5,t+.9f);c.disk(x,v+3,2,0xff3a);c.dot(x,v+3,0x4893);
    c.rect(x-10,v+1,3,1,0xfb55);c.rect(x+8,v+1,3,1,0xfb55);
  }
  static void bubble(Canvas &c,int x,int y,int r){
    // Draw just the rim so the water and fish show through.
    for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++){
      int d=i*i+j*j;
      if(d<=r*r && d>(r-1)*(r-1))c.dot(x+i,y+j,i+j<0?0x9fff:0x24b8);
    }
    c.dot(x-1,y-r+1,0xffff);
  }
  static void sponge(Canvas &c,int x,int y,float t,float cheer){
    c.disk(x-7,y-4,6,0x1cda);c.disk(x+9,y-3,5,0x0538);
    for(int i=0;i<3;i++){
      int u=x+(i-1)*9,h=15+(i==1?9:i==0?3:0)+BedMotion::roundPixel(3.5f*wave(t*.5f+i*.3f)+3*cheer);
      int drift=(i-1)*3+BedMotion::roundPixel(6*wave(t/3.f-i*.065f));
      for(int j=0;j<h;j++){
        int a=u+j*j*drift/(h*h);
        c.rect(a-4,y-j,9,1,j>5?0xda48:0xb987);
        c.rect(a-3,y-j,6,1,j>5?0xfe06:0xfca9);
        if(j%6==3)c.disk(a+j%4-2,y-j,1,0xe328);
      }
      u+=drift;
      c.rect(u-5,y-h-1,11,4,0xffaf);c.rect(u-3,y-h,7,2,0x9989);
      float age=BedMotion::phase(t*(i==1?.5f:.75f)+i*.34f);
      int bx=u+int(3*wave(age+i*.3f));
      int by=y-h-4-int(age*28);
      if(age<.91f)bubble(c,bx,by,age<.35f?2:3);
      if(cheer>.3f)bubble(c,u-2,y-h-7-int(9*cheer),2);
    }
  }
  static void animal(Canvas &c,int type,int x,int y,float t,int greeting=-1){
    float p=greeting<0?0.f:limit(greeting/2200.f,0.f,1.f);
    float cheer=BedMotion::thrust(p*3);
    switch(type) {
      case 1:crab(c,x,y,t,cheer); break;
      case 2:star(c,x,y,t,p*p*(3.f-2.f*p)); break;
      case 3:octopus(c,x,y,t,cheer); break;
      case 4:sponge(c,x,y,t,cheer); break;
    }
  }
  static void draw(Canvas &c,int resident,float t,int greeting=-1) {
    if(!resident)return;
    if(resident==5){
      auto path=BedMotion::trail(t);
      animal(c,1,path.crab,226,t,greeting);
      animal(c,2,path.star,228,t,greeting);
      animal(c,3,path.octopus,227,t,greeting);
      animal(c,4,path.root,226,t,greeting);
    } else {
      animal(c,resident,BedMotion::solo(resident,t),227,t,greeting);
    }
  }
};
}
