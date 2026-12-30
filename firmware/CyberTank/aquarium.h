#pragma once
#include "patterns.h"
#include "seabed.h"
#include "lagoon.h"

namespace reef {
struct Fish {
  float x,y,vx,vy,phase;
  int facing,scale;
};
struct Pellet { float x,y,age; unsigned batch; };
struct Aquarium {
  School school;
  Lagoon lagoon;
  unsigned batch=0;
  Fish fish[MaxFish]={{99,96,16,3,0,1,3},{168,148,-23,0,1,-1,2},{153,48,-13,-3,2,-1,2},
      {76,166,16,-4,3,1,2},{48,54,23,-2,4,1,2}};
  // Each non-null pointer refers to a persistent 25 x 14 RGB565 image.
  // Zero is transparent. An empty slot keeps its built-in fish.
  const Color* art[MaxFish]={};
  bool useArt(int slot,const FishArt &image) {
    if(slot<0 || slot>=MaxFish) return false;
    for(Color pixel : image) if(pixel) {art[slot]=image;return true;}
    art[slot]=nullptr;
    return false;
  }
  Pellet food[15]={};
  unsigned eaten=0;
  // A knock temporarily overrides food pursuit. Existing pellets keep falling.
  float alarm=0;
  void startle() {
    if(alarm>0) return;
    alarm=.9f;
    for(int i=0;i<school.count;++i) {
      Fish &f=fish[i];
      float margin=14*f.scale+2;
      f.facing=f.x<margin+31?1:f.x>239-margin-31?-1:f.x<120?-1:1;
      f.vx=f.facing*(150.f+i*14);
      f.vy=i==0?58.f:i==1?92.f:-80.f;
      if(f.y<65) f.vy=85;
      if(f.y>155) f.vy=-85;
    }
  }
  void clearFood() { for(auto &p:food) p.age=0; }
  void feed(Random &r, int x) {
    int amount=5;
    if(!++batch)++batch;
    lagoon.ripple(x,12);
    for(auto &p:food) if(p.age<=0) {
      p={float(limit(x+r.get(53)-26,24,215)),float(8+r.get(14)),0.01f,batch};
      if(--amount==0) break;
    }
  }
  void step(float dt, float t) {
    alarm=alarm>dt?alarm-dt:0.f;
    for(auto &p:food) if(p.age>0) {
      p.age+=dt;
      p.y+=dt*(20+5*wave(p.x*0.013f+p.age*0.18f));
      if(p.y>=209 || p.age>9) p.age=0;
    }
    for(int i=0;i<school.count;i++) {
      Fish &f=fish[i];
      float margin=14*f.scale+2;
      float vx=(18+6*i)*f.facing;
      float vy=12*wave(t*(0.071f+0.018f*i)+0.24f*i);
      // Distribute five bodies over the water column, leaving space at the bottom.
      static const int crowded[MaxFish]={97,138,31,171,61};
      float homeY=school.count>=4?crowded[i]:i==0?101:i==1?147:52;
      vy+=(homeY-f.y)*0.24f;
      float best=1e6f;
      Pellet* target=nullptr;
      for(auto &p:food) if(p.age>0) {
        float dx=p.x-f.x, dy=p.y-f.y;
        float dist=dx*dx+dy*dy;
        if(dist<best) {best=dist; target=&p;}
      }
      float force=1.8f;
      if(alarm>0) {
        if(f.x<margin+7) f.facing=1;
        if(f.x>239-margin-7) f.facing=-1;
        vx=f.facing*(20+105*alarm*alarm);
        vy=(homeY-f.y)*1.6f;
        force=5;
      } else if(lagoon.guided) {
        // Fan out around the light. Keep the lead fish nearest the pearl.
        // Offsets remain continuous across the middle, including when the
        // pointer travels into a corner. Leave 42 pixels between swim lanes.
        const int ox[]={0,46,46,-46,-46},oy[]={0,42,-42,42,-42};
        float tx=i?limit(lagoon.gx,77,162)+ox[i]:limit(float(lagoon.gx),margin,239.f-margin);
        float ty=school.count==1?lagoon.gy:limit(lagoon.gy,68,120)+oy[i];
        if(tx-f.x>4)f.facing=1;
        else if(tx-f.x< -4)f.facing=-1;
        vx=limit((tx-f.x)*3.5f,-101.f,101.f);
        vy=limit((ty-f.y)*3.5f,-86.f,86.f);
        force=6.5f;
      } else if(target) {
        float dx=target->x-f.x,dy=target->y-f.y;
        int sign=dx>0?1:-1;
        float reach=10*f.scale;
        // Slow down near a pellet. Edge pellets remain reachable with the mouth.
        if(mag(int(dx))>7) f.facing=sign;
        vx=limit((dx-sign*reach*0.65f)*3,-83.f,83.f);
        vy=limit(dy*4,-77.f,77.f);
        if(dx*dx<(reach+7)*(reach+7) && dy*dy<120) {
          target->age=0;
          ++eaten;
          unsigned id=target->batch;
          if(id)for(auto &p:food)if(p.batch==id)p.batch=0;
          lagoon.ate(i,int(target->x),int(target->y),id!=0);
        }
        force=5.5f;
      } else {
        if(f.x<margin+9) f.facing=1;
        if(f.x>239-margin-9) f.facing=-1;
        vx=f.facing*(18+4*i+5*wave(f.phase*0.23f));
        if(school.count>=4) {
          vy=.56f*vy+.55f*(homeY-f.y);
          for(int j=0;j<school.count;j++)if(i!=j){
            const Fish &other=fish[j];
            float dx=other.x-f.x,dy=other.y-f.y;
            float span=(f.scale+other.scale)*12, gap=(f.scale+other.scale)*7;
            if(dx>-span && dx<span && dy>-gap && dy<gap)
              vy+=(homeY<crowded[j]?-1.f:1.f)*(gap-(dy<0?-dy:dy))*.9f;
          }
        }
      }
      f.vx+=(vx-f.vx)*dt*force;
      f.vy+=(vy-f.vy)*dt*force;
      f.x=limit(f.x+dt*f.vx,margin,239.f-margin);
      // Reserve room for the octopus at the top of its pulse.
      float floor=(school.resident==3 || school.resident==5)?184.f:194.f;
      f.y=limit(f.y+dt*f.vy,25.f,school.resident?floor-8*f.scale:190.f);
      f.phase+=dt*(alarm>0?2+3*alarm:target?3.2f:1.3f+i*.23f);
      if(f.phase>=10) f.phase-=10;
    }
  }

  static Color basePixel(int which,int i,int j) {
    static const char sprite[ArtHeight][ArtWidth+1]={
      "           ff            ",
      "         fffhhf          ",
      "       ffhhhhhfff        ",
      "ff     saaaaawwaaahh     ",
      "fhf   saaahhwwwahhaaah   ",
      "fhhf saahhwwwahhaaawwhh  ",
      "fhhhsaahhwwaahhaaaawwwha ",
      "fhhhaaahwwaaaffhaaawwwha ",
      "fhffsaawwaahfffaahhwwwahh",
      "fff  swwaafffhahhwwwwwh  ",
      "ff    sshhhhaahwwwwwws   ",
      "        sswwwwwwwwss     ",
      "          sssfffss       ",
      "             ff          "
    };
    static const Color palette[][5]={
      {rgb(255,119,27),rgb(253,65,31),rgb(255,195,79),rgb(255,247,208),rgb(187,56,35)},
      {rgb(28,177,238),rgb(31,80,221),rgb(92,244,255),rgb(222,253,255),rgb(24,93,159)},
      {rgb(255,123,171),rgb(197,62,143),rgb(255,187,198),rgb(255,242,219),rgb(154,54,115)},
      {0x0ef3,0x0472,0x8ff5,0xe7fe,0x0a4c},
      {0xfec4,0xe363,0xff36,0xfffd,0x8a47}
    };
    char ch=sprite[j][i];
    if(ch==' ') return 0;
    if(i==20 && j==7) return rgb(4,16,30);
    if(i==20 && j==6) return 0xffff;
    int q=ch=='a'?0:ch=='f'?1:ch=='h'?2:ch=='w'?3:4;
    return palette[which][q];
  }

  Color templatePixel(int which,int i,int j) const {
    int shape=silhouette(school.theme,which);
    return shape==0?basePixel(which,i,j):variantPixel(shape,which,i,j);
  }
  void drawFish(Canvas &c,int which) const {
    sprite(c,which,fish[which]);
  }
  void sprite(Canvas &c,int which,const Fish &f) const {
    const Color *custom=school.handDrawn?art[which]:nullptr;
    int shape=silhouette(school.theme,which);
    int s=f.scale, tail=int(wave(f.phase)*s*1.7f);
    for(int j=0;j<ArtHeight;j++) for(int i=0;i<ArtWidth;++i) {
      Color pixel=custom?custom[j*ArtWidth+i]:templatePixel(which,i,j);
      if(!pixel) continue;
      int x=int(f.x)+(i-12)*s*f.facing-s/2;
      int y=int(f.y)+(j-7)*s+int(wave(f.phase*.5f)*1.7f);
      if(i<6) y+=tail*(6-i)/6;
      if(!custom && shape==2 && (j<3 || j>9 || i<8))
        y+=int(wave(f.phase*.52f-.033f*i+.071f*j)*s*.64f);
      if(!custom && j>11 && i>=13 && i<=15) y+=tail/2;
      c.rect(x,y,s,s,pixel);
    }
    if(custom || shape) return; // The user controls every pixel, including the eye.
    int eye=int(f.x)+8*s*f.facing;
    int eyeY=int(f.y)-s/2+int(wave(f.phase*.5f)*1.7f);
    c.disk(eye,eyeY,s+1,rgb(255,254,227));
    c.disk(eye,eyeY,s,rgb(4,16,30));
    c.rect(eye-1,eyeY-1,s-1,s-1,0xffff);
  }

  int pick(int x,int y) const {
    for(int i=0;i<school.count;i++){
      const auto &f=fish[i];
      if(mag(x-int(f.x))<=12*f.scale && mag(y-int(f.y))<=7*f.scale)return i;
    }
    return -1;
  }
  void draw(Canvas &c,float t,bool hideLead=false,int light=0,int flowers=0) const {
    Lagoon::skyLight(c,t,light);
    // Sparse highlights keep the prism background dark.
    for(int i=0;i<31;i++) {
      int x=(i*71+11)%232+4;
      int y=214-(int(t*(10+i%7)+i*57)%208);
      x+=int(4*wave(t*.22f+i*.43f));
      if(i%4==0) {
        int r=2+i%3;
        c.disk(x,y,r,rgb(22,145,178));c.disk(x,y,r-1,0);
        c.rect(x-1,y-r,2,2,rgb(148,251,255));
      } else c.rect(x,y,1+i%2,1+i%2,rgb(28,104,133));
    }
    for(int i=0;i<22;i++) {
      int x=3+11*i;
      int y=6+int(2*wave(t*.25f+i*.17f));
      if(i%4!=1) c.rect(x,y,7+i%3,1,rgb(15,88,119));
    }
    for(int i=0;i<24;i++) {
      int x=i<12?3+i*5:181+(i-12)*5;
      int h=18+((i*47)%39)+(i%12==2?29:0);
      if(light)h=8+h*3/5;
      for(int j=0;j<h;j+=2) {
        int xx=x+int((3+j*.09f)*wave(t*.17f+j*.012f+i*.2f));
        int w=1+(h-j)*4/h;
        Color kelp=light==3?(i%3?0x3232:0x643a):light==2?(i%3?0x6851:0xd24e):
                   i%3==1?rgb(18,201,167):rgb(19,116,152);
        c.rect(xx,224-j,w,2,shade(kelp,95+150*j/h));
        if(j%12==0) c.rect(xx+(j%24?3:-3),222-j,4,3,light==3?0x4438:light==2?0xb271:rgb(38,167,134));
      }
    }
    for(int i=0;i<43;++i) {
      int x=(i*89)%244;
      int y=229+i%8-mag(x-120)/12;
      c.disk(x,y,i%5+3,rgb(12,49+i%4*9,77+i%3*9));
      c.rect(x-2,y-i%5-2,4,2,rgb(52,135,146));
    }
    Lagoon::reef(c,t,light,flowers);
    lagoon.visitors(c,t);
    if(alarm>0) {
      // Two expanding surface ripples, projected as ellipses.
      for(int n=0;n<2;++n) {
        float age=.9f-alarm-n*.14f;
        if(age<0 || age>.68f) continue;
        float r=4+age*124;
        Color col=shade(rgb(103,229,252),int(245-340*age));
        int x=120,y=12+int(r*.35f);
        for(int i=1;i<=40;++i) {
          int xx=120+int(r*wave(i/40.f)),yy=12+int(r*.35f*wave(i/40.f+.25f));
          c.line(x,y,xx,yy,col);x=xx;y=yy;
        }
      }
    }
    for(int k=school.count-1;k>=(hideLead?1:0);--k) drawFish(c,k);
    for(auto &p:food) if(p.age>0) {
      c.disk(int(p.x),int(p.y),3,rgb(252,126,33));
      c.rect(int(p.x)-1,int(p.y)-2,3,3,rgb(255,246,129));
    }
    lagoon.surface(c,t);
  }
};
} // namespace reef
