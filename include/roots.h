#pragma once
#include "ship.h"

namespace atlas {
namespace undergrowth {
// Sixteen fixed bearings shared by the curled roots, rosettes and caps.
inline float wave(int i){
  static constexpr float sine[]={0,.383f,.707f,.924f,1,.924f,.707f,.383f,
                                0,-.383f,-.707f,-.924f,-1,-.924f,-.707f,-.383f};
  return sine[i&15];
}
inline Vec offset(Vec a,float x,float y,float z){return {a.x+x,a.y+y,a.z+z};}
inline Vec radial(Vec a,int i,float r,float h=0){
  return offset(a,r*wave(i+4),h,r*wave(i));
}

// The large fruiting bodies have an offset stem, domed cap, a fluted
// skirt and luminous gills. Small satellite caps nest under the rim.
inline void cap(Trim& d,Vec p,float h,int type,int level){
  struct Spores {unsigned top,shade,gills;Ink light;};
  static constexpr Spores spores[]={
    {0x41d4c2,0x17647b,0x39867d,Aqua}, {0xf69036,0x942431,0xb05d32,Amber},
    {0xee77b1,0x702e72,0x914aae,Pink}, {0xbbd950,0x3c7f43,0xc08c30,Lime}};
  const auto& c=spores[type];
  const int step=level==2?2:4;
  Vec neck=radial(p,type*5,.15f*h,h*.68f);
  Vec tip=offset(neck,h*.04f,h*.32f,-.08f*h);
  for(int j=0;j<16;j+=4){
    d.quad(radial(p,j,h*.14f),radial(p,j+4,h*.14f),
           radial(neck,j+4,h*.066f),radial(neck,j,h*.066f),j<8?0x8b5845:0xe4b783);
  }
  for(int j=0;j<16;j+=step){
    auto edge=[&](int a){
      return radial(neck,a,.58f*h,h*(wave(a+type)*.092f+wave(a*2)*.034f));
    };
    Vec a=edge(j),b=edge(j+step);
    const unsigned shade=(j+type*2)%16<8?c.top:c.shade;
    if(level==2){
      Vec l=radial(neck,j,h*.4f,h*.22f),r=radial(neck,j+step,h*.4f,h*.22f);
      d.quad(a,b,r,l,shade);
      d.tri(l,r,tip,c.top);
      if(j%4==0)d.line(l,radial(l,j,.055f*h,-.035f*h),Ice,11,2);
    }else d.tri(a,b,tip,shade);
    if(level){
      Vec stem=offset(neck,0,-.18f*h,0);
      d.tri(a,b,stem,j%4?c.gills:c.shade);
      d.line(offset(stem,0,-.06f,0),a,c.light,10);
      if(level==2)d.line(offset(stem,0,-.04f,0),offset(edge(j+1),0,-.04f,0),Ice,6);
    }
    d.line(a,b,c.light,12);
  }
}

// Broad fronds curve out from the masonry. Their undersides darken
// below the bends, leaving the pale growing tips picked out in the dark.
inline void rosette(Trim& d,Vec p,float r,int seed,int n){
  for(int j=0;j<n;++j){
    int a=seed+6*j;
    float h=r*(.47f+.18f*((seed+j)%5));
    Vec mid=radial(p,a,.39f*r,h*.86f),tip=radial(p,a+1,r,h*.55f);
    Vec l=radial(mid,a+4,r*.16f),b=radial(mid,a-4,r*.21f);
    d.tri(p,l,b,j%2?0x164d44:0x286749);
    d.tri(l,b,tip,j%3==0?0x9bc342:j%3==1?0x338754:0x30a681);
    if(!(j%2))d.line(mid,tip,Lime,5);
  }
}

inline void colony(Trim& d,Vec p,int kind,int seed){
  if(!d.visible(offset(p,0,.42f,0),1.64f,12))return;
  bool close=d.near(p,d.detail?6.1f:4.5f),medium=d.near(p,8.2f);
  float h=(p.y<2?.95f:1.24f)+(seed%3)*.16f;
  cap(d,p,h,kind,medium&&d.detail?2:medium?1:0);
  if(!medium)return;
  cap(d,radial(p,seed,.54f),h*.57f,kind,close?1:0);
  rosette(d,radial(p,seed+8,.3f),.92f,seed,close?7:4);
  if(!close)return;
  cap(d,radial(p,seed+5,.56f),h*.42f,(kind+1)%4,0);
  // Fine spore stalks rise through the understorey.
  for(int j=0;j<7;++j){
    Vec base=radial(p,seed+3*j,.56f);
    Vec tip=radial(base,seed+3*j,.21f,.24f+.08f*((j*5+seed)%7));
    d.line(base,tip,Lime,5);
    d.line(tip,offset(tip,.02f,.046f,.01f),j%2?Gold:Aqua,10,2);
  }
}

// Branching fishtail ferns. Paired pinnae grow along the curved rachis,
// each torn tip a little shorter and narrower towards the end.
inline void fern(Trim& d,Vec base,int dir,float size){
  Vec stem=base;
  for(int j=1;j<=6;++j){
    Vec next=radial(base,dir,size*(.07f*j+.021f*j*j),size*wave(j)*.85f);
    d.line(stem,next,Lime,7);
    for(int side:{-1,1}){
      float width=size*(.46f-j*.052f);
      Vec tip=radial(next,dir+side*3,width,-.08f);
      Vec edge=radial(stem,dir+side*4,width*.25f,.06f);
      d.quad(stem,edge,tip,next,side==-1?(j<4?0x187451:0x64ab3d):
                                         (j<4?0x2e9047:0xadd643));
      if(d.detail&&!(j&1))d.line(stem,tip,Lime,4);
    }
    stem=next;
  }
}

// Hanging fruit staggered below a curtain of glossy leaves.
inline void curtain(Trim& d,Vec base,int seed,float span){
  if(!d.visible(offset(base,0,-.73f,0),1.66f,9))return;
  const bool close=d.near(base,d.detail?6.f:4.5f);
  int n=close?6:4;
  for(int i=0;i<n;i++){
    int a=seed+i*5;
    Vec start=radial(base,a,span*(.31f+.15f*(i%4)),0);
    Vec mid=radial(start,a+3,.16f,-.34f);
    Vec tip=radial(start,a-1,.25f,-.74f-.22f*((i+seed)%5));
    d.line(start,mid,Lime,5);d.line(mid,tip,Lime,6);
    d.quad(start,radial(mid,a+4,.18f),radial(mid,a,.34f,-.36f),
           radial(mid,a-4,.18f),i%2?0x327639:0x165448);
    if(close){
      d.tri(mid,radial(mid,a+1,.28f,-.29f),tip,0x5ca138);
      d.line(mid,radial(mid,a+1,.29f,-.19f),Lime,5);
    }
    if(i%2==0){
      Vec low=offset(tip,0,-.27f,0);
      d.quad(tip,radial(tip,a,.115f,-.11f),low,radial(tip,a+8,.115f,-.11f),
             seed%2?0xd64088:0xd99022);
      d.line(tip,low,seed%2?Pink:Gold,12,2);
      d.line(low,offset(low,0,-.094f,0),Gold,12);
    }
  }
}

// The creeping stems braid around corners, ending in sprays of broad
// leaves. Paired bark planes shade the rope from either side of a pier.
inline void liana(Trim& d,Vec p,int phase,float radius,float drop){
  Vec from=p;
  for(int j=1;j<=6;++j){
    float width=.19f-.02f*j;
    Vec to=radial(p,phase+j*2,radius*(.47f+j*.1f),-drop*j/6);
    Vec a=offset(from,width,0,0),b=offset(to,width-.02f,0,0);
    d.quad(from,a,b,to,j%2?0x7d5333:0x573828);
    d.quad(from,offset(from,0,0,width),offset(to,0,0,width-.02f),to,0x492f27);
    d.line(a,b,Lime,4);
    if(j>1){
      int t=phase+5*j;
      Vec mid=radial(to,t,.24f,.025f);
      d.quad(to,radial(mid,t+4,.13f),radial(to,t+1,.44f,-.26f),
             radial(mid,t-4,.11f),j%2?0x3b9963:0x79b13c);
    }
    from=to;
  }
}

// Each buttress spreads a thick runner and a thinner branching tendril
// across the deck. The gold trail stays visible between the two banks.
inline void runner(Trim& d,Vec p,int bearing,int seed,float length){
  if(!d.visible(p,length+.1f,5.6f))return;
  Vec last=p,left=radial(p,bearing+4,.15f),crown=offset(p,0,.22f,0);
  Vec right=radial(p,bearing-4,.16f);
  for(int j=1;j<=5;j++){
    int dir=bearing+int(1.6f*wave(seed+3*j));
    Vec a=radial(last,dir,length*.2f);
    float r=.18f-.028f*j;
    Vec l=radial(a,dir+4,r),h=offset(a,0,r,0),b=radial(a,dir-4,r);
    d.quad(left,crown,h,l,j%2?0x5a3826:0x75422b);
    d.quad(right,crown,h,b,0x452e20);
    d.line(crown,h,Amber,4);
    if(j%2==0){
      Vec sprout=radial(a,dir-3,.45f,.12f);
      d.line(h,sprout,Lime,5);
      for(int k=0;k<3;++k){
        Vec tip=radial(sprout,dir+k*5,.26f,.2f+.11f*k);
        d.tri(sprout,radial(sprout,dir+k*5+4,.13f,.12f),tip,k%2?0x28954c:0x789c31);
      }
    }
    left=l;right=b;last=a;crown=h;
  }
}

// Condenser outfalls grown into the retaining walls. The open ends of
// the old bronze tubes feed shallow blue pools with expanding ripples.
inline void outfall(Trim& d,Vec p,int dir){
  if(!d.visible(p,2.21f,12))return;
  bool close=d.near(p,d.detail?7.3f:5.7f);
  auto place=[&](float u,float v,float depth){
    return offset(p,u*wave(dir)+depth*wave(dir+4),v,
                  -u*wave(dir+4)+depth*wave(dir));
  };
  auto circle=[&](int i,float r,float depth){
    return place(wave(i+4)*r,wave(i)*r,depth);
  };
  const int step=close?1:2;
  for(int i=0;i<16;i+=step){
    Vec a=circle(i,.84f,.22f),b=circle(i+step,.84f,.22f);
    Vec u=circle(i,.62f,.24f),v=circle(i+step,.62f,.24f);
    d.quad(a,b,v,u,i<8?0xae713a:0x643923);
    d.tri(u,v,p,0x0b262b);
    d.line(u,v,Aqua,8);
    if(close&&!(i%2))d.line(circle(i,.71f,.25f),circle(i,.78f,.25f),Gold,9,2);
  }
  for(int i=0;i<5;++i){
    float x=-.5f+.2f*i;
    Vec edge=place(x,-.29f,.29f);
    Vec toe=place(x*1.25f,-1.56f,.68f);
    d.quad(edge,place(x+.2f,-.29f,.29f),place((x+.2f)*1.25f,-1.56f,.68f),toe,
           i%2?0x176271:d.active?0x70cede:0x419991);
    float flow=((d.w.tick*(d.active?3:2)+i*19)%83)/83.f;
    Vec drop=place(x+.08f,-.35f-flow,.36f+.32f*flow);
    d.line(drop,place(x+.08f,-.61f-flow,.47f+.32f*flow),Ice,11,2);
  }
  for(int j=0;j<16;j+=2){
    auto water=[&](int i,float r){
      return place(wave(i+4)*r,-1.55f,.77f+.64f*r*wave(i));
    };
    d.tri(water(j,1.56f),water(j+2,1.56f),water(j,0),j%4?0x103e4c:0x20626a);
    float r=.36f+(d.w.tick%81)*.012f;
    Vec a=water(j,r),b=water(j+2,r);
    d.line(offset(a,0,.02f,0),offset(b,0,.02f,0),Aqua,7);
  }
  for(int side:{-1,1}){
    Vec bank=place(side*1.09f,-1.54f,.46f);
    rosette(d,bank,1.18f,dir+side+3,close?7:4);
    if(close){
      liana(d,place(side*.89f,1.46f,.13f),dir+side,.32f,side==1?2.47f:1.57f);
      fern(d,bank,dir+side*2,1.44f);
    }
  }
  if(!close)return;
  // Curling threads of mist hover above the lip of the pool.
  for(int j=0;j<17;++j){
    float lift=((d.w.tick+j*13)%103)*.01f;
    float u=wave(j*5)*.71f+lift*.22f;
    Vec a=place(u,lift-1.51f,.94f+lift*.24f);
    d.line(a,offset(a,.04f,.09f,-.03f),j%2?Ice:Aqua,11-int(7*lift));
  }
}
}

inline void rootGarden(Trim& d){
  using namespace undergrowth;
  // Fruiting colonies use the raised plinths, clear of both aisles.
  static constexpr int beds[][3]={{4,11,0},{10,11,2},{4,16,1},{10,16,0},
    {4,23,2},{10,23,3},{13,16,0},{18,16,1},{12,23,1},{18,23,2},
    {7,18,2},{24,18,1},{10,28,1},{19,28,0}};
  for(const auto& b:beds)colony(d,{b[0]+.48f,2,b[1]+.87f},b[2],b[0]+b[1]);
  static constexpr int banks[][3]={{4,7,1},{9,7,0},{3,14,2},{3,27,3},{11,12,0},
    {20,13,2},{5,33,1},{9,35,3},{17,29,2},{18,36,0},{27,18,1},{28,24,2},
    {26,34,3},{22,30,0}};
  for(const auto& b:banks)colony(d,{b[0]+.47f,1.01f,b[1]+.48f},b[2],b[0]+b[1]);
  // The west walk is crowded at shoulder height. Roots trail down from
  // the crossbeams and split into leaves where they reach the bare floor.
  for(float x:{5.13f,8.92f})for(int z:{11,16,23}){
    const int side=x<7?-1:1;
    Vec p{x,1.04f,z+.29f};
    if(!d.visible(offset(p,0,1.32f,0),1.96f,8))continue;
    fern(d,p,side<0?13:11,1.21f);
    rosette(d,p,.74f,z,5);
    runner(d,offset(p,0,-.035f,1.48f),4,z,2.38f);
    curtain(d,offset(p,side*.57f,2.98f,1.67f),z+side,.88f);
  }
  // Hang root ropes down the old copper risers. They wrap the solid
  // side of each elbow, leaving the marked centre of the walk open.
  for(int x:{8,11,20,23}){
    float z=x==8||x==23?18.5f:28.5f;
    Vec p{x+.5f,3.04f,z};
    if(!d.visible(p,2.32f,9))continue;
    for(int k:{0,4,8}){
      Vec q=radial(p,k,1.14f);
      if(!d.visible(offset(q,0,-.91f,0),1.44f,8))continue;
      liana(d,q,k+x,.39f,1.83f);
      if(d.near(q,6))fern(d,offset(q,0,-1.98f,0),k,1.06f);
    }
    curtain(d,offset(p,0,0,1.87f),x,1.35f);
    runner(d,offset(p,0,-2.03f,-.46f),x<16?13:11,x,2.41f);
  }
  // The flanking valve banks fill in behind the spokes. Keep the
  // centreline free all the way to the operating position.
  for(int s:{-1,1}){
    Vec p{15.5f+2.67f*s,3.95f,25.63f};
    curtain(d,p,s+6,1.04f);
    if(d.visible(p,2.65f,8)){
      liana(d,p,s+5,.42f,2.04f);
      fern(d,offset(p,-.5f*s,-2.94f,-.52f),s<0?14:10,1.48f);
      rosette(d,{15.5f+1.84f*s,1.01f,25.43f},1.12f,s+4,9);
      runner(d,{15.5f+s*1.78f,1.01f,25.5f},12,s,2.65f);
      // Creepers pull at the top seam. A broken spray of droplets
      // appears at the base of each collar as pressure comes back.
      Vec a{15.5f+2.3f*s,3.83f,25.79f};
      for(int j=0;j<8;++j){
        Vec b=offset(a,-s*.27f,.085f*wave(3*j+6),.08f*wave(j*5));
        d.quad(a,b,offset(b,0,-.11f,.04f),offset(a,0,-.12f,.04f),0x754225);
        d.line(a,b,Lime,6);
        Vec tip=offset(b,-.14f,-.2f-.16f*wave(j*4),-.13f);
        d.tri(a,b,tip,j%2?0x2d7963:0x76a331);
        if(j%3==0)d.line(tip,offset(tip,0,-.06f,0),Pink,11,2);
        if(d.active){
          float t=((d.w.tick+7*j)%47)/47.f;
          Vec mist{15.5f+s*(1.24f+.27f*wave(j*5)),1.05f+t,25.8f-t*.34f};
          d.line(mist,offset(mist,.04f,.13f,-.04f),Aqua,10-int(t*6));
        }
        a=b;
      }
    }
  }
  for(int x:{4,10,19,26}){
    Vec p{x+.65f,3.95f,32.97f};
    if(!d.visible(p,2.51f,10))continue;
    curtain(d,p,x+1,1.48f);
    liana(d,offset(p,.46f,0,-1.51f),x,.5f,2.9f);
    rosette(d,offset(p,0,-2.94f,.35f),1.56f,x,8);
    runner(d,offset(p,0,-2.94f,.22f),3,x,3.13f);
    fern(d,offset(p,.05f,-2.94f,-2.12f),12,1.83f);
  }
  for(int x:{6,12,18,24}){
    curtain(d,{float(x),3.96f,36.34f},x,1.72f);
    curtain(d,{float(x),3.96f,30.08f},x+1,1.35f);
  }
  outfall(d,{11.98f,2.57f,9.55f},8);
  outfall(d,{3.02f,2.57f,21.12f},0);
  outfall(d,{15.75f,2.57f,12.02f},4);
  outfall(d,{20.98f,2.57f,21.46f},8);
  outfall(d,{28.98f,2.57f,29.79f},8);
  outfall(d,{25.65f,2.57f,15.02f},4);
  outfall(d,{14.9f,2.57f,36.98f},12);
}
}
