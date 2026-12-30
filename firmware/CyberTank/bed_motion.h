#pragma once
#include "graphics.h"

namespace reef {
// The global time wraps after 1200 seconds. Each travel cycle divides
// that interval, so the last frame and the first frame join smoothly.
struct BedMotion {
  static int roundPixel(float n) {return int(n+(n<0?-.5f:.5f));}
  static float phase(float turns){return turns-int(turns);}
  // Short push, long coast. Smooth acceleration at the bottom and the apex.
  static float thrust(float turns) {
    const float p=phase(turns);
    float u=p<.32f?p/.32f:(1.f-p)/.68f;
    return u*u*(3.f-2.f*u);
  }
  struct Trail {int crab,star,octopus,root;};
  static Trail trail(float t){
    int crab=46+roundPixel(20*wave(t/5.f));
    int star=96+roundPixel(17*wave(t/8.f));
    int octopus=149-roundPixel(21*wave(t/4.f));
    // Share the gap on meeting, instead of letting the claw cross an arm.
    if(star-crab<42) {
      crab=(star+crab-42)/2;
      star=crab+42;
    }
    if(octopus-star<38){
      star=limit((star+octopus-38)/2,crab+42,113);
      octopus=star+38;
    }
    return {crab,star,octopus,214};
  }
  static int solo(int type,float t){
    if(type==1)return 120+roundPixel(80*wave(t/10.f)+6*wave(t/2.5f));
    if(type==2)return 120+roundPixel(71*wave(t/20.f));
    if(type==3)return 120+roundPixel(74*wave(t/12.f)+4*wave(t/2.f));
    return 120;
  }
};
} // namespace reef
