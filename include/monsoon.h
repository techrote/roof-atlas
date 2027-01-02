#pragma once
#include "canopy.h"

namespace atlas {
namespace monsoonRain {
// The two high lifts land at opposite sides of the missing cable span.
// The exposed root tunnel below the spillway loops back to the west.
struct Kapok {int x,z,h;};
constexpr Kapok grove[]={
  {5,6,16},{23,8,14},{9,11,17},{19,13,16},
  {3,21,15},{18,21,17},{25,22,13},{4,28,17},
  {26,34,17},{6,39,16}
};
}
inline void monsoon(Ship& b){
  b.box(0,0,0,31,0,55,Rock);
  b.box(0,1,0,31,19,1,Rib);b.box(0,1,54,31,19,55,Rib);
  // The buried shell is visible through gaps in the hanging gardens.
  for(int x:{0,29}){
    b.box(x,1,2,x+2,19,53,Dark);
    for(int i=0;i<7;i++){
      int z=2+7*i,h=7+(i*7+x)%9;
      b.box(x,1,z,x+2,h,z+4,Moss);
      b.box(x,h+1,z,x+2,h+1,z+4,Copper);
    }
  }
  b.box(3,18,2,28,19,53,Dark);
  for(int z:{7,18,31,42,50}){
    b.box(3,18,z,28,18,z+2,Glass);
    b.box(3,17,z,28,17,z,Rib);
  }
  // River channel and cleft behind the double fall. Neither exposed
  // water nor crags are walkable. The hollow behind the lip is.
  b.box(13,1,2,17,1,33,Dark);
  b.box(4,1,34,27,12,41,Rock);
  b.box(12,1,34,19,12,34,Moss);
  b.box(9,1,35,22,3,38,Air);
  for(int x:{9,20})b.box(x,1,34,x+2,3,35,Air);
  b.box(3,1,40,28,14,53,Moss);
  b.box(12,13,34,19,13,35,Dark);
  for(auto k:monsoonRain::grove){
    b.box(k.x,1,k.z,k.x+1,k.h,k.z+1,Dark);
    b.box(k.x-1,1,k.z,k.x+2,2,k.z+1,Moss);
    b.box(k.x,1,k.z-1,k.x+1,2,k.z+2,Moss);
  }
  // Survey pontoon and the low fork.
  b.box(12,4,2,19,4,6,Rib);
  b.box(14,4,5,16,4,18,Path);
  b.box(6,4,16,16,4,19,Tile);
  b.box(8,4,17,15,4,17,Brass);
  b.box(7,8,16,9,8,33,Path);
  b.box(6,8,30,10,8,32,Tile);
  b.box(8,9,32,8,10,32,Copper);
  b.box(7,8,25,11,8,27,Brass);
  b.box(20,8,25,25,8,30,Brass);
  b.box(22,8,16,24,8,27,Path);
  if(b.active)b.box(12,8,26,19,8,27,Path);
  // A return lane curls behind the three tallest trees. The short arm
  // on the channel side looks back down the full length of the ravine.
  b.box(21,12,28,24,12,39,Rib);
  b.box(18,12,29,23,12,31,Tile);
  b.box(9,12,36,23,12,38,Path);
  b.box(10,12,27,11,12,36,Tile);
  b.box(9,12,27,11,12,30,Path);
  b.at(Exit,15,5,2);
  b.at(Lift,8,5,18);
  b.at(Lift,12,1,19);
  b.at(Switch,8,9,31);
  b.at(Lift,23,9,29);
}

namespace monsoonRain {
using namespace glasshouse;
// One profile per emergent fan, each frond breaks over its midrib.
// The low leaflets become cutouts on the handheld.
inline void palm(Trim& d,Vec root,float size,int a,int n){
  if(d.inView&&!d.inView(d.context,root,size*1.6f))return;
  const float close=d.sprig?1.f:fold(d.distance2(root),12,21);
  for(int k=0;k<n;k++){
    int j=a+16*k/n;
    float r=size*(1-.06f*((k*5+a)&3)),rise=(.26f+.075f*((a+k)&3))*r;
    Vec center=rim(root,j,.49f*r,rise);
    Vec tip=rim(root,j,r,rise-.43f*r);
    Vec side=rim(center,j+4,.23f*r,-.08f*r);
    Vec other=rim(center,j-4,.17f*r,-.11f*r);
    // Flatten the crease continuously before merging far browser leaflets.
    // The silhouette keeps both lobes. The CYD already has the cutout path.
    Vec half=toward(root,tip,.5f);
    side=toward(rim(half,j+4,.23f*r,0),side,close);
    other=toward(rim(half,j-4,.17f*r,0),other,close);
    if(close==0)d.quad(root,side,tip,other,blade(k+a+2));
    else {d.tri(root,side,tip,blade(k+a+2));d.tri(root,tip,other,blade(k+a));}
    if((k==0||k==2)&&d.near(root,10)){
      d.line(root,center,Lime,3);
      d.line(center,tip,Lime,3);
    }
  }
}
inline void garland(Trim& d,Vec p,int seed,float drop){
  Vec finish=rim(p,seed,.18f,-drop);
  if(d.sprig){clump(d,p,finish,.76f,10,seed);return;}
  d.line(p,finish,Lime,3);
  const float foldBack=fold(d.distance2(p),13,19);
  for(int j=0;j<5;j++){
    if((j&1)&&foldBack==0)continue;
    Vec a=toward(p,finish,j*.18f);
    d.tri(a,rim(a,seed+j*6,.36f*((j&1)?foldBack:1.f),-.16f),v(a,0,-.34f,0),blade(seed+j));
  }
}
inline void blossom(Trim& d,Vec p,int seed,float h){
  Vec stem=rim(p,seed,.21f*h,.4f*h),tip=v(stem,0,.58f*h,0);
  d.line(p,stem,Lime,4);
  if(d.sprig){clump(d,tip,stem,.65f*h,3,seed);return;}
  d.tri(stem,tip,rim(stem,seed,.29f*h,.34f*h),0xf84f22);
  d.tri(toward(stem,tip,.32f),tip,rim(stem,seed+8,.26f*h,.45f*h),0xffb92a);
}
inline void kapok(Trim& d,Kapok k){
  const Vec trunk={k.x+1.f,0,k.z+1.f};
  if(d.inView&&!d.inView(d.context,v(trunk,0,9,0),11))return;
  const Vec crown=v(trunk,0,k.h+.98f,0);
  const int seed=k.z+k.x;
  // Slab roots and long spiralling lianas mask the square steel spine.
  for(int i=0;i<4;i++){
    const int a=i*4;
    auto at=[&](float r,float y){return rim(trunk,a,r,y);};
    Vec tip=at(2.23f,1.02f);
    Vec mid=at(1.51f,3.3f),shoulder=at(1.01f,6.7f);
    d.tri(shoulder,mid,rim(mid,a+4,.53f,-1.04f),0x66412c);
    d.tri(mid,tip,rim(mid,a+4,.53f,-1.04f),0x353720);
    d.tri(mid,tip,rim(mid,a-4,.49f,-1.3f),0x483728);
    // Taper the bole over the square collision core in three flutes.
    // The outer corners meet at the adjoining face, with no coplanar decals.
    auto bark=[&](float h,float s,float lift){return rim(at(1.01f+lift,h),a+4,s,0);};
    Vec u=bark(2.4f,-1.01f,0),U=bark(k.h+1.f,-1.01f,0);
    Vec m=bark(2.4f,-.59f,.21f),M=bark(k.h+1.f,-.16f,.13f);
    Vec n=bark(2.4f,.12f,.36f),N=bark(k.h+1.f,.65f,.19f);
    Vec e=bark(2.4f,1.01f,0),E=bark(k.h+1.f,1.01f,0);
    d.quad(u,m,M,U,0x332a21);
    d.quad(m,n,N,M,0x725036);
    d.quad(n,e,E,N,0x4f3223);
    d.line(n,N,Amber,3);
    d.line(mid,shoulder,Lime,4,2);
    Vec vine=bark(k.h-.31f,.13f,.4f),fall=bark(8.6f,-.62f,.36f);
    d.tri(vine,fall,bark(9.16f,-.21f,.49f),0x5a8438);
    garland(d,fall,seed+i,4.06f);
    Vec start=rim(trunk,a+2,1.36f,k.h-2.5f);
    Vec out=rim(start,a,3.6f+.33f*i,1.35f);
    bough(d,start,out,.71f,.25f);
    palm(d,out,3.4f,seed+i,4);
    garland(d,out,seed+i,2.3f+.94f*i);
    Vec p=at(1.04f,3.5f+2.69f*((seed+i)&3));
    if(d.inView&&!d.inView(d.context,p,2.6f))continue;
    if(d.sprig)clump(d,v(p,0,1.2f,0),v(p,0,-1.4f,0),2.3f,9,i);
    else palm(d,p,1.7f,seed+i,4);
    blossom(d,p,seed+i,1.26f);
  }
  palm(d,crown,4.2f,seed,7);
}
inline void banks(Trim& d){
  // Fern shelves on the banks, with orange bird-of-paradise spikes
  // showing where the old tramway emerges from the leaves.
  for(int s:{-1,1})for(int i=0;i<15;i++){
    const int a=7*i+s;
    Vec p{15.5f+s*(3.4f+.38f*(i%3)),1.01f,3.2f+2.12f*i};
    if(!d.visible(p,3,26)||(i>=6&&i<=9&&s<0))continue;
    float r=2.2f-.13f*(i%4);
    if(d.sprig)clump(d,v(p,0,r,0),p,2.4f*r,17,a);
    else palm(d,v(p,0,.55f*r,0),r,a,5);
    if(i%3==0)blossom(d,p,a,2.3f);
  }
  for(int i=0;i<16;i++){
    const int side=i&1?1:-1;
    Vec p{15.5f+side*1.68f,4.91f,5.6f+i*.71f};
    if(!d.visible(p,2,28))continue;
    taro(d,p,i%4*2+4,1.f+.27f*(i%3),i);
    if((i%4)<2)feather(d,p,i*5,1.47f,.67f,i);
    if(i%3==1)blossom(d,p,side*2,1.21f);
  }
  for(int i=0;i<14;i++){
    Vec p{i%2?6.9f:25.f,8.87f,17.f+1.05f*i};
    if(!d.visible(p,3,28))continue;
    palm(d,p,1.6f,i,5);garland(d,p,i,1.43f+i%3);
    if(i%3==2)blossom(d,p,i,1.52f);
  }
  for(int s:{-1,1})for(int i=0;i<10;i++){
    Vec p{15.5f+s*(12.82f-i%3*.72f),15.f-(i*7%9),4.5f+3.4f*i};
    if(!d.visible(p,4,30))continue;
    d.line(v(p,s*2.f,2,0),p,Amber,4,2);
    if(d.sprig)clump(d,p,v(p,0,-4,0),4.f,9,i);
    else palm(d,p,3.9f,i,6);
    garland(d,p,i,4.22f);
  }
}

inline void torrent(Trim& d,int fx){
  if(d.inView&&!d.inView(d.context,{16,7,33},9))return;
  // The lip splits around a dry pier. Streaks run from the upper weir
  // to the foot of the cascade. White fans spill into the river below.
  constexpr unsigned water[]={0x80e8e3,0x339e9e,0x35808e,0xd8ffef,0x58c6c6};
  for(int j=0;j<14;j++){
    float x=12.35f+j*.46f+(j>=9?.71f:0.f),z=33.7f-.16f*(j%3);
    float Z=z-1.8f-.28f*(j%2);
    Vec a{x,14.06f,z},b{x+.47f,14.06f,z},c{x+.47f,2.04f,Z},e{x,2.04f,Z};
    d.quad(a,b,c,e,water[j%5]);
    d.tri(e,c,{x-.36f,2.16f,Z-1.24f},0xaafff5);
    if(fx)for(int k=0;k<3;k++){
      float t=(k+((d.w.tick+j*13)%32)/32.f)/3.2f;
      d.line(v(toward(a,e,t),.14f,0,-.04f),v(toward(a,e,t+.06f),.14f,0,-.04f),Ice,9,2);
    }
  }
  for(int i=0;i<20;i++){
    float x=12.42f+.36f*i;
    garland(d,{x,14.18f,33.28f},i,.35f+(i*7%4)*.50f);
  }
}
inline void river(Trim& d){
  for(int i=0;i<16;i++){
    float z=2.f+i*2.f;
    d.quad({13,2.02f,z},{18,2.02f,z},{18,2.02f,z+2},{13,2.02f,z+2},i&1?0x0b504a:0x115b55);
    for(int j=0;j<4;j++){
      Vec p{13.32f+.56f*((i+j*5)%7),2.06f,z+j*.52f};
      d.tri(p,v(p,.81f,0,-.08f),v(p,.22f,0,.21f),j%2?0x72bba1:0x398780);
    }
  }
  // Bioluminescent spores in the crawl beneath the weir.
  if(d.w.z>25)for(int i=0;i<18;i++){
    Vec p{9.27f+.72f*i,3.95f,35.2f+(i*7%5)*.65f};
    Vec bell=v(p,0,-.3f-(i%4)*.31f,0);
    d.line(p,bell,Aqua,7,2);
    d.tri(v(bell,-.18f,-.15f,0),bell,v(bell,.18f,-.15f,0),0x87edd7);
  }
}
inline void cableway(Trim& d){
  // Bridge leaves hang down below the winch in the broken state. The
  // physical deck replaces them when the flywheel hauls them up.
  for(float z:{26.04f,27.96f}){
    for(float x:{11.92f,20.08f})d.line({x,9,z},{x,12.1f,z},Amber,10,3);
    d.line({11.92f,12.1f,z},{16,10.62f,z},Gold,7,2);
    d.line({20.08f,12.1f,z},{16,10.62f,z},Gold,7,2);
    for(int i=0;i<8;i++){
      float x=12.5f+i;
      if(d.active){
        d.line({x,9,z},{x,10.62f+std::abs(x-16)*.361f,z},Aqua,6);
        d.line({x,9.03f,z},{x,9.03f,27},Gold,5);
      }else{
        float edge=x<16?12:20,y=4.6f+std::abs(x-16);
        d.quad({edge,y,z},{edge,y+.88f,z},{edge,y+.88f,27},{edge,y,27},i%2?0x642d13:0xbd7038);
      }
    }
  }
  for(int i=0;i<5;i++){
    Vec p{8.5f,9.03f,20.f+i*2.3f};
    for(float s:{-.31f,.31f})d.line(v(p,s,0,-.2f),v(p,0,0,.24f),Amber,11,2);
  }
  for(int i=0;i<3;i++){
    Vec p{10.5f+i*1.6f,5.03f,17.55f};
    for(float s:{-.31f,.31f})d.line(v(p,.22f,0,s),v(p,-.24f,0,0),Amber,11,2);
  }
  // Rope lashings and staggered slats survive along the bridge margins.
  for(int i=0;i<20;i++){
    const float z=5.37f+.53f*i;
    float left=14.06f+.11f*(i%4),right=16.94f-.09f*(i%3);
    d.quad({left,5.017f,z},{right,5.017f,z},{right,5.017f,z+.09f},{left,5.017f,z+.09f},
           i%3?0x603c20:0x906935);
  }
  for(float x:{14.03f,16.97f}){
    for(int j=0;j<6;j++){
      float z=5.61f+2.f*j;
      d.line({x,4.84f,z},{x,5.58f,z},Amber,6,2);
      d.line({x,5.58f,z},{x,5.58f,z+2},Gold,5);
      d.line({x,5.46f,z},{x,5.1f,z+1},Amber,6);
      d.line({x,5.1f,z+1},{x,5.46f,z+2},Amber,6);
      garland(d,{x,4.78f,z},j,1.6f);
    }
  }
}
} // namespace monsoonRain

// Keep the last two trees at the far end in the same ordered
// suffix as the banks. The handheld can generate this suffix in parallel.
inline constexpr int kapoks=sizeof(monsoonRain::grove)/sizeof(monsoonRain::grove[0]);
inline void monsoonBanks(Trim& d){
  using namespace monsoonRain;
  for(int i=kapoks-2;i<kapoks;++i)kapok(d,grove[i]);
  banks(d);
}
inline void monsoonDetail(Trim& d,int fx,bool deferBanks=false){
  using namespace monsoonRain;
  cableway(d);torrent(d,fx);river(d);
  for(int i=0;i<kapoks-2;++i)kapok(d,grove[i]);
  if(!deferBanks)monsoonBanks(d);
}
} // namespace atlas
