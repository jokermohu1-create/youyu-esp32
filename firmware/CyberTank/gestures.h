#pragma once
#include "tank.h"

namespace reef {
// Millisecond timestamps are unsigned so wrap-around is harmless.
// ESP32-S3 touch readings INCREASE on touch. Keep this independent of Arduino
// so the same code can be replayed with synthetic samples on the desktop.
struct Pad {
  uint32_t last=0, base=0, since=0, stableSince=0;
  uint16_t samples=0;
  bool high=false, held=false, ready=false;
  uint32_t trip() const { return base+base*15/100; }
  bool sample(uint32_t value, uint32_t now) {
    if(!value || value>=0xffffffu) {
      *this=Pad{};
      return false;
    }
    last=value;
    if(!ready) {
      if(!samples || value>base+base/12 || value<base-base/12) {
        base=value; samples=1; stableSince=now;
      } else {
        base=(7*base+value)/8;
        if(samples<12) ++samples;
        if(samples>=12 && now-stableSince>=1200) ready=true;
      }
      return false;
    }
    // Follow slow baseline changes, never a held finger. A much lower
    // baseline can mean that the electrode was held during startup.
    if(value<base-base/5) {
      *this=Pad{};
      return false;
    }
    bool contact=value>(high?base+base*7/100:trip());
    if(contact!=high) { high=contact; since=now; }
    if(!high) {
      if(now-since>=90) held=false;
      if(!held) base=(63*base+value+32)/64;
    } else if(!held && now-since>=45) {
      held=true;
      return true;
    }
    return false;
  }
};

struct Gestures {
  Pad pad;
  bool pending=false, blocked=false;
  uint32_t knockAt=0, blockedAt=0;
  uint32_t cooldown=0;
  void suppress(uint32_t now,uint32_t duration) {
    pending=false;
    blocked=true; blockedAt=now; cooldown=duration;
  }
  Event sample(uint32_t raw, bool pulse, uint32_t now, bool enabled=true) {
    // Keep measuring while muted, so changing scenes with a finger still
    // down cannot turn an old touch into a new feed.
    bool touched=pad.sample(raw,now);
    if(!enabled) {suppress(now,250);return Event::None;}
    if(blocked && now-blockedAt<cooldown) return Event::None;
    blocked=false;
    // One finger can also shake the case. Give stable contact priority
    // over a simultaneous spring pulse and merge mechanical chatter.
    if(touched) {
      suppress(now,900);
      return Event::Act;
    }
    if(pad.held) {pending=false;return Event::None;}
    if(pulse && !pending) {pending=true;knockAt=now;}
    if(pending && now-knockAt>=180 && !pad.high) {
      suppress(now,900);
      return Event::Knock;
    }
    return Event::None;
  }
};
} // namespace reef
