#pragma once
#include "ship.h"

namespace atlas::watch {
constexpr unsigned shadow=0x080c12, steel=0x263439, bright=0x60716c, rust=0x773623, scale=0x382320;
// Sixteen matched segments on the iris, storm pane and berth seals.
inline Vec radial(float x,float y,float z,float r,int k){
  static constexpr float c[]={1,.92388f,.707107f,.382683f,0,-.382683f,-.707107f,-.92388f,-1,
    -.92388f,-.707107f,-.382683f,0,.382683f,.707107f,.92388f};
  return {x+c[k&15]*r,y+c[(k+12)&15]*r,z};
}
inline void plate(const Trim& d,float x,float y,float X,float Y,float z,unsigned m){
  d.quad({x,y,z},{X,y,z},{X,Y,z},{x,Y,z},m);
}
// Name plates use single strokes on a 3 by 5 stencil. Lay the lettering
// along a signed local axis so that it reads correctly on return journeys.
inline const char* glyph(char c){
  switch(c){
    case 'A':return "c02e 68"; case 'B':return "c0286 68ec";
    case 'C':return "20ce"; case 'D':return "c015bdc";
    case 'E':return "20ce 67"; case 'F':return "c02 67";
    case 'G':return "20ce87"; case 'H':return "0c 68 2e";
    case 'I':return "02 1d ce";case 'K':return "0c 26e";
    case 'L':return "0ce"; case 'M':return "c072e";
    case 'N':return "c0e2"; case 'O':return "02ec0";
    case 'P':return "c0286"; case 'R':return "c0286e";
    case 'S':return "2068ec"; case 'T':return "02 1d";
    case 'U':return "0ce2"; case 'V':return "09db2";
    case 'W':return "0c7e2"; case 'Y':return "072 7d";
    case '1':return "31d ce";case '2':return "0286ce";
    case '3':return "02ec 78";case '0':return "02ec0 c2";
    case '<':return "26e";case '>':return "08c";
    default:return "";
  }
}
inline void label(const Trim& d,Vec center,int direction,float height,const char* text,Ink ink=Ice){
  int n=0;while(text[n])++n;
  float width=height*n;
  if(!d.visible(center,width*.62f,13))return;
  float dx=direction==0?1.f:direction==2?-1.f:0.f;
  float dz=direction==1?-1.f:direction==3?1.f:0.f;
  auto p=[&](float u,float v,float depth=0){
    return Vec{center.x+dx*u+dz*depth,center.y+v,center.z+dz*u-dx*depth};
  };
  const float W=width*.5f,H=height*.81f;
  d.quad(p(-W,-H),p(W,-H),p(W,H),p(-W,H),shadow);
  d.line(p(-W,H,.01f),p(W,H,.01f),ink,4);
  d.line(p(-W,-H,.01f),p(W,-H,.01f),ink,4);
  for(int i=0;i<n;i++){
    Vec a{};bool pen=false;
    for(auto s=glyph(text[i]);*s;s++){
      if(*s==' '){pen=false;continue;}
      int j=*s<'a'?*s-'0':*s-'a'+10;
      Vec v=p((i+.25f+(j%3)*.25f)*height-W,(2-j/3)*height*.25f,.013f);
      if(pen)d.line(a,v,ink,12,2);
      a=v;pen=true;
    }
  }
}
inline bool dip(const Trim& d,int fx){
  const unsigned phase=(d.w.tick/6)%64;
  return (fx&1)&&phase>=22&&phase<=24;
}
// Pressure lock with interrupted hazard stripe, a sliding two-leaf gate
// and a matching reveal inside the opened passage.
inline void gate(const Trim& d,float x,float y,float z,float reach,bool open){
  if(!d.visible({x,y+1.5f,z},reach+1,20))return;
  const Ink light=open?Aqua:Red;
  for(float side:{-1.f,1.f}){
    auto p=[&](float u,float v,float off=0){return Vec{x+u*side,y+v,z-.025f-off};};
    const float w=reach-.11f;
    d.quad(p(w,0),p(w,2.32f),p(w+.12f,2.32f),p(w+.12f,0),steel);
    d.quad(p(w,2.32f),p(w-.42f,2.82f),p(w-.38f,3),p(w+.12f,2.5f),bright);
    d.quad(p(w-.42f,2.82f),p(0,2.82f),p(0,3),p(w-.38f,3),scale);
    d.line(p(w,0,.02f),p(w,2.32f,.02f),light,6,2);
    d.line(p(w,2.32f,.02f),p(w-.42f,2.82f,.02f),light,10,3);
    d.line(p(.32f,2.91f,.02f),p(0,2.91f,.02f),light,11,3);
    if(!open){
      d.quad(p(.024f,0),p(w,0),p(w,2.73f),p(.024f,2.73f),steel);
      d.quad(p(.12f,.36f,.02f),p(w-.08f,.36f,.02f),p(w-.08f,2.19f,.02f),p(.12f,2.19f,.02f),shadow);
      d.quad(p(.16f,.43f,.03f),p(w-.12f,.43f,.03f),p(w-.12f,2.1f,.03f),p(.16f,2.1f,.03f),scale);
      for(int j=0;j<6;j++){
        const float u=.19f+j*(w-.3f)/6.f;
        d.quad(p(u,.15f,.04f),p(u+.07f,.15f,.04f),p(u-.04f,.31f,.04f),p(u-.11f,.31f,.04f),0xb27326);
      }
      for(float v:{.54f,1.31f,2.f}){
        d.quad(p(.08f,v,.04f),p(w-.04f,v,.04f),p(w-.04f,v+.09f,.04f),p(.08f,v+.09f,.04f),rust);
      }
      d.line(p(.06f,.27f,.02f),p(.06f,2.3f,.02f),Amber,5);
    }
  }
}
inline void pressure(const Trim& d){
  gate(d,30,9,53,1,false);
  label(d,{30,10.61f,52.83f},0,.33f,"EVA",Aqua);
  label(d,{30,11.43f,52.91f},0,.23f,"AIRLOCK");
  label(d,{30.95f,10.61f,48},1,.32f,"<EVA",Aqua);
  label(d,{26.93f,12.4f,48},1,.42f,"EVA",Aqua);
  label(d,{25.86f,10.91f,49.9f},0,.29f,"EVA>",Aqua);
  label(d,{29.93f,10.51f,47.07f},2,.26f,"BRIDGE>",Ice);
  for(float side:{-1.f,1.f}){
    for(float x:{27.12f,28.77f}){
      auto p=[&](float u,float v){return Vec{x,9+v,48+u*side};};
      d.quad(p(.93f,0),p(1,0),p(1,3),p(.93f,3),steel);
      d.tri(p(.93f,2.29f),p(.93f,3),p(.39f,3),rust);
      d.line(p(.93f,.13f),p(.93f,2.29f),Aqua,7,2);
      d.line(p(.93f,2.29f),p(.39f,3),Aqua,10,3);
    }
    for(float z:{49.18f,50.5f,51.67f}){
      float X=30+side*.92f;
      d.line({X,9.09f,z},{X,11.39f,z},Ice,4,1);
      d.line({X,11.39f,z},{30+side*.5f,11.91f,z},Ice,7,2);
      d.line({30+side*.5f,11.91f,z},{30,11.91f,z},Ice,6,2);
    }
    d.line({30+side*.85f,9.04f,49},{30+side*.85f,9.04f,52.8f},Aqua,6,2);
  }
}
// Empty stasis cradles. The split seal and sprung lid on C-02 expose
// straps, a pressure hose and the small outline of a discarded helmet.
inline void berth(const Trim& d,float s,float z,bool torn){
  if(!d.visible({16-4.45f*s,6.86f,z},1.64f,15))return;
  auto p=[&](float u,float v,float h=0){return Vec{16-(4.84f-h)*s,6.97f+v,z-u*s};};
  auto rim=[&](int k,float r,float h){
    Vec q=radial(0,0,0,r,k*2+1);
    return p(q.x*.87f,q.y*.98f,h);
  };
  for(int i=0;i<8;i++){
    auto band=[&](float r,float h,float R,float H,unsigned color){
      d.quad(rim(i,r,h),rim(i+1,r,h),rim(i+1,R,H),rim(i,R,H),color);
    };
    band(1.06f,0,.94f,.29f,i%3?steel:bright);
    band(.94f,.29f,.81f,.31f,i==1?rust:scale);
    band(.81f,.31f,.75f,.19f,shadow);
    if(i!=4||!torn)d.line(rim(i,.81f,.32f),rim(i+1,.81f,.32f),torn?Red:Ice,torn?8:5,1);
    d.tri(rim(i,.75f,.19f),rim(i+1,.75f,.19f),p(0,0,.12f),torn?shadow:i%3?0x11262c:0x203136);
  }
  for(float r:{-1.f,1.f}){
    d.line(p(.42f*r,.47f,.23f),p(.39f*r,-.45f,.23f),torn?Red:Aqua,5,2);
    d.quad(p(.86f*r,-.29f,.04f),p(.64f*r,-.29f,.35f),p(.64f*r,.07f,.35f),p(.86f*r,.07f,.04f),bright);
  }
  if(torn){
    d.quad(p(-.56f,-.63f,.35f),p(.51f,-.67f,.32f),p(.47f,.24f,.56f),p(-.33f,-.17f,.56f),0x1c4348);
    d.line(p(-.33f,-.17f,.57f),p(.47f,.24f,.57f),Ice,8);
    d.line(p(-.48f,.48f,.2f),p(.1f,-.08f,.36f),Red,6,2);
    d.line(p(.1f,-.08f,.36f),p(.31f,-.21f,.72f),Red,5);
    d.line(p(.31f,-.21f,.72f),p(.16f,-.9f,.87f),Amber,5);
  }else{
    d.line(p(-.48f,.08f,.3f),p(-.13f,.54f,.3f),Ice,6);
    d.line(p(-.39f,-.08f,.3f),p(-.17f,.24f,.3f),Ice,4);
  }
  label(d,p(0,-1.35f,.9f),s==1?3:1,.24f,torn?"C02":s>0?"C01":z<16?"C03":"C04",torn?Red:Ice);
}
inline void droop(const Trim& d,Vec a,Vec b,float drop,Ink ink,int power){
  Vec last=a;
  for(int i=1;i<=6;i++){
    float t=i/6.f;
    Vec now{a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t-4*drop*t*(1-t),a.z+(b.z-a.z)*t};
    d.line(last,now,ink,power,2);
    d.quad(last,now,{now.x,now.y+.061f,now.z},{last.x,last.y+.061f,last.z},shadow);
    last=now;
  }
}
// Work suit hanging by one sling. A tiny glint remains on the opaque visor.
inline void suit(const Trim& d,float x,float y,float z){
  if(!d.visible({x,y+1,z},1.52f,17))return;
  auto p=[&](float u,float v,float w=0){return Vec{x+u+.1f*(1-v),y+v,z+w};};
  for(float s:{-1.f,1.f}){
    auto pad=[&](float u,float v,float X,float Y,float r,unsigned color){
      d.quad(p(s*(u-r),v),p(s*(X-r),Y),p(s*(X+r),Y),p(s*(u+r),v),color);
      d.quad(p(s*(u+r),v),p(s*(X+r),Y),p(s*(X+r),Y,.17f),p(s*(u+r),v,.17f),scale);
      d.quad(p(s*(u-r),v,.17f),p(s*(X-r),Y,.17f),p(s*(X+r),Y,.17f),p(s*(u+r),v,.17f),shadow);
    };
    pad(.12f,.91f,.155f,.52f,.093f,steel);
    pad(.155f,.52f,.12f,.18f,.081f,scale);
    pad(.12f,.18f,.17f,.07f,.105f,shadow);
    pad(.24f,1.42f,.31f,1.08f,.074f,bright);
    pad(.31f,1.08f,s>0?.22f:.37f,.82f,.067f,steel);
    d.line(p(.14f*s,1.33f,-.015f),p(.185f*s,.91f,-.015f),Amber,6,2);
    d.line(p(.12f*s,.24f,-.01f),p(.23f*s,.24f,-.01f),Amber,4);
  }
  d.quad(p(-.2f,.85f),p(.2f,.85f),p(.24f,1.43f),p(-.24f,1.43f),0x584137);
  d.quad(p(-.16f,1.17f,-.01f),p(.13f,1.17f,-.01f),p(.13f,1.36f,-.01f),p(-.16f,1.36f,-.01f),shadow);
  d.line(p(-.09f,1.31f,-.025f),p(.01f,1.31f,-.025f),Red,11,2);
  for(int i=0;i<8;i++){
    auto head=[&](int k,float r,float depth){
      Vec h=radial(0,0,0,r,k*2+1);
      return p(h.x,1.604f+h.y,depth);
    };
    d.quad(head(i,.19f,.02f),head(i+1,.19f,.02f),head(i+1,.143f,-.1f),head(i,.143f,-.1f),i<4?bright:rust);
    d.tri(head(i,.143f,-.1f),head(i+1,.143f,-.1f),head(0,0,-.133f),shadow);
  }
  d.line(p(-.07f,1.66f,-.15f),p(0,1.7f,-.15f),Ice,6);
  d.line(p(-.26f,1.44f),p(-.32f,2.32f),Amber,6);
  d.line(p(-.32f,2.32f),p(.34f,3.68f),Amber,4);
  droop(d,p(.2f,1.56f),p(.32f,1.21f),.48f,Amber,4);
}
inline void bays(const Trim& d,int fx){
  gate(d,16,5,24,2,d.active);
  label(d,{16,8.43f,23.89f},0,.41f,"DRIVE",d.active?Aqua:Amber);
  if(!d.active){
    label(d,{16,6.66f,23.82f},0,.34f,"<BYPASS>",Red);
    label(d,{16,5.85f,23.86f},0,.22f,"NO POWER",Amber);
  }
  label(d,{16,8.51f,11.89f},0,.42f,"CRYO",Ice);
  for(float s:{-1.f,1.f}){
    berth(d,s,14,false);berth(d,s,17,s>0);
    const float x=16+6.86f*s;
    label(d,{x,7.51f,21},s<0?3:1,.29f,"DRIVE",Amber);
    for(float z:{20.08f,21.92f}){
      d.line({x,5.08f,z},{x,6.88f,z},Red,dip(d,fx)?3:9,2);
      d.line({x,6.88f,z},{x,6.88f,21},Red,6,2);
    }
    for(float z:{13.1f,16.11f,20.37f}){
      float X=16+3.58f*s;
      droop(d,{X,9.98f,z},{X,9.98f,z+2.95f},z>16?1.26f:.7f,Amber,4);
      d.line({X,9.26f,z},{X,8.29f,z},Ice,8,3);
    }
  }
  suit(d,13.1f,6.03f,17.66f);
  droop(d,{14.42f,8.95f,15},{17.98f,8.95f,18.47f},1.15f,Amber,5);
  droop(d,{14.62f,8.95f,15},{17.98f,8.95f,18.47f},.87f,Red,4);
}
// Caged emergency lamps. The short voltage sag affects both bulb and spill.
inline void cage(const Trim& d,float x,float y,float z,int fx){
  if(!d.visible({x,y,z},.59f,14))return;
  const int hot=dip(d,fx)?4:15;
  auto p=[&](float u,float v,float w){return Vec{x+u,y+v,z+w};};
  for(float v:{-.125f,.125f}){
    d.quad(p(-.52f,v,-.17f),p(.52f,v,-.17f),p(.52f,v,.17f),p(-.52f,v,.17f),steel);
    d.quad(p(-.51f,-.12f,v),p(.51f,-.12f,v),p(.51f,.12f,v),p(-.51f,.12f,v),hot<6?scale:0xb22c0d);
    d.line(p(-.46f,.01f,v),p(.46f,.01f,v),Red,hot,3);
    d.line(p(-.46f,-.037f,v),p(.46f,-.037f,v),Amber,hot-2,2);
    for(int i=-2;i<=2;i++){
      float u=.24f*i;
      d.quad(p(u-.02f,-.13f,v*1.3f),p(u+.02f,-.13f,v*1.3f),p(u+.02f,.13f,v*1.3f),p(u-.02f,.13f,v*1.3f),shadow);
    }
  }
}
inline void intake(const Trim& d,int fx){
  gate(d,16,5,2.26f,2,false);
  label(d,{16,6.67f,2.36f},2,.4f,"RETURN",Amber);
  cage(d,16,7.61f,5,fx);cage(d,16,7.61f,11,fx);
  for(float s:{-1.f,1.f}){
    auto p=[&](float u,float y,float z){return Vec{16+s*u,y,z};};
    for(int i=0;i<3;i++){
      float X=1.85f-.21f*i,Y=7.01f+.24f*i;
      for(float z:{3.26f,6.26f,9.26f}){
        const float end=z>9?11.74f:z+2.74f;
        d.quad(p(X,Y-.08f,z),p(X,Y-.08f,end),p(X-.08f,Y+.03f,end),p(X-.08f,Y+.03f,z),i==1?rust:steel);
        d.quad(p(X,Y+.12f,z),p(X,Y+.12f,end),p(X-.08f,Y+.03f,end),p(X-.08f,Y+.03f,z),i==1?bright:scale);
        d.line(p(X-.08f,Y+.03f,z),p(X-.08f,Y+.03f,end),i==1?Amber:Ice,3);
      }
    }
    for(float z:{4.43f,7.41f,10.36f}){
      d.quad(p(1.98f,5.72f,z),p(1.98f,5.72f,z+1.25f),p(1.85f,5.92f,z+1.25f),p(1.85f,5.92f,z),steel);
      d.line(p(1.84f,5.92f,z),p(1.84f,5.92f,z+1.25f),Amber,6);
      d.line(p(1.82f,5.92f,z),p(1.82f,6.1f,z),Red,7,2);
      d.line(p(.86f,5.027f,z),p(.86f,5.027f,z+1.42f),Amber,5,2);
    }
  }
  droop(d,{14.23f,7.54f,6.24f},{16.97f,7.79f,9},.43f,Red,4);
  droop(d,{14.23f,7.54f,6.24f},{16.97f,7.79f,9},.62f,Amber,5);
  droop(d,{17.78f,7.36f,4.21f},{17.91f,6.61f,5.21f},.81f,Ice,4);
  droop(d,{14.04f,6.83f,7.45f},{14.06f,6.24f,8.41f},.36f,Amber,5);
  for(int i=0;i<7;i++){
    float x=14.38f+i*.39f;
    d.quad({x,5.026f,11.71f},{x+.19f,5.026f,11.71f},{x+.45f,5.026f,11.99f},{x+.26f,5.026f,11.99f},0xc38130);
  }
}
inline void duct(const Trim& d,float x,int fx){
  if(!d.visible({x,6,24},4.6f,11))return;
  cage(d,x,6.86f,x<16?23:26,fx);
  for(float z:{22.f,24.67f,27.86f}){
    for(float s:{-1.f,1.f}){
      auto p=[&](float u,float v,float off=0){return Vec{x+s*u,5+v,z+off};};
      d.quad(p(.93f,.1f),p(.93f,1.7f),p(.93f,1.7f,.13f),p(.93f,.1f,.13f),scale);
      d.quad(p(.93f,1.7f),p(.67f,1.95f),p(.67f,1.95f,.13f),p(.93f,1.7f,.13f),steel);
      d.tri(p(1,2),p(1,1.62f),p(.62f,2),rust);
      d.line(p(.93f,.09f),p(.93f,1.65f),Red,4);
      d.line(p(.93f,1.65f),p(.67f,1.95f),Amber,8,2);
      d.line(p(.93f,.21f),p(.93f,.42f),Red,12,3);
      d.line(p(.83f,.14f),p(.83f,.14f,2.01f),Amber,4);
    }
  }
  float s=x<16?-1.f:1.f;
  for(float h:{5.43f,5.68f,5.92f}){
    auto p=[&](float u,float v,float z){return Vec{x+s*u,h+v,z};};
    d.quad(p(.95f,.11f,22),p(.95f,.11f,28),p(.86f,0,28),p(.86f,0,22),h>5.6f?steel:rust);
    d.quad(p(.95f,-.11f,22),p(.95f,-.11f,28),p(.86f,0,28),p(.86f,0,22),scale);
    d.line(p(.85f,.01f,22),p(.85f,.01f,28),Ice,3);
  }
  droop(d,{x+.92f*s,6.79f,25.06f},{x+.79f*s,6.65f,26.74f},.89f,Amber,5);
  droop(d,{x+.87f*s,6.71f,25.01f},{x+.75f*s,6.7f,26.67f},.72f,Red,5);
}
inline void vault(const Trim& d){
  // Broken safety stanchions are clipped to the edge of each deck.
  for(float s:{-1.f,1.f}){
    auto p=[&](float u,float y,float z){return Vec{16+s*u,y,z};};
    gate(d,16+s*9,5,43,1,d.active);
    label(d,p(9,8.39f,41.92f),0,.32f,"BRIDGE",d.active?Aqua:Amber);
    if(!d.active)label(d,p(9,6.71f,42.84f),0,.29f,"SEALED",Red);
    for(float u:{1.94f,8.07f}){
      const float end=u>6?36.94f:35.95f;
      if(!d.visible(p(u,5.5f,34),3,16))continue;
      d.line(p(u,5.04f,32),p(u,5.04f,end),Amber,8,2);
      for(float z:{32.f,33.84f,end}){
        d.quad(p(u,5,z),p(u,5,z+.06f),p(u,5.93f,z+.06f),p(u,5.93f,z),steel);
        d.line(p(u,5.06f,z),p(u,5.93f,z),Amber,6,2);
      }
      d.line(p(u,5.94f,32),p(u,5.94f,33.83f),Gold,7,2);
      if(s<0||u>6)d.line(p(u,5.94f,33.83f),p(u,5.94f,end),Gold,7,2);
      droop(d,p(u,5.79f,32),p(u,5.79f,end),s<0?.24f:.83f,Amber,4);
    }
    for(float z:{31.f,35.f,39.f}){
      if(!d.visible(p(9,10,z),6.5f,17))continue;
      droop(d,p(11.25f,9.5f,z),p(4.2f,14.1f,z),2.07f,Amber,5);
      droop(d,p(11.25f,9.5f,z+.13f),p(4.2f,14.1f,z+.13f),2.4f,Red,5);
      d.line(p(11.03f,8,z),p(9.47f,10.13f,z),Ice,5,2);
      d.line(p(9,9.89f,z),p(9,9.89f,z+2.71f),Amber,6,2);
      d.line(p(11.93f,5.27f,z),p(11.93f,5.27f,z+2.8f),Amber,5,2);
      d.line(p(10.51f,5.02f,z+1),p(9.98f,5.02f,z+1.39f),d.active?Aqua:Amber,6,2);
    }
    for(float z:{33.f,36.f}){
      d.line(p(6.19f,1.025f,z),p(1.52f,1.025f,z),Amber,5);
      d.line(p(1.52f,1.025f,z),p(1.52f,1.025f,z+1.9f),Amber,7);
    }
    droop(d,p(5,3.93f,31),p(2.48f,3.93f,31),.81f,Amber,6);
    droop(d,p(6.5f,3.94f,30),p(6.5f,3.94f,31.9f),.65f,Red,5);
    for(float y:{1.39f,1.61f,1.83f}){
      d.line(p(2.96f,y,37.91f),p(1.42f,y,37.91f),Amber,7,2);
    }
  }
  label(d,{15.5f,3.49f,38.9f},0,.31f,d.active?"ONLINE":"IGNITION",d.active?Aqua:Amber);
  d.line({15.02f,1.21f,37.87f},{15.02f,2.8f,37.87f},Amber,6,2);
  d.line({15.98f,1.21f,37.87f},{15.98f,2.8f,37.87f},Amber,6,2);
}
// A derelict wardroom and the last two navigation stations. The same
// dead trace appears on both sides of the bridge, still powered.
inline void terminal(const Trim& d,float x,float y,float z,bool live){
  if(!d.visible({x,y+.41f,z},1.1f,14))return;
  auto p=[&](float u,float v,float off=0){return Vec{x+u,y+v,z+.45f*v-off};};
  d.quad(p(-.83f,0),p(.83f,0),p(.83f,.85f),p(-.83f,.85f),steel);
  d.quad(p(-.72f,.12f,.03f),p(.72f,.12f,.03f),p(.72f,.77f,.03f),p(-.72f,.77f,.03f),shadow);
  for(float s:{-1.f,1.f}){
    d.tri(p(.83f*s,0),p(.83f*s,.85f),p(.83f*s,0,-.39f),scale);
    d.line(p(.76f*s,.05f,.02f),p(.76f*s,.79f,.02f),Ice,4);
  }
  d.line(p(-.72f,.71f,.05f),p(.72f,.71f,.05f),live?Aqua:Red,7);
  if(live){
    for(int j=0;j<16;j++){
      const float X=-.61f+j*.077f;
      d.line(p(X,.23f,.06f),p(X,.23f+(j*7%13)*.03f,.06f),j<11?Aqua:Red,6,2);
    }
  }else{
    d.line(p(-.65f,.36f,.06f),p(.65f,.36f,.06f),Red,8);
    for(int j=0;j<4;j++)d.line(p(-.65f,.61f-j*.06f,.06f),p(-.4f,.61f-j*.06f,.06f),Amber,6);
  }
  for(int j=0;j<10;j++){
    Vec a{x-.66f+.144f*j,y+.02f,z-.21f};
    d.line(a,{a.x+.086f,a.y,a.z},j<2?Red:Ice,j<2?10:4,3);
  }
}
inline void bridge(const Trim& d){
  for(float s:{-1.f,1.f}){
    const float x=16+s*9.4f;
    auto p=[&](float u,float y,float z){return Vec{16+s*u,y,z};};
    terminal(d,16+s*5,10,50.43f,s<0);
    terminal(d,16+s*3.24f,6,49.36f,s>0);
    terminal(d,16+s*1.15f,6,46.39f,false);
    label(d,p(10,6.51f,48.91f),0,.31f,s>0?"LIFT 2":"LIFT 1");
    if(s<0)label(d,p(10,10.65f,49.91f),0,.29f,"EVA>",Aqua);
    label(d,p(9.f,7.75f,44.06f),2,.28f,"DRIVE",Amber);
    for(float z:{45.3f,47.9f,50.6f}){
      d.line(p(7.07f,8.74f,z),p(7.07f,9.09f,z),Amber,8,2);
      d.line(p(7.07f,12.21f,z),p(4.2f,14,z),Ice,4,2);
      d.line(p(7.07f,11.93f,z),p(7.07f,12.23f,z),Aqua,8);
    }
    for(float u:{4.5f,6.5f,8.5f,10.5f}){
      d.line(p(u,7.92f,44.62f),p(u,7.92f,46.4f),Ice,5,2);
      d.line(p(u,9.03f,45.38f),p(u+1.24f,9.03f,45.38f),Aqua,5,2);
    }
    for(int j=0;j<6;j++){
      const float u=.35f+j*1.05f;
      d.line(p(u,9.02f,48.13f),p(u+.65f,9.02f,48.13f),Amber,7,2);
    }
    droop(d,{x,11.97f,48.01f},p(5.13f,13.99f,51),1.33f,Amber,5);
    droop(d,{x,11.97f,48.16f},p(5.13f,13.99f,51.17f),1.51f,Ice,3);
  }
  label(d,{14.51f,5.52f,45.91f},0,.31f,"NO CREW",Red);
  label(d,{16,9.49f,52.88f},0,.31f,"RETURN",Amber);
}
// Black fluid leaked out of C02. The boot impressions vanish at the
// return pressure door. Rusted tie strips sit on the old trolley below.
inline void spill(const Trim& d){
  if(!d.visible({13.4f,5.06f,18},4.8f,12))return;
  for(int j=0;j<10;j++){
    const float x=11.35f+(j*13%19)*.14f,z=19.43f+(j*7%13)*.087f;
    auto p=[&](float u,float v){return Vec{x+u,5.013f,z+v};};
    d.quad(p(-.27f,-.34f),p(.41f,-.15f),p(.56f,.13f),p(-.21f,.19f),0x211210);
    d.line(p(-.19f,-.29f),p(.18f,-.18f),Red,4);
  }
  for(int j=0;j<7;j++){
    const float x=13.4f+.43f*j+(j%2)*.26f,z=19.79f+.46f*j;
    auto p=[&](float u,float v){return Vec{x+u+v*.71f,5.02f,z+v-u*.71f};};
    for(float v:{-.11f,.03f}){
      d.quad(p(-.059f,v),p(.049f,v),p(.043f,v+.09f),p(-.051f,v+.09f),scale);
    }
  }
  for(float x:{12.31f,13.49f}){
    d.line({x,5.1f,16.96f},{x,6.03f,16.96f},Amber,4,2);
    d.line({x,6.03f,16.96f},{x,6.03f,19.03f},Amber,5,2);
  }
}
inline void floorGuide(const Trim& d,float x,float y,float z,float dx,float dz,Ink ink){
  if(!d.visible({x,y,z},.61f,12))return;
  for(float side:{-.22f,.22f}){
    d.line({x-.18f*dx+side*dz,y+.028f,z-.18f*dz-side*dx},{x+.18f*dx,y+.028f,z+.18f*dz},ink,9,2);
  }
}
inline void wayfinding(const Trim& d){
  for(float s:{-1.f,1.f}){
    float x=16+9.5f*s;
    if(d.w.z>10&&d.w.z<32&&!d.active){
      for(int j=0;j<6;j++)floorGuide(d,16+s*(1.5f+j*1.46f),5,21,s,0,Amber);
      for(float z:{21.61f,24.73f,27.41f})floorGuide(d,x-.43f*s,5,z,0,1,Amber);
    }
    if(d.w.z>22&&d.w.z<43){
      if(d.active){
        for(float z:{32.5f,35.f,37.5f,40.f})floorGuide(d,x,5,z,0,1,Aqua);
      }else{
        label(d,{16+s*1.04f,2.49f,31},s>0?3:1,.27f,s>0?"CORE>":"<CORE",Amber);
        for(int j=0;j<3;j++)floorGuide(d,16+s*(2.7f+1.56f*j),1,30.63f,-s,0,Amber);
      }
    }
  }
  if(d.w.feet<4)for(float z:{32.51f,34.18f,35.65f})floorGuide(d,15.53f,1,z,0,1,d.active?Aqua:Amber);
}
inline void rib(const Trim& d,float z){
  if(!d.visible({16,6.5f,z},2.6f,15))return;
  for(float s:{-1.f,1.f}){
    auto p=[&](float x,float y,float dz=0){return Vec{16+s*x,5+y,z+dz};};
    auto bar=[&](float x,float y,float X,float Y,unsigned m){
      d.quad(p(x,y),p(X,Y),p(X,Y,.24f),p(x,y,.24f),m);
      d.line(p(x,y,-.01f),p(X,Y,-.01f),Amber,3);
    };
    bar(1.93f,.48f,1.93f,2.15f,scale);
    bar(1.93f,2.15f,1.27f,2.81f,rust);
    bar(1.27f,2.81f,0,2.81f,steel);
    bar(1.93f,.48f,1.51f,.02f,steel);
    for(float dz:{0.f,.24f}){
      d.quad(p(1.93f,.48f,dz),p(2,.48f,dz),p(2,2.15f,dz),p(1.93f,2.15f,dz),steel);
      d.quad(p(2,3,dz),p(2,2.15f,dz),p(1.93f,2.15f,dz),p(1.27f,2.81f,dz),scale);
      d.quad(p(2,3,dz),p(1.27f,2.81f,dz),p(0,2.81f,dz),p(0,3,dz),steel);
      d.tri(p(2,.5f,dz),p(2,.02f,dz),p(1.51f,.02f,dz),scale);
    }
    d.line(p(1.74f,2.46f,-.03f),p(1.48f,2.72f,-.03f),Red,11,3);
    d.line(p(1.91f,.66f,-.03f),p(1.91f,.92f,-.03f),Red,8,2);
    d.line(p(1.45f,.03f),p(1.45f,.03f,1.7f),Amber,5);
  }
}
inline void drive(const Trim& d){
  if(!d.visible({16,7.5f,40},5.9f,30))return;
  Ink signal=d.active?Aqua:Red;
  for(int i=0;i<16;i++){
    auto p=[&](int j,float r,float z){return radial(16,7.5f,z,r,i+j);};
    auto ring=[&](float r,float z,float R,float Z,unsigned m){
      d.quad(p(0,r,z),p(1,r,z),p(1,R,Z),p(0,R,Z),m);
    };
    // Lamination, bolts and a ring of broken magnetic teeth stand off the
    // hull. A blue run of pilot lamps follows the shutters coming online.
    d.line(p(0,4.72f,39.69f),p(1,4.72f,39.69f),Ice,6,2);
    d.line(p(0,2.86f,40.42f),p(1,2.86f,40.42f),Amber,3);
    ring(4.56f,39.67f,4.24f,39.67f,shadow);
    if(i!=3&&i!=10){
      d.line(p(0,4.39f,39.6f),p(1,4.39f,39.6f),signal,d.active?12:7,3);
    }
    d.quad(p(0,4.47f,39.62f),p(1,4.47f,39.62f),p(1,4.52f,39.62f),p(0,4.52f,39.62f),bright);
    if(i%2==0){
      d.line(p(0,3.71f,40.7f),p(2,1.82f,40.49f),Ice,4);
      d.line(p(0,1.21f,40.17f),p(0,.59f,40.74f),signal,9,2);
      d.line(p(0,5.28f,40.58f),p(0,4.61f,39.38f),Amber,7,3);
    }
    ring(.52f,40.83f,.34f,40.68f,d.active?0x63cad0:rust);
    d.line(p(0,.46f,40.66f),p(1,.46f,40.66f),signal,d.active?14:8,2);
    ring(5.24f,40.97f,4.7f,39.72f,i&1?scale:steel);
    ring(4.7f,39.72f,4.14f,39.72f,i&1?rust:bright);
    ring(4.14f,39.72f,3.79f,40.87f,i&1?steel:shadow);
    d.quad(p(0,3.81f,40.81f),p(1,3.81f,40.81f),p(3,1.54f,40.54f),p(2,1.54f,40.54f),i&1?steel:scale);
    ring(1.56f,40.5f,1.37f,40.14f,i&1?bright:rust);
    ring(1.37f,40.14f,1.08f,40.82f,shadow);
    d.tri(p(0,1.08f,40.82f),p(1,1.08f,40.82f),p(0,0,40.98f),d.active?0x174857:0x1a1014);
    d.line(p(0,1.39f,40.11f),p(1,1.39f,40.11f),signal,d.active?14:6,3);
    d.line(p(0,4.08f,39.7f),p(1,4.08f,39.7f),signal,8,2);
    d.line(p(0,3.79f,40.76f),p(2,1.54f,40.49f),Amber,5,1);
  }
}
inline void dome(const Trim& d){
  if(!d.visible({16,12,54},8,15))return;
  // The scored outer pane is behind the jagged inner one. Stars stay
  // under its mullions and never draw across the occulting disk.
  for(int j=0;j<163;j++){
    const float x=9.08f+((j*137+31)%293)*.047f;
    const float y=10.03f+((j*j*7+17*j+3)%337)*.0146f;
    if((x-16)*(x-16)+(y-12.3f)*(y-12.3f)<5.4f)continue;
    d.line({x,y,53.88f},{x+.011f,y+.011f,53.88f},j%5?Ice:Amber,4+(j%6),1);
  }
  for(float s:{-1.f,1.f}){
    auto p=[&](float u,float y,float z=53.19f){return Vec{16+s*u,y,z};};
    for(float u:{2.75f,5.72f}){
      d.quad(p(u,10),p(u+.17f,10),p(u+.89f,15),p(u+.67f,15),steel);
      d.quad(p(u,10),p(u+.67f,15),p(u+.67f,15,53.7f),p(u,10,53.7f),shadow);
      d.line(p(u+.17f,10),p(u+.89f,15),Ice,4);
    }
    d.tri(p(7,10),p(5.27f,10),p(7,11.4f),scale);
    d.tri(p(7,15),p(5.18f,15),p(7,13.36f),steel);
    d.quad(p(0,10.04f),p(6.8f,10.04f),p(6.8f,10.14f),p(0,10.14f),bright);
    d.line(p(.21f,10.07f),p(6.4f,10.07f),Ice,8);
    d.line(p(.21f,14.89f),p(6.4f,14.89f),Ice,8);
    for(int i=0;i<15;i++){
      float u=.12f+i*.42f;
      d.line(p(u,9.88f,52.96f),p(u,9.66f+(i%3)*.07f,52.96f),Aqua,5,1);
    }
  }
  Vec impact{13.65f,11.86f,53.4f};
  for(int j=0;j<8;j++){
    auto p=[&](int k,float radius){return radial(impact.x,impact.y,impact.z,radius,2*j+k);};
    d.tri(impact,p(0,.19f),p(1,.28f),j&1?bright:steel);
    d.line(p(0,.11f),p(1,.51f),Ice,7);
    d.line(p(1,.51f),p(0,.91f),Ice,4);
    d.line(p(0,.91f),p(-1,1.35f+(j%3)*.17f),Ice,3);
    if(j&1)d.line(p(1,.51f),p(2,.81f),Ice,4);
  }
  plate(d,9,10,23,15,53.96f,0x050811);
  for(int i=0;i<16;i++){
    auto p=[&](int k,float r){return radial(16,12.3f,53.83f,r,i+k);};
    d.quad(p(0,2.1f),p(1,2.1f),p(1,2.32f),p(0,2.32f),i<8?0x38525b:0x131e2f);
    d.tri(p(0,2.1f),p(1,2.1f),p(0,0),0x000009);
    d.line(p(0,2.12f),p(1,2.12f),Ice,i<8?12:4,2);
  }
}
}
namespace atlas {
inline void derelictDetail(Trim& d,int fx){
  watch::wayfinding(d);
  if(d.w.z<24)watch::intake(d,fx);
  if(d.w.z<30)watch::spill(d);
  if(d.w.z<34||d.active)watch::bays(d,fx);
  if(d.w.z>11&&d.w.z<42){watch::duct(d,6,fx);watch::duct(d,26,fx);}
  if(d.w.z>20||d.active)watch::vault(d);
  if(d.w.z>38)watch::pressure(d);
  if(d.w.z<24 || d.active)for(float z:{3.f,6.f,9.f,11.72f})watch::rib(d,z);
  if(d.w.z>19 || d.active)watch::drive(d);
  if(d.w.z>39){watch::bridge(d);watch::dome(d);}
}
}
