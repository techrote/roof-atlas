#pragma once
#include "atlas.h"
#include <initializer_list>

namespace atlas {
inline void buildTideworks(World& w){
  // Coordinates are inclusive. The pump galleries are cut into the same
  // foundations as the street. Lift openings connect the floors.
  auto box=[&](int x,int y,int z,int X,int Y,int Z,Material m){
    for(int j=y;j<=Y;++j)for(int k=z;k<=Z;++k)
      for(int i=x;i<=X;++i)w.set(i,j,k,m);
  };
  auto at=[&](Use kind,int x,int y,int z,int id){
    w.triggers[w.triggerCount++]={kind,{x+.5f,float(y),z+.5f},uint8_t(id)};
  };
  const auto live=w.cityPower?Power:Dormant;
  box(0,0,0,31,4,55,Rock);
  box(2,4,2,29,4,49,Tile);
  box(11,4,2,20,4,49,Dark);
  for(int z:{11,32,45})box(11,4,z,20,4,z+1,Path);
  for(int x:{10,21})box(x,4,2,x,4,49,Brass);

  // Stagger the building line. Each window has a real reveal in a wall
  // one cell thick, with an occupied or smoked room behind it.
  auto block=[&](int side,int edge,int z,int end,int top,Material skin){
    const int x=side?31-edge:edge,step=side?1:-1;
    box(side?x:0,5,z,side?31:x,top,end,skin);
    box(side?x:0,top,z,side?31:x,top,end,Rib);
    for(int y=7;y<top;y+=3){
      for(int k=z+1;k+2<end;k+=4){
        box(x,y,k,x,y,k+2,Air);
        box(x+step,y,k,x+step,y,k+2,((k+y+side)%5<2)?Moss:Glass);
      }
    }
    // Drainpipe on the corner and a return of the window band across
    // each short end. Smoke stays in the reveals, light reaches the edge.
    box(x,5,z,x,top-1,z,Copper);
    for(int face:{z,end}){
      int left=side?x+1:x-5;
      if(edge>=6)for(int y=6;y<top-1;y+=3){
        box(left,y,face,left+4,y+1,face,Glass);
        box(left+1+side,y,face,left+2+side,y+1,face,(y+z)%4?Moss:Rib);
      }
    }
  };
  for(int side:{0,1}){
    block(side,8,0,9,side?15:19,Rib);
    block(side,3,10,17,side?18:13,Rock);
    block(side,8,18,28,side?12:17,Rib);
    block(side,4,29,40,12,Rock);
    block(side,8,41,49,side?19:16,Rib);
    box(side?30:0,5,0,side?31:1,14,55,Rock);
  }
  box(0,5,50,31,16,55,Rock);
  box(0,5,0,31,11,1,Rib);
  box(13,5,1,18,8,1,Brass);
  box(14,5,1,17,7,1,Glass);
  box(14,8,1,17,8,1,Power);
  at(Exit,15,5,2,0);
  for(int y:{8,11,14})for(int x=3;x<=27;x+=5){
    box(x,y,50,x+2,y+1,50,Air);
    box(x,y,51,x+2,y+1,51,x==13?Moss:Glass);
  }
  box(13,5,49,18,12,49,Rib);
  box(14,5,49,17,8,51,Air);
  box(14,10,49,17,10,49,live);
  box(19,6,50,22,9,50,Dark);
  // Covered ferry queue behind the northern gate. The queue splits
  // around a central arrival board before the ticket booths.
  box(6,5,51,25,8,53,Air);
  box(6,4,51,25,4,53,Tile);
  box(7,6,54,24,7,54,Glass);
  box(14,5,53,17,7,53,Rib);
  box(15,6,53,16,6,53,live);
  for(int x:{9,12,19,22}){
    box(x,5,52,x,8,52,Brass);
    w.set(x,7,52,Power);
  }
  box(10,17,51,16,19,53,Rib);
  box(11,18,51,14,18,51,Moss);
  for(int x:{19,22})box(x,17,52,x,19,52,Copper);

  // Two sheltered arcades lead out into the first loading court. The
  // stair-step lintels, back walls and awnings all cast real occlusion.
  for(int side:{0,1}){
    auto X=[&](int x){return side?31-x:x;};
    auto sideBox=[&](int x,int y,int z,int a,int b,int c,Material m){
      box(X(side?a:x),y,z,X(side?x:a),b,c,m);
    };
    sideBox(4,5,3,8,7,8,Air);
    sideBox(5,5,9,6,7,9,Air);
    sideBox(3,6,4,3,7,7,Glass);
    sideBox(3,6,5,3,6,6,Moss);
    sideBox(8,8,2,10,8,9,Copper);
    for(int z:{3,8}){
      sideBox(8,5,z,8,7,z,Rib);
      sideBox(8,7,z-1,8,7,z+1,Brass);
    }
    sideBox(7,9,9,9,9,9,Brass);
    sideBox(8,9,8,9,9,8,Rib);
    sideBox(9,9,side?7:5,9,side?13:11,side?7:5,Rib);
    sideBox(9,10,side?7:5,9,side?12:10,side?7:5,side?Dormant:Power);
    sideBox(2,5,11,3,8,16,Rib);
    sideBox(3,6,11,3,7,16,Glass);
    sideBox(3,6,12,3,7,13,Moss);
    sideBox(4,8,10,6,8,16,Brass);
    sideBox(4,5,16,4,7,17,Copper);
    // Angled abutments at the mouth of the covered street.
    sideBox(5,5,17,7,7,17,Rib);
    sideBox(6,5,17,7,6,17,Dark);
    sideBox(5,8,17,9,8,17,Copper);
    sideBox(8,9,18,9,11,18,Rock);
    sideBox(8,10,17,9,10,17,side?Dormant:Power);
    sideBox(3,9,17,3,side?11:16,17,Brass);
    sideBox(6,12,17,7,12,17,Rib);
    // Water mains, a canopy and a loading dock line the northern court.
    sideBox(5,5,30,5,10,30,Copper);
    sideBox(5,9,30,5,9,39,Copper);
    sideBox(5,5,39,5,10,39,Copper);
    sideBox(5,8,32,7,8,38,Rock);
    sideBox(5,5,32,7,5,33,Rib);
    sideBox(6,6,33,7,6,33,Brass);
    sideBox(5,5,38,5,7,38,Brass);
    sideBox(4,6,34,4,7,38,Moss);
    sideBox(8,6,42,8,7,47,Moss);
    sideBox(8,8,41,side?9:10,8,48,Brass);
    sideBox(9,5,48,9,7,48,Rib);
    for(int z:{11,33,43}){
      sideBox(10,5,z,10,7,z,Brass);
      sideBox(10,8,z,11,8,z,Rib);
    }
    for(int z:{8,15,29,40})w.set(X(10),5,z,Dark);
  }
  for(int z=4;z<=48;z+=4)if(z!=12&&z!=32)box(15,4,z,15,4,z+1,Tile);

  // Freight viaduct. The upper span is open to the street on both sides.
  box(2,8,20,29,8,26,Rib);
  box(3,5,20,28,7,26,Air);
  box(3,9,20,28,11,26,Air);
  box(3,8,21,28,8,25,Tile);
  box(3,8,23,28,8,23,Path);
  for(int z:{20,26}){
    box(3,9,z,28,9,z,Brass);
    box(13,9,z,18,9,z,Air);
    for(int x:{8,22}){
      box(x,5,z,x+1,7,z,Rib);
      box(x-1,7,z,x+2,7,z,Brass);
      w.set(x,6,z,live);
    }
    box(10,8,z,21,8,z,Copper);
    box(10,7,z,12,7,z,Rib);
    box(19,7,z,21,7,z,Rib);
    for(int x:{10,21})w.set(x,6,z,Brass);
  }
  for(int x:{4,27}){
    box(x,5,21,x,7,25,Glass);
    box(x,5,23,x,6,23,Air);
  }
  for(int x:{8,23}){
    box(x,7,21,x,7,25,Brass);
    for(int z:{21,25}){
      w.set(x,5,z,Tile);
      w.set(x,6,z,Glass);
    }
  }
  for(int x:{13,18})box(x,8,21,x,8,25,Brass);
  at(Archive,16,9,23,2);

  // Roof gantry. Narrow parapets frame a long sightline back down the road.
  box(21,12,20,29,12,39,Rib);
  box(2,12,30,9,12,39,Rock);
  box(8,12,34,23,12,36,Brass);
  box(6,12,35,25,12,35,Path);
  for(int z:{34,36}){
    box(9,13,z,11,13,z,Rib);
    box(20,13,z,22,13,z,Rib);
  }
  for(int x:{3,6}){
    box(x,13,31,x+1,16,32,Copper);
    box(x,16,31,x+1,16,32,Brass);
    box(x,17,31,x,18,31,Rib);
    w.set(x,19,31,live);
  }
  box(27,13,29,29,15,32,Rock);
  box(27,14,29,27,14,32,Glass);
  box(28,16,30,28,19,30,Copper);
  box(22,13,27,22,13,31,Rib);
  box(3,13,38,7,13,38,Brass);
  at(Archive,16,13,35,1);

  // The buried substation has two entrances and three cross passages.
  box(3,1,11,28,3,40,Air);
  box(3,0,11,28,0,40,Tile);
  box(9,1,11,12,3,20,Rib);
  box(17,1,15,24,3,17,Rock);
  box(17,1,18,19,3,24,Rib);
  box(3,1,24,13,3,26,Rock);
  box(7,1,30,9,3,36,Rib);
  box(13,1,33,18,3,40,Rock);
  box(21,1,23,24,3,32,Rib);
  box(13,1,27,18,3,27,Copper);
  box(15,2,27,17,2,27,live);
  box(13,0,28,18,0,30,Path);
  // Follow the offset run of conduit from the western hoist to the
  // switch. A second pair of pipes descends into the inspection pits.
  box(7,3,11,7,3,22,Copper);
  box(7,3,22,15,3,22,Copper);
  box(15,3,22,15,3,27,Copper);
  box(7,0,13,7,0,22,Dark);
  box(7,0,22,15,0,22,Dark);
  box(15,0,22,15,0,26,Dark);
  for(int x:{5,26})box(x,3,11,x,3,40,Brass);
  for(int z:{15,19,23,28,34,38}){
    box(2,2,z,2,2,z+1,Glass);
    box(29,2,z,29,2,z+1,Moss);
    w.set(5,3,z,live);
    w.set(26,3,z,live);
  }
  for(int z:{15,19}){
    box(4,1,z,4,3,z,Rib);
    box(8,1,z,8,3,z,Rib);
    box(4,3,z,8,3,z,Brass);
    w.set(7,3,z,live);
  }
  for(int x:{12,19}){
    box(x,1,27,x,3,27,Rib);
    box(x,3,28,x,3,32,Copper);
    box(x,1,33,x,3,33,Brass);
    w.set(x,2,33,live);
  }
  box(13,1,33,18,3,33,Dark);
  box(14,0,31,17,0,32,Rib);
  box(15,2,17,16,3,17,Glass);
  box(13,1,17,14,3,17,Rib);
  box(17,1,11,23,1,12,Dark);
  for(int x:{17,20,23}){
    box(x,2,11,x,3,12,Copper);
    w.set(x,2,12,Brass);
  }
  box(7,1,35,9,3,35,Brass);
  box(8,2,36,9,2,36,live);
  box(3,1,40,10,3,40,Rib);
  box(4,2,40,6,2,40,Moss);
  box(4,0,36,6,0,38,Path);
  // Opening the bulkhead makes a direct route from the pumps to the
  // northern street lift. The old bypass stays walkable without power.
  box(21,1,28,24,2,29,w.cityPower?Air:Copper);
  box(21,3,28,24,3,29,Brass);
  box(20,0,28,25,0,29,Path);
  for(int x:{21,24}){
    w.set(x,2,27,live);
    w.set(x,2,30,live);
  }
  at(Switch,16,1,29,0);
  at(Archive,5,1,37,0);

  // Only the bottom landing has a physical floor. World::stand grants
  // support at the upper endpoint without sealing the opening.
  auto lift=[&](int x,int y,int z,int id){
    box(x,y,z,x,y+5,z,Air);
    w.set(x,y-1,z,Path);
    int rail=x<16?x-1:x+1;
    box(rail,y,z,rail,y+6,z,Brass);
    w.set(rail,y+1,z,id==3?live:Power);
    w.set(rail,y+5,z,id==3?live:Power);
    at(Lift,x,y,z,id);
  };
  lift(6,1,13,0);
  lift(25,1,36,1);
  lift(6,5,24,2);
  lift(25,9,23,3);
}
}
