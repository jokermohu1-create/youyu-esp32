#pragma once
#include "tank.h"
#include <string.h>

namespace reef {
// Fixed-width local civil time. Only digits may reach the date validator.
inline bool setTime(LocalClock &clock,const char* text) {
  const char* format="0000-00-00 00:00:00";
  int fields[6]={};
  int index=0;
  for(int i=0;format[i];++i) {
    if(format[i]!='0') {
      if(text[i]!=format[i]) return false;
      ++index;
    } else {
      if(text[i]<'0'||text[i]>'9') return false;
      fields[index]=fields[index]*10+(text[i]-'0');
    }
  }
  return !text[19] && clock.set(fields[0],fields[1],fields[2],fields[3],fields[4],fields[5]);
}
inline bool command(Tank &tank, const char* s) {
  if(!strcmp(s,"next")) tank.handle(Event::Next);
  else if(!strcmp(s,"act")) tank.handle(Event::Act);
  else if(!strcmp(s,"knock")) {
    if(tank.scene!=Scene::Fish || tank.calibration) return false;
    tank.handle(Event::Knock);
  }
  else if(!strcmp(s,"chart")) {tank.calibration=!tank.calibration;tank.aquarium.lagoon.leave();}
  else if(!strncmp(s,"sea ",4) && s[4]>='0' && s[4]<='4' && !s[5])return tank.setSea(s[4]-'0');
  else if(!strcmp(s,"tour on"))return tank.showcase(true);
  else if(!strcmp(s,"tour off"))return tank.showcase(false);
  else if(!strcmp(s,"lure off")){tank.aquarium.lagoon.guided=0;return true;}
  else if(!strncmp(s,"lure ",5)){
    if(strlen(s)!=12 || s[8]!=' ')return false;
    int coord[2]={0,0};
    for(int i=0;i<2;i++)for(int j=0;j<3;j++){
      char v=s[5+i*4+j];if(v<'0'||v>'9')return false;
      coord[i]=coord[i]*10+v-'0';
    }
    return tank.guide(coord[0],coord[1]);
  }
  else if(!strcmp(s,"mx")) tank.view.mirrorX=!tank.view.mirrorX;
  else if(!strcmp(s,"my")) tank.view.mirrorY=!tank.view.mirrorY;
  else if(!strcmp(s,"rot")) tank.view.rotation=(tank.view.rotation+1)%4;
  else if(!strcmp(s,"normal")) tank.view.load(0);
  else if(!strcmp(s,"auto on")) tank.fireworks.automatic=true;
  else if(!strcmp(s,"auto off")) tank.fireworks.automatic=false;
  else if(!strncmp(s,"fish ",5) && s[5]>='1' && s[5]<='5' && !s[6]) tank.aquarium.school.count=s[5]-'0';
  else if(!strncmp(s,"style ",6) && s[6]>='0' && s[6]<='5' && !s[7]) {
    tank.aquarium.school.theme=s[6]-'0';
    tank.aquarium.school.handDrawn=false;
  }
  else if(!strncmp(s,"bottom ",7) && s[7]>='0' && s[7]<'0'+ResidentCount && !s[8]) tank.aquarium.school.resident=s[7]-'0';
  else if(!strcmp(s,"art on")) tank.aquarium.school.handDrawn=true;
  else if(!strcmp(s,"art off")) tank.aquarium.school.handDrawn=false;
  else if(!strcmp(s,"story off")) {tank.story.quiet=true;if(tank.scene==Scene::Fish)tank.story.end();}
  else if(!strcmp(s,"story on")) tank.story.quiet=false;
  else if(!strcmp(s,"focus start") || !strcmp(s,"focus demo")) {
    if(tank.garden.growing()||tank.garden.resting())return false;
    tank.select(6);tank.garden.reset(s[6]=='d');tank.garden.toggle();
  }
  else if(!strcmp(s,"focus reset")) tank.garden.reset();
  else if(!strcmp(s,"focus pause") && tank.garden.active())tank.garden.toggle();
  else if(!strcmp(s,"focus resume") && (tank.garden.state==Garden::Hold||tank.garden.state==Garden::RestHold))tank.garden.toggle();
  else if(!strncmp(s,"weather ",8) && s[8]>='1' && s[8]<='7' && !s[9]) {
    tank.select(7);tank.weather.kind=s[8]-'1';
  }
  else if(!strncmp(s,"shred ",6) && s[6]>='1' && s[6]<='5' && !s[7]) {
    if(tank.release.playing)return false;
    tank.select(5);tank.release.start(s[6]-'1');
  }
  else if(!strncmp(s,"time ",5)) return setTime(tank.clock,s+5);
  else if(!strncmp(s,"scene ",6) && s[6]>='1' && s[6]<='8' && !s[7]) tank.select(s[6]-'1');
  else return false;
  return true;
}

inline int nibble(char ch) {
  if(ch>='0' && ch<='9')return ch-'0';
  if(ch>='a' && ch<='f')return ch-'a'+10;
  return -1;
}
// Limit the remote to display controls. Validate all glyphs before switching.
inline bool phoneCommand(Tank &tank,const char* s){
  if(!strncmp(s,"ink ",4)){
    if(tank.release.playing || strlen(s)!=6+Release::Bytes*2 ||
       s[4]<'0'||s[4]>'4'||s[5]!=' ')return false;
    for(int i=6;s[i];i++)if(nibble(s[i])<0)return false;
    tank.select(5);
    for(int i=0;i<Release::Bytes;i++)
      tank.release.mask[i]=uint8_t(nibble(s[6+i*2])*16+nibble(s[7+i*2]));
    tank.release.start(s[4]-'0');return true;
  }
  if(!strcmp(s,"act") && (tank.calibration || tank.release.playing))return false;
  if(strncmp(s,"sea ",4) && strncmp(s,"tour ",5) && strncmp(s,"lure ",5) &&
      strncmp(s,"fish ",5) && strncmp(s,"style ",6) && strncmp(s,"bottom ",7) &&
      strncmp(s,"art ",4) && strcmp(s,"act") && strncmp(s,"scene ",6) && strncmp(s,"focus ",6) &&
      strncmp(s,"weather ",8) && strncmp(s,"time ",5))return false;
  return command(tank,s);
}

struct LineReader {
  char buffer[48]={};
  unsigned len=0;
  bool overflow=false;
  enum Result { Waiting, Complete, Invalid };
  Result push(char ch) {
    if(ch=='\r'||ch=='\n') {
      Result out=overflow?Invalid:len?Complete:Waiting;
      buffer[len]=0; len=0; overflow=false;
      return out;
    }
    if(ch<32 || len>=sizeof(buffer)-1) overflow=true;
    else if(!overflow) buffer[len++]=ch;
    return Waiting;
  }
};
} // namespace reef
