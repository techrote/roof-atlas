#include "atlas.h"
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
const char* action(Use u) {
  switch(u){case Ladder:return "CLIMB";case Switch:return "POWER";case Exit:return "TRAVEL";
  case Archive:return "READ";case Blocked:return "LOCKED";default:return "";}
}
int rowHeight(int h){return (h-40)/5;}
int item(int x,int y,int w,int h){
  if(y<32||y>=32+5*rowHeight(h)||x<0||x>=w)return -1;
  return (y-32)/rowHeight(h)*2+(x>=w/2);
}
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
  world.init(seed);style=mode;quality=Auto;
  landscape=animation=true;menu=map=paused=false;sensitivity=1;
  phase=artTime=0;idle=turnIdle=500;stats={};stop();
}
void App::stop(){
  held=drag=lookPad=brake=false;finger={};contactMs=0;world.speed=0;
}
void App::rotate(){stop();landscape=!landscape;}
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
    if(!menu&&!map&&drag){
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
  if(map){map=false;return;}
  if(menu){
    int k=item(x,y,W,H);
    if(item(startX,startY,W,H)!=k)return;
    switch(k){
      case 0:menu=false;break;
      case 1:menu=false;map=true;break;
      case 2:style=Style((style+1)%3);break;
      case 3:quality=Quality((quality+1)%4);break;
      case 4:rotate();break;
      case 5:world.pitch=0;menu=false;break;
      case 6:sensitivity=sensitivity<1?1:sensitivity<1.4f?1.5f:.65f;break;
      case 7:animation=!animation;break;
      case 8:{Input i;i.recover=true;world.step(i);menu=false;break;}
      case 9:world.jump((world.area+1)%Areas);menu=false;break;
      default:menu=false;break;
    }
  }else if(!longPress&&!paused&&world.nearby()!=None){
    Input i;i.action=true;world.step(i);
  }else menu=true;
}
void App::advance(uint32_t us,Input keys){
  const unsigned ms=std::min(60000u,unsigned(us/1000));
  if(held)contactMs=age(contactMs,ms);
  if(paused||menu||map)return;
  uint64_t total=phase+uint64_t(us)*60u;
  unsigned due=unsigned(total/1000000u);phase=unsigned(total%1000000u);
  unsigned n=std::min(due,24u);stats.dropped+=due-n;
  keys.turn=clamp((keys.turn+finger.turn)*sensitivity);
  keys.look=clamp((keys.look+finger.look)*sensitivity);
  keys.drive=clamp(keys.drive+finger.drive);
  bool turning=keys.turn!=0||keys.look!=0;
  bool moving=turning||keys.drive!=0||keys.strafe!=0||world.climbing||std::abs(world.speed)>.001f;
  turnIdle=turning?0:age(turnIdle,ms);idle=moving?0:age(idle,ms);
  if(!n&&(keys.action||keys.recover)){world.step(keys);return;}
  for(unsigned i=0;i<n;i++){
    world.step(keys);keys.action=keys.recover=false;
    if(animation)++artTime;
  }
}
void App::overlay(int y,int rows,uint16_t* pixels)const{
  const int W=width(),H=height();
  const World& w=world;
  Strip s{y,rows,W,pixels};
  if(map){
    s.rect(0,0,W,H,dark);
    int floor=w.feet>=3?1:0,level=1+floor*4;
    int size=(std::min(W,H)-42)/32,left=(W-size*32)/2,top=(H-size*32)/2;
    s.center(W/2,6,areaName(w.area),1,white);
    for(int z=0;z<32;z++){
      int py=top+(31-z)*size;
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
      if(n<0||n>=1024||!(w.seen[floor][n>>3]&(1<<(n&7))))continue;
      if(t.kind!=Ladder&&std::abs(t.pos.y-level)>.8f)continue;
      s.rect(left+int(t.pos.x)*size,top+(31-int(t.pos.z))*size,size-1,size-1,t.kind==Ladder?cyan:gold);
    }
    const int px=left+int(w.x*size),py=top+int((32-w.z)*size);
    s.rect(px-2,py-2,5,5,white);
    for(int i=0;i<8;i++)s.rect(px+int(i*std::sin(w.yaw)),py-int(i*std::cos(w.yaw)),2,2,white);
    char summary[48];
    std::snprintf(summary,sizeof summary,"%s / ARCHIVES %d OF 2 / TAP TO RETURN",floor?"UPPER":"LOWER",
      (w.discovered[w.area]&1)+((w.discovered[w.area]>>1)&1));
    s.center(W/2,H-13,summary,1,cyan);
    return;
  }
  if(menu){
    s.rect(0,0,W,H,dark);
    s.center(W/2,10,areaName(w.area),2,white);
    const char* labels[]={"RESUME","MAP",styles[style],levels[quality],"ROTATE","LEVEL",
      sensitivity<1?"SLOW":sensitivity>1?"FAST":"NORMAL",animation?"MOTION":"STILL","RECOVER","NEXT AREA"};
    for(int i=0;i<10;i++){
      int cx=W/4+(i%2)*W/2,top=32+rowHeight(H)*(i/2)+(rowHeight(H)-20)/2;
      s.rect(cx-W/4+6,top,W/2-12,20,0x1168);
      s.center(cx,top+3,labels[i],2,i==0||i==9?gold:cyan);
    }
    return;
  }
  const char* msg=paused?"PAUSED":w.nearby()!=None?action(w.nearby()):w.messageTicks?w.message:"";
  if(!*msg)return;
  int scale=std::strlen(msg)>18?1:2;
  int length=std::min(W-4,6*int(std::strlen(msg))*scale+12);
  int top=H-12-7*scale;
  s.rect((W-length)/2,top-3,length,7*scale+6,dark);
  s.center(W/2,top,msg,scale,white);
}
}
