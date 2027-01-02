#pragma once
#include "grow.h"
#include "annex.h"
#include "well.h"
#include "derelict_trim.h"
#include "eva_trim.h"
#include "monsoon.h"
#include "mangrove.h"
#include "heliograph.h"
#include "salvage.h"

namespace atlas {
// Boat builders mark circulation with brass corners, paired green chevrons
// for lifts and a single orange wheel on the machine that can be operated.
inline void fittings(Trim& d,int fx,bool deferMachines=false,bool stableGrowth=false,bool extendedGrowth=false,bool earlyWater=false){
  const World& w=d.w;
  const float beat=float((w.tick/5)%16)/16;
  for(int i=0;i<w.triggerCount;i++){
    const auto& t=w.triggers[i];
    if(!w.wing&&t.kind!=Hatch)continue;
    const float x=t.pos.x,y=t.pos.y,z=t.pos.z;
    if(t.kind==Hatch){
      if(w.wing>=5)continue;
      const bool closed=t.id==2&&!(w.systems&(w.wing%2?1:2));
      const Ink ink=closed?Red:Gold;
      for(float sign:{-1.f,1.f}){
        float X=x+sign*.94f;
        d.line({X,y,z},{X,y+2.28f,z},ink,9,2);
        d.line({X,y+2.28f,z},{x+sign*.52f,y+2.7f,z},ink,11,2);
        d.line({x+sign*.52f,y+2.7f,z},{x,y+2.7f,z},ink,11,2);
        d.line({x+sign*.65f,y+.03f,z-.55f},{x,y+.03f,z},ink,12,2);
      }
      for(int n=0;n<=(t.id==2?2:t.id);n++)
        d.line({x-.12f+.23f*n,y+2.24f,z},{x-.12f+.23f*n,y+2.5f,z},Ice,13,3);
    }else if(t.kind==Lift){
      for(float j:{0.f,4.f}){
        float Y=y+j;
        for(float r:{-.38f,.38f}){
          d.line({x+r,Y+.04f,z-.4f},{x+r,Y+.04f,z+.4f},Aqua,11,2);
          d.line({x-.4f,Y+.04f,z+r},{x+.4f,Y+.04f,z+r},Aqua,11,2);
          for(float k:{.48f,.84f}){
            d.line({x+r,Y+k,z},{x,Y+k+(j?-.29f:.29f),z},Aqua,14,2);
            d.line({x,Y+k,z+r},{x,Y+k+(j?-.29f:.29f),z},Aqua,14,2);
          }
        }
      }
    }else if(t.kind==Switch&&w.wing!=1){
      for(int j=0;j<12;j++){
        auto rim=[&](int k){return Vec{x+.49f*std::cos(k*.523599f),y+1.1f+.49f*std::sin(k*.523599f),z};};
        d.line(rim(j),rim(j+1),d.active?Aqua:Amber,14,3);
        if(!(j%3))d.line({x,y+1.1f,z},rim(j),Gold,10,2);
      }
    }
  }
  if(!w.wing)return;
  if(w.wing==1){
    // Follow the brass supply pipe to the root valve. The inlaid
    // chevrons disappear once the line is pressurised.
    if(!d.active&&w.feet<=5){
      auto arrow=[&](float x,float y,float z,float dx,float dz){
        if(!d.visible({x,y,z},.7f,13))return;
        for(float s:{-.31f,.31f}){
          d.line({x+s*dz-.2f*dx,y+.025f,z-s*dx-.2f*dz},
                 {x+.21f*dx,y+.025f,z+.21f*dz},Gold,12,2);
        }
      };
      // A pair of brass chevrons at eye level survives a level gaze.
      // Attach the tabs to the west root bed and the hollow crossbeam.
      auto tab=[&](float x,float y,float z,float dir){
        if(!d.visible({x,y,z},.87f,14))return;
        auto p=[&](float u,float v){return Vec{x+u*dir,y+v,z};};
        d.quad(p(-.61f,-.31f),p(.61f,-.31f),p(.61f,.31f),p(-.61f,.31f),0x202820);
        for(float k:{-.31f,.31f})d.line(p(-.61f,k),p(.61f,k),Amber,6,1);
        for(float u:{-.12f,.32f}){
          for(float k:{-.19f,.19f})d.line(p(u-.22f,k),p(u,0),Gold,12,3);
        }
      };
      if(w.feet>3){
        tab(10.03f,6.28f,9.94f,-1);
        for(float x:{9.53f,10.53f})d.line({x,6,9.97f},{x,6.64f,9.97f},Amber,6,2);
        for(int i=0;i<4;i++)arrow(15.5f,5,4.2f+i*1.48f,0,1);
        for(int i=0;i<5;i++)arrow(14.4f-i*1.65f,5,9.4f,-1,0);
      }else{
        tab(6.52f,3.23f,22.32f,1);
        for(float x:{6.02f,7.02f})d.line({x,3.52f,22.34f},{x,4,22.34f},Gold,5,1);
        for(int i=0;i<6;i++)arrow(6.5f,1,11.9f+i*1.6f,0,1);
        for(int i=0;i<6;i++)arrow(6.85f+i*1.55f,1,21.5f,1,0);
        arrow(15.5f,1,22.6f,0,1);
        arrow(15.5f,1,23.7f,0,1);
      }
    }
    growDetail(d,fx,beat,stableGrowth,extendedGrowth,deferMachines,earlyWater);
    if(!deferMachines)salvage::works(d);
  }else if(w.wing==2){
    annexDetail(d);
    if(fx&4)for(int i=0;i<14;i++){
      float x=10.1f+i*.86f;
      d.line({x,6.04f,33.92f},{x+.56f,6.04f,33.92f},d.active?Lime:Amber,
        i==int(beat*14)?15:6,2);
    }
  }else if(w.wing==7){
    monsoonDetail(d,fx,deferMachines);
  }else if(w.wing==8){
    mangroveDetail(d,fx);
  }else if(w.wing==9){
    heliographDetail(d,fx);
  }else if(w.wing==6){
    exteriorDetail(d);
  }else if(w.wing==5){
    derelictDetail(d,fx);
  }else{
    wellDetail(d);
    if(fx&8){
      for(float r:{-1.f,1.f}){
        d.line({16+r*.65f,14.96f,27.5f},{16+r*2.1f,13.6f,27.5f},Ice,5);
        d.line({16+r*14.9f,9.74f,22.4f},{16+r*14.9f,11.08f,24.65f},Ice,6);
      }
      if(d.active)d.line({1.05f,10.6f,25.5f},{30.95f,10.6f,25.5f},Red,8,1);
    }
  }
}
}
