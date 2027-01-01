#pragma once
#include "ship.h"

namespace atlas {
// The constellation has a fixed shell and order. Retain the original
// ordinal for colour, intensity and pen width after rejecting points.
template<class Put> constexpr void starShell(Put put){
  unsigned seed=5347529;
  auto axis=[&](){seed=seed*1664525u+1013904223u;return float(int(seed>>16)-32768)/32768;};
  for(int i=0;i<2350;i++){
    const float x=axis(),y=axis(),z=axis(),r=x*x+y*y+z*z;
    if(r<.2f||r>1|| (z>0&&x*x+(y-.34f*z)*(y-.34f*z)<.157f*z*z))continue;
    const float k=71.f/std::sqrt(r);
    put(Vec{x*k,y*k,z*k},i);
  }
}
#if defined(ATLAS_HANDHELD)
struct StarShell {
  Vec offset[1085]{};
  uint16_t ordinal[1085]{};
  int count=0;
  constexpr StarShell(){
    starShell([&](Vec v,int i){offset[count]=v;ordinal[count++]=uint16_t(i);});
  }
};
// The ESP32 compiler folds sqrtf at build time. Keep the exact same
// sqrt and division when testing with a non-constexpr host math library.
#if defined(ARDUINO)
inline constexpr StarShell stars{};
static_assert(stars.count==1085);
#else
inline const StarShell stars{};
#endif
#endif

// Only the star field follows the eye. The mast, torn solar vanes, bridge
// mullions and the empty tether have parallax and use the hull depth test.
inline void exteriorDetail(Trim& d){
  const auto& w=d.w;
  if(d.emit){
    auto star=[&](Vec v,int i){
      Vec p{w.x+v.x,w.feet+1.43f+v.y,w.z+v.z};
      if(d.inView&&!d.inView(d.context,p,0))return;
      d.line(p,p,i%11?Ice:Gold,4+i%12,i%23?1:2);
    };
#if defined(ATLAS_HANDHELD)
    for(int i=0;i<stars.count;i++)star(stars.offset[i],stars.ordinal[i]);
#else
    starShell(star);
#endif
  }
  constexpr unsigned alloy=0x6c7474,iron=0x261f1d,glass=0x10212c;
  auto face=[&](float x,float y,float X,float Y,float z,unsigned c){
    d.quad({x,y,z},{X,y,z},{X,Y,z},{x,Y,z},c);
  };
  // Forward observation deck, viewed from the pressure side of the window.
  face(6,10,20,15,18.02f,glass);
  for(int i=0;i<7;i++){
    float x=6.f+2*i;
    face(x+.11f,10.16f,x+1.9f,11.5f,18.04f,0x15272e);
    face(x,10,x+.1f,15,18.08f,alloy);
    d.line({x+.2f,14.71f,18.09f},{x+1.7f,14.71f,18.09f},i==4?Red:Ice,i==4?8:5,2);
    d.line({x+.28f,11.62f,18.08f},{x+.72f,11.62f,18.08f},Amber,5);
    if(i==4||i==2)for(int k=0;k<3;k++)
      d.line({x+.32f,12.74f,18.12f},{x+1.3f-.28f*k,14.42f-1.03f*k,18.12f},Ice,4);
  }
  for(float y:{10.f,14.78f})face(5.86f,y,20.13f,y+.21f,18.15f,alloy);
  // Prow armour peeled away from a row of recessed pressure frames.
  for(float s:{-1.f,1.f}){
    auto p=[&](float x,float y,float z){return Vec{13+s*x,y,z};};
    for(int j=0;j<7;j++){
      const float x=j*1.02f;
      d.quad(p(x,15,18.2f),p(x+1,15,18.2f),p(x+1,16.7f,16.1f),p(x,16.7f,16.1f),j&1?0x3c4146:0x464346);
      d.quad(p(x,9.08f,18.03f),p(x+1,9.08f,18.03f),p(x+1,10,18.26f),p(x,10,18.26f),j%3?0x302c2b:0x703620);
      d.line(p(x,9.36f,18.14f),p(x+.6f,9.36f,18.14f),j%3?Amber:Red,7,2);
      d.line(p(x,15.1f,18.18f),p(x,16.74f,16.1f),Ice,4);
    }
    for(int k=0;k<4;k++){
      const float x=1+2*k;
      d.quad(p(x,10,18.06f),p(x,15,18.06f),p(x+.18f,14.5f,18.38f),p(x+.18f,10.5f,18.38f),0x555b60);
      d.line(p(x,14.8f,18.1f),p(x-.76f,14.06f,18.1f),Ice,5);
      d.line(p(x,10.2f,18.1f),p(x-.55f,10.73f,18.1f),Ice,5);
    }
    for(float z:{18.04f,18.18f})d.line(p(7.32f,10,z),p(7.32f,14.8f,z),Amber,7,2);
  }
  for(float x:{25.48f,27.52f})d.line({x,9,16.03f},{x,11.44f,16.03f},Aqua,13,3);
  d.line({25.48f,11.44f,16.03f},{27.52f,11.44f,16.03f},Aqua,13,3);
  for(int i=0;i<7;i++){
    const float x=2.4f+3.9f*i;
    d.line({x,9.03f,26.1f},{x+.94f,9.03f,26.1f},Ice,10,2);
    for(float z:{26.03f,28.96f}){
      d.line({x,8.94f,z},{x+1.8f,7.75f,z},Amber,5);
      d.line({x+1.8f,7.75f,z},{x+3.6f,8.94f,z},Amber,5);
    }
  }
  for(float s:{-1.f,1.f}){
    const float end=s<0?2.f:29.f;
    // Radiators on outriggers. Several panels have been torn from the bus.
    for(int j=0;j<9;j++){
      const float z=1.25f+j*2.9f;
      auto p=[&](float u,float v){return Vec{end+s*u,7+u*.35f,z+v};};
      d.line(p(0,0),p(14,0),Ice,5,2);
      for(int i=0;i<4;i++){
        if((i==3&&(j==5||j==3||j==7))||(i==2&&j==5&&s>0))continue;
        const float k=2.2f+2.95f*i;
        d.quad(p(k,.03f),p(k+2.82f,.03f),p(k+2.82f,2.72f),p(k,2.72f),i%2?0x213657:0x142445);
        d.line(p(k,.03f),p(k,2.76f),Violet,6);
        d.line(p(k,1.31f),p(k+2.8f,1.31f),Ice,3);
      }
    }
    // Two feed horns, dish ribs and a broken tension line.
    const float hub=13.5f+s*7;
    // Preserve the final sample at 2 pi, including its rounding error.
    struct Rim {
      float x[17],y[17];
      Rim(){
        for(int k=0;k<=16;k++){
          float t=k*.39269908f;
          x[k]=std::cos(t);y[k]=std::sin(t);
        }
      }
    };
    static const Rim dish;
    auto rim=[&](int k,float r){
      return Vec{hub+dish.x[k]*r,16+dish.y[k]*r,40+.33f*r*r};
    };
    for(int j=0;j<16;j++){
      if(s<0&&j>=2&&j<=5)continue;
      for(float r:{.25f,1.65f}){
        d.quad(rim(j,r),rim(j+1,r),rim(j+1,r+1.4f),rim(j,r+1.4f),j%2?alloy:0x434b51);
        d.line(rim(j,r+.02f),rim(j,r+1.46f),Ice,4);
      }
      d.line(rim(j,3.1f),rim(j+1,3.1f),Amber,6);
    }
    for(int i=0;i<5;i++){
      const float z=28.75f+1.58f*i,x=13.5f+s*1.48f;
      d.line({x,9.04f,z},{x,9.04f,z+.54f},Aqua,10,2);
    }
    for(int i=0;i<4;i++){
      const float z=4.f+i*3.2f,x=13.5f+s*8;
      d.line({x,14,z},{x+s*3.4f,21,z+2},Amber,6,3);
      d.line({x+s*3.4f,21,z+2},{x+s*3.4f,21.25f,z+2},Red,12,3);
    }
  }
  // The thirteenth harness. No astronaut left inside it.
  Vec hook{14.86f,9,32};
  const float drift=.39f*std::sin(w.tick*.019f);
  for(int j=1;j<=11;j++){
    const float t=j/11.f;
    Vec p{14.86f+t*4,9+3*t-1.1f*std::sin(4*t),32+t*drift};
    d.line(hook,p,Gold,7,2);hook=p;
  }
  for(float dx:{-.3f,.3f}){
    const float x=hook.x+dx;
    d.line({x,hook.y-.15f,hook.z},{x,hook.y+1,hook.z},Ice,8,2);
    d.line({x,hook.y+1,hook.z},{hook.x,hook.y+.3f,hook.z},Amber,5);
  }
  face(hook.x-.32f,hook.y+.12f,hook.x+.32f,hook.y+.41f,hook.z,iron);
  d.line({13.45f,18,38.54f},{13.45f,21.7f,38.54f},Ice,5,3);
  d.line({13.45f,21.7f,38.54f},{13.45f,22,38.54f},Red,(w.tick/42)%2?15:5,3);
}
}
