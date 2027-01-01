#pragma once
#include "atlas.h"
#include "blackwater.h"
#include <cstring>

namespace atlas {
// The original motion probes retain their historical tier selection.
// Select a fixed sampling rate, live Auto, or a paced turn explicitly.
struct MotionOptions {
  int route=-1,mode=-1;
  Quality quality=Auto;
  uint8_t sampling=0,perfMask=App::PerfDefault,tuning=App::TuneDefault;
  uint16_t pipeline=App::PipelineDefault;
  bool adaptive=false,rates=false,proof=false,stride=false;
  bool parse(const char* cmd){
    *this={};
    if(std::strncmp(cmd,"motion ",7))return false;
    const char* p=cmd+7;
    auto number=[&](int& dst,int limit){
      if(*p<'0'||*p>'9')return false;
      dst=*p++-'0';
      if(*p>='0'&&*p<='9'){
        if(!dst)return false;
        dst=dst*10+*p++-'0';
        if(limit>99&&*p>='0'&&*p<='9')dst=dst*10+*p++-'0';
        if(limit>999&&*p>='0'&&*p<='9')dst=dst*10+*p++-'0';
        if(limit>9999&&*p>='0'&&*p<='9')dst=dst*10+*p++-'0';
      }
      return dst<=limit;
    };
    if(!number(route,33)||route==12||route==14||(route>15&&!(route&1)))return false;
    if(!*p)return true;
    if(*p++!=' '||!number(mode,15))return false;
    if(!*p)return true;
    if(*p++!=' ')return false;
    // Keep +mask as a historical 936d3df comparison. The t mask
    // selects a combination of newer paths with that baseline enabled.
    if(*p=='+'||((*p=='t'||*p=='p'||*p=='m'||*p=='k')&&p[1]>='0'&&p[1]<='9')){
      int value;
      proof=*p=='p'||*p=='k'; // separate pixel checks, never use for timing
      const bool flow=*p=='m'||*p=='k';
      const bool newer=*p++!='+';
      if(route<11||mode!=15||!number(value,flow?32767:newer?255:63)||*p++!=' ')return false;
      pipeline=flow?uint16_t(value):0;
      if(!flow){
        if(newer)tuning=uint8_t(value);
        else{perfMask=uint8_t(value);tuning=0;}
      }
    }
    if((route==11||(route>=17&&route<=23)||route>=29)&&mode==15&&!proof&&(!std::strcmp(p,"stride")||!std::strcmp(p,"stride1"))){
      stride=true;
      quality=p[6]?Native:Half;
      sampling=quality==Half?2:0;
      return true;
    }
    if(!std::strcmp(p,"native"))quality=Native;
    else if(!std::strcmp(p,"half"))quality=Half;
    else if(!std::strcmp(p,"third"))quality=Third;
    else if(!std::strcmp(p,"auto"))adaptive=true;
    else if(!std::strcmp(p,"rates")&&route==11)adaptive=rates=true;
    else if((route==11||route==13||route==15||route>=17)&&mode==15){
      constexpr const char* names[]={"half","edge","weave","stagger","temporal","contour","current","ripple"};
      for(int i=1;i<8;++i)if(!std::strcmp(p,names[i])){
        if(route>=17&&(i==3||i==4||i==7))return false;
        sampling=uint8_t(i);quality=Half;return true;
      }
      return false;
    }else return false;
    return true;
  }
};
// The turn-speed fixture pivots at the same point in the entrance.
// Six frames each at a gentle rate, a rapid rate, gentle again, then rest.
inline void turnSample(App& app,int frame){
  Input turn;
  turn.turn=frame<6?-.25f:frame<12?-.95f:frame<18?-.25f:0.f;
  app.advance(100000,turn);
}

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
    {15.5f,5,4.7f,0,.12f},            // beyond the hatch, turn towards the west lift
    {15.5f,5,6.5f,-.77f,.16f},         // canopy pan from beneath the figs
    {15.5f,5,6.5f,2.37159265f,.16f}    // same pan, facing the freight hatch
  };
  auto& w=app.world;
  if(route>=14&&route<=16&&!w.city&&w.visitField(route-7)){
    w.messageTicks=0;return true;
  }
  if(route>=8&&route<=10&&!w.city&&w.blackwater()){
    grotto::start(w,route==8?2.5f:route==9?177.f:361.f);
    w.messageTicks=0;
    return true;
  }
  if(route>=11&&route<=13&&!w.city&&w.lastWatch()){
    if(route==11)w.z=9.5f;
    if(route==12){
      w.driveOnline=true;w.wing=6;w.rebuild();
      w.x=13.5f;w.feet=13;w.z=30.5f;w.yaw=2.65f;w.pitch=-.2f;
    }
    if(route==13){w.x=16;w.z=29.5f;w.pitch=.18f;}
    w.messageTicks=0;
    if(!w.stand(w.x,w.feet,w.z))return false;
    w.checkpoint();return true;
  }
  if(unsigned(route)>=8||w.city||w.climbing)return false;
  w.cityPower=route!=0;
  if(!w.cityTrip())return false;
  if(route>=5&&!w.berth(1))return false;
  if(route==6||route==7){w.systems=1;w.rebuild();w.messageTicks=0;}
  const auto& p=start[route];
  if(!w.stand(p.x,p.feet,p.z))return false;
  w.x=p.x;w.feet=p.feet;w.z=p.z;w.yaw=p.yaw;w.pitch=p.pitch;
  w.checkpoint();
  return true;
}

// A continuous out-and-back through Grow Ladder or cryo, with three samples to
// decelerate at each end. No camera resets, idle holds or mesh rebuilds.
inline void strideFrame(App& app,int frame){
  if(app.world.wing==4){grotto::follow(app);return;}
  const int i=frame%48;
  Input input;
  if(i<12)input.drive=1;
  else if(i>=15&&i<33)input.turn=i<24?-.55f:.55f;
  else if(i>=33&&i<45)input.drive=-1;
  app.advance(100000,input);
}

// Six simulation ticks per sample on the three original walks and the
// hatch approach. Auto uses the ordinary motion and turn timers.
inline void motionFrame(App& app,int route,int index){
  if(app.world.wing==4){grotto::follow(app);return;}
  constexpr float turns[]={.30f,.70f,-.54f};
  if(unsigned(index)>=24)return;
  Input input;
  if(route>=14&&route<=16){
    if(index<12)input.drive=1;
    else input.turn=-.55f;
    app.advance(100000,input);return;
  }
  if(route>=11&&route<=13){
    if(route==12)input.turn=.28f; // turn across the whole bow from the high array
    else{
      input.drive=1;
      if(route==11&&index>=12)input.turn=-.52f;
    }
    app.advance(100000,input);
    return;
  }
  if(unsigned(route)>=8)return;
  if(route==6||route==7){
    input.turn=.31f;input.look=index<12?.26f:-.18f;
    app.advance(100000,input);
    return;
  }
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
