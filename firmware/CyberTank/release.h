#pragma once
#include "aquarium.h"

namespace reef {
// Monochrome glyphs, rasterized locally by the browser. Only the current
// animation needs the bitmap. It is never serialized to settings or logs.
struct Release {
  static constexpr int Width=96, Height=20, Bytes=Width*Height/8, Count=5;
  uint8_t mask[Bytes]={};
  int style=0;
  uint32_t elapsed=0;
  bool playing=false;
  void forget(){for(auto &b:mask)b=0;}
  void cancel(){forget();elapsed=0;playing=false;}
  void start(int n) {
    style=limit(n,0,Count-1);
    bool any=false;for(auto b:mask)any|=b!=0;
    if(!any){ // An anonymous pixel storm cloud when no text is supplied.
      for(int y=2;y<18;y++)for(int x=32;x<64;x++){
        int dx=x-48,dy=y-9;
        if(dx*dx+dy*dy<60 || (mag(dx)-8)*(mag(dx)-8)+(dy-3)*(dy-3)<34)
          if(!((x==44||x==52)&&y>=9&&y<=11))
            mask[y*12+x/8]|=1u<<(x%8);
      }
    }
    elapsed=0;playing=true;
  }
  void step(uint32_t ms){
    if(!playing)return;
    if(ms>=4800-elapsed)cancel(); else elapsed+=ms;
  }
  void draw(Canvas &c,float t,const Aquarium &a) const {
    float s=elapsed*.001f;
    const Color colors[]={0xff6a,0x77f9,0xca7f,0xfcf8,0x8eff};
    Color accent=colors[style];
    for(int i=0;i<56;i++) {
      int x=10+(i*89)%220,y=225-(int(t*(3+i%8))+i*53)%213;
      c.disk(x,y,i%10==0?1:0,shade(accent,100+int(60*wave(i*.083f+t*.24f))));
    }
    if(!playing){
      // Floating paper envelope with a loose seal.
      int y=94+int(5*wave(t*.22f));
      c.rect(74,y,92,56,shade(accent,168));c.rect(78,y+3,84,49,0x18c8);
      for(int i=0;i<33;i++)
        c.rect(74+i*4/3,y+i,92-2*(i*4/3),1,shade(accent,252-i*2));
      for(int i=0;i<3;i++){
        c.line(76+i,y+53,110,y+28,accent);c.line(164-i,y+53,130,y+28,accent);
      }
      c.disk(120,y+29,9,0xf270);c.disk(118,y+26,3,0xfcf5);
      for(int i=0;i<5;i++) {
        int x=44+i*37,y0=170-(int(t*22)+i*37)%119;
        c.rect(x-3,y0,7,1,accent);c.rect(x,y0-3,1,7,accent);
      }
      return;
    }
    float p=limit((s-1.05f)/3.45f,0.f,1.f);
    if(style==2 && p>0) {
      for(int j=0;j<95;j++){
        float q=j*.061f+t*.36f;
        int r=19+j/2;
        c.disk(120+int(r*wave(q)),120+int(.48f*r*wave(q+.25f)),1,shade(accent,165-j));
      }
    }
    for(int j=0;j<Height;j++)for(int i=0;i<Width;i++) {
      if(!(mask[j*12+i/8]&(1u<<(i%8))))continue;
      int h=(i*571+j*349+i*j*31)%997;
      float x=(i-48)*2.f,y=(j-10)*2.f,angle=h*.0037f;
      float q=limit(p*1.3f-h*.00026f,0.f,1.f);
      int size=2;
      switch(style){
        case 0: {
          float radius=(120+h%100)*q*(2-q);
          x=x*(1-q)+radius*wave(angle);y=y*(1-q)+radius*wave(angle+.25f)+134*q*q;
          if(q>.15f)size=1;
          break;
        }
        case 1: if(x<310*p-130+5*wave(j*.1f))continue;break;
        case 2: {
          float dx=x*(1-q),dy=y*(1-q),r=q*1.6f;
          x=dx*wave(r+.25f)-dy*wave(r);y=dy*wave(r+.25f)+dx*wave(r);break;
        }
        case 3: x+=q*(115+h%180);y+=q*(h%156-95+32*wave(q+angle));break;
        case 4: {
          int u=i/16;
          x+=10*q*wave(q*2+u*.32f);y-=q*q*(164+u*14);break;
        }
      }
      Color col=q<.02f?0xefff:h%3?accent:0xffff;
      if(style==0 && q>.03f)col=colors[h%Count];
      c.rect(120+int(x),120+int(y),size,size,shade(col,255-int(255*q*q*q)));
    }
    if(style==1)for(int k=0;k<a.school.count;k++){
      int row=(k+1)/2;
      Fish f={float(310*p-28-row*19),float(119+(k%2?1:-1)*row*23),0,0,t*3+k*.28f,1,2};
      a.sprite(c,k,f);
    }
    if(style==4)for(int i=0;i<6;i++) {
      float q=limit(p*1.3f-.13f,0.f,1.f);
      int x=40+i*32+int(10*q*wave(q*2+i*.32f)),y=120-int(q*q*(164+i*14));
      for(int n=0;n<48;n++)c.dot(x+int(19*wave(n/48.f)),y+int(24*wave(n/48.f+.25f)),0x2478);
      c.rect(x-9,y-17,4,2,0xd7ff);
    }
  }
};
}
