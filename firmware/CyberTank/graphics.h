#pragma once
#include <stdint.h>

namespace reef {
constexpr int Side = 240;
using Color = uint16_t;
constexpr Color rgb(int r, int g, int b) {
  return Color((r & 248) << 8 | (g & 252) << 3 | b >> 3);
}
inline Color shade(Color c, int v) {
  return Color(((((c >> 11) * v) >> 8) << 11) |
               (((((c >> 5) & 63) * v) >> 8) << 5) | (((c & 31) * v) >> 8));
}
template<class T> inline T limit(T n, T lo, T hi) { return n<lo?lo:n>hi?hi:n; }
inline int mag(int n) { return n<0?-n:n; }
inline float wave(float turns) {
  // One smooth periodic cycle, also available on freestanding WebAssembly.
  float p=turns-int(turns);
  if (p<0) p+=1;
  if (p>0.5f) p-=1;
  return p*(8-16*(p<0?-p:p));
}
struct Random {
  uint32_t state=67317;
  int get(int n) {
    state ^= state<<13; state ^= state>>17; state ^= state<<5;
    return int(state % uint32_t(n));
  }
};

struct View {
  uint8_t rotation=0;
  bool mirrorX=false, mirrorY=false;
  uint8_t bits() const { return (rotation&3) | (mirrorX?4:0) | (mirrorY?8:0); }
  void load(uint8_t b) { rotation=b&3; mirrorX=b&4; mirrorY=b&8; }
};

// Coordinates are always upright. Apply the same transform to every scene.
struct Canvas {
  Color* data;
  View view;
  void clear() {
    for (int i=0; i<Side*Side; ++i) data[i]=0;
  }
  void dot(int x, int y, Color c) {
    if (unsigned(x)>=Side || unsigned(y)>=Side) return;
    int u=x, v=y;
    switch(view.rotation) {
      case 1: u=239-y; v=x; break;
      case 2: u=239-x; v=239-y; break;
      case 3: u=y; v=239-x; break;
    }
    if(view.mirrorX) u=239-u;
    if(view.mirrorY) v=239-v;
    data[v*Side+u]=c;
  }
  void rect(int x,int y,int w,int h,Color c) {
    // Most sky, water and tree pixels are solid spans in the upright view.
    // Clip once per rectangle instead of transforming every pixel.
    if((w>=5 || h>=5) && !view.bits()) {
      if(w<=0 || h<=0 || x>=Side || y>=Side || x<=-w || y<=-h)return;
      if(x<0){w+=x;x=0;}
      if(y<0){h+=y;y=0;}
      if(w>Side-x)w=Side-x;
      if(h>Side-y)h=Side-y;
      for(int j=0;j<h;++j) {
        Color *row=data+(y+j)*Side+x;
        for(int i=0;i<w;++i)row[i]=c;
      }
      return;
    }
    for(int j=0;j<h;++j) for(int i=0;i<w;++i) dot(x+i,y+j,c);
  }
  void disk(int x,int y,int r,Color c) {
    if(r>=5) {
      int w=r;
      for(int j=0;j<=r;++j){
        while(w*w+j*j>r*r)--w;
        rect(x-w,y+j,2*w+1,1,c);
        if(j)rect(x-w,y-j,2*w+1,1,c);
      }
      return;
    }
    for(int j=-r;j<=r;++j) for(int i=-r;i<=r;++i)
      if(i*i+j*j<=r*r) dot(x+i,y+j,c);
  }
  void line(int x,int y,int a,int b,Color c) {
    int dx=mag(a-x),dy=-mag(b-y),sx=x<a?1:-1,sy=y<b?1:-1,err=dx+dy;
    for(;;) {
      dot(x,y,c);
      if(x==a && y==b) break;
      int e=err*2;
      if(e>=dy) {err+=dy;x+=sx;}
      if(e<=dx) {err+=dx;y+=sy;}
    }
  }
  void digits(int mid,int y,const char* text,int scale,Color c) {
    // 5 x 7 glyphs, with narrow punctuation.
    static const uint8_t font[][7]={
      {14,17,17,17,17,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
      {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
      {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
      {14,17,17,15,1,1,14},{0,0,1,0,1,0,0},{0,0,0,31,0,0,0},
      {15,16,16,14,1,1,30},{31,16,16,30,16,16,31},{31,4,4,4,4,4,4}
    };
    int w=-1;
    for(const char* p=text;*p;++p) w+=(*p==':'?2:6);
    int x=mid-w*scale/2;
    for(;*text;++text) {
      char ch=*text;
      int k=ch==':'?10:ch=='S'?12:ch=='E'?13:ch=='T'?14:
            ch>='0' && ch<='9'?ch-'0':11;
      int cols=k==10?1:5;
      for(int j=0;j<7;++j) for(int i=0;i<cols;++i)
        if(font[k][j]&(1<<(cols-1-i))) rect(x+i*scale,y+j*scale,scale,scale,c);
      x+=(cols+1)*scale;
    }
  }
  void chart() {
    const Color palette[]={0xf800,0x07e0,0x001f,0xffff};
    for(int k=0;k<4;k++) {
      int x=k%2?222:0,y=k>=2?222:0;
      rect(x,y,18,18,palette[k]);
      for(int n=0;n<=k;++n) rect(x+2+4*n,y+4,2,10,0);
      rect(32+k*44,39,44,24,palette[k]);
    }
    for(int i=0;i<4;i++) {
      int p=18+i*6;
      rect(p,0,2,5,0xffff);rect(239-p,235,2,5,0xffff);
    }
    digits(120,91,"12:34",7,0xffff);
    rect(65,177,111,6,0x07ff);
    for(int i=0;i<=21;i++) rect(155+i,156+i,7,48-2*i,0x07ff);
  }
};
} // namespace reef
