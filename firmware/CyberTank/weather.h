#pragma once
#include "graphics.h"

namespace reef {
struct Weather {
  // Rain, snow, cherry blossom, fireflies, maple leaves, surf, night sky.
  static constexpr int Count=7;
  int kind=0;
  void next(){kind=(kind+1)%Count;}
  static void pine(Canvas &c,int x,int y,int h,bool snow) {
    c.rect(x-2,y-h,4,h,0x5208);
    for(int j=0;j<4;j++){
      int top=y-h+j*h/6;
      for(int k=0;k<h/3;k++){
        int w=k*(6+j)/10;
        c.rect(x-w,top+k,2*w+1,1,snow&&k<h/5?rgb(187,227,242):
            k<h/4?rgb(37,117,111):rgb(15,67,80));
      }
    }
  }
  void draw(Canvas &c,float t) const {
    const Color sky[]={0x3295,0x3277,0x6150,0x138e,0x990c,0x9279,0x2954};
    const Color sun[]={0xb75c,0xffff,0xfdd9,0xff53,0xfe49,0xffac,0xc7ff};
    int k=kind;
    Random seed; // Fixed geography, independent of frame cadence.
    for(int y=12;y<146;y++) {
      int w=limit(53+(y-12)*3,0,117);
      c.rect(120-w,y,w*2,1,shade(sky[k],(y-12)*180/134));
    }
    for(int i=0;i<(k==6?169:40);i++) {
      int x=seed.get(222)+9,y=seed.get(126)+9;
      Color s=shade(sun[k],130+int(99*wave(t*.22f+i*.145f)));
      c.dot(x,y,s);
      if(k==6 && i%14==0){c.rect(x-1,y,3,1,s);c.rect(x,y-2,1,5,s);}
    }
    if(k==6){
      for(int i=0;i<430;i++) {
        int u=seed.get(226)+6,v=122-u/2+seed.get(28)-seed.get(28);
        if(v<8 || v>133)continue;
        int value=98+int(65*wave(t*.13f+i*.22f));
        c.dot(u,v,shade(i%2?0xb53f:0x8ebf,value));
      }
    }
    int sx=k==5?96:157,sy=k==5?103:66;
    int r=k==5?31:22;
    for(int j=7;j>0;j--)c.disk(sx,sy,r+j,shade(sky[k],172-j*10));
    c.disk(sx,sy,r,sun[k]);
    if(k==3 || k==6)c.disk(sx-8,sy-6,20,shade(sky[k],79));
    if(k==5 || k==4) for(int i=1;i<5;i++)c.rect(sx-r,sy+i*6,r*2,2,shade(sky[k],142));
    if(k!=5)for(int layer=0;layer<3;layer++)for(int x=3;x<237;x++) {
      float f=x*(.009f+.001f*layer)+layer*.17f;
      int y=105+layer*16+int(12*wave(f)+5*wave(f*3)+2*wave(f*7));
      c.rect(x,y,1,146-y,shade(k==4?0xe38a:k==2?0xa475:0x34b8,143-layer*43));
      if(k==1 && !layer)c.rect(x,y,1,3,0x9e39);
    }
    for(int y=146;y<229;y++)c.rect(3,y,234,1,shade(k==5?0x25db:sky[k],124-(y-146)));
    for(int i=0;i<110;i++) {
      int y=147+seed.get(80),x=sx+int(5*wave(t*.22f+i))+(seed.get(69)-34)*(y-120)/87;
      c.rect(x,y,seed.get(11)+1,1,shade(sun[k],112+int(69*wave(t*.4f+i*.06f))));
    }
    for(int i=0;i<60;i++) {
      int x=seed.get(208)+7,y=149+seed.get(71);
      c.rect(x+int(6*wave(i*.27f+t*.18f)),y,seed.get(13)+1,1,shade(0x65bd,98));
    }
    if(k==5) {
      for(int x=3;x<237;x++) {
        int y=192+int(5*wave(x*.014f+t*.07f)+8*wave(t*.134f)+x*.056f);
        c.rect(x,y,1,229-y,0xce6e);
        c.rect(x,y-4,1,4,0x8fbf);c.rect(x,y,1,2+x%3,0xefff);
        c.dot(x,y+9+x%9,0xe70f);
      }
      for(int i=0;i<4;i++) {
        int x=13+(int(t*9)+i*31)%205,y=51+i%3*9,w=int(3*wave(t*.68f+i*.31f));
        c.line(x-4,y-2+w,x,y,0xffdc);c.line(x,y,x+4,y-2+w,0xffdc);
      }
      for(int j=0;j<6;j++)c.rect(167+j,162+j,32-j*2,1,0x2810);
      c.rect(181,134,1,28,0xffdc);
      for(int j=0;j<23;j++) c.rect(183,136+j,1+j/2,1,0xffbd);
    } else {
      for(int i=0;i<2;i++)for(int x=0;x<84;++x){
        int h=limit(17-x/5+int(6*wave(x*.02f)),0,30);
        c.rect(i?236-x:x+3,229-h,1,h,0x0927);
      }
      if(k==0 || k==1 || k==3 || k==6) {
        for(int i=0;i<11;i++)pine(c,i<6?9+i*10:230-(i-6)*9,225-i%3*4,34+seed.get(54),k==1);
        if(k==1 || k==0) {
          c.rect(53,171,50,29,0x520c);c.rect(62,177,11,13,0xf6e9);c.rect(83,177,11,13,0xfcc7);
          for(int i=0;i<2;i++){c.rect(67+i*21,177,1,13,0x6207);c.rect(62+i*21,183,11,1,0x6207);}
          for(int i=0;i<22;i++)c.rect(78-3*i/2,149+i,3*i+1,1,k==1?0xe79f:0x21d0);
          c.rect(45,170,67,4,k==1?0x9dfa:0x4636);
          c.rect(42,200,76,5,0x1a30);
        }
      } else {
        // A flowering branch over water.
        for(int j=0;j<13;j++) {
          c.line(3,110+j,10+j/3,97,0x49aa);
          c.line(4+j,99,8+j/2,77,0x49aa);
          c.line(4+j,99,4,128-j/2,0x49aa);
        }
        for(int i=0;i<110;i++) {
          int y=105-i*3/5+int(9*wave(i*.011f));
          c.disk(5+i,y,6-i/20,0x49aa);
          if(i%22==0)c.line(5+i,y,29+i,y+18,0xb354);
        }
        for(int i=0;i<112;i++) {
          int x=9+seed.get(116),y=99-x/2+seed.get(29)-14;
          c.disk(x,y,2+seed.get(5),k==2?(i%2?0xc3b2:0xfd17):(i%2?0xda28:0xfce4));
          c.disk(x-1,y-2,2,k==2?0xff5c:0xff09);
        }
      }
    }
    if(k==6){
      for(int i=0;i<2;i++) {
        float q=t*.19f+i*.41f;q-=int(q);
        if(q>.24f)continue;
        for(int j=0;j<37;j++)c.dot(187+i*14-int(q*583)+j,21+i*13+int(q*309)-j/2,shade(0xcfff,249-j*6));
      }
    } else if(k!=5)for(int i=0;i<(k<2?82:27);i++) {
      int x=seed.get(211)+14,y=seed.get(222)+6;
      if(!k) {
        y=(int(t*(130+i%7*13))+y)%212+6;
        c.line(x-y/8+12,y,x-y/8+11,y+7,0x655a);
        if(i<13){
          int w=int(t*14+i)%10,b=149+i*31%66;
          c.rect(x-w,b,2*w,1,shade(0x8edd,250-20*w));
        }
      } else if(k==3) {
        x+=int(12*wave(t*.09f+i*.32f));y=118+y/2+int(11*wave(t*.128f+i*.43f));
        int v=140+int(109*wave(t*.3f+i*.77f));
        if(v>127)c.disk(x,y,4,shade(0x56c5,v/2));
        c.disk(x,y,v<95?1:2,shade(0xcfe6,v));c.dot(x,y,shade(0xffff,v));
      } else {
        y=7+int(y+t*(13+i%11))%219;
        x+=int(11*wave(t*.19f+.073f*i+y*.005f));
        int dx=int(3*wave(t*.65f+i*.24f));
        if(k==1)c.disk(x,y,i%3?1:2,i%3?0xa69e:0xffff);
        else {c.disk(x,y,2,k==2?0xfd9a:0xfb27);c.line(x-dx,y-2,x+dx,y+2,k==2?0xffdf:0xff06);}
      }
    }
  }
};
}
