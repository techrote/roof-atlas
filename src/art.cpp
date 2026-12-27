// Roof Atlas landmarks. All vertices live in the same world as the collision map.
// The renderer owns view transforms, near clipping, occultation and glow.
#include "atlas.h"
#include <cmath>

namespace atlas {
namespace {
constexpr int Turn = 65536;
inline int angle(int i, int n) { return (i * Turn) / n; }
// Periodic, branch-free parabolic sine with a correction near the extrema.
// Keep the phase small, including after tick wrap on the ESP32.
inline float wave(int t) {
  float x = (int((unsigned(t) + 32768u) & 65535u) - 32768) * (1.f / 32768.f);
  float y = 4.f * x * (1.f - std::fabs(x));
  return y * (.775f + .225f * std::fabs(y));
}
inline float cosine(int t) { return wave(t + Turn / 4); }
inline Vec plus(Vec a, float x, float y, float z) { return {a.x+x, a.y+y, a.z+z}; }

struct Pen {
  LineFn send;
  void* context;
  Style mode;
  int remaining;
  int phase;
  bool active;

  void line(Vec a, Vec b, Ink color, int energy = 12, int width = 1) {
    if (remaining <= 0) return;
    --remaining;
    if (mode == Stone) {
      // Warm metal and cold inlay. Retain the colors of interactive marks.
      if (color != Lime && color != Red)
        color = color == Gold || color == Amber || color == Pink ? Amber : Ice;
      energy = (energy * 3 + 1) / 4;
    }
    send(context,a,b,color,uint8_t(energy),uint8_t(width));
  }

  template<class V>
  void stroke(int count, V vertex, Ink color, int energy = 12, int width = 1) {
    Vec last = vertex(0);
    for (int i=1; i<=count && remaining; ++i) {
      Vec next = vertex(i);
      line(last,next,color,energy,width);
      last=next;
    }
  }
};

struct Sculpture {
  Pen& p;
  const Feature& f;
  int lod;
  int t;
  bool compact;

  Vec point(float x, float y, float z) const {
    return plus(f.pos, f.scale*x, f.scale*y, f.scale*z);
  }
  Vec radial(int a, float radius, float y) const {
    return point(cosine(a)*radius,y,wave(a)*radius);
  }
  int count(int low, int mid, int high) const {
    return lod==0 ? low : lod==1 ? mid : high;
  }
  void ring(float radius, float height, Ink ink, int n, int energy=12, int rotation=0) {
    p.stroke(n,[&](int i){return radial(rotation+angle(i,n),radius,height);},ink,energy);
  }

  // Fixed inclination preserves the hole as a sightline through the nave.
  void nexus() {
    const int major=compact?12:count(16,24,32), minor=compact?3:count(4,6,8);
    auto knot=[&](int u,int v){
      const float r=.75f+.22f*cosine(v), y=r*wave(u), z=.22f*wave(v);
      const float tilt=(f.variant&1)?-.5f:.5f;
      return point(r*cosine(u),.8660254f*y+tilt*z,.8660254f*z-tilt*y);
    };
    for (int i=0;i<major;i+=2) {
      const int u=angle(i,major);
      const bool hot=wave(u-t)>.86f;
      p.stroke(minor*2,[&](int j){return knot(u,angle(j,minor*2));},
               hot?Ice:Aqua,hot?15:11,hot?2:1);
    }
    for(int j=0;j<minor;++j){
      const int v=angle(j,minor);
      p.stroke(major,[&](int i){return knot(angle(i,major),v+t);},
               (j&1)?Gold:Amber,13);
    }
  }

  // End at the opposite edge on the same seam after one half-twist.
  void mobius() {
    const int n=count(24,40,64), rails=count(3,5,7);
    auto surface=[&](int u,float s){
      const float r=.68f+.28f*s*cosine(u/2+t);
      const float z=.28f*s*wave(u/2+t), y=r*wave(u);
      return point(r*cosine(u),y*.8f-z*.6f,z*.8f+y*.6f);
    };
    for(int j=0;j<rails;++j){
      float s=2.f*j/(rails-1)-1.f;
      p.stroke(n,[&](int i){return surface(angle(i,n),s);},
               j==0||j==rails-1?Pink:Aqua,j==0||j==rails-1?15:9);
    }
    for(int i=0;i<n;++i){
      int u=angle(i,n);
      p.line(surface(u,-1),surface(u,1),Violet,12);
    }
  }

  void organ() {
    const int n=count(7,11,15);
    Vec last{};
    for(int i=0;i<n;++i) {
      const float x=1.8f*i/(n-1)-.9f,z=.42f*x*x;
      const int a=angle(i,n);
      const float y=.46f+.27f*cosine(a*2)+.18f*wave(a*3+t*2);
      Vec foot=point(x,-.83f,z), mouth=point(x,y,z);
      if(i) p.line(last,mouth,Gold,13);
      p.line(foot,mouth,p.active?Lime:Pink,14,2);
      const float pulse=.5f+.42f*wave(t*3-a);
      p.line(point(x,-.83f+(y+.83f)*pulse,z),mouth,Ice,11);
      if(lod) p.line(point(x,-.83f,z-.09f),point(x,y,z-.09f),Violet,10);
      last=mouth;
    }
  }

  // Opposing Fourier bands. Each band also travels in depth, so the braid
  // separates as the player walks around its plinth.
  void loom() {
    const int n=count(20,32,48), k=count(3,4,5);
    for(int side=-1;side<=1;side+=2) {
      auto v=[&](int i,int j){
        const float offset=float(j)/(k-1)-.5f;
        const int a=angle(i,n), b=2*a+t+int(6600*offset);
        return point(1.94f*i/n-.97f,.39f*offset+side*(.47f*wave(b)+.12f*wave(3*a-t)),
                     side*.56f*cosine(b)+.14f*wave(a+t));
      };
      for(int j=0;j<k;++j)
        p.stroke(n,[&](int i){return v(i,j);},side>0?Aqua:Pink,j==0||j==k-1?14:9);
      for(int i=0;i<=n;i+=2) p.line(v(i,0),v(i,k-1),Ice,8);
    }
  }

  void bloom() {
    const int n=count(40,60,84), petals=count(3,4,6);
    const float radius=p.active?.88f:.68f;
    for(int j=0;j<petals;++j) {
      int q=angle(j,petals);
      p.stroke(n,[&](int i){
        int u=angle(i,n);
        const float r=radius*cosine(3*u+t+q/3);
        return point(r*cosine(q)+.12f*wave(5*u),.82f*wave(2*u+q),
                     r*wave(q)+.12f*cosine(5*u));
      },j%3==0?Amber:j%3==1?Pink:Aqua,12);
    }
  }

  void harp() {
    const int n=count(8,12,16), sections=count(3,7,12);
    for(int side=-1;side<=1;side+=2) {
      Vec lastFoot{},lastTop{};
      for(int i=0;i<=n;++i) {
        float k=float(i)/n;
        auto string=[&](int j){
          float v=float(j)/sections;
          return point(side*(.09f+.78f*k+.09f*v),-.84f+v*(.6f+1.05f*k*k),
                       .48f*wave(angle(i,n*2))+.14f*wave(t*5-i*6100)*wave(angle(j,sections*2)));
        };
        Vec foot=string(0),top=string(sections);
        if(i) {p.line(lastFoot,foot,Gold);p.line(lastTop,top,Gold);}
        p.stroke(sections,string,side<0?Aqua:Pink,12);
        lastFoot=foot;
        lastTop=top;
      }
    }
  }

  // The same sampled intersections are shared by both directions of the mesh.
  void chladni() {
    const int n=count(8,12,16);
    auto pointOnSheet=[&](int i,int j){
      int x=angle(i,n), z=angle(j,n);
      const float u=wave(x)*wave(2*z)*cosine(t)-wave(z)*wave(2*x)*wave(t);
      return point(1.82f*i/n-.91f,.24f-.82f*j/n+.64f*u,1.82f*j/n-.91f);
    };
    for(int i=0;i<=n;++i) {
      p.stroke(n,[&](int j){return pointOnSheet(i,j);},i==n/2?Ice:Aqua,12);
      p.stroke(n,[&](int j){return pointOnSheet(j,i);},i==n/2?Gold:Violet,12);
    }
  }

  void crown() {
    const int leaves=compact?12:count(21,34,55);
    for(int i=0;i<leaves;++i) {
      float s=float(i)/leaves, y=1.2f*s-.62f;
      int a=i*25033+t; // Golden angle in binary turns.
      float r=.89f-.53f*s;
      Vec start=radial(a,.06f,y-.15f),tip=radial(a,r,y+.23f+.1f*wave(t*2+a));
      for(int sign=-1;sign<=1;sign+=2) {
        Vec elbow=radial(a+sign*2200,r*.68f,y-.05f);
        p.line(start,elbow,Lime,9);
        p.line(elbow,tip,(i%3)?Gold:Pink,14);
      }
    }
  }
  void petals(bool vault) {
    const int n=count(16,24,36), ribs=count(6,8,12);
    for(int j=0;j<ribs;++j) {
      int a=angle(j,ribs);
      p.stroke(n,[&](int i){
        const int u=angle(i,n);
        if(vault) {
          const float r=.46f-.45f*cosine(u);
          return radial(a+int(3000*wave(u)),r,.83f-1.42f*r+.31f*wave(u));
        }
        const float r=.73f+.21f*wave(5*u+t);
        return radial(a+t,r*wave(u),r*cosine(u));
      },j&1 ? (vault?Amber:Pink) : Aqua,13);
    }
  }
  void skyline(bool terraced) {
    const int steps=terraced?6:4;
    const int n=terraced?8:4;
    for(int i=0;i<steps;++i) {
      float r=(terraced?.92f:.72f)*(1.f-.73f*i/steps);
      float y=-.94f+1.57f*i/steps, top=y+1.57f/steps;
      const int turn=Turn/(2*n);
      ring(r,y,Aqua,n,12,turn);
      ring(r,top,Amber,n,14,turn);
      for(int j=0;j<n;++j){
        int a=turn+angle(j,n);
        p.line(radial(a,r,y),radial(a,r,top),Aqua,12);
      }
      if (!terraced)
        for(int j=1;j<=2+lod;++j)
          ring(r,y+(top-y)*j/(3+lod),j==1?Gold:Violet,n,9,turn);
    }
    p.line(point(0,.63f,0),point(0,1,0),Ice,14,2);
    ring(.27f,.79f,Pink,8,14,t);
  }
  void lantern(bool spire) {
    int n=spire?7:4;
    for(int j=0;j<n;++j) {
      int a=angle(j,n)+(spire?0:t);
      Vec node=radial(a,spire?.52f:.68f,spire?.35f:0);
      p.line(point(0,-.94f,0),node,Aqua,12);
      p.line(node,point(0,.94f,0),Gold,14);
    }
    ring(spire?.52f:.68f,spire?.35f:0,Ice,n,10,spire?0:t);
    if(spire) ring(.78f,.53f,Amber,10,14,t);
  }

  void suspension() {
    // A bridge scale measures half the span. The two cables follow the edges
    // of a three-cell-wide walkable deck regardless of span.
    const int n=count(8,14,22);
    for(int side=-1;side<=1;side+=2) {
      auto v=[&](float a,float y) {
        float x=f.scale*a,z=side*1.43f;
        return (f.variant&1)?plus(f.pos,z,y,x):plus(f.pos,x,y,z);
      };
      Vec last{};
      for(int i=0;i<=n;++i) {
        float a=2.f*i/n-1.f;
        Vec b=v(a,.81f+1.64f*a*a);
        if(i) p.line(last,b,Aqua,13);
        p.line(v(a,.04f),b,Amber,i==0||i==n?14:9);
        last=b;
      }
      p.line(v(-1,.04f),v(1,.04f),Aqua,14,2);
    }
  }

  void draw() {
    switch(f.kind) {
      case Torus: nexus(); break;
      case Organ: organ(); break;
      case Loom: loom(); break;
      case Bloom: bloom(); break;
      case Harp: harp(); break;
      case Ribbon: mobius(); break;
      case Ziggurat: skyline(true); break;
      case Crown: crown(); break;
      case Rosette: petals(false); break;
      case Waves: chladni(); break;
      case Lotus: petals(true); break;
      case Tower: skyline(false); break;
      case Spire: lantern(true); break;
      case Gate:
        for(int k=-1;k<=1;++k)
          p.stroke(8,[&](int i){int u=angle(i,8)+Turn/16;
            return point(.83f*cosine(u),wave(u),.28f*k);},k?Aqua:Gold,13);
        break;
      case Bridge: suspension(); break;
      case Lamp: lantern(false); break;
    }
  }
};

void marker(Pen& p, const World& w, const Trigger& h) {
  auto at=[&](float x,float y,float z){return plus(h.pos,x,y,z);};
  if(h.kind==Ladder) {
    for(int s=-1;s<=1;s+=2)
      p.line(at(-.44f,.05f,s*.38f),at(-.44f,5.6f,s*.38f),Gold,15,2);
    for(int i=0;i<13;++i) {
      const float y=.31f+.42f*i;
      p.line(at(-.43f,y,-.38f),at(-.43f,y,.38f),Amber,14,2);
    }
  } else if(h.kind==Exit||h.kind==Blocked) {
    const bool locked=h.kind==Blocked;
    const bool next=h.id==uint8_t((w.area+1)%Areas);
    const Ink ink=locked?Red:next?Aqua:Violet;
    for(int s=-1;s<=1;s+=2) {
      p.line(at(.76f*s,.03f,0),at(.76f*s,1.55f,0),ink,13,2);
      p.line(at(.76f*s,1.55f,0),at(0,1.95f,0),ink,13,2);
      if(locked) p.line(at(.65f*s,.18f,0),at(-.65f*s,1.55f,0),Red,14);
      for(int i=0;i<3;++i) {
        const float z=.22f+.44f*i;
        p.line(at(.34f*s,.045f,z+.25f),at(0,.045f,z),ink,14-i*2);
      }
    }
  } else if(h.kind==Switch || h.kind==Archive) {
    const bool isSwitch=h.kind==Switch;
    const uint8_t flags=isSwitch?w.restored[w.area]:w.discovered[w.area];
    const bool found=h.id<8 && (flags & (1u<<h.id));
    const Ink ink=found?Lime:isSwitch?Gold:Pink;
    const float y=(isSwitch?1.5f:1.12f)+.07f*wave(p.phase*2);
    const float r=found?.16f:.31f;
    for(int i=0;i<4;++i) {
      const int q=angle(i,4)+p.phase;
      Vec corner=at(r*cosine(q),y,r*wave(q));
      p.line(at(0,y+r,0),corner,ink,15,2);
      p.line(at(0,y-r,0),corner,ink,14);
    }
  }
}

// Hall switch to shutter. Both strands follow the same fixed path, with a
// travelling pulse along the braid once power reaches the gallery.
void hallCable(Pen& p,int lod) {
  const int n=16+8*lod;
  for(int s=-1;s<=1;s+=2){
    auto vertex=[&](int i) {
      const float u=float(i)/n;
      const int a=angle(i,n)*3;
      return Vec{22.5f-6.f*u+.15f*s*wave(a),
                 6.55f+.17f*s*cosine(a)-1.53f*u*u*u,
                 12.5f-6.f*u-.15f*s*wave(a)};
    };
    for(int i=0;i<n;++i) {
      const bool lit=p.active&&wave(2*p.phase-angle(i,n))>.8f;
      p.line(vertex(i),vertex(i+1),lit?Ice:s<0?Pink:Aqua,lit?15:p.active?11:5,lit?2:1);
    }
  }
}

// Inlay follows the occupied faces of the plinth, including the two gardens'
// inset corners. The upper band switches to green after restoration.
void inlay(Pen& p,int area,int tier) {
  constexpr Ink enamel[Areas]={Amber,Gold,Pink,Aqua,Violet,Pink,Lime,Gold};
  const bool inset=area==4||area==6;
  const float r=inset?1.48f:2.48f;
  const Ink ink=enamel[area];
  for(int side=0;side<4;++side) {
    auto v=[&](float x,float y){
      switch(side){
        case 0: return Vec{16.5f+x,y,15.975f};
        case 1: return Vec{19.025f,y,18.5f+x};
        case 2: return Vec{16.5f-x,y,21.025f};
        default:return Vec{13.975f,y,18.5f-x};
      }
    };
    p.line(v(-r,1.92f),v(r,1.92f),p.active?Lime:ink,14,2);
    p.line(v(-r,1.19f),v(r,1.19f),ink,10);
    if(!tier)continue;
    if(area==5 || area==7){
      for(int s=-1;s<=1;s+=2)
        p.stroke(12,[&](int i){
          return v((i-6)*r/6,1.56f+.23f*s*wave(angle(i,6)-p.phase));
        },s<0?Aqua:ink);
    } else if(area==2){
      for(int i=0;i<11;++i) {
        float x=(i-5)*.39f;
        p.line(v(x,1.2f),v(x,1.53f+.24f*wave(p.phase*2+5500*i)),ink,11,2);
      }
    } else for(int s=-1;s<=1;s+=2) {
      p.line(v(0,1.84f),v(s*.45f,1.55f),ink);
      p.line(v(0,1.26f),v(s*.45f,1.55f),ink);
      p.line(v(s*.68f,1.55f),v(s*(r-.15f),1.55f),ink,9);
    }
  }
}

// Conservative maxima per type, including every optional detail. Skip a whole
// decoration if even its coarsest mesh cannot fit. Never truncate a silhouette.
constexpr int cost[][3]={
  {128,288,512}, {20,43,59}, {142,290,530}, {120,240,504},
  {86,230,472}, {96,240,512}, {153,153,153}, {84,136,220},
  {96,192,432}, {144,312,544}, {96,192,432}, {89,105,121},
  {31,31,31}, {24,24,24}, {36,60,92}, {12,12,12}
};
static_assert(sizeof(cost)/sizeof(cost[0])==Lamp+1,"add a bound for new sculptures");
} // namespace

void drawArt(const World& w,int detail,Style mode,LineFn send,void* context) {
  if(!send || w.area>=Areas) return;
  const int tier=detail<0?0:detail>2?2:detail;
  const int phase=int((w.tick*137u)&65535u);
  Pen p{send,context,mode,150,phase,w.restored[w.area]!=0};
  for(int i=0;i<w.triggerCount && p.remaining>=15;++i) marker(p,w,w.triggers[i]);
  p.remaining+=tier==0?300:tier==1?650:1100;
  if(w.area==0&&w.featureCount && w.features[0].kind==Torus) hallCable(p,tier);
  if(w.area!=1 && w.cell(16,1,16)!=Air) inlay(p,w.area,tier);

  const float sx=std::sin(w.yaw)*std::cos(w.pitch);
  const float sz=std::cos(w.yaw)*std::cos(w.pitch), sy=std::sin(w.pitch);
  // Defer the small lights in the side rooms. The central work and pieces
  // along the path must remain recognizable even in the lowest sampling tier.
  for(int pass=0;pass<2;++pass) for(int i=0;i<w.featureCount;++i) {
    const Feature& f=w.features[i];
    if(f.kind>Lamp || !(f.scale>0) || (f.kind==Lamp)!=(pass==1)) continue;
    const float dx=f.pos.x-w.x,dy=f.pos.y-(w.feet+1.43f),dz=f.pos.z-w.z;
    // Conservative behind-camera rejection. A bridge has world-sized cables.
    const float bound=f.kind==Bridge?f.scale+3.f:2.f*f.scale;
    if(sx*dx+sy*dy+sz*dz < -bound) continue;
    const float d2=dx*dx+dy*dy+dz*dz;
    int lod=tier;
    if(i && lod>0 && f.kind!=Bridge) --lod;
    if(i && f.kind==Torus) lod=0; // Paired auxiliary rings share the back gallery.
    if(d2>256) lod=0;
    else if(d2>144 && lod>1) lod=1;
    while(lod>0 && p.remaining<cost[f.kind][lod]) --lod;
    const bool compact=i && tier==0;
    const int required=compact&&f.kind==Torus?72:compact&&f.kind==Crown?48:cost[f.kind][lod];
    if(p.remaining<required) continue;
    Sculpture{p,f,lod,phase,compact}.draw();
  }
}
} // namespace atlas
