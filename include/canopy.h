#pragma once
#include "ship.h"

namespace atlas::glasshouse {
inline Vec v(Vec p,float x,float y,float z){return {p.x+x,p.y+y,p.z+z};}
inline Vec rim(Vec p,int j,float radius,float h){
  static constexpr float cosine[]={1,.924f,.707f,.383f,0,-.383f,-.707f,-.924f,
    -1,-.924f,-.707f,-.383f,0,.383f,.707f,.924f};
  return v(p,radius*cosine[j&15],h,radius*cosine[(j-4)&15]);
}

// A dark basal layer, sap green on new shoots, yellow-green on the crests.
// Use the same pigments for each species from the floor to the orchard.
inline unsigned blade(int index) {
  static constexpr unsigned shade[]={0x0b4b39,0x72b638,0x1e824c,0xc7e34b,
                                     0x348832,0x99cd38,0x154833,0x43a466};
  return shade[index&7];
}

// Slit leaves of the ship's giant taro. Crown leaves aim up, the older
// blades point down from the rim. A single rib connects each to the stem.
inline void taro(Trim& d,Vec root,int a,float r,int seed){
  bool close=d.near(root,7.f);
  Vec fork=rim(root,a,r*.37f,r*.92f),tip=rim(root,a,r*1.28f,r*.29f);
  Vec mid=rim(root,a,r*.83f,r*.69f);
  d.line(root,fork,Lime,8,2);d.line(fork,tip,Lime,5);
  for(int s:{-4,4}){
    Vec lobe=rim(fork,a+s,.35f*r,.16f*r),edge=rim(mid,a+s,.48f*r,-.09f*r);
    d.quad(fork,lobe,edge,mid,blade(s<0?seed+2:seed+1));
    d.tri(mid,tip,rim(mid,a+s,.38f*r,-.21f*r),blade(s<0?seed:seed+2));
    if(close){d.line(fork,lobe,Lime,4);d.line(mid,edge,Lime,4);}
  }
}

// Leaves overlap like shingles along a wandering root. A deep green
// backing carries the silhouette through the moving quality levels.
inline void ivy(Trim& d,Vec a,Vec b,int seed,float width) {
  const bool close=d.near(a,5.f)||d.near(b,5.f);
  const int n=close?(d.detail==2?6:4):3;
  Vec prev=a;
  for(int j=1;j<=n;++j){
    float t=float(j)/n;
    const int k=seed+3*j;
    Vec p=v(a,(b.x-a.x)*t,(b.y-a.y)*t,(b.z-a.z)*t);
    if(j!=n)p=rim(p,k,width*.22f,0);
    float w=width*(1.22f-.57f*t);
    Vec left=rim(p,k+3,w,.26f*w),right=rim(p,k-3,w*.89f,.17f*w);
    Vec tip=rim(p,k,w*.42f,-w*.89f);
    d.quad(prev,left,tip,right,blade(k));
    d.line(prev,p,j%2?Lime:Amber,5);
    if(close&&(j&1)&&d.detail==2){
      Vec end=rim(p,k+7,w,-.43f*w);
      d.tri(prev,p,end,blade(k+1));
    }
    prev=p;
  }
}

// Rows of pale hanging bells wound around a scarlet stem. The flower
// clusters grow at pipe joints, well away from the cyan lift markers.
inline void pendant(Trim& d,Vec p,float length,int seed){
  Vec end=rim(p,seed,.19f,-length);
  d.line(p,end,Amber,8,2);
  bool near=d.near(p,d.detail==2?8.f:5.f);
  int n=near?6:4;
  for(int i=0;i<n;++i) {
    int a=i*7+seed;
    float t=float(i)/n,r=length*(.24f-.12f*t);
    Vec stem=rim(p,seed,.19f*t,-length*t);
    Vec bell=rim(stem,a,r,-r*.76f);
    Vec l=rim(bell,a-4,.58f*r,0),q=rim(bell,a+4,.58f*r,0);
    d.tri(stem,l,q,i<3?0xdf2047:0xff7742);
    if(near)d.tri(l,rim(bell,a,.31f*r,-.52f*r),q,i<3?0xff9932:0xffda73);
  }
}

// A canopy escaping through the seam between two metal plates. Stagger
// the drops and split their tips so their lengths never form a flat skirt.
inline void veil(Trim& d,Vec p,int along,int seed,float span,float fall){
  if(!d.visible(v(p,0,-fall*.46f,0),span*.5f+fall*.52f,9))return;
  const bool close=d.near(p,5);
  int n=close?4:3;
  for(int i=0;i<n;++i){
    const int k=seed+i*3;
    float t=float(i)/(n-1)-.5f;
    float h=fall*(.56f+.14f*(k&3));
    Vec a=rim(p,along,t*span,0),b=rim(a,k,.31f,-h);
    ivy(d,a,b,k,.41f+.11f*(k%3));
    if(close){
      Vec twig=rim(b,k+3,.17f,-.21f*h);
      d.line(b,twig,Lime,6);
      d.line(twig,rim(twig,k-2,.12f,-.14f*h),Amber,5);
    }
  }
}

// Arching bird's-nest fern. The outside leaves hang over the steelwork.
// Two planes per close leaf give it a dark back and a lit ridge.
inline void rosette(Trim& d,Vec p,float r,int seed,int n=8){
  const bool close=d.near(p,d.detail==2?5.6f:4.3f);
  if(n>8)n=8;
  if(!close&&n>5)n=d.near(p,7)?6:5;
  for(int j=0;j<n;++j){
    int a=seed+16*j/n,k=(seed+3*j)&7;
    float h=(.29f+.052f*k)*r,reach=r*(1.16f-.065f*k);
    Vec mid=rim(p,a,reach*.55f,h);
    // Keep each blade in its own radial wedge. Distant blades flatten
    // into a single planar lozenge instead of a folded, self-crossing quad.
    Vec tip=rim(p,a,reach,1.56f*h-r*.72f);
    if(close&&j<6){
      Vec b=rim(mid,a-4,reach*.204f,-r*.036f),c=rim(mid,a+4,reach*.19f,r*.034f);
      d.tri(p,b,c,blade(2*k));
      d.tri(b,tip,c,blade(k+1));
      d.line(p,mid,Lime,5);d.line(mid,tip,Lime,5);
      if(d.detail){
        d.line(mid,v(b,(tip.x-b.x)*.3f,(tip.y-b.y)*.3f,(tip.z-b.z)*.3f),Lime,3);
        d.line(mid,v(c,(tip.x-c.x)*.3f,(tip.y-c.y)*.3f,(tip.z-c.z)*.3f),Lime,3);
      }
    }else{
      tip.y=p.y+1.7f*h-.21f*r;
      mid.y=p.y+.55f*(tip.y-p.y);
      d.quad(p,rim(mid,a-4,reach*.235f,0),tip,rim(mid,a+4,reach*.226f,0),blade(k));
    }
  }
}

// Narrow swept pairs on a curved spine distinguish the fern from the
// broad elephant ears. Preserve the notched silhouette at every resolution.
inline void feather(Trim& d,Vec p,int a,float r,float lift,int seed){
  const bool close=d.near(p,d.detail==2?7.f:5.f);
  Vec mid=rim(p,a,.5f*r,.38f*r+lift*.5f),tip=rim(p,a,r,lift);
  d.line(p,mid,Lime,5);d.line(mid,tip,Lime,5);
  if(!close){
    Vec l=rim(mid,a+4,.19f*r,-.13f*r),b=rim(mid,a-4,.19f*r,-.16f*r);
    d.tri(p,l,b,blade(seed));d.tri(l,b,tip,blade(seed+2));
    return;
  }
  Vec last=p;
  for(int i=1;i<=6;++i) {
    float u=i/6.f;
    Vec to=rim(p,a,u*r,(i<4?u:1-u)*.76f*r+u*lift);
    for(int side:{-4,4}){
      const float w=(.24f-.027f*i)*r;
      Vec end=rim(rim(to,a,.11f*r,0),a+side,w,-w*.92f);
      d.tri(last,to,end,blade(seed+i+(side<0?2:0)));
    }
    last=to;
  }
}

// Aerial roots carry a chain of alternating heart-shaped leaves. The dry
// ends trail below their leaves and do not read as straight metal rods.
inline void runner(Trim& d,Vec top,float drop,int a,int n=5){
  Vec b=rim(top,a,.13f*drop,-drop*.56f),tip=rim(b,a+6,.095f*drop,-drop*.44f);
  d.line(top,b,Lime,6);d.line(b,tip,Amber,4);
  for(int i=0;i<n;++i) {
    const float t=float(i+1)/float(n+1);
    Vec p=t<.56f?rim(top,a,.23f*t*drop,-t*drop):rim(b,a+6,.22f*(t-.56f)*drop,(.56f-t)*drop);
    int k=(i&1?8:0)+a+i;
    float r=(.47f-.23f*t)*(.81f+.12f*((i+a)&3));
    Vec centre=rim(p,k,.54f*r,-.14f*r);
    d.quad(p,rim(centre,k-4,.44f*r,-.31f*r),rim(p,k,r,-r),rim(centre,k+4,.47f*r,0),blade(i+a));
  }
}

// Heliconia bracts alternate on opposite sides of a scarlet stem. The gold
// edges remain visible on the hardware's smaller moving frames.
inline void lobster(Trim& d,Vec p,int seed,float h) {
  Vec stem=rim(p,seed,.21f*h,.46f*h);
  d.line(p,stem,Lime,8,2);d.line(stem,v(stem,0,h*.57f,0),Red,8);
  for(int j=0;j<6;++j){
    int a=seed+(j%2)*8;
    Vec base=v(stem,0,j*.10f*h,0),tip=rim(base,a,h*(.26f-.02f*j),h*.22f);
    Vec l=rim(base,a,.19f*h,.01f*h);
    d.quad(base,l,tip,rim(base,a+4,.056f*h,.12f*h),j<3?0xe22d28:0xfa7622);
    d.line(tip,v(tip,0,.06f*h,0),Gold,8,2);
  }
}

// The footprint sits on top of the load-bearing bed. Branches start inside
// the bent trunk so neither an open root nor an unsupported tip is visible.
inline void fig(Trim& d,Vec base,Vec crown,int seed,float r){
  const bool close=d.near(base,d.detail==2?8.2f:6.6f);
  float h=crown.y-base.y;
  Vec bend=rim(base,seed,r*.32f,h*.38f);
  Vec shoulder=rim(v(base,.46f*(crown.x-base.x),h*.65f,.46f*(crown.z-base.z)),
                   seed-5,r*.56f,0);
  for(int i=0;i<16;i+=4){
    Vec foot=rim(base,i,r,0),m=rim(bend,i,r*.71f,0);
    Vec knot=rim(shoulder,i,r*.63f,0),a=rim(crown,i,r*.34f,0);
    d.quad(foot,rim(base,i+4,r,0),rim(bend,i+4,r*.71f,0),m,i&4?0x352821:0x673b25);
    d.quad(m,rim(bend,i+4,r*.71f,0),rim(shoulder,i+4,r*.63f,0),knot,i&4?0x573727:0x75472b);
    d.quad(knot,rim(shoulder,i+4,r*.63f,0),rim(crown,i+4,r*.34f,0),a,i&4?0x352318:0x703c1b);
    if(close){
      // Strangler roots wind from ridge to ridge, ending at the base.
      Vec root=rim(base,i+2,r*.92f,0);
      Vec knee=rim(bend,i+3,r*.84f,0);
      Vec q=rim(shoulder,i+4,r*.71f,0);
      d.quad(root,rim(base,i+1,r*1.03f,0),rim(bend,i+2,r*.73f,0),knee,i&4?0x73512c:0x445525);
      d.quad(knee,rim(bend,i+2,r*.73f,0),rim(shoulder,i+3,r*.63f,0),q,i&4?0x56652a:0x977146);
      d.tri(q,rim(shoulder,i+3,r*.63f,0),rim(crown,i+5,.27f*r,0),0x5d4223);
      d.line(knee,q,Lime,3);
    }
  }
  d.quad(rim(crown,0,r*.34f,0),rim(crown,4,r*.34f,0),
         rim(crown,8,r*.34f,0),rim(crown,12,r*.34f,0),0x805034);
  if(!close||crown.y-base.y<3)return;
  for(int i=0;i<3;++i){
    Vec q=rim(bend,seed+i*5,r*.17f,.06f*i);
    Vec end=rim(q,seed+i*5,1.62f*r,1.06f*r);
    d.tri(q,v(q,0,.23f,0),end,0x664630);
    rosette(d,end,1.49f*r,seed+i*5,6);
    if(i==1)pendant(d,end,.95f*r,seed+5);
  }
}

inline void crown(Trim& d,Vec p,float r,int seed) {
  if(!d.visible(p,r,16))return;
  for(int i=0;i<8;++i){
    const int a=seed+i*2;
    float span=r*(.77f+.09f*(i%4)),h=r*(.16f+.085f*(i%4));
    Vec mid=rim(p,a,span*.55f,h),tip=rim(p,a,span,h-.58f*r);
    Vec l=rim(mid,a+4,.21f*span,-.04f*r),q=rim(mid,a-4,.20f*span,.04f*r);
    d.tri(p,l,q,blade(2*i+seed*2));
    if(d.near(mid,6)) {
      d.line(p,mid,Lime,4);
      d.tri(l,mid,rim(tip,a+4,.18f*span,0),blade(i+4));
      d.tri(q,mid,rim(tip,a-4,.17f*span,-.08f*r),blade(i+6));
    }else d.tri(l,q,tip,blade(i+seed));
  }
}

// A pair of arches grown together under the old tie beams. Seed pods,
// draping leaves and hanging roots break the skyline at the entrances.
inline void liana(Trim& d,Vec a,Vec b,float sag,int seed){
  Vec last=a;
  for(int j=1;j<=7;++j){
    float t=j/7.f;
    Vec q=v(a,(b.x-a.x)*t,(b.y-a.y)*t-4*sag*t*(1-t),(b.z-a.z)*t);
    // Keep the load-bearing rope continuous beyond the foliage cutoff.
    d.quad(last,v(last,0,.16f,0),v(q,0,.16f,0),q,0x464321);
    if(d.visible(q,1.6f,8)){
      d.line(last,q,Lime,5);
      rosette(d,q,.97f+.15f*((seed+j)&3),seed+j,5);
      if((seed+j)&1)ivy(d,q,v(q,.09f,(-.83f-.29f*((seed+2*j)%5)),.17f),seed+j,.51f);
    }
    last=q;
  }
}

inline void courtyard(Trim& d) {
  for(int sign:{-1,1}){
    const bool west=sign<0;
    Vec p=west?Vec{10,6,11.87f}:Vec{21,6,11.93f};
    Vec top=west?Vec{11.43f,11.78f,10.24f}:Vec{19.56f,12.52f,10.51f};
    if(d.visible(v(p,0,2.8f,0),4,11)){
      fig(d,p,top,west?3:11,.98f);
      crown(d,top,west?4.31f:3.69f,west?7:13);
      if(d.near(p,8)){
        veil(d,v(top,-sign*.87f,.24f,.21f),0,3-sign,1.82f,3.86f);
        ivy(d,v(top,sign*.77f,0,-.82f),v(p,.12f,1.38f,-.61f),7+sign,.69f);
        taro(d,v(p,0,.23f,-.55f),west?7:2,1.23f,3);
      }
    }
    Vec front{15.5f+5.5f*sign,6,10.69f};
    if(d.visible(front,2.4f,10)){
      rosette(d,front,1.43f,sign+5);
      feather(d,front,west?6:2,1.62f,.7f,sign+2);
      lobster(d,v(front,-.48f*sign,0,-.1f),sign+2,west?1.93f:2.24f);
      // Ground ivy clings to the two lips of the plinth inside the bed,
      // keeping the approach across z=9.5 at head height unobstructed.
      ivy(d,v(front,-.7f*sign,0,-.69f),v(front,.12f*sign,-.88f,-.8f),12,.46f);
      ivy(d,v(front,.48f*sign,0,-.69f),v(front,.75f*sign,-.72f,-.8f),11,.42f);
      rosette(d,v(front,.92f*sign,0,1.47f),1.08f,10+sign,6);
      // A second tier grows out of the inward-facing bark seam. Its
      // fan reaches over the water, leaving the west crossing clear.
      Vec fork=v(p,-sign*.34f,1.57f,-.45f);
      feather(d,fork,west?1:7,2.26f,-.41f,9+sign);
      ivy(d,fork,v(p,-sign*1.02f,-.63f,-.34f),west?3:6,.71f);
      taro(d,v(p,-sign*.82f,0,.74f),west?1:7,1.24f,4);
    }
    Vec corner{15.5f+3*sign,5.02f,12.7f};
    if(d.visible(corner,1.8f,8)){
      rosette(d,corner,1.38f,8+sign);
      feather(d,corner,west?7:1,1.37f,.74f,11);
      lobster(d,corner,west?1:7,west?1.1f:.84f);
    }
    Vec stall{16+6.5f*sign,9,6.61f};
    if(d.visible(stall,2.7f,8)){
      rosette(d,stall,1.8f,8+sign);
      veil(d,v(stall,-.52f*sign,0,.55f),4,3+sign,1.72f,west?2.12f:2.31f);
      runner(d,v(stall,-.53f*sign,0,-.28f),1.84f,1);
      feather(d,stall,west?1:7,2.66f,-1.65f,5);
      pendant(d,v(stall,0,0,-.41f),1.83f,west?4:7);
    }
  }
  liana(d,{11.43f,11.78f,10.24f},{19.56f,12.52f,10.51f},1.32f,2);
  liana(d,{9.42f,9,6.75f},{22.26f,9.12f,6.83f},.23f,6);
}

inline void flume(Trim& d){
  // Giant orchids grow along the two burst risers. Water stays visible
  // between them, under the torn pipe bridge.
  for(int side:{-1,1}){
    Vec anchor{side<0?12.6f:18.46f,9.14f,16.72f};
    if(!d.visible(anchor,2.8f,10))continue;
    rosette(d,anchor,1.81f,side+3);
    ivy(d,v(anchor,0,0,-.2f),v(anchor,0,-3.68f,-.27f),side+4,.68f);
    taro(d,anchor,side<0?10:14,1.25f,4);
    pendant(d,v(anchor,-side*.21f,0,-.12f),side<0?1.96f:1.59f,side+2);
    if(d.near(anchor,9)){
      runner(d,v(anchor,-side*.28f,0,-.06f),2.78f,side+8,6);
      feather(d,v(anchor,0,-1.83f,-.21f),side<0?11:13,1.56f,-.72f,4);
    }
  }
  // Keep a continuous blue channel down the middle and let the plants
  // colonise the joints in the retaining wall, all the way to the top.
  for(int k=0;k<8;++k)for(int side:{-1,1}){
    const int seed=k*3+side+4;
    Vec p{15.5f+2.1f*side,6.f+k,16.24f+2*k+.28f*(seed%4)};
    if(!d.visible(p,1.7f,9))continue;
    if(k!=2||side<0)rosette(d,p,(k%3==1?1.32f:1.06f),seed,7);
    if((k+side+2)%3==0)lobster(d,p,seed,1.58f);
    if(!d.near(p,7))continue;
    if(k%3==1)feather(d,p,side<0?9:15,1.42f,.81f,seed);
    Vec a=v(p,.43f*side,0,0);
    ivy(d,a,v(a,.13f*side,-.84f-(k%3)*.43f,-.23f),seed,.49f);
    if(k&1)pendant(d,v(p,0,0,-.31f),1.12f,seed+3);
  }
  if(d.visible({17.8f,10,20},3.3f,10)){
    const Vec top{18.02f,11.81f,20.44f};
    fig(d,{17.5f,8,20.77f},top,4,.48f);
    crown(d,top,2.12f,11);
  }
  // A rot-resistant planting basket clings to the rock above each arch.
  for(int side:{-1,1})for(float z:{20.7f,25.74f,30.46f}) {
    Vec p{15.5f+2.51f*side,7.29f,z};
    if(d.w.feet>10||!d.visible(p,1.55f,7))continue;
    rosette(d,p,1.12f,3*int(z),8);
    ivy(d,p,v(p,.09f*side,-2.01f,.67f),4+side,.47f);
    runner(d,v(p,0,0,.51f),1.26f,2+side,4);
    if(z>24)pendant(d,v(p,.14f*side,0,0),1.33f,side+3);
    Vec a=v(p,0,0,-.54f),b=v(p,.28f*side,0,0),c=v(p,0,0,.54f),base=v(p,0,-.68f,0);
    d.tri(a,b,base,0x71412c);d.tri(b,c,base,0x995136);
  }
}

// Colonies follow bolt lines along the old lockers. Roots turn the corner
// at the shelves, then send glossy leaves back up into the light.
inline void seam(Trim& d,Vec p,int side,int k){
  if(!d.visible(v(p,0,-1,0),2.3f,7))return;
  Vec knee=v(p,.14f*side,-.81f,.76f),foot=v(p,.12f*side,-2.48f,-.22f);
  ivy(d,p,knee,k,.59f);ivy(d,knee,foot,k+3,.61f);
  taro(d,knee,side>0?2:6,1.03f,k&6);
  feather(d,foot,side>0?14:10,1.17f,1.09f,k+3);
  if((k&1)==0)pendant(d,v(knee,0,0,.06f),1.35f,k+5);
}

inline void westBeds(Trim& d){
  for(int j=0;j<4;++j){
    const float z=13.23f+7*j;
    if(d.w.feet<7)seam(d,{3.04f,7.81f,z+1.9f},1,5+j);
    else if(d.w.feet<12)seam(d,{1.96f,11.92f,z+2.2f},1,3+j);
    Vec p{8.15f,10,z+.53f};
    if(d.visible(p,2.85f,10)&&(d.w.feet>=7||d.w.x>=9||d.w.z<12)){
      ivy(d,v(p,.81f,0,0),v(p,1.04f,-2.49f,.14f),j+1,.66f);
      if(j==0){
        Vec tall=v(p,-.42f,3.86f,1.37f);
        fig(d,p,tall,5,.72f);
        crown(d,tall,3.21f,j);
      } else {
        rosette(d,p,1.74f,4*j+1);
        feather(d,p,9,2.21f,1.87f,j);
        lobster(d,p,4,1.86f);
        taro(d,v(p,.16f,0,.61f),3,1.55f,j+3);
      }
    }
    Vec wall{4.52f,10,z+1.4f};
    if(d.w.feet>=7&&d.visible(wall,2.4f,10)){
      rosette(d,v(wall,0,0,1.24f),1.44f,j+2);
      rosette(d,v(wall,0,0,-.78f),1.39f,j*7);
      feather(d,wall,3,2.61f,1.96f,j+4);
      feather(d,wall,11,2.12f,1.64f,j+1);
      lobster(d,wall,6,1.71f);
      taro(d,wall,0,1.12f,6);
      veil(d,{1.93f,13,z+2},4,j+7,3.71f,3.04f);
    }
    Vec q{9.66f,7,z+2.44f};
    if(d.w.feet<11&&d.visible(q,2,8)){
      rosette(d,q,1.38f,j*3);
      runner(d,v(q,.36f,0,-.65f),1.67f,j);
      rosette(d,v(q,.92f,-1.98f,-.21f),.98f,5+j);
      feather(d,q,1,1.82f,-.46f,3);
      if(j>0)veil(d,{11.97f,8.95f,z+.78f},4,j+2,2.6f,2.23f);
    }
    // Shaded passages. Creepers wrap the pier above the visitor's head,
    // spilling down both sides of the passage without hiding the lifts.
    Vec pier{4.98f,7.87f,z+.53f};
    if(d.w.feet<7&&d.visible(pier,2.39f,9)){
      runner(d,pier,2.49f,2+j,7);
      runner(d,v(pier,.22f,0,.94f),1.61f,1,5);
      rosette(d,pier,.98f,j,6);
      rosette(d,v(pier,0,-1.28f,.84f),.74f,6+j);
      taro(d,v(pier,0,-1.92f,-.34f),1,.83f,2+j);
      ivy(d,pier,v(pier,.11f,-2.78f,-.65f),j+5,.64f);
      if(j%2==0)pendant(d,v(pier,.14f,-.28f,.08f),1.64f,4);
    }
    Vec post{7.92f,7.83f,z+.3f};
    if(d.w.feet<7&&d.visible(post,1.82f,9)){
      ivy(d,post,v(post,-.14f,-2.65f,.44f),8+j,.59f);
      rosette(d,v(post,-.04f,-.85f,0),1.09f,j*3);
      feather(d,post,10,1.59f,-.91f,4);
      rosette(d,v(post,-.12f,-1.97f,-.13f),.84f,j+3,6);
      if(j%2)lobster(d,v(post,-.19f,-2.53f,-.17f),5,1.12f);
    }
    if(d.w.feet<7&&d.visible({6.5f,7,z+1},2.4f,9)) {
      for(int i=0;i<4;++i){
        Vec hook{5.23f+.82f*i,7.97f,z+.98f+.11f*i};
        rosette(d,hook,.75f+.17f*(i%2),i+j,5);
        ivy(d,hook,v(hook,.18f,i==0||i==3?-1.34f:-.5f,0),i+j,.41f);
      }
    }
  }
}

// Pendant moth orchids have two lateral wings, a swept dorsal sepal, a
// darkened pouch and a gold column. They open towards the end of the aisle.
inline void moth(Trim& d,Vec p,float r,int sign,bool white){
  for(int side:{-1,1}){
    Vec l=v(p,r*.32f*side,.67f*r,0),q=v(p,side*r,.52f*r,r*.11f*sign);
    Vec b=v(p,.77f*r*side,-.21f*r,r*.38f*sign);
    d.quad(p,l,q,b,white?(side<0?0xffe4c9:0xfffaf1):(side<0?0xf73783:0xff7caf));
    d.tri(p,b,v(p,.38f*r*side,-.61f*r,0),white?0xcc9a93:0xab1748);
  }
  d.quad(p,v(p,-.31f*r,.65f*r,0),v(p,0,1.02f*r,.28f*r*sign),
         v(p,.31f*r,.65f*r,0),white?0xfef6e3:0xffb9cf);
  Vec q=v(p,0,-.61f*r,.68f*r*sign);
  d.tri(v(p,-r*.29f,0,.11f*r*sign),v(p,r*.29f,0,.11f*r*sign),q,0xe5294c);
  d.line(p,v(p,0,.12f*r,.42f*r*sign),Gold,13,3);
}

inline void orchidBed(Trim& d,Vec p,int sign,int i) {
  rosette(d,p,1.79f,i+2);
  Vec elbow=v(p,-sign*.25f,1.45f,0),tip=v(p,-sign*.82f,1.9f,.54f);
  d.line(p,elbow,Lime,8,2);d.line(elbow,tip,Lime,7);
  moth(d,tip,.68f,-1,i%3==1);
  if(d.near(p,9)){
    Vec low=v(p,-sign*.69f,.91f,-.34f);
    d.line(p,low,Lime,7);
    moth(d,low,.59f,-1,i%3!=1);
    Vec bud=v(elbow,.28f*sign,.04f,0);
    d.line(elbow,bud,Lime,6);moth(d,bud,.43f,1,i%3==1);
    feather(d,p,6+sign*2,1.81f,1.08f,5+i);
    rosette(d,v(p,.38f*sign,0,.59f),1.15f,i+4,6);
    // An arching flowering cane curves out over the glass trough.
    Vec cane=v(p,.52f*sign,2.1f,.48f),bud2=v(p,1.39f*sign,1.7f,.19f);
    d.line(p,cane,Lime,8,2);d.line(cane,bud2,Lime,7);
    moth(d,bud2,.51f,1,i%2==0);
    pendant(d,bud2,.83f,i+3);
    taro(d,p,11+sign,.97f,i+2);
  }
  // Narrow downspouts on the glazing support colonies at a second height.
  Vec q=v(p,2.f*sign,2.31f,-1.32f);
  if(d.visible(q,2.3f,9)) {
    veil(d,q,4,i+3,1.68f,2.64f);
    rosette(d,q,1.73f,4+i,8);
    rosette(d,v(q,0,-1.29f,.27f),1.23f,3+i);
  }
}

inline void eastBeds(Trim& d){
  for(int j=0;j<5;++j) {
    Vec p{20.09f,8.96f,14.28f+6*j};
    if(d.visible(p,2.81f,9)){
      rosette(d,p,1.49f,j+2);
      veil(d,v(p,-.12f,0,.91f),4,j+3,2.47f,2.34f);
      runner(d,v(p,-.1f,0,-.34f),1.98f,j);
      if(j%2==0)feather(d,p,7,1.85f,-1.28f,2+j);
      else pendant(d,v(p,-.23f,0,-.16f),1.68f,8+j);
    }
    // Dry bay. Spilling ivy at the light shafts gives way to rust-brown
    // grass on the fallen beams. Keep the break in the lintel visible.
    Vec q{29,7.74f,p.z};
    if(d.w.feet<7&&d.visible(q,2,11)){
      veil(d,q,4,6+j,1.92f,2.62f);
      rosette(d,v(q,0,-.19f,.4f),1.27f,j,8);
      feather(d,q,9,1.88f,-1.46f,j+4);
      taro(d,v(q,0,-2.17f,0),6,1.39f,j+2);
      if(j==2||j==4)lobster(d,v(q,0,-2.59f,0),11,1.64f);
    }
  }
  if(d.w.feet<7&&d.visible({24,7,20},3,11)){
    rosette(d,{22.87f,7.67f,20.35f},1.03f,9);
    runner(d,{22.58f,7.33f,20.25f},1.64f,4);
    runner(d,{27.31f,7.24f,20.13f},1.74f,11);
    rosette(d,{27,7.75f,20.55f},1.34f,8);
  }
}

inline Vec orchardTop(int x){return {x+(x==19?.57f:1.38f),16.29f,34.06f};}
inline void orchardTrees(Trim& d){
  for(int x:{6,11,19}) {
    Vec p{x+1.f,14,34};
    if(d.w.feet>10&&d.visible(p,3.1f,12)) {
      Vec top=orchardTop(x);
      fig(d,p,top,x,.87f);
      Vec edge=v(p,x==19?-.7f:.7f,0,.19f);
      rosette(d,edge,1.22f,x);
      feather(d,edge,x==19?8:0,1.24f,.83f,x);
      runner(d,v(p,.31f,0,-1),.71f,12,4);
      rosette(d,v(p,-.33f,0,.83f),1.16f,x+2,6);
      crown(d,top,2.05f,x+4);
      for(int j=0;j<3;++j){
        Vec bud=rim(top,5*j,1.12f,.16f);
        ivy(d,bud,v(bud,0,-1.f-.33f*j,-.13f),x+j,.53f);
      }
      taro(d,v(p,-.46f,0,-.64f),9,1.3f,5);
      pendant(d,v(top,0,0,-.39f),1.29f,x+2);
    }
    Vec under{x+.57f,11.67f,29.98f};
    if(d.w.feet<12&&d.visible(under,3,14)){
      d.line(under,v(under,0,.38f,.17f),Amber,7);
      rosette(d,under,.94f,x+4);
      veil(d,under,0,x,2.74f,1.67f);
      pendant(d,under,1.29f,x+5);
    }
  }
  if(d.w.feet>10)liana(d,{11.17f,16.94f,37.5f},{19.48f,17.35f,37.65f},.66f,5);
  else if(d.w.feet>7){
    liana(d,{8.73f,11.89f,35.96f},{20.53f,11.98f,35.74f},.14f,7);
    for(float x:{11.74f,19.42f}){
      Vec p{x,11.68f,32.3f};
      if(!d.visible(p,2.5f,9))continue;
      runner(d,p,2.42f,3);
      runner(d,v(p,0,0,1.25f),1.91f,6);
      rosette(d,p,1.44f,7);
      feather(d,p,7,1.84f,-1.68f,6);
    }
  }
}

inline void northGrove(Trim& d){
  for(int sign:{-1,1}) {
    Vec p{16+sign*8.5f,9.f,42.5f};
    if(d.visible(p,3.8f,15)) {
      crown(d,p,3.75f,sign+6);
      veil(d,v(p,0,0,.6f),0,3,2.08f,2.98f);
      runner(d,v(p,sign*.65f,0,0),2.51f,4);
      rosette(d,v(p,-.31f*sign,-1.84f,.48f),1.34f,7+sign);
    }
    Vec stall{16+sign*8.5f,9,48.2f};
    if(d.visible(stall,3.5f,12)){
      rosette(d,stall,2.f,9+sign);
      veil(d,v(stall,0,0,-.26f),0,9+sign,4.2f,2.68f);
      rosette(d,v(stall,1.42f*sign,-3,0),1.66f,3+sign);
      feather(d,v(stall,0,-3,0),1,1.88f,1.44f,4);
    }
    Vec base{15.5f+sign*1.37f,6,40.41f};
    if(d.visible(base,2.5f,11)){
      rosette(d,base,1.78f,4+sign);
      feather(d,base,sign<0?6:2,2.24f,.86f,3+sign);
      lobster(d,base,2,1.45f);
      taro(d,base,sign<0?10:14,1.25f,4+sign);
      seam(d,{16+sign*13.f,7.99f,43.21f},-sign,4+sign);
    }
  }
  liana(d,{8.53f,9.13f,46.48f},{22.55f,9,46.57f},.27f,11);
}

}
