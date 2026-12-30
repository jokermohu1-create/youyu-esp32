#include "../firmware/CyberTank/tank.h"

// Freestanding wasm has no C runtime. No browser imports or network calls.
extern "C" void* memset(void* ptr, int v, __SIZE_TYPE__ len) {
  auto* p=static_cast<unsigned char*>(ptr);
  for(__SIZE_TYPE__ i=0;i<len;++i) p[i]=static_cast<unsigned char>(v);
  return ptr;
}
static reef::Tank tank;
static reef::Button key;
static reef::Color pixels[reef::Side*reef::Side];
static reef::FishArt artwork[reef::MaxFish], draft;
static reef::Aquarium studio;
extern "C" {
int seaMode(){return tank.aquarium.lagoon.mode;}
int selectSea(int v){return tank.setSea(v);}
int sunlight(){return tank.light();}
int pearlCount(){return tank.aquarium.lagoon.pearls;}
int coralCount(){return tank.coral();}
int jellyActive(){return tank.aquarium.lagoon.jellyTime();}
int tourTime(){return tank.aquarium.lagoon.tour;}
int tourStart(int v){return tank.showcase(v!=0);}
int lure(int x,int y){return tank.guide(x,y);}
int guiding(){return tank.aquarium.lagoon.guided;}
void letGo(){tank.aquarium.lagoon.guided=0;}
int fishAt(int x,int y){
  if(tank.scene!=reef::Scene::Fish || tank.calibration || tank.story.playing)return -1;
  return tank.aquarium.pick(x,y);
}
int meals(int i){return i>=0&&i<reef::MaxFish?int(tank.aquarium.lagoon.meals[i]):-1;}
int school(){return tank.aquarium.school.pack();}
int setSchool(int bits){return tank.aquarium.school.load(bits);}
int resident(){return tank.aquarium.school.resident;}
int withResident(int n){
  if(n<0 || n>=reef::ResidentCount)return -1;
  auto school=tank.aquarium.school;
  school.resident=n;
  return school.pack();
}
int customSlots(){
  int bits=0;
  for(int i=0;i<reef::MaxFish;++i)if(tank.aquarium.art[i])bits|=1<<i;
  return bits;
}
// Render the actual device artwork for the palette, separate from active fish.
reef::Color* swatch(int row,int n){
  reef::Canvas c={pixels,{}};
  c.rect(0,0,112,72,0);
  if(row==0 && n>=0 && n<reef::PatternCount){
    studio.school.theme=n;
    studio.art[0]=nullptr;
    if(n==5){
      studio.sprite(c,0,reef::Fish{17,9,0,0,.1f,1,1});
      studio.sprite(c,1,reef::Fish{37,24,0,0,.1f,-1,1});
    } else studio.sprite(c,0,reef::Fish{28,18,0,0,.03f,1,2});
  }else if(row==1 && n>=0 && n<reef::ResidentCount){
    if(n==5)for(int i=0;i<4;i++)reef::Seabed::animal(c,i+1,28+(i%2)*56,33+(i/2)*36,.4f);
    else if(n)reef::Seabed::animal(c,n,28,32,.4f);
    else for(int i=0;i<5;i++)c.disk(10+i*9,22-i%2*4,3+i%3,0x5573);
  }
  return pixels;
}
reef::Color* fishDraft() {return draft;}
void fishTemplate(int slot) {
  if(slot<0 || slot>=reef::MaxFish) return;
  for(int j=0;j<reef::ArtHeight;++j) for(int i=0;i<reef::ArtWidth;++i)
    draft[j*reef::ArtWidth+i]=tank.aquarium.templatePixel(slot,i,j);
}
int applyFish(int slot) {
  if(slot<0 || slot>=reef::MaxFish) return -1;
  for(int i=0;i<reef::ArtSize;++i) artwork[slot][i]=draft[i];
  return tank.aquarium.useArt(slot,artwork[slot]);
}
// Preview the editor's scratch buffer with the real animation. The tank is untouched.
reef::Color* tryFish(uint32_t ms) {
  reef::Canvas c={pixels,{}};
  c.rect(0,0,96,56,0);
  studio.art[0]=draft;
  studio.fish[0].x=48;studio.fish[0].y=28;
  studio.fish[0].phase=(ms%8000)*0.0015f;
  studio.drawFish(c,0);
  return pixels;
}
int currentScene(){return int(tank.scene);}
int storyIndex(){return tank.story.playing?tank.story.number:-1;}
void setQuiet(int value){tank.story.quiet=value;if(value && tank.scene==reef::Scene::Fish)tank.story.end();}
void chooseWeather(int value){if(value>=0 && value<reef::Weather::Count)tank.weather.kind=value;}
uint8_t* paper(){return tank.release.mask;}
void shred(int n){if(tank.scene==reef::Scene::Shred && !tank.release.playing)tank.release.start(n);}
int shredding(){return tank.release.playing;}
int phase(){return int(tank.garden.state);}
int demoMode(){return tank.garden.demo;}
uint32_t remaining(){return tank.garden.left;}
int flowers(){return tank.garden.blossoms;}
void advanceFocus(uint32_t ms){tank.garden.advance(ms);}
void resetFocus(int quick){tank.garden.reset(quick);}
void setFlowers(int n){tank.garden.blossoms=reef::limit(n,0,999);}
void resumeFocus(int state,int quick,uint32_t remaining){
  if(state<0 || state>5)return;
  reef::Garden &g=tank.garden;
  g.reset(quick);
  if(state==0)return;
  if(state==5){g.state=reef::Garden::Done;g.left=0;return;}
  if(!remaining || remaining>(state>=3?g.breakTime():g.duration()))return;
  g.state=reef::Garden::State(state);g.left=remaining;
}
// The browser has an independent real-time timer even while editing artwork.
reef::Color* pageFrame(uint32_t ms){tank.step(ms,false);tank.render(pixels);return pixels;}
void selectScene(int n) { tank.select(n); }
void action(int x) { tank.handle(reef::Event::Act,reef::limit(x,0,239)); }
int knock() {
  if(tank.calibration || tank.scene!=reef::Scene::Fish || tank.aquarium.alarm>0) return 0;
  tank.handle(reef::Event::Knock);
  return 1;
}
void sampleKey(int down, uint32_t now) { tank.handle(key.sample(down,now)); }
void configure(int view) { tank.view.load(view&15); }
void setChart(int enabled) { tank.calibration=enabled;if(enabled)tank.aquarium.lagoon.leave(); }
void setAuto(int enabled) { tank.fireworks.automatic=enabled; }
void restore(int value) { tank.restore(uint16_t(value)); }
int settings() { return tank.settings(); }
int syncTime(int y,int m,int d,int h,int mi,int s) {return tank.clock.set(y,m,d,h,mi,s);}
reef::Color* frame(uint32_t ms) {tank.step(ms);tank.render(pixels);return pixels;}
}
