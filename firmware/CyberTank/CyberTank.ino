#include <Arduino.h>
#include <esp_system.h>
#include "board.h"
#include "commands.h"
#include "fish_art.h"
#if TANK_GESTURES
#include "gestures.h"
#endif

#if TANK_PROFILE >= 1
#include <Preferences.h>
#include <SPI.h>
#if TANK_PROFILE == 3
#include <Adafruit_ILI9341.h>
// The hardware SPI constructor here takes DC before CS.
Adafruit_ILI9341 display(&SPI,board::Dc,board::Cs,board::Reset);
#else
#include <Adafruit_ST7789.h>

Adafruit_ST7789 display(&SPI,board::Cs,board::Dc,board::Reset);
#endif
reef::Color* pixels=nullptr;
Preferences prefs;
bool storageReady=false;
uint16_t saved=0, pending=0, savedSchool=0, pendingSchool=0;
uint8_t savedSea=4,pendingSea=4;
uint32_t changedAt=0, lastDraw=0, frames=0;
uint32_t intervals[64]={};
unsigned sampleCount=0,cursor=0;
int lastSecond=-1;
bool redraw=true;
#endif

reef::Tank tank;
reef::Button key;
reef::LineReader input;
uint32_t lastUpdate=0;

#if TANK_GESTURES
reef::Gestures gestures;
portMUX_TYPE switchLock=portMUX_INITIALIZER_UNLOCKED;
volatile bool vibrated=false;
unsigned touchCount=0,knockCount=0;
uint32_t lastSense=0;
// A bare spring contact may close for less than one SPI frame.
void IRAM_ATTR vibrationEdge() {
  portENTER_CRITICAL_ISR(&switchLock);
  vibrated=true;
  portEXIT_CRITICAL_ISR(&switchLock);
}
void reportSense() {
  const auto &p=gestures.pad;
  Serial.printf("pad=%s raw=%u base=%u trip=%u held=%u feeds=%u knocks=%u\n",
    p.ready?"ready":"learning",p.last,p.base,p.trip(),unsigned(p.held),touchCount,knockCount);
}
void senseFish(uint32_t now,bool keyActive) {
  bool enabled=tank.scene==reef::Scene::Fish && !tank.calibration && !keyActive;
  if(!enabled) gestures.suppress(now,250);
  if(now-lastSense<10) return;
  lastSense=now;
  portENTER_CRITICAL(&switchLock);
  bool pulse=vibrated;
  vibrated=false;
  portEXIT_CRITICAL(&switchLock);
  bool ready=gestures.pad.ready;
  auto event=gestures.sample(touchRead(board::TouchPad),pulse,now,enabled);
  if(!ready && gestures.pad.ready) reportSense();
  if(event==reef::Event::None) return;
  tank.handle(event);
  if(event==reef::Event::Act) {++touchCount;Serial.println("TOUCH feed");}
  else {++knockCount;Serial.println("KNOCK scatter");}
}
#endif

void reportBoard() {
  Serial.printf("CyberTank 0.9.2 chip=%s flash=%u PSRAM=%u heap=%u reset=%d\n",
    ESP.getChipModel(),ESP.getFlashChipSize(),ESP.getPsramSize(),ESP.getFreeHeap(),int(esp_reset_reason()));
}

void reportState() {
  const reef::School &school=tank.aquarium.school;
  const auto &l=tank.aquarium.lagoon;
  Serial.printf("sea=%d light=%d pearls=%d jelly=%d coral=%d tourMs=%d\n",l.mode,tank.light(),l.pearls,int(l.jellyTime()),tank.coral(),l.tour);
  Serial.printf("fish=%d style=%d bottom=%d art=%d\n",school.count,school.theme,school.resident,int(school.handDrawn));
  Serial.printf("focus=%d remaining_ms=%u flowers=%u demo=%u weather=%d story=%d\n",
    int(tank.garden.state),tank.garden.left,tank.garden.blossoms,unsigned(tank.garden.demo),tank.weather.kind+1,tank.story.number+1);
  Serial.printf("profile=%d scene=%d view=%u chart=%d time=%s auto=%d growth=%u heap_min=%u\n",
    TANK_PROFILE,1+int(tank.scene),tank.view.bits(),tank.calibration,
    tank.clock.year?"set":"unset",tank.fireworks.automatic,tank.bonsai.growth,ESP.getMinFreeHeap());
#if TANK_PROFILE >= 1
  Serial.printf("frames=%u storage=%s display_buffer=%s\n",frames,storageReady?"ok":"off",pixels?"ok":"missing");
  if(sampleCount) {
    // Statistics are calculated on demand, outside the rendering path.
    uint32_t ordered[64];
    uint64_t total=0;
    for(unsigned i=0;i<sampleCount;++i) {
      total+=intervals[i];
      unsigned j=i;
      while(j && ordered[j-1]>intervals[i]) {ordered[j]=ordered[j-1]; --j;}
      ordered[j]=intervals[i];
    }
    if(total) Serial.printf("intervals=%u fps=%.1f p95_ms=%u\n",sampleCount,
      1000.0*sampleCount/double(total),ordered[(sampleCount*95+99)/100-1]);
  }
#endif
}
#if TANK_PHONE
#include "phone.h"
#endif
void printHelp() {
  Serial.println("sea 0..4 | tour on/off (fish) | lure 120 080 | lure off");
  Serial.println("fish 1..5 | style 0..5 | bottom 0..5 | art on/off");
#if TANK_PHONE
  Serial.println("phone on | phone off | phone status");
#endif
  Serial.println("story on/off | focus start/demo/pause/resume/reset | weather 1..7 | shred 1..5");
  Serial.println("status | next | act | knock (fish only) | scene 1..8 | chart | mx | my | rot | normal | auto on/off | time YYYY-MM-DD HH:MM:SS");
#if TANK_GESTURES
  Serial.println("sense | learn (leave touch pad alone until ready)");
#endif
}
void readCommands() {
  // Bound serial work so even a continuous input stream cannot starve drawing.
  for(int i=0;i<64 && Serial.available();++i) {
    auto result=input.push(char(Serial.read()));
    if(result==reef::LineReader::Waiting) continue;
    if(result==reef::LineReader::Invalid) { Serial.println("ERR invalid line"); continue; }
    const char* s=input.buffer;
#if TANK_PHONE
    if(!strcmp(s,"phone on")){startPhone(false);continue;}
    if(!strcmp(s,"phone off")){
      if(remote.active)stopPhone();else Serial.println("Phone control off");
      continue;
    }
    if(!strncmp(s,"phone pin ",10)){
      updatePin(s+10);
      memset(input.buffer,0,sizeof(input.buffer));
      continue;
    }
    if(!strcmp(s,"phone status")){
      Serial.printf("ap=%d pairing=%d eco=%d idle=%d fixed=%d\n",remote.active,int(remote.page),remote.eco,remote.idle(millis()),fixedPin);
      continue;
    }
#endif
    if(!strcmp(s,"help")) { printHelp(); continue; }
    if(!strcmp(s,"status")) { reportBoard();reportState();continue; }
#if TANK_GESTURES
    if(!strcmp(s,"sense")) { reportSense();continue; }
    if(!strcmp(s,"learn")) {
      gestures=reef::Gestures{};
      gestures.suppress(millis(),1300);
      Serial.println("Relearning idle pad. Keep hands off.");
      continue;
    }
#endif
    if(!reef::command(tank,s)) { Serial.println("ERR command or date, type help"); continue; }
#if TANK_PHONE
    remote.lastMotion=millis();
#endif
#if TANK_GESTURES
    gestures.suppress(millis(),250);
#endif
#if TANK_PROFILE >= 1
    redraw=true;
#endif
    reportState();
  }
}

#if TANK_PROFILE >= 1
void saveIfStable(uint32_t now) {
  if(!storageReady) return;
#if TANK_PHONE
  static bool pendingEco=true;
  if(pendingEco!=remote.eco){pendingEco=remote.eco;changedAt=now;}
  if(savedEco!=pendingEco && now-changedAt>=1500){
    if(prefs.putBool("phoneEco",pendingEco))savedEco=pendingEco;
    else {Serial.println("WARN eco not saved");changedAt=now;}
  }
#endif
  if(pending!=tank.settings()) {pending=tank.settings();changedAt=now;}
  if(pendingSea!=tank.aquarium.lagoon.mode){pendingSea=tank.aquarium.lagoon.mode;changedAt=now;}
  if(savedSea!=pendingSea && now-changedAt>=1500){
    if(prefs.putUChar("seaLight",pendingSea)==sizeof(uint8_t))savedSea=pendingSea;
    else {Serial.println("WARN sea not saved");changedAt=now;}
  }
  uint16_t school=tank.aquarium.school.pack();
  if(pendingSchool!=school){pendingSchool=school;changedAt=now;}
  if(savedSchool!=pendingSchool && now-changedAt>=1500){
    if(prefs.putUShort("fishSchool",pendingSchool)==sizeof(uint16_t))savedSchool=pendingSchool;
    else {Serial.println("WARN aquarium not saved");changedAt=now;}
  }
  if(saved!=pending && now-changedAt>=1500) {
    if(prefs.putUShort(board::DisplayKey,pending)==sizeof(uint16_t)) saved=pending;
    else {Serial.println("WARN settings not saved");changedAt=now;}
  }
}

void paint(uint32_t now) {
  if(!pixels) return;
  unsigned interval=board::FrameMs;
  bool pairing=false;
#if TANK_PHONE
  pairing=remote.page!=reef::Remote::Hidden;
  if(remote.idle(now))interval=reef::IdleFrameMs;
#endif
  if(!redraw) {
    if(tank.calibration || pairing) return;
    if(tank.scene==reef::Scene::Clock && lastSecond==tank.clock.second) return;
    if(now-lastDraw<interval) return;
  }
  if(redraw || tank.scene==reef::Scene::Clock || tank.calibration) {
    sampleCount=cursor=0;
  } else {
    intervals[cursor]=now-lastDraw;
    cursor=(cursor+1)%64;
    if(sampleCount<64) ++sampleCount;
  }
  lastDraw=now;
  lastSecond=tank.clock.second;
#if TANK_PHONE
  if(pairing){
    reef::Canvas canvas={pixels,tank.view};
    reef::drawPair(canvas,remote.page,pairImage,fixedPin?"Youyu-Desk":pairKey);
  }else
#endif
  tank.render(pixels);
  display.startWrite();
  display.setAddrWindow(board::Offset,0,reef::Side,reef::Side);
  display.writePixels(pixels,reef::Side*reef::Side);
  display.endWrite();
#if TANK_PROFILE == 3
  // Keep scenes centered until the physical prism has been measured.
  static bool wasChart=false;
  bool chart=tank.calibration && !pairing;
  if(chart || wasChart) {
    for(int side=0;side<2;side++){
      int x=side?280:0;
      display.fillRect(x,0,40,240,0);
      if(!chart)continue;
      int edge=side?319:0;
      display.drawFastVLine(edge,0,240,0xFFFF);
      for(int y=0;y<=239;y+=239)display.drawFastHLine(x,y,40,0xFFFF);
      display.fillRect(side?302:0,0,18,18,pixels[side?239:0]);
      display.fillRect(side?302:0,222,18,18,pixels[239*240+(side?239:0)]);
      for(int i=0;i<4;i++)display.fillRect(x+i*10,115,2,10,0x07ff);
    }
    if(chart)display.drawRect(0,0,320,240,0xffff);
  }
  wasChart=chart;
#endif
  redraw=false;
  ++frames;
}
#endif

void setup() {
  Serial.begin(115200);
  delay(250);
  reportBoard();
  // Old three-slot headers continue to work. Missing slots get preset art.
  for(unsigned slot=0;slot<sizeof(tankArt)/sizeof(tankArt[0]) && slot<reef::MaxFish;++slot)
    tank.aquarium.useArt(slot,tankArt[slot]);
#ifdef TANK_INITIAL_SCHOOL
  tank.aquarium.school.load(TANK_INITIAL_SCHOOL);
#endif
#if TANK_PROFILE >= 1
  storageReady=prefs.begin("cybertank",false);
  if(storageReady) tank.restore(prefs.getUShort(board::DisplayKey,0));
  if(storageReady)tank.aquarium.school.load(prefs.getUShort("fishSchool",tank.aquarium.school.pack()));
  savedSchool=pendingSchool=tank.aquarium.school.pack();
  if(storageReady)tank.setSea(prefs.getUChar("seaLight",4));
#if TANK_PHONE
  tank.select(0); // Always arrive at the aquarium, keep fish/style/view preferences.
#endif
  savedSea=pendingSea=tank.aquarium.lagoon.mode;
  saved=pending=tank.settings();
  constexpr size_t bytes=reef::Side*reef::Side*sizeof(reef::Color);
  pixels=static_cast<reef::Color*>(malloc(bytes));
  if(!pixels && psramFound()) pixels=static_cast<reef::Color*>(ps_malloc(bytes));
  if(pixels) {
    SPI.begin(board::Sck,-1,board::Mosi,board::Cs);
#if TANK_PROFILE == 3
    display.begin(board::SpiHz);
#else
    display.init(reef::Side,reef::Side,SPI_MODE0);
#endif
    display.setRotation(board::PanelRotation);
    display.setSPISpeed(board::SpiHz);
    display.fillScreen(0);
    tank.calibration=true;  // brief power-on test before the saved scene
    paint(millis());
    delay(1200);
    tank.calibration=false;
    redraw=true;
  } else Serial.println("ERR no frame memory, serial controls only");
#else
  Serial.println("Serial diagnosis. Display, button and settings storage are disabled.");
#endif
#if TANK_PROFILE == 2
  pinMode(board::Key,INPUT_PULLUP);
#endif
#if TANK_GESTURES
  pinMode(board::Vibration,INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(board::Vibration),vibrationEdge,FALLING);
  Serial.printf("GESTURES pad=GPIO%d switch=GPIO%d. Keep hands off until ready.\n",
      board::TouchPad,board::Vibration);
  gestures.suppress(millis(),1200);
#endif
#if TANK_PHONE
  preparePhone();
#endif
  printHelp();
  reportState();
  lastUpdate=millis();
}

void loop() {
  const uint32_t now=millis();
  tank.step(now-lastUpdate);
  lastUpdate=now;
  readCommands();
#if TANK_PHONE
  servePhone();
#endif
#if TANK_PROFILE == 2
  auto event=key.sample(digitalRead(board::Key)==LOW,now);
  if(event!=reef::Event::None) {tank.handle(event); redraw=true;}
#endif
#if TANK_GESTURES
  senseFish(millis(),key.raw || key.down);
#endif
#if TANK_PROFILE >= 1
  saveIfStable(millis());
  paint(millis());
#endif
#if TANK_PHONE
  delay(remote.idle(millis())?4:2);
#else
  delay(2);
#endif
}
