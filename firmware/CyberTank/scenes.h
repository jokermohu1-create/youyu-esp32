#pragma once
#include "graphics.h"

namespace reef {
struct LocalClock {
  int year=0, month=1, day=1, hour=0, minute=0, second=0;
  uint32_t fraction=0;
  bool details=false;
  static int days(int y,int m) {
    static const int table[]={31,28,31,30,31,30,31,31,30,31,30,31};
    return table[m-1]+(m==2 && y%4==0 && (y%100!=0 || y%400==0));
  }
  bool set(int y,int m,int d,int h,int mi,int s) {
    if(y<2000 || y>9999 || m<1 || m>12 || d<1 || d>days(y,m) ||
       h<0 || h>=24 || mi<0 || mi>=60 || s<0 || s>=60) return false;
    year=y; month=m; day=d; hour=h; minute=mi; second=s; fraction=0;
    return true;
  }
  void advance(uint32_t ms) {
    if(!year) return;
    fraction+=ms%1000;
    uint32_t total=second+60*(minute+60*hour)+ms/1000+fraction/1000;
    fraction%=1000;
    second=total%60; minute=(total/60)%60; hour=(total/3600)%24;
    for(uint32_t i=0;i<total/86400;i++) {
      if(++day>days(year,month)) {
        day=1;
        if(++month==13) {month=1; ++year;}
      }
    }
    if(year>9999) year=0;
  }
  static void pair(char* dest, int n) {
    dest[0]=char('0'+n/10);dest[1]=char('0'+n%10);
  }
  void draw(Canvas &c) const {
    Color ice=rgb(213,254,244),teal=rgb(37,220,196);
    char hm[]="--:--";
    if(year) {
      pair(hm,hour);pair(hm+3,minute);
      for(int k=0;k<60;k++) {
        float turn=k/60.f;
        int x=120+int(109*wave(turn)/1.12f),y=120-int(109*wave(turn+.25f)/1.12f);
        // Keep the arc clear of the digits.
        if(mag(y-120)<39) continue;
        c.disk(x,y,k%5?1:2,k<=second?teal:rgb(20,65,77));
      }
    }
    c.digits(120,92,hm,8,ice);
    if(!year) c.digits(120,174,"SET",3,teal);
    else if(details) {
      char date[]="0000-00-00",ss[]="00";
      pair(date,year/100);pair(date+2,year%100);
      pair(date+5,month);pair(date+8,day);pair(ss,second);
      c.digits(120,58,date,2,teal);
      c.digits(120,165,ss,4,teal);
    }
  }
};

struct Burst {
  float age=0, x=0, y=0, twist=0;
  Color color=0;
};
struct Fireworks {
  Burst bursts[6];
  int cursor=0;
  float timer=0;
  bool automatic=true;
  void launch(Random &r) {
    static const Color palette[]={0xfbb6,0xff05,0x66ff,0x97f7,0xdd5f,0xfd4c};
    Burst &b=bursts[cursor];
    cursor=(cursor+1)%6;
    b.x=54+r.get(133);b.y=46+r.get(68);b.color=palette[r.get(6)];
    b.age=.001f;b.twist=r.get(24)*.013f;
    timer=2.7f;
  }
  void step(float dt,Random &r) {
    for(auto &b:bursts) if(b.age>0) {
      b.age+=dt;if(b.age>=2.35f) b.age=0;
    }
    timer-=dt;
    if(automatic && timer<=0) launch(r);
  }
  void draw(Canvas &c) const {
    for(int i=0;i<39;i++) c.dot((i*83)%240,(i*131)%200,rgb(73,93,128));
    for(auto &b:bursts) if(b.age>0) {
      for(int k=0;k<9;++k) {
        float p=(b.age-k*.023f)/.85f;
        if(p>=0 && p<1) {
          int x=int(120+(b.x-120)*p);
          int y=int(b.y+(228-b.y)*(1-p)*(1-p));
          c.disk(x,y,k?1:2,k?shade(b.color,247-25*k):0xffff);
        }
      }
      for(int i=0;i<54;i++) {
        float phase=i*.381966f+b.twist;
        float speed=78+(i*37)%100;
        float dx=wave(phase), dy=wave(phase+.25f);
        int px=0,py=0;
        for(int k=5;k>=0;k--) {
          float p=b.age-.85f-k*.042f;
          if(p<0 || p>1.28f) continue;
          float radius=speed*p/(1+.9f*p);
          int x=int(b.x+dx*radius);
          int y=int(b.y+dy*radius+31*p*p);
          int v=int((1-p*p*.60f)*(255-k*39));
          Color light=shade(p<.12f?0xffff:b.color,v);
          if(k<5 && px) c.line(px,py,x,y,light);
          if(k==0) c.disk(x,y,1,i%4?light:shade(0xffff,v));
          px=x;py=y;
        }
      }
    }
  }
};

struct Bonsai {
  float drops=0;
  uint8_t growth=0;
  void water() {
    if(drops<=0 && growth<3) ++growth;
    drops=2.6f;
  }
  static void branch(Canvas &c,int x,int y,int u,int v,int r,int end) {
    for(int k=0;k<=50;++k) {
      int a=x+(u-x)*k/50,b=y+(v-y)*k/50,w=r+(end-r)*k/50;
      c.disk(a,b,w,rgb(125,68,52));c.disk(a-w/3,b,w*2/3,rgb(190,114,70));
    }
  }
  void draw(Canvas &c,float t) const {
    c.disk(164,56,26,rgb(249,208,129));c.disk(155,51,23,0);
    branch(c,111,190,137,167,10,8);branch(c,137,167,101,132,8,6);
    branch(c,101,132,124,105,6,5);branch(c,124,105,95,87,5,3);
    branch(c,95,87,112,67,4,1);branch(c,112,67,95,48,3,1);
    branch(c,111,133,161,132,5,3);branch(c,161,132,188,106,3,1);
    branch(c,153,131,153,114,3,1);branch(c,109,143,75,125,4,3);
    branch(c,75,125,46,126,3,1);branch(c,77,128,62,105,3,1);
    branch(c,110,114,148,83,4,1);branch(c,98,84,67,71,3,1);
    static const int clusters[][3]={{41,122,24},{70,105,25},{151,109,25},
      {187,99,26},{133,81,22},{67,68,25},{99,48,32}};
    Random seed;
    for(int i=0;i<7;i++) {
      int x=clusters[i][0]+int(2*wave(t*.21f+.12f*i)),y=clusters[i][1];
      int spread=clusters[i][2];
      for(int j=0;j<65;j++) {
        int dx=seed.get(2*spread)-spread,dy=seed.get(15)-8+dx*dx/80;
        Color leaf=dy>3?rgb(25,110,88):dy>-2?rgb(44,164,101):rgb(144,216,104);
        c.disk(x+dx,y+dy,2+seed.get(4),leaf);
        if(j%8==0) c.rect(x+dx-1,y+dy-3,3,2,rgb(210,239,131));
      }
      if(growth>0 && i%3<growth) {
        int u=x+8,v=y-5;
        c.disk(u,v,4,rgb(245,117,148));c.disk(u-3,v+1,2,rgb(255,178,192));
        c.disk(u,v,1,0xffff);
      }
    }
    int falling=int(t*21)%168;
    if(falling<104) c.rect(64+int(9*wave(t*.45f)),121+falling,4,3,rgb(165,213,94));
    c.rect(71,211,19,5,0xb308);c.rect(150,211,19,5,0xb308);
    for(int j=0;j<21;++j) c.rect(60+j,191+j,120-2*j,1,rgb(141+3*j,65+j,45));
    c.rect(56,186,128,9,rgb(208,102,64));c.rect(57,186,126,2,rgb(255,176,93));
    c.rect(75,198,90,2,rgb(249,166,122));
    if(drops>0) for(int k=0;k<22;k++) {
      float age=2.6f-drops-k*.062f;
      if(age<0 || age>1) continue;
      int x=45+(k*47)%150, y=int(9+168*age*age);
      c.rect(x,y,2,6,0x87ff); c.disk(x,y+6,2,0x365e);
    }
  }
};
} // namespace reef
