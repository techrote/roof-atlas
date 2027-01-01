#include "atlas.h"
#include "field.h"
#include "textures.h"
#include "blackwater.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdio>

namespace atlas {
namespace {
float clamp(float x) {return std::min(1.f,std::max(-1.f,x));}
float axis(int d,int scale){return (d<0?-1.f:1.f)*clamp(float(std::max(0,std::abs(d)-5))/scale);}
unsigned age(unsigned time,unsigned dt){return std::min(60000u,time+dt);}
const char* styles[]={"STONE","NEON","HYBRID"};
const char* levels[]={"AUTO","THIRD","HALF","NATIVE"};
constexpr uint16_t white=0xf7ff,cyan=0x6fb9,gold=0xfdae,muted=0x7c52,dark=0x08e5;
const char* action(Use u,const World& w) {
  if(w.climbing)return "REVERSE";
  if(w.city){
    if(u==Hatch)return w.destination();
    if(w.wing>=FieldBase&&u==Switch)return field(w.wing).verb;
    if(w.wing==5&&u==Switch)return "WAKE DRIVE";
    if(w.wing==6&&u==Lift)return w.feet>11?"TO SPAR":"TO ARRAY";
    if(w.wing==5&&u==Lift)return w.z>42?(w.feet>7?"TO AIRLOCK":"TO BRIDGE"):(w.feet>3?"TO SUMP":"TO CATWALK");
    if(w.wing&&u==Switch)return w.wing==1?"PRIME IRRIGATION":w.wing==2?"EQUALISE":"IGNITE TEST";
    if(u==Exit)return "RETURN TO ATLAS";
    if(u==Switch)return "START FLOOD PUMPS";
    if(u==Lift&&w.wing==1&&w.x<8&&w.z<13)return w.feet>3?"DOWN TO ROOTS":"UP TO GARDENS";
    if(u==Lift)return w.lockedLift()?"PUMPS OFFLINE":"FREIGHT LIFT";
  }
  switch(u){case Ladder:return "CLIMB";case Switch:return "POWER";case Exit:return "TRAVEL";
  case Lift:return w.feet>7?"DESCEND":"ASCEND";
  case Conduct:return w.harmonies()==Areas?"CONDUCT":"CHECK ORRERY";
  case Archive:return "READ";case Blocked:return "LOCKED";default:return "";}
}
#if defined(ATLAS_SECTOR)
constexpr int VisitCount=FieldCount+1;
#else
constexpr int VisitCount=FieldCount;
#endif
int rowHeight(int h){return (h-34)/6;}
int item(int x,int y,int w,int h){
  if(y<30||y>=30+6*rowHeight(h)||x<0||x>=w)return -1;
  return (y-30)/rowHeight(h)*2+(x>=w/2);
}
int bookSlot(int x,int y,int w,int h,int page){
  if(y>=h-44)return page<0?Areas:Areas+x*3/w;
  if(y<32||page>=0)return -1;
  return ((y-32)*4/(h-76))*2+(x>=w/2);
}
int countBits(int n){return (n&1)+((n>>1)&1)+((n>>2)&1);}
// The Undercroft retains the archive IDs from the original 006 map.
int archiveId(int district,int floor){return district==1?floor:1-floor;}
constexpr const char* notes[Areas][2]={
  {"A brass key cut into a bridge.","The organ has a silent ninth stop."},
  {"Pump marks above the waterline.","Someone kept a garden in the loft."},
  {"The tower windows keep time.","The last train left on foot."},
  {"Eight moorings. One empty berth.","The canal once carried starlight."},
  {"The ribbon has only one shore.","A map drawn on both sides."},
  {"A bobbin wound with copper wire.","The missing thread points home."},
  {"Harp strings strung between trees.","Even the roots know the tune."},
  {"One petal for each district.","The conductor stood on the roof."}
};
constexpr uint8_t font[][5]={
 {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
 {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
 {65,65,127,65,65},{32,64,64,64,63},{127,8,20,34,65},{127,64,64,64,64},
 {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
 {62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
 {63,64,64,64,63},{15,48,64,48,15},{127,32,24,32,127},{99,20,8,20,99},
 {3,4,120,4,3},{97,81,73,69,67},{62,81,73,69,62},{0,66,127,64,0},
 {98,81,73,73,70},{34,65,73,73,54},{24,20,18,127,16},{39,69,69,69,57},
 {60,74,73,73,48},{1,113,9,5,3},{54,73,73,73,54},{6,73,73,41,30},
 {8,8,8,8,8},{64,32,8,4,2},{0,0,96,0,0},{0,0,36,0,0},{0,0,0,0,0}
};
struct Strip {
  int y,h,w;uint16_t* p;
  void rect(int x,int top,int width,int height,uint16_t color){
    int l=std::max(0,x),r=std::min(w,x+width);
    if(l>=r)return;
    for(int k=std::max(y,top);k<std::min(y+h,top+height);++k)
      std::fill_n(p+(k-y)*w+l,r-l,color);
  }
  void text(int x,int top,const char* s,int scale,uint16_t color){
    if(top>=y+h||top+7*scale<=y)return;
    for(;*s&&x<w;s++,x+=6*scale){
      int c=*s;
      if(c>='a'&&c<='z')c-=32;
      int n=c>='A'&&c<='Z'?c-'A':c>='0'&&c<='9'?26+c-'0':
        c=='-'?36:c=='/'?37:c=='.'?38:c==':'?39:40;
      for(int i=0;i<5;i++)for(int j=0;j<7;j++)
        if(font[n][i]&(1<<j))rect(x+i*scale,top+j*scale,scale,scale,color);
    }
  }
  void center(int cx,int top,const char* s,int scale,uint16_t color){
    text(cx-int(std::strlen(s))*3*scale,top,s,scale,color);
  }
};
}
void App::init(Style mode,uint32_t seed){
  world.init(seed);style=mode;quality=Auto;pack=0;
  landscape=animation=true;menu=map=journal=paused=false;page=-1;sensitivity=1;
  phase=artTime=0;idle=turnIdle=500;stats={};stop();
#if defined(ATLAS_HANDHELD)
  motionRemainder=0;sampling=samplePhase=0;
#endif
}
void App::stop(){
  held=drag=lookPad=brake=false;finger={};contactMs=0;world.speed=0;
}
void App::rotate(){stop();landscape=!landscape;}
void App::read(int district){
  stop();menu=map=false;journal=true;
  page=unsigned(district)<Areas?district:-1;
}
const char* App::hint(int d)const{
  if(unsigned(d)>=Areas)return "";
  const auto& w=world;
  if(w.city){
    if(w.wing>=FieldBase)return w.shipActive()?field(w.wing).after:field(w.wing).before;
    if(w.wing==6)return w.feet>11?"Look aft across the broken ship.":"Lift on north spar / lock SE.";
    if(w.wing==5){
      if(w.feet<3)return w.driveOnline?"Ride back up to the catwalk.":"Wake the drive below the ring.";
      if(w.feet>7)return "EVA lock east / disembark north.";
      if(w.z>42)return "Take a lift to the bridge.";
      if(w.driveOnline)return "Pass either side of the drive.";
      return w.z<24?"Take a side duct past the berths.":"Ride a cyan lift down to the sump.";
    }
    if(w.wing==4)return "Follow the lamps to Last Light.";
    if(w.wing==1){
      if(w.shipActive())return "Orchard open / north on deck 4.";
      if(w.feet>7)return "Valve on deck 1. Descend west.";
      if(w.feet>3)return "Follow gold to the west lift.";
      return "Follow gold along the grate.";
    }
    if(w.wing==2)return w.shipActive()?"Service lock open below the glass.":"Valve below right of the window.";
    if(w.wing==3)return w.shipActive()?"Cross the new inspection bridge.":"Start the test in fabrication.";
    if(w.feet>11)return "Cross the roof gantry to the west.";
    if(w.feet>7)return w.cityPower?"East lift to the roof.":"Pumps below. Take the west lift.";
    if(w.feet>3)return w.cityPower?"West lift under the viaduct.":"West lift at the first crossing.";
    if(!w.cityPower)return "Pump switch north of the red pipes.";
    return "Lifts in the SW and NE corners.";
  }
  if(w.attuned(d)){
    if(w.finale)return "The eight moons are in harmony.";
    if(d==0){
      if(w.area==0&&w.feet>7)
        return w.harmonies()==Areas?"Conduct at the central lectern.":"Awaken a moon in each district.";
      return "Ride the lift south of the organ.";
    }
    return w.attuned(0)?"See your moon above Resonance Hall.":"Restore the Hall to find the roof.";
  }
  if(d==1){
    if(!(w.discovered[1]&1))return "Walk north from the field camp.";
    if(!(w.restored[1]&1))return "Follow the high bridge east.";
    if(!(w.restored[1]&2))return "Find the relay below the bridge.";
    if(!(w.restored[1]&4))return "Power the pump in the northeast.";
    return "Search the loft above the pump.";
  }
  if(d==0&&!(w.discovered[0]&2))return "Circle the plinth. Search the north.";
  if(!(w.discovered[d]&1)){
    constexpr const char* ascent[Areas]={"Climb west. Cross the south bridge.","",
      "Take the west ladder to the skyline.","Climb east of the canal. Head west.",
      "Climb southeast. Walk the south rim.","Climb north. Follow the dogleg.",
      "Climb the canopy. Cross in the south.","Cross the south bridge upstairs."};
    return ascent[d];
  }
  if(!w.restored[d]){
    constexpr const char* relay[Areas]={"Power the organ east of the bridge.","",
      "Power the southeast skyway.","Follow the west balcony south.",
      "Find the north rim switch.","Reach the southwest end of the loom.",
      "Follow the high path southeast.","Reach the southwest balcony."};
    return relay[d];
  }
  return "Search both wings on the lower floor.";
}
void App::sample(uint32_t& clockUs,uint32_t atUs,bool down,int x,int y){
  // Replay acquired motion before the next edge, even across micros() wrap.
  if(int32_t(atUs-clockUs)>0){
    advance(atUs-clockUs);
    clockUs=atUs;
  }
  pointer(down,x,y);
}
void App::pointer(bool down,int x,int y){
  int W=width(),H=height();
  x=std::max(0,std::min(x,W-1));y=std::max(0,std::min(y,H-1));
  if(down&&!held){
    startX=x;startY=y;held=true;contactMs=0;drag=false;lookPad=x<W/5;
  }
  if(!held)return;
  if(down){
    lastX=x;lastY=y;
    if(std::abs(x-startX)>8||std::abs(y-startY)>8)drag=true;
    if(!menu&&!map&&!journal&&drag){
      finger.turn=axis(x-startX,52);
      if(lookPad)finger.look=axis(startY-y,53);
      else finger.drive=axis(startY-y,54);
    }
    return;
  }
  const bool tapped=!drag&&std::abs(x-startX)<=10&&std::abs(y-startY)<=10;
  const bool longPress=contactMs>550;
  stop();
  if(!tapped)return;
  if(journal){
    if(page==-2){
      if(y>=36&&startY>=36){
        const int row=(H-36)/(VisitCount+1);
        const int i=(y-36)/row;
        if(i!=(startY-36)/row)return;
#if defined(ATLAS_SECTOR)
        if(i==FieldCount&&!world.climbing)localWalk=true;
#endif
        if(i<FieldCount&&world.visitField(FieldBase+i))paused=false;
      }
      journal=false;page=-1;return;
    }
    if(world.city){journal=false;return;}
    if(page<0&&startY<30&&y<30&&startX>W/2&&x>W/2){
      if(world.cityTrip())journal=paused=false;
      return;
    }
    const int k=bookSlot(x,y,W,H,page);
    if(k<0||bookSlot(startX,startY,W,H,page)!=k)return;
    if(k<Areas)read(k);
    else if(page<0||k==Areas+2)journal=false;
    else if(k==Areas)read(-1);
    else {world.jump(page);journal=paused=false;}
    return;
  }
  if(map){map=false;return;}
  if(menu){
    if(startY<30&&y<30){
      pack=uint8_t((pack+1)%(skin::PackCount+2));
      return;
    }
    int k=item(x,y,W,H);
    if(item(startX,startY,W,H)!=k)return;
    switch(k){
      case 0:menu=false;break;
      case 1:
        menu=false;
        if(!longPress||!world.blackwater())map=true;
        else paused=false;
        break;
      case 2:style=Style((style+1)%3);break;
      case 3:
#if defined(ATLAS_HANDHELD)
        if(longPress&&(world.wing==1||world.wing>=4)){
          do{sampling=(sampling+1)%8;}
          while(world.wing>=4&&(sampling==3||sampling==4||sampling==7));
          break;
        }
#endif
        quality=Quality((quality+1)%4);break;
      case 4:rotate();break;
      case 5:
        if(longPress){read(-1);page=-2;}
        else{world.pitch=0;menu=false;}
        break;
      case 6:sensitivity=sensitivity<1?1:sensitivity<1.4f?1.5f:.65f;break;
      case 7:
#if defined(ATLAS_HANDHELD)
        if(longPress&&world.wing==1){flora=(flora+1)%4;break;}
#endif
        animation=!animation;break;
      case 8:{Input i;i.recover=true;world.step(i);menu=false;break;}
      case 9:if(world.city)world.cityTrip();else world.jump((world.area+1)%Areas);menu=false;break;
      case 10:
        if(longPress&&world.lastWatch())menu=paused=false;
        else read(world.area);
        break;
      case 11:
        if(world.wing==1&&longPress)fxMask=uint8_t((fxMask&15)|((fxMask&48)?0:48));
        else if(world.wing)fx=(fx+1)%3;
        else if(world.city){menu=false;map=true;}
        else read(-1);
        break;
      default:menu=false;break;
    }
  }else if(!longPress&&!paused&&world.nearby()!=None){
    Input i;i.action=true;world.step(i);if(world.city)idle=0;
  }else menu=true;
}
void App::advance(uint32_t us,Input keys){
  const unsigned ms=std::min(60000u,unsigned(us/1000));
  if(held)contactMs=age(contactMs,ms);
  if(paused||menu||map||journal)return;
  uint64_t total=phase+uint64_t(us)*60u;
  unsigned due=unsigned(total/1000000u);phase=unsigned(total%1000000u);
  unsigned n=std::min(due,24u);stats.dropped+=due-n;
  keys.turn=clamp((keys.turn+finger.turn)*sensitivity);
  keys.look=clamp((keys.look+finger.look)*sensitivity);
  keys.drive=clamp(keys.drive+finger.drive);
  bool turning=keys.turn!=0||keys.look!=0;
  bool moving=turning||(world.city&&keys.action)||keys.drive!=0||keys.strafe!=0||world.climbing||std::abs(world.speed)>.001f;
#if defined(ATLAS_HANDHELD)
  const bool adaptive=handheld&&adaptiveTurns;
  const float yaw=world.yaw,pitch=world.pitch;
  const bool rapid=turnIdle<90;
  if(adaptive){
    // Input replay may split a frame into intervals shorter than 1 ms.
    const unsigned fraction=motionRemainder+us%1000;
    const unsigned elapsed=ms+fraction/1000;
    motionRemainder=uint16_t(fraction%1000);
    idle=moving?0:age(idle,elapsed);
    turnIdle=age(turnIdle,elapsed);
  }else
#endif
  {
    turnIdle=turning?0:age(turnIdle,ms);idle=moving?0:age(idle,ms);
  }
  if(!n&&(keys.action||keys.recover)){world.step(keys);return;}
  for(unsigned i=0;i<n;i++){
    world.step(keys);keys.action=keys.recover=false;
    if(animation)++artTime;
  }
#if defined(ATLAS_HANDHELD)
  if(adaptive&&turning&&n){
    // Measure the camera over simulated ticks. Respect pitch stops and
    // take the short arc at the yaw seam. At most 24 ticks run here.
    float dx=std::abs(world.yaw-yaw);
    if(dx>3.14159265f)dx=std::abs(dx-6.28318531f);
    const float dy=world.pitch-pitch;
    // Enter Third above 0.65 rad/s, sustain down to 0.45 rad/s. The
    // renderer holds it for 90 ms and restores Native after 220 ms idle.
    const float gate=(rapid?.45f:.65f)*(n/60.f);
    if(dx*dx+dy*dy>=gate*gate)turnIdle=0;
  }
#endif
}
void App::overlay(int y,int rows,uint16_t* pixels,bool wirePrompt)const{
  const int W=width(),H=height();
  const World& w=world;
  Strip s{y,rows,W,pixels};
  if(journal&&page==-2){
    s.rect(0,0,W,H,dark);
    s.center(W/2,11,"FIELD VISITS",2,white);
    const int row=(H-36)/(VisitCount+1);
    for(int i=0;i<=VisitCount;i++){
      const int top=36+i*row;
      s.rect(8,top+2,W-16,row-4,0x1168);
      s.center(W/2,top+row/2-7,i==VisitCount?"CANCEL":i==FieldCount?"LOCAL MAP":fields[i].name,2,
               i==VisitCount?gold:FieldBase+i==w.wing?white:cyan);
    }
    return;
  }
  if((map||journal)&&w.wing==4){
    s.rect(0,0,W,H,dark);
    s.center(W/2,10,w.deck(),2,white);
    for(int i=0;i<8;++i){
      const int top=40+(H-86)*i/8;
      s.text(15,top,grotto::reach(60.f*i),1,i==int(w.z/60)?gold:muted);
    }
    for(int i=0;i<H-86;++i){
      auto r=grotto::section(i*grotto::Length/(H-86));
      s.rect(W-80+int(r.x*2-r.road),40+i,2*int(r.road)+2,1,0x22e9);
    }
    s.rect(W-82+int(w.x*2),38+int((H-86)*w.z/grotto::Length),5,5,gold);
    char info[40];std::snprintf(info,sizeof info,"%d / 480 M   TAP TO RETURN",int(w.z));
    s.center(W/2,H-36,info,1,cyan);
    s.center(W/2,H-18,"RECOVER / LAST REACH",1,white);return;
  }
  if(journal){
    s.rect(0,0,W,H,dark);
    char buf[48];
    if(w.city){
      if(w.wing){
        s.center(W/2,9,w.deck(),2,white);
        if(w.wing>=FieldBase){
          const auto& site=field(w.wing);
          s.center(W/2,48,site.note,1,white);
          s.center(W/2,86,w.shipActive()?site.result:site.verb,1,gold);
          s.center(W/2,119,hint(0),1,cyan);
          s.center(W/2,H-40,"RESETS WHEN YOU LEAVE",1,muted);
          s.center(W/2,H-19,"TAP TO RETURN",1,cyan);return;
        }
        if(w.wing>=5){
          s.center(W/2,34,"RECOVERED VOICE / INTERSTELLAR",1,gold);
          s.center(W/2,61,"THE MANIFEST SAYS THIRTEEN.",1,cyan);
          s.center(W/2,80,"WE WELDED TWELVE PODS SHUT.",1,white);
          s.center(W/2,99,"I WAS ALONE ON THE BRIDGE.",1,white);
          s.center(W/2,130,w.driveOnline?"I CAN HEAR IT COUNTING AGAIN.":"NEVER START THE DRIVE.",1,gold);
          s.center(W/2,H-40,hint(0),1,white);
          s.center(W/2,H-19,"TAP TO RETURN",1,cyan);return;
        }
        s.center(W/2,34,"SALT CHOIR / WATCH LOG",1,gold);
        const char* notes[]={"Irrigation / Orchard shortcut","Pressure / Wharf shortcut","Ignition / Spindle bridge"};
        for(int i=0;i<3;i++){
          const int top=56+(H-104)*i/3;
          s.text(12,top,notes[i],1,cyan);
          s.text(12,top+13,w.systems&(1<<i)?"Online":"Standing by",1,white);
        }
        s.center(W/2,H-40,hint(0),1,gold);
        s.center(W/2,H-19,"TAP TO RETURN",1,cyan);return;
      }
      s.center(W/2,9,"TIDEWORKS",2,white);
      s.center(W/2,32,w.cityPower?"FREIGHT POWER ONLINE":"FLOOD PUMPS OFFLINE",1,gold);
      constexpr const char* labels[]={"PUMP KEEPER / 04","BLOCK 17 / ROOF","TRANSIT / 32"};
      constexpr const char* logs[]={"The old street is under our feet.","We hung our houses off the dam.","Last train out. Keep the lifts."};
      for(int i=0;i<3;++i){
        int step=(H-99)/3,top=48+step*i;
        s.rect(6,top,W-12,step-3,0x1127);
        s.text(12,top+step/2-11,labels[i],1,cyan);
        s.text(12,top+step/2+1,(w.cityNotes&(1<<i))?logs[i]:"No record",1,white);
      }
      s.center(W/2,H-40,hint(0),1,gold);
      s.center(W/2,H-19,"TAP TO RETURN",1,cyan);
      return;
    }
    if(page<0){
      if(y<30){
        s.text(9,9,"ATLAS",2,white);
        std::snprintf(buf,sizeof buf,"%d/8",w.harmonies());
        s.text(78,13,buf,1,gold);
        s.rect(W/2,6,W/2-5,18,0x1168);
        s.center(3*W/4,11,"VISIT TIDEWORKS",1,gold);
      }
      for(int i=0;i<Areas;i++){
        const int left=(i%2)*W/2,top=32+(i/2)*(H-76)/4,slot=(H-76)/4;
        if(top>=y+rows||top+slot<=y)continue;
        const bool complete=w.attuned(i);
        s.rect(left+4,top+2,W/2-8,slot-4,i==w.area?0x1aac:0x1127);
        if(i==w.area)s.rect(left+4,top+2,2,slot-4,cyan);
        s.text(left+11,top+slot/2-10,areaName(i),1,complete?gold:white);
        if(complete)s.text(left+11,top+slot/2+3,"MOON AWAKE",1,gold);
        else if(w.visited&(1<<i)){
          std::snprintf(buf,sizeof buf,"%d/2 LOGS  %d/%d ON",countBits(w.discovered[i]),
                        countBits(w.restored[i]),i==1?3:1);
          s.text(left+11,top+slot/2+3,buf,1,cyan);
        }else s.text(left+11,top+slot/2+3,"UNVISITED",1,muted);
      }
      s.center(W/2,H-29,"CLOSE",2,cyan);
      return;
    }
    if(y<50){
      s.center(W/2,9,areaName(page),2,white);
      std::snprintf(buf,sizeof buf,"POWER %d/%d   ARCHIVES %d/2   MOONS %d/8",
        countBits(w.restored[page]),page==1?3:1,countBits(w.discovered[page]),w.harmonies());
      s.center(W/2,34,buf,1,cyan);
    }
    const int space=(H-96)/3;
    for(int i=0;i<2;i++){
      int top=51+i*space;
      const bool found=w.discovered[page]&(1<<archiveId(page,i));
      s.rect(7,top,W-14,space-5,0x1127);
      s.text(13,top+space/2-12,i?"UPPER ARCHIVE":"LOWER ARCHIVE",1,found?gold:muted);
      s.text(13,top+space/2+1,found?notes[page][i]:"Undiscovered",1,found?white:muted);
    }
    int tip=51+space*2;
    s.text(12,tip+space/2-12,w.attuned(page)?"MOON AWAKE":"FIELD NOTE",1,gold);
    s.text(12,tip+space/2+2,hint(page),1,white);
    for(int i=0;i<3;i++){
      int cx=(2*i+1)*W/6;
      s.rect(cx-W/6+3,H-32,W/3-6,20,0x1168);
      s.center(cx,H-29,i==0?"ATLAS":i==1?"TRAVEL":"CLOSE",2,i==1?gold:cyan);
    }
    return;
  }
  if(map){
    s.rect(0,0,W,H,dark);
    int floor=w.feet>=11?3:w.feet>=7?2:w.feet>=3?1:0,level=1+floor*4;
    int depth=w.extent(2),size=w.city?(H-40)/depth:(std::min(W,H)-42)/32;
    const int left=(W-size*32)/2,top=(H-size*depth)/2;
    s.center(W/2,6,w.city?w.deck():areaName(w.area),1,white);
    for(int z=0;z<depth;z++){
      int py=top+(depth-1-z)*size;
      if(py>=y+rows||py+size<=y)continue;
      for(int x=0;x<32;x++){
        int i=z*32+x;
        if(!(w.seen[floor][i>>3]&(1<<(i&7))))continue;
        auto m=w.cell(x,level,z);
        uint16_t c=m==Power?cyan:m==Dormant?gold:m?muted:w.cell(x,level-1,z)?0x1a6a:dark;
        s.rect(left+x*size,py,size,size,c);
      }
    }
    for(int i=0;i<w.triggerCount;i++){
      auto t=w.triggers[i];int n=int(t.pos.z)*32+int(t.pos.x);
      if(n<0||n>=32*depth||!(w.seen[floor][n>>3]&(1<<(n&7))))continue;
      if(t.pos.y!=level&&!((t.kind==Ladder||t.kind==Lift)&&t.pos.y+4==level))continue;
      if(t.kind==Archive&&((w.city?w.cityNotes:w.discovered[w.area])&(1u<<t.id)))continue;
      uint16_t mark=t.kind==Ladder||t.kind==Lift?cyan:t.kind==Archive?0xfbba:
        t.kind==Switch&&((w.city?int(w.wing?w.shipActive():w.cityPower):w.restored[w.area])&(1u<<t.id))?0x97ac:gold;
      s.rect(left+int(t.pos.x)*size,top+(depth-1-int(t.pos.z))*size,size-1,size-1,mark);
    }
    if(w.wing==1&&!w.shipActive()&&floor<2){
      // The keeper's diagram is printed on the maintenance panel.
      // Leave unexplored cells dark underneath the pipe route.
      auto pipe=[&](int x,int z){
        s.rect(left+x*size+size/2-1,top+(55-z)*size+size/2-1,2,2,gold);
      };
      if(floor){
        for(int z=3;z<=9;z++)pipe(15,z);
        for(int x=6;x<=15;x++)pipe(x,9);
      }else{
        for(int z=11;z<=21;z++)pipe(6,z);
        for(int x=6;x<=15;x++)pipe(x,21);
        for(int z=21;z<=24;z++)pipe(15,z);
      }
      const int X=floor?6:15,Z=floor?10:24;
      s.rect(left+X*size-1,top+(55-Z)*size-1,size+2,size+2,floor?cyan:gold);
    }
    const int px=left+int(w.x*size),py=top+int((depth-w.z)*size);
    s.rect(px-2,py-2,5,5,white);
    for(int i=0;i<8;i++)s.rect(px+int(i*std::sin(w.yaw)),py-int(i*std::cos(w.yaw)),2,2,white);
    char summary[48];
    if(w.city){
      constexpr const char* levels[]={"PUMPS","STREET","VIADUCT","ROOFS"};
      if(w.wing==1&&!w.shipActive())std::snprintf(summary,sizeof summary,"%s",hint(0));
      else if(w.wing)std::snprintf(summary,sizeof summary,"DECK %d / %s / TAP TO RETURN",floor+1,w.shipActive()?"ONLINE":"IDLE");
      else std::snprintf(summary,sizeof summary,"%s / %d OF 3 LOGS / TAP TO RETURN",levels[floor],countBits(w.cityNotes));
    }else
    std::snprintf(summary,sizeof summary,"%s / ARCHIVES %d OF 2 / TAP TO RETURN",floor==2?"ROOF":floor?"UPPER":"LOWER",
      (w.discovered[w.area]&1)+((w.discovered[w.area]>>1)&1));
    s.center(W/2,H-13,summary,1,cyan);
    return;
  }
  if(menu){
    s.rect(0,0,W,H,dark);
    s.rect(6,9,W-12,13,0x1168);
    s.text(12,12,"PACK / TAP TO CYCLE",1,cyan);
    const int active=skin::resolve(*this);
    const char* finish=active<0?"CLASSIC":pack==1?"AUTO":skin::packs[active].name;
    s.text(W-12-int(std::strlen(finish))*6,12,finish,1,gold);
    const char* labels[]={"RESUME","MAP",styles[style],levels[quality],"ROTATE","LEVEL",
      sensitivity<1?"SLOW":sensitivity>1?"FAST":"NORMAL",animation?"MOTION":"STILL","RECOVER",w.city?"LEAVE CITY":"NEXT AREA",
      "JOURNAL",w.wing?(fx==0?"FX OFF":fx==1?"FX AUTO":"FX FULL"):w.city?"SURVEY":"ATLAS"};
    for(int i=0;i<12;i++){
      int cx=W/4+(i%2)*W/2,top=30+rowHeight(H)*(i/2)+(rowHeight(H)-20)/2;
      s.rect(cx-W/4+6,top,W/2-12,20,0x1168);
#if defined(ATLAS_HANDHELD)
      if(i==3&&(w.wing==1||w.wing>=4)){
        static constexpr const char* halfNames[]={"HOLD / NEAREST","HOLD / EDGE","HOLD / WEAVE","HOLD / STAGGER","HOLD / TEMPORAL","HOLD / CONTOUR","HOLD / CURRENT","HOLD / RIPPLE"};
        s.center(cx,top+2,labels[i],1,gold);
        s.center(cx,top+11,halfNames[sampling%8],1,cyan);
        continue;
      }
      if(i==7&&w.wing==1){
        static constexpr const char* plants[]={"HOLD / FULL","HOLD / BROAD","HOLD / SPRIG","HOLD / THICKET"};
        s.center(cx,top+2,labels[i],1,gold);
        s.center(cx,top+11,plants[flora%4],1,cyan);
        continue;
      }
#endif
      if(i==5){
        s.center(cx,top+2,"LEVEL",1,gold);
        s.center(cx,top+11,"HOLD / VISITS",1,cyan);
        continue;
      }
      if(i==10&&(w.wing<5||w.wing>=FieldBase)){
        s.center(cx,top+2,"JOURNAL",1,gold);
        s.center(cx,top+11,"HOLD / LAST WATCH",1,cyan);
        continue;
      }
      if(i==1&&w.wing!=4){
        s.center(cx,top+2,"MAP",1,gold);
        s.center(cx,top+11,"HOLD / CAVE",1,cyan);
        continue;
      }
      if(i==11&&w.wing==1){
        s.center(cx,top+2,labels[i],1,gold);
        s.center(cx,top+11,fxMask&48?"HOLD / HIDE BLOOM":"HOLD / SHOW BLOOM",1,cyan);
      }else s.center(cx,top+3,labels[i],2,i>=10||i==0?gold:cyan);
    }
    return;
  }
  if(y+rows<=H-29)return;
  const Use nearby=w.nearby();
  const char* msg=paused?"PAUSED":(nearby==Hatch&&w.messageTicks)?w.message:nearby==Conduct&&w.messageTicks?w.message:
    nearby!=None?action(nearby,w):w.messageTicks?w.message:"";
  if(!*msg)return;
  int scale=std::strlen(msg)>18?1:2;
  int length=std::min(W-4,6*int(std::strlen(msg))*scale+12);
  int top=H-12-7*scale;
  // The scaled panel sink has already expanded the scene in wire order.
  auto ink=[wirePrompt](uint16_t c){return wirePrompt?uint16_t((c<<8)|(c>>8)):c;};
  s.rect((W-length)/2,top-3,length,7*scale+6,ink(dark));
  s.center(W/2,top,msg,scale,ink(white));
}
}
