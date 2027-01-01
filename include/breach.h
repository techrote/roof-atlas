#pragma once
#include "canopy.h"

namespace atlas::breach {
using glasshouse::v;
using glasshouse::rim;

// The pipe tore away from its flange and slid down the cradle. Its open
// end faces the arriving traveller. Set the throat back inside the bore
// so the leak, the rim and the broken teeth separate as you walk past.
inline void scupper(Trim& d,bool spray,float beat,bool extended){
  constexpr Vec root{18.83f,6.63f,13.45f};
  if(!d.visible(root,2.9f,15))return;
  const bool close=d.near(root,extended?14.f:9.f);
  auto point=[&](int i,float r,float depth){
    auto a=rim({},i,r,0);
    return v(root,.88f*a.x+depth*.47f,a.z+depth*.18f,-.47f*a.x+.88f*depth);
  };
  constexpr unsigned oxide[]={0x6d311c,0xad5024,0x582717,0xd87a36,0x572916,0x8b3916,0x312120,0x995327};
  // The left half has split along the bolts. Each missing section
  // exposes a deeper lip rather than a decal across the opening.
  constexpr float tear[]={0,0,.26f,.04f,0,.02f,.15f,.47f,.07f,0,0,0,0,.01f,0,.09f};
  const int step=close&&!d.thicket?1:2;
  for(int i=0;i<16;i+=step){
    int j=(i+step)&15;
    auto a=point(i,.79f,tear[i]),b=point(j,.79f,tear[j]);
    auto c=point(i,.584f,tear[i]),e=point(j,.584f,tear[j]);
    d.quad(a,b,e,c,oxide[d.thicket?((i>>1)&7):(i&7)]);
    d.quad(a,b,point(j,.71f,2.09f),point(i,.71f,2.09f),i<7?0x60351e:0x2e2621);
    d.quad(c,e,point(j,.52f,.87f),point(i,.52f,.87f),i<9?0x191b1c:0x422215);
    d.tri(point(i,.53f,.86f),point(j,.53f,.86f),point(0,0,.87f),0x070e0e);
    if(close&&i%(d.thicket?4:2)==0&&tear[i]<.08f){
      d.line(point(i,.68f,-.04f),point(i,.68f,-.11f),Amber,6,2);
      d.line(point(i,.67f,-.12f),point(i,.73f,-.12f),Gold,5);
    }
    if(close&&tear[i]>.1f)d.tri(c,e,point(i,.49f,-.26f),0x733418);
  }
  // Shreds of the inlet screen hang inside the rim. Oxide streaks
  // continue down the saddle and collect on the split lower seam.
  if(close)for(int k=0;k<5;k+=d.thicket?2:1){
    float x=18.05f+k*.39f;
    Vec lip{x,6.015f,12.978f};
    d.tri(lip,v(lip,.27f,0,0),v(lip,.08f,-.26f-.17f*((k+1)%4),0),k%2?0x864017:0x3e281a);
    Vec p=point(k+2,.59f,.26f);
    d.tri(p,v(p,.071f,0,-.04f),v(p,-.082f,-.18f-.12f*((k*2)%3),-.08f),0x914923);
  }
  // The trickle fans out at the toe of the saddle, full bore only
  // when the wheel below has opened the pressure bypass.
  const float w=d.active?.34f:.095f;
  const Vec a{18.66f,6.081f,13.27f},b{18.26f,5.91f,12.71f},c{17.95f,5.045f,12.24f};
  d.quad(a,v(a,w,0,-.05f),v(b,w,0,-.1f),b,0x586b56);
  d.quad(b,v(b,w,0,-.1f),v(c,w*1.6f,0,-.15f),c,0x466c60);
  if(spray)for(int j=0;j<(d.active?5:2);j++){
    float t=beat+.22f*j;if(t>=1)t-=1;
    auto drop=[&](float f){return v(b,.27f*w*j-.34f*f,-.86f*f*f,-.08f-.45f*f);};
    d.line(drop(t),drop(t+.09f),Ice,6);
  }
}

// The west loom is still carrying a single work light. One strand
// caught on the living branch while the lower one took the load.
inline void loom(Trim& d,bool lit){
  if(!d.visible({14.4f,8.3f,9.7f},4.8f,10))return;
  auto at=[](float t,int rope){
    return Vec{10.42f+8.31f*t,9.27f+.27f*t-(rope?3.3f:5.37f)*t*(1-t),
               11.97f-2.68f*t-(rope?1.72f:2.88f)*t*(1-t)};
  };
  for(int rope=0;rope<2;++rope)for(int i=0;i<10;++i){
    Vec a=at(i*.1f,rope),b=at((i+1)*.1f,rope);
    d.quad(a,b,v(b,0,.073f,.036f),v(a,0,.073f,.036f),rope?0x63391c:0x1f1718);
    if(rope&&i<4)glasshouse::ivy(d,a,v(a,.18f,-.34f-.24f*(i%3),-.15f),i+3,.31f);
  }
  Vec base=at(.3f,0);
  auto p=[&](float x,float y){return v(base,x-.19f*y,y,-.04f);};
  for(float x:{-.24f,.24f}){
    d.line(p(0,0),p(x,-.23f),Amber,6);
    d.line(p(x,-.23f),p(x,-.58f),Amber,7,2);
  }
  d.quad(p(-.34f,-.22f),p(.34f,-.22f),p(.24f,-.36f),p(-.24f,-.36f),0x8b471a);
  d.quad(p(-.26f,-.36f),p(.26f,-.36f),p(.22f,-.58f),p(-.22f,-.58f),lit?0xff9d2e:0x592917);
  if(lit)d.line(p(-.19f,-.41f),p(.19f,-.41f),Gold,15,3);
  d.line(p(-.24f,-.59f),p(.24f,-.59f),Amber,5,2);
}

// Slicks split around the riveted floor. Shared seams stay above the
// walkable steel and below the guidance arrows at the west crossing.
inline void drain(Trim& d,bool spray,float beat,bool extended=false){
  if(!d.visible({15,5,12},6,11))return;
  scupper(d,spray,beat,extended);
  struct Edge{float left,right,z;};
  constexpr Edge cut[]={{14.12f,15.35f,15.7f},{13.46f,16.57f,14.78f},
    {14.83f,17.05f,14.06f},{14.2f,17.79f,12.93f},{13.95f,18.86f,12.24f},
    {13.32f,16.62f,11.81f},{13.48f,15.59f,10.75f},{12.1f,14.2f,10.17f},
    {11.68f,12.93f,9.91f},{11.53f,12.02f,9.65f}};
  auto at=[](Edge p,float t){return Vec{p.left+(p.right-p.left)*t,5.018f,p.z};};
  for(int i=0;i<9;++i){
    auto a=cut[i],b=cut[i+1];
    d.quad(at(a,0),at(a,1),at(b,1),at(b,0),i&1?0x163536:0x183a37);
    d.tri(at(a,0),at(b,0),v(at(a,0),-.27f-.21f*(i%3),0,-.22f),0x263824);
    if(spray){
      Vec p=at(a,.13f+.09f*((i*5)%7));
      d.line(v(p,0,.02f,-beat*.07f),v(p,.32f,.02f,-.06f-beat*.07f),i%3?Aqua:Amber,4);
    }
  }
  // A ragged grass line bends downstream from the failed outfall.
  if(d.visible({16.9f,5,12.5f},1.8f,10)){
    for(int i=0;i<15;i+=d.thicket?2:1){
      float t=(i*7%13)*.061f;
      Vec p{16.82f+.13f*(i%8),5.03f,11.5f+t+.52f*(i/8)};
      d.tri(p,v(p,d.thicket?.154f:.097f,0,.03f),v(p,-.36f+t*.66f,.15f+t,-.15f),i%3?0x32431b:0x87843d);
      if(i%3==1)d.line(p,v(p,-.15f,.39f+t,-.1f),Amber,4);
    }
    if(spray)for(int i=0;i<6;i++){
      float t=beat+.16f*i;t-=int(t);
      Vec p{18.11f-.87f*t,5.07f,12.18f-t*.35f-.06f*(i%3)};
      d.line(p,v(p,.06f+.12f*t,0,-.01f),i%2?Ice:Amber,7);
    }
  }
  // Grille strips are pulled off axis toward the breach. Several are
  // missing or bent up, exposing the black bed and the moving streaks.
  if(d.visible({14,5,11.2f},2.5f,10)){
    for(int i=0;i<11;i++){
      if(i==3||i==6||i==7)continue;
      float t=i*.224f;
      Vec a{12.1f+t,5.043f,10.63f-.23f*t};
      Vec b=v(a,.24f,.018f*(i%4),i==5?.52f:1.14f);
      d.quad(a,v(a,.113f,0,-.024f),v(b,.113f,0,-.024f),b,i%3?0x34271d:0x774127);
      d.line(a,b,Amber,3);
    }
    Vec a{12.08f,5.052f,10.66f},b{14.55f,5.11f,10.12f};
    d.quad(a,b,v(b,0,0,-.14f),v(a,0,0,-.14f),0x8b401f);
    Trim plant=d;
    if(extended){plant.detail=2;plant.extended=true;}
    glasshouse::rosette(plant,{13.19f,5.07f,11.62f},.79f,9,5);
  }
  // Torn expansion seam. The south landing is no longer a row of
  // unbroken tiles. The two lips leave the brass route inlays visible.
  if(d.visible({16,5,7},3.7f,7)){
    constexpr float shifts[]={0,.16f,.09f,-.25f,-.15f,.34f,.11f,-.2f,.2f,.3f};
    auto crack=[](int i){return Vec{12.6f+i*.77f,5.012f,8.66f-.39f*i};};
    for(int i=0;i<9;i++){
      Vec a=v(crack(i),0,0,shifts[i]),b=v(crack(i+1),0,0,shifts[i+1]);
      d.quad(a,b,v(b,.1f,0,-.16f),v(a,.1f,0,-.16f),0x0b1518);
      d.tri(a,b,v(a,.19f,.004f,.18f+.17f*(i%4)),i%3?0x612e1c:0x30401e);
      if(i>=5){
        Vec c=v(a,-.18f,.01f,-.51f),e=v(b,.4f,.03f,-1.06f);
        d.quad(v(a,0,.031f,-.13f),v(b,0,.07f,-.18f),e,c,i%2?0x27252a:0x442b22);
        d.line(c,e,Amber,3);
      }
    }
  }
  // Scales of lift paint, broken tie plates and silt along the outside
  // of the bend. No loose solids interrupt the crossing or the approach.
  for(int i=0;i<14;i+=d.thicket?2:1){
    Vec p{i<8?16.52f+.24f*(i%5):13.42f-.19f*(i%4),5.034f,11.87f+.37f*((i*7)%11)};
    const float r=.13f+.09f*(i%4);
    d.tri(rim(p,i,r,.006f),rim(p,i+5,r*.94f,.035f),rim(p,i+9,r*1.5f,.004f),i%3?0x5e331c:0x453f22);
  }
}

// The remaining windscreen was pulled out of the buckled eastern
// bridge. Its folded strips stop over the spillway, outside headroom.
inline void curtain(Trim& d){
  if(!d.visible({16.64f,7.9f,16.07f},2.6f,14))return;
  auto edge=[](float u,float h){
    return Vec{16.72f+u-.31f*h,7.49f+.41f*u-h,15.91f+.13f*u-.04f*h};
  };
  for(int i=0;i<9;i++){
    constexpr float drop[]={1.11f,.9f,1.21f,1.53f,.52f,0,.78f,.31f,.6f};
    if(i==5)continue;
    float u=.185f*i,h=drop[i];
    Vec a=edge(u,0),b=edge(u+.18f,0),c=edge(u+.18f,h),e=edge(u,h);
    d.quad(a,b,c,e,i%3?0x47221a:0x963e19);
    d.tri(e,c,v(e,-.17f,-.23f,-.11f),0x71371a);
    if(d.detail){
      d.line(a,e,Amber,4);
      d.quad(edge(u,.21f),edge(u+.18f,.14f),edge(u+.18f,.27f),edge(u,.34f),
             i%2?0x846428:0xae7631);
    }
  }
}

// Water follows the torn retaining wall, changing banks as the metal
// folds across it. Each row shares its toe with the reach below it.
inline void spillway(Trim& d,bool spray,float beat,Trim* vines=nullptr){
  constexpr float bank[]={14.13f,14.29f,15.46f,15.07f,16.14f,15.61f,14.64f,14.16f};
  constexpr float span[]={1.22f,.68f,1.35f,.9f,.68f,1.61f,.86f,1.04f};
  for(int k=0;k<8;k++){
    const float z=16+2.f*k,h=6.f+k;
    if(!d.visible({15.5f,h,z+.9f},3,26))continue;
    const float x=bank[k],w=span[k];
    const bool wet=k<4||d.active;
    if(wet){
      const int next=k==(d.active?7:3)?k:k+1;
      Vec a{x,h+.034f,z-.024f},b{x+.08f,h-.22f,z-.17f},c{x-.01f,h-.966f,z-.3f};
      Vec back{bank[next]-.01f,h+.034f,z+1.7f};
      d.quad(back,v(back,span[next],0,0),v(a,w,0,0),a,0x234847);
      d.quad(a,v(a,w,0,0),v(b,w*.81f,0,0),b,0x739783);
      d.quad(b,v(b,w*.81f,0,0),v(c,w,0,0),c,k%2?0x315b59:0x376764);
      d.tri(b,c,v(c,-.23f,0,-.09f),0x708e7c);
      d.tri(v(b,w*.81f,0,0),v(c,w*.87f,0,0),v(c,w+.3f,.001f,-.12f),0x92ab8a);
      if(spray)for(int i=0;i<(d.detail?6:3);i++){
        float f=beat+i*.29f;f-=int(f);
        float s=w*((i*5+k*7)%13)/13.f;
        Vec drop=v(a,s,-f,-.055f-.296f*f);
        d.line(drop,v(drop,-.018f,-.14f,-.056f),Ice,i%3?6:4);
        if(i&1)d.line(v(c,s,.02f,-f*.68f),v(c,s+.17f,.02f,-f*.68f),Aqua,5);
      }
    }
    // Sheared rail webs over the dry parts of the risers. Keep the
    // centre at the foot open for the original slow-frame camera.
    const bool left=x>15;
    const float side=left?1.f:-1.f;
    Vec edge{left?13.f:18.f,h+.032f,z-.047f};
    Vec end{left?x-.12f:x+w+.13f,h-.26f-.22f*(k%3),z-.07f};
    d.quad(edge,end,v(end,0,-.16f,0),v(edge,0,-.22f,0),k%3?0x733519:0x3f3023);
    d.tri(edge,v(edge,.59f*side,-.21f,0),v(edge,.41f*side,-.88f,0),0x56271a);
    d.line(edge,end,Amber,4);
    if(k<5 && d.near(edge,vines?28.f:14.f)){
      glasshouse::ivy(vines?*vines:d,v(edge,.55f*side,0,-.04f),v(edge,.88f*side,-.74f,-.15f),7+k,.45f);
    }
  }
}
}
