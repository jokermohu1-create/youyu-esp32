// In-memory test peer for browser and pairing pixels. No COM, Wi-Fi or flash.
#include "../firmware/CyberTank/pairing.h"
#include <chrono>
#include <iostream>
#include <string>

using namespace reef;
int main(int argc,char** argv){
  if(argc>1){
    PairImage image;
    std::cin>>image.side;
    if(image.side<21||image.side>33)return 1;
    for(int y=0;y<image.side;y++)for(int x=0;x<image.side;x++){
      char bit;
      if(!(std::cin>>bit))return 2;
      if(bit=='1')image.set(x,y);
    }
    static Color pixels[Side*Side];
    Canvas c={pixels,View{}};
    c.view.load(uint8_t(atoi(argv[1])));
    std::string key;
    std::cin>>key;
    drawPair(c,key.empty()?Remote::Open:Remote::Join,image,key.c_str());
    for(auto color:pixels)std::cout<<(color==0xffff?'1':color?'2':'0');
    return 0;
  }
  using namespace std::chrono;
  Tank t;
  Remote r;
  r.begin(0);
  auto boot=steady_clock::now();
  uint32_t last=0;
  for(std::string line;std::getline(std::cin,line);){
    uint32_t now=duration_cast<milliseconds>(steady_clock::now()-boot).count();
    t.step(now-last);last=now;
    if(line.empty() || !r.receive(t,line.c_str()+1,now,line[0]=='1')){
      std::cout<<"409"<<std::endl;
      continue;
    }
    char reply[144];
    r.status(t,reply,sizeof(reply),now);
    std::cout<<reply<<std::endl;
  }
}
