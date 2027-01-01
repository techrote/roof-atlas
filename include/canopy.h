#pragma once
#include <algorithm>
#include "ship.h"

namespace atlas::glasshouse {
inline Vec v(Vec p,float x,float y,float z){return {p.x+x,p.y+y,p.z+z};}
inline Vec rim(Vec p,int j,float radius,float h){
  static constexpr float cosine[]={1,.924f,.707f,.383f,0,-.383f,-.707f,-.924f,
    -1,-.924f,-.707f,-.383f,0,.383f,.707f,.924f};
  return v(p,radius*cosine[j&15],h,radius*cosine[(j-4)&15]);
}

// Blue-green undersides and olive older leaves. Only the new shoots pick
// up the warm light from the holes in the roof.
inline unsigned blade(int index) {
  static constexpr unsigned shade[]={0x0a302a,0x457338,0x12583e,0x98b84a,
                                     0x286139,0x71903d,0x133e30,0x338055};
  return shade[index&7];
}

// Keep the silhouette under the main crossing and at the lip of the
// falls locked while the camera approaches. Secondary beds taper earlier.
inline float leafRange(const Trim& d,Vec p){
  if(!d.extended)return 0;
  const float r=d.distance2(p);
  if(p.x<9.95f||p.x>19.6f||p.z>17.5f)return r;
  return p.z>15.9f&&p.x>11&&p.x<19?r*.25f:r*.47f;
}

// Fold the fine detail back into the leaf axis over several metres.
// Use squared eye distance so the blade, colour and stem share one cue.
inline float fold(float r2,float full,float limit){
  if(r2<=full*full)return 1;
  if(r2>=limit*limit)return 0;
  return (limit*limit-r2)/(limit*limit-full*full);
}
inline Vec toward(Vec a,Vec b,float t){
  if(t>=1)return b;
  return v(a,(b.x-a.x)*t,(b.y-a.y)*t,(b.z-a.z)*t);
}
inline unsigned tint(unsigned a,unsigned b,float t){
  if(t>=1)return b;
  const int f=int(t*256),g=256-f;
  return ((((a&0xff00ff)*g+(b&0xff00ff)*f)>>8)&0xff00ff)|
         ((((a&0x00ff00)*g+(b&0x00ff00)*f)>>8)&0x00ff00);
}

// A Thicket clump stays rooted between two world-space anchors. Art is
// chosen once per plant, so walking and changing resolution retain its
// silhouette. A reversed tile changes the handedness of the leaves.
inline void clump(Trim& d,Vec top,Vec base,float width,unsigned tile,int seed){
  if(width>.01f)d.sprig(d.context,top,base,width,tile|unsigned((seed&1)<<2));
}

// Slit leaves of the ship's giant taro. Crown leaves aim up, the older
// blades point down from the rim. A single rib connects each to the stem.
inline void taro(Trim& d,Vec root,int a,float r,int seed){
  if(d.thicket){
    const float rr=d.distance2(root);
    float span=fold(rr,17,28)*r;
    if(span>0){
      Vec fork=rim(root,a,r*.43f,r*.99f);
      clump(d,fork,root,1.51f*span,9,seed);
      // One long projecting blade breaks the profile from the side.
      float w=fold(rr,9,14);
      if(w>0)d.tri(fork,rim(root,a,r*1.31f,r*.14f),
                   rim(fork,a+4,.42f*r*w,-.21f*r*w),blade(seed+1));
    }
    return;
  }
  bool close=d.extended?leafRange(d,root)<49:d.near(root,7.f);
  Vec fork=rim(root,a,r*.37f,r*.92f),tip=rim(root,a,r*1.28f,r*.29f);
  Vec mid=rim(root,a,r*.83f,r*.69f);
  if(d.broad){
    const float rr=d.distance2(root);
    const float width=.56f*r*fold(rr,14,28);
    if(width>0){
      d.tri(fork,rim(mid,a-4,width,-.14f*r),tip,blade(seed+2));
      const float split=width*fold(rr,7,12);
      if(split>0)d.tri(fork,tip,rim(mid,a+4,split,.09f*r),blade(seed+1));
      if(rr<144)d.line(root,fork,Lime,4);
    }
    return;
  }
  if(d.extended&&d.distance2(root)>=121){
    const float spread=fold(d.distance2(root),13,28)*.46f*r;
    if(spread>0)d.quad(fork,rim(mid,a-4,spread,0),tip,rim(mid,a+4,spread,0),blade(seed+2));
    return;
  }
  d.line(root,fork,Lime,5);d.line(fork,tip,Lime,4);
  for(int s:{-4,4}){
    Vec lobe=rim(fork,a+s,.35f*r,.16f*r),edge=rim(mid,a+s,.48f*r,-.09f*r);
    d.quad(fork,lobe,edge,mid,blade(s<0?seed+2:seed+1));
    d.tri(mid,tip,rim(mid,a+s,.38f*r,-.21f*r),blade(s<0?seed:seed+2));
    if(close&&s>0){d.line(fork,lobe,Lime,4);d.line(mid,edge,Lime,3);}
  }
}

// Leaves overlap like shingles along a wandering root. A deep green
// backing carries the silhouette through the moving quality levels.
inline void ivy(Trim& d,Vec a,Vec b,int seed,float width) {
  if(d.thicket&&a.y-b.y>.25f){
    clump(d,a,b,width*2.28f,a.y-b.y>1.35f?10:0,seed);
    return;
  }
  if(d.sprig&&d.extended&&a.y-b.y>.52f&&width>.01f){
    d.sprig(d.context,a,b,1.96f*width,unsigned(seed&1)<<2);
    return;
  }
  if(d.broad){
    // One continuous leaf, plus a shorter turned-over lip. Both keep
    // their endpoints when the outer lip becomes too narrow to see.
    const float rr=std::min(d.distance2(a),d.distance2(b));
    float spread=width*fold(rr,16,28);
    if(spread<=0)return;
    Vec middle=toward(a,b,.46f);
    Vec left=rim(middle,seed+5,spread,.04f*spread);
    d.tri(a,left,b,blade(seed+4));
    float lip=spread*fold(rr,7,12);
    if(lip>0)d.tri(a,b,rim(middle,seed-3,lip,-.31f*lip),blade(seed+1));
    return;
  }
  const bool close=d.near(a,5.f)||d.near(b,5.f);
  const int n=d.extended?6:close?(d.detail==2?6:4):3;
  const float dist=std::min(leafRange(d,a),leafRange(d,b));
  if(d.extended&&dist>=100){
    float span=width*fold(dist,15,27);
    if(span>0){
      Vec mid=toward(a,b,.54f);
      d.quad(a,rim(mid,seed+5,span,.11f),b,rim(mid,seed-3,span,-.11f),blade(seed+4));
    }
    return;
  }
  Vec prev=a;
  for(int j=1;j<=n;++j){
    float t=float(j)/n;
    const int k=seed+3*j;
    // Keep the six leaf sites fixed. At distance, bridge adjacent
    // links one by one so the vine never breaks or spins in place.
    float sprout=d.extended&&(j&1)?fold(dist,5.4f,7.f+.67f*((k/2)&3)):1;
    if(d.extended&&(j==2||j==4))sprout=fold(dist,6.8f,10);
    if(sprout<=0)continue;
    Vec p=v(a,(b.x-a.x)*t,(b.y-a.y)*t,(b.z-a.z)*t);
    if(j!=n)p=rim(p,k,width*.22f,0);
    if(sprout<1)p=toward(prev,p,sprout);
    const float join=d.extended&&j==6?1-fold(dist,8,10):0;
    float w=width*(1.22f-.57f*t)*sprout;
    Vec left=rim(p,k+3,w,.26f*w),right=rim(p,k-3,w*.89f,.17f*w);
    Vec tip=rim(p,k,w*.42f,-w*.89f);
    if(join>0){
      Vec mid=toward(a,b,.54f);
      left=toward(left,rim(mid,seed+5,width,.11f),join);
      right=toward(right,rim(mid,seed-3,width,-.11f),join);
      tip=toward(tip,b,join);
    }
    d.quad(prev,left,tip,right,join>0?tint(blade(k),blade(seed+4),join):blade(k));
    if((j+seed)%3==0&&join<.5f)d.line(prev,p,Lime,3);
    if((j&1)&&d.detail==2&&(close||(d.extended&&dist<39))){
      float lobe=d.extended?w*fold(dist,5.1f,6.24f):w;
      Vec end=rim(p,k+7,lobe,-.43f*lobe);
      d.tri(prev,p,end,blade(k+1));
    }
    prev=p;
  }
}

// Rows of pale hanging bells wound around a scarlet stem. The flower
// clusters grow at pipe joints, well away from the cyan lift markers.
inline void pendant(Trim& d,Vec p,float length,int seed){
  if(d.thicket){
    float r=length*fold(d.distance2(p),20,28);
    if(r>0)clump(d,p,rim(p,seed,.19f,-length),.69f*r,1,seed);
    return;
  }
  if(d.sprig&&d.extended&&d.near(p,28.f)){
    d.sprig(d.context,p,rim(p,seed,.19f,-length),.64f*length,1|(unsigned(seed&1)<<2));
    return;
  }
  if(d.broad){
    const float rr=d.distance2(p);
    float r=length*.16f*fold(rr,13,28);
    if(r<=0)return;
    Vec tip=rim(p,seed,.16f,-length);
    Vec knee=toward(p,tip,.54f);
    d.tri(p,rim(knee,seed+3,r,.09f*length),tip,0xca3635);
    r*=fold(rr,8,16);
    if(r>0)d.tri(knee,tip,rim(knee,seed-4,.86f*r,-.11f*length),0xff9337);
    return;
  }
  Vec end=rim(p,seed,.19f,-length);
  const float dist=d.extended?d.distance2(p):0;
  if(dist>=28*28)return;
  if(dist<=144)d.line(p,end,Amber,8,2);
  else d.line(p,end,Amber,4);
  bool near=d.extended?dist<64:d.near(p,d.detail==2?8.f:5.f);
  int n=near||d.extended?6:4;
  for(int i=0;i<n;++i) {
    const float f=d.extended?fold(dist,8,i==0?28.f:14.f-.81f*i):1;
    if(f<=0)continue;
    int a=i*7+seed;
    float t=float(i)/n,r=length*(.24f-.12f*t)*f;
    Vec stem=rim(p,seed,.19f*t,-length*t);
    Vec bell=rim(stem,a,r,-r*.76f);
    Vec l=rim(bell,a-4,.58f*r,0),q=rim(bell,a+4,.58f*r,0);
    d.tri(stem,l,q,i<3?0xdf2047:0xff7742);
    float lip=d.extended?fold(dist,8,9.8f-.28f*i):float(near);
    if(lip>0)d.tri(l,rim(bell,a,.31f*r*lip,-.52f*r*lip),q,i<3?0xff9932:0xffda73);
  }
}

// A canopy escaping through the seam between two metal plates. Stagger
// the drops and split their tips so their lengths never form a flat skirt.
inline void veil(Trim& d,Vec p,int along,int seed,float span,float fall){
  if(!d.visible(v(p,0,-fall*.46f,0),span*.5f+fall*.52f,9))return;
  if(d.thicket){
    // Two uneven masses instead of a row of parallel loose strands.
    Vec a=rim(p,along,-.28f*span,0),b=rim(p,along,.28f*span,0);
    clump(d,a,rim(a,seed,.22f,-fall),span*.72f,10,seed);
    clump(d,b,rim(b,seed+3,.17f,-fall*.74f),span*.61f,10,seed+1);
    return;
  }
  const bool close=d.near(p,5);
  int n=d.broad?3:close||d.extended?4:3;
  for(int i=0;i<n;++i){
    float weight=d.extended?fold(d.distance2(p),7,i==1?26.f:11.f+.62f*((seed+3*i)&7)):1;
    if(weight<=0)continue;
    const int k=seed+i*3;
    float t=float(i)/(n-1)-.5f;
    float h=fall*(.56f+.14f*(k&3));
    Vec a=rim(p,along,t*span,0),b=rim(a,k,.31f,-h);
    ivy(d,a,b,k,(.41f+.11f*(k%3))*weight);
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
  if(d.thicket){
    const float rr=d.distance2(p);
    float spread=r*fold(rr,18,29);
    if(spread<=0)return;
    // Shelves alternate a feathered fern with a shorter, broader fan.
    const unsigned type=(seed&7)==5?11:(seed&2)?9:8;
    float rise=type==11?1.18f:type==9?1.09f:.94f;
    float width=type==11?1.42f:type==9?1.73f:1.91f;
    clump(d,rim(p,seed,.11f*r,rise*r),v(p,0,-.04f*r,0),spread*width,type,seed);
    return;
  }
  if(d.broad){
    // Three fixed axes. The folded foreground blade keeps a ridge
    // and one dark cheek. The others taper along their own stems.
    const float rr=leafRange(d,p);
    for(int i=0;i<3;i++){
      const int a=seed+5*i,k=(seed+3*i)&7;
      const float w=fold(rr,i&1?8.f:14.f,i&1?11.f+.48f*k:25.4f+.96f*k);
      if(w<=0)continue;
      float reach=r*(1.24f-.056f*k);
      Vec tip=rim(p,a,reach,(.46f-.091f*k)*r);
      Vec mid=rim(p,a,.59f*reach,(.57f-.037f*k)*r);
      Vec edge=rim(mid,a+4,.55f*reach*w,0);
      d.tri(p,edge,tip,blade(k+1));
      if(!i){
        float seam=w*fold(rr,7,12);
        if(seam>0)d.tri(p,tip,rim(mid,a-4,.48f*reach*seam,-.14f*r),blade(2*k));
        if(rr<64)d.line(p,tip,Lime,3);
      }
    }
    return;
  }
  const bool close=d.extended?leafRange(d,p)<31.36f:d.near(p,d.detail==2?5.6f:4.3f);
  if(n>8)n=8;
  const float dist=leafRange(d,p);
  // Keep the same radial axes across all bands. The outer ring keeps
  // alternate leaves first, with individual buds filling the gaps.
  if(!close&&!d.extended&&n>5)n=d.near(p,7)?6:5;
  for(int j=0;j<n;++j){
    int a=seed+16*j/n,k=(seed+3*j)&7;
    // Opposing main blades carry the outline for the entire doubled
    // range. Interleaved leaves taper before them, never changing axis.
    const bool main=j==0||j==n/2;
    float span=d.extended?fold(dist,main?13.f:6.f,main?25.4f+.96f*k:8.5f+.34f*k):1;
    if(span<=0)continue;
    float h=(.29f+.052f*k)*r,reach=r*(1.16f-.065f*k);
    Vec mid=rim(p,a,reach*.55f,h);
    // Keep each blade in its own radial wedge. Distant blades flatten
    // into a single planar lozenge instead of a folded, self-crossing quad.
    Vec tip=rim(p,a,reach,1.56f*h-r*.72f);
    if(d.extended&&j<6&&!close){
      const float crease=fold(dist,5.6f,7.4f+.15f*k);
      Vec base=toward(p,tip,.55f);
      Vec b=rim(base,a-4,reach*.235f*span,0),c=rim(base,a+4,reach*.226f*span,0);
      unsigned color=blade(2*k);
      if(crease>0){
        b=toward(b,rim(mid,a-4,reach*.204f,-r*.036f),crease);
        c=toward(c,rim(mid,a+4,reach*.19f,r*.034f),crease);
        d.tri(p,b,c,color);
        d.tri(b,tip,c,tint(color,blade(k+1),crease));
      }else d.quad(p,b,tip,c,color);
    }else if(j<6&&close){
      Vec b=rim(mid,a-4,reach*.204f,-r*.036f),c=rim(mid,a+4,reach*.19f,r*.034f);
      d.tri(p,b,c,blade(2*k));
      d.tri(b,tip,c,blade(k+1));
      if(k==2||k==5){d.line(p,mid,Lime,4);d.line(mid,tip,Lime,4);}
      if(d.detail&&k==5){
        d.line(mid,v(b,(tip.x-b.x)*.3f,(tip.y-b.y)*.3f,(tip.z-b.z)*.3f),Lime,3);
        d.line(mid,v(c,(tip.x-c.x)*.3f,(tip.y-c.y)*.3f,(tip.z-c.z)*.3f),Lime,3);
      }
    }else{
      if(!d.extended||j>=6)tip.y=p.y+1.7f*h-.21f*r;
      mid.y=p.y+.55f*(tip.y-p.y);
      d.quad(p,rim(mid,a-4,reach*.235f*span,0),tip,rim(mid,a+4,reach*.226f*span,0),blade(k));
    }
  }
}

// Narrow swept pairs on a curved spine distinguish the fern from the
// broad elephant ears. Preserve the notched silhouette at every resolution.
inline void feather(Trim& d,Vec p,int a,float r,float lift,int seed){
  if(d.thicket){
    // Keep the rib reaching out of the clump. The leaflets share a
    // single cutout along the hanging or climbing section of the tip.
    float width=r*fold(d.distance2(p),17,27);
    if(width<=0)return;
    Vec mid=rim(p,a,.48f*r,.29f*r+.49f*lift),tip=rim(p,a,r,lift);
    d.tri(p,rim(mid,a+4,.26f*width,0),tip,blade(seed+2));
    if(lift<0)clump(d,mid,tip,.77f*width,10,seed);
    else clump(d,tip,p,.88f*width,17,seed);
    return;
  }
  if(d.broad){
    const float rr=d.distance2(p);
    const float wing=.35f*r*fold(rr,13,27);
    if(wing<=0)return;
    Vec tip=rim(p,a,r,lift);
    Vec mid=rim(p,a,.53f*r,.33f*r+.51f*lift);
    Vec edge=rim(mid,a-4,wing,-.12f*r);
    d.tri(p,edge,tip,blade(seed+2));
    float fringe=wing*fold(rr,7,11);
    if(fringe>0){
      d.tri(p,tip,rim(mid,a+4,fringe,-.2f*r),blade(seed));
      if(rr<64)d.line(p,tip,Lime,3);
    }
    return;
  }
  const bool close=d.extended?leafRange(d,p)<49:d.near(p,d.detail==2?7.f:5.f);
  Vec mid=rim(p,a,.5f*r,.38f*r+lift*.5f),tip=rim(p,a,r,lift);
  if(d.extended&&!close&&!d.near(p,11)){
    float w=.19f*r*fold(d.distance2(p),14,27);
    if(w>0)d.quad(p,rim(mid,a+4,w,-.13f*r),tip,rim(mid,a-4,w,-.16f*r),blade(seed));
    return;
  }
  d.line(p,mid,Lime,3);d.line(mid,tip,Lime,4);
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
  if(d.thicket){
    Vec end=rim(top,a,.085f*drop,-drop);
    clump(d,top,end,.89f*fold(d.distance2(top),15,25),10,a);
    return;
  }
  if(d.broad){
    float rr=d.distance2(top),w=.36f*fold(rr,10,22);
    if(w>0){
      Vec tip=rim(top,a,.17f*drop,-drop);
      if(d.sprig){
        d.sprig(d.context,top,tip,1.83f*w,unsigned(a&1)<<2);
        return;
      }
      Vec elbow=rim(top,a+4,w,-.38f*drop);
      d.tri(top,elbow,tip,blade(a+2));
    }
    return;
  }
  Vec b=rim(top,a,.13f*drop,-drop*.56f),tip=rim(b,a+6,.095f*drop,-drop*.44f);
  if(d.extended&&d.distance2(top)>=144){
    if(d.near(top,22))d.line(top,tip,Lime,3);
    return;
  }
  d.line(top,b,Lime,6);d.line(b,tip,Amber,4);
  for(int i=0;i<n;++i) {
    float spread=d.extended?fold(leafRange(d,top),6,8.f+.7f*((a+3*i)&3)):1;
    if(spread<=0)continue;
    const float t=float(i+1)/float(n+1);
    Vec p=t<.56f?rim(top,a,.23f*t*drop,-t*drop):rim(b,a+6,.22f*(t-.56f)*drop,(.56f-t)*drop);
    int k=(i&1?8:0)+a+i;
    float r=(.47f-.23f*t)*(.81f+.12f*((i+a)&3))*spread;
    Vec centre=rim(p,k,.54f*r,-.14f*r);
    d.quad(p,rim(centre,k-4,.44f*r,-.31f*r),rim(p,k,r,-r),rim(centre,k+4,.47f*r,0),blade(i+a));
  }
}

// Heliconia bracts alternate on opposite sides of a scarlet stem. The gold
// edges remain visible on the hardware's smaller moving frames.
inline void lobster(Trim& d,Vec p,int seed,float h) {
  if(d.broad){
    const float rr=d.distance2(p);
    float w=.28f*h*fold(rr,13,28);
    if(w<=0)return;
    Vec stem=rim(p,seed,.21f*h,.46f*h),tip=v(stem,0,.63f*h,0);
    d.line(p,stem,Lime,5);
    if(d.sprig){
      d.sprig(d.context,tip,stem,1.88f*w,3|(unsigned(seed&1)<<2));
      return;
    }
    d.tri(stem,tip,rim(stem,seed,w,.34f*h),0xe13a23);
    float bud=w*fold(rr,9,17);
    if(bud>0)d.tri(toward(stem,tip,.34f),tip,rim(stem,seed+8,bud,.48f*h),0xf99237);
    return;
  }
  Vec stem=rim(p,seed,.21f*h,.46f*h);
  const float dist=d.extended?d.distance2(p):0;
  if(dist>=28*28)return;
  if(dist<144){d.line(p,stem,Lime,8,2);d.line(stem,v(stem,0,h*.57f,0),Red,8);}
  else d.line(p,stem,Lime,4);
  for(int j=0;j<6;++j){
    float spread=d.extended?fold(dist,8,j==0?28.f:12.4f-.57f*j):1;
    if(spread<=0)continue;
    int a=seed+(j%2)*8;
    Vec base=v(stem,0,j*.10f*h,0),tip=rim(base,a,h*(.26f-.02f*j)*spread,h*.22f);
    Vec l=rim(base,a,.19f*h*spread,.01f*h);
    d.quad(base,l,tip,rim(base,a+4,.056f*h*spread,.12f*h),j<3?0xe22d28:0xfa7622);
    if(spread>.26f&&dist<144)d.line(tip,v(tip,0,.06f*h,0),Gold,int(8*spread),2);
  }
}

// The footprint sits on top of the load-bearing bed. Branches start inside
// the bent trunk so neither an open root nor an unsupported tip is visible.
inline void fig(Trim& d,Vec base,Vec crown,int seed,float r){
  const bool close=d.near(base,d.extended?13.f:d.detail==2?8.2f:6.6f);
  float h=crown.y-base.y;
  Vec bend=rim(base,seed,r*.32f,h*.38f);
  Vec shoulder=rim(v(base,.46f*(crown.x-base.x),h*.65f,.46f*(crown.z-base.z)),
                   seed-5,r*.56f,0);
  for(int i=0;i<16;i+=4){
    // Each two adjacent points on the diamond cross-section satisfy
    // nx*x+nz*z=radius in local space. The closed trunk hides its back.
    auto exposed=[&](Vec lo,float a,Vec hi,float b){
      if(!d.extended)return true;
      float nx=(i==0||i==12)?1.f:-1.f,nz=i<8?1.f:-1.f;
      float u=nx*(d.w.x-lo.x)+nz*(d.w.z-lo.z)-a;
      float slope=nx*(hi.x-lo.x)+nz*(hi.z-lo.z)+b-a;
      return (u+.02f)*(hi.y-lo.y)>=slope*(d.w.feet+1.43f-lo.y);
    };
    Vec foot=rim(base,i,r,0),m=rim(bend,i,r*.71f,0);
    Vec knot=rim(shoulder,i,r*.63f,0),a=rim(crown,i,r*.34f,0);
    if(exposed(base,r,bend,r*.71f))d.quad(foot,rim(base,i+4,r,0),rim(bend,i+4,r*.71f,0),m,i&4?0x2c2421:0x493629);
    if(exposed(bend,r*.71f,shoulder,r*.63f))d.quad(m,rim(bend,i+4,r*.71f,0),rim(shoulder,i+4,r*.63f,0),knot,i&4?0x382724:0x61412b);
    if(exposed(shoulder,r*.63f,crown,r*.34f))d.quad(knot,rim(shoulder,i+4,r*.63f,0),rim(crown,i+4,r*.34f,0),a,i&4?0x29241c:0x4e3219);
    if(d.thicket&&i==(seed&3)*4){
      // A vine follows the bark of the exposed trunk while the four
      // load-bearing sides still have real depth on the way around.
      clump(d,knot,foot,1.34f*r,17,seed);
    }else if(!d.thicket&&close&&(!d.broad||(i&4))){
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
  if(!d.extended||d.w.feet+1.43f>=crown.y)d.quad(rim(crown,0,r*.34f,0),rim(crown,4,r*.34f,0),
         rim(crown,8,r*.34f,0),rim(crown,12,r*.34f,0),0x805034);
  if((!close&&!d.extended)||crown.y-base.y<3)return;
  for(int i=0;i<3;++i){
    if(d.thicket&&i!=1)continue;
    if(d.broad&&i==2)continue;
    float sprout=d.extended?fold(d.distance2(base),10.7f,13.f+.55f*i):1;
    if(sprout<=0)continue;
    Vec q=rim(bend,seed+i*5,r*.17f,.06f*i);
    Vec end=rim(q,seed+i*5,1.62f*r*sprout,1.06f*r*sprout);
    d.tri(q,v(q,0,.23f,0),end,0x664630);
    rosette(d,end,1.49f*r*sprout,seed+i*5,6);
    if(i==1)pendant(d,end,.95f*r*sprout,seed+5);
  }
}

inline void crown(Trim& d,Vec p,float r,int seed) {
  if(!d.visible(p,r,16))return;
  if(d.thicket){
    // Offset two tiers in depth, with a longer lower fringe and a
    // separate branch on the opposite side of the trunk.
    Vec lip=rim(p,seed,.47f*r,-.08f*r);
    clump(d,v(p,0,.66f*r,0),v(p,0,-.46f*r,0),1.79f*r,16,seed);
    clump(d,v(lip,0,.29f*r,0),v(lip,0,-.55f*r,0),1.19f*r,16,seed+1);
    d.tri(p,rim(p,seed+5,.56f*r,.09f*r),rim(p,seed+7,.94f*r,-.52f*r),blade(seed+2));
    return;
  }
  for(int i=0;i<8;++i){
    float frac=d.extended&&(i&1)?fold(d.distance2(p),10,26.f+1.22f*i):1;
    if(frac<=0)continue;
    const int a=seed+i*2;
    float span=r*(.77f+.09f*(i%4)),h=r*(.16f+.085f*(i%4));
    Vec mid=rim(p,a,span*.55f,h),tip=rim(p,a,span,h-.58f*r);
    Vec l=rim(mid,a+4,.21f*span*frac,-.04f*r),q=rim(mid,a-4,.20f*span*frac,.04f*r);
    if(d.broad){
      d.tri(p,rim(mid,a+4,.39f*span*frac,0),tip,blade(i+seed));
      continue;
    }
    if(d.extended&&!d.near(p,10)){d.quad(p,l,tip,q,blade(2*i+seed*2));continue;}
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

// A split limb shows a dark underside and a narrow ridge of exposed bark.
// Shared offsets at forks keep a continuous profile when seen from below.
inline void bough(Trim& d,Vec a,Vec b,float start,float end){
  Vec lo=v(a,0,-start,0),hi=v(a,0,start,0);
  Vec low=v(b,0,-end,0),high=v(b,0,end,0);
  d.quad(lo,low,high,hi,0x382920);
  d.quad(lo,low,v(low,0,end*.5f,end),v(lo,0,start*.5f,start),0x191e17);
  if(d.near(a,5))d.quad(hi,high,v(high,0,-end*.6f,-end*.32f),
                         v(hi,0,-start*.6f,-start*.32f),0x6c5230);
}

inline void snag(Trim& d,Vec p,Vec knee,Vec tip,int dir){
  Vec edge=v(p,.07f*dir,-.15f,-.04f),cut=v(knee,-.036f*dir,-.08f,-.03f);
  d.quad(p,knee,cut,edge,0x483322);
  d.tri(knee,cut,tip,0x8b653c);
  d.tri(knee,cut,v(knee,.41f*dir,-.57f,-.12f),0x68462c);
}

// Under the dead wood, long strap leaves fold towards the dark side of
// the trunk. Use a visible silhouette in place of a bright outline.
inline void shadeFan(Trim& d,Vec p,float reach,int seed){
  if(d.thicket){
    float width=reach*fold(d.distance2(p),18,30);
    if(width>0){
      clump(d,v(p,0,.24f*reach,0),rim(p,seed,.17f*reach,-.82f*reach),
            1.63f*width,16,seed);
      d.tri(p,rim(p,seed+5,.55f*reach,.1f*width),rim(p,seed+6,reach,-reach*.83f),0x163e2f);
    }
    return;
  }
  static constexpr unsigned pigment[]={0x102b24,0x245336,0x0d3b31,0x193823,
                                       0x376843,0x162d1c,0x4a652d,0x27543a};
  if(d.broad){
    const float rr=leafRange(d,p);
    for(int i=0;i<4;i++){
      const int a=seed+4*i,k=(seed+i*5)&7;
      float w=fold(rr,10,18.f+1.74f*k);
      if(w<=0)continue;
      float length=reach*(.62f+k*.073f);
      Vec tip=rim(p,a+1,length,-reach*(.51f+.173f*((i+seed)%4)));
      Vec lobe=rim(p,a,.61f*length,.04f*reach);
      d.tri(p,rim(lobe,a+4,.4f*length*w,0),tip,pigment[k]);
      if(i==2){
        d.tri(p,tip,rim(lobe,a-4,.23f*length*w,0),pigment[(k+5)&7]);
        d.line(p,tip,Lime,2);
      }
    }
    return;
  }
  const bool close=d.extended?leafRange(d,p)<49.f:d.near(p,d.detail==2?7.f:5.5f);
  for(int i=0;i<(close||d.extended?7:5);++i){
    const int a=seed+(close||d.extended?2:3)*i,k=(seed+i*5)&7;
    const float spread=d.extended?fold(leafRange(d,p),8,18.f+1.74f*k):1;
    if(spread<=0)continue;
    const float length=reach*(.61f+k*.071f);
    Vec spine=rim(p,a,length*.61f,reach*(k%3)*.08f);
    Vec left=rim(spine,a+4,length*.221f,-.04f*reach);
    Vec right=rim(spine,a-4,length*.203f,.04f*reach);
    Vec end=rim(p,a+1,length,reach*(-.51f-.173f*((i+seed)%4)));
    if(d.extended&&!close){
      const float crease=fold(leafRange(d,p),7,10.f+.38f*k);
      Vec c=toward(p,end,.46f);
      Vec l=rim(c,a+4,length*.34f*spread,0),r=rim(c,a-4,length*.24f*spread,0);
      if(crease>0){
        l=toward(l,left,crease);r=toward(r,right,crease);
        d.tri(p,l,r,pigment[k]);
        d.tri(l,r,end,tint(pigment[k],pigment[(k+5)&7],crease));
      }else d.quad(p,l,end,r,pigment[k]);
    }else if(close){
      d.tri(p,left,right,pigment[k]);
      d.tri(left,right,end,pigment[(k+5)&7]);
      if(i==3||i==6)d.line(spine,end,Lime,3);
    }else{
      Vec c=v(p,(end.x-p.x)*.46f,(end.y-p.y)*.46f,(end.z-p.z)*.46f);
      d.quad(p,rim(c,a+4,length*.34f,0),end,rim(c,a-4,length*.24f,0),pigment[k]);
    }
  }
}

// Thin roots hang past the last leaves. Colour comes from the mesh, so a
// whole tangle can drop into shadow without turning into luminous wires.
inline void beard(Trim& d,Vec p,float drop,int seed){
  const float swing=.09f*((seed%5)-2);
  Vec curl=v(p,swing,-drop*.31f,-.14f);
  Vec turn=v(curl,-swing-.09f,-drop*.39f,.19f);
  Vec end=v(p,-swing,-drop,-.23f);
  if(d.thicket){
    clump(d,p,end,seed&1?.94f:.63f,seed&1?10:0,seed);
    return;
  }
  if(d.broad){
    d.tri(p,v(turn,.13f,0,.06f),end,0x4b4b25);
    if(seed&1)ivy(d,p,turn,seed,.52f*fold(d.distance2(p),7,14));
    return;
  }
  Vec edge=v(p,.084f,0,.025f),q=v(curl,.072f,0,.022f),r=v(turn,.041f,0,.013f);
  d.quad(p,curl,q,edge,0x4b4b25);
  d.quad(curl,turn,r,q,0x403b1f);
  d.tri(turn,end,r,0x64482a);
  if((seed&1)&&d.near(p,d.extended?14.f:7.f))
    ivy(d,p,turn,seed,d.extended?.47f*fold(d.distance2(p),7,14):.47f);
  if(d.near(p,6)){
    d.tri(q,curl,v(turn,-.22f,-.12f,.13f),0x8a673b);
    d.tri(turn,r,v(end,.28f,.21f,-.12f),0x392821);
  }
}

inline void courtyard(Trim& d){
  // The west fig broke above the lift. Its forks frame a clear opening
  // under the high leaves and the walking line at z=9.5 remains open.
  Vec west{10,6,11.86f},stump{10.51f,9.74f,12.26f};
  if(d.visible({10,8,12},3.8f,10)){
    fig(d,west,stump,4,.91f);
    Vec elbow{11.26f,9.1f,11.54f},end{12.79f,8.79f,11.92f};
    bough(d,v(stump,-.17f,-.72f,-.18f),elbow,.26f,.19f);
    bough(d,elbow,end,.19f,.086f);
    snag(d,elbow,v(elbow,.46f,.66f,-.13f),{12.35f,9.83f,11.13f},1);
    snag(d,stump,{10.42f,10.31f,12.42f},{10.91f,10.87f,12.19f},-1);
    snag(d,end,{13.19f,8.42f,12.04f},{13.91f,8.49f,12.37f},1);
    rosette(d,stump,1.41f,6,6);
    feather(d,elbow,5,1.71f,.56f,9);
    if(d.near(west,d.extended?20.f:10.f)){
      beard(d,end,1.19f,5);
      ivy(d,elbow,v(west,.67f,.24f,-.29f),6,.57f);
      taro(d,v(west,.36f,0,.83f),3,.98f,3);
    }
  }
  if(d.visible({10,6,10.5f},2,10)){
    Vec base{10.43f,6,10.61f};
    rosette(d,base,.92f,11,7);
    lobster(d,v(base,.27f,0,.06f),1,1.51f);
    ivy(d,{10.9f,6,10},{10.29f,5.19f,9.89f},10,.37f);
    feather(d,v(west,.38f,.9f,-.33f),1,1.47f,-.46f,6);
  }
  if(d.visible({9.5f,9,6.6f},2,9)){
    Vec shelf{9.46f,9,6.57f};
    rosette(d,shelf,1.16f,4,6);
    ivy(d,shelf,{9.9f,7.19f,6.96f},8,.44f);
    feather(d,shelf,9,1.38f,-.87f,5);
  }
  if(d.visible({12,5,13},1.6f,9)){
    Vec corner{12.14f,5.02f,12.89f};
    rosette(d,corner,1.22f,8,7);
    feather(d,corner,6,1.06f,.56f,11);
  }

  // The surviving tree leans across the east bank. A broken side limb
  // reaches toward the viewer and a shorter one trails down to the drain.
  // Leave the low view to the fractured drain at (18.9,6.5,13.5) open.
  Vec foot{21,6,11.91f},head{19.37f,10.61f,10.44f};
  if(d.visible({20,8.5f,10.3f},4.7f,9)){
    fig(d,foot,head,11,.97f);
    crown(d,head,3.29f,13);
    Vec hinge{18.73f,9.54f,9.29f},fork{17.62f,8.78f,8.41f};
    Vec spur{16.48f,8.66f,7.96f};
    bough(d,head,hinge,.32f,.23f);
    bough(d,hinge,fork,.23f,.16f);
    bough(d,fork,spur,.16f,.058f);
    snag(d,spur,{16.02f,8.94f,7.73f},{15.29f,9.02f,7.91f},-1);
    snag(d,fork,{17.13f,8.51f,8.48f},{16.71f,8.03f,8.52f},-1);
    Vec knot{19.41f,8.02f,11.17f},hook{18.37f,7.87f,10.63f};
    bough(d,{20.9f,7.73f,11.65f},knot,.26f,.19f);
    bough(d,knot,hook,.19f,.067f);
    snag(d,hook,{17.71f,8.02f,10.39f},{17.32f,7.92f,10.21f},-1);
    shadeFan(d,hinge,1.89f,3);
    shadeFan(d,knot,.97f,10);
    shadeFan(d,fork,1.24f,1);
    beard(d,hinge,2.73f,1);
    beard(d,fork,1.36f,4);
    beard(d,knot,2.93f,5);
    beard(d,hook,.93f,7);
    if(d.near(knot,d.extended?19.4f:6.5f)){
      taro(d,v(foot,-.68f,0,.24f),7,1.02f,5);
      ivy(d,knot,v(foot,-1.02f,-.63f,-.34f),6,.66f);
      feather(d,hinge,10,1.68f,-.22f,7);
      pendant(d,knot,.83f,3);
    }
    // Wind pushed a second branch back toward the exposed pipework. The
    // fork stays above the scupper from the entire approach to the water.
    Vec fork2{17.85f,9.19f,12.64f},crook{16.62f,9.54f,13.84f};
    bough(d,head,fork2,.19f,.13f);
    bough(d,fork2,crook,.13f,.061f);
    snag(d,crook,{15.88f,9.13f,14.01f},{15.41f,9.14f,13.97f},-1);
    shadeFan(d,fork2,1.62f,11);
    beard(d,fork2,1.65f,3);
  }
  if(d.visible({21,6,10.6f},2.1f,8)){
    Vec bank{20.8f,6,10.46f};
    rosette(d,bank,1.49f,3);
    feather(d,bank,2,1.56f,.82f,6);
    ivy(d,{20.19f,6,10},{20.85f,5.21f,9.91f},3,.54f);
    runner(d,{21.71f,6,10},.81f,11,4);
  }
  if(d.visible({21,8,6.71f},3.3f,7)){
    Vec shelf{22.46f,9,6.53f},arm{20.28f,8.83f,6.14f};
    bough(d,shelf,arm,.24f,.13f);
    snag(d,arm,{19.54f,8.52f,6.3f},{18.82f,8.31f,6.06f},-1);
    shadeFan(d,arm,1.82f,6);
    beard(d,arm,2.27f,6);
    veil(d,{21.98f,9,7.08f},4,5,1.71f,2.72f);
  }
}

inline void flume(Trim& d){
  // Giant orchids grow along the two burst risers. Water stays visible
  // between them, under the torn pipe bridge.
  for(int side:{-1,1}){
    Vec anchor{side<0?12.6f:18.46f,9.14f,16.72f};
    if(!d.visible(anchor,2.8f,9))continue;
    rosette(d,anchor,side<0?1.27f:1.69f,side+5);
    ivy(d,v(anchor,0,0,-.2f),v(anchor,0,-3.68f,-.27f),side+4,.68f);
    taro(d,anchor,side<0?10:14,1.25f,4);
    pendant(d,v(anchor,-side*.21f,0,-.12f),side<0?1.96f:1.59f,side+2);
    if(d.near(anchor,d.extended?20.f+2*side:7.f)){
      runner(d,v(anchor,-side*.28f,0,-.06f),2.78f,side+8,6);
      feather(d,v(anchor,0,-1.83f,-.21f),side<0?11:13,1.56f,-.72f,4);
    }
  }
  // Keep a continuous blue channel down the middle and let the plants
  // colonise the joints in the retaining wall, all the way to the top.
  for(int k=0;k<8;++k)for(int side:{-1,1}){
    const int seed=k*3+side+4;
    Vec p{15.5f+2.1f*side,6.f+k,16.24f+2*k+.28f*(seed%4)};
    if(!d.visible(p,1.7f,8))continue;
    if(k!=2||side<0)rosette(d,p,(k%3==1?1.32f:1.06f),seed,7);
    if((k+side+2)%3==0)lobster(d,p,seed,1.58f);
    if(!d.near(p,d.extended?16.f+1.34f*(seed&3):7.f))continue;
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
    if(d.w.feet>10||!d.visible(p,1.55f,7,3))continue;
    if(d.extended&&!d.near(p,12)){
      ivy(d,p,v(p,.09f*side,-2.01f,.67f),4+side,.47f);
      continue;
    }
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
  if(!d.visible(v(p,0,-1,0),2.3f,7,2))return;
  if(d.extended&&!d.near(p,12)){
    ivy(d,p,v(p,.12f*side,-2.48f,-.22f),k,.61f);
    return;
  }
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
    if(d.visible(p,2.85f,10,3)&&(d.w.feet>=7||d.w.x>=9||d.w.z<12)){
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
    if(d.w.feet<11&&d.visible(q,2,8,3)){
      rosette(d,q,1.38f,j*3);
      runner(d,v(q,.36f,0,-.65f),1.67f,j);
      if(!d.extended||d.near(q,12))rosette(d,v(q,.92f,-1.98f,-.21f),.98f,5+j);
      feather(d,q,1,1.82f,-.46f,3);
      if(j>0)veil(d,{11.97f,8.95f,z+.78f},4,j+2,2.6f,2.23f);
    }
    // Shaded passages. Creepers wrap the pier above the visitor's head,
    // spilling down both sides of the passage without hiding the lifts.
    // Shorter extensions here and in the dry bay behind solid piers.
    Vec pier{4.98f,7.87f,z+.53f};
    if(d.w.feet<7&&d.visible(pier,2.39f,9,1)){
      runner(d,pier,2.49f,2+j,7);
      runner(d,v(pier,.22f,0,.94f),1.61f,1,5);
      const float taper=d.extended?fold(d.distance2(pier),8,12):1;
      if(taper>0){
        rosette(d,pier,.98f*taper,j,6);
        rosette(d,v(pier,0,-1.28f,.84f),.74f*taper,6+j);
        taro(d,v(pier,0,-1.92f,-.34f),1,.83f*taper,2+j);
      }
      ivy(d,pier,v(pier,.11f,-2.78f,-.65f),j+5,.64f);
      if(j%2==0&&taper>0)pendant(d,v(pier,.14f,-.28f,.08f),1.64f*taper,4);
    }
    Vec post{7.92f,7.83f,z+.3f};
    if(d.w.feet<7&&d.visible(post,1.82f,9,1.5f)){
      ivy(d,post,v(post,-.14f,-2.65f,.44f),8+j,.59f);
      const float taper=d.extended?fold(d.distance2(post),8,12):1;
      if(taper>0){
        rosette(d,v(post,-.04f,-.85f,0),1.09f*taper,j*3);
        feather(d,post,10,1.59f*taper,-.91f*taper,4);
        rosette(d,v(post,-.12f,-1.97f,-.13f),.84f*taper,j+3,6);
        if(j%2)lobster(d,v(post,-.19f,-2.53f,-.17f),5,1.12f*taper);
      }
    }
    if(d.w.feet<7&&d.visible({6.5f,7,z+1},2.4f,9,1)) {
      for(int i=0;i<4;++i){
        Vec hook{5.23f+.82f*i,7.97f,z+.98f+.11f*i};
        float spread=d.extended&&i?fold(d.distance2(hook),7,11):1;
        if(spread<=0)continue;
        rosette(d,hook,(.75f+.17f*(i%2))*spread,i+j,5);
        ivy(d,hook,v(hook,.18f,i==0||i==3?-1.34f:-.5f,0),i+j,.41f*spread);
      }
    }
  }
}

// Pendant moth orchids have two lateral wings, a swept dorsal sepal, a
// darkened pouch and a gold column. They open towards the end of the aisle.
inline void moth(Trim& d,Vec p,float r,int sign,bool white){
  if(d.thicket&&d.w.feet<7){
    // Lower terraces see flower spikes at the glazed gallery sill.
    // Keep full sculpted blossoms on their own walkable deck.
    clump(d,v(p,0,1.02f*r,0),v(p,0,-.61f*r,0),1.92f*r,11,sign);
    return;
  }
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
  Vec elbow=v(p,-sign*.25f,1.45f,0),tip=v(p,-sign*.82f,1.9f,.54f);
  // From the flooded floor only the tall spikes project above the
  // gallery sill. Directly under the vault the deck hides even those.
  if(d.w.feet<7&&d.w.x>=20&&d.w.x<30&&d.w.z>=14&&d.w.z<41)return;
  d.line(p,elbow,Lime,8,2);d.line(elbow,tip,Lime,7);
  moth(d,tip,.68f,-1,i%3==1);
  if(d.w.feet<7)return;
  rosette(d,p,1.79f,i+2);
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
      if(d.near(p,d.extended?16.f:8.f))veil(d,v(p,-.12f,0,.91f),4,j+3,2.47f,2.34f);
      runner(d,v(p,-.1f,0,-.34f),1.98f,j);
      if(j%2==0)feather(d,p,7,1.85f,-1.28f,2+j);
      else pendant(d,v(p,-.23f,0,-.16f),1.68f,8+j);
    }
    // Dry bay. Spilling ivy at the light shafts gives way to rust-brown
    // grass on the fallen beams. Keep the break in the lintel visible.
    Vec q{29,7.74f,p.z};
    if(d.w.feet<7&&d.visible(q,2,11,1)){
      if(d.extended&&!d.near(q,13)){
        ivy(d,q,v(q,0,-2.62f,.19f),j+3,.61f);
        continue;
      }
      veil(d,q,4,6+j,1.92f,2.62f);
      rosette(d,v(q,0,-.19f,.4f),1.27f,j,8);
      feather(d,q,9,1.88f,-1.46f,j+4);
      taro(d,v(q,0,-2.17f,0),6,1.39f,j+2);
      if(j==2||j==4)lobster(d,v(q,0,-2.59f,0),11,1.64f);
    }
  }
  if(d.w.feet<7&&d.visible({24,7,20},3,11,1)){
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
