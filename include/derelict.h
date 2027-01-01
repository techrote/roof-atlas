#pragma once
#include "ship.h"

namespace atlas {
// Last Watch. Cut pressure vessels out of one closed hull. Bypasses,
// shutters, shafts and the drops beside the inspection tongue all collide.
inline void derelict(Ship& b){
  b.box(0,0,0,31,19,55,Rock);
  auto tunnel=[&](int x,int y,int z,int X,int Y,int Z){
    b.box(x,y-1,z,X,y-1,Z,Tile);
    b.box(x,y,z,X,Y,Z,Air);
    b.box(x,Y+1,z,X,Y+1,Z,Dark);
  };
  auto pair=[&](int x,int y,int z,int X,int Y,int Z,Material m){
    b.box(x,y,z,X,Y,Z,m);b.box(31-X,y,z,31-x,Y,Z,m);
  };
  // Dock umbilical. Broken skins between pairs of transverse frames.
  tunnel(14,5,2,17,7,11);
  b.box(14,5,1,17,7,1,Rib);
  b.box(15,4,2,16,4,11,Path);
  b.at(Exit,15,5,2);
  for(int z:{3,6,9}){
    pair(13,5,z,13,7,z,Rib);
    b.box(14,8,z,17,8,z,Rib);
  }
  b.box(13,6,7,13,6,8,Air);b.box(12,6,7,12,6,8,Copper);
  b.box(18,6,4,18,6,5,Air);b.box(19,6,4,19,6,5,Brass);

  // Suspended animation. Empty maintenance bays, a skeletal overhead
  // crawlway and a failed cart in the aisle.
  tunnel(9,5,12,22,10,23);
  b.box(15,4,12,16,4,23,Path);
  for(int z:{12,16,20,23})b.box(9,10,z,22,10,z,Rib);
  b.box(14,9,12,17,9,23,Rib);
  b.box(15,9,13,16,9,22,Dark);
  b.box(12,5,17,13,5,18,Copper);
  b.box(19,5,13,19,5,14,Rib);
  b.box(16,5,22,17,5,22,Brass);
  pair(9,5,12,10,8,18,Rib);
  pair(9,8,12,11,8,22,Copper);
  pair(9,9,12,9,9,22,Glass);
  for(int z:{13,16}){
    pair(9,5,z-1,11,8,z-1,Rib);
    pair(10,5,z,10,7,z+1,Dark);
    pair(11,5,z,11,5,z+1,Dark);
  }
  pair(9,5,18,11,8,18,Rib);
  pair(9,5,22,10,7,23,Brass);
  // Low side routes run around the locked pressure door.
  pair(5,4,20,9,4,21,Tile);
  pair(5,5,20,9,6,21,Air);
  pair(5,4,22,6,4,27,Tile);
  pair(5,5,22,6,6,27,Air);
  pair(5,7,20,8,7,21,Rib);
  pair(5,7,22,6,7,27,Rib);
  pair(4,5,22,4,6,23,Copper);
  pair(7,5,25,7,6,26,Brass);
  pair(4,6,25,4,6,26,Air);
  pair(3,6,25,3,6,26,Dark);
  b.box(12,5,24,19,9,24,Rib);
  b.box(14,5,24,17,7,27,Copper);
  if(b.active)tunnel(14,5,24,17,7,27);

  // Drop into the fuel galleries. The drive's iris is mounted on the
  // solid thrust block, beyond the end of the tongue.
  tunnel(4,1,28,27,15,42);
  b.box(4,4,28,27,4,31,Tile);
  b.box(14,4,32,17,4,35,Path);
  b.box(14,3,31,17,3,33,Rib);
  b.box(15,2,30,16,2,31,Copper);
  b.box(9,1,41,22,14,42,Dark);
  b.box(11,14,40,20,15,42,Rib);
  b.box(13,1,38,18,2,40,Rib);
  b.box(14,3,39,17,3,40,Copper);
  b.box(15,1,38,15,2,38,b.active?Power:Brass);
  b.box(15,0,32,16,0,37,Path);
  b.at(Switch,15,1,37);
  pair(4,4,32,7,4,42,Tile);
  pair(8,4,37,9,4,40,Rib);
  pair(4,1,29,4,13,31,Copper);
  pair(4,1,36,4,13,38,Copper);
  pair(5,1,40,7,3,42,Brass);
  pair(8,1,38,9,3,39,Rib);
  pair(7,1,33,8,2,34,Copper);
  pair(9,1,32,10,1,33,Rib);
  pair(10,1,39,11,3,40,Copper);
  pair(11,1,39,11,6,39,Rib);
  pair(4,10,30,6,11,40,Dark);
  for(int z:{31,35,39}){
    pair(4,8,z,5,15,z,Rib);
    pair(5,12,z,8,15,z,Rib);
    b.box(9,14,z,22,15,z,Rib);
    b.box(10,15,z,21,15,z,Copper);
  }
  pair(4,5,42,5,11,42,Rib);
  pair(8,5,42,8,11,42,Rib);
  pair(6,8,42,7,9,42,Brass);
  pair(6,4,43,7,4,43,Tile);
  pair(6,5,43,7,7,43,b.active?Air:Copper);
  for(int x:{8,23})b.at(Lift,x,1,30);

  // Navigator's blister. Two lifts meet the same high observation deck.
  tunnel(4,5,44,27,14,53);
  b.box(9,8,48,22,8,52,Tile);
  b.box(9,5,52,22,7,53,Rib);
  b.box(11,5,49,20,5,50,Rib);
  b.box(13,5,46,18,5,46,Dark);
  b.box(8,9,53,23,9,53,Brass);
  b.box(8,7,54,23,14,54,Dark);
  pair(4,8,44,8,8,52,Tile);
  pair(9,8,44,13,8,46,Tile);
  pair(4,5,47,4,12,52,Copper);
  pair(5,5,49,6,7,53,Rib);
  pair(7,5,53,8,14,53,Rib);
  pair(8,12,48,8,14,53,Copper);
  pair(9,14,48,11,14,53,Rib);
  pair(10,9,50,11,9,50,Rib);
  pair(5,9,50,6,10,52,Brass);
  pair(4,9,44,4,12,46,Rib);
  pair(11,9,44,12,9,44,Dark);
  b.box(14,8,44,17,8,45,Rib);
  for(int x:{6,25})b.at(Lift,x,5,45);
  b.at(Exit,15,9,52);

  // Starboard pressure lock. The inner door is retracted into the bridge
  // wall. The outer door faces forward after a right angle in the shell.
  tunnel(27,9,47,30,11,48);
  tunnel(29,9,49,30,11,52);
  b.box(28,9,49,28,11,52,Rib);
  b.box(29,9,53,30,11,53,Copper);
  b.box(29,8,52,30,8,52,Path);
  b.at(Hatch,29,9,52,3);
}
}
