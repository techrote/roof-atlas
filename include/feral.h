#pragma once
#include "canopy.h"

namespace atlas::feral {
using glasshouse::v;

// A staghorn fern. Wide spoon leaves split into antlers at their tips.
inline void stag(Trim& d,Vec p,float r,int side){
  if(d.thicket){
    glasshouse::clump(d,v(p,.19f*side*r,1.12f*r,-.17f*r),p,2.21f*r,9,side>0);
    return;
  }
  constexpr unsigned leaf[]={0x2c824d,0x83ac44,0x18836d,0xaecc47,0x577934};
  for(int i=0;i<5;i++){
    float f=i*.46f-.94f;
    Vec edge=v(p,r*side*f,r*(.45f-f*f*.39f),r*(-.39f+.27f*(i%2)));
    Vec root=v(edge,-.26f*r*side*f,-.19f*r,.11f*r);
    Vec point=v(edge,r*side*(.63f*f-.12f),r*(.23f-.36f*(i%3)),-.24f*r);
    d.quad(p,v(root,-.16f*r,-.062f*r,0),point,v(root,.17f*r,.12f*r,0),leaf[i]);
    if(d.broad?i==2:((i%2==0||d.detail==2)&&(!d.extended||d.near(p,10.f+.75f*i)))){
      Vec fork=v(point,.32f*r*side,.22f*r,-.11f*r);
      d.tri(root,fork,v(root,side*.095f*r,-.13f*r,0),i%2?0x607d24:0xacc053);
    }
  }
}

// Pendant scarlet bracts form two alternating ranks down a bent stem.
// Upper flowers have already opened. The newest hang as closed buds.
inline void torch(Trim& d,Vec p,int side,float scale,int n){
  if(d.thicket){
    glasshouse::clump(d,p,v(p,.09f*side*scale,-.26f*n*scale,-.08f*scale),
                      .87f*scale,1,side>0);
    return;
  }
  if(d.broad){
    // Broad, alternating red bracts share a bent stem.
    Vec stem=p;
    for(int i=0;i<n;i++){
      const float s=side*(i%2?-1.f:1.f),r=scale*(1-.088f*i);
      Vec node=v(stem,scale*(.041f*side-.04f*s),-.236f*scale,-.046f*scale);
      Vec tip=v(node,.49f*s*r,.29f*r,-.31f*r);
      d.tri(stem,node,tip,i%2?0xc9341c:0xee4422);
      if(i<2){
        d.tri(node,v(tip,-.04f*s*r,-.14f*r,.05f*r),tip,i?0xf96931:0xff9b30);
        d.line(tip,v(tip,.07f*s*r,.15f*r,0),Gold,9);
      }
      stem=node;
    }
    d.tri(v(p,-.066f*scale,0,0),v(p,.096f*scale,0,0),stem,0xb93719);
    return;
  }
  Vec stem=p;
  for(int i=0;i<n;i++){
    float s=side*(i%2?-1.f:1.f),r=scale*(1-.088f*i);
    Vec node=v(stem,scale*(.041f*side-.04f*s),-.236f*scale,-.046f*scale);
    Vec keel=v(node,.32f*s*r,.052f*r,-.18f*r);
    Vec tip=v(node,.48f*s*r,.31f*r,-.31f*r);
    Vec lip=v(node,.23f*s*r,.26f*r,-.14f*r);
    d.tri(stem,node,keel,i%2?0xde2122:0xef260f);
    if(!d.extended||d.near(p,11.f+i))d.tri(stem,lip,keel,i%2?0xff9829:0xff5c1d);
    d.quad(lip,tip,v(tip,-.017f*s*r,-.16f*r,-.04f*r),keel,i%2?0xff4241:0xff7312);
    if(i<2+(d.active?1:0)){
      Vec heart=v(lip,.094f*s*r,-.02f*r,-.103f*r);
      d.line(heart,v(heart,.1f*s*r,.22f*r,-.09f*r),Gold,14,2);
      if(d.detail==2)
        d.tri(heart,v(heart,.1f*s*r,-.01f*r,0),v(heart,.2f*s*r,.15f*r,-.1f*r),0xffedb4);
    }
    stem=node;
  }
  // The rachis backs the thin joints so the bells still form one
  // descending spike when viewed edge-on at the lower sampling tiers.
  d.quad(v(p,-.081f*scale,0,.018f),v(p,.09f*scale,0,.026f),
         v(stem,.061f*scale,0,.036f),v(stem,-.06f*scale,0,.021f),0xd64118);
  d.tri(stem,v(stem,-.09f*scale,.21f*scale,0),v(stem,.11f*scale,-.21f*scale,-.13f*scale),0xd83622);
}

inline void trellis(Trim& d){
  // A vine from the bench caught the lower loom above the crossing.
  constexpr Vec a[]={ {9.46f,9,6.57f},{10.61f,9.29f,6.15f},{11.89f,8.89f,7.61f},
    {13.02f,8.57f,8.51f},{13.62f,8.43f,9.23f},{14.575f,8.06f,9.91f} };
  if(d.visible({12,8.35f,7.31f},3.54f,9)){
    for(int i=0;i<5;i++){
      Vec u=a[i],b=a[i+1];
      d.quad(u,b,v(b,0,.13f,.052f),v(u,0,.13f,.052f),i%2?0x554822:0x352a20);
      if(i>0&&!d.thicket){
        Vec p=v(u,.15f,-.12f,-.22f);
        d.quad(u,v(u,.27f,.01f,-.07f),v(p,.28f,-.26f,-.1f),p,i%2?0x316131:0x437e48);
      }
    }
    stag(d,a[3],1.21f,1);
    Vec base=v(a[3],-.12f,-.21f,-.14f);
    d.quad(a[3],base,v(base,.07f,0,-.04f),v(a[3],.1f,0,0),0x709134);
    torch(d,base,1,1.06f,4);
    if(d.near(base,d.extended?21.4f:5.7f)){
      Vec bud=v(base,-.54f,.32f,.01f);
      d.tri(base,bud,v(base,.02f,.16f,.04f),0x839336);
      torch(d,bud,-1,d.extended?.77f*glasshouse::fold(d.distance2(base),13,21.4f):.77f,3);
    }
  }
  if(d.visible({17.3f,8.15f,8.27f},1.51f,8))
    torch(d,{17.16f,8.76f,8.20f},-1,.89f,3);
  // The torn lip of the west feed stays damp when the valve is closed.
  if(d.visible({13.51f,8.95f,16.02f},1.8f,10)){
    Vec collar{14.12f,9.53f,16.22f};
    stag(d,collar,.99f,-1);
    torch(d,collar,-1,1.43f,d.active?6:5);
  }
}

// Follow the elbows of the copper chutes. Narrow blue-green veils
// resolve into broken foam drifting out along the lower reach.
inline void cataract(Trim& d,float beat){
  constexpr float bank[]={14.13f,14.29f,15.46f,15.07f,16.14f,15.61f,14.64f,14.16f};
  constexpr float span[]={1.22f,.68f,1.35f,.9f,.68f,1.61f,.86f,1.04f};
  for(int k=0;k<(d.active?8:4);k++){
    Vec lip{bank[k],6.f+k,16.f+2*k};
    if(!d.visible(lip,1.9f,18,0))continue;
    const float w=span[k];
    float f=beat+k*.37f;f-=int(f);
    Vec start=v(lip,w*(k%2?.21f:.44f),-.074f,-.116f);
    Vec toe=v(start,w*.08f,-.875f,-.271f);
    d.quad(start,v(start,w*.4f,0,0),v(toe,w*.18f,0,0),toe,0x409b93);
    d.tri(start,v(start,w*.24f,.012f,-.006f),v(toe,-.09f,.032f,-.025f),0x97dfc3);
    Vec wave=v(toe,-.18f,.024f,-f*.45f);
    d.quad(wave,v(wave,.25f*w,.033f,.04f),v(wave,.73f*w,.023f,.014f),
           v(wave,.28f*w,0,-.19f),0x82bdbc);
    if(d.near(lip,10)){
      const float swell=.055f+.23f*f*(1-f);
      d.quad(v(toe,-.14f,0,0),v(toe,-.04f,swell,-.047f),
             v(toe,w*.31f,swell*.51f,-.1f),v(toe,w*.4f,-.016f,-.23f),0x76cac1);
      d.tri(v(wave,.23f,0,-.08f),v(wave,.32f*w,.054f,-.09f),v(wave,.54f*w,.01f,-.32f),0xacedcc);
      Vec wake=v(start,w*(k%2?.18f:.29f),-.67f*f,-.046f-.21f*f);
      d.tri(wake,v(wake,.14f*w,.01f,0),v(wake,.08f*w,-.21f,-.07f),0xe2ffe3);
      for(int j=0;j<3;j++){
        float t=f+.34f*j;t-=int(t);
        Vec mist=v(toe,w*(j*.24f-.26f)+.12f*t,.026f+.89f*t*(1-t),-.37f*t-.11f);
        d.line(mist,v(mist,.007f,-.055f,-.004f),Ice,7);
      }
    }
  }
}

// Dust caught by the single lamp above the turn, drifting on an updraft.
// A short line still gets clipped against the actual girder and leaf depth.
inline void pollen(Trim& d){
  if(!d.visible({13,6.6f,10.52f},1.8f,9))return;
  for(unsigned i=0;i<13;++i){
    const float t=((d.w.tick/4+i*47)%128)/128.f;
    const float x=((i*17)%23-11.f)*.042f+.16f*t;
    const float z=((i*7)%17-8.f)*.05f;
    Vec p{13.02f+x,5.12f+2.39f*t,10.52f+z};
    d.line(p,v(p,.012f,.029f,0),Gold,3+int(23*t*(1-t)),1);
  }
}
inline void overgrowth(Trim& d,float beat,bool spray){
  if(d.w.z<(d.extended?50:23))trellis(d);
  if(spray&&d.w.z<41)cataract(d,beat);
}
}
