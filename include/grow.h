#pragma once
#include "ship.h"

namespace atlas {
// Grow Ladder. The central flume is also a section through the four decks.
// Wet faces step south by two cells for each cell of fall.
inline void grow(Ship& b) {
  const Material water=b.active?Glass:Dark, valve=b.active?Power:Dormant;
  auto box=[&](int x,int y,int z,int X,int Y,int Z,Material m){b.box(x,y,z,X,Y,Z,m);};
  auto dot=[&](int x,int y,int z,Material m){b.w.set(x,y,z,m);};
  box(0,0,0,31,4,55,Rock);
  box(1,4,1,30,4,54,Tile);
  for(int x:{0,31})box(x,5,0,x,19,55,Rib);
  for(int z:{0,54}){
    box(0,5,z,31,18,z+1,Rock);
    int wall=z?53:2;
    for(int x:{4,10,20,26}){
      box(x,5,wall,x+1,15,wall,Rib);
      box(x,11,wall,x+1,12,wall,Glass);
    }
    box(13,8,wall,18,8,wall,Brass);
    for(int x:{13,18})box(x,5,wall,x,7,wall,Copper);
  }

  // The keeper galleries line both walls. Seed cupboards at waist height,
  // recessed lamps, lights over the wet beds and a high inspection gallery.
  for(int side:{0,1}) {
    auto shelf=[&](int x,int y,int z,int X,int Y,int Z,Material m){
      box(side?31-X:x,y,z,side?31-x:X,Y,Z,m);
    };
    for(int k=0;k<7;++k) {
      int z=4+7*k;
      shelf(1,5,z,2,16,z,Rib);
      shelf(1,5,z+1,1,5,z+5,Copper);
      shelf(1,6,z+2,1,6,z+4,k%2?Glass:Moss);
      shelf(1,7,z+1,2,7,z+5,Brass);
      shelf(1,10,z+1,1,11,z+5,Glass);
      if(k%2==side)shelf(1,10,z+2,1,10,z+4,Dormant);
      shelf(1,15,z+1,1,16,z+5,Moss);
      if(k%2==0)shelf(2,15,z,2,15,z+5,Brass);
    }
    shelf(1,13,3,3,13,51,Path);
    shelf(1,14,3,2,14,51,Dark);
    // Potting stalls and seedling tables flank the entrance and the north door.
    for(int z:{6,45}) {
      shelf(5,5,z,9,5,z+1,Copper);
      shelf(5,5,z+1,8,5,z+1,Moss);
      shelf(4,5,z,4,8,z+2,Rib);
      shelf(9,5,z,9,8,z,Brass);
      shelf(4,8,z,9,8,z+2,Path);
      shelf(6,7,z,7,7,z,Dormant);
    }
  }
  // Reservoir, lily margins and a dry route down each side of the flume.
  box(10,4,9,20,4,18,Glass);
  for(int x:{9,20}) {
    box(x,5,10,x+1,5,12,Moss);
    box(x,5,15,x+1,5,17,Moss);
    box(x,4,19,x+1,4,43,Path);
  }
  for(int x:{12,18}){
    box(x,4,6,x,4,16,Path);
    box(x,5,12,x,5,13,Moss);
    box(x,5,16,x,5,18,Brass);
  }
  box(11,4,8,19,4,8,Brass);
  box(10,4,14,20,4,14,Path);
  for(int k=0;k<8;++k) {
    int z=16+2*k, y=5+k;
    box(13,5,z,17,y,z+1,Rock);
    box(13,y,z,17,y,z+1,k%2?Moss:Brass);
    box(14,y,z,16,y,z+1,k<4?Glass:water);
    if(k>3)box(14,y-1,z,16,y-1,z,Rib);
  }
  box(13,5,22,17,7,23,Air);
  box(13,5,28,17,7,29,Air);
  // Raised cress beds to the west. Cut alternating gaps between the stacks.
  box(2,8,13,8,8,40,Tile);
  box(7,8,19,11,8,34,Path);
  for(int j=0;j<4;++j) {
    int z=13+j*7;
    box(3,5,z,4,7,z+1,Rock);
    box(8,5,z,8,7,z,Copper);
    box(8,5,z+1,9,6,z+3,Moss);
    box(9,5,z+2,10,5,z+4,Rock);
    box(10,5,z+2,10,5,z+3,Moss);
    box(4,9,z,4,9,z+3,Moss);
    box(7,9,z,8,9,z+1,Moss);
    dot(7,7,z+2,Power);
  }
  box(4,8,16,4,8,36,Glass);
  box(5,8,16,6,8,36,Path);

  // The dry wing still carries the weight of the glazed orchid house.
  // Two missing piers and a sealed inspection pit interrupt the arcade.
  box(20,8,14,29,8,40,Rib);
  box(21,8,15,28,8,39,Tile);
  box(24,8,15,26,8,38,Path);
  for(int z:{14,20,26,32,38}) {
    for(int x:{20,29}){
      box(x,5,z,x,7,z,Copper);
      box(x,7,z-1,x,7,z+1,Brass);
      box(x,9,z,x,12,z,Rib);
      dot(x,11,z,Dormant);
    }
    if(z<38){
      box(22,9,z+1,22,9,z+2,Moss);
      box(27,9,z+1,27,9,z+2,Moss);
    }
    if(z!=20&&z!=26)box(20,7,z,29,7,z,Rib);
  }
  box(20,5,20,20,6,20,Air);
  box(20,5,26,20,6,26,Air);
  box(21,5,19,22,5,23,Copper);
  box(22,6,21,22,6,22,Rock);
  box(25,5,26,28,5,27,Dark);
  box(27,6,26,28,6,26,Rock);
  box(22,5,28,23,5,31,Rib);
  box(25,4,19,27,4,22,Dark);
  box(21,6,34,23,6,34,Brass);
  box(21,5,34,21,6,34,Rib);
  box(23,5,34,23,6,34,Rib);
  box(27,5,35,28,5,38,Rock);
  // A split irrigation line drops from the orchard to the orchid troughs.
  for(int x:{21,28}){
    box(x,8,16,x,8,37,water);
    box(x,9,35,x,11,35,b.active?Glass:Copper);
    dot(x,12,35,valve);
  }
  // Cross the lower spillway at the waterline or loop the entire glazed hall.
  box(9,8,22,12,8,23,Path);
  box(18,8,22,20,8,23,Path);
  box(7,8,36,23,8,38,Path);
  box(9,7,36,21,7,36,Brass);
  for(int x:{9,21})box(x,5,36,x,7,38,Rib);
  box(14,8,36,16,8,38,Tile);

  // A hanging orchard wraps a deep central sluice. Pulling the root valve
  // raises the shutter across the seed store, opening a new way out.
  box(5,12,30,21,12,37,Path);
  box(9,12,28,12,12,29,Tile);
  box(18,12,28,20,12,29,Tile);
  box(10,12,38,20,12,44,Tile);
  box(14,12,30,16,12,36,water);
  box(17,12,35,28,12,35,water);
  for(int x:{21,28})dot(x,12,35,valve);
  for(int x:{6,11,19}){
    box(x,13,30,x,18,30,Brass);
    box(x,13,37,x,18,37,Brass);
    box(x,18,30,x,18,37,Rib);
    box(x,13,33,x+1,13,34,Moss);
    box(x,13,34,x,15,34,Copper);
    box(x,16,33,x+1,16,34,Moss);
    box(x,11,30,x+1,11,30,Moss);
    dot(x,10,30,Moss);
  }
  for(int z:{30,37})box(6,18,z,19,18,z,Brass);
  for(int x:{9,21})box(x,13,38,x,17,44,Rib);
  box(9,13,44,21,17,44,Rock);
  box(9,18,38,21,18,44,Brass);
  box(10,13,38,20,17,38,Rib);
  box(13,13,38,17,16,38,b.active?Air:Copper);
  box(13,17,38,17,17,38,valve);
  for(int x:{11,18}){
    box(x,13,40,x+1,13,42,Moss);
    box(x,15,43,x+1,16,43,Glass);
  }
  // Lower branches hang into open light wells. A traveller walking north
  // can pass beneath the cistern and see water feeding the keeper's basin.
  box(5,8,42,8,8,42,Rib);
  for(int x:{7,24}){
    box(x,5,42,x,8,42,Copper);
    box(x,6,42,x,6,42,Dormant);
  }
  box(12,4,38,18,4,46,water);
  box(12,4,41,18,4,42,Path);
  box(14,5,39,16,5,40,Moss);
  box(15,6,40,15,8,40,Copper);
  box(14,8,39,16,8,41,Moss);
  box(15,9,40,16,9,41,Moss);
  // Seed racks on the north gallery and a trough fed from the upper tank.
  for(int x:{5,22}){
    box(x,5,49,x+4,8,49,Rib);
    box(x+1,6,49,x+3,7,49,Glass);
    box(x,5,48,x+4,5,48,Moss);
    box(x,8,48,x+4,8,48,Brass);
    dot(x+2,7,48,Dormant);
  }
  box(17,9,42,17,11,42,b.active?Glass:Copper);
  box(17,5,42,17,8,42,b.active?Glass:Copper);
  box(17,12,36,17,12,43,water);
  for(int z:{7,15,22,29,45,50}){
    box(1,17,z,30,17,z,Rib);
    box(13,17,z,17,17,z,Brass);
    box(13,18,z,17,18,z,Glass);
  }

  // Service hollows under the terraces. Thick buttress roots divide three
  // mushroom rooms. The channel runs beneath the visible fall and splits
  // around the valve so a dry walking loop remains on both sides.
  box(3,1,7,11,3,29,Air);
  box(4,1,19,27,3,36,Air);
  box(9,1,12,20,3,24,Air);
  box(21,1,15,28,3,35,Air);
  box(4,0,8,9,0,28,Dark);
  box(6,0,10,6,0,21,Path);
  box(6,0,21,15,0,21,Path);
  box(15,0,21,15,0,24,Path);
  box(15,0,25,25,0,25,b.active?Glass:Dark);
  box(25,0,26,25,0,33,Path);
  box(13,1,26,17,3,28,Rib);
  box(14,2,26,16,2,26,valve);
  for(int x:{8,11,20,23}){
    int z=(x==8||x==23)?18:28;
    box(x,1,z,x,3,z+2,Copper);
    box(x-1,3,z,x+1,3,z+3,Moss);
    box(x-1,1,z,x+1,1,z+1,Dark);
  }
  for(int x:{4,10,19,26}) {
    box(x,1,31,x,2,32,Rib);
    box(x,3,31,x+1,3,32,Copper);
    dot(x,2,31,Moss);
  }
  for(int z:{11,16,23}){
    box(3,1,z,4,1,z+1,Dark);
    box(9,1,z,10,1,z+1,Rock);
    dot(3,3,z,Power);
    dot(10,3,z,Dormant);
  }
  for(int x:{12,18}){
    box(x,1,15,x+1,1,17,Moss);
    box(x,3,15,x,3,25,Copper);
    dot(x,3,21,Power);
  }
  for(int z:{13,18,24}){
    box(4,3,z,10,3,z,Rib);
    dot(6,3,z,Dormant);
  }
  for(int x:{12,18}){
    box(x,1,23,x,1,25,Dark);
    box(x,1,26,x,3,26,Copper);
    dot(x,2,26,Dormant);
  }
  box(20,1,24,23,2,26,b.active?Air:Copper);
  box(20,3,24,23,3,26,Brass);
  box(21,1,19,21,3,24,Rib);
  box(21,1,26,21,3,32,Rib);
  dot(21,2,24,valve);
  dot(21,2,26,valve);
  b.at(Switch,15,1,24);
  b.at(Hatch,15,5,2,0);
  b.at(Hatch,15,5,52,1);
  b.at(Hatch,15,13,42,2);
  b.at(Lift,6,1,10,0);
  b.at(Lift,25,1,33,1);
  b.at(Lift,6,5,17,2);
  b.at(Lift,25,5,39,4);
  b.at(Lift,8,9,32,5);
}

namespace glasshouse {
inline Vec v(Vec p,float x,float y,float z){return {p.x+x,p.y+y,p.z+z};}
inline Vec rim(Vec p,int j,float radius,float h){
  static constexpr float cosine[]={1,.924f,.707f,.383f,0,-.383f,-.707f,-.924f,
    -1,-.924f,-.707f,-.383f,0,.383f,.707f,.924f};
  return v(p,radius*cosine[j&15],h,radius*cosine[(j-4)&15]);
}

// The leaf blades spread in the horizontal plane. Each one bends from its
// root to a broad shoulder before falling away to an asymmetric point.
inline void leaves(Trim& d,Vec p,float r,int seed,int count,bool rush=false){
  for(int j=0;j<count;++j){
    int a=j*6+seed;
    float h=r*(.57f+.14f*((3*j+seed)%5));
    float arm=r*(rush?.19f:.52f);
    Vec mid=rim(p,a,arm,h*.78f),tip=rim(p,a+1,arm*1.93f,rush?h*1.62f:h*.52f);
    Vec l=rim(mid,a+4,r*(rush?.055f:.2f),0),right=rim(mid,a-4,r*(rush?.05f:.14f),0);
    unsigned shade=j%3==0?0xb6d34c:j%3==1?0x4c9d52:0x307856;
    if(!rush&&d.near(p,9)){
      d.tri(p,l,right,j%3==0?0x639444:0x236644);
      d.tri(l,tip,right,shade);
    } else d.quad(p,l,tip,right,shade);
    if(rush&&!(j%2))d.line(tip,v(tip,0,r*.18f,0),Gold,10,2);
    if(!rush&&d.detail==2&&j%3==0)d.line(mid,tip,Lime,5);
  }
}

inline void bloom(Trim& d,Vec p,float r,bool orange) {
  for(int j=0;j<5;++j){
    int a=j*3;
    Vec l=rim(p,a+2,r*.7f,r*.42f),right=rim(p,a-2,r*.7f,r*.42f);
    d.quad(p,l,rim(p,a,r,r*.9f),right,orange?
           (j%2?0xffb343:0xf07029):(j%2?0xffb4d6:0xe44496));
  }
  d.line(p,v(p,0,r*.75f,0),Gold,15,2);
}

inline void tassels(Trim& d,Vec p,float scale,int n,bool violet){
  // A scalloped curtain of spent flowers and trailing stems.
  for(int j=0;j<n;++j){
    Vec a=v(p,.37f*j,0,.09f*(j%3));
    Vec t=v(a,.13f,(-.63f-.29f*((j*3)%5))*scale,.08f);
    d.line(a,t,Lime,6);
    d.tri(v(a,-.18f,-.1f,0),v(a,.22f,0,0),t,
          violet?(j%2?0xab74c5:0xd6a9ee):(j%2?0xb42439:0xed4770));
    if(d.detail&&d.near(p,11)) {
      Vec m{a.x,(a.y+t.y)*.5f,a.z-.03f};
      d.tri(m,v(m,.28f,.05f,.08f),v(t,-.16f,-.16f,-.07f),violet?0x8550a2:0xd24836);
    }
  }
}

inline void gallery(Trim& d){
  // Glazed barrel vault. The last bay is open for the overhead irrigation main.
  auto arc=[](int i,float z) {
    Vec a=rim({25,12,0},2*i,4.5f,0);
    return Vec{a.x,12+a.z,z};
  };
  for(int i=0;i<4;++i){
    d.quad(arc(i,14),arc(i+1,14),arc(i+1,34),arc(i,34),
           (i==0||i==3)?0x789c91:0xe6d6ac);
    d.line(arc(i,14),arc(i,34),Gold,10);
    for(int j=0;j<=10;j+=d.detail?1:2) {
      float z=14+j*2.f;
      d.line(arc(i,z),arc(i+1,z),j%3==0?Gold:Ice,9);
      if(j%3==0){
        auto lower=[](Vec p){p.y-=.16f;return p;};
        d.quad(arc(i,z),arc(i+1,z),lower(arc(i+1,z)),lower(arc(i,z)),0xa67236);
      }
    }
  }
  for(float x:{20.5f,29.5f}) {
    d.line({x,12,14},{x,12,38},Gold,10);
    d.line({x,10,14},{x,10,38},Amber,8);
  }
  // Arching spikes and broad low leaves alternate along the central aisle.
  for(int i=0;i<8;++i) {
    int sign=i%2?1:-1;
    Vec p{25+2.5f*sign,10,16+6.f*(i/2)};
    if(!d.near(p,18))continue;
    leaves(d,p,1.17f,i,d.detail?6:4);
    Vec elbow=v(p,-sign*.25f,1.28f,0),tip=v(p,-sign*.83f,1.75f,.47f);
    d.line(p,elbow,Lime,9,2);d.line(elbow,tip,Lime,8);
    bloom(d,tip,.47f,(i%3)==1);
    if(d.detail&&d.near(p,10)){
      bloom(d,elbow,.34f,(i%3)==1);
      Vec low=v(p,.41f*sign,.83f,-.44f);
      d.line(p,low,Lime,7);
      bloom(d,low,.35f,(i%3)!=1);
    }
  }
  for(int z:{16,22,28,34}){
    d.line({21,12.83f,float(z)},{29,12.83f,float(z)},Amber,8);
    if(d.near({25,12,float(z)},16)){
      tassels(d,{21.43f,12.84f,float(z)},.73f,6,false);
      tassels(d,{26.71f,12.84f,float(z)},.8f,6,false);
    }
  }
  // The wrecked bay below. Broken slope, a hanging truss and dry seed stalks.
  if(d.w.feet>7||!d.near({24,6,23},13))return;
  d.quad({20,7.93f,18},{23,5.92f,21},{23,5.92f,22},{20,7.93f,20},0x834f37);
  d.quad({27,7.95f,29},{28,7.95f,29},{28,6.85f,26},{27,6.85f,26},0x67473a);
  for(int j=0;j<4;++j) {
    float a=18+.61f*j;
    d.line({20,7.94f,a},{23,5.97f,21+.32f*j},Amber,7);
  }
  // The old lintel has sheared away from the ceiling plate.
  // The debris lands on the two solid planters, clear of the walking path.
  auto beam=[&](Vec a,Vec b) {
    Vec c=v(a,0,.43f,0),e=v(b,0,.43f,0);
    d.quad(a,b,e,c,0x8b5234);
    d.quad(v(a,0,0,.5f),v(b,0,0,.5f),v(e,0,0,.5f),v(c,0,0,.5f),0x6c412e);
    d.quad(a,b,v(b,0,0,.5f),v(a,0,0,.5f),0x493224);
    d.quad(b,e,v(e,0,0,.5f),v(b,0,0,.5f),0xb18b56);
    d.line(a,b,Amber,7);d.line(c,e,Gold,6);
  };
  beam({21,5.98f,19.7f},{23.31f,7.5f,20.53f});
  beam({23.31f,7.5f,20.53f},{24.53f,7.26f,20.39f});
  beam({29,7.51f,19.7f},{26.23f,7.28f,20.43f});
  beam({29,7.52f,25.8f},{26,5.97f,26.1f});
  beam({21,7.25f,25.85f},{24,7,25.88f});
  for(int k=0;k<5;++k) {
    float x=24.26f+k*.07f;
    Vec a{x,7.41f,20.42f};
    d.line(a,v(a,.18f*k,-.32f-.21f*(k%3),-.38f),Amber,7);
  }
  // Bars of the old inspection pit still span the dark sump.
  for(int k=0;k<11;++k) {
    float z=19.11f+.37f*k;
    d.line({25,5.04f,z},{28,5.04f,z},Amber,5);
  }
  for(Vec p: {Vec{22,6,23},Vec{26,6,27},Vec{23,6,30},Vec{28,6,36}}) {
    for(int k=0;k<7;++k) {
      float h=.6f+.17f*((k+int(p.z)*3)%5);
      d.tri(p,rim(p,k*5,.77f,h),rim(p,k*5-2,.43f,.25f),k%2?0xc8924e:0x886233);
      Vec tip=rim(p,5*k,.61f,h*1.26f);
      d.line(p,tip,Amber,6);
      d.line(tip,v(tip,.05f,.19f,.04f),Gold,8,2);
    }
  }
}

// Chestnut caps have a separate underside. The bright rings are the edge
// of the gills and remain visible from the adjacent lower path.
inline void fungus(Trim& d,Vec p,float h,int family){
  static constexpr unsigned bright[]={0x59dfd1,0xff9649,0xd399ff,0xf4ca8a};
  static constexpr unsigned shade[]={0x237a87,0xba4028,0x785195,0xb38357};
  Vec c=v(p,.1f*h,.76f*h,0),crown=v(c,0,.27f*h,0);
  for(int i=0;i<2;++i){
    d.quad(rim(p,i*4,.115f*h,0),rim(c,i*4,.058f*h,0),
           rim(c,i*4+8,.058f*h,0),rim(p,i*4+8,.115f*h,0),0xd7b992);
  }
  const int step=d.detail&&d.near(p,8)?2:4;
  for(int j=0;j<16;j+=step){
    Vec a=rim(c,j,h*.56f,0),b=rim(c,j+step,h*.56f,0);
    d.tri(a,b,crown,j>=8?bright[family]:shade[family]);
    d.tri(a,b,c,shade[family]);
    d.line(a,b,family==0?Aqua:family==2?Violet:Amber,9);
    if(d.detail==2)d.line(a,c,Gold,6);
  }
}

inline void hollows(Trim& d) {
  // Fruiting colonies grow from the sides of the service route.
  static constexpr int sites[][3]={{4,11,0},{10,11,2},{4,16,1},{10,16,0},
    {4,23,2},{10,23,3},{13,16,0},{18,16,1},{12,28,1},{19,28,2},{24,18,3},
    {12,23,1},{18,23,2}};
  for(const auto& t:sites){
    Vec p{t[0]+.04f,2,t[1]+.78f};
    if(!d.near(p,14))continue;
    fungus(d,p,1.23f,t[2]);
    if(d.detail&&d.near(p,9)){
      fungus(d,v(p,.61f,0,.47f),.73f,t[2]);
      fungus(d,v(p,-.27f,0,-.49f),.55f,t[2]);
    }
  }
  // Tapered roots follow wall buttresses up and curl against the ceiling.
  for(int x:{8,11,20,23}){
    Vec p{x+.5f,2,(x==8||x==23)?18.5f:28.5f};
    for(int i=0;i<7;++i) {
      Vec a=rim(p,2*i,.74f,-.07f);
      Vec b=rim(p,2*i-1,.62f,.91f),c=rim(p,2*i+1,1.31f,1.73f);
      Vec e=rim(p,2*i,2.74f+.24f*(i%3),1.99f);
      d.tri(a,b,rim(p,2*i+1,.78f,0),0x774735);
      d.tri(b,c,rim(p,2*i-2,.61f,.8f),0x925b3f);
      d.tri(c,e,rim(p,2*i+2,1.36f,1.74f),0x754c2e);
      d.line(c,e,Amber,5);
    }
  }
  // The oldest roots follow the overhead ribs across the width of the hall
  // and curl down onto the mushroom benches. Split tips hang free.
  auto root=[&](Vec a,Vec b,float thickness){
    Vec low=v(a,0,-thickness,0),tip=v(b,0,-thickness*.76f,0);
    d.quad(a,b,tip,low,0x894b31);
    d.quad(low,tip,v(tip,0,0,.17f),v(low,0,0,.21f),0x50332d);
    d.line(a,b,Amber,4);
  };
  for(int side:{-1,1})for(int j=0;j<5;++j){
    float z=j<3?12.92f+j*5.47f:16.16f+(j-3)*6.87f;
    float x=j<3?7.15f:15.45f;
    float curl=(j*3+side+1)%5*.18f;
    Vec a{x+.18f*side,4.11f,z-.35f},b{x+(1.35f+curl)*side,3.32f-curl*.42f,z+.14f+curl};
    Vec c{x+2.92f*side,2.74f,z},e{x+3.16f*side,2.05f,z-1.61f};
    Vec fork=v(b,-.49f*side,.26f,.31f+curl);
    root(a,fork,.42f);root(fork,b,.31f);root(b,c,.26f);root(c,e,.23f);
    d.tri(fork,v(fork,-.26f,.13f,0),v(fork,.23f*side,.76f,1.15f),0x6f4231);
    d.tri(c,v(c,.27f*side,.09f,.21f),v(c,-.17f*side,-.63f,.19f),0x9c6138);
    d.line(b,v(b,-.18f*side,-.43f,-.14f),Gold,5);
  }
  // The spill line beneath the valve feeds the east bypass once open.
  for(int i=0;i<10;++i){
    float x=15.5f+i;
    d.line({x,1.04f,25.5f},{x+.82f,1.04f,25.5f},d.active?Aqua:Amber,d.active?13:5,2);
  }
  for(int x:{13,17}) {
    for(int j=0;j<6;++j) {
      float y=1.22f+j*.4f;
      d.line({x+.12f,y,25.97f},{x+.88f,y,25.97f},j%2?Gold:Amber,8);
    }
  }
  // The handwheel sits on the wall directly behind the action prompt.
  auto wheel=[](int j,float r){
    Vec a=rim({15.5f,0,0},j,r,0);
    return Vec{a.x,2.46f+a.z,25.87f};
  };
  for(int j=0;j<16;++j) {
    int a=d.active?j+1:j;
    d.quad(wheel(a,.83f),wheel(a+1,.83f),wheel(a+1,.68f),wheel(a,.68f),0xb6763e);
    d.line(wheel(a,.81f),wheel(a+1,.81f),d.active?Aqua:Gold,10);
    if(!(j%4))d.line(wheel(a,0),wheel(a,.74f),Amber,14,2);
  }
  for(int x:{6,14,23})for(int j=0;j<7;++j){
    float z=13+3.15f*j;
    Vec p{x+.23f,3.96f,z};
    d.line(p,v(p,.52f,-.19f,1.51f),Amber,6);
    d.line(v(p,.52f,-.19f,1.51f),v(p,0,0,3.15f),Gold,6);
  }
}

inline void orchard(Trim& d){
  // Fabric between the suspended frames dips in the centre of each sail.
  for(int j=0;j<2;++j) {
    float l=j?11.5f:6.5f,r=j?19.5f:11.5f;
    Vec low{(l+r)*.5f,16.45f,33.6f};
    Vec a{l,18,30},b{r,18,30},c{r,18,37},e{l,18,37};
    d.tri(a,b,low,j?0x397879:0xe2a746);d.tri(b,c,low,j?0x589f92:0xa97137);
    d.tri(c,e,low,j?0x336464:0xcc9749);d.tri(e,a,low,j?0x609e94:0xd38131);
    d.line(a,low,Gold,8);d.line(b,low,Gold,8);
  }
  for(int x:{6,11,19}) {
    Vec p{x+.61f,16.52f,34.11f};
    leaves(d,p,2.f,x,d.detail?9:6);
    for(int j=0;j<8;++j) {
      Vec branch=rim(p,2*j,1.38f,0);
      Vec fruit=v(branch,0,-.31f-.15f*((j+x)%4),0);
      d.line(p,branch,Lime,6);
      d.line(branch,fruit,Lime,7);
      d.quad(v(fruit,-.18f,0,0),v(fruit,0,-.25f,.08f),
             v(fruit,.18f,0,0),v(fruit,0,.23f,-.08f),j%2?0xfbb238:0xd0562b);
    }
    for(int j=0;j<5;++j) {
      float u=x+.27f*j;
      Vec tip{u,10.1f-.4f*(j%3),30.1f};
      d.line({u,12,30.1f},tip,Lime,8);
      if(d.detail)d.tri(tip,v(tip,.29f,.6f,.12f),v(tip,-.14f,.89f,0),0x83b846);
    }
  }
  // Suspended grafts on the ropes above the aisle. These cast a second,
  // lower silhouette under the sails without crossing the footpath.
  if(d.w.feet>10&&d.near({14,15,34},14))for(int x:{9,13,18})for(int z:{31,36}){
    Vec p{x+.23f,15.46f+(x+z)%3*.23f,z+.5f};
    for(int j=0;j<4;++j){
      Vec a=rim(p,j*4,.41f,.28f),b=rim(p,j*4+4,.41f,.28f);
      d.tri(p,a,b,j%2?0xcb6e35:0x9f4931);
      if(j%2==0)d.line(a,v(a,0,1.83f,0),Gold,7);
    }
    leaves(d,v(p,0,.25f,0),.77f,x+z,4);
    for(int i=0;i<2;++i){
      Vec q=v(p,(i?-.3f:.41f),-.41f-.29f*i,0);
      d.line(p,q,Lime,7);
      d.quad(v(q,-.11f,0,0),v(q,0,.14f,.11f),v(q,.14f,0,0),v(q,0,-.22f,-.11f),0xf2a72a);
    }
  }
  if(d.active&&d.near({15,14,41},10)) {
    for(int i=0;i<4;++i) {
      Vec p{i%2?18.87f:11.91f,14,40.68f+1.38f*(i/2)};
      leaves(d,p,1.15f,i,6);
      bloom(d,v(p,0,.68f,0),.69f,false);
    }
  }
}

inline void pools(Trim& d){
  for(int k=0;k<(d.active?8:4);++k){
    float z=16+2.f*k,y=6.f+k;
    for(int i=0;i<3;++i) {
      float x=14.2f+i;
      d.line({x,y+.02f,z+.14f},{x+.6f,y+.02f,z+.14f},Aqua,9);
      d.line({x,y-.95f,z-.18f},{x+.45f,y-.95f,z-.12f},Ice,12,2);
    }
  }
  if(d.near({15,5,12},14))for(int i=0;i<6;++i){
    Vec p{(i%2?17.9f:13.24f)+.26f*(i/2),5.05f,9.76f+1.55f*(i/2)};
    for(int k=0;k<4;++k) {
      d.quad(p,rim(p,k*4,.55f,.01f),rim(p,k*4+2,.59f,.04f),rim(p,k*4+4,.55f,.01f),
             k%2?0x549746:0x6baf4f);
    }
    if(i%3)bloom(d,p,.36f,i==1);
  }
  for(int x:{10,21})for(int z:{11,16}){
    Vec p{float(x),6,z+.4f};
    if(!d.near(p,17))continue;
    leaves(d,p,1.43f,x+z,d.detail?9:5,(z==16)!=(x==10));
    if(d.detail)leaves(d,v(p,.52f,0,.8f),.92f,z,5,true);
  }
  if(d.near({15,6,13},14))for(int x:{12,18})leaves(d,{x+.5f,6,13},1.12f,x,7,true);
  for(int z=13;z<=34;z+=7) {
    Vec p{7.74f,10,z+1.f};
    if(!d.near(p,17))continue;
    leaves(d,p,1.32f,z,7,true);
    leaves(d,{4.5f,10,z+1.4f},1.2f,z,6);
    leaves(d,{9.3f,7,z+2.5f},1.17f,z+3,6);
  }
  // Split leaf palm rooted in the upper lip of the pond.
  Vec base{17.58f,8,20.74f},p{18.57f,11.36f,20.24f};
  d.quad(v(base,-.26f,0,0),v(p,-.16f,0,0),v(p,.16f,0,0),v(base,.32f,0,0),0x92603b);
  d.quad(v(base,0,0,-.3f),v(p,0,0,-.2f),v(p,0,0,.16f),v(base,0,0,.27f),0x623e2b);
  for(int i=0;i<9;++i) {
    int a=i*7;
    float h=.66f+.27f*(i%4);
    Vec mid=rim(p,a,1.46f,h),tip=rim(p,a,2.89f,h-1.75f);
    Vec l=rim(mid,a+4,.4f,0),r=rim(mid,a-4,.4f,0);
    d.quad(p,l,mid,r,i%2?0x3c975b:0x81b84b);
    d.quad(mid,l,tip,r,i%2?0x316e58:0x428749);
    d.line(p,mid,Lime,6);d.line(mid,tip,Lime,5);
  }
}

inline void falls(Trim& d) {
  // Steeper near the foot of each step. The lip, falling sheet and tail
  // share vertices so the path stays continuous from a grazing view.
  for(int k=0;k<(d.active?8:4);++k){
    const float z=16+2.f*k,h=6.f+k;
    d.quad({14,h+.02f,z},{17,h+.02f,z},{17,h+.02f,z+2},{14,h+.02f,z+2},0x376e77);
    for(int i=0;i<6;++i){
      float x=14+.5f*i;
      Vec a{x,h+.02f,z},c{x,h-.18f,z-.16f},e{x,h-.98f,z-.33f};
      d.quad(a,v(a,.5f,0,0),v(c,.5f,0,0),c,i%2?0x93e2d6:0x72c4bf);
      d.quad(c,v(c,.5f,0,0),v(e,.5f,0,0),e,
             (i+k)%3==0?0x43959f:(i+k)%3==1?0x57acb3:0x66b9bd);
      if((i+k)%2==1)d.line(c,e,Ice,6);
    }
  }
  for(int z:{9,15}){
    float s=float(z),end=z==9?14.f:16.f;
    d.quad({13,5.02f,s},{18,5.02f,s},{18,5.02f,end},{13,5.02f,end},0x306d73);
  }
  if(d.near({15,5,11},13))for(int i=0;i<17;++i){
    float x=13.17f+(i*7%17)*.237f,z=9.47f+(i*13%17)*.26f;
    d.line({x,5.05f,z},{x+.29f+.23f*(i%4),5.05f,z+.024f},i%3?Aqua:Ice,4);
  }
  if(d.near({7,7,13},13)){
    tassels(d,{5.03f,8,13},.96f,7,true);
    tassels(d,{7.31f,8,13},.77f,4,true);
  }
}

inline void nursery(Trim& d){
  // Brushes, terracotta pots and propagating trays on the keepers' benches.
  for(int z:{6,45})for(int x:{6,24}){
    if(!d.near({float(x),6,float(z)},15))continue;
    for(int k=0;k<3;++k) {
      Vec a{x+.76f*k,6,z+.45f};
      for(int j=0;j<4;++j){
        d.quad(rim(a,4*j,.2f,0),rim(a,4*j+4,.2f,0),
               rim(a,4*j+4,.32f,.45f),rim(a,4*j,.32f,.45f),j%2?0xa04a29:0xd47a48);
      }
      leaves(d,v(a,0,.45f,0),.52f,x+k,5,k==2);
    }
    Vec a{float(x),6,z+1.14f};
    for(int j=0;j<8;++j)d.line(v(a,j*.35f,0,0),v(a,.35f*j+.16f,.47f,0),Lime,7);
  }
  // Wisteria shelters the keeper's north basin below the seed vault.
  if(!d.near({15.5f,8,40},14))return;
  Vec p{15.5f,8.24f,40.5f};
  for(int j=0;j<8;++j){
    Vec a=rim(p,2*j,1.17f,.52f),c=rim(p,2*j,3.06f,.17f+(j%3)*.47f);
    d.tri(v(p,0,-1.2f,0),a,c,0x7a422e);
    leaves(d,c,1.37f,j,6);
    if(d.detail)tassels(d,v(c,-.58f,0,0),1.1f,4,true);
  }
  if(d.active){
    d.quad({17,12.96f,43.04f},{18,12.96f,43.04f},{18,5.02f,43.04f},
           {17,5.02f,43.04f},0x599fae);
    for(int i=0;i<5;++i){
      float x=17.1f+i*.19f;
      d.line({x,12.96f,43.06f},{x,5.03f,43.06f},i%2?Aqua:Ice,6);
    }
  }
}

inline void rail(Trim& d,float x,float h,float z,int n,bool along){
  auto at=[&](float j,float y) {return Vec{x+(along?0:j),h+y,z+(along?j:0)};};
  for(float f:{.31f,.68f})d.line(at(0,f),at(float(n),f),Gold,8);
  for(int i=0;i<=n;i+=2)d.line(at(float(i),0),at(float(i),.71f),Amber,8);
}
}

inline void growDetail(Trim& d) {
  using namespace glasshouse;
  if(d.w.feet<3){hollows(d);return;}
  if(d.near({15,8,16},26)){pools(d);falls(d);}
  if(d.near({25,10,26},27))gallery(d);
  if(d.near({13,14,35},23))orchard(d);
  nursery(d);
  rail(d,8.9f,9,13,6,true);rail(d,11.9f,9,25,8,true);
  rail(d,20.1f,9,14,8,true);rail(d,20.1f,9,24,10,true);
  rail(d,10,9,36.08f,10,false);
  rail(d,5.1f,13,30,6,true);rail(d,21.9f,13,30,6,true);
}
}
