#pragma once
#include "aquarium.h"
#include "scenes.h"
#include "stories.h"
#include "garden.h"
#include "weather.h"
#include "release.h"

namespace reef {
enum class Scene : uint8_t { Fish, Clock, Fireworks, Bonsai, Theater, Shred, Focus, Climate };
enum class Event { None, Next, Act, Knock };

struct Button {
  uint32_t changedAt=0, pressedAt=0;
  bool raw=false, down=false, fired=false;
  Event sample(bool pressed, uint32_t now) {
    if(pressed!=raw) {raw=pressed; changedAt=now;}
    if(now-changedAt>=25 && raw!=down) {
      down=raw;
      if(down) {pressedAt=changedAt; fired=false;}
      else if(!fired) return changedAt-pressedAt>=800?Event::Act:Event::Next;
    }
    if(raw && down && !fired && now-pressedAt>=800) {
      fired=true; return Event::Act;
    }
    return Event::None;
  }
};

struct Tank {
  Aquarium aquarium;
  LocalClock clock;
  Fireworks fireworks;
  Bonsai bonsai;
  Random random;
  Stories story;
  Release release;
  Garden garden;
  Weather weather;
  Scene scene=Scene::Fish;
  View view;
  bool calibration=false;
  float t=0;
  int greeting=-1;
  uint16_t settings() const {
    return uint16_t(view.bits()) | ((int(scene)&3)<<4) | ((int(scene)&4)<<8) | (weather.kind<<11) | (story.quiet?16384:0) | (int(bonsai.growth)<<6) |
      (fireworks.automatic?0:256) | (clock.details?512:0);
  }
  void restore(uint16_t value) {
    if(value>32767 || ((value>>11)&7)>=Weather::Count) return;
    weather.kind=(value>>11)&7;story.quiet=value&16384;
    view.load(value&15);
    bonsai.growth=(value>>6)&3;
    fireworks.automatic=!(value&256);
    clock.details=value&512;
    select(((value>>4)&3)|((value>>8)&4));
  }
  bool setSea(int n){
    if(n<0||n>4)return false;
    aquarium.lagoon.mode=n;
    if(aquarium.lagoon.tour>=0)aquarium.lagoon.leave();
    return true;
  }
  bool showcase(bool enabled){
    if(scene!=Scene::Fish || calibration)return false;
    auto &l=aquarium.lagoon;
    if(!enabled){if(l.tour>=0)l.leave();return true;}
    if(l.tour>=0)return true;
    story.end();aquarium.clearFood();aquarium.alarm=0;greeting=-1;
    l.leave();l.tour=0;
    return true;
  }
  bool guide(int x,int y){
    if(scene!=Scene::Fish || calibration || x<0||x>=Side||y<0||y>=Side)return false;
    showcase(false);story.end();aquarium.alarm=0;
    aquarium.lagoon.lead(x,y);return true;
  }
  int light() const {return aquarium.lagoon.sky(clock.year?clock.hour:-1);}
  int coral() const {
    return aquarium.lagoon.planting(garden.blossoms,garden.demo&&(garden.resting()||garden.state==Garden::Done));
  }
  void select(int n) {
    if(n<0 || n>7) return;
    calibration=false;
    if(int(scene)==n) return;
    story.end();
    release.cancel();
    aquarium.clearFood();
    aquarium.lagoon.leave();
    greeting=-1;
    aquarium.alarm=0;
    for(auto &b:fireworks.bursts) b.age=0;
    bonsai.drops=0;
    scene=Scene(n);
    if(scene==Scene::Fireworks) fireworks.launch(random);
    if(scene==Scene::Theater) story.start(0);
  }
  void handle(Event event, int pos=120) {
    if(event==Event::None) return;
    if(event==Event::Knock) {
      if(!calibration && scene==Scene::Fish) {story.end();aquarium.startle();}
      return;
    }
    if(calibration) {
      if(event==Event::Next) calibration=false;
      else view.mirrorX=!view.mirrorX;
      return;
    }
    if(event==Event::Next) {select((int(scene)+1)%8);return;}
    switch(scene) {
      case Scene::Fish:
        showcase(false);aquarium.lagoon.guided=0;
        story.end();
        aquarium.feed(random,pos);
        greeting=aquarium.school.resident?0:-1;
        break;
      case Scene::Clock: clock.details=!clock.details; break;
      case Scene::Fireworks: fireworks.launch(random); break;
      case Scene::Bonsai: bonsai.water(); break;
      case Scene::Theater: story.start((story.number+1)%3);break;
      case Scene::Focus: garden.toggle();break;
      case Scene::Climate: weather.next();break;
      case Scene::Shred: if(!release.playing)release.start(release.style);break;
    }
  }
  void step(uint32_t elapsed,bool tickGarden=true) {
    int previousDay=clock.day;
    clock.advance(elapsed);
    if(tickGarden) {
      bool newDay=clock.year && previousDay!=clock.day;
      bool earlyFinish=newDay && garden.state==Garden::Working && elapsed>=garden.left &&
          elapsed-garden.left>(clock.hour*3600u+clock.minute*60u+clock.second)*1000u+clock.fraction;
      if(newDay)garden.blossoms=0;
      garden.advance(elapsed);
      if(earlyFinish)garden.blossoms=0;
    }
    if(calibration) return;
    if(greeting>=0) {
      if(!aquarium.school.resident || elapsed>=uint32_t(2200-greeting))greeting=-1;
      else greeting+=int(elapsed);
    }
    // The clock accounts for real elapsed time, motion takes bounded steps.
    if(scene==Scene::Fish || scene==Scene::Theater) {
      auto &l=aquarium.lagoon;
      l.advance(elapsed);
      bool busy=aquarium.alarm>0 || l.guided || l.tour>=0 || l.parade;
      for(auto &food:aquarium.food) if(food.age>0)busy=true;
      story.advance(elapsed,random,scene==Scene::Theater,busy);
    }
    if(scene==Scene::Shred)release.step(elapsed);
    uint32_t left=limit(elapsed,0u,120u);
    while(left) {
      uint32_t part=left>20?20:left;
      left-=part;
      float dt=part*.001f;
      t+=dt;
      if(t>=1200) t-=1200;
      switch(scene) {
        case Scene::Fish: case Scene::Theater: aquarium.step(dt,t); break;
        case Scene::Clock: case Scene::Focus: case Scene::Climate: case Scene::Shred: break;
        case Scene::Fireworks: fireworks.step(dt,random); break;
        case Scene::Bonsai: if(bonsai.drops>0) bonsai.drops-=dt; break;
      }
    }
  }
  void render(Color* pixels) const {
    Canvas c={pixels,view};
    c.clear();
    if(calibration) {c.chart();return;}
    switch(scene) {
      case Scene::Fish: case Scene::Theater:
        aquarium.draw(c,t,story.playing,light(),coral());
        if(story.playing)story.draw(aquarium,c,t);
        Seabed::draw(c,aquarium.school.resident,t,greeting);
        if(garden.state!=Garden::Idle && garden.state!=Garden::Done && aquarium.lagoon.tour<0){
          unsigned seconds=(garden.left+999)/1000;
          char timer[]="00:00";
          LocalClock::pair(timer,seconds/60);LocalClock::pair(timer+3,seconds%60);
          c.rect(89,4,62,18,0x0000);
          c.digits(120,6,timer,2,garden.active()?garden.resting()?0x8ff3:0xfeb0:0x8c71);
        }
        break;
      case Scene::Focus: garden.draw(c,t);break;
      case Scene::Climate: weather.draw(c,t);break;
      case Scene::Shred: release.draw(c,t,aquarium);break;
      case Scene::Clock: clock.draw(c); break;
      case Scene::Fireworks: fireworks.draw(c); break;
      case Scene::Bonsai: bonsai.draw(c,t); break;
    }
  }
};
} // namespace reef
