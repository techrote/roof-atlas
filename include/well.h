#pragma once
#include "ship.h"

namespace atlas {
inline void well(Ship& b){
  // A sail for a ship that will never feel the wind. The two banks share
  // a crane rail. Keep the middle of the black chamber open for sightlines.
  b.box(0,0,0,31,0,55,Path);b.box(0,19,0,31,19,55,Dark);
  for(int z:{0,54})b.box(0,1,z,31,18,z+1,Rib);
  for(int z:{1,53}){
    b.box(13,5,z,18,8,z,Brass);b.box(14,5,z,17,7,z,Dark);
  }
  b.box(1,4,2,30,4,14,Tile);
  b.box(1,4,39,30,4,53,Tile);
  b.box(14,4,2,17,4,14,Path);b.box(14,4,39,17,4,53,Path);
  for(int side:{0,1}){
    auto X=[&](int i){return side?31-i:i;};
    auto run=[&](int x,int y,int z,int a,int h,int k,Material m){
      b.box(X(side?a:x),y,z,X(side?x:a),h,k,m);
    };
    run(0,1,2,0,18,53,Dark);
    run(1,4,13,7,4,40,Path);
    run(1,8,8,6,8,46,Tile);
    run(2,12,11,5,12,43,Rib);
    run(6,17,7,7,18,47,Rib);
    for(int z:{9,19,34,44}){
      run(7,1,z,7,17,z+1,Rib);run(7,1,z,7,3,z,Copper);
      run(7,13,z,7,16,z,Dark);run(7,17,z,8,17,z+1,Brass);
      if(z==19)run(7,9,z,7,11,z+1,Air);
      run(7,8,z,11,8,z+1,Path);
      run(8,7,z,9,7,z+1,Brass);
    }
    // Ceramic equipment bays and pass-through lab doors. Each bay has a
    // real interior behind the jamb. The floor below holds twin presses.
    for(int z:{4,12,22,29,38,46}){
      run(1,5,z,4,7,z,Tile);run(4,5,z+1,4,7,z+1,Rib);
      run(1,7,z,4,7,z+4,Tile);run(1,5,z+1,1,5,z+4,Tile);
      run(1,6,z+1,1,6,z+4,Glass);run(2,5,z+3,2,5,z+4,Path);
      run(2,1,z,3,3,z+2,Copper);run(4,1,z,4,1,z+2,Rib);
      run(4,3,z,4,3,z+2,Brass);run(3,2,z+1,3,2,z+1,Dormant);
    }
    run(6,4,15,11,4,17,Tile);run(6,4,36,11,4,38,Tile);
    // Light-tight interferometer corridor. Its central slit looks across
    // the prototype; at either end a doorway opens onto a sampling pier.
    run(6,9,21,6,12,32,Dark);
    run(6,10,24,6,10,29,Air);
    run(1,9,21,1,12,32,Glass);
    run(1,12,21,6,12,32,Dark);
    run(6,12,23,10,12,25,Path);
  }
  b.box(5,8,10,26,8,11,Path);b.box(6,8,44,25,8,45,Path);
  b.box(4,12,40,27,12,42,Path);
  b.box(5,12,12,26,12,13,Rib);
  b.box(8,17,26,23,17,28,Rib);b.box(11,18,27,20,18,27,Brass);
  b.box(14,16,26,17,16,28,Copper);b.box(15,15,27,16,15,27,Tile);
  // Black backing behind the instrument. Access to the other side on
  // both shoulders, plus direct passage under the suspended shutters.
  b.box(10,5,42,21,16,43,Dark);b.box(11,5,41,11,15,41,Rib);
  b.box(20,5,41,20,15,41,Rib);b.box(12,12,40,19,12,43,Path);
  b.box(13,13,42,18,15,42,Air);
  b.box(13,5,41,18,7,43,Air);
  b.box(13,8,41,18,8,41,Tile);
  // Foundation, induction stove and bronze clamps.
  b.box(12,1,24,19,1,30,Rib);b.box(13,2,25,18,2,29,Dark);
  for(int x:{12,19})for(int z:{24,30}){
    b.box(x,2,z,x,2,z,Copper);b.box(x,3,z,x,3,z,Brass);
  }
  for(int x:{10,21})for(int z:{7,14,36,47}){
    b.box(x,1,z,x+1,2,z+1,Copper);b.box(x,3,z,x+1,3,z+1,Brass);
    b.box(x,2,z,x+1,2,z,Dormant);
  }
  b.box(15,1,22,16,1,22,b.active?Power:Dormant);
  if(b.active)b.box(11,8,19,20,8,20,Path);
  b.at(Switch,15,1,21);
  b.at(Hatch,15,5,2,0);b.at(Hatch,15,5,52,1);b.at(Hatch,15,13,42,2);
  b.at(Lift,6,1,12);b.at(Lift,25,1,40);
  b.at(Lift,25,5,16);b.at(Lift,6,5,36);
  b.at(Lift,4,9,32);b.at(Lift,27,9,15);
}

inline void wellDetail(Trim& d){
  // Six helical, hollow vanes rigged to the spindle, not a camera-facing
  // sprite. Alternating folds catch the light of the east inspection lamp.
  const float phase=d.active?float((d.w.tick/6)%360)*.017453293f:0.f;
  auto spoke=[](float t,float y,float r){return Vec{16+r*std::cos(t),y,27.5f+r*std::sin(t)};};
  for(int i=0;i<12;i++){
    const float a=i*.52359878f,c=(i+1)*.52359878f;
    for(int k=0;k<4;++k){
      float y=3.04f+k*.28f, r=3.2f-.48f*k;
      auto p=spoke(a,y,r),q=spoke(c,y,r),l=spoke(a,y+.28f,r-.45f),h=spoke(c,y+.28f,r-.45f);
      d.quad(p,q,h,l,k==1?0xc08541:k==3?0x899aa5:0x263342);
      if(k==0||k==3)d.line(p,q,d.active?Ice:Amber,8,2);
    }
    d.quad(spoke(a,4,.41f),spoke(c,4,.41f),spoke(c,15,.41f),spoke(a,15,.41f),i%3?0xd29a54:0x392622);
    for(int k=0;k<4;++k){
      float y=4.5f+k*3.25f;
      d.line(spoke(a,y,.8f),spoke(c,y,.8f),Gold,8,2);
    }
  }
  for(int i=0;i<6;i++){
    float t=phase+i*1.04719755f;
    for(int n=0;n<3;n++){
      float h=4.5f+n*3.25f,a=t+n*.45f;
      Vec root=spoke(a,h,.68f),toe=spoke(a+.22f,h+.75f,2.5f),peak=spoke(a+.72f,h+3.72f,2.95f);
      Vec head=spoke(a+.45f,h+3.25f,.68f),knuckle=spoke(a+.26f,h+2.4f,2.1f);
      d.tri(root,toe,knuckle,i%2?0x738497:0x465362);
      d.tri(root,knuckle,head,i%2?0x212632:0x99a7b0);
      d.tri(toe,peak,knuckle,i%3?0xc9d4db:0x8c9fad);
      d.tri(peak,head,knuckle,i%2?0xfcf7e3:0xb6c0cd);
      d.line(root,head,Amber,12,2);d.line(toe,peak,Ice,7);d.line(peak,head,Ice,9);
      d.line(root,toe,Gold,8);
      if(d.detail&&d.near(toe,19))d.line(toe,head,Amber,4);
      if(n==2)d.line(peak,{16,15.5f,27.5f},Gold,7);
    }
  }
  // Service railing, articulated welders, slit optics and work lights.
  for(float sign:{-1.f,1.f}){
    auto X=[&](float u){return 16+sign*u;};
    for(float z:{19.f,34.f}){
      for(float j:{.42f,.88f})d.line({X(4),9+j,z},{X(8),9+j,z},Gold,9);
      for(float u:{4.f,6.f,8.f})d.line({X(u),9,z},{X(u),9.94f,z},Ice,6,2);
      for(float k:{.12f,.28f})d.line({X(4),9-k,z-.025f},{X(8),9-k,z-.025f},Ice,8);
    }
    for(float z:{4.f,12.f,22.f,29.f,38.f,46.f}){
      d.line({X(13),6.93f,z+.5f},{X(13),6.93f,z+4.5f},Ice,14,3);
      d.line({X(11.95f),7.85f,z},{X(11.95f),7.85f,z+4.75f},Ice,10,2);
      d.line({X(11.94f),2.93f,z},{X(11.94f),2.93f,z+3},Amber,14,3);
      for(int k=0;k<5;k++)d.line({X(13.9f),6.12f,z+k*.68f+1.1f},{X(13.9f),6.55f,z+k*.68f+1.1f},k==2?Gold:Ice,6,2);
    }
    for(float z:{7.f,14.f,36.f,47.f}){
      Vec p{X(5),3.9f,z+.5f},elbow{X(3.4f),3.42f,z-.28f},wrist{X(4.65f),2.65f,z-.8f};
      d.line(p,elbow,Amber,12,3);d.line(elbow,wrist,Gold,13,3);
      for(float f:{-.15f,.15f})d.line(wrist,{X(4.65f+f),2.22f,z-.9f},Ice,14,2);
    }
    for(int i=0;i<5;i++){
      float z=22.5f+2*i;
      d.line({X(14.95f),9.7f,z},{X(14.95f),11.65f,z},Red,8);
      d.line({X(14.95f),11.65f,z},{X(10.1f),11.65f,z},Ice,6);
    }
    for(float z:{17.f,37.f}){
      d.line({X(8.1f),5.05f,z},{X(8.1f),17,z},Ice,5,2);
      d.line({X(9),16.8f,z},{X(1),16.8f,27.5f},Amber,5);
    }
  }
}
}
