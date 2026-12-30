#include "../firmware/CyberTank/commands.h"
#include "../firmware/CyberTank/pairing.h"
#include "../firmware/CyberTank/gestures.h"
#include <assert.h>
#include <stdio.h>
#include <initializer_list>

using namespace reef;
static Color a[Side*Side+2], b[Side*Side];
static int countFood(const Tank &tank) {
  int n=0;
  for(auto &p:tank.aquarium.food) n+=p.age>0;
  return n;
}
static void testAquarium() {
  Tank tank;
  assert(tank.scene==Scene::Fish);
  for(int i=0;i<3600;++i) {
    tank.step(50);
    for(const Fish &f:tank.aquarium.fish) {
      assert(f.x>=14*f.scale && f.x<240-14*f.scale && f.y>=25 && f.y<=190);
    }
    if(i%120==0) tank.render(b);
  }
  for(int i=0;i<10;++i) tank.handle(Event::Act);
  assert(countFood(tank)==15);
  for(int i=0;i<220;++i) tank.step(50);
  assert(countFood(tank)==0 && tank.aquarium.eaten>0);
  unsigned eaten=tank.aquarium.eaten;
  for(int side=0;side<=239;side+=239) {
    tank.handle(Event::Act,side);
    for(int i=0;i<210;++i) tank.step(50);
    assert(tank.aquarium.eaten>eaten);
    eaten=tank.aquarium.eaten;
  }
  printf("3 min swim, bounded feeding and edge pursuit passed (%u pellets eaten)\n",eaten);
}
static void testControls() {
  for(uint32_t t:{100u,0xfffffff0u}) {
    Button key;
    assert(key.sample(true,t)==Event::None);
    assert(key.sample(false,t+8)==Event::None);
    assert(key.sample(true,t+15)==Event::None);
    assert(key.sample(true,t+40)==Event::None);
    assert(key.sample(false,t+105)==Event::None);
    assert(key.sample(false,t+135)==Event::Next);
    assert(key.sample(true,t+150)==Event::None);
    assert(key.sample(true,t+179)==Event::None);
    assert(key.sample(true,t+949)==Event::None);
    assert(key.sample(true,t+950)==Event::Act);
    assert(key.sample(true,t+1950)==Event::None);
    assert(key.sample(false,t+2000)==Event::None);
    assert(key.sample(false,t+2030)==Event::None);
  }
}
static void testGestures() {
  for(uint32_t t:{0u,0xfffffc00u,0xfffff900u}) {
    Gestures g;
    for(unsigned i=0;i<=1200;i+=10)
      assert(g.sample(10000,false,t+i)==Event::None);
    assert(g.pad.ready && g.pad.trip()==11500);
    // Touch and vibration together: trigger once, even when held for seconds.
    assert(g.sample(10000,true,t+1210)==Event::None);
    assert(g.sample(13000,true,t+1230)==Event::None);
    assert(g.sample(13000,true,t+1280)==Event::Act);
    for(unsigned i=1290;i<=3500;i+=10)
      assert(g.sample(12000,true,t+i)==Event::None);
    assert(g.sample(10000,false,t+3510)==Event::None);
    assert(g.sample(10000,false,t+3610)==Event::None);
    // Contact bounce must not extend the arbitration window.
    assert(g.sample(10000,true,t+3620)==Event::None);
    assert(g.sample(10000,true,t+3700)==Event::None);
    assert(g.sample(10000,true,t+3799)==Event::None);
    assert(g.sample(10000,true,t+3800)==Event::Knock);
    assert(g.sample(10000,true,t+3801)==Event::None);
    assert(g.sample(10000,false,t+4710)==Event::None);
    assert(g.sample(10000,true,t+4720)==Event::None);
    assert(g.sample(10000,false,t+4800,false)==Event::None);
    assert(g.sample(10000,false,t+5200)==Event::None);
    assert(g.sample(13000,false,t+5210,false)==Event::None);
    assert(g.sample(13000,false,t+5310,false)==Event::None);
    assert(g.sample(13000,false,t+5800)==Event::None);
    // A disconnected/invalid pad must never feed or prevent the switch.
    for(unsigned i=6000;i<8000;i+=50) assert(g.sample(0,false,t+i)==Event::None);
    assert(!g.pad.ready);
    assert(g.sample(0,true,t+8000)==Event::None);
    assert(g.sample(0,false,t+8200)==Event::Knock);
  }
  // Synthetic 60 ms frame cadence with noise and repeated operations.
  Gestures g;
  unsigned feeds=0,knocks=0;
  for(unsigned ms=0;ms<62000;ms+=60) {
    unsigned phase=ms%3000;
    bool finger=phase>=1600 && phase<1900;
    bool impact=(phase<180 && ms>=3000) || (phase>=1600 && phase<1680);
    Event e=g.sample((finger?12800:10000)+ms%201,impact,ms);
    feeds+=e==Event::Act;knocks+=e==Event::Knock;
  }
  assert(feeds==21 && knocks==20);
  printf("Synthetic signal replay passed: %u touches, %u knocks, input arbitration and rollover.\n",feeds,knocks);
}
static void testStartle() {
  Tank tank;
  tank.handle(Event::Act);assert(countFood(tank)==5);
  assert(command(tank,"knock"));
  assert(tank.aquarium.alarm>0 && countFood(tank)==5);
  assert(tank.aquarium.fish[0].vx<0 && tank.aquarium.fish[1].vx>0);
  tank.step(100);float left=tank.aquarium.alarm;
  tank.handle(Event::Knock);assert(left==tank.aquarium.alarm);
  tank.render(b);
  for(unsigned i=0;i<11;++i) tank.step(100);
  assert(!tank.aquarium.alarm);
  for(unsigned i=0;i<160;++i) tank.step(50);
  assert(tank.aquarium.eaten>0);
  tank.handle(Event::Knock);
  tank.select(1);
  assert(!tank.aquarium.alarm && !command(tank,"knock"));
  tank.handle(Event::Knock);assert(!tank.clock.details);
  tank.select(0);tank.calibration=true;
  tank.handle(Event::Knock);assert(!tank.aquarium.alarm && !tank.view.mirrorX);
  tank.calibration=false;
  for(unsigned i=0;i<2000;i++) {
    if(i%24==0) tank.handle(Event::Knock);
    tank.step(50);
    for(auto &f:tank.aquarium.fish) {
      assert(f.x>=14*f.scale && f.x<240-14*f.scale && f.y>=25 && f.y<=190);
    }
  }
  puts("Scatter, recovery, bounds and non-fish isolation passed.");
}
static void testClock() {
  Tank tank;
  assert(!tank.clock.year);
  assert(!command(tank,"time 2025-02-29 10:00:00"));
  assert(!command(tank,"time 2026-01-01 24:00:00"));
  assert(!command(tank,"time 2026-02-11 12:34:56x"));
  assert(!command(tank,"time 2026-02-"));
  assert(command(tank,"time 2028-02-28 23:59:59"));
  tank.step(999);assert(tank.clock.day==28);
  tank.step(1);assert(tank.clock.day==29 && !tank.clock.hour && !tank.clock.second);
  tank.step(86400000);assert(tank.clock.month==3 && tank.clock.day==1);
  assert(command(tank,"time 2026-12-31 23:59:59"));
  tank.step(1200);assert(tank.clock.year==2027 && tank.clock.month==1 && tank.clock.day==1);
  assert(!command(tank,"scene 9"));assert(!command(tank,"scene 1!"));
  LineReader line;
  for(int i=0;i<65;i++) line.push('x');
  assert(line.push('\n')==LineReader::Invalid);
  for(char ch:"scene 2\r") {
    if(ch && line.push(ch)==LineReader::Complete) assert(command(tank,line.buffer));
  }
  assert(tank.scene==Scene::Clock);
}
static void testScenes() {
  Tank tank;
  tank.handle(Event::Act);tank.select(2);
  assert(countFood(tank)==0);
  assert(command(tank,"auto off"));
  for(int j=0;j<90;j++)tank.handle(Event::Act);
  for(int i=0;i<60;++i) {tank.step(50);tank.render(b);}
  for(auto &p:tank.fireworks.bursts) assert(!p.age);
  tank.select(3);for(int i=0;i<10;i++) tank.handle(Event::Act);
  assert(tank.bonsai.growth==1);
  tank.view.load(13);
  Tank reboot;reboot.restore(tank.settings());
  assert(reboot.settings()==tank.settings() && !reboot.clock.year);
  reboot.restore(0xffff);assert(reboot.settings()==tank.settings());
  for(int i=0;i<100;++i) {
    tank.handle(Event::Next);tank.handle(Event::Act);tank.step(50);tank.render(b);
    assert(int(tank.scene)==(i+4)%8);
  }
  printf("100 scene changes, idle cleanup, settings and watering passed\n");
}
static void testCustomFish() {
  Aquarium tank;
  Canvas canvas={b,{}};
  FishArt art={},empty={};
  art[7*ArtWidth+2]=rgb(248,72,8);
  art[7*ArtWidth+20]=rgb(32,252,160);
  assert(!tank.useArt(-1,art) && !tank.useArt(5,art));
  for(int slot=0;slot<5;slot++) {
    assert(tank.useArt(slot,art));
    Fish &f=tank.fish[slot];
    f.phase=0; f.x=120; f.y=120;
    for(int dir=-1;dir<=1;dir+=2) {
      f.facing=dir;
      canvas.clear();tank.drawFish(canvas,slot);
      int left=120-10*f.scale*dir-f.scale/2;
      assert(b[120*Side+left]==art[7*ArtWidth+2]);
      assert(b[120*Side+120+8*f.scale*dir]==art[7*ArtWidth+20]);
      int n=0; for(auto p:b) n+=p!=0;
      assert(n==2*f.scale*f.scale); // no extra eye or fin painted
    }
    f.phase=.25f;
    canvas.clear();tank.drawFish(canvas,slot);
    assert(!b[120*Side+120-10*f.scale-f.scale/2]);
    assert(!tank.useArt(slot,empty) && !tank.art[slot]);
  }
  puts("Custom fish, transparency, tail, turning and reset passed");
}
static void testRendering() {
  Tank tank;
  tank.aquarium.school.resident=5;
  a[0]=a[Side*Side+1]=0xdead;
  for(int scene=0;scene<9;scene++) {
    if(scene==8) tank.calibration=true;
    else tank.select(scene);
    tank.step(100);
    tank.view.load(0);tank.render(b);
    int n=0;for(auto c:b) if(c) n++;
    assert(n>=30);
    for(int bits=0;bits<16;bits++) {
      tank.view.load(bits);tank.render(a+1);
      assert(a[0]==0xdead && a[Side*Side+1]==0xdead);
      for(int y=0;y<Side;y++) for(int x=0;x<Side;x++) {
        int u=x,v=y;
        for(int k=0;k<(bits&3);k++){int tmp=u;u=239-v;v=tmp;}
        if(bits&4)u=239-u;
        if(bits&8)v=239-v;
        assert(b[y*Side+x]==a[1+v*Side+u]);
      }
    }
  }
  assert(b[0]==0xf800 && b[239]==0x07e0 && b[239*Side]==0x001f && b[Side*Side-1]==0xffff);
  puts("All 16 transforms for eight scenes and test chart passed");
}
static void testDesk() {
  Tank t;
  t.select(4);assert(t.story.playing && !t.story.number);
  t.step(10000);assert(t.story.number==1);
  t.handle(Event::Act);assert(t.story.number==2);
  t.select(0);assert(!t.story.playing);
  assert(command(t,"story off"));t.step(2500000);assert(!t.story.playing);
  assert(command(t,"story on"));t.step(2500000);assert(t.story.playing);
  t.handle(Event::Act);assert(!t.story.playing && countFood(t)==5);
  assert(command(t,"focus start"));t.step(300000);
  assert(t.garden.left==1200000 && !command(t,"focus demo"));
  assert(command(t,"focus pause"));t.step(60000);assert(t.garden.left==1200000);
  assert(command(t,"focus resume"));t.select(1);t.step(1199999);
  assert(t.garden.left==1 && !t.garden.blossoms);
  t.step(1);assert(t.garden.resting() && t.garden.blossoms==1 && t.garden.left==300000);
  assert(command(t,"focus pause"));t.step(900000);assert(t.garden.left==300000);
  assert(command(t,"focus resume"));t.step(300000);assert(t.garden.state==Garden::Done);
  assert(command(t,"focus demo"));t.step(30000);assert(t.garden.blossoms==1 && t.garden.state==Garden::Done);
  assert(command(t,"focus reset"));assert(!t.garden.demo && t.garden.left==1500000);
  assert(command(t,"focus start"));t.step(0xffffffffu);assert(t.garden.blossoms==2 && !t.garden.active());
  assert(command(t,"time 2026-12-31 23:59:59"));
  t.step(1200);assert(!t.garden.blossoms);
  assert(command(t,"focus demo"));t.step(30000);
  t.handle(Event::Act);assert(!t.garden.demo && t.garden.left==1500000);
  assert(command(t,"focus reset"));
  for(int i=0;i<7;i++){
    char cmd[]="weather 1";cmd[8]+=i;
    assert(command(t,cmd));assert(t.weather.kind==i && t.scene==Scene::Climate);
    Tank fresh;fresh.restore(t.settings());
    assert(fresh.scene==t.scene && fresh.weather.kind==i);
    t.step(750);t.render(a+1);
  }
  assert(!command(t,"weather 8") && !command(t,"weather 1x"));
  t.handle(Event::Act);assert(!t.weather.kind);
  for(int p=0;p<5;p++){
    char in[487]="ink 0 ";in[4]+=p;
    for(int j=6;j<486;j++)in[j]='f';
    assert(phoneCommand(t,in));assert(t.release.playing && t.release.style==p);
    assert(!phoneCommand(t,in));
    for(int j=0;j<48;j++){
      t.render(a+1);t.step(100);
    }
    assert(!t.release.playing);
    for(auto b:t.release.mask)assert(!b);
    in[27]='g';assert(!phoneCommand(t,in));in[27]=0;assert(!phoneCommand(t,in));
  }
  assert(!phoneCommand(t,"chart") && !phoneCommand(t,"phone on") && !phoneCommand(t,"ink 7"));
  assert(command(t,"shred 2"));assert(phoneCommand(t,"scene 1"));assert(!t.release.playing);
  for(auto b:t.release.mask)assert(!b);
  puts("Garden time, pause and recovery, stories, seven weather modes, phone masks and all five effects passed.");
}

static void testLagoon(){
  Tank t;
  auto &aqua=t.aquarium;
  auto &l=aqua.lagoon;
  assert(t.light()==1 && l.mode==4);
  for(int h=0;h<24;h++){
    assert(t.clock.set(2026,12,22,h,59,59));
    assert(t.light()==(h<6||h>=19?3:h>=17?2:1));
  }
  assert(phoneCommand(t,"sea 2") && t.light()==2);
  assert(!phoneCommand(t,"sea 5") && !phoneCommand(t,"sea 10"));
  for(auto s:{"lure 240 000","lure 000 240","lure 002 2","lure -02 111","lure 020 051x","tour 1","lure 233a120"})
    assert(!phoneCommand(t,s));
  assert(phoneCommand(t,"lure 000 239") && l.guided && l.gx==14 && l.gy==163);
  t.step(849);assert(l.guided==1);
  t.step(1);assert(!l.guided);
  aqua.school.count=5;
  for(int i=0;i<60;i++) {
    if(i%5==0) assert(phoneCommand(t,"lure 169 090"));
    t.step(50);
  }
  assert(mag(int(aqua.fish[0].x)-169)<5 && mag(int(aqua.fish[0].y)-90)<5);
  for(int i=1;i<5;i++)for(int j=0;j<i;j++){
    const auto &a=aqua.fish[i],&b2=aqua.fish[j];
    assert(mag(int(a.x-b2.x))>45 || mag(int(a.y-b2.y))>32);
  }
  assert(phoneCommand(t,"lure off") && !l.guided && countFood(t)==0);
  for(int i=0;i<3;i++){
    unsigned eaten=aqua.eaten;
    t.handle(Event::Act,i==1?0:120);
    for(int j=0;j<210;j++)t.step(50);
    assert(aqua.eaten>eaten && countFood(t)==0);
    assert(l.pearls==(i+1)%3 && l.jellyTime()==(i==2));
  }
  unsigned sum=0;for(auto meal:l.meals)sum+=meal;assert(sum==aqua.eaten);
  t.step(11000);assert(!l.jellyTime());
  t.garden.reset(true);t.garden.toggle();t.step(25000);
  assert(t.coral()==1 && !t.garden.blossoms);
  t.garden.reset();t.garden.toggle();t.step(1500000);
  assert(t.coral()==1 && t.garden.blossoms==1);
  t.garden.reset();
  l.pearls=2;
  auto settings=t.settings(),school=aqua.school.pack();
  assert(phoneCommand(t,"tour on") && t.light()==1);
  t.step(500);assert(l.guided && phoneCommand(t,"tour on") && l.tour==500);
  t.step(11500);assert(t.light()==2 && !l.guided);
  t.step(9000);assert(t.coral()==6);
  t.step(3000);assert(t.light()==3 && l.jellyTime());
  t.step(11999);assert(l.tour==35999);
  t.step(1);assert(l.tour==-1 && !l.jellyTime() && !l.guided);
  assert(t.light()==2 && l.pearls==2 && t.coral()==1 && t.garden.blossoms==1);
  assert(settings==t.settings() && school==aqua.school.pack());
  assert(command(t,"tour on"));t.handle(Event::Act);
  assert(l.tour==-1 && countFood(t)==5);
  assert(command(t,"tour on"));t.select(4);
  assert(l.tour<0 && !t.guide(33,70) && !phoneCommand(t,"tour on"));
  t.select(0);assert(t.guide(120,90));assert(command(t,"chart"));
  assert(!l.guided && !t.guide(120,90) && !t.showcase(true));
  puts("Daylight, formation, pearl batches, focus reef, tour restoration and command limits passed");
}
static void testBedMotion(){
  // Sweep the whole 20-minute motion clock at the preview's 20 Hz.
  int low[6],high[6]={},last[6]={};
  for(auto &v:low)v=Side;
  for(int tick=0;tick<=24000;tick++) {
    float t=tick/20.f;
    auto path=BedMotion::trail(t);
    assert(path.crab>=25 && path.star-path.crab>=42);
    assert(path.octopus-path.star>=38 && path.root-path.octopus>=43 && path.root<=214);
    int x[6]={path.crab,path.star,path.octopus};
    for(int i=0;i<3;i++){
      x[3+i]=BedMotion::solo(i+1,t);
      assert(x[3+i]>=25 && x[3+i]<=214);
    }
    for(int j=0;j<6;j++){
      if(tick)assert(mag(x[j]-last[j])<=5);
      if(x[j]<low[j])low[j]=x[j];
      if(x[j]>high[j])high[j]=x[j];
      last[j]=x[j];
    }
  }
  assert(last[0]==46 && last[1]==96 && last[2]==149);
  for(int i=0;i<6;i++)assert(high[i]-low[i]>=(i<3?25:120));
  printf("Full motion cycle passed. Travel in pixels: crab %d, star %d, octopus %d, solo %d/%d/%d\n",
     high[0]-low[0],high[1]-low[1],high[2]-low[2],high[3]-low[3],high[4]-low[4],high[5]-low[5]);
  Canvas c={b,{}};
  for(int n=0;n<ResidentCount;n++){
    Tank t;
    t.aquarium.school.resident=n;
    t.handle(Event::Act);
    assert(t.greeting==(n?0:-1));
    c.clear();Seabed::draw(c,n,0.f);
    int changes=0;
    for(int tick=1;tick<=200;tick++){
      t.step(50);
      for(int y=158;y<240;y++)for(int x=0;x<240;x++)a[y*Side+x]=b[y*Side+x];
      c.clear();Seabed::draw(c,n,t.t,t.greeting);
      for(int i=0;i<158*Side;i++)assert(!b[i]);
      for(int i=158*Side;i<Side*Side;i++)if(a[i]!=b[i]){changes++;break;}
      if(tick==44)assert(t.greeting==-1);
    }
    assert(n?changes>60:changes==0);
    if(n>0){
      // A feeding frame must differ from the same point in the idle cycle.
      c.clear();Seabed::draw(c,n,.3f,300);
      Canvas idle={a,{}};idle.clear();Seabed::draw(idle,n,.3f,-1);
      int diff=0;for(int i=0;i<Side*Side;i++)diff+=a[i]!=b[i];
      assert(diff>0);
    }
  }
  puts("Five inhabited layouts move and respond to feeding, empty bed stays clear");
}
static void testGreetings(){
  for(int n=1;n<ResidentCount;n++) {
    Tank t;
    char cmd[]="bottom 1";cmd[7]=char('0'+n);
    assert(phoneCommand(t,cmd) && t.aquarium.school.resident==n);
    t.handle(Event::Act);
    assert(t.greeting==0 && countFood(t)>0);
    t.step(400);assert(t.greeting==400);
    t.handle(Event::Act);assert(t.greeting==0);
    t.step(2199);assert(t.greeting==2199);
    t.step(1);assert(t.greeting==-1);
    t.handle(Event::Act);t.select(4);assert(t.greeting==-1);
    t.select(0);t.handle(Event::Act);t.select(2);assert(t.greeting==-1);
    t.handle(Event::Act);assert(t.greeting==-1);
  }
  puts("Repeat feeding, timeout and exit passed");
}
static void testSchool() {
  School s;
  assert(s.pack()==67);
  int valid=0,migrated=0;
  for(int k=-1;k<=2048;k++){
    uint16_t old=s.pack();
    if(s.load(k)){
      int layout=((k>>6)&7)|((k>>7)&8);
      if(layout<ResidentCount){assert(s.pack()==k);++valid;}
      else {
        assert(layout<=9 && s.resident==0 && s.pack()==(k&0x23f));
        ++migrated;
      }
    }
    else assert(old==s.pack());
  }
  assert(valid==5*6*6*2 && migrated==5*6*4*2);
  for(int n=1;n<=MaxFish;n++){
    Tank t;
    auto &aq=t.aquarium;
    char cmd[]="fish 1";cmd[5]=char('0'+n);
    assert(phoneCommand(t,cmd) && aq.school.count==n);
    assert(phoneCommand(t,"style 5") && aq.school.theme==5 && !aq.school.handDrawn);
    assert(phoneCommand(t,"bottom 0") && aq.school.resident==0);
    assert(phoneCommand(t,"art on") && aq.school.handDrawn);
    for(auto bad:{"fish 0","fish 6","fish 15","fish -1","style 6","bottom 6","bottom 7","bottom 8","bottom 9","bottom 10","bottom -1","bottom 8x","art 0"})
      assert(!phoneCommand(t,bad));
    FishArt rows[MaxFish]={};
    float start[MaxFish]={};
    for(int i=0;i<MaxFish;i++){
      start[i]=aq.fish[i].x;
      rows[i][7*ArtWidth+12]=Color(0x6001+i);
      assert(aq.useArt(i,rows[i]));
    }
    t.render(b);
    for(int i=0;i<MaxFish;i++){
      bool seen=false;for(auto p:b)seen|=(p==0x6001+i);
      assert(seen==(i<n));
    }
    t.handle(Event::Act,120);
    for(int i=0;i<240;i++) t.step(50);
    assert(aq.eaten>0);
    for(int i=n;i<MaxFish;i++)assert(aq.fish[i].x==start[i]);
    assert(phoneCommand(t,"bottom 5") && aq.school.resident==5);
    t.render(b);
  }
  puts("School persistence, 1-5 visible fish, hidden slots, feeding and commands passed");
}
static void testRemote(){
  assert(1000.f/IdleFrameMs>=12 && 1000.f/IdleFrameMs<=13);
  char sample[19]={};
  for(int n=0;n<=17;n++){
    if(n)sample[n-1]=char('0'+n%10);
    assert(validPin(sample)==(n>=8 && n<=16));
  }
  sample[10]=0;sample[4]=' ';
  assert(!validPin(sample));
  PairKey k;
  assert(k.sample(true,7)==PairKey::None && k.sample(true,70)==PairKey::None);
  assert(k.sample(true,3070)==PairKey::None); // held during startup
  k.sample(false,3090);assert(k.sample(false,3160)==PairKey::None);
  k.sample(true,3200);k.sample(false,3212);k.sample(true,3220);k.sample(true,3320);
  assert(k.sample(true,5219)==PairKey::None && k.sample(true,5220)==PairKey::Hold);
  assert(k.sample(true,9320)==PairKey::None);
  k.sample(false,9500);assert(k.sample(false,9580)==PairKey::None);
  k.sample(true,9600);k.sample(true,9640);k.sample(false,9700);
  assert(k.sample(false,9750)==PairKey::Tap);
  {
    Tank local;
    Remote desk;
    local.calibration=false;
    local.garden.toggle();
    for(int i=1;i<=56;i++){
      uint32_t ms=10000+i*300;
      k.sample(true,ms);k.sample(true,ms+50);k.sample(false,ms+130);
      assert(k.sample(false,ms+190)==PairKey::Tap);
      desk.localTap(local,ms+190,false);
      assert(int(local.scene)==i%8 && local.garden.active() && !desk.active);
      assert(!desk.idle(ms+190));
    }
    local.calibration=true;
    desk.localTap(local,30000,false);
    assert(!local.calibration && local.scene==Scene::Fish);
    desk.begin(31000);
    for(auto page:{Remote::Join,Remote::Open,Remote::Error}) {
      desk.show(page,31010);desk.localTap(local,31200,true);
      assert(desk.page==Remote::Hidden && local.scene==Scene::Fish && desk.active);
    }
    desk.localTap(local,32000,true);  // the page timed out before release
    assert(local.scene==Scene::Fish);
    desk.localTap(local,33000,false);
    assert(local.scene==Scene::Clock && desk.active && desk.lastControl==31000);
    puts("P03 BOOT: 56 offline changes, calibration, focus, pairing and online tap passed");
  }
  Tank t;
  Remote r;
  uint32_t now=0xfffff000u;
  assert(!r.active && !r.receive(t,"act",now,false));
  r.begin(now);r.show(Remote::Join,now);
  assert(!r.updatePage(now+500,false));
  assert(r.updatePage(now+1000,true) && r.page==Remote::Open);
  assert(r.updatePage(now+3000,false) && r.page==Remote::Join);
  assert(!r.updatePage(now+89999,false));
  assert(r.updatePage(now+90000,false) && r.page==Remote::Hidden && r.active);
  r.show(Remote::Open,now);
  assert(!r.receive(t,"phone on",now,false) && r.page==Remote::Open);
  assert(!r.receive(t,"phone pin invalid",now,false) && r.page==Remote::Open);
  assert(r.receive(t,"",now+40000,false) && r.page==Remote::Open);
  assert(r.receive(t,"time 2028-02-29 09:00:00",now+50000,true) && t.clock.year==2028);
  assert(r.page==Remote::Hidden && r.lastControl==now);
  assert(!r.idle(now+59999) && r.idle(now+60000));
  assert(!r.expired(now+1799999) && r.expired(now+1800000));
  assert(r.receive(t,"eco off",now+70000,false) && !r.idle(now+500000));
  assert(!r.receive(t,"eco 0",now+75000,false));
  assert(r.receive(t,"eco on",now+80000,false));
  assert(r.receive(t,"focus start",now+85000,false));
  t.step(90000);
  assert(r.receive(t,"scene 1",now+175000,true) && !r.idle(now+175001));
  assert(t.garden.left==1410000 && r.lastControl==now+175000);
  char buf[144];
  int n=r.status(t,buf,sizeof(buf),now+175000);
  assert(n>0 && n<144 && strstr(buf,"[0,1,1410,") && strstr(buf,",1,0,1]"));
  puts("BOOT gating, single hold, QR expiry, idle and rollover, phone commands passed");
}
static void testSolidSpans() {
  Canvas fast={a+1,{}},reference={b,{}};
  a[0]=a[Side*Side+1]=0x5555;
  for(int view=0;view<16;++view) {
    fast.view.load(view);reference.view.load(view);
    fast.clear();reference.clear();
    for(int x : {-50,-3,0,120,238,252})for(int y : {-38,-1,60,239,260}) {
      for(int w : {-1,0,1,4,5,17,240}) {
        int h=w==1?57:3;
        fast.rect(x,y,w,h,0x1717);
        for(int j=0;j<h;++j)for(int i=0;i<w;++i)reference.dot(x+i,y+j,0x1717);
      }
      for(int r : {38,18,6,5,4,0}) {
        fast.disk(x,y,r,0x1111+r);
        for(int j=-r;j<=r;++j)for(int i=-r;i<=r;++i)
          if(i*i+j*j<=r*r)reference.dot(x+i,y+j,0x1111+r);
      }
      assert(a[0]==0x5555 && a[Side*Side+1]==0x5555);
      assert(!memcmp(a+1,b,sizeof b));
    }
  }
  puts("Clipped rectangles and circles match reference pixels in all 16 views");
}
int main() {
  testSolidSpans();
  testRemote();
  testSchool();testGreetings();testBedMotion();testLagoon();
  testDesk();
  testGestures(); testStartle();
  testAquarium();testControls();testClock();testScenes();testCustomFish();testRendering();
  puts("All C++ tests passed.");
}
