#pragma once
#include "graphics.h"

namespace reef {
inline void petal(Canvas &c,int x,int y,int r,Color col) {
  for(int i=0;i<5;i++){
    int dx=int(r*wave(i*.2f)),dy=int(r*wave(i*.2f+.25f));
    c.disk(x+dx,y-dy,r*3/4+1,col);
    c.disk(x+dx/2,y-dy/2,r/2,rgb(255,159,109));
  }
  c.disk(x,y,r/2+1,rgb(255,235,122));
}
struct Garden {
  enum State { Idle,Working,Hold,Rest,RestHold,Done };
  State state=Idle;
  bool demo=false;
  uint32_t left=1500000;
  unsigned blossoms=0;
  uint32_t duration() const {return demo?25000:1500000;}
  uint32_t breakTime() const {return demo?5000:300000;}
  bool growing() const {return state==Working || state==Hold;}
  bool resting() const {return state==Rest || state==RestHold;}
  bool active() const {return state==Working || state==Rest;}
  void reset(bool quick=false) {demo=quick;state=Idle;left=duration();}
  void toggle() {
    switch(state) {
      case Idle: case Done: if(state==Done)demo=false;left=duration();state=Working;break;
      case Working: state=Hold; break;
      case Hold: state=Working; break;
      case Rest: state=RestHold; break;
      case RestHold: state=Rest; break;
    }
  }
  // Use the full elapsed interval even if rendering was suspended for minutes.
  void advance(uint32_t ms) {
    if(!active()) return;
    if(state==Working && ms>=left) {
      ms-=left; left=breakTime(); state=Rest;
      if(!demo && blossoms<999) ++blossoms;
    }
    if(ms>=left) {left=0;state=Done;} else left-=ms;
  }
  void draw(Canvas &c,float t) const {
    bool bloom=resting() || state==Done;
    float p=bloom?1.f:1.f-float(left)/duration();
    int stage=int(p*5);
    const Color jade=rgb(86,224,154),lime=rgb(188,239,102);
    for(int i=0;i<46;i++) {
      int x=16+(i*83)%211,y=25+(i*47)%115+int(6*wave(i*.43f+t*.09f));
      c.disk(x,y,i%3?0:1,shade(jade,75+int(44*wave(i*.3f+t*.21f))));
    }
    // Glazed terracotta pot, soil, seed and growing shoot.
    for(int j=0;j<27;j++){
      c.rect(81+j/3,140+j,78-2*(j/3),1,rgb(183,78,54));
      c.rect(86+j/3,140+j,58-j/2,1,rgb(241-j,131-j,79));
    }
    c.rect(76,135,88,10,rgb(255,163,99));
    c.rect(80,135,80,3,rgb(255,201,133));
    c.rect(85,131,70,4,rgb(117,72,57));
    for(int i=0;i<8;i++)c.disk(95+i*7,131,3+i%2,rgb(146,95,60));
    c.disk(120,128,6,rgb(255,198,101));c.disk(118,126,2,0xffff);
    int h=int(94*p),u=120+int(5*wave(t*.11f)*p),v=128-h;
    for(int j=0;j<h;j++) {
      int x=120+(u-120)*j/h+int(4*wave(.8f*j/h));
      c.disk(x,128-j,2,jade);
    }
    for(int i=0;i<6;i++) {
      int offset=7+i*11;
      if(h<=offset)break;
      int width=limit((h-offset)*2,0,30-i*2),dir=i%2?-1:1;
      int root=120+(u-120)*offset/h+int(4*wave(.8f*offset/h));
      for(int j=0;j<width;j++){
        int x=root+dir*j,y=128-offset-j/2;
        int w=(width-j)*j/width;
        c.rect(x,y-w,1,w+1,i%2?lime:jade);
        c.rect(x,y+1,1,w,rgb(28,148,111));
      }
    }
    if(bloom) {
      petal(c,u,v,11,rgb(255,110,144));
      for(int k=0;k<2;k++){
        int x=120+int(72*wave(t*.095f+k*.5f)),y=58+int(19*wave(t*.18f+k*.32f));
        int w=4+int(2*wave(t*2.7f)); Color a=k?0xff62:0x8eff;
        c.disk(x-w,y-2,w,a);c.disk(x+w,y-2,w,a);c.rect(x-1,y-3,3,9,0x8ac8);
      }
    } else if(stage>=4) {
      c.disk(u,v,8,rgb(248,91,133));c.disk(u-2,v-2,5,rgb(255,171,166));
      c.disk(u,v+6,5,jade);
    }
    for(unsigned i=0;i<blossoms && i<8;i++) {
      int x=i<4?21+i*14:177+(i-4)*14,y=160-int(i%3)*5;
      c.rect(x,y,1,171-y,jade);petal(c,x,y,3,i%2?0xfd4f:0xfbf2);
    }
    unsigned s=(left+999)/1000;
    char label[]="00:00";
    label[0]+=s/600;label[1]+=s/60%10;label[3]+=s/10%6;label[4]+=s%10;
    c.digits(120,184,label,4,bloom?0xff4e:0xe7ff);
    if(state==Hold||state==RestHold){c.rect(51,188,4,17,0xfcca);c.rect(58,188,4,17,0xfcca);}
    for(int i=0;i<25;i++)c.rect(46+i*6,222,4,3,i<p*25?jade:0x1a4a);
  }
};
}
