  // Submit detail once per frame. Clip against the same near plane as the
  // hull. Store a compact, variable-scale subpixel polygon, never a second
  // framebuffer. If heap is tight replay only the unbuffered tail per strip.
  struct Stamp {
    int16_t x[6],y[6];uint16_t q[6],ink;
    uint8_t n,shift;
    int16_t low,high;
  };
  // A temporary route player splits the classic board's free heap.
  // Acquire only the pages used by visible polygons. Each page is 2816 B
  // and no individual contiguous 31 KiB allocation is required.
  static constexpr int Pages=15,PerPage=64;
  struct Store {
    Stamp* page[Pages]{};
    int allocated=0;
#if defined(ATLAS_HANDHELD)
    uint8_t* masks=nullptr;
#endif
    bool extend(){
      if(allocated>=Pages)return false;
      Stamp* next=new(std::nothrow) Stamp[PerPage];
      if(!next)return false;
      page[allocated++]=next;
      return true;
    }
    Stamp& operator[](int i){return page[i/PerPage][i%PerPage];}
    void clear(){
      while(allocated)delete[] page[--allocated];
#if defined(ATLAS_HANDHELD)
      delete[] masks;masks=nullptr;
#endif
    }
  };
  static Store& pool(){static Store store;return store;}
  Store& stamps=pool();
  int used=0,submitted=0,replayFrom=-1;
  bool replay=false;
  int effects()const{return !a.fx?0:a.fxMask;}
#if defined(ATLAS_HANDHELD)
  uint8_t* behindTrim=nullptr;
#endif
  template<bool beforeShade=false> void facet(const Stamp& s){
    int start=first;
#if defined(ATLAS_HANDHELD)
    if constexpr(beforeShade)start=firstNew;
#endif
    if(s.low>=end||s.high<=start)return;
    const float inv=1.f/(1<<s.shift);
    // Both bounds are clipped to positive screen coordinates. Keep the
    // strict right edge of the reference rasterizer without libm ceilf.
    auto edge=[](float x){return int(x)+(x>int(x));};
    for(int y=std::max(start,int(s.low));y<std::min(end,int(s.high));++y){
      const int row=y<<s.shift;
      float l=1e8f,r=-1e8f,ql=0,qr=0;
      for(int j=0,k=s.n-1;j<s.n;k=j++){
        if((row<s.y[k])==(row<s.y[j]))continue;
        float t=float(row-s.y[k])/(s.y[j]-s.y[k]);
        float x=(s.x[k]+t*(s.x[j]-s.x[k]))*inv;
        float q=s.q[k]+t*(s.q[j]-s.q[k]);
        if(x<l){l=x;ql=q;}if(x>r){r=x;qr=q;}
      }
      if(l>=width||r<=0)continue;
      const int x0=l<=0?0:edge(l),x1=r>=width?width:edge(r);
      if(x0>=x1)continue;
      float dq=(qr-ql)/(r-l),q=ql+(x0-l)*dq;
      int i=(y-first)*width+x0;
      for(int x=x0;x<x1;++x,++i,q+=dq){
        if(int(q)<=m.depth[i])continue;
#if defined(ATLAS_HANDHELD)
        if constexpr(beforeShade){
          // An animated leaf or moving vane may expose this voxel again
          // without a camera change. Keep its ID in the stationary bin.
          if(behindTrim && m.depth[i] && !(m.color[i]&0x4000)){
            const int id=m.color[i]&0x7fff;
            behindTrim[id>>3]|=uint8_t(1u<<(id&7));
          }
          m.color[i]=uint16_t(0x4000|(s.ink&255));
          m.glow[i]=uint8_t(s.ink>>8);
          m.depth[i]=uint16_t(q);
          continue;
        }
#endif
        m.depth[i]=uint16_t(q);m.color[i]=s.ink;m.glow[i]=0;
      }
    }
  }
  void submit(Vec A,Vec B,Vec C,Vec D,unsigned hex){
    int id=submitted++;
    if(replay&&id<replayFrom)return;
    if(!replay&&replayFrom>=0)return;
#if defined(ATLAS_HANDHELD)
    if(!(id&127))service();
#endif
    Point p[]={camera(A),camera(B),camera(C),camera(D)},poly[6];
    int n=0;
    for(int i=0;i<4;i++){
      Point s=p[i],t=p[(i+1)&3];
      if(s.q>=Near)poly[n++]=project(s);
      if((s.q>=Near)!=(t.q>=Near))poly[n++]=project(cut(s,t));
    }
    if(n<3)return;
    float extent=0,top=height,bottom=0,left=width,right=0;
    for(int i=0;i<n;i++){
      left=std::min(left,poly[i].x);right=std::max(right,poly[i].x);
      top=std::min(top,poly[i].y);bottom=std::max(bottom,poly[i].y);
      extent=std::max(extent,std::max(std::abs(poly[i].x),std::abs(poly[i].y)));
    }
    if(left>=width||right<0||top>=height||bottom<0)return;
    if(!replay&&used==stamps.allocated*PerPage&&!stamps.extend()){
      replayFrom=id;return;
    }
    Stamp local;
    Stamp& out=replay?local:stamps[used++];
    int shift=6;
    while(shift>0&&extent*(1<<shift)>32760)--shift;
    out.n=uint8_t(n);out.shift=uint8_t(shift);
    out.low=int16_t(std::max(0,int(top)));out.high=int16_t(std::min(height,int(bottom)+2));
    for(int i=0;i<n;i++){
      out.x[i]=int16_t(cap(int(poly[i].x*(1<<shift)),-32767,32767));
      out.y[i]=int16_t(cap(int(poly[i].y*(1<<shift)),-32767,32767));
      out.q[i]=uint16_t(cap(int(poly[i].q),1,62501));
    }
    out.ink=rgb((hex>>16)&255,(hex>>8)&255,hex&255);
    if(replay){
#if defined(ATLAS_HANDHELD)
      if(earlyGarden){facet<true>(out);return;}
#endif
      facet(out);
    }
  }
  static void submitTrim(void* ctx,Vec A,Vec B,Vec C,Vec D,unsigned hex){
    static_cast<Renderer*>(ctx)->submit(A,B,C,D,hex);
  }
  static bool sphere(void* ctx,Vec center,float radius){
    auto& r=*static_cast<Renderer*>(ctx);
    const auto p=r.camera(center);
    // Conservative sphere bounds for both aspect ratios, with two
    // extra pixels of lateral margin for luminous edges.
    return p.q+radius>=Near &&
      std::abs(p.x)*r.f<=(r.cx+2)*p.q+radius*(r.f+r.cx+2)&&
      std::abs(p.y)*r.f<=(r.cy+2)*p.q+radius*(r.f+r.cy+2);
  }
  void rig(bool again){
    replay=again;submitted=0;

    Trim d{w,w.shipActive(),2-(div-1),this,again?nullptr:emit,submitTrim,sphere};
    fittings(d,effects());
  }
  // Light masks are evaluated at the first visible surface, inside finite
  // volumes. No transparent full-screen post effect or light behind walls.
  void lighting(){
    const int mode=effects();
    if(!mode)return;
    const float inv=1/f;
    // Auto on the CYD samples the gentle falloff once per 2×2 patch,
    // including native idle refreshes. Full always uses individual rays.
#if defined(ATLAS_HANDHELD)
    const bool rich=a.fx==2;
#else
    const bool rich=a.fx==2||div==1;
#endif
    const bool running=w.shipActive();
    // Coarsen only the slow variation of Auto light on a continuous
    // surface. At occluding edges shade each pixel from its own depth.
    auto ramp=[&](int x,int y,int q)->uint16_t{
        if(q<245||q==65535)return 0;
        const float up=(cy-y-.5f)*inv,forward=cp-up*sp;
#if defined(ATLAS_HANDHELD)
        const float t=q<4096?distances.values[q]:Scale/q;
#else
        const float t=Scale/q;
#endif
        const float off=(x+.5f-cx)*inv;
        const float X=eye.x+t*(sh*forward+ch*off),u=X-16;
        const bool wall=(mode&1)&&std::abs(u)>8;
        if(!wall && ((w.wing==1 && std::abs(u+.5f)>=4) ||
                     (w.wing==2 && std::abs(u)>=7.2f)))return 0;
        const float Y=eye.y+t*(sp+up*cp),Z=eye.z+t*(ch*forward-sh*off);
        int r=0,g=0,b=0;
        if(wall&&Y<16){
          // Warm practicals on the underside of recurring service bays.
          const float k=std::abs(u)-11.5f,v=Z-8*int(Z/8)-4;
          const int lamp=int(24-3*k*k-3*v*v-2*std::abs(Y-4*int(Y/4)-2));
          if(lamp>0){r=lamp*2;g=lamp;b=w.wing==3&&Y>4?lamp*2:lamp/3;}
        }
        if(w.wing==1&&(mode&2)&&std::abs(u+.5f)<4&&Z>10&&Z<32&&Y>4.97f){
          const float fall=5+(Z-16)*.5f;
          // Feather both edges of the spray. Highlights are individual
          // depth-tested ripples on the lips, never a stripe over the flume.
          const float plume=1.65f-std::abs(Y-fall-.1f);
          const float limit=(running?13.4f:9.4f)-Y;
          if(plume>0&&limit>0){
            const float k=std::min(1.f,std::min(plume,limit)*1.5f);
            const int fog=int((24-6*std::abs(u+.5f))*k);
            r+=fog/2;g+=fog;b+=fog;
          }
        }
        if(w.wing==2&&(mode&4)&&Z>33.7f&&Z<40.2f&&std::abs(u)<7.2f&&Y>5.95f&&Y<13.2f){
          int light=cap(int(78-8*std::abs(u)-8*std::abs(Y-8)),0,72);
          r+=light/2;g+=running?light:light/2;
        }
        if(w.wing==3&&(mode&8)){
          if(Y>2.9f&&Y<15.1f&&Z>23&&Z<32){
            float dz=Z-27.5f;
            int spot=cap(int((running?58:32)-3*(u*u+dz*dz)),0,96);
            r+=spot;g+=spot;b+=spot;
          }else if(rich&&Y>9&&Y<12&&Z>21&&Z<33&&std::abs(u)>14.9f){
            int glint=cap(int(45-90*std::abs(Z-24-.55f*(Y-10)-sh)),0,40);
            r+=glint/2;g+=glint;b+=glint;
          }
        }
        return rgb(r,g,b);
    };
    const int step=rich?1:2;
    // Select the local rig once. An isolated mask with no lights on this
    // deck must not spend time reconstructing world positions.
    if(!(mode&(1|(1<<w.wing))))return;
    for(int y=first;y<end;y+=step){
#if defined(ATLAS_HANDHELD)
      if((y&7)==0)service();
#endif
      int base=(y-first)*width;
      for(int x=0;x<width;x+=step){
        int j=base+x,q=m.depth[j];
        const auto ink=ramp(x,y,q);
        if(ink)m.color[j]=add(m.color[j],ink);
        if(step==1)continue;
        auto neighbour=[&](int k,int X,int Y){
          const int z=m.depth[k];
          auto shade=std::abs(z-q)<=q/48?ink:ramp(X,Y,z);
          if(shade)m.color[k]=add(m.color[k],shade);
        };
        if(x+1<width)neighbour(j+1,x+1,y);
        if(y+1<end){
          neighbour(j+width,x,y+1);
          if(x+1<width)neighbour(j+width+1,x+1,y+1);
        }
      }
    }
  }
