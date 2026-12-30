#pragma once
#include "commands.h"
#include <stdio.h>

namespace reef {
// The local USB setup accepts 8–16 decimal digits, including leading zeroes.
// This input is never a web command or part of a diagnostic reply.
inline bool validPin(const char *pin){
  size_t n=strlen(pin);
  if(n<8||n>16)return false;
  for(size_t i=0;i<n;++i)if(pin[i]<'0'||pin[i]>'9')return false;
  return true;
}
constexpr unsigned IdleFrameMs=80; // 12.5 fps when the SPI transfer fits
// Only a released button after setup can arm the gesture. GPIO0 is also BOOT.
struct PairKey {
  enum Press { None, Tap, Hold };
  uint32_t edge=0, start=0;
  bool raw=false, down=false, armed=false, fired=false;
  Press sample(bool pressed,uint32_t now) {
    if(pressed!=raw){raw=pressed;edge=now;}
    if(now-edge<35) return None;
    if(!raw) armed=true;
    if(down!=raw){
      down=raw;
      if(down){start=edge;fired=!armed;}
      else if(!fired)return edge-start>=2000?Hold:Tap;
    }
    if(down && !fired && now-start>=2000){fired=true;return Hold;}
    return None;
  }
};

struct Remote {
  enum Page { Hidden, Join, Open, Error };
  Page page=Hidden;
  bool active=false, eco=true;
  uint32_t shown=0, lastControl=0, lastMotion=0;
  void begin(uint32_t now){
    active=true;lastControl=lastMotion=now;
  }
  void show(Page p,uint32_t now){page=p;shown=now;}
  bool expired(uint32_t now)const{return active && now-lastControl>=1800000u;}
  bool updatePage(uint32_t now,bool joined){
    Page old=page;
    if(page!=Hidden){
      if(now-shown>=(page==Error?5000u:90000u))page=Hidden;
      else if(page==Join && joined)page=Open;
      else if(page==Open && !joined)page=Join;
    }
    return old!=page;
  }
  bool idle(uint32_t now)const{return eco && now-lastMotion>=60000u;}
  // The same physical key works with Wi-Fi off. Dismissing a code must
  // consume that tap, even when the overlay timed out during the press.
  void localTap(Tank &t,uint32_t now,bool startedOnPage){
    lastMotion=now;
    if(page==Hidden && !startedOnPage)t.handle(Event::Next);
    page=Hidden;
  }
  bool receive(Tank &t,const char* cmd,uint32_t now,bool automatic){
    if(!active)return false;
    if(*cmd){
      if(!strcmp(cmd,"eco on"))eco=true;
      else if(!strcmp(cmd,"eco off"))eco=false;
      else if(!phoneCommand(t,cmd))return false;
      // Only browser-initiated background time sync is exempt from idle limits.
      if(!automatic || strncmp(cmd,"time ",5))lastControl=lastMotion=now;
      page=Hidden;
    }
    return true;
  }
  int status(const Tank &t,char* json,size_t size,uint32_t now)const{
    const auto &l=t.aquarium.lagoon;
    const auto &s=t.aquarium.school;
    return snprintf(json,size,"[%d,%d,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d]",
      int(t.scene),int(t.garden.state),unsigned((t.garden.left+999)/1000),t.garden.blossoms,
      t.weather.kind,int(t.garden.demo),s.count,s.theme,s.resident,int(s.handDrawn),
      l.mode,l.pearls,int(l.jellyTime()),l.tour,t.light(),int(eco),int(idle(now)),int(t.clock.year!=0));
  }
};

// 4 modules of quiet zone, whole pixel cells, same optical transform as the tank.
struct PairImage {
  uint8_t cells[137]={}; // through version 4 (33 x 33)
  int side=0;
  void set(int x,int y){int i=y*side+x;cells[i/8]|=1u<<(i%8);}
  void draw(Canvas &c) const{
    if(side<21||side>33)return;
    int pitch=190/(side+8),width=(side+8)*pitch,corner=(Side-width)/2;
    c.rect(corner,corner,width,width,0xffff);
    for(int y=0,i=0;y<side;++y)for(int x=0;x<side;++x,++i)
      if(cells[i/8]&(1u<<(i%8)))
        c.rect(corner+(x+4)*pitch,corner+(y+4)*pitch,pitch,pitch,0);
  }
};

// Small alphabet for the two pairing screens, including manual fallback.
inline void pairLabel(Canvas &c,int y,const char *text,Color color){
  static const char chars[]="0123456789abcdefWI-FYouyDesk./HTP:RL";
  static const uint8_t rows[][7]={
    {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
    {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,1,14},
    {0,0,14,1,15,17,15},{16,16,22,25,17,17,30},{0,0,15,16,16,16,15},
    {1,1,13,19,17,17,15},{0,0,14,17,31,16,14},{6,9,8,30,8,8,8},
    {17,17,17,21,21,21,10},{14,4,4,4,4,4,14},{0,0,0,31,0,0,0},{31,16,16,30,16,16,16},
    {17,17,10,4,4,4,4},{0,0,14,17,17,17,14},{0,0,17,17,17,17,15},
    {0,17,17,17,15,1,14},{30,17,17,17,17,17,30},{0,0,14,17,31,16,14},
    {0,0,15,16,14,1,30},{16,16,18,20,24,20,18},{0,0,0,0,0,6,6},
    {1,1,2,4,8,16,16},{17,17,17,31,17,17,17},{31,4,4,4,4,4,4},
    {30,17,17,30,16,16,16},{0,4,4,0,4,4,0},{30,17,17,30,20,18,17},{16,16,16,16,16,16,31}
  };
  static_assert(sizeof(rows)/7==sizeof(chars)-1,"pairing alphabet");
  int x=121-6*int(strlen(text));
  for(;*text;++text,x+=12){
    const char *p=strchr(chars,*text);
    if(!p)continue;
    for(int j=0;j<7;j++)for(int i=0;i<5;i++)
      if(rows[p-chars][j]&(16>>i))c.rect(x+i*2,y+j*2,2,2,color);
  }
}
inline void drawPair(Canvas &c,Remote::Page page,const PairImage &qr,const char *key){
  c.clear();
  if(page==Remote::Error){pairLabel(c,110,"WI-FI ERR",0xfb88);return;}
  bool join=page==Remote::Join;
  pairLabel(c,6,join?"1/2 WI-FI Youyu-Desk":"2/2 HTTP",0x87fa);
  if(qr.side)qr.draw(c);
  else pairLabel(c,110,join?"Youyu-Desk":"192.168.4.1",0xffff);
  pairLabel(c,220,join?key:"192.168.4.1",0xffff);
}
} // namespace reef
