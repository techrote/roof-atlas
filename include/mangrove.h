#pragma once
#include "ship.h"

namespace atlas {
// A tidal ruin. Only the old boardwalks, masonry and lift platforms
// support the player. The tide fills the holes between their pilings.
inline void mangrove(Ship& b){
  auto walk=[&](int x,int z,int X,int Z,int h=1){
    b.box(x,h-1,z,X,h-1,Z,Tile);
  };
  walk(12,1,18,6);
  walk(14,6,16,18);
  walk(4,17,25,19);
  walk(21,8,23,16);
  walk(16,8,21,10);
  walk(12,20,15,26);
  walk(12,24,26,26);
  walk(24,27,26,42);
  walk(13,40,24,42);
  walk(11,38,14,46);
  walk(5,44,14,46);
  b.at(Exit,15,1,2);
  b.box(12,1,1,18,3,1,Rib);
  b.box(14,1,1,16,3,1,Glass);

  // Western winch walk, eastern fish market and a two-storey lighthouse.
  walk(4,16,9,20,5);
  walk(5,20,7,35,5);
  walk(3,30,10,36,5);
  walk(22,26,27,37,5);
  walk(13,31,22,33,5);
  walk(13,34,16,46,5);
  walk(11,41,19,47,5);
  walk(18,43,24,45,5);
  for(int z:{16,26,32}){
    b.box(5,1,z,5,3,z,Rib);
    b.box(7,1,z,7,3,z,Rib);
  }
  for(int x:{13,16,22}){
    b.box(x,1,33,x,3,33,Copper);
    b.box(x,1,31,x,3,31,Rib);
  }
  for(int z:{28,34})for(int x:{22,27}){
    b.box(x,1,z,x,8,z,Copper);
    b.box(x,9,z,27,9,z,Rib);
  }
  for(int x:{11,18}){
    b.box(x,1,47,x+1,13,48,Rib);
    b.box(x,1,41,x,8,41,Brass);
  }
  b.box(11,13,47,19,14,48,Moss);
  b.box(13,1,47,17,12,48,Dark);
  b.box(13,9,47,17,12,47,b.active?Glass:Copper);
  b.box(14,5,47,16,8,47,b.active?Power:Dormant);
  b.box(11,9,41,18,9,41,Moss);
  // Old sluices at the edge of the flooded basin.
  for(int z:{9,15,21,27,33,39}){
    b.box(1,1,z,2,7,z+1,Rib);
    b.box(1,7,z,2,7,z+6,Moss);
    b.box(29,1,z+1,30,6,z+2,Dark);
    b.box(29,6,z+1,30,6,z+7,Moss);
  }
  b.box(4,5,35,8,7,35,Rib);
  b.box(6,5,35,6,9,35,b.active?Power:Dormant);
  if(b.active)walk(11,31,12,33,5);
  b.at(Switch,6,5,34);
  b.at(Lift,6,1,18);
  if(b.active){b.at(Lift,25,1,29);b.at(Lift,13,1,45);}
  b.at(Exit,15,5,46);
}

namespace brackish {
inline Vec add(Vec a,float x,float y,float z){return {a.x+x,a.y+y,a.z+z};}
// Two flat faces of the same winding, tapering prop root. The ridge
// separates the wet light-facing bark from its blue shadow.
inline void limb(Trim& d,Vec p,Vec q,float a,float b,float dx,float dz){
  Vec u=add(p,dz*a,.13f*a,-dx*a),v=add(q,dz*b,.13f*b,-dx*b);
  d.quad(add(p,-a*dx,-a*.45f,-a*dz),u,v,add(q,-b*dx,-b*.45f,-b*dz),0x30262b);
  d.quad(u,add(p,a*dx,a*.55f,a*dz),add(q,b*dx,b*.55f,b*dz),v,0x674133);
}
inline void fan(Trim& d,Vec p,float r,float side){
  if(!d.visible(add(p,0,r*.46f,0),r*1.74f,28,0))return;
  if(d.sprig){
    d.sprig(d.context,add(p,side*r*.14f,r*1.21f,-.14f*r),p,1.72f*r,
      unsigned((r>1.8f?9:0)|(side>0?4:0)));
    return;
  }
  constexpr unsigned greens[]={0x206755,0x157969,0x28753c,0x569743,0x93a94d,0x518238,0x166449};
  const int step=d.near(p,16)?1:2;
  for(int i=0;i<7;i+=step){
    float u=(i-3)*.36f;
    Vec mid=add(p,r*u*.76f,r*(.92f-u*u*.41f),r*side*(i%2?.19f:.46f));
    Vec end=add(p,r*u,r*(1.19f-u*u*.80f),r*side*(i%2?.36f:.84f));
    d.quad(p,add(mid,-r*.14f,r*u*.14f,0),end,add(mid,r*.135f,-r*u*.13f,0),greens[i]);
    if(d.near(p,9)&&i%2==1)
      d.tri(add(p,0,0,-.01f),add(mid,-.06f*r,0,-.014f),add(end,0,0,-.01f),0x98bb37);
  }
}
inline void tree(Trim& d,float x,float z,float side,float h){
  if(!d.visible({x,h*.5f,z},h*.8f+3,25,0))return;
  Vec ankle{x,2,z},fork{x+side*1.52f,h*.55f,z+.41f},top{x-side*.83f,h,z+1.74f};
  limb(d,ankle,fork,1.43f,.89f,.82f,-.6f);
  limb(d,fork,top,.89f,.33f,.82f,-.6f);
  for(float j:{-1.f,1.f}){
    Vec Y=add(fork,-side*3.4f,2,2*j);
    limb(d,fork,Y,.61f,.19f,.4f,j);
    fan(d,Y,2.93f,-j);
    for(float k:{-1.f,1.f}){
      Vec knee=add(ankle,2.03f*k,.41f,j*1.33f);
      Vec toe=add(ankle,2.73f*k,-1.63f,j*2.8f);
      limb(d,ankle,knee,.72f,.31f,.24f,1);
      limb(d,knee,toe,.31f,.15f,.24f,1);
      if(k==j)fan(d,add(knee,0,-.4f,0),1.12f,j);
    }
  }
  fan(d,top,4.5f,-1);
  // One long branch redirects growth across the path towards the sun.
  Vec elbow=add(fork,2.54f*side,1.13f,0),tip=add(elbow,3.81f*side,.62f,-1.83f);
  limb(d,fork,elbow,.82f,.55f,.2f,-1);
  limb(d,elbow,tip,.55f,.18f,.2f,-1);
  fan(d,tip,2.44f,-1);
  for(int i=0;i<6;i++){
    float t=i*.16f;
    Vec stem=add(elbow,t*side*3.81f,t*.62f,-t*1.83f);
    float len=1.35f+.53f*((i*7+3)%5);
    Vec low=add(stem,.27f,-len,.17f);
    if(d.sprig){d.sprig(d.context,stem,low,.84f,8u|(i%2?4:0));continue;}
    d.tri(stem,add(stem,.15f,0,0),low,i%3==0?0x63852e:0x3f692f);
    if(i%2==0&&d.near(low,12))d.tri(low,add(low,.25f,.41f,.1f),add(low,0,.18f,0),0x8fc954);
  }
}
inline void lantern(Trim& d,float x,float y,float z,bool live){
  if(!d.visible({x,y+1,z},1.4f,27,0))return;
  Vec p{x,y,z},q{x,y+1.28f,z};
  limb(d,p,q,.083f,.075f,1,0);
  const unsigned c=live?0xffae37:0x76877a;
  Vec a=add(q,0,-.37f,0);
  d.quad(add(a,-.13f,0,0),add(q,-.12f,0,0),add(q,.12f,0,0),add(a,.13f,0,0),c);
  d.quad(add(a,0,0,-.13f),add(q,0,0,-.12f),add(q,0,0,.12f),add(a,0,0,.13f),c);
  if(live)d.line(a,q,Gold,14,3);
  d.tri(add(q,-.26f,0,0),add(q,0,.25f,0),add(q,.26f,0,0),0x643419);
}
// A clump of bioluminescent caps among emergent reeds.
inline void bed(Trim& d,float x,float y,float z,float scale,float side,int id){
  if(!d.visible({x,y+.9f,z},scale*2.7f,19,0))return;
  Vec p{x,y,z};
  fan(d,p,scale,side);
  for(int k=0;k<4;k++){
    Vec q=add(p,scale*(k*.26f-.52f),0,.14f*k);
    Vec top=add(q,.19f*side,(k%2?1.9f:1.36f)*scale,0);
    d.tri(q,add(q,.068f,0,.02f),top,0x99a937);
    d.tri(add(top,-.24f,-.11f,0),add(top,.27f,-.16f,0),top,0xa89c40);
  }
  const unsigned c=id%3?0x42e8dc:0xe081fa;
  for(int i=0;i<3;i++){
    Vec toe=add(p,(i-1)*scale*.37f,0,-scale*.52f);
    float r=scale*(i==1?.34f:.21f);
    Vec cap=add(toe,.34f*r,2.1f*r,0);
    d.tri(add(toe,-.059f,0,0),add(toe,.055f,0,0),cap,0x90a888);
    d.quad(add(cap,-r,-.13f,0),add(cap,-.42f*r,r*.42f,-.11f),add(cap,r*.5f,r*.32f,.15f),add(cap,r,-.13f,0),c);
    d.line(add(cap,-r,-.11f,0),add(cap,r,-.11f,0),id%3?Aqua:Violet,9,1);
  }
}
inline void tide(Trim& d,int fx){
  // The nearest glints are moving reflections of the amber pier lights.
  for(int j=0;j<7;j++)for(int i=0;i<4;i++){
    float x=i*8.f,z=j*8.f;
    if(!d.visible({x+4,.64f,z+4},5.8f,64,0))continue;
    d.quad({x,.64f,z},{x+8,.64f,z},{x+8,.64f,z+8},{x,.64f,z+8},0x082c37);
    if(!d.near({x+4,.64f,z+4},22))continue;
    for(int n=0;n<9;n++){
      int k=i*36+j*71+n*17;
      float X=x+.44f+(k%22)*.30f,Z=z+.63f+((k*3)%31)*.22f;
      float shift=fx?float((d.w.tick/7+k)%16)*.017f:0;
      Vec a{X+shift,.666f,Z};
      d.tri(a,add(a,.86f,0,.09f),add(a,.52f,0,-.04f),k%3?0x156060:0x3e8f94);
    }
  }
}
}

inline void mangroveDetail(Trim& d,int fx){
  using namespace brackish;
  brackish::tide(d,fx);
  // An irregular forest edge, then a tunnel through pendant aerial roots.
  constexpr Vec groves[]={
    {9,10,8},{20.6f,12,13.8f},{6,13,11},{27,9,10},{9,15,23},{19,11,22},
    {3,16,25},{17,16,29},{29,14,23},{5,16,40},{21,16,38},{9,17,50},{23,15,49}
  };
  for(auto g:groves)tree(d,g.x,g.z,g.x<16?1.f:-1.f,g.y);
  for(int z:{7,13,21}){
    float x=z<18?15.5f:z<24?13.5f:25.5f;
    for(float side:{-1.f,1.f}){
      Vec p{x+2.91f*side,.56f,float(z)};
      if(!d.visible(add(p,0,2.6f,0),5.2f,19,0))continue;
      Vec knee=add(p,.14f*side,2.75f,side*.62f);
      Vec neck=add(p,-1.02f*side,4.1f,side*.31f);
      Vec crown{x,5.37f,z+.06f};
      limb(d,p,knee,.41f,.31f,1,.18f);
      limb(d,knee,neck,.31f,.29f,1,.18f);
      limb(d,neck,crown,.29f,.17f,1,.18f);
      fan(d,add(knee,0,-.21f,0),.9f,side);
    }
  }
  // Distant black silhouettes fill the rim of the basin.
  for(int j=0;j<64;j++){
    int side=j/16,k=j%16;
    float x=side==0?-4.f:side==1?36.f:(k*4.f-8);
    float z=side==2?59.f:side==3?-4.f:k*4.f;
    float h=10.f+((j*5)%7);
    if(!d.visible({x,h*.5f,z},9,65,0))continue;
    Vec p{x,.44f,z},q=add(p,j%2?-1.6f:1.95f,h,-1);
    d.tri(add(p,-1.2f,0,-.7f),add(p,1.2f,0,.7f),q,0x0c2023);
    d.tri(add(q,-5,-3,-4),add(q,5,-4,4),add(q,-1,2,-2),0x103338);
  }
  int id=0;
  for(float s:{-1.f,1.f}){
    for(int z:{5,8,12,15,21,23,28,31,35,39}){
      float x=z<18?15.5f:z<24?13.5f:25.5f;
      bed(d,x+s*(z<18?2.35f:2.6f),.65f,z+.3f,1.14f+(.13f*(z%3)),s,id++);
    }
    for(int z:{20,23,27,30}){
      bed(d,6.5f+2.38f*s,4.73f,z+.54f,.89f,s,id++);
    }
  }
  for(int z:{6,11,16})lantern(d,14.12f,1,z+.13f,true);
  for(int x:{5,9,12,19,23})lantern(d,x+.14f,1,19.88f,x<16||d.active);
  for(int z:{20,24,28,32})lantern(d,7.84f,5,z+.24f,true);
  for(int x:{9,13,17,20})lantern(d,x+.53f,5,31.18f,d.active);
  for(int x:{13,17})for(int z:{40,45})bed(d,x+.57f,5,z+.14f,.9f,1,id++);
  for(int z:{15,22,27,31,37,42})for(float x:{2.4f,29.6f})fan(d,{x,.62f,float(z)},3.f,1);
  // Split bamboo across the approach and the high bridge.
  auto boards=[&](float x,float y,float z,int n,float width,bool cross){
    if(!d.visible({x,y,z},float(n)/2+width,20,0))return;
    for(int i=0;i<n;i++){
      float t=.43f*i+.02f;
      float s=width-.04f*(i%3);
      Vec p=cross?Vec{x+t,y,z}:Vec{x,y,z+t};
      unsigned c=i%3==0?0x603c31:i%3==1?0x835338:0x764730;
      if(cross)d.quad(p,add(p,.4f,0,0),add(p,.4f,0,s),add(p,0,0,s),c);
      else d.quad(p,add(p,s,0,0),add(p,s,0,.39f),add(p,0,0,.39f),c);
    }
  };
  boards(14,1.018f,3,32,3,false);
  boards(5,5.018f,20,23,3,false);
  boards(5,1.016f,17,22,3,true);
  if(d.active)boards(9,5.018f,31,29,3,true);
  // At the two junctions follow brass chevrons towards the dry side.
  auto turn=[&](Vec p,float side){
    for(int i=0;i<3;i++){
      Vec q=add(p,side*.55f*i,0,0);
      for(float k:{-.28f,.28f})d.line(q,add(q,-.27f*side,0,k),d.active?Aqua:Gold,10,2);
    }
  };
  if(!d.active)turn({15.41f,1.03f,18.5f},-1);
  else turn({6.21f,5.03f,32.5f},1);
  // Hanging glass in the lighthouse clock. The split circle glows when
  // the beacon is live. The old hoist sits below.
  for(int i=0;i<16;i++){
    auto ring=[&](int j,float r){
      float t=j*.39269908f;
      return Vec{15.5f+r*std::cos(t),10+r*std::sin(t),46.92f};
    };
    d.quad(ring(i,2.3f),ring(i+1,2.3f),ring(i+1,1.91f),ring(i,1.91f),0xae6438);
    d.line(ring(i,2.13f),ring(i+1,2.13f),d.active?Aqua:Amber,d.active?14:6,2);
    if(i%4==0)d.line(ring(i,1.91f),ring(i,.5f),Gold,8,2);
  }
}
}
