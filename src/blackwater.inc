// Scratch alternates with the packed world's Memory, including its strip.
namespace deep {
using namespace grotto;
static ATLAS_INLINE int upper(float x){
#if defined(__XTENSA__)
  int out;
  asm("ceil.s %0, %1, 0" : "=a"(out) : "f"(x));
  return out;
#else
  return int(x)+(x>int(x));
#endif
}
#if defined(ARDUINO)
#define CAVE_KERNEL ATLAS_HOT __attribute__((noinline))
#else
#define CAVE_KERNEL
#endif
enum Stonework {Slate,Leaf,Trail,Pool,Beam,Cinder,Reef,Flow,Arch,Crystal,Bark,Light,Kinds};
constexpr int block(int x,int y,int seed){
  unsigned h=unsigned(x)*934993u+unsigned(y)*8933u+seed*375427u;
  h=(h^(h>>15))*0x51d7348du;
  return int(h>>28);
}
struct Grain {
  uint8_t value[5][4096]{};
  constexpr Grain(){
    for(int y=0;y<64;y++)for(int x=0;x<64;x++){
      const int k=y*64+x,a=block(x,y,1),b=block(x/3,y/3,2);
      const int t=(y+(x>>2)+((x>>4)&1)*2+(a>>3))&63;
      const int joint=(t+((x>>4)&1))&15;
      const int seam=((x+(t>>2)+((t>>4)&1)*13)&31);
      const int rock=(block(x/8,t/7,3)+block(x/4,t/4,4)+b+a)/6;
      value[0][k]=cap(rock+(joint==1?4:0)-(joint==0||seam==0?4:0),0,15);
      value[1][k]=cap((a+2*b+block(x/7,y/8,4))/5+(b>12?3:0),0,15);
      value[2][k]=cap(rock-(joint<2?2:0)+(a==15?3:0),0,15);
      value[3][k]=cap(2+block(x/7,y,5)/3+(block(x/11,y,2)==15?8:0),0,15);
      value[4][k]=cap((y&15)==0?0:(y&15)==1?12:rock+((x&15)==4?3:0),0,15);
    }
  }
};
constexpr Grain grain{};
constexpr int patterns[Kinds]={0,1,2,3,4,0,0,3,4,0,0,4};
constexpr int hues[Kinds][3]={{55,76,92},{52,110,58},{124,115,91},{23,138,151},
  {154,96,51},{141,61,44},{52,104,118},{97,214,209},{137,83,54},{54,223,230},{91,61,39},{255,196,83}};
struct Palette {
  uint16_t color[3][Kinds][12][16]{};
  constexpr Palette(){
    for(int s=0;s<3;s++)for(int k=0;k<Kinds;k++)for(int i=0;i<12;i++)for(int j=0;j<16;j++){
      const int v=(i+1)*(j+3),br=s==Neon&&j>11?2:1;
      const int r=hues[k][0]*v/120,g=hues[k][1]*v/120,b=hues[k][2]*v/120;
      color[s][k][i][j]=rgb((s==Neon?r*2/3:r)*br+3,(s==Stone?g*9/10:g)*br+9,(s==Stone?b*3/4:b)*br+16);
    }
  }
};
constexpr Palette palette{};
struct P {float x,y,q,u,v;};
struct Tri {P p[3];uint8_t tile,lux;uint16_t last;};
// The original packed RGB565 falloff evaluated once for each tint/fade.
// Keep transparency separate: a real, very dim texel can shade to black.
struct Foliage {
  uint16_t shaded[33][128]{};
  constexpr Foliage(){
    for(int fade=3;fade<=32;fade++)for(int i=0;i<128;i++){
      const unsigned tint=i?tints[i]:0xff91;
      unsigned packed=(tint|(tint<<16))&0x07e0f81fu;
      packed=(packed*unsigned(fade)>>5)&0x07e0f81fu;
      shaded[fade][i]=uint16_t(packed|(packed>>16));
    }
  }
};
constexpr Foliage foliage{};
struct Card {
  float y,dy;
  int u,step,q,kind,fade;
  uint16_t x0,x1,y0,y1;
  bool reverse;
};
struct Frame {
  static constexpr int Rows=16,Max=842,Plants=180;
  // One bit per triangle and output band. Keep front to back order.
  static constexpr int Groups=(Max+31)/32;
  uint32_t bands[320/Rows][Groups];
  Tri tris[Max];
  Card cards[Plants];
  alignas(4) uint16_t color[Rows*320],depth[Rows*320],out[8*320];
};
static_assert(sizeof(Frame)<=sizeof(Memory)&&alignof(Frame)<=alignof(Memory));
struct View {
  Frame& m;
  App& a;
  const World& w;
  int div,W,H;
  float sn,cs,up,tilt,f,clipX,clipY;
  int n=0,tops=0;
  View(Frame& frame,App& app,int d):m(frame),a(app),w(a.world),div(d),W((app.width()+d-1)/d),
    H((app.height()+d-1)/d),sn(std::sin(w.yaw)),cs(std::cos(w.yaw)),up(std::sin(w.pitch)),
    tilt(std::cos(w.pitch)),f((app.landscape?184.f:175.f)/d),clipX((W*.5f+1.f)/f),clipY((H*.5f+1.f)/f){}
  P camera(Vec v,float u=0,float t=0)const{
    float x=v.x-w.x,y=v.y-w.feet-1.43f,z=v.z-w.z;
    float q=sn*x+cs*z;
    return {cs*x-sn*z,tilt*y-up*q,tilt*q+up*y,u,t};
  }
  static ATLAS_INLINE P blend(const P& x,const P& y,float t){
    return {x.x+(y.x-x.x)*t,x.y+(y.y-x.y)*t,x.q+(y.q-x.q)*t,
            x.u+(y.u-x.u)*t,x.v+(y.v-x.v)*t};
  }
  void CAVE_KERNEL tri(P x,P y,P z,int tile,int light){
    if(std::max({x.q,y.q,z.q})<.2f)return;
    // Reject any face wholly outside one common side plane before
    // clipping. Leave a whole sample for roundoff at the frustum.
    const float X=clipX,Y=clipY;
    if((x.x> X*x.q&&y.x> X*y.q&&z.x> X*z.q)||
       (x.x<-X*x.q&&y.x<-X*y.q&&z.x<-X*z.q)||
       (x.y> Y*x.q&&y.y> Y*y.q&&z.y> Y*z.q)||
       (x.y<-Y*x.q&&y.y<-Y*y.q&&z.y<-Y*z.q))return;
    P v[]={x,y,z},b[4];
    int size=0;
    for(int i=0;i<3;i++){
      P p=v[i],r=v[(i+1)%3];
      if(p.q>=.2f)b[size++]=p;
      if((p.q>=.2f)!=(r.q>=.2f)){
        if(p.q>r.q)std::swap(p,r);
        b[size++]=blend(p,r,ratio(.2f-p.q,r.q-p.q));
      }
    }
    float lo=W,hi=0,L=H,R=0;
    for(int i=0;i<size;i++){
      P& p=b[i];
      float inv=ratio(1,p.q);
      p.x=W*.5f-.5f+p.x*(f*inv);p.y=H*.5f-.5f-p.y*(f*inv);
      p.q=10000*inv;p.u*=p.q;p.v*=p.q;
      lo=std::min(lo,p.x);hi=std::max(hi,p.x);L=std::min(L,p.y);R=std::max(R,p.y);
    }
    if(hi<=0||lo>=W||R<=0||L>=H)return;
    for(int i=2;i<size;i++){
      if(n==Frame::Max){++a.stats.overflow;return;}
      auto& t=m.tris[n++];
      t.p[0]=b[0];t.p[1]=b[i-1];t.p[2]=b[i];
      if(t.p[0].y>t.p[1].y)std::swap(t.p[0],t.p[1]);
      if(t.p[1].y>t.p[2].y)std::swap(t.p[1],t.p[2]);
      if(t.p[0].y>t.p[1].y)std::swap(t.p[0],t.p[1]);
      // One triangle of a clipped fan can be entirely above the
      // display even though the other triangle is visible.
      const int first=std::max(0,upper(t.p[0].y));
      const int last=std::min(H,upper(t.p[2].y));
      if(last<=first){--n;continue;}
      t.last=uint16_t(last);
      for(int b=first/Frame::Rows;b<=(last-1)/Frame::Rows;b++)
        m.bands[b][(n-1)>>5]|=1u<<((n-1)&31);
      t.tile=uint8_t(tile);t.lux=uint8_t(cap(light,0,11));
    }
  }
  void CAVE_KERNEL quad(Vec a0,Vec b,Vec c,Vec d,int tile,int light,float du=64,float dv=64,int offset=0){
    auto A=camera(a0,0,float(offset)),B=camera(b,du,float(offset)),C=camera(c,du,dv+offset),D=camera(d,0,dv+offset);
    tri(A,B,C,tile,light);tri(A,C,D,tile,light);
  }
  void CAVE_KERNEL plant(Vec anchor,int kind,float size,float aspect,bool flip=false){
    P v=camera(anchor);
    if(v.q<.36f||v.q>29)return;
    float k=ratio(f,v.q),h=size*k,wid=h*aspect;
    float x=W*.5f+v.x*k-wid*.5f,y=H*.5f-v.y*k-((kind==1||kind==6)?0:h);
    if(x+wid<0||x>=W||y+h<0||y>=H||h<1.f)return;
    if(tops==Frame::Plants){++a.stats.overflow;return;}
    const int gain=kind==8||kind==4||kind==2||kind==6?32:kind==5?17:25;
    // Project once for all bands. Both cores read the same fixed-point
    // column origin even when the left of the plant is offscreen.
    const int x0=std::max(0,upper(x));
    const float scale=ratio(65536.f,wid);
    m.cards[tops++]={y,ratio(64.f,h),int((x0-x)*scale),int(scale),int(ratio(10000,v.q)),
      kind,cap(gain-std::max(0,int((v.q-6)*1.25f)),3,32),uint16_t(x0),
      uint16_t(std::min(W,upper(x+wid))),uint16_t(std::max(0,upper(y))),
      uint16_t(std::min(H,upper(y+h))),flip};
  }
  // Fourteen uneven facets around each cross-section. A cut below the
  // ballast drops from the rail viaduct to the lower pool.
  static Vec point(Ring r,int j){
    const float side=j<=6?1.f:-1.f;
    const int id=j<=6?j:13-j;
    const float g=rand01(int(r.z/3),40+j);
    float d=r.width,h=r.height,b=r.road;
    switch(id){
      case 0:return {r.x+side*b,r.y,r.z};
      case 1:return {r.x+side*(b+.09f),r.y-.18f-r.drop,r.z};
      case 2:return {r.x+side*(d-.24f),r.y-.18f-r.drop,r.z};
      case 3:return {r.x+side*(d+.18f+g*.45f),r.y+h*(.16f+g*.14f),r.z};
      case 4:return {r.x+side*(d+.28f-g*.45f),r.y+h*(.5f+g*.25f),r.z};
      case 5:return {r.x+side*(d*(.56f+g*.4f)),r.y+h*(.7f+g*.22f),r.z};
      default:return {r.x+side*d*(.08f+g*.28f),r.y+h*(.87f+g*.2f),r.z};
    }
  }
  void segment(int i,const Ring& r,const Ring& b){
    const int zone=std::min(i/20,7);
    const bool crossing=r.drop>0||b.drop>0;
    const int wall=zone==5?Cinder:zone==6||zone==2?Reef:Slate;
    const int boost=(i%4==1||i%4==2)?2:0;
    const int dusk=std::max(0,int((std::abs(r.z+1.5f-w.z)-13)*.36f));
    const int phase=a.fx?int((a.artTime/4)%64):0;
    Vec u[14],v[14];
    for(int j=0;j<14;++j){u[j]=point(r,j);v[j]=point(b,j);}
    for(int j=0;j<14;++j){
      const int k=(j+1)%14;
      const int id=std::min(j,12-j);
      const bool floor=j==13,water=id==1;
      int tile=floor?(crossing?Beam:Trail):water?Pool:id==0?Bark:
         (id==2||id==4)&&dice(i,j)%3?Leaf:wall;
      int light=floor?5+boost:water?7+boost:id>=5?2:2+int(dice(i,j)%4)+boost;
      if(crossing&&id<3&&!floor)light=id==0?1:2;
      if(floor&&!crossing){
        // The moss apron grows further across the track at damp seams.
        auto verge=[](Ring rr,int side){
          float t=.56f+.32f*rand01(int(rr.z/3),26+side);
          return Vec{rr.x+side*rr.road*t,rr.y,rr.z};
        };
        const auto l=verge(r,-1),L=verge(b,-1),s=verge(r,1),S=verge(b,1);
        quad(u[j],l,L,v[j],Leaf,3-dusk,24,64);
        quad(s,u[k],v[k],S,Leaf,3-dusk,24,64);
        quad(l,s,S,L,tile,light-dusk,128,64);
        continue;
      }
      quad(u[j],u[k],v[k],v[j],tile,light-dusk,64,
           crossing&&floor?128:64,water?phase:0);
    }
    if(i==Count-1){
      // A brass pilot ring marks the return passage in the mineral face.
      for(int j=0;j<18;++j){
        auto gate=[&](int q,float rad){
          float angle=q*.34906585f;
          return Vec{b.x+rad*std::sin(angle),b.y+1.45f+rad*std::cos(angle),b.z-.12f};
        };
        quad(gate(j,1.12f),gate(j,1.32f),gate(j+1,1.32f),gate(j+1,1.12f),Light,11,6,8);
      }
      plant({b.x,b.y+.32f,b.z-.23f},4,2.f,.95f);
    }
    if(i==0||i==Count-1){
      auto* end=i? v:u;
      Vec mid={i?b.x:r.x,(i?b.y:r.y)+2,i?b.z:r.z};
      for(int j=0;j<14;j++)tri(camera(mid,32,0),camera(end[j],0,64),camera(end[(j+1)%14],64,64),
                                  i?Crystal:Arch,i?8:4);
    }
    for(int side:{-1,1}){
      float t=rand01(i,side+8);
      float x=r.x+side*r.road;
      const bool left=side==-1;
      if(a.fx&&dusk<4&&(a.fx==2||zone==1||zone==6||i%2==left)){
        const float time=std::sin(a.artTime*.031f+i+side);
        plant({x-side*(.6f+t*.5f),r.y+.52f+t*2.45f+.24f*time,r.z+.65f},8,.056f+t*.015f,1);
      }
      if(!crossing){
        plant({x,r.y-.12f,r.z},t<.3f?5:0,1.1f+t*1.5f,1.15f,left);
        plant({x-side*.13f,r.y-.03f,r.z+.04f},(i+side+zone)%5==0?3:zone==6||t<.46f?2:0,.55f+t,.96f,!left);
        if((i+left)%3==0||zone==4)
          plant({r.x+side*(r.width-.43f),r.y-.23f,r.z},7,std::min(.91f*r.height,3.7f+4*t),.82f,left);
      }
      if(i%4==1&&((i/4)%2==left))
        plant({x-side*.14f,r.y-.04f,r.z-.1f},4,1.56f,.78f);
      if(i%2==left||zone==1||zone==4){
        const Vec top=u[left?8:5];
        plant({top.x-side*.3f,top.y+.45f,r.z},(i%5==1||zone==1)?6:1,
              std::min(r.height*.84f,2.5f+3*t),.64f,left);
      }
      if(crossing){
        float X=b.x+side*b.road;
        quad({x,r.y,r.z},{x,r.y+.19f,r.z},{X,b.y+.19f,b.z},{X,b.y,b.z},Arch,6-dusk,8,64);
        quad({x,r.y+.68f,r.z},{x,r.y+.74f,r.z},{X,b.y+.74f,b.z},{X,b.y+.68f,b.z},Beam,7-dusk,6,64);
        quad({x,r.y,r.z},{x-side*.09f,r.y,r.z},{x-side*.09f,r.y+.84f,r.z},{x,r.y+.84f,r.z},Light,5-dusk);
      }
      if((i%9==4&&left)||(i%11==6&&!left)){
        const float X=r.x+side*(r.road+.49f),Y=r.y-.21f-r.drop;
        const Vec head=u[left?9:4];
        for(int j=0;j<3;j++){
          float z=r.z-.48f+j*.36f,ww=j==1?.45f:.23f;
          quad({X,Y,z},{X,Y,z+ww},{head.x-side*.36f,head.y,z+ww},{head.x-side*.36f,head.y,z},
               Flow,6+j-dusk,32,128,phase*3);
        }
        plant({X,Y,r.z},2,1.1f,1.45f);
      }
      if(dusk<4&&(zone==6||zone==5||i%3==0)){
        // Faceted mineral spires, beyond the rim of the path.
        int stone=zone==6?Crystal:wall;
        float y=r.y-.23f-r.drop;
        Vec tip={x+side*.35f,r.y+std::min(r.height*.76f,.6f+t*r.height*.69f),r.z+.22f};
        Vec base[4]={{x,y,r.z},{x+side*.6f,y,r.z+.85f},{x+side*1.4f,y,r.z},{x+side*.55f,y,r.z-.88f}};
        for(int j=0;j<4;j++)tri(camera(base[j],0,0),camera(base[(j+1)%4],64,0),camera(tip,32,128),stone,
                               (j%2?3:7)-dusk);
      }
    }
    // Rib vaults over the railway and the flooded return.
    if((crossing&&i%3==0)||i%17==2||i>=157){
      for(int s:{-1,1}){
        const float h=std::min(6.f,r.height*.78f);
        Vec prev={r.x+s*r.road,r.y,r.z};
        for(int k=1;k<=5;k++){
          float angle=(k-1)*.39269908f;
          Vec next={r.x+s*r.road*std::cos(angle),r.y+h*(.54f+.46f*std::sin(angle)),r.z};
          auto lip=[&](Vec p){return Vec{p.x+(p.x-r.x)*.13f,p.y+.24f,p.z};};
          auto back=[](Vec v){return Vec{v.x,v.y,v.z+.31f};};
          if(w.z<=r.z+.31f)quad(prev,lip(prev),lip(next),next,Arch,6-dusk,10,48);
          quad(prev,back(prev),back(next),next,Beam,3-dusk,10,48);
          if(w.z>r.z)quad(back(prev),back(lip(prev)),back(lip(next)),back(next),Arch,5-dusk,10,48);
          prev=next;
        }
      }
      plant({r.x,r.y+std::min(6.f,r.height*.78f),r.z+.12f},6,1.35f,1.4f);
    }
  }
  // Perspective correction at bounded intervals. The depth test and
  // texture lookup still run on every native sample, including edges.
  void CAVE_KERNEL wall(const Tri& t,int base,int lo,int hi){
    const P* v=t.p;
    lo=std::max(lo,upper(v[0].y));
    hi=std::min(hi,int(t.last));
    if(lo>=hi)return;
    const auto* tile=grain.value[patterns[t.tile]];
    const auto* shade=palette.color[a.style][t.tile][t.lux];
    const float inv=ratio(1.f,v[2].y-v[0].y);
    const int limit=int(std::max({v[0].q,v[1].q,v[2].q}))+2;
    for(int y=lo;y<hi;y++){
      const int p=y<v[1].y?0:1;
      P l=blend(v[0],v[2],(y-v[0].y)*inv);
      P r=blend(v[p],v[p+1],ratio(y-v[p].y,v[p+1].y-v[p].y));
      if(l.x>r.x)std::swap(l,r);
      int x=std::max(0,upper(l.x)),end=std::min(W,upper(r.x));
      if(end<=x||r.x-l.x<.00001f)continue;
      int j=(y-base)*W+x;
      // An earlier bend often covers a distant span in full. The
      // greatest reciprocal depth is at a vertex. Never skip a tie.
      if(m.depth[j]>limit){
        int probe=j+1;
        const int until=j+(end-x);
        while(probe<until&&m.depth[probe]>limit)++probe;
        if(probe==until)continue;
      }
      const float ds=ratio(1,r.x-l.x);
      P from=blend(l,r,ds*(x-l.x));
      const float factor=ratio(65536.f,from.q);
      int U=int(from.u*factor),V=int(from.v*factor);
      // A single covered sample needs no second perspective endpoint.
      if(x+1==end){
        const int q=int(from.q);
        if(q>m.depth[j]){
          m.depth[j]=uint16_t(q);
          m.color[j]=shade[tile[((V>>10)&4032)|((U>>16)&63)]];
        }
        continue;
      }
      while(x<end){
        int run=std::min(16,end-x);
        float stop=std::min(r.x,float(x+run));
        P to=blend(l,r,ds*(stop-l.x));
        const float fscale=ratio(65536.f,to.q);
        const int u=int(to.u*fscale),b=int(to.v*fscale);
        const float invStep=stop-x==16.f?.0625f:stop-x>.01f?ratio(1.f,stop-x):0;
        const int du=int((u-U)*invStep),dv=int((b-V)*invStep);
        // Q14 reciprocal depth, computed from the two ends afresh.
        unsigned q=unsigned(from.q*16384.f);
        const unsigned step=unsigned(int((to.q-from.q)*(16384.f*invStep)));
        for(int h=0;h<run;h++,j++,q+=step,U+=du,V+=dv){
          if((q>>14)>m.depth[j]){
            m.depth[j]=uint16_t(q>>14);
            m.color[j]=shade[tile[((V>>10)&4032)|((U>>16)&63)]];
          }
        }
        U=u;V=b;x+=run;from=to;
      }
    }
  }
  // Close plants can cover the whole screen several times over. Expand
  // one run of equal symbols across all repeated rows, testing depth for
  // each covered pixel. Transparent runs touch neither buffer.
  void CAVE_KERNEL nearLeaf(const Card& c,int base,int lo,int hi){
    const int width=c.x1-c.x0,flip=c.reverse?63:0,q=c.q;
    const int first=std::min(63,c.u>>10);
    const int last=std::min(63,(c.u+(width-1)*c.step)>>10);
    const auto* shade=foliage.shaded[c.fade];
    const uint32_t inv=0xffffffffu/unsigned(c.step)+1;
    for(int y=lo;y<hi;){
      const int sy=cap(int((y-c.y)*c.dy),0,63);
      int stop=y+1;
      while(stop<hi&&cap(int((stop-c.y)*c.dy),0,63)==sy)++stop;
      const auto* row=cutouts[c.kind]+sy*64;
      const int j=(y-base)*W+c.x0;
      int left=0;
      for(int s=first;s<=last;){
        const int ink=row[s^flip];
        do{++s;}while(s<=last&&row[s^flip]==ink);
        // First x mapping to column s is ceil((1024*s-u)/step).
        // The rounded-up reciprocal gives exact floor division for
        // numerator and divisor below 2^16. The final run is clipped.
        const int right=s>last?width:1+int((uint64_t(s*1024-c.u-1)*inv)>>32);
        if(ink!='_'){
          const uint16_t tint=shade[ink];
          for(int line=y,index=j+left;line<stop;line++,index+=W){
            for(int h=index;h<index+right-left;++h){
              if(m.depth[h]<q){m.depth[h]=uint16_t(q);m.color[h]=tint;}
            }
          }
        }
        left=right;
      }
      y=stop;
    }
  }
  void CAVE_KERNEL leaf(const Card& c,int base,int lo,int hi){
    lo=std::max(lo,int(c.y0));
    hi=std::min(hi,int(c.y1));
    if(c.x0>=c.x1||lo>=hi)return;
    const int q=c.q;
    const auto* shade=foliage.shaded[c.fade];
    if(c.kind==8){
      for(int y=lo;y<hi;y++){
        int j=(y-base)*W+c.x0;
        for(int x=c.x0;x<c.x1;x++,j++){
          if(m.depth[j]<q){m.depth[j]=uint16_t(q);m.color[j]=shade[0];}
        }
      }
      return;
    }
    if(c.step>1&&c.step<=410){nearLeaf(c,base,lo,hi);return;}
    const int u=c.reverse?65535-c.u:c.u,step=c.reverse?-c.step:c.step;
    for(int y=lo;y<hi;y++){
      int j=(y-base)*W+c.x0;
      const int sy=cap(int((y-c.y)*c.dy),0,63);
      const auto* row=cutouts[c.kind]+sy*64;
      for(int x=c.x0,col=u;x<c.x1;x++,j++,col+=step){
        if(m.depth[j]>=q)continue;
        const int ink=row[cap(col>>10,0,63)];
        if(ink=='_')continue;
        m.depth[j]=uint16_t(q);
        m.color[j]=shade[ink];
      }
    }
  }
  void CAVE_KERNEL rows(int base,int lo,int hi,bool worker){
    const int start=(lo-base)*W;
    std::fill_n(m.depth+start,(hi-lo)*W,0);
    std::fill_n(m.color+start,(hi-lo)*W,0x0843);
    const auto* band=m.bands[base/Frame::Rows];
    for(int i=0;i<(n+31)/32;i++){
      uint32_t bits=band[i];
      while(bits){
#if defined(__GNUC__)
        const int j=__builtin_ctz(bits);
#else
        int j=0;while(!(bits&(1u<<j)))++j;
#endif
        const auto& t=m.tris[i*32+j];
        if(t.last>lo&&t.p[0].y<hi)wall(t,base,lo,hi);
        bits&=bits-1;
      }
#if defined(ATLAS_HANDHELD)
      if(!worker&&!(i%3)&&a.service)a.service();
#else
      (void)worker;
#endif
    }
    for(int i=0;i<tops;i++){
      const Card& c=m.cards[i];
      if(c.y1>lo&&c.y0<hi)leaf(c,base,lo,hi);
    }
  }
  void draw(Sink sink,void* context){
#if defined(ATLAS_HANDHELD)
    uint32_t start=clockUs();
#endif
    a.stats.overflow=0;
    std::memset(m.bands,0,sizeof m.bands);
    const int focus=int(w.z/3);
    // Looking through several bends requires a common angular interval
    // through every intervening throat. Work in X/Z to keep this valid
    // for either camera pitch. Only reject after a complete slice.
    float low[2]={-1e5f,-1e5f},high[2]={1e5f,1e5f};
    for(int d=0;d<=8;d++){
      for(int i:{focus+d,focus-1-d}){
        if(i<0||i>=Count)continue;
        const int back=i<focus;
        if(low[back]>high[back])continue;
        const Ring r=ring(i),b=ring(i+1);
        segment(i,r,b);
        const Ring& gate=back?r:b;
        const float dz=std::abs(gate.z-w.z);
        if(dz>.01f){
          float span=gate.width+.65f;
          low[back]=std::max(low[back],(gate.x-w.x-span)/dz);
          high[back]=std::min(high[back],(gate.x-w.x+span)/dz);
        }
      }
#if defined(ATLAS_HANDHELD)
      if(a.service)a.service();
#endif
    }
    a.stats.faces=n;a.stats.segments=tops;
#if defined(ATLAS_HANDHELD)
    a.timing.setup=clockUs()-start;
    a.cachedFacets=tops;
#endif
    for(int y=0;y<H;y+=Frame::Rows){
      const int hi=std::min(y+Frame::Rows,H);
#if defined(ATLAS_HANDHELD)
      start=clockUs();
      if(a.assisted){
        const int mid=(y+hi)/2;
        struct Job {View* view;int base,mid,end;} job{this,y,mid,hi};
        crew->begin([](void* p){
          auto& j=*static_cast<Job*>(p);
          j.view->rows(j.base,j.mid,j.end,true);
        },&job);
        rows(y,y,mid,false);
        crew->join([&]{if(a.service)a.service();});
      }else
#endif
      rows(y,y,hi,false);
#if defined(ATLAS_HANDHELD)
      a.timing.faces+=clockUs()-start;
      start=clockUs();
#endif
      const int stop=std::min(a.height(),hi*div);
      for(int k=y*div;k<stop;){
        int count=std::min(8,stop-k);
        const uint16_t* src=m.color+(k/div-y)*W;
#if defined(ATLAS_HANDHELD)
        if(div==2&&a.submitScaled&&a.scaledPrompt){
          a.submitScaled(context,k,count,src,2);
        }else
#endif
        if(div==1){
          auto* p=m.color+(k-y)*W;
          a.overlay(k,count,p);sink(context,k,count,p);
        }else{
          for(int r=0;r<count;r++){
            const auto* line=m.color+((k+r)/div-y)*W;
            for(int x=0;x<a.width();++x)m.out[r*a.width()+x]=line[x/div];
          }
          a.overlay(k,count,m.out);sink(context,k,count,m.out);
        }
        k+=count;
      }
#if defined(ATLAS_HANDHELD)
      if(a.flushBand)a.flushBand();
      if(a.service)a.service();
      a.timing.submit+=clockUs()-start;
#endif
    }
    ++a.stats.frames;
#undef CAVE_KERNEL
  }
};
}
