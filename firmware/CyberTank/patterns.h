#pragma once
#include "graphics.h"

namespace reef {
constexpr int MaxFish=5, PatternCount=6, ResidentCount=6;
constexpr int ArtWidth=25, ArtHeight=14, ArtSize=ArtWidth*ArtHeight;
using FishArt = Color[ArtSize];

// The first five choices are distinct silhouettes. The last one mixes them.
// All templates face right. The first six columns are animated by the renderer.
inline int silhouette(int theme,int slot) {
  return theme==5?(slot+1)%5:theme;
}
inline Color variantPixel(int shape,int slot,int i,int j) {
  static const char sprites[4][ArtHeight][ArtWidth+1]={
    {
      "                         ",
      "  w          aaw         ",
      "  wrw      wwwrraa       ",
      "   wraw  warrwwhhhhw     ",
      "   wwrrawhrrrwwrrrrwwh   ",
      "    wwwwaahhwwwrhrwwwww  ",
      "    ahwwwwwhhbwwwwwkxww  ",
      "   wwawhrrwwwbwwwwwwbwhh ",
      "  www waarrwwwwbbrwwwh a ",
      " wrw  w  whhawrrrhhha    ",
      " w   w    ahwaaawww    a ",
      "         whw    hww      ",
      "        wh       hw      ",
      "                         "
    },
    {
      "   hwwwwh      wh        ",
      " wwhaahhhhh  whaahw      ",
      "whahhaaaaaaaaaaahhh      ",
      " hhhhaaaasrraaahwwhh     ",
      "whaaaasrrrsrrrhhaaaaa    ",
      " hhhaasrrrhhhahwaaakxh   ",
      "whaasssrrrahhahwhhaaaah  ",
      " haasssrrrrhahahhhhaaaa  ",
      "whaassrraaasssrraaasss   ",
      " hhhaaashhhsrrrrrrssa    ",
      "whaahhaaaasaaaaasar  h   ",
      " hhaahhhaaaaahaah a   w  ",
      "  wwhh ahhhhhaahh  w     ",
      "    wh  whwwh  wh        "
    },
    {
      "             h  h        ",
      "          h hhaahh h     ",
      "         ahhaahhaahha    ",
      "        haabaaaabaahaa   ",
      "   h    aaaaaabaawwwwaa  ",
      "  haa  habaaaaaawkkxkwa  ",
      "  haasaarraabaaawkkkkwh  ",
      "  whassrrhhaaahhwkkkwh a ",
      "  waa  arrhhhhhhwwwwwwwa ",
      "   a   ahhhhhhwwwrrrwww  ",
      "        awwwwwwwwwwwww   ",
      "         whwwwwwwwwwh    ",
      "           aahhhhaaa     ",
      "             s   s       "
    },
    {
      "                         ",
      "                w        ",
      "  hhw        whaa        ",
      "   aahhw    waaashw      ",
      "    aasshaaaassssssh     ",
      "    whhaabbbbbbbaaaahh   ",
      "     bwwwwwwwwwwwwwwkhw  ",
      "     rhhhhhhaaaaaaaakxah ",
      "    rssrrrrrrrrrsssaaa   ",
      "   rrh  rssrrrrrsssa     ",
      "  rr       srraaa        ",
      "  r         rah          ",
      "             w           ",
      "                         "
    }
  };
  // Edge, reflected light, secondary pigment, shadow, markings.
  static const Color palettes[4][MaxFish][5]={
    {
      {0xfca7,0xff54,0xfa03,0xe8a4,0x2947},{0xc618,0xe77f,0xf323,0x7cb5,0x1110},
      {0xfc88,0xff70,0xfd62,0xc225,0x5146},{0xfccc,0xffda,0xfa72,0x9989,0x5109},
      {0x84f7,0xceff,0x5b9e,0x120d,0x10e7}
    },{
      {0x2bde,0x4fdf,0xf138,0x6115,0x1045},{0xeab1,0xff54,0xb815,0x8092,0x1087},
      {0x953f,0xf79f,0x499d,0x3010,0x0828},{0x05d1,0xbff5,0x3a79,0x1936,0x1149},
      {0xf9b0,0xfdbe,0xfbe3,0xa088,0x28a4}
    },{
      {0xfde0,0xff6f,0xfb51,0xf3c3,0x9a68},{0x57ce,0xcff3,0xfe66,0x0513,0x1149},
      {0xfbf5,0xfe3c,0xfa08,0xca16,0x714e},{0x45df,0x97ff,0xf973,0x1354,0x192d},
      {0xb49e,0xe61f,0xfdd1,0x7238,0x390f}
    },{
      {0x02be,0x07ff,0xff03,0x4812,0x195f},{0xb95f,0xfd5f,0x57f8,0x290e,0x799d},
      {0x07af,0xceec,0xf986,0x1253,0x03ad},{0xf26d,0xff69,0xa37f,0x6810,0xc307},
      {0x5a7f,0x9fdf,0xf981,0x2893,0x3c7f}
    }
  };
  char k=sprites[shape-1][j][i];
  if(k==' ')return 0;
  if(k=='k')return 0x0843;
  if(k=='x')return 0xffff;
  if(k=='w')return shape==1?0xffbc:shape==3?0xffd9:0xefff;
  return palettes[shape-1][slot][k=='a'?0:k=='h'?1:k=='r'?2:k=='s'?3:4];
}

struct School {
  int count=3,theme=0,resident=1;
  bool handDrawn=true;
  // Keep the existing 16-bit scene settings intact, on disk as well as in RAM.
  // Bit 9 controls artwork. Bits 6..8 hold the six available layouts.
  uint16_t pack() const {
    return uint16_t(count | (theme<<3) | (resident<<6) | (handDrawn?0:512));
  }
  bool configure(int n,int pattern,int buddy,int custom){
    if(n<1 || n>MaxFish || pattern<0 || pattern>=PatternCount ||
        buddy<0 || buddy>=ResidentCount || (custom!=0 && custom!=1))return false;
    count=n;theme=pattern;resident=buddy;handDrawn=custom!=0;return true;
  }
  bool load(int v){
    if(v<0 || v>=2048)return false;
    // Older saves used bit 10 for an extra layout bit. Keep the fish and art
    // preferences from a retired layout, leaving its seabed empty.
    int buddy=((v>>6)&7)|((v>>7)&8);
    if(buddy>=6 && buddy<=9)buddy=0;
    return configure(v&7,(v>>3)&7,buddy,(v&512)==0);
  }
};
} // namespace reef
