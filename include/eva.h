#pragma once
#include "ship.h"
namespace atlas {
// Last Watch. Local origin corresponds to (3,0,36) inside. A missing
// support stops magnetic boots, and the arm has real air below.
inline void outerHull(Ship& b){
  b.box(4,4,1,21,14,16,Rock);
  b.box(6,7,17,20,14,17,Dark);
  b.box(5,10,17,5,14,17,Copper);
  b.box(21,9,17,21,14,17,Rib);
  b.box(7,15,4,19,15,14,Rib);
  for(int x:{4,10,16,21})b.box(x,1,2,x+1,3,15,Rib);
  for(int z:{2,6,10,14}){
    b.box(2,5,z,3,13,z+1,Rib);
    b.box(22,6,z,23,12,z+1,Copper);
    b.box(5,15,z,20,16,z,Copper);
  }
  b.box(22,5,10,28,12,15,Rib);
  b.box(25,8,16,27,8,28,Tile);
  b.box(25,9,15,27,11,15,Brass);
  b.at(Hatch,26,9,16,3);
  b.box(2,8,18,5,8,28,Tile);
  b.box(2,8,18,27,8,19,Path);
  b.box(2,8,26,27,8,28,Tile);
  b.box(4,8,27,26,8,27,Path);
  b.box(12,8,28,14,8,37,Path);
  b.box(11,8,36,15,8,39,Rib);
  for(int x:{2,27}){
    b.box(x,4,16,x+1,7,28,Copper);
    b.box(x,9,21,x,10,22,Rib);
    b.box(x,9,25,x,9,25,Brass);
  }
  b.box(12,9,38,14,17,39,Copper);
  b.box(10,12,36,16,12,39,Tile);
  b.box(6,12,36,20,12,37,Path);
  b.box(6,12,30,7,12,37,Rib);
  b.box(19,12,30,20,12,37,Rib);
  b.box(6,12,30,20,12,31,Path);
  for(int x:{6,20}){
    b.box(x,10,38,x,15,39,Rib);
    b.box(x,15,38,x,15,41,Brass);
  }
  b.at(Lift,13,9,37);
}
}
