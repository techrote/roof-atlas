#if defined(ATLAS_HANDHELD)
  void choosePlants(Trim& d){
    if(a.stableGrowth&&a.extendedGrowth&&w.wing==1){
      d.broad=a.flora>=1;
      d.thicket=a.flora==3;
      if(a.flora>=2)d.sprig=sprig;
    }
  }
  // The textured strip turns about a real 3D stem. Both ends are projected
  // independently. Interpolate reciprocal depth down the stem so the leaves
  // pass behind rails and branches on the way down. Stamp n=2 is a cutout.
  static void ATLAS_HOT sprig(void* ctx,Vec root,Vec tip,float width,unsigned kind){
    // Bit two mirrors a tile. Higher bits select another four-species bank.
    const unsigned index=((kind>>1)&~3u)|(kind&3);
    if(index>=sizeof(botany::atlas)/sizeof(*botany::atlas))return;
    auto& r=*static_cast<Renderer*>(ctx);
    const int id=r.submitted++;
    if(!(id&127))r.service();
    if((r.replay&&id<r.replayFrom)||(!r.replay&&r.replayFrom>=0))return;
    Point a=r.camera(root),b=r.camera(tip);
    if(std::max(a.q,b.q)<Near||width<=0)return;
    float u=0,v=1;
    if(a.q<Near){u=(Near-a.q)/(b.q-a.q);a=cut(a,b);}
    if(b.q<Near){v=(a.q-Near)/(a.q-b.q);b=cut(b,a);}
    a=r.project(a);b=r.project(b);
    if(a.y>b.y){std::swap(a,b);std::swap(u,v);}
    auto ceiling=[](float y){
#if defined(__XTENSA__)
      int x;
      asm("ceil.s %0, %1, 0" : "=a"(x) : "f"(y));
      return x;
#else
      return int(std::ceil(y));
#endif
    };
    const int lo=std::max(0,ceiling(a.y)),hi=std::min(r.height,ceiling(b.y));
    if(lo>=hi)return;
    const float scale=.5f*width*r.f/Scale;
    const float left=std::min(a.x-a.q*scale,b.x-b.q*scale);
    const float right=std::max(a.x+a.q*scale,b.x+b.q*scale);
    if(left>=r.width||right<=-.25f)return;
    Stamp local;
    Stamp* slot=r.replay?&local:r.reserveStamp(id);
    if(!slot)return;
    auto& s=*slot;
    s.n=2;s.low=lo;s.high=hi;s.ink=uint16_t(index|((kind&4)<<6));
    s.wet=r.a.ripple&&(index==0||index==4||index==5||index==6||index==8||index==9);
    s.x[0]=int16_t(cap(int(8*a.x),-32767,32767));
    s.x[1]=int16_t(cap(int(8*b.x),-32767,32767));
    s.y[0]=int16_t(cap(int(8*a.y),-32767,32767));
    s.y[1]=int16_t(cap(int(8*b.y),-32767,32767));
    if(r.directTrim){
      // A two-point cutout leaves two x slots unused. Store its exact
      // inverse height once for all strips, including the other core.
      static_assert(sizeof(float)==2*sizeof(*s.x));
      const float inv=quotient(1.f,float(std::max(1,s.y[1]-s.y[0])));
      std::memcpy(s.x+2,&inv,sizeof inv);
    }
    s.y[2]=int16_t(u*4096);s.y[3]=int16_t(v*4096);
    s.q[0]=uint16_t(cap(int(a.q),1,62501));s.q[1]=uint16_t(cap(int(b.q),1,62501));
    s.q[2]=uint16_t(cap(int(8*a.q*scale),1,32767));
    s.q[3]=uint16_t(cap(int(8*b.q*scale),1,32767));
    if(r.replay){
      if(r.earlyGarden)r.frontFacet(s);else r.finalFacet(s);
    }else if(r.nativeMasks)r.indexNative(lo,hi);
    else if(r.facetRows)r.indexFacet(lo,hi,int(std::min(right,float(r.width))-std::max(left,0.f)));
  }
  template<bool beforeShade,bool direct> ATLAS_INLINE void drawSprig(const Stamp& s,int start){
    const auto& tile=plants.pixels[s.ink&255];
    float inv;
    if constexpr(direct)std::memcpy(&inv,s.x+2,sizeof inv);
    else inv=quotient(1.f,float(std::max(1,s.y[1]-s.y[0])));
    const float v0=float(s.y[2])*s.q[0],dv=float(s.y[3])*s.q[1]-v0;
    const int last=std::min(end,int(s.high));
    const float center=s.x[0],dx=float(s.x[1]-s.x[0]);
    const float halfWidth=s.q[2],dw=float(s.q[3]-s.q[2]);
    const float q=s.q[0],dq=float(s.q[1]-s.q[0]);
    for(int y=std::max(start,int(s.low));y<last;y++){
      const float t=std::max(0.f,std::min(1.f,(8*y-s.y[0])*inv));
      const int mid=int(center+t*dx)-(direct?0:int(8*sampleX(y)));
      const int hw=std::max(1,int(halfWidth+t*dw));
      const int left=mid-hw;
      int x0=std::max(0,(left+7)>>3),x1=std::min(width,(mid+hw+7)>>3);
      if(x0>=x1)continue;
      const int depth=int(q+t*dq);
      // A cutout has one exact depth per row. Reject fully occluded
      // rows before either texture division or reading the atlas. For
      // partial rows keep the original left edge as the texture origin.
      const bool wide=x1-x0>=10;
      if constexpr(direct){
        const auto* z=m.depth+(y-first)*width;
        while(x0<x1&&z[x0]>=depth)++x0;
        if(x0==x1)continue;
      }
      const int row=cap(int((v0+dv*t)*(24.f/4096))/depth,0,23);
      const uint16_t* tex=tile[row];
      const int du=65536/hw;
      int off=(8*x0-left)*du;
      int step=8*du;
      // Clip in quantized texture coordinates, including the fractional
      // offset of clipped and staggered stems. Keep the original texel phase.
      if(wide&&(a.perfMask&1)){
        const auto& span=plants.bounds[s.ink&255][row];
        if(!span[1])continue;
        const int lo=((s.ink&256)?16-span[1]:span[0])<<13;
        const int hi=((s.ink&256)?16-span[0]:span[1])<<13;
        if(off+(x1-x0-1)*step>=hi)x1=x0+(hi-off+step-1)/step;
        if(off<lo){
          const int skip=(lo-off+step-1)/step;
          off+=skip*step;
          x0+=skip;
        }
        if(x0>=x1)continue;
      }
      if(s.ink&256){off=(16<<13)-1-off;step=-step;}
      int i=(y-first)*width+x0;
      if constexpr(direct){
        // With the complete geometric hull mask, overwritten faces
        // cannot disappear from later animated frames.
        auto* z=m.depth+i;
        int n=x1-x0;
        auto* dst=m.color+i;
        auto* highBytes=m.glow+i;
        // Card counters are collected only in the host builds.
#if defined(ARDUINO)
        constexpr uint8_t card=255;
#else
        constexpr uint8_t card=254;
#endif
        // Pin the start of this texture row. Otherwise LX6 adds the
        // atlas base and the row offset separately at each leaf pixel.
#if defined(__XTENSA__)
        asm("" : "+r"(tex));
#endif
        auto* stop=z+n;
        for(;z<stop;++z,++dst,++highBytes,off+=step){
          if(*z>=depth)continue;
          const unsigned color=tex[unsigned(off)>>13];
          if(!color)continue;
          *dst=uint16_t(color);
          *highBytes=card;
          *z=uint16_t(depth);
        }
        continue;
      }
      if constexpr(beforeShade){
        if(a.perfMask&8){
          // Neighbouring leaf pixels often cover the same hull face. Keep
          // its visibility bit sticky without another read/modify/write.
          auto* const z=m.depth;
          auto* const surface=m.color;
          auto* const glow=m.glow;
          auto* const marks=behindTrim;
          unsigned previous=~0u;
          unsigned prefix=0x4000u|(s.wet<<8);
#if !defined(ARDUINO)
          prefix|=0x200u;
#endif
          const int stop=i+(x1-x0);
          // Many rows begin behind the ship or another plant. Skip the
          // already covered prefix, then advance the texture phase once.
          if((a.tuning&8)&&z[i]>=depth){
            const int begin=i;
            do{++i;}while(i<stop&&z[i]>=depth);
            if(i==stop)continue;
            off+=(i-begin)*step;
          }
          for(;i<stop;++i,off+=step){
            const unsigned old=z[i];
            if(unsigned(depth)<=old)continue;
            const unsigned color=tex[off>>13];
            if(!color)continue;
            if(marks&&old){
              const unsigned id=surface[i]&0x7fff;
              if(id!=previous&&!(id&0x4000)){
                marks[id>>3]|=uint8_t(1u<<(id&7));
                previous=id;
              }
            }
            surface[i]=uint16_t(prefix|(color&255));
            glow[i]=uint8_t(color>>8);
            z[i]=uint16_t(depth);
          }
          continue;
        }
      }
      for(int x=x0;x<x1;++x,++i,off+=step){
        if(depth<=m.depth[i])continue;
        const unsigned color=tex[off>>13];
        if(!color)continue;
        if constexpr(beforeShade){
          if(behindTrim&&m.depth[i]&&!(m.color[i]&0x4000)){
            const int id=m.color[i]&0x7fff;
            behindTrim[id>>3]|=uint8_t(1u<<(id&7));
          }
          m.color[i]=uint16_t(0x4000|(s.wet<<8)|(color&255));
#if !defined(ARDUINO)
          m.color[i]|=0x200;
#endif
          m.glow[i]=uint8_t(color>>8);
        }else {m.color[i]=uint16_t(color);m.glow[i]=0;}
        m.depth[i]=uint16_t(depth);
      }
    }
  }
#endif
