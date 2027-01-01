#pragma once
#include "ship.h"

namespace atlas::salvage {
// The unpressurised return line failed across the first cascade. Two
// half-trusses remain bolted to the header columns. They never form a
// traversable span. All low metal is over solid plant beds or flooded pits.
inline Vec shift(Vec a,float x,float y,float z){return {a.x+x,a.y+y,a.z+z};}

// Octagonal pipe profile shared by the pump columns, bent supply lines
// and the broken feed. Angle zero points down a column. Angle four is
// horizontal. End sections can be shared to turn a mitred corner.
inline Vec profile(Vec p,int i,float r,int turn=0){
  constexpr float c[]={1,.924f,.7071f,.383f,0,-.383f,-.7071f,-.924f,
                       -1,-.924f,-.7071f,-.383f,0,.383f,.7071f,.924f};
  return shift(p,c[turn&15]*r*c[(2*i)&15],c[(turn-4)&15]*r*c[(2*i)&15],r*c[(2*i-4)&15]);
}
inline void pipe(Trim& d,Vec a,Vec b,float r,int turn,int exit,bool sleeve=false){
  constexpr unsigned oxide[]={0x492b26,0x281e20,0x162327,0x27282a,0x663420,0x99401e,0xcb6426,0x78301c};
  constexpr unsigned collar[]={0x525759,0x252832,0x131719,0x182021,0x443735,0x89543a,0xb79a76,0x494245};
  if(d.thicket){
    // The two outer shoulder facets carry the hard highlight in the elbow.
    // On straight runs only the outward half of a closed pipe can show.
    const float dx=d.w.x-a.x,dy=d.w.feet+1.43f-a.y,dz=d.w.z-a.z;
    const float u=turn==0?dx:turn==4?dy:-dy;
    constexpr float n[]={.924f,.383f,-.383f,-.924f,-.924f,-.383f,.383f,.924f};
    for(int i=0;i<8;++i){
      if(turn==exit && n[i]*u+n[(i+6)&7]*dz<-.1f)continue;
      auto start=profile(a,i,r,turn),last=profile(a,i+1,r,turn);
      d.quad(start,last,profile(b,i+1,r,exit),profile(b,i,r,exit),sleeve?collar[i]:oxide[i]);
      if(sleeve&&i>=4)d.line(start,last,Amber,4);
    }
    return;
  }
  for(int i=0;i<8;i++){
    auto start=profile(a,i,r,turn),end=profile(b,i,r,exit);
    d.quad(start,profile(a,i+1,r,turn),profile(b,i+1,r,exit),end,sleeve?collar[i]:oxide[i]);
    if(sleeve&&i>=4)d.line(start,profile(a,i+1,r,turn),Amber,4);
  }
}

// Mount a rusted girder and its angle flange. The small triangle of bare
// steel catches the light on alternating ends of the rolled section.
inline void beam(Trim& d,Vec a,Vec b,float size,bool tall=false){
  const Vec lip=tall?Vec{size,0,0}:Vec{0,size,0};
  auto top=[&](Vec p){return shift(p,lip.x,lip.y,0);};
  auto back=[&](Vec p){return shift(p,0,0,.21f);};
  if(d.thicket&&!tall&&a.z==b.z&&a.x!=b.x){
    // View-facing web and the one flange facing the eye. Keep the full
    // profile for oblique braces.
    if(d.w.z<=a.z)d.quad(a,b,top(b),top(a),0x512619);
    if(d.w.z>=a.z+.21f)d.quad(back(a),back(top(a)),back(top(b)),back(b),0x3c201a);
    float dx=b.x-a.x;
    const float g=(d.w.feet+1.43f-a.y)*dx-(d.w.x-a.x)*(b.y-a.y);
    if(g*dx<0)d.quad(a,back(a),back(b),b,0x191c20);
    if((g-size*dx)*dx>0)d.quad(top(a),top(b),back(top(b)),back(top(a)),0xa65525);
    if(d.detail)d.line(top(a),top(b),Amber,4);
    return;
  }
  d.quad(a,b,top(b),top(a),tall?0x76311e:0x512619);
  d.quad(a,back(a),back(b),b,0x191c20);
  d.quad(top(a),top(b),back(top(b)),back(top(a)),0xa65525);
  d.quad(back(a),back(top(a)),back(top(b)),back(b),0x3c201a);
  if(d.detail)d.line(top(a),top(b),Amber,4);
}

inline void cable(Trim& d,Vec a,Vec b,float sag){
  Vec last=a;
  for(int i=1;i<=7;i++){
    float t=i/7.f;
    Vec next=shift(a,t*(b.x-a.x),t*(b.y-a.y)-4*sag*t*(1-t),t*(b.z-a.z));
    d.line(last,next,Amber,i%3?3:5,2);
    last=next;
  }
}

inline void header(Trim& d,int side){
  const bool left=side<0;
  const Vec root{15.5f+2.97f*side,6,16.58f};
  if(!d.visible(shift(root,0,2,0),4.6f,17))return;
  auto at=[&](float u,float y,float z=0){return shift(root,-side*u,y,z);};
  // Rusted riser fixed to a solid retaining block. The second collar
  // supports an old factory band and a pair of bolts.
  pipe(d,root,at(0,3.14f),.33f,0,0);
  for(float j:{.06f,1.82f,2.84f}){
    if(d.near(root,15))pipe(d,at(0,j),at(0,j+.16f),.405f,0,0,true);
    if(d.detail)for(float r:{-.18f,.18f})
      d.line(at(r,j+.05f,-.38f),at(r,j+.1f,-.38f),Gold,6,2);
  }
  for(int j=0;j<9;j+=d.thicket?3:1){
    const float u=(j-4)*.060f,h=.05f*(1+(j*7)%5);
    d.tri(at(u,1.80f,-.342f),at(u+(d.thicket?.09f:.04f),1.80f,-.342f),
          at(u-.04f,.8f+h,-.344f),j%2?0x562718:0x9c4a1d);
  }
  int turn=side*2;
  const float length=left?1.9f:1.1f;
  pipe(d,at(0,3.14f),at(.27f,3.52f),.33f,0,turn);
  pipe(d,at(.27f,3.52f),at(.71f,3.73f),.33f,turn,4*side);
  pipe(d,at(.71f,3.73f),at(length,3.73f),.33f,4*side,4*side);
  pipe(d,at(length-.19f,3.73f),at(length,3.73f),.4f,4*side,4*side,true);
  if(d.thicket){
    Vec p=at(length,3.73f);
    d.quad(profile(p,0,.4f,4*side),profile(p,2,.4f,4*side),profile(p,4,.4f,4*side),profile(p,6,.4f,4*side),0x0f171a);
  }else for(int k=0;k<8;k++){
    Vec p=at(length,3.73f);
    d.tri(p,profile(p,k,.4f,4*side),profile(p,k+1,.4f,4*side),0x0f171a);
  }
  if(d.active&&left)for(int k=0;k<7;k++){
    float f=((d.w.tick+k*23)%64)/64.f;
    auto drip=[&](float t){return at(length+.03f+.55f*t,3.64f-3.57f*t*t,.17f*(k%3)-.15f);};
    d.line(drip(f),drip(f+.026f),Aqua,7,2);
  }

  // Buckled deck. The west side has lost its last bay. The starboard
  // side hangs down into the centre. Both end in exposed torn teeth.
  float u=left?1.13f:1.87f;
  auto rail=[&](float x,float h){
    const float along=!left&&x<0?x*.52f:x;
    return at(along,h-(left?.08f:.41f)*along,-.8f);};
  beam(d,rail(-3.62f,2.25f),rail(u,2.25f),.16f);
  beam(d,rail(-3.62f,2.97f),rail(u-.29f,2.97f),.12f);
  for(int i=0;i<4;i++){
    float x=-3.6f+i*(3.6f+u)/4;
    const float step=(3.6f+u)/4;
    beam(d,rail(x,2.36f),rail(x+step*.48f,2.99f),.085f);
    beam(d,rail(x+step*.48f,2.99f),rail(x+step,2.36f),.085f);
    if(i<3){
      auto a=rail(x,3.09f),b=rail(x+step-.04f,3.09f);
      d.quad(a,b,shift(b,0,0,1.3f),shift(a,0,0,1.3f),i%2?0x392620:0x263138);
      d.line(a,shift(a,0,.59f,0),Gold,5,2);
      d.line(shift(a,0,.59f,0),shift(b,0,.59f,0),Amber,8,2);
    }
  }
  for(int j=0;j<7;j+=d.thicket?2:1){
    float z=.16f*j,h=.16f+.15f*((j*7+side+4)%5);
    Vec a=shift(rail(u-.42f,2.43f),0,0,z);
    d.tri(a,shift(a,0,0,.21f),shift(a,-.45f*side,-h,.2f),j%2?0xb35326:0x552b20);
  }
  cable(d,rail(u,2.31f),rail(-2.7f,2.31f),left?.51f:.84f);
  // Rib and knee connect to the riser behind the flange.
  beam(d,at(.18f,1.1f,-.24f),rail(-1.5f,2.31f),.17f);
  beam(d,at(-.13f,2.34f,-.65f),at(-.13f,2.34f,.28f),.18f,true);
  const Vec hub=rail(-1.92f,2.26f);
  d.line(shift(hub,0,-.05f,0),shift(hub,-.55f*side,-.05f,0),d.active?Aqua:Amber,13,3);
}

// The orchard's salt extractor hangs between the old crane rails. Its
// broken vane is easy to track when the water drive engages. A traveller
// can walk beneath it, or look back at it from the other side of the bay.
inline void turbine(Trim& d){
  const Vec centre{15.52f,16.82f,29.30f};
  if(!d.visible(centre,3.45f,30))return;
  auto point=[&](float a,float r,float z){return shift(centre,r*std::cos(a),r*std::sin(a),z);};
  const bool close=d.near(centre,13);
  const bool far=d.thicket&&!close&&std::abs(d.w.z-centre.z)>9;
  const int n=close?16:12;
  const float step=6.28318531f/n;
  constexpr float speed=6.28318531f/360;
  for(int i=0;i<n;i++){
    float a=i*step,b=a+step;
    const Vec e=point(a,2.24f,-.34f),f=point(b,2.24f,-.34f);
    d.quad(e,f,point(b,1.86f,-.34f),point(a,1.86f,-.34f),i%3?0x98421c:0x502817);
    if(!far)d.quad(e,f,point(b,2.24f,.43f),point(a,2.24f,.43f),0x303339);
    if(!far)d.quad(point(a,1.86f,-.34f),point(b,1.86f,-.34f),
           point(b,1.86f,.43f),point(a,1.86f,.43f),0x131a20);
    if(close){
      d.quad(point(a,2.24f,.43f),point(b,2.24f,.43f),
             point(b,1.86f,.43f),point(a,1.86f,.43f),0x6c412c);
      d.line(point(a,2.01f,-.37f),point(a,2.12f,-.37f),Gold,6,2);
    }
    d.line(e,f,Amber,6);
    d.line(point(a,1.87f,.44f),point(b,1.87f,.44f),Amber,6);
    if(i%2==0)d.line(point(a,2.02f,.46f),point(a,2.13f,.46f),Gold,7,2);
  }
  // A crosshead supports the shaft from behind the blades. The shaft
  // extends through the bearing, visible from both sides of the ring.
  beam(d,shift(centre,-2,-.11f,.29f),shift(centre,2,-.11f,.29f),.22f);
  if(far){
    Vec p=shift(centre,0,0,-.31f);
    d.quad(shift(p,-.37f,0,0),shift(p,0,-.37f,0),shift(p,.37f,0,0),shift(p,0,.37f,0),0xb64b1e);
  }
  for(int j=0;j<8;j++){
    float a=j*.78539816f,b=(j+1)*.78539816f;
    if(!far)d.quad(point(a,.24f,-.16f),point(b,.24f,-.16f),
           point(b,.24f,.56f),point(a,.24f,.56f),j%2?0x363334:0x744333);
    if(!far)d.tri(point(a,.24f,.56f),point(b,.24f,.56f),shift(centre,0,0,.56f),0xd87432);
    const float t=j*.78539816f+(d.active?float(d.w.tick%360)*speed:.14f);
    const float r=j==4?.76f:1.79f;
    d.quad(point(t,.19f,.01f),point(t+.27f,r,.08f),point(t+.7f,r,-.13f),
           point(t+.49f,.25f,-.11f),j%2?0x677577:0x424c50);
    d.line(point(t+.27f,r,.08f),point(t+.7f,r,-.13f),Ice,5);
    if(!far)d.tri(point(t,.38f,-.16f),point(t+.81f,.38f,-.16f),shift(centre,0,0,-.31f),0xb64b1e);
  }
  for(float side:{-1.f,1.f}){
    Vec top=shift(centre,side*4,1.18f,1.08f);
    beam(d,top,shift(centre,side*1.86f,.6f,.24f),.34f);
    cable(d,top,shift(centre,side*1.83f,-.47f,.14f),.81f);
    Vec end=shift(centre,side*2,-.06f,-.4f);
    d.line(end,shift(end,0,.34f,0),d.active?Aqua:Red,12,3);
  }
}

inline void wreck(Trim& d){
  if(!d.visible({25,6.8f,23},8.4f,11)||d.w.feet>8)return;
  // Slit and curled away from the original ceiling. The long, sharp
  // scraps stop over the fallen machinery, outside the central aisle.
  for(int s:{-1,1}){
    float z=s<0?21.6f:26.65f;
    float X=s<0?22.53f:27.58f;
    Vec anchor{X,7.99f,z};
    const float reach=s<0?.65f:.88f;
    const int stride=d.thicket?2:1;
    for(int i=0;i<9;i+=stride){
      float x=X+(i-4)*.22f;
      Vec a{x,7.95f,z+.51f},b{x+.23f*stride,7.95f,z+.51f};
      Vec c{x-.14f*s,7.53f,z+.12f},e=shift(c,.22f*stride,0,0);
      Vec end{x+.25f*s,7.46f-reach*((i+2)*7%9)*.115f,z-.49f};
      d.quad(a,b,e,c,i%2?0x714128:0x273039);
      d.tri(c,e,end,i%3?0x9c421f:0x486163);
      d.line(c,end,Amber,5);
    }
    for(int i=0;i<4;i+=stride){
      Vec root=shift(anchor,0,0,i*.43f);
      Vec end=shift(root,-s*(1.31f+i*.38f),-.51f,-1.73f);
      cable(d,root,end,.26f+i*.064f);
      d.line(end,shift(end,0,.51f,0),Gold,5);
    }
    // A dislocated steel jack with the ram and warning stripe exposed.
    Vec a{X,7.02f,z+.04f},b{X-.57f*s,7.79f,z-.45f};
    pipe(d,a,b,.26f,0,s*2);
    pipe(d,a,shift(a,-.11f*s,.15f,-.08f),.29f,0,0,true);
    beam(d,b,shift(b,1.62f*s,0,.14f),.17f);
    for(int j=0;j<4;j++){
      Vec q=shift(b,j*.36f*s,0,-.05f);
      d.quad(q,shift(q,.14f,0,0),shift(q,.29f,.17f,0),shift(q,.15f,.17f,0),0xd49b32);
    }
  }
  // A snapped hoist cable holds the remains of a louvred warning
  // shield above the wreckage. Its torn lower fingers expose the ram.
  for(int bank:{0,1}){
    const float x=bank?26.5f:21.2f,z=bank?25.84f:19.62f;
    auto edge=[&](float u,float h){return Vec{x+u,7.81f-h-.23f*u,z+.24f*u-.16f*h};};
    for(int j=0;j<7;j+=d.thicket?2:1){
      float u=j*.25f,L=.48f+.11f*((j*3+bank)%5);
      float width=d.thicket&&j<6?.445f:.225f;
      d.quad(edge(u,0),edge(u+(d.thicket&&j<6?.455f:.235f),0),edge(u+width,L),edge(u,L+.12f),j%3?0x30383c:0x8d3b1d);
      d.tri(edge(u,L+.12f),edge(u+width,L),edge(u+.09f,L+.35f),0x73391c);
      if(j%2==0){
        auto front=[&](float k,float h){return shift(edge(k,h),0,0,-.025f);};
        d.quad(front(u,.08f),front(u+.22f,.28f),front(u+.22f,.46f),front(u,.26f),0xd28e32);
      }
    }
    cable(d,edge(.1f,0),{x+.19f,7.99f,z+1.15f},.06f);
    d.line(edge(1.69f,0),{x+1.78f,7.98f,z+.31f},Gold,5);
  }
  for(int k=0;k<3;k++){
    Vec a{20.38f,7.96f,17.34f+k*4.94f},b{29.6f,7.96f,a.z+.84f};
    cable(d,a,b,k==1?.8f:.36f);
    if(k!=1){
      Vec bulb=shift(a,4.54f,-.4f,.4f);
      d.line(shift(bulb,-.47f,0,0),shift(bulb,.47f,0,0),Amber,14,3);
    }
  }
}

inline void works(Trim& d){
  if(d.w.feet<4)return;
  for(int s:{-1,1})header(d,s);
  turbine(d);wreck(d);
}
}
