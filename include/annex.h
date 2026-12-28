#pragma once
#include "ship.h"

namespace atlas {
inline void annex(Ship& b){
  // A single dry dock cuts through the four inspection levels. Leave the
  // central sightline clear from the arriving hatch all the way to the glass.
  const Material indicator=b.active?Power:Dormant;
  b.box(0,0,0,31,0,55,Rock);
  b.box(0,19,0,31,19,55,Rib);
  for(int x:{0,31})b.box(x,1,0,x,18,55,Rock);
  b.box(1,1,0,30,18,1,Rib);
  b.box(1,1,53,30,18,55,Rib);
  for(int z:{1,53}){
    b.box(10,4,z,21,11,z,Rock);
    b.box(13,5,z,18,8,z,Dark);
    b.box(14,5,z,17,7,z,Rib);
    b.box(14,8,z,17,8,z,Brass);
    for(int x:{6,20})b.box(x,10,z,x+5,11,z,Tile);
  }
  for(int z:{8,17,26,35,44}){
    b.box(1,17,z,30,18,z,Rock);
    b.box(10,17,z,21,17,z,Brass);
    b.box(2,16,z,5,16,z,Tile);
    b.box(26,16,z,29,16,z,Tile);
  }
  for(int x:{9,22})b.box(x,18,2,x,18,52,Copper);
  b.box(13,19,2,18,19,52,Dark);

  // Entry apron, two mezzanines and a narrow high crossing. The two
  // rear lifts give a second way back via the white laboratory.
  b.box(1,4,2,30,4,18,Rock);
  b.box(12,4,2,19,4,18,Path);
  b.box(1,4,41,30,4,52,Tile);
  b.box(14,4,41,17,4,52,Path);
  b.box(5,8,3,26,8,5,Path);
  b.box(9,8,5,22,8,5,Air);
  b.box(9,8,4,22,8,4,Brass);
  b.box(1,8,41,30,8,45,Path);
  b.box(4,12,14,27,12,16,Path);
  b.box(3,12,41,28,12,43,Path);
  for(int side:{0,1}){
    // Local X runs from the shell inward on each side.
    auto part=[&](int x,int y,int z,int X,int Y,int Z,Material m){
      b.box(side?31-X:x,y,z,side?31-x:X,Y,Z,m);
    };
    part(1,4,19,8,4,40,Path);
    part(1,8,3,7,8,40,Rib);
    part(2,12,10,8,12,40,Rock);
    for(int z:{5,18,33,41}){
      part(4,1,z,4,16,z,Rib);
      part(3,2,z,3,15,z,Copper);
      for(int y:{4,8,12})if(y<12||z>5)part(4,y,z,7,y,z,Brass);
    }
    part(8,4,18,8,4,32,Brass);
    part(7,8,18,7,8,32,Path);
    part(8,12,10,8,12,32,Brass);
    part(5,4,19,5,4,42,Rock);
    part(5,8,7,5,8,41,Path);
    part(5,12,11,5,12,41,Path);
    // Inset observation bays with a low sill, glazed specimen racks,
    // a clerestory and an opening into the passage at one end.
    auto lab=[&](int y,int z,bool white){
      part(1,y,z,1,y+2,z+5,white?Tile:Rib);
      part(1,y+1,z+1,1,y+1,z+4,white?Glass:Dark);
      part(1,y,z,4,y+2,z,Rib);
      part(1,y,z+5,4,y+2,z+5,Rib);
      part(2,y,z+1,2,y,z+4,Rock);
      // Include the attendant's station in the sill collision volume.
      part(3,y,z+2,4,y,z+3,white?Tile:Rock);
      part(4,y+2,z+1,4,y+2,z+4,white?Tile:Brass);
      part(2,y+2,z+1,2,y+2,z+4,Tile);
      // The two bays against a lift shaft have a cabinet at the blind end.
      if((y==5&&z==27)||(y==9&&z==10)){
        part(3,y,z+4,4,y,z+4,Rib);
        part(3,y+1,z+4,4,y+1,z+4,Glass);
      }
    };
    for(int z:{6,19,27,46})lab(5,z,z!=27);
    for(int z:{10,20,34})lab(9,z,z!=20);
    lab(13,side?23:17,true);
    lab(1,19,false);
    lab(1,35,true);
    // The duty stations flank the entry ramp. The gap beyond them
    // leaves a clear transverse walk between the two southern lifts.
    int duty=side?10:8;
    part(9,5,duty,11,5,duty+2,Tile);
    part(9,6,duty+1,10,6,duty+2,Glass);
    part(9,5,13,10,5,13,Rib);
    part(9,6,13,9,7,13,Brass);
    part(7,5,15,8,6,16,Rib);
    part(7,6,15,8,6,15,Glass);
    part(2,5,17,4,7,17,Tile);
    part(2,6,17,3,6,17,Glass);
    part(6,11,23,7,11,23,Tile);
    part(6,7,28,7,7,28,Tile);
    // Guarded loading bays at the base of the viewport, fed by a pair
    // of large risers. The crossing on level 13 runs above the cranes.
    part(7,1,32,8,14,32,Rib);
    part(8,1,31,8,15,31,Copper);
    part(8,3,31,8,3,31,Brass);
    part(8,9,31,8,9,31,Brass);
    part(8,15,31,12,15,31,Copper);
    part(10,1,29,10,2,30,Tile);
    part(10,2,30,10,2,30,Glass);
    part(9,0,19,9,0,33,Brass);
    part(10,0,19,12,0,33,Path);
    // Caged lift towers leave open landings and headroom on both ends.
    for(int z:{14,25,31,42}){
      part(5,1,z,5,15,z,Rib);
      for(int h:{2,6,10,14})part(5,h,z,5,h,z,Brass);
    }
  }

  // The containment window is a real recess six cells deep. The
  // octagonal flange, feed lines and glass retorts are fitted below.
  b.box(7,1,34,24,16,40,Rock);
  b.box(8,5,34,23,13,34,Dark);
  b.box(9,6,34,22,12,39,Air);
  b.box(9,6,40,22,12,40,Moss);
  b.box(9,5,34,22,5,39,Brass);
  for(int x:{9,13,18,22}){
    b.box(x,6,39,x,12,39,Rib);
    b.box(x,8,39,x,8,39,Brass);
  }
  b.box(9,12,38,22,12,38,Rib);
  b.box(14,12,38,17,12,38,Moss);
  for(int x:{8,22}){
    b.box(x,14,34,x+1,15,34,Rib);
    b.box(x,1,34,x+1,3,34,Brass);
  }
  b.box(11,14,34,20,15,34,Tile);
  b.box(12,14,34,19,14,34,Glass);
  // An opaque insulated wall separates the clean room from the tank
  // lighting. The narrow service galleys above have their own windows.
  b.box(9,5,41,22,7,41,Tile);
  b.box(12,6,41,19,6,41,Glass);
  b.box(9,9,41,22,12,41,Rib);
  b.box(11,10,41,20,11,41,Tile);
  b.box(12,10,41,19,10,41,Glass);

  // Workfloor. Restoring pressure retracts the heavy centre bulkhead.
  // The original circulation paths on the flanks stay open.
  b.box(12,0,20,19,0,44,Dark);
  for(int x:{13,18})b.box(x,0,19,x,0,44,Brass);
  b.box(12,1,34,19,3,34,Rib);
  b.box(13,1,34,18,3,40,b.active?Air:Dark);
  b.box(13,4,34,18,4,34,Brass);
  b.box(13,0,34,18,0,40,Path);
  b.box(14,1,29,17,1,30,Rib);
  b.box(15,2,29,16,2,30,Dark);
  b.box(22,1,33,23,3,33,Rib);
  b.box(22,2,33,23,2,33,indicator);
  b.box(21,0,32,23,0,32,Path);
  for(int z:{6,11}){
    b.box(10,1,z,10,3,z,Brass);
    b.box(21,1,z,21,3,z,Brass);
    b.box(11,3,z,20,3,z,Tile);
  }
  b.box(12,1,4,19,2,5,Rib);
  b.box(13,2,5,18,2,5,Glass);
  b.box(4,1,46,12,2,48,Rib);
  b.box(18,1,46,27,2,48,Rock);
  b.box(5,2,46,10,2,46,Glass);

  // Rear laboratory. A pair of ceramic benches divides the room into
  // aisles. The transit hatch is set into the west wall.
  for(int x:{9,20}){
    b.box(x,5,45,x+2,5,49,Tile);
    b.box(x+1,6,46,x+1,6,47,Glass);
    b.box(x,5,41,x+2,7,41,Rib);
    b.box(x,6,41,x+2,6,41,Tile);
  }
  b.box(1,5,42,2,7,45,Rib);
  b.box(2,5,43,2,6,45,Dark);
  b.at(Hatch,15,5,2,0);
  b.at(Hatch,15,5,52,1);
  b.at(Hatch,3,5,44,2);
  b.at(Switch,22,1,32);
  b.at(Lift,6,1,14,0);
  b.at(Lift,25,5,14,1);
  b.at(Lift,6,9,25,2);
  b.at(Lift,25,1,43,3);
  b.at(Lift,6,5,42,4);
  b.at(Lift,25,9,31,5);
}

inline void annexDetail(Trim& d){
  constexpr float tau=6.28318531f;
  const bool close=d.detail>0;
  const float t=(d.w.tick%720)*tau/720;
  const Ink status=d.active?Aqua:Amber;
  // The casing projects from the actual opening. Four nested eight-sided
  // rings form an outer flange, a chamfer, a recessed gasket and a lip.
  if(d.w.z<35 && d.near({16,9.5f,34},37)){
    auto rim=[](int i,float inset,float z){
      float x=8.6f-inset,y=4.95f-inset;
      const float cut=1.85f-.36f*inset;
      i&=7;
      bool slope=i==0||i==3||i==4||i==7;
      return Vec{16+(i<2||i>=6?-1:1)*(x-(slope?0:cut)),
                 9.5f+(i<4?-1:1)*(y-(slope?cut:0)),z};
    };
    for(int i=0;i<8;++i){
      const auto next=i+1;
      auto bevel=[&](float a,float z,float c,float Z,unsigned color){
        d.quad(rim(i,a,z),rim(next,a,z),rim(next,c,Z),rim(i,c,Z),color);
      };
      bevel(0,33.97f,.28f,33.70f,0x29303b);
      bevel(.28f,33.70f,.61f,33.42f,i<4?0x9b7957:0x4b4750);
      bevel(.61f,33.42f,1.36f,33.42f,i&1?0x4d5053:0x626265);
      bevel(1.36f,33.42f,1.76f,33.72f,i<4?0x887359:0x23272a);
      bevel(1.76f,33.72f,1.90f,34.10f,0x0d1113);
      for(float inset:{.29f,1.34f,1.87f})
        d.line(rim(i,inset,33.40f),rim(next,inset,33.40f),
               inset>1.8f?Lime:Gold,inset>1.8f?9:5);
      d.line(rim(i,.35f,33.39f),rim(i,1.35f,33.39f),Ice,4);
    }
    for(float x:{8.42f,23.58f}){
      d.quad({x-.29f,8.5f,33.35f},{x+.29f,8.5f,33.35f},
             {x+.29f,10.5f,33.35f},{x-.29f,10.5f,33.35f},0x17181d);
      for(int i=0;i<3;i++){
        float y=9.f+.5f*i;
        for(int s:{-1,1})d.line({x+s*.21f,y,33.31f},{x,y-.23f,33.31f},status,14,2);
      }
    }
    // Three sealed receivers. The moving level and bubbles only run when
    // the chamber has pressure. No green signal spills into the lab bays.
    auto receiver=[&](float x,float z,float r,float h,float phase){
      const int n=close?10:6;
      const float fill=d.active?.68f+.09f*std::sin(t*3+phase):.23f;
      auto point=[&](int i,float scale,float y){
        float a=tau*i/n;
        return Vec{x+scale*r*std::sin(a),6+y*h,z-scale*r*std::cos(a)};
      };
      for(int i=0;i<n;++i){
        auto ring=[&](float a,float y,float b,float Y,unsigned c){
          d.quad(point(i,a,y),point(i+1,a,y),point(i+1,b,Y),point(i,b,Y),c);
        };
        float light=std::cos(tau*(i+1)/n);
        ring(.76f,0,1,.12f,0x596429);
        ring(1,.12f,1,fill,d.active?(light>.78f?0xc4da24:0x809a16):0x778511);
        ring(1,fill,1,.82f,light>.78f?0x758a1c:light>0?0x415412:0x27360f);
        ring(1,.82f,.76f,.96f,light>.25f?0xa4a250:0x68652a);
        d.tri(point(i,.76f,.96f),point(i+1,.76f,.96f),point(i,0,1),0x8d9328);
        for(float y:{.12f,fill,.82f})
          d.line(point(i,1.015f,y),point(i+1,1.015f,y),y==fill?Lime:Gold,y==fill?12:7);
        if(close && !(i&1))d.line(point(i,1.01f,.15f),point(i,1.01f,.80f),Gold,5);
      }
      if(close && d.active)for(int i=0;i<7;++i){
        float p=(i+1)*1.91f+phase,level=std::fmod(t*.5f+i*.43f,1.f);
        Vec a{x+.44f*r*std::sin(p+t),6+h*(.18f+.37f*level),z-r-.04f};
        d.line(a,{a.x+.04f,a.y+.12f,a.z},Lime,13);
      }
    };
    receiver(11.7f,37.5f,1.18f,4.72f,.1f);
    receiver(19.7f,37.35f,1.55f,5.7f,2.7f);
    if(close)receiver(15.7f,38.3f,.78f,2.9f,4.3f);
    // A pressure-driven impeller in the return manifold gives the
    // player a visible indication of flow from across the room.
    auto rotor=[](float angle,float r,float z){
      return Vec{15.64f+std::cos(angle)*r,10.23f+std::sin(angle)*r,z};
    };
    for(int i=0;i<12;++i){
      float a=tau*i/12;
      Vec p=rotor(a,1.06f,36),q=rotor(a+tau/12,1.06f,36);
      d.tri(p,q,{15.64f,10.23f,36},0x1b2513);
      d.line(p,q,Gold,9);
    }
    for(int i=0;i<6;++i){
      float a=tau*i/6+(d.active?t*4:0);
      d.tri(rotor(a,.12f,35.9f),rotor(a,.95f,35.9f),rotor(a+.55f,.84f,35.9f),0x97a33a);
      d.line(rotor(a,.12f,35.86f),rotor(a,.95f,35.86f),d.active?Lime:Gold,9);
    }
    // Drop pipes and elbow joints emerge from the overhead feed.
    for(float x:{11.7f,14.2f,16.8f,19.7f}){
      float y=x<12?10.5f:x<18?8.5f:11.5f;
      d.quad({x-.18f,13,37},{x+.18f,13,37},{x+.18f,y,37},{x-.18f,y,37},0x655e2a);
      d.line({x-.12f,y,36.97f},{x-.12f,13,36.97f},Gold,8);
      for(float h=y+.35f;h<13;h+=1.4f)
        d.line({x-.23f,h,36.95f},{x+.23f,h,36.95f},Lime,7);
    }
    d.line({11,12.45f,35},{21,12.45f,35},Lime,d.active?13:7,2);
  }

  // The stranded pressure sphere is rolled onto one side in a cradle.
  // Its equatorial seam and external bands lean with the vessel.
  if(d.near({16,2.65f,30},24)){
    auto hull=[](float a,float h,float radius){
      float u=2.1f*std::cos(a)*radius,v=h*1.53f;
      return Vec{16+.95f*u+.31f*v,2.66f+.95f*v-.31f*u,
                 30.f+1.08f*std::sin(a)*radius};
    };
    int n=close?12:8;
    for(int i=0;i<n;++i){
      float a=tau*i/n,A=tau*(i+1)/n;
      auto point=[&](float angle,int j,float scale){
        float phi=(j-3)*tau/12;
        return hull(angle,std::sin(phi)*scale,std::cos(phi)*scale);
      };
      for(int j=0;j<6;++j){
        unsigned c=j<2?0x24282b:j>4?0x8c8267:((i+j)%3==0?0x5b5b53:0x444949);
        d.quad(point(a,j,1),point(A,j,1),point(A,j+1,1),point(a,j+1,1),c);
        if(!(i&1))d.line(point(a,j,1.02f),point(a,j+1,1.02f),Gold,6);
        if(j==3 && (i<3*n/4-1||i>3*n/4))
          d.line(point(a,j,1.025f),point(A,j,1.025f),Ice,7);
      }
    }
    for(float x:{13.9f,18.1f}){
      d.line({x,1.12f,28.92f},{x,2.1f,28.92f},Amber,9,2);
      d.line({x,2.1f,28.92f},{16,4.26f,29.9f},Gold,5);
    }
    d.line({16,4.26f,29.9f},{12,4.6f,33.6f},Gold,7,2);
    // Recessed deadlight on the pressure hull and an off-centre dog.
    auto port=[](float angle,float r,float z){
      return Vec{15.8f+std::cos(angle)*r,2.7f+std::sin(angle)*r,z};
    };
    for(int i=0;i<n;++i){
      float a=tau*i/n,A=tau*(i+1)/n;
      d.quad(port(a,.79f,29.13f),port(A,.79f,29.13f),port(A,.64f,28.84f),
             port(a,.64f,28.84f),i<n/2?0x998263:0x735540);
      d.tri(port(a,.64f,28.86f),port(A,.64f,28.86f),{15.8f,2.70f,28.86f},0x1b2c38);
      d.line(port(a,.61f,28.83f),port(A,.61f,28.83f),Gold,8);
      if(i<n/4)d.line(port(a,.49f,28.82f),port(A,.49f,28.82f),Ice,8);
    }
    d.line({15.11f,2.66f,28.82f},{15.31f,2.92f,28.82f},Amber,10,2);
  }
  if(!d.active && d.near({16,2.5f,34},18)){
    for(int side:{-1,1}){
      float x=16+side*.12f,X=16+side*2.87f;
      d.quad({x,1,33.9f},{X,1,33.9f},{X,3.89f,33.9f},{x,3.89f,33.9f},0x393a3e);
      for(int j=0;j<6;++j){
        float k=x+side*(.11f+j*.4f);
        d.line({k,1.14f,33.86f},{k+side*.25f,1.48f,33.86f},Amber,12,2);
      }
      d.line({x,1,33.85f},{x,3.9f,33.85f},Ice,5);
      d.line({x,2.14f,33.85f},{x+side*.38f,2.14f,33.85f},Gold,10,2);
    }
  }

  // Crossings over the dry dock. Two cable heights, amber top rails and
  // stanchions mark the walkable rim even when viewed from below.
  auto rail=[&](float x,float y,float z,float X,float Z,int n){
    if(!d.near({(x+X)*.5f,y,(z+Z)*.5f},26))return;
    d.line({x,y+.91f,z},{X,y+.91f,Z},Gold,8);
    if(!close)return;
    d.line({x,y+.47f,z},{X,y+.47f,Z},Gold,4);
    for(int i=0;i<=n;++i){
      float x0=x+(X-x)*i/n,z0=z+(Z-z)*i/n;
      d.line({x0,y,z0},{x0,y+.91f,z0},Gold,6);
    }
  };
  rail(9,5,18.94f,23,18.94f,7);
  for(float z:{3.06f,4.94f})rail(8,9,z,24,z,8);
  for(float z:{14.06f,16.94f})rail(9,13,z,23,z,7);
  rail(8,9,45.94f,24,45.94f,8);
  rail(8,13,43.94f,24,43.94f,8);
  for(int side:{-1,1}){
    float x=16+side*7.06f;
    rail(x,5,19,x,31,6);
    rail(x+side,9,7,x+side,31,10);
    rail(x,13,10,x,14,2);
    rail(x,13,17,x,31,6);
    // Open gussets under the suspended inspection walk.
    for(int z:{20,25,30})for(float y:{4.f,8.f,12.f}){
      float X=x+side*3.f;
      if(!d.near({x,y,float(z)},23))continue;
      float edge=x+side*(y==8?1.f:0.f);
      Vec a{edge,y,z+.14f},b{X,y-1.54f,z+.14f};
      d.quad(a,b,{X,y-1.85f,z+.14f},{edge+side*.25f,y-.32f,z+.14f},0x584334);
      d.line(a,b,Gold,5);
    }
    // Two entry desks face the arriving player. One display traces
    // pressure, the adjacent lamps repeat the state of the valve.
    if(d.near({16,5,8},16)){
      float L=side<0?9.f:21.f,Z=side<0?8.96f:10.96f;
      d.quad({L+.1f,6.10f,Z},{L+1.9f,6.10f,Z},{L+1.9f,6.90f,Z},{L+.1f,6.90f,Z},0x08191c);
      for(int i=0;i<14;++i){
        auto trace=[&](int j){
          float oscillation=d.active?.19f:.03f;
          return Vec{L+.19f+j*.115f,6.48f+oscillation*std::sin(j*.98f-8*t),Z-.03f};
        };
        d.line(trace(i),trace(i+1),status,10);
      }
      d.line({L+.10f,5.76f,Z-1},{L+1.9f,5.76f,Z-1},Gold,7);
      for(int j=0;j<4;++j){
        float X=L+.2f+j*.3f;
        d.line({X,5.59f,Z-1},{X+.15f,5.59f,Z-1},j==3?status:Ice,8,2);
      }
    }
    d.line({16+side*3.90f,5.02f,6},{16+side*3.90f,5.02f,18.9f},Gold,6);
  }

  // A technician in a pressure suit, a bank of sample vials and the
  // backlit instrument rack behind them. The figures stand inside the
  // recessed bays. Pale benches separate them from the yellow chamber.
  auto lab=[&](int side,int deck,int start){
    float x=side<0?3.43f:28.57f,y=float(deck),z=start+3.f;
    if(!d.near({x,y+1,z},close?15.5f:10.f))return;
    float sill=x-side*1.61f;
    d.line({sill,y+1.96f,z-1.85f},{sill,y+1.96f,z+1.85f},Ice,8);
    d.line({sill,y+1.04f,z-1},{sill,y+1.04f,z+1},Gold,5);
    if(!close)return;
    int pose=(deck+start+(side==1?2:0))%3;
    float person=z+(pose-1)*.57f;
    auto suit=[&](float u,float v){return Vec{x,y+v,person+u};};
    auto patch=[&](float l,float r,float b,float t,unsigned c){
      d.quad(suit(l,b),suit(r,b),suit(r,t),suit(l,t),c);
    };
    for(float handle:{-.49f,.49f})
      d.line({sill,y+.73f,z+handle-.2f},{sill,y+.73f,z+handle+.2f},Gold,8);
    d.quad(suit(-.19f,1),suit(.19f,1),suit(.25f,1.42f),suit(-.25f,1.42f),
           pose?0xe4e1ce:0xc18a41);
    patch(-.14f,.14f,1.42f,1.70f,0x684935);
    patch(-.18f,.18f,1.70f,1.79f,0xb9c7cc);
    d.line(suit(-.14f,1.62f),suit(.14f,1.62f),Ice,8,2);
    d.line(suit(-.11f,1.23f),suit(.04f,1.23f),Aqua,10);
    for(float arm:{-1.f,1.f}){
      Vec wrist{x-side*.24f,y+1.04f+(arm>0?.09f:0),person+arm*.36f};
      d.quad(suit(.20f*arm,1.40f),suit(.31f*arm,1.33f),wrist,
             {wrist.x,wrist.y-.11f,wrist.z-.13f*arm},0x9fa7aa);
    }
    float back=x+side*1.38f;
    for(int k=0;k<7;++k){
      float Z=z-1.6f+k*.53f,H=1.28f+(k%3)*.12f;
      d.line({back,y+1,Z},{back,y+H,Z},k%3==0?Gold:Ice,9,2);
      if(d.detail==2)d.line({back,y+H,Z-.08f},{back,y+H,Z+.08f},Amber,6);
    }
    for(int k=0;k<4;++k){
      float Z=z+(pose==2?-1:1)*(.33f+k*.16f);
      d.line({sill+side*.22f,y+1,Z},{sill+side*.22f,y+1.19f+.08f*(k%2),Z},
             k&1?Ice:Gold,10,2);
    }
  };
  for(int side:{-1,1}){
    for(int z:{6,19,27,46})lab(side,5,z);
    for(int z:{10,20,34})lab(side,9,z);
    lab(side,13,side<0?17:23);
    lab(side,1,19);
    lab(side,1,35);
  }
  // Brass rails bracket each carriage. Their clear centres also mark
  // the return side of the lift on the otherwise open upper decks.
  for(int i=0;i<d.w.triggerCount;++i){
    auto h=d.w.triggers[i];
    if(h.kind!=Lift||!d.near(h.pos,18))continue;
    float x=h.pos.x,y=h.pos.y,z=h.pos.z;
    const float railX=x+.49f*std::copysign(1.f,x-16.f);
    for(float s:{-1.f,1.f}){
      float Z=z+s*.43f;
      d.line({railX,y,Z},{railX,y+6.35f,Z},Gold,9);
    }
  }
}
}
