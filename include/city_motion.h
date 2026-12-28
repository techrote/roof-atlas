#pragma once
#include "atlas.h"

namespace atlas {
// Start each route with a freshly initialized test App. The caller owns
// its display profile, material selection and renderer settings.
inline bool motionStart(App& app,int route){
  struct Start {float x,feet,z,yaw,pitch;};
  constexpr Start start[]={
    {15.5f,5,16.5f,0,.13f},            // north through the freight arch
    {11.5f,9,22.5f,1.57079633f,-.10f}, // east across the viaduct
    {25.5f,13,32.5f,-.50f,-.10f},      // northwest onto the roof gantry
    {6.5f,5,13.5f,1.57079633f,-.25f},  // descend into the pump galleries
    {15.5f,5,50.2f,0,.13f},           // north ticket hall to the orchard
    {15.5f,5,4.7f,0,.12f}             // beyond the hatch, turn towards the west lift
  };
  auto& w=app.world;
  if(unsigned(route)>=6||w.city||w.climbing)return false;
  w.cityPower=route!=0;
  if(!w.cityTrip())return false;
  if(route==5&&!w.berth(1))return false;
  const auto& p=start[route];
  if(!w.stand(p.x,p.feet,p.z))return false;
  w.x=p.x;w.feet=p.feet;w.z=p.z;w.yaw=p.yaw;w.pitch=p.pitch;
  w.checkpoint();
  return true;
}

// Six simulation ticks per sample on the three original walks and the
// hatch approach. Auto uses the ordinary motion and turn timers.
inline void motionFrame(App& app,int route,int index){
  constexpr float turns[]={.30f,.70f,-.54f};
  if(unsigned(route)>=6||unsigned(index)>=24)return;
  Input input;
  if(route==3){
    // Starting a lift consumes one action tick. Allow 151 movement ticks
    // so frame 24 includes arrival and the automatic camera reorientation.
    input.action=index==0;
    app.advance(index%12==0?166667:100000,input);
    return;
  }
  input.drive=1;
  if(route==4)input.action=index==12; // first frame of part two rebuilds the mesh
  else if(index>=12)input.turn=route==5?-.55f:turns[route];
  app.advance(100000,input);
}
}
