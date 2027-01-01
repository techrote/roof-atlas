#pragma once
#include "ship.h"
namespace atlas {
// The central causeway opens along the optical axis of both rings.
inline void heliograph(Ship& b){
  b.box(12,4,1,19,4,8,Tile); b.box(14,4,9,17,4,13,Path);
  b.box(5,4,14,26,4,18,Tile); b.box(10,4,32,21,4,35,Brass);
  b.at(Exit,15,5,2);
  for(int side:{0,1}){
    const int edge=side?20:10,p=side?23:6;
    b.box(p-1,4,19,p+3,4,35,Path);
    b.box(edge,1,1,edge+1,11,6,Rock);
    b.box(edge,1,7,edge+1,9,8,Brass);
    b.box(p,1,15,p+2,3,18,Dark);
    b.box(p,1,31,p+2,3,34,Dark);
    b.box(p-1,8,16,p+3,8,35,Tile);
    b.box(p,8,36,p+2,8,42,Path);
    b.box(p-2,8,42,p+4,8,46,Brass);
    b.box(p,1,39,p+2,7,43,Rib);
    for(int z:{19,29,40}){
      const int x=side?27:3;
      b.box(x,1,z,x+1,16,z+1,Copper);
      b.box(x,17,z,x+1,17,z+1,Brass);
    }
    const int x=side?22:8;
    b.box(x,1,23,x+1,7,25,Rock);
    b.box(x,9,23,x+1,13,24,Rib);
    b.box(x,14,23,x+1,14,24,Brass);
  }
  b.box(12,11,2,19,11,4,Dark);
  b.box(10,8,31,12,8,35,Tile);
  b.box(19,8,31,21,8,35,Tile);
  b.at(Switch,7,9,33);
  if(b.active){
    b.box(13,8,32,18,8,34,Power);
    b.box(14,8,18,17,8,31,Brass);
    b.box(10,8,16,21,8,18,Power);
  }
  b.at(Lift,7,5,17);b.at(Lift,24,5,17);
}
inline void heliographDetail(Trim& d,int fx){
  constexpr float step=.261799388f;
  auto ring=[&](float z,float r,float band,float thickness,int n){
    auto point=[&](int i,float a,float dz){
      float t=i*step*24/n;
      return Vec{16+std::cos(t)*a,10.8f+std::sin(t)*a,z+dz};
    };
    for(int i=0;i<n;i++){
      auto a=point(i,r,0),b=point(i+1,r,0);
      auto c=point(i,r,thickness),e=point(i+1,r,thickness);
      d.quad(a,b,point(i+1,r+band,0),point(i,r+band,0),i%3?0xe7a456:0xad5645);
      d.quad(c,e,point(i+1,r+band,thickness),point(i,r+band,thickness),0xe7a456);
      d.quad(a,c,e,b,i%2?0x643737:0x96533a);
      d.quad(point(i,r+band,0),point(i+1,r+band,0),point(i+1,r+band,thickness),point(i,r+band,thickness),0x643737);
      d.line(a,b,d.active?Aqua:Gold,i%3?7:13,2);
      d.line(b,point(i+1,r+band,0),Amber,5);
      if(i<12){
        float t=2*i*step+(d.active?d.w.tick*.002f:0);
        float u=std::cos(t),v=std::sin(t);
        d.line({16+r*u,10.8f+r*v,z},{16+(r-.55f)*u,10.8f+(r-.55f)*v,z},Ice,13,2);
      }
    }
  };
  ring(23.3f,5.54f,.84f,1.42f,24);
  ring(29.7f,4.35f,.33f,.36f,16);
  for(int s:{-1,1}){
    for(int i=0;i<9;i++){
      float z=i*6.f-1,x=16+s*(19.f+float((i*7)%4)),h=5.f+(i*13)%9;
      d.quad({x,0,z},{x,0,z+8},{x+s*3,h,z+6},{x+s*2,h+2,z},i%2?0x8a4747:0x6b3642);
      d.tri({x,0,z},{x+s*2,h+2,z},{x-s*2,0,z+3},0xbb6443);
      if(i%2){
        x=16+s*14.f;
        d.tri({x,6,z},{x+s*2,17,z+2},{x,10,z+4},0xf6c47d);
        d.line({x,6,z},{x+s*2,17,z+2},Gold,5,2);
      }
    }
    for(int z:{19,29,40}){
      float x=s<0?4:28;
      d.line({x,17.9f,float(z)},{x,20.7f,float(z)},Amber,9,2);
      d.line({x,10,float(z)-.07f},{x,16,float(z)-.07f},Gold,9,3);
      d.line({x,17,float(z)},{x-s*5,9,float(z)-2},Gold,6);
    }
  }
  d.quad({-8,.05f,-6},{39,.05f,-6},{39,.05f,62},{-8,.05f,62},0x243554);
  for(int i=0;i<46;i++){
    float z=1+i*1.15f,x=16.f+std::sin(i*13.f)*4.1f;
    float k=(fx?std::sin(i+d.w.tick*.038f):0);
    d.line({x-2+k,.1f,z},{x+1.3f+k,.1f,z},i%3?Gold:Ice,5+i%5,1);
  }
  for(int i=0;i<14;i++){
    float x=i*4.7f-17,h=6+(i*7)%5;
    d.tri({x-3,0,57},{x+8,0,57},{x+1,h,57},i%2?0x824450:0x632d48);
  }
  for(int i=0;i<24;i++){
    auto sun=[&](int k,float x,float y,float r){
      return Vec{x+r*std::cos(step*k),y+r*std::sin(step*k),54};
    };
    for(int j=0;j<2;j++){
      const float x=j?23:16,y=j?17:12.8f,r=j?1.45f:5.7f;
      const auto a=sun(i,x,y,r),b=sun(i+1,x,y,r);
      d.tri({x,y,54},a,b,j?0xf5a975:0xffeb94);
      d.line(a,b,j?Amber:Gold,14,2);
    }
  }
  for(float z=18;z<33;z+=2)d.line({7.5f,9.04f,z},{7.5f,9.04f,z+1},Gold,12,2);
  for(float x:{7.5f,24.5f})for(int h:{5,9}){
    d.line({x-.48f,h+.03f,17},{x+.48f,h+.03f,17},Aqua,15,3);
    d.line({x-.48f,h+.03f,18},{x+.48f,h+.03f,18},Aqua,15,3);
  }
  for(float x:{7.1f,7.9f})d.line({x,9,34.1f},{x,10.45f,34.1f},d.active?Aqua:Gold,15,3);
  if(d.active)d.line({16,10.8f,24.7f},{16,10.8f,53},Gold,13,2);
}
}
