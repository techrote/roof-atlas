#pragma once
#include "atlas.h"
#include <cmath>
#include <algorithm>

namespace atlas::grotto {
// World Z follows the survey axis. The same 160 sections define visible
// banks, foot height and collision, including both suspended crossings.
constexpr int Count=160;
constexpr float Length=3*Count;
inline const char* reach(float z){
  constexpr const char* names[]={"ROOT MOUTH","MOTH CHAMBER","SIPHON BEND","DROWNED RAIL",
    "FERN CATHEDRAL","CINDER RIFT","BLUE ORGAN","LAST LIGHT"};
  return names[std::min(7,std::max(0,int(z/60)))];
}
inline unsigned dice(int i,int key=0){
  unsigned h=unsigned(i)*0x7af03d91u+unsigned(key)*0xfce9211u;
  h^=h>>15;h*=0x8b2d2d43u;return h^(h>>16);
}
inline float rand01(int i,int key){return (dice(i,key)&1023)*(1.f/1024);}
struct Ring {float x,y,z,width,height,road,drop;};
inline Ring ring(int i){
  const float z=i*3.f;
  auto bulb=[z](float p,float extent){
    const float d=std::abs(z-p)/extent;
    return std::max(0.f,1-d*d);
  };
  const float hall=bulb(23,14)+bulb(85,24)+bulb(204,22)+bulb(269,23)+bulb(387,24)+bulb(460,20);
  const float cut=bulb(204,19)+bulb(336,19);
  const float x=13+8*std::sin(z*.084f-.55f)+3.9f*std::sin(z*.176f+1.2f)+3.7f*std::sin(z*.045f-1.8f);
  const float y=7+2.2f*std::cos(z*.059f)+1.1f*std::sin(z*.137f)-3.8f*bulb(153,43)+3*bulb(260,42);
  const float width=3.15f+hall*5.8f+1.1f*std::sin(z*.17f)+rand01(i,1)+cut*2;
  const float height=4.35f+hall*6.8f+1.05f*std::cos(z*.31f)+rand01(i,2)+bulb(276,20)*5;
  const float road=cut>.05f?1.18f:std::min(3.9f,.57f*width);
  return {x,y,z,width,height,road,cut*9};
}
inline Ring section(float z){
  const int i=std::min(Count-1,std::max(0,int(z/3)));
  const Ring a=ring(i),b=ring(i+1);
  const float t=(z-a.z)/3;
  auto mix=[t](float l,float r){return l+(r-l)*t;};
  return {mix(a.x,b.x),mix(a.y,b.y),z,mix(a.width,b.width),mix(a.height,b.height),
          mix(a.road,b.road),mix(a.drop,b.drop)};
}
inline float heading(float z){
  return std::atan2(section(std::min(Length,z+4)).x-section(z).x,4.f);
}
inline bool inside(float x,float z){
  if(!(z>=.85f&&z<=Length-.85f))return false;
  auto a=section(z);
  return std::abs(x-a.x)<=a.road-.2399f;
}
inline void start(World& w,float z){
  const Ring r=section(z);
  w.x=r.x;w.feet=r.y;w.z=z;w.speed=0;w.pitch=.035f;w.yaw=heading(z);
  w.checkpoint();
}
inline void walk(World& w,float dx,float dz){
  const float z=std::clamp(w.z+dz,.85f,Length-.85f);
  auto r=section(z);
  float x=w.x+dx;
  if(std::abs(x-r.x)>r.road-.24f){
    const int i=std::min(Count-1,int(z/3));
    auto a=ring(i),b=ring(i+1);
    const float side=x>r.x?1.f:-1.f;
    const float slope=(b.x-a.x+side*(b.road-a.road))/3;
    const float slip=(dz+slope*dx)/(1+slope*slope);
    r=section(std::clamp(w.z+slip,.85f,Length-.85f));
    x=w.x+slip*slope;
  }
  w.z=r.z;
  const float m=r.road-.24f;
  w.x=r.x+std::clamp(x-r.x,-m,m);
  w.feet=r.y;
}
// Normal controls drive the continuous motion probe.
inline void follow(App& app){
  auto& w=app.world;
  const float ahead=std::min(Length-1,w.z+2.65f);
  float delta=std::atan2(section(ahead).x-w.x,std::max(.5f,ahead-w.z))-w.yaw;
  if(delta>3.141593f)delta-=6.2831853f;
  if(delta< -3.141593f)delta+=6.2831853f;
  Input in;in.turn=std::clamp(delta*4.f,-1.f,1.f);in.drive=std::abs(delta)>.85f?.35f:1.f;
  app.advance(100000,in);
}
}
