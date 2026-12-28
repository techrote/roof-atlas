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
    {25.5f,13,32.5f,-.50f,-.10f}       // northwest onto the roof gantry
  };
  auto& w=app.world;
  if(unsigned(route)>=3||w.city||w.climbing)return false;
  w.cityPower=route!=0;
  if(!w.cityTrip())return false;
  const auto& p=start[route];
  if(!w.stand(p.x,p.feet,p.z))return false;
  w.x=p.x;w.feet=p.feet;w.z=p.z;w.yaw=p.yaw;w.pitch=p.pitch;
  w.checkpoint();
  return true;
}

// Six real simulation steps per sample. Let Auto select the resolution
// from the same motion and turn timers as an ordinary walk.
inline void motionFrame(App& app,int route,int index){
  constexpr float turns[]={.30f,.70f,-.54f};
  if(unsigned(route)>=3||unsigned(index)>=24)return;
  Input input;
  input.drive=1;
  if(index>=12)input.turn=turns[route];
  app.advance(100000,input);
}
}
