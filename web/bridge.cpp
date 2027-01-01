// No duplicate simulation in JavaScript. Browser input enters the same App as touch.
#include "atlas.h"
#include "blackwater.h"
#include "preview.h"
#include "textures.h"
#include <algorithm>
#include <emscripten.h>
#include <cstring>

namespace {
atlas::App app,expedition;
bool visiting=false;
bool guiding=false;
unsigned guideUs=0;
void stopGuide(){
  if(guiding)app.stop();
  guideUs=0;
  guiding=false;
}
bool canGuide(){
  return !visiting&&app.world.wing==4&&app.world.z<=atlas::grotto::Length-3&&
         !app.paused&&!app.menu&&!app.map&&!app.journal;
}
uint16_t image[76800];
uint8_t progress[atlas::SaveSize];
void strip(void*,int y,int rows,const uint16_t* data){
  int w=app.width();std::memcpy(image+y*w,data,rows*w*sizeof(uint16_t));
}
}
extern "C" {
EMSCRIPTEN_KEEPALIVE void start(unsigned seed){stopGuide();visiting=false;app.init(atlas::Hybrid,seed);app.quality=atlas::Native;app.pack=1;}
EMSCRIPTEN_KEEPALIVE const char* reachName(int i){return atlas::grotto::reach(60.f*i);}
EMSCRIPTEN_KEEPALIVE float surveyX(int i){return atlas::grotto::ring(i).x;}
EMSCRIPTEN_KEEPALIVE const char* packName(int i){
  return unsigned(i)<atlas::skin::PackCount?atlas::skin::packs[i].name:"";
}
// Show the compiled mip texels under uniform lighting, away from the game
// framebuffer. Only the browser inspector needs this temporary 32 x 32 tile.
EMSCRIPTEN_KEEPALIVE const char* patternName(int slot){
  const int p=atlas::skin::resolve(app);
  if(p<0||unsigned(slot)>atlas::Moss)return "";
  return atlas::skin::patternNames[atlas::skin::packs[p].materials[slot].tile];
}
EMSCRIPTEN_KEEPALIVE uint8_t* swatch(int slot,int level){
  using namespace atlas::skin;
  static uint8_t imageTile[32*32*4];
  const int p=resolve(app);
  if(p<0||unsigned(slot)>atlas::Moss||unsigned(level)>3)return nullptr;
  const auto& m=packs[p].materials[slot];
  const int size=32>>level, stride=level+m.repeat;
  for(int y=0,i=0;y<size;y++)for(int x=0;x<size;x++){
    int shade=texel(tiles[m.tile],x<<stride,(size-y-1)<<stride,level,m.repeat)-8;
    const int brightness=96+shade*m.contrast;
    for(int c:{m.r,m.g,m.b})imageTile[i++]=uint8_t(std::min(255,(c*brightness+64)/128));
    imageTile[i++]=255;
  }
  return imageTile;
}
EMSCRIPTEN_KEEPALIVE const char* hatchName(){return app.world.destination();}
EMSCRIPTEN_KEEPALIVE const char* clue(){return app.hint(app.world.area);}
EMSCRIPTEN_KEEPALIVE void visit(int stage){
  stopGuide();
  app.stop();
  if(stage>0){
    if(!visiting)expedition=app;
    visiting=true;
    if(atlas::previewOrrery(app,stage))return;
  }
  if(visiting){
    const auto mesh=app.world.geometry;
    app=expedition;
    app.world.geometry=mesh+1;
    visiting=false;
  }
}
EMSCRIPTEN_KEEPALIVE void pointer(int down,int x,int y){
  stopGuide();
  // A long hold on Map in a disposable Orrery visit stays a map request.
  if(visiting&&app.menu&&!down)app.contactMs=0;
  app.pointer(down,x,y);
}
EMSCRIPTEN_KEEPALIVE void command(int code,int arg){
  const bool wasGuiding=guiding;
  // Compare style, quality and light levels during the same walk.
  if(!guiding||(code!=1&&code!=6&&code!=7&&code!=15)){
    stopGuide();
    app.stop();
  }
  switch(code){
    case 0:app.world.jump(arg);app.menu=app.map=app.journal=false;app.paused=false;break;
    case 1:if(unsigned(arg)<3)app.style=atlas::Style(arg);break;
    case 2:app.rotate();break;
    case 3:app.menu=app.journal=false;app.map=!app.map;break;
    case 4:app.menu=!app.menu;app.map=app.journal=false;break;
    case 5:app.paused=!app.paused;break;
    case 6:app.animation=!app.animation;break;
    case 7:if(unsigned(arg)<4)app.quality=atlas::Quality(arg);break;
    case 8:app.world.pitch=0;break;
    case 9:{atlas::Input k;k.recover=true;app.world.step(k);app.menu=app.map=app.journal=false;break;}
    case 10:if(!app.menu&&!app.map&&!app.journal&&!app.paused){atlas::Input k;k.action=true;app.world.step(k);}break;
    case 11:if(app.journal)app.journal=false;else app.read(app.world.area);break;
    case 12:if(unsigned(arg)<atlas::skin::PackCount+2)app.pack=uint8_t(arg);break;
    case 14:if(!visiting&&!app.world.city&&app.world.cityTrip()){
      app.world.berth(1);app.menu=app.map=app.journal=app.paused=false;
    }break;
    case 15:if(unsigned(arg)<3)app.fx=arg;break;
    case 16:if(unsigned(arg)<64)app.fxMask=arg;break;
    case 17:if(!app.world.city&&!visiting&&unsigned(arg)<8)app.world.systems=arg;break;
    case 18:if(!visiting&&app.world.blackwater())app.menu=app.map=app.journal=app.paused=false;break;
    case 21:if(!visiting&&app.world.visitField(arg))app.menu=app.map=app.journal=app.paused=false;break;
    case 20:if(!visiting&&app.world.lastWatch())app.menu=app.map=app.journal=app.paused=false;break;
    case 19:guiding=!wasGuiding&&canGuide();break;
    case 13:if(!visiting&&app.world.cityTrip())app.menu=app.map=app.journal=app.paused=false;break;
  }
}
EMSCRIPTEN_KEEPALIVE int state(int code){
  switch(code){
    case 0:return app.world.area;case 1:return app.style;case 2:return app.width();
    case 3:return app.map;case 4:return app.menu;case 5:return app.paused;
    case 6:return app.animation;case 7:return app.quality;case 8:return app.world.revision;
    case 9:return app.world.tick;case 10:return app.world.visited;case 11:return app.world.nearby();
    case 12:return app.stats.divisor;case 13:return app.stats.overflow;case 14:return int(app.world.seed);
    case 15:return app.world.climbing;case 16:return int(app.world.yaw*1000);
    case 17:return app.journal;
    case 18:return app.world.harmonies();case 19:return app.world.finale;
    case 28:return visiting;
    case 29:return app.world.feet>=7?2:app.world.feet>=3?1:0;
    case 30:return app.page;
    case 31:return app.pack;
    case 32:return atlas::skin::resolve(app);
    case 33:return atlas::skin::PackCount;
    case 34:return app.world.city;
    case 35:return app.world.cityPower;
    case 36:return app.world.cityNotes;
    case 37:return app.world.feet>11?3:app.world.feet>7?2:app.world.feet>3?1:0;
    case 38:return app.world.lockedLift();
    case 39:return int(app.stats.faces);
    case 41:return app.world.wing;
    case 42:return app.world.systems;
    case 43:return app.fx;
    case 44:return app.fxMask;
    case 45:return app.world.hatch();
    case 46:return guiding;
    case 47:return int(app.world.z*10);
    case 48:return int(app.world.x*10);
    case 49:return canGuide();
    case 50:return app.world.wing>=5&&app.world.driveOnline;
    case 40:return int(app.stats.segments);
    default:if(code>=20&&code<28)return app.world.discovered[code-20]|(app.world.restored[code-20]<<2);
  }
  return -1;
}
EMSCRIPTEN_KEEPALIVE uint8_t* save(){(visiting?expedition:app).world.save(progress);return progress;}
EMSCRIPTEN_KEEPALIVE int restore(){return app.world.load(progress);}
EMSCRIPTEN_KEEPALIVE uint16_t* frame(unsigned us,int drive,int turn,int side,int look){
  atlas::Input k;k.drive=float(drive);k.turn=float(turn);k.strafe=float(side);k.look=float(look);
  if(drive||turn||side||look||!canGuide())stopGuide();
  if(guiding){
    // Match the handheld survey, independently of the browser refresh rate.
    guideUs+=us;
    while(guideUs>=100000){
      guideUs-=100000;
      atlas::grotto::follow(app);
      if(!canGuide())stopGuide();
    }
  }else app.advance(us,k);
  app.render(strip,nullptr);return image;
}
}
