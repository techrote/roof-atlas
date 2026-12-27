#pragma once
#include "atlas.h"
#include <new>

// Staged checkpoint for the host gallery and disposable browser and CYD visits.
// 1..8 lights that many districts in order. Stage 9 performs the real action.
namespace atlas {
inline bool previewOrrery(App& app,int stage){
  if(stage<1||stage>Areas+1)return false;
  auto& w=app.world;
  w.init(w.seed);
  for(int i=0;i<stage&&i<Areas;++i){
    w.visited|=uint8_t(1u<<i);
    w.restored[i]=i==1?7:1;
    w.discovered[i]=3;
  }
  w.rebuild();
  w.x=16.5f;w.feet=9;w.z=13.5f;w.yaw=0;w.pitch=.21f;
  if(!w.stand(w.x,w.feet,w.z)||w.nearby()!=Conduct)return false;
  w.checkpoint();
  Input recover;recover.recover=true;w.step(recover); // reveal only this landing
  if(stage==Areas+1){
    Input play;play.action=true;w.step(play);
    if(!w.finale)return false;
  }
  w.tick=app.artTime=w.messageTicks=0;
  app.stop();app.paused=app.map=app.menu=app.journal=false;
  return true;
}

// The CYD owns one long-lived player. A visit temporarily borrows its display,
// never its checkpoint journal. Refuse nesting and any unfinished real save.
struct RoofVisit {
  App* player=nullptr;
  int stage=0;
  bool start(App*& active,int requested,bool pending){
    if(player||pending||active->world.climbing||requested<1||requested>Areas+1)return false;
    App* guest=new(std::nothrow) App;
    if(!guest)return false;
    guest->init(active->style,active->world.seed);
    guest->landscape=active->landscape;
    guest->quality=active->quality;
    guest->pack=active->pack;
    if(!previewOrrery(*guest,requested)){delete guest;return false;}
    guest->world.geometry=active->world.geometry+1;
    player=active;
    active=guest;
    stage=requested;
    return true;
  }
  bool end(App*& active){
    if(!player)return false;
    player->world.geometry=active->world.geometry+1;
    delete active;
    active=player;player=nullptr;stage=0;
    return true;
  }
};
}
