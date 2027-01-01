  // Submit detail once per frame. Clip against the same near plane as the
  // hull. Store a compact, variable-scale subpixel polygon, never a second
  // framebuffer. If heap is tight replay only the unbuffered tail per strip.
  struct Stamp {
#if defined(ATLAS_HANDHELD)
    int16_t x[4],y[4];uint16_t q[4],ink;
    uint16_t low:9,n:3,shift:3,wet:1;
    uint16_t high:9,extra:7;
#else
    int16_t x[6],y[6];uint16_t q[6],ink;
    uint8_t n,shift;
    int16_t low,high;
#endif
  };
  // A temporary route player splits the classic board's free heap.
  // Acquire only the pages used by visible polygons. Each CYD page is 1920 B
  // and no individual contiguous 31 KiB allocation is required.
#if defined(ATLAS_HANDHELD)
  // Only near-plane clipping can turn a four-vertex plate into five or
  // six vertices. Store those extra corners separately, at full precision.
  struct Extra {int16_t x[2],y[2];uint16_t q[2];};
  static constexpr int Pages=25,PerPage=64,ExtraMain=64,ExtraLimit=96;
  int extraCount=0;
  static_assert(sizeof(Stamp)==30 && Span<512 && ExtraLimit<128);
  static_assert(24*PerPage*sizeof(Stamp)+(ExtraLimit+1)*sizeof(Extra)<=17*2816);
  // Borrow nine existing pages for deck fittings. Reserve them
  // before launching the worker, so neither core touches the other's pages.
  static constexpr int TailPages=9,TailStart=(Pages-TailPages)*PerPage;
  static constexpr int SpanBase=8*Span-(Pages*PerPage-TailStart);
  bool splitRig=false,tail=false;
  uint32_t rigTime=0;
  // Consecutive fittings often share the same offscreen side. Remember
  // one world-space plane per producer. The hint is valid for this pose,
  // and only rejects a primitive when every vertex is strictly outside.
  Vec planeNormal{};
  float planeCut=0;
  bool planeActive=false;
  void ATLAS_HOT rememberPlane(float x,float y,float q){
    const float t=q*cp-y*sp;
    planeNormal={x*ch+t*sh,y*cp+q*sp,t*ch-x*sh};
    const auto& n=planeNormal;
    // An extra projected pixel and a world-space margin cover clipping
    // ties and the different evaluation order of the dot product.
    planeCut=eye.x*n.x+eye.y*n.y+eye.z*n.z-.02f;
    planeActive=true;
  }
  bool offside(Vec v)const{
    return v.x*planeNormal.x+v.y*planeNormal.y+v.z*planeNormal.z<planeCut;
  }
#else
  static constexpr int Pages=20,PerPage=64;
#endif
  struct Store {
#if defined(ATLAS_HANDHELD)
    Extra clips[ExtraLimit+1];
#endif
    Stamp* page[Pages]{};
    int allocated=0;
#if defined(ATLAS_HANDHELD)
    uint8_t* masks=nullptr;
    NextStrip* ahead=nullptr;
    bool constrained=false;
    void collectTail(){
      // No job may still be using the tail. Recover every spare page,
      // including a partial reservation, for ordered serial submission.
      for(int i=allocated;i<Pages;++i)if(page[i]){
        std::swap(page[allocated],page[i]);++allocated;
      }
    }
    bool reserveTail(){
      if(constrained)return false;
      // Reuse the high-water allocation from the last frame. Reserving
      // extra copies of these pages can displace the lookahead buffer.
      while(allocated<TailPages)if(!extend())return false;
      allocated-=TailPages;
      for(int i=TailPages-1;i>=0;--i)
        std::swap(page[allocated+i],page[Pages-TailPages+i]);
      return true;
    }
#endif
    bool extend(){
      if(allocated>=Pages)return false;
      if(page[allocated]){++allocated;return true;}
      Stamp* next=new(std::nothrow) Stamp[PerPage];
#if defined(ATLAS_HANDHELD)
      // Submit before any lookahead work. A visible stamp page takes
      // priority over speculative depth, even when the view gets denser.
      if(!next&&ahead){
        delete ahead;ahead=nullptr;constrained=true;
        next=new(std::nothrow) Stamp[PerPage];
      }
#endif
      if(!next)return false;
      page[allocated++]=next;
      return true;
    }
    Stamp& operator[](int i){return page[i/PerPage][i%PerPage];}
    void clear(){
      for(auto& p:page){delete[] p;p=nullptr;}
      allocated=0;
#if defined(ATLAS_HANDHELD)
      delete[] masks;masks=nullptr;
      delete ahead;ahead=nullptr;constrained=false;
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
  // Half and Third leave a gap between the colour strip and the four
  // carried bloom rows at its far end. Index only the cached stamp prefix.
  // Each list holds a count followed by stamp IDs in original draw order.
  static constexpr int ListWords=600;
  static_assert(5*ListWords+121<=Band*Span-36*160);
  static_assert(6*ListWords+161<=Band*Span-36*120);
  static_assert(4*ListWords+81<=Band*Span-32*107);
  static_assert(5*ListWords+108<=Band*Span-32*80);
  static_assert(Pages*PerPage*(4+160/8)<65536);
  // Shorter bands start the first DMA sooner. On the 320x240 garden,
  // six 40-row writes or five 48-row writes cover the panel evenly.
  // Five 44-row transfers leave a final 20-row transfer. The six
  // index lists still fit past the larger strip and its saved guards.
  static_assert(6*ListWords+121<=Band*Span-30*160);
  static_assert(5*ListWords+81<=Band*Span-24*107);
  // At Native the 16 fresh rows per strip fit in NextStrip exactly.
  // The 20-row working set leaves four rows for guarded colours and
  // four more for one 1280-bit polygon mask per strip, in draw order.
  static constexpr int NativeRows=16,NativeBands=240/NativeRows,MaskWords=80;
  static_assert(NativeBands==15 && NativeBands*NativeRows==240 && Pages*PerPage%16==0);
  static_assert(NativeRows*Span<=NextStrip::Capacity);
  static_assert(NativeBands*MaskWords<=(Band-NativeRows-8)*Span);
  const bool nativeGarden=earlyGarden&&w.wing==1&&a.faceMode>=13&&div==1&&width==Span;
  // These two modes have unshifted sample columns. Keep a conservative
  // hull mask so animated cutouts can expose the same surfaces at rest.
  const bool directTrim=(nativeGarden||(earlyGarden&&w.wing==1&&div==2&&a.sampling==2&&!stagger))&&a.nativeTrim;
  uint16_t* const nativeMasks=nativeGarden?m.color+(NativeRows+4)*Span:nullptr;
  const int stepRows=nativeGarden?NativeRows:earlyGarden&&w.wing==1&&a.landscape&&a.faceMode>=12&&div>1
                   ?(div==2?(a.bandDepth&&(a.tuning&16)?22:20):16):(div==2?28:24);
  int facetStep()const{return stepRows;}
  uint16_t* const facetRows=earlyGarden&&div>1&&a.faceMode>=6?
    m.color+(facetStep()+4)*width:nullptr;
  uint16_t* facetList(int band)const{return facetRows+height+1+band*ListWords;}
  void ATLAS_HOT indexNative(int lo,int hi){
    if(tail||used>MaskWords*16)return; // scan the uncached suffix in draw order
    const uint16_t bit=uint16_t(1u<<((used-1)&15));
    for(int band=(lo-2)/NativeRows;band<=(hi-3)/NativeRows;++band)
      nativeMasks[band*MaskWords+((used-1)>>4)]|=bit;
  }
  void ATLAS_HOT indexFacet(int lo,int hi,int span){
    if(tail){
      // The end of the output strip is spare during setup.
      m.out[SpanBase+used-1-TailStart]=uint16_t(span);
      return;
    }
    // A row has a fixed edge cost and a smaller per-pixel term. Use
    // unsigned differences so even 1600 full-width plates fit in a row.
    const int cost=4+(span>>3);
    facetRows[lo]+=cost;
    facetRows[hi]-=cost;
    // Row b*step+2 begins band b. The preceding four rows are already
    // in the guard cache. [lo,hi) never includes row hi.
    const int begin=(lo-2)/facetStep(),last=(hi-3)/facetStep();
    for(int band=begin;band<=last;band++){
      auto* list=facetList(band);
      if(list[0]<ListWords-1)list[++list[0]]=uint16_t(used-1);
    }
  }
  void balanceFacets(){
    // Replace the differences with row costs and find the nearest half
    // of the work. Leave small jobs (under 96 narrow rows) on one core.
    int weight=0;
    for(int start=0;start<height;){
      const int stop=std::min(height,(start?start:2)+facetStep());
      int sum=0;
      for(int y=start;y<stop;y++){
        weight=uint16_t(weight+facetRows[y]);
        facetRows[y]=uint16_t(weight);
        sum+=weight;
      }
      int cut=start;
      if(sum>=384){
        int remaining=sum;
        while(cut<stop&&remaining>facetRows[cut])
          remaining-=2*facetRows[cut++];
      }
      facetRows[start]=uint16_t(cut);
      start=stop;
    }
  }
#endif
  // Keep the fallback polygon loop out of draw's register-heavy body.
#if defined(ARDUINO)
  __attribute__((noinline))
#endif
  void finalFacet(const Stamp& s){facet<false>(s);}
  #include "sprigs.inc"
#if defined(ATLAS_HANDHELD)
  // Native and Half Weave keep the whole conservative hull mask. In this
  // case a fitting can directly replace the winner without reading or
  // preserving its face ID. Keep the specialized loops resident on ESP32.
#if defined(ARDUINO)
  __attribute__((noinline))
#endif
  void ATLAS_HOT directFacet(const Stamp& s){facet<true,true>(s);}
#endif
  template<bool beforeShade=false,bool direct=false> ATLAS_INLINE void facet(const Stamp& s){
    int start=first;
#if defined(ATLAS_HANDHELD)
    if constexpr(beforeShade)start=firstNew;
#endif
    if(s.low>=end||s.high<=start)return;
    const uint16_t* depthAt=s.q;
    const int16_t *xs=s.x,*ys=s.y;
#if defined(ATLAS_HANDHELD)
    if constexpr(beforeShade&&!direct){
      if(directTrim&&!behindTrim&&s.n<=4){
        directFacet(s);
        return;
      }
    }
    if(s.n==2){drawSprig<beforeShade,direct>(s,start);return;}
    int16_t px[6],py[6];uint16_t pq[6];
    if(!direct&&s.n>4){
      const auto& more=stamps.clips[s.extra];
      for(int i=0;i<4;++i){px[i]=s.x[i];py[i]=s.y[i];pq[i]=s.q[i];}
      for(int i=4;i<s.n;++i){px[i]=more.x[i-4];py[i]=more.y[i-4];pq[i]=more.q[i-4];}
      xs=px;ys=py;depthAt=pq;
    }
#endif
    static constexpr float units[]={1,.5f,.25f,.125f,.0625f,.03125f,.015625f};
    const float inv=units[s.shift];
    // Crossings are finite signed subpixels. Round directly to the
    // strict right edge, then clip in integers. Negative crossings
    // round to a non-positive value and cannot add a visible column.
    auto edge=[](float x){
#if defined(__XTENSA__) && defined(ATLAS_HANDHELD)
      // The classic ESP32 converts to an integer in one instruction.
      int i;
      asm("ceil.s %0, %1, 0" : "=a"(i) : "f"(x));
      return i;
#else
      const int i=int(x);return i+(x>i);
#endif
    };
#if defined(ATLAS_HANDHELD)
    // The same two edges cover a run of rows. In direct mode cache
    // their reciprocals too, with a correction on every crossing.
    struct Crossing {
      int y;
      float dy,x,dx,q,dq,inv;
    };
    Crossing edges[2]{};
    unsigned lastPair=0;
    auto cache=[&](int k,int j){
      const float dy=float(ys[j]-ys[k]);
      return Crossing{ys[k],dy,float(xs[k]),float(xs[j]-xs[k]),
                      float(depthAt[k]),float(depthAt[j]-depthAt[k]),direct?quotient(1.f,dy):0.f};
    };
#endif
    const int last=std::min(end,int(s.high));
    int nextRow=0;
    unsigned pair=0;
    for(int y=std::max(start,int(s.low));y<last;++y){
      const int row=y<<s.shift;
      float l=1e8f,r=-1e8f,ql=0,qr=0;
      // Index by the vertices below this sample. A nonzero word names
      // both crossed edges in original traversal order (k,j,k,j).
      // Folded quads with four crossings and near-plane cuts with more
      // than four vertices still need the complete extrema search.
      static constexpr uint16_t pairs[]={
        0,0x2001,0x0112,0x2012,0x2012,0x0112,0x2001,0, // triangles
        0,0x3001,0x0112,0x3012,0x1223,0,0x0123,0x3023, // quads
        0x3023,0x0123,0,0x1223,0x3012,0x0112,0x3001,0
      };
      if(!direct||y>=nextRow){
        const int mask=(row<s.y[0])+2*(row<s.y[1])+4*(row<s.y[2]);
        const int index=s.n==3?mask:s.n==4?8+mask+8*(row<s.y[3]):0;
        pair=pairs[index];
        if constexpr(direct){
          // A crossing pair is constant up to the next distinct vertex
          // scanline. Folded quads still use the extrema search below.
          int boundary=last<<s.shift;
          for(int j=0;j<s.n;++j)if(row<s.y[j])boundary=std::min(boundary,int(s.y[j]));
          nextRow=(boundary+(1<<s.shift)-1)>>s.shift;
        }
      }
      auto hit=[&](int k,int j,float& x,float& q){
        // Crossings cannot be horizontal. Endpoints give 0 or 1 exactly.
        const float t=quotient(float(row-ys[k]),ys[j]-ys[k]);
        x=(xs[k]+t*(xs[j]-xs[k]))*inv;
        q=depthAt[k]+t*(depthAt[j]-depthAt[k]);
      };
      if(pair){
#if defined(ATLAS_HANDHELD)
        if(direct||(beforeShade&&(a.tuning&8))){
          if(pair!=lastPair){
            edges[0]=cache(pair>>12,(pair>>8)&15);
            edges[1]=cache((pair>>4)&15,pair&15);
            lastPair=pair;
          }
          auto cross=[&](const Crossing& e,float& x,float& q){
            float n=float(row-e.y),t;
            if constexpr(direct){
              // n and dy are exact subpixel integers, |n|<=|dy|<65536.
              // A non-exact quotient is at least 1/(2*65535) ulp from
              // a rounding midpoint. The residual correction errs by
              // less than 8*2^-24 ulp. Keep both multiply-adds fused.
              t=n*e.inv;
#if defined(__XTENSA__) && defined(ARDUINO) && defined(CONFIG_IDF_TARGET_ESP32)
              asm("maddn.s %0, %2, %1\n\t"
                  "maddn.s %1, %0, %3"
                  : "+&f"(n), "+&f"(t) : "f"(-e.dy), "f"(e.inv));
#else
              t=std::fma(std::fma(-e.dy,t,n),e.inv,t);
#endif
            }else t=quotient(n,e.dy);
            x=(e.x+t*e.dx)*inv;
            q=e.q+t*e.dq;
          };
          cross(edges[0],l,ql);
          cross(edges[1],r,qr);
        }else
#endif
        {
          hit(pair>>12,(pair>>8)&15,l,ql);
          hit((pair>>4)&15,pair&15,r,qr);
        }
        if(l>r){std::swap(l,r);std::swap(ql,qr);}
      }else{
        for(int j=0,k=s.n-1;j<s.n;k=j++){
          if((row<ys[k])==(row<ys[j]))continue;
          float x,q;hit(k,j,x,q);
          if(x<l){l=x;ql=q;}if(x>r){r=x;qr=q;}
        }
      }
      if constexpr(!direct){const float offset=sampleX(y);l-=offset;r-=offset;}
      const int x0=std::max(0,edge(l)),x1=std::min(width,edge(r));
      if(x0>=x1)continue;
      float dq=qr==ql?0.f:quotient(qr-ql,r-l),q=ql+(x0-l)*dq;
      int i=(y-first)*width+x0;
#if defined(ATLAS_HANDHELD)
      if constexpr(direct){
        // Keep the reference float accumulation even behind occluders.
        const unsigned low=0x4000u|(s.wet<<8)|(s.ink&255),high=s.ink>>8;
        auto* z=m.depth+i;
        auto* dst=m.color+i;
        auto* highBytes=m.glow+i;
        auto* stop=z+(x1-x0);
        for(;z<stop;++z,++dst,++highBytes,q+=dq){
          const int depth=int(q);
          if(depth>*z){
            *z=uint16_t(depth);
            *dst=uint16_t(low);
            *highBytes=uint8_t(high);
          }
        }
        continue;
      }
      if constexpr(beforeShade){
        if(a.tuning&8){
          // One plate colour for the whole row. Hull visibility only
          // changes when the hull ID behind a winning pixel changes.
          auto* const z=m.depth;
          auto* const surface=m.color;
          auto* const glow=m.glow;
          auto* const marks=behindTrim;
          const unsigned low=0x4000u|(s.wet<<8)|(s.ink&255),high=s.ink>>8;
          unsigned previous=~0u;
          const int stop=i+(x1-x0);
          for(;i<stop;++i,q+=dq){
            const int depth=int(q),old=z[i];
            if(depth<=old)continue;
            if(marks&&old){
              const unsigned id=surface[i]&0x7fff;
              if(id!=previous&&!(id&0x4000)){
                marks[id>>3]|=uint8_t(1u<<(id&7));
                previous=id;
              }
            }
            surface[i]=uint16_t(low);
            glow[i]=uint8_t(high);
            z[i]=uint16_t(depth);
          }
          continue;
        }
      }
#endif
      for(int x=x0;x<x1;++x,++i,q+=dq){
        const int depth=int(q);
        if(depth<=m.depth[i])continue;
#if defined(ATLAS_HANDHELD)
        if constexpr(beforeShade){
          // An animated leaf or moving vane may expose this voxel again
          // without a camera change. Keep its ID in the stationary bin.
          if(behindTrim && m.depth[i] && !(m.color[i]&0x4000)){
            const int id=m.color[i]&0x7fff;
            behindTrim[id>>3]|=uint8_t(1u<<(id&7));
          }
          m.color[i]=uint16_t(0x4000|(s.wet<<8)|(s.ink&255));
          m.glow[i]=uint8_t(s.ink>>8);
          m.depth[i]=uint16_t(depth);
          continue;
        }
#endif
        m.depth[i]=uint16_t(depth);m.color[i]=s.ink;m.glow[i]=0;
      }
    }
  }
  Stamp* ATLAS_HOT reserveStamp(int id){
#if defined(ATLAS_HANDHELD)
    if(tail){
      if(used==Pages*PerPage){replayFrom=id;return nullptr;}
      return &stamps[used++];
    }
    if(splitRig&&used==TailStart){replayFrom=id;return nullptr;}
#endif
    if(used==stamps.allocated*PerPage&&!stamps.extend()){
      replayFrom=id;return nullptr;
    }
    return &stamps[used++];
  }
  // In doubled coordinates both stagger phases lie on integers. Cull
  // a narrow stamp only if *neither* phase has a quantized sample.
  bool missesStagger(float left,float right,int shift)const{
    const int scale=1<<shift;
    auto bound=[&](float x){
      int q=cap(int(x*scale),-32767,32767);
      return cap((4*q+3*scale-1)>>(shift+1),0,width*2);
    };
    return bound(left)>=bound(right);
  }
  void ATLAS_HOT submit(Vec A,Vec B,Vec C,Vec D,unsigned hex){
    int id=submitted++;
#if defined(ATLAS_HANDHELD)
    // Replay still walks the generators to preserve emission order.
    // Keep polling during that prefix even though its plates are cached.
    if(!(id&127))service();
#endif
    if(replay&&id<replayFrom)return;
    if(!replay&&replayFrom>=0)return;
    // Trim::tri repeats C as D. Its extra zero-length edge can never
    // cross either the near plane or a sample row.
    const int vertices=C.x==D.x && C.y==D.y && C.z==D.z?3:4;
    Point p[]={camera(A),camera(B),camera(C),{}},poly[6];
    if(vertices==4)p[3]=camera(D);
    int n=0;
    // Most plates need no cuts. Do not walk all adjoining pairs for them.
    if(p[0].q>=Near&&p[1].q>=Near&&p[2].q>=Near&&(vertices==3||p[3].q>=Near)){
      n=vertices;
      for(int i=0;i<n;i++)poly[i]=project(p[i]);
    }else{
      for(int i=0;i<vertices;i++){
        const Point s=p[i],t=p[i+1==vertices?0:i+1];
        if(s.q>=Near)poly[n++]=project(s);
        if((s.q>=Near)!=(t.q>=Near)){
          poly[n++]=project(cut(s,t));
        }
      }
      if(n<3)return;
    }
    float top=poly[0].y,bottom=top,left=poly[0].x,right=left;
    for(int i=1;i<n;i++){
      left=std::min(left,poly[i].x);right=std::max(right,poly[i].x);
      top=std::min(top,poly[i].y);bottom=std::max(bottom,poly[i].y);
    }
    if(left>=width||right<(stagger?-.25f:0.f)||top>=height||bottom<0)return;
    // An extreme coordinate already carries the largest magnitude.
    const float extent=std::max(std::max(-left,right),std::max(-top,bottom));
    int shift=6;
    while(shift>0&&extent*(1<<shift)>32760)--shift;
    // A stamp covers [ceil(min), ceil(max)) in its *quantized* space.
    // Subpixel leaves without a sample must not consume a page or force
    // a replay. Crude rejection on the unquantized size would lose edges.
    const int scale=1<<shift;
    auto bound=[=](float v){return (cap(int(v*scale),0,32767)+scale-1)>>shift;};
    const int lo=bound(top),hi=std::min(height,bound(bottom));
    if(lo>=hi || (stagger?missesStagger(left,right,shift):bound(left)>=bound(right)))return;
    if(replay && (lo>=end||hi<=first))return;
#if defined(ATLAS_HANDHELD)
    // The worker and the main producer have disjoint clip ranges.
    // A full range takes the ordinary ordered replay path. Replayed
    // plates use one scratch entry and are consumed synchronously.
    if(!replay && n>4 && extraCount>=(tail?ExtraLimit-ExtraMain:ExtraMain)){
      replayFrom=id;return;
    }
#endif
    Stamp local;
    Stamp* slot=replay?&local:reserveStamp(id);
    if(!slot)return;
    Stamp& out=*slot;
#if defined(ATLAS_HANDHELD)
    if(nativeMasks&&!replay)indexNative(lo,hi);
    else if(facetRows&&!replay)
      indexFacet(lo,hi,int(std::min(right,float(width))-std::max(left,0.f)));
#endif
    out.n=uint8_t(n);out.shift=uint8_t(shift);
    out.low=int16_t(lo);out.high=int16_t(hi);
#if defined(ATLAS_HANDHELD)
    out.wet=a.ripple&&RippleMask::accepts(hex);
    if(n>4){
      out.extra=replay?ExtraLimit:(tail?ExtraMain:0)+extraCount++;
      auto& more=stamps.clips[out.extra];
      for(int j=4;j<n;++j){
        more.x[j-4]=int16_t(cap(int(poly[j].x*scale),-32767,32767));
        more.y[j-4]=int16_t(cap(int(poly[j].y*scale),-32767,32767));
        more.q[j-4]=uint16_t(cap(int(poly[j].q),1,62501));
      }
      n=4;
    }
#endif
    for(int i=0;i<n;i++){
      out.x[i]=int16_t(cap(int(poly[i].x*(1<<shift)),-32767,32767));
      out.y[i]=int16_t(cap(int(poly[i].y*(1<<shift)),-32767,32767));
      out.q[i]=uint16_t(cap(int(poly[i].q),1,62501));
    }
    out.ink=rgb((hex>>16)&255,(hex>>8)&255,hex&255);
    if(replay){
#if defined(ATLAS_HANDHELD)
      if(earlyGarden){frontFacet(out);return;}
#endif
      finalFacet(out);
    }
  }
  static void ATLAS_HOT submitTrim(void* ctx,Vec A,Vec B,Vec C,Vec D,unsigned hex){
    static_cast<Renderer*>(ctx)->submit(A,B,C,D,hex);
  }
#if defined(ATLAS_HANDHELD)
  // Fast submission for the dominant case in a garden walk. A cut or
  // a coordinate outside the six-bit subpixel range goes through the
  // full clipper. Leave that path in charge of its own ID and poll.
  static void ATLAS_HOT submitFront(void* ctx,Vec A,Vec B,Vec C,Vec D,unsigned hex){
    auto& r=*static_cast<Renderer*>(ctx);
    if(r.replayFrom>=0){r.submit(A,B,C,D,hex);return;}
    const bool quad=C.x!=D.x||C.y!=D.y||C.z!=D.z;
    if(r.planeActive){
      if(r.offside(A)&&r.offside(B)&&r.offside(C)&&(!quad||r.offside(D))){
        if(!(r.submitted++&127))r.service();
        return;
      }
      r.planeActive=false;
    }
    const Point a=r.camera(A),b=r.camera(B),c=r.camera(C),d=quad?r.camera(D):c;
    if(a.q<Near||b.q<Near||c.q<Near||d.q<Near){
      if(a.q>=Near||b.q>=Near||c.q>=Near||d.q>=Near)r.submit(A,B,C,D,hex);
      else{
        if(r.a.faceMode>=11)r.rememberPlane(0,0,1);
        if(!(r.submitted++&127))r.service();
      }
      return;
    }
    // Quantize the projected positions only once. Integer extrema commute
    // with truncation, so the same Q6 values can drive both rejection and
    // the saved corners. Use the ESP32's integer min/max instructions.
    struct Vertex{int x,y,q;};
    auto q6=[](float value){
#if defined(__XTENSA__)
      int q;
      asm("trunc.s %0, %1, 6" : "=a"(q) : "f"(value));
      return q;
#else
      return int(value*64);
#endif
    };
    auto screen=[&](Point v){
      const Point p=r.project(v);
      return Vertex{q6(p.x),q6(p.y),int(p.q)};
    };
    const Vertex p=screen(a),q=screen(b),s=screen(c),t=quad?screen(d):s;
    const int left=std::min(std::min(p.x,q.x),std::min(s.x,t.x));
    const int right=std::max(std::max(p.x,q.x),std::max(s.x,t.x));
    const int top=std::min(std::min(p.y,q.y),std::min(s.y,t.y));
    const int bottom=std::max(std::max(p.y,q.y),std::max(s.y,t.y));
    const int w=r.width*64;
    const bool outside=left>=w||right<=(r.stagger?-16:0)||top>=r.height*64||bottom<=0;
    // Keep the slow path responsible for adaptive precision, even when
    // truncation happened to land exactly on the safety threshold.
    if((!outside||r.a.faceMode<11)&&(left<=-32760||right>=32760||top<=-32760||bottom>=32760)){
      r.submit(A,B,C,D,hex);
      return;
    }
    const int id=r.submitted++;
    if(!(id&127))r.service();
    if(outside){
      if(r.a.faceMode>=11){
        if(left>=w||right<=(r.stagger?-16:0))r.rememberPlane(left>=w?-1.f:1.f,0,(r.cx+1)/r.f);
        else r.rememberPlane(0,top>=r.height*64?1.f:-1.f,(r.cy+1)/r.f);
      }
      return;
    }
    auto bound=[](int x){return (std::max(x,0)+63)>>6;};
    const int lo=bound(top),hi=std::min(r.height,bound(bottom));
    if(lo>=hi)return;
    if(r.stagger){
      // Same half-column lattice as missesStagger at shift=6.
      if((std::max(0,left+47)>>5)>=(std::min(w,right+47)>>5))return;
    }else if(bound(left)>=bound(right))return;
    Stamp* slot=r.reserveStamp(id);
    if(!slot)return;
    Stamp& out=*slot;
    if(r.nativeMasks)r.indexNative(lo,hi);
    // Span is a workload estimate for the worker split only.
    else if(r.facetRows)r.indexFacet(lo,hi,std::max(0,std::min(right,w)-std::max(left,0))>>6);
    out.low=int16_t(lo);out.high=int16_t(hi);
    out.n=quad?4:3;out.shift=6;out.wet=r.a.ripple&&RippleMask::accepts(hex);
    auto write=[&](int j,const Vertex& v){
      out.x[j]=int16_t(v.x);out.y[j]=int16_t(v.y);
      out.q[j]=uint16_t(cap(v.q,1,62501));
    };
    write(0,p);write(1,q);write(2,s);
    if(quad)write(3,t);
    out.ink=rgb((hex>>16)&255,(hex>>8)&255,hex&255);
  }
#endif
  static bool ATLAS_HOT sphere(void* ctx,Vec center,float radius){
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
#if defined(ATLAS_HANDHELD)
    extraCount=0;
    if(nativeMasks&&!again)std::fill_n(nativeMasks,NativeBands*MaskWords,uint16_t(0));
    if(facetRows&&!again){
      std::fill_n(facetRows,height+1,uint16_t(0));
      for(int y=0;y<height;y+=facetStep())facetList(y/facetStep())[0]=0;
    }
#endif
    Trim d{w,w.shipActive(),2-(div-1),this,again?nullptr:emit,submitTrim,sphere};
#if defined(ATLAS_HANDHELD)
    if(a.faceMode>=8&&!again)d.plate=submitFront;
    choosePlants(d);
    fittings(d,effects()|(a.fxMask&16),splitRig&&!again,a.stableGrowth,a.extendedGrowth,a.tuning&64);
    if(facetRows&&!again&&!splitRig)balanceFacets();
#else
    fittings(d,effects()|(a.fxMask&16));
#endif
  }
  // Light masks are evaluated at the first visible surface, inside finite
  // volumes. No transparent full-screen post effect or light behind walls.
  // One narrow, depth-tested slice through the mist under the west
  // fixture. Reconstruct its intersection with each horizontal view ray.
  // Never shade a nearer surface. Fade out before entering the slice.
  void worklight(){
    const float x=13.02f-eye.x,z=10.52f-eye.z;
    const float forward=x*sh+z*ch,side=x*ch-z*sh;
    if(forward<=.4f||forward>=12||std::abs(side)>forward*1.5f+2)return;
    const float gain=std::min(1.f,std::min(forward-.4f,(12-forward)*.5f));
    int lo=first;
#if defined(ATLAS_HANDHELD)
    if(fast)lo=firstNew;
#endif
    for(int y=lo;y<end;++y){
      const float up=(cy-y-.5f)/f,dir=cp-up*sp;
      if(dir<=.02f)continue;
      const float t=forward/dir;
      const float fall=7.68f-eye.y-t*(sp+up*cp);
      if(fall<0||fall>2.74f)continue;
      const float scale=f/t;
      const float mid=cx-sampleX(y)-.5f+scale*side,radius=scale*(.19f+.39f*fall);
      const float fade=gain*(1.f-fall/2.74f);
      const int depth=int(Scale/t),last=std::min(width,int(mid+radius+1));
      const float inverse=1.f/radius;
      for(int col=std::max(0,int(mid-radius));col<last;++col){
        const int i=(y-first)*width+col;
        if(m.depth[i]>=depth)continue;
        const float u=(col-mid)*inverse;
        const float r=1-u*u;
        if(r<=0)continue;
        const int warm=int(48*fade*r*r);
        m.color[i]=add(m.color[i],rgb(warm,warm*3/4,warm/3));
      }
    }
  }
  void lightSurface(){
    // Select the rig once per strip, outside the per-pixel hot path.
    if(w.wing==1&&pack&&skin::resolve(a)==skin::Oxide){
#if defined(ATLAS_HANDHELD)
      if(fast&&a.faceMode>=5&&a.fx==1&&(a.fxMask&3)==3){
        lightGardenPairs();
        return;
      }
#endif
      lightDeck<1,true>();
    }
    else if(w.wing==1)lightDeck<1>();
    else if(w.wing==2)lightDeck<2>();
    else if(w.wing==3)lightDeck<3>();
    else if(w.wing==5||w.wing==6)derelictLight();
  }
  void lighting(){
    lightSurface();
    if(w.wing==1&&(effects()&33)==33)worklight();
  }
  // Oxide's openings are fixed in ship space. Project a point up the
  // oblique light direction onto two broken roof slots. Store the shade
  // factor above the additive RGB565 light for the existing sample pass.
  // Preserve exact RGB565 carry limits at each discrete tint. Maximum
  // blue is 11 from the lamp, 20 from fog and 25 from spray.
  struct Tints {
    unsigned value[8][16]{};
    constexpr Tints(){
      for(int warm=0;warm<8;warm++)for(int cool=0;cool<16;cool++){
        const int limit=32-warm-cool-(cool>>1);
        value[warm][cool]=(unsigned(limit)<<16)+warm*0x0820+cool*0x0041+
                          ((cool>>2)<<11)+(cool>>1);
      }
    }
  };
  static ATLAS_INLINE const Tints& tintTable(){
#if defined(ARDUINO) && defined(ATLAS_HANDHELD)
    static DRAM_ATTR const Tints palette{};
#else
    static constexpr Tints palette{};
#endif
    return palette;
  }
  template<bool autoRig,bool table=false>
#if defined(ATLAS_HANDHELD) && defined(ARDUINO)
  __attribute__((always_inline))
#endif
  static inline unsigned gardenFactors(float x,float y,float z,float distance,int mode){
    int light=32,amber=0,blue=0;
    if(mode&1){
      if(y<4.6f){
        // Below decks keep a pool of working light around the valve.
        light=21;
        if(z>19&&z<29){
          amber=cap(25-int(6*std::abs(x-15.5f)+5*std::abs(z-24.5f)),0,25);
          light+=amber/2;
        }
      }else{
        const float h=y-5,along=z-.21f*h;
        // Cold vestibule. The west lift is under an open grating.
        light=13+cap(int(along)-5,0,6);
        // At z>=16 the lamp loses at least 22 units. Auto can skip
        // that bound and clamp its nonnegative contribution directly.
        if(x<14&&(autoRig||z<16)){
          const int lamp=22-int(3*std::abs(x-6.5f)+4*std::abs(z-10.5f));
          light+=std::max(0,lamp);blue=std::max(0,lamp)>>1;
        }
        // Outside (7,22), the longitudinal falloff alone exceeds 31.
        // For x>=26 and h>=-.4 the combined loss is at least 49,
        // attained at along=14. The orchard similarly loses 27 at 38.
        if(autoRig?along<=26:(along>7&&along<22&&x<26)){
          // Lost roof panels throw adjacent fingers of sunlight across
          // the drain and onto the lower lip of the damaged sluice.
          const float across=x+.54f*h+.43f*along-24.8f;
          const float band=std::min(std::abs(across)*7.f,std::abs(across+3.9f)*10.f);
          amber=std::max(0,31-int(band+4.5f*std::abs(along-14)));
          light+=amber/2;
        }else if(autoRig||(along>26&&along<38)){
          // A narrower opening in the north orchard above the seed store.
          amber=std::max(0,27-int(5*std::abs(x+.48f*h-16)+4.5f*std::abs(along-32)));
          light+=amber/2;
        }
      }
    }
    if(mode&2){
      // Cool damp air separates the distant structure from the leaves.
      const int fog=cap(int(distance)-7,0,20);
      light-=fog>>1;
      blue+=fog;
      // At z>=21 or y>=9, spray has already fallen to zero.
      if(z>11&&y>4.9f&&(autoRig||(y<9&&z<21))){
        const int spray=25-int(5*std::abs(x-15.1f)+8*std::abs(y-5.5f)+5*std::abs(z-16));
        blue+=std::max(0,spray);
      }
    }
    // Leave just enough headroom for a tint, so addition cannot carry
    // into the next RGB565 channel. Green has twice the resolution.
    const int warm=amber>>2,cool=(blue+2)>>2;
    if constexpr(table){
      const auto& shades=tintTable();
      const auto packed=shades.value[warm][cool];
      return (unsigned(cap(light,8,packed>>16))<<16)|(packed&65535);
    }
    light=cap(light,8,32-warm-cool-(cool>>1));
    return (unsigned(light)<<16) + warm*0x0820 + cool*0x0041 +
           ((cool>>2)<<11) + (cool>>1);
  }
#if defined(ATLAS_HANDHELD) && defined(ARDUINO)
  __attribute__((noinline))
#endif
  static unsigned ATLAS_HOT gardenLight(float x,float y,float z,float distance,int mode){
    return gardenFactors<false>(x,y,z,distance,mode);
  }
  static uint16_t litGardenPixel(unsigned c,unsigned shade){
    // Three separate lanes multiply by the gain in one integer operation.
    constexpr unsigned mask=0x07e0f81f;
    unsigned p=(c|(c<<16))&mask;
    p=((p*(shade>>16))>>5)&mask;
    return uint16_t((p|(p>>16))+shade);
  }
#if defined(ATLAS_HANDHELD)
  // Use concrete IRAM entry points. The ESP32 compiler otherwise folds
  // the paired loop back into the much larger flash-resident lighting().
#if defined(ARDUINO)
  __attribute__((noinline))
#endif
  static unsigned ATLAS_HOT autoLight(float x,float y,float z,float distance){
    return gardenFactors<true>(x,y,z,distance,3);
  }
#if defined(ARDUINO)
  __attribute__((noinline))
#endif
  void ATLAS_HOT lightGardenAuto(){lightPairs<true>();}
  // Auto's invalid-depth sentinels can use unity gain and no tint.
  // litGardenPixel(c,32<<16) is exactly c, including both colour extremes.
  // Keep the same 2x2 anchors across both cores. Neighbours sampling across
  // a depth edge take the same ray as before, including the row phase.
  // The ESP32 stores immediate floats behind L32R + WFR in IRAM routines.
  // One small RAM table allows its FPU to load the hot constants directly.
  // Preserve the binary32 operation order at every falloff boundary.
  // Both IRAM paths use this single data table.
  struct Lamps {
    float floor=4.6f,deck=5,angle=.21f,gate=26,west=14,three=3,bulb=6.5f,four=4,drain=10.5f,
          slope=.54f,tilt=.43f,slot=24.8f,step=3.9f,seven=7,ten=10,gain=4.5f,
          low=4.9f,sprayStart=11,split=25,ceiling=8.625f,sprayMid=16,feed=15.1f,pool=5.5f,eight=8,
          north=21,rise=.33f,sun=24.9f,east=25.125f,radius=5.002f,fifth=.2f;
  };
  static ATLAS_INLINE const Lamps* gardenLamps(){
    static Lamps lamps;
    const Lamps* c=&lamps;
#if defined(ARDUINO)
    asm("" : "+r"(c)); // Keep GCC from folding RAM loads back into literals.
#endif
    return c;
  }
  struct GardenRow {Vec ray;float inv;};
  template<bool cones>
  ATLAS_INLINE unsigned gardenRay(const Vec& dir,float off,int q)const{
    if(unsigned(q-1)>=65534)return 32u<<16;
    const float t=q<4096?distances.values[q]:Scale/q;
    const float x=eye.x+t*(dir.x+ch*off),y=eye.y+t*dir.y,z=eye.z+t*(dir.z-sh*off);
    const Lamps* c=gardenLamps();
    if(y<c->floor)return autoLight(x,y,z,t);
    // Beside the freight hatch all four envelopes are empty. From
    // y>=4.6 and z<=5, along<=5.084 and the lamp loses at least 22.
    // q>1250 means t<8, so even the fog term vanishes.
    if(cones&&z<=c->deck&&q>1250)return 13u<<16;
    const float h=y-c->deck,along=z-c->angle*h;
    if(along>c->gate)return autoLight(x,y,z,t);
    const float across=x+c->slope*h+c->tilt*along-c->slot;
    const float band=std::min(std::abs(across)*c->seven,std::abs(across+c->step)*c->ten);
    const int amber=std::max(0,31-int(band+c->gain*std::abs(along-c->west)));
    const int fog=cap(int(t)-7,0,20);
    int light=13+cap(int(along)-5,0,6)+(amber>>1)-(fog>>1),blue=fog;
    // A positive lamp needs 3|x-6.5|+4|z-10.5|<22, hence x+z<24.34.
    // Positive spray needs |x-15.1|+|z-16|<5, hence x+z>26.1.
    // Split the cones in that dead gap. A lamp at x>=14, or spray at
    // z<=11 or y>=8.625 already clamps to zero in the original formula.
    const bool lampSide=cones?x+z<c->split:x<c->west;
    if(lampSide){
      const int lamp=22-int(c->three*std::abs(x-c->bulb)+c->four*std::abs(z-c->drain));
      light+=std::max(0,lamp);blue+=std::max(0,lamp)>>1;
    }
    if(cones?(!lampSide&&y<c->ceiling&&y>c->low):(z>c->sprayStart&&y>c->low)){
      const int spray=25-int(c->deck*std::abs(x-c->feed)+c->eight*std::abs(y-c->pool)+c->deck*std::abs(z-c->sprayMid));
      blue+=std::max(0,spray);
    }
    const auto& shades=tintTable();
    const auto packed=shades.value[amber>>2][(blue+2)>>2];
    // Limit the high word, preserving the identical tint in both operands.
    if constexpr(cones)return std::min(packed,(unsigned(std::max(8,light))<<16)|(packed&65535));
    return (unsigned(cap(light,8,packed>>16))<<16)|(packed&65535);
  }
  // ESP32 GCC discards IRAM sections on template instantiations.
  // These entry points keep the hot loops and both variants resident.
#if defined(ARDUINO)
  __attribute__((noinline))
#endif
  unsigned ATLAS_HOT gardenSample(const Vec& dir,float off,int q)const{
    return gardenRay<false>(dir,off,q);
  }
#if defined(ARDUINO)
  __attribute__((noinline))
#endif
  unsigned ATLAS_HOT gardenCone(const GardenRow& row,int quarter,int q)const{
    return gardenRay<true>(row.ray,(quarter*.25f)*row.inv,q);
  }
  // Native has one lattice for both producers. The first 160 entries
  // serve the even anchors. The second half serves displaced edges.
  // Publish both halves before starting the helper, so neither core
  // changes this table while another is reading it.
  struct LampColumn {float dx,dz;};
  struct LampTable {LampColumn columns[Span];float sine,cosine;bool edges;};
  static_assert(sizeof(LampTable)<=2576);
  const LampColumn* lampColumns=nullptr;
  void prepareLampColumns(){
    if(!nativeGarden||!a.nativeLight||!a.runTuned||!a.lightTuned||!a.blockTuned||
       !(a.tuning&2)||!(a.perfMask&2)||a.fx!=1||(a.fxMask&3)!=3)return;
    static LampTable state{};
    if(state.sine!=sh||state.cosine!=ch||(a.fastLamp&&!state.edges)){
      const float inv=1.f/f;
      for(int i=0;i<Span;i+=a.fastLamp?1:2){
        const float off=(i+.5f-cx)*inv;
        state.columns[(i>>1)+(i&1)*(Span/2)]={ch*off,sh*off};
      }
      state.sine=sh;state.cosine=ch;state.edges=a.fastLamp;
    }
    lampColumns=state.columns;
    if(partner)partner->lampColumns=lampColumns;
  }
  // Past the second daylight gate (y >= 4.6 and along > 26), the
  // lamp and spray have already faded. Only the northern slot remains.
  static ATLAS_INLINE unsigned farLamp(float x,float h,float along,int fog){
    const int amber=std::max(0,27-int(5*std::abs(x+.48f*h-16)+4.5f*std::abs(along-32)));
    // At most 19 + (27 >> 1), with the same tint cap as autoLight.
    const int gain=19+(amber>>1)-(fog>>1);
    const auto packed=tintTable().value[amber>>2][(fog+2)>>2];
    return std::min(packed,(unsigned(gain)<<16)|(packed&65535));
  }
  // Above the deck, positive lamp and spray require x+z < 24.34
  // and > 26.1 respectively. Split in the dead zone so every east
  // sample also passes the sunlight gate (25.125 - .33*.4 > 24.9).
  // For a shared-depth run, height and spray reach are row constants.
  static ATLAS_INLINE unsigned deckLight(const Lamps* c,float x,float z,float h,float along,
                                         int fog,float loss,float reach){
    if(along>c->gate)return farLamp(x,h,along,fog);
    int gain=8+cap(int(along),5,11)-(fog>>1),blue=fog,amber=0;
    if(along<c->north){
      const float side=x+z;
      bool sunlight=true;
      if(side<c->east){
        const int lamp=std::max(0,22-int(c->three*std::abs(x-c->bulb)+c->four*std::abs(z-c->drain)));
        gain+=lamp;blue+=lamp>>1;
        sunlight=side+c->rise*h>=c->sun;
      }else{
        const float dx=x-c->feed,dz=z-c->sprayMid;
        // |dx-dz| <= |dx|+|dz|. Reject only outside the diagonal
        // envelope, then use the original binary32 falloff in order.
        if(std::abs(dx-dz)<reach){
          const int spray=25-int(c->deck*std::abs(dx)+loss+c->deck*std::abs(dz));
          blue+=std::max(0,spray);
        }
      }
      if(sunlight){
        const float across=x+c->slope*h+c->tilt*along-c->slot;
        const float band=std::min(std::abs(across)*c->seven,std::abs(across+c->step)*c->ten);
        amber=std::max(0,31-int(band+c->gain*std::abs(along-c->west)));
        gain+=amber>>1;
      }
    }
    const auto packed=tintTable().value[amber>>2][(blue+2)>>2];
    return std::min(packed,(unsigned(std::max(8,gain))<<16)|(packed&65535));
  }
  static ATLAS_INLINE float sprayReach(const Lamps* c,float y,float loss){
    // A positive spray has loss < 25 and each horizontal delta < 5.
    // .002 exceeds the binary32 bound at either end by over 100x.
    return y>c->low?c->radius-loss*c->fifth:0.f;
  }
  ATLAS_INLINE unsigned lampAt(float x,float y,float z,float t,int q)const{
    const Lamps* c=gardenLamps();
    if(y<c->floor)return autoLight(x,y,z,t);
    if(z<=c->deck&&q>1250)return 13u<<16;
    const float h=y-c->deck,along=z-c->angle*h;
    const int fog=cap(int(t)-7,0,20);
    int gain=13+cap(int(along)-5,0,6)-(fog>>1);
    int blue=fog,amber=0;
    const float side=x+z;
    if(along>=c->north){
      // Above 21 the lamp, spray and southern slots have all faded.
      // The spray reaches furthest at h=.5, along<21-.21*.5.
      if(along>c->gate)return autoLight(x,y,z,t);
    }else{
      if(side<c->split){
        const int lamp=std::max(0,22-int(c->three*std::abs(x-c->bulb)+c->four*std::abs(z-c->drain)));
        gain+=lamp;
        blue+=lamp>>1;
      }else if(y<c->ceiling&&y>c->low){
        const int spray=25-int(c->deck*std::abs(x-c->feed)+c->eight*std::abs(y-c->pool)+c->deck*std::abs(z-c->sprayMid));
        blue+=std::max(0,spray);
      }
      // Positive southern sunlight requires along > 7. For either
      // slot, x+.54h+.43*along > 17.8+.45*abs(along-14).
      // Thus x+z+.33h > 24.1+.12*along > 24.94. Leave a margin
      // for binary32 roundoff before excluding the west work bay.
      if(side+c->rise*h>=c->sun){
        const float across=x+c->slope*h+c->tilt*along-c->slot;
        const float band=std::min(std::abs(across)*c->seven,std::abs(across+c->step)*c->ten);
        amber=std::max(0,31-int(band+c->gain*std::abs(along-c->west)));
        gain+=amber>>1;
      }
    }
    const auto& shades=tintTable();
    const auto packed=shades.value[amber>>2][(blue+2)>>2];
    return std::min(packed,(unsigned(std::max(8,gain))<<16)|(packed&65535));
  }
  // Leave very close surfaces on the general path. All of the other
  // depths have an exact binary32 inverse in the existing lookup table.
#if defined(ARDUINO)
  __attribute__((noinline))
#endif
  unsigned ATLAS_HOT tunedCone(const GardenRow& row,int quarter,int q)const{
    if(unsigned(q-1)>=4095)return gardenCone(row,quarter,q);
#if defined(__XTENSA__)
    float u;
    asm("float.s %0, %1, 2" : "=f"(u) : "a"(quarter));
#else
    const float u=quarter*.25f;
#endif
    const float off=u*row.inv,t=distances.values[q];
    const float x=eye.x+t*(row.ray.x+ch*off);
    const float y=eye.y+t*row.ray.y;
    const float z=eye.z+t*(row.ray.z-sh*off);
    return lampAt(x,y,z,t,q);
  }
#if defined(ARDUINO)
  __attribute__((noinline))
#endif
  unsigned ATLAS_HOT nativeCone(const GardenRow& row,int column,int q)const{
    if(unsigned(q-1)>=4095){
      const int x=column>=Span/2?2*column-Span+1:2*column;
      return gardenCone(row,2-2*Span+4*x,q);
    }
    const float t=distances.values[q];
    const auto off=lampColumns[column];
    const float x=eye.x+t*(row.ray.x+off.dx),y=eye.y+t*row.ray.y,z=eye.z+t*(row.ray.z-off.dz);
    if(!a.fastLamp)return lampAt(x,y,z,t,q);
    const auto* c=gardenLamps();
    if(y<c->floor)return autoLight(x,y,z,t);
    if(z<=c->deck&&q>1250)return 13u<<16;
    const float h=y-c->deck,along=z-c->angle*h,loss=c->eight*std::abs(y-c->pool);
    return deckLight(c,x,z,h,along,cap(int(t)-7,0,20),loss,sprayReach(c,y,loss));
  }
  template<bool cones>
  ATLAS_INLINE void gardenRowsLit(){
    const int pitch=width;
    const float inv=1/f;
    auto ray=[&](int y){
      const float up=(cy-y-.5f)*inv,forward=cp-up*sp;
      return GardenRow{{sh*forward,sp+up*cp,ch*forward},inv};
    };
    for(int y=firstNew;y<end;y+=2){
      if(!(y&7))service();
      const GardenRow row=ray(y),next=ray(y+1);
      const float shift=sampleX(y),top=.5f-cx+shift,bottom=.5f-cx-shift;
      // All samples lie on a quarter-pixel grid. Carry the exact integer
      // phase into the callee so the block loop needs no FP temporaries.
      const int upper=int(top*4),lower=int(bottom*4);
      const int base=(y-first)*pitch;
      const auto* depth=m.depth+base;
      auto* color=m.color+base;
      for(int x=0;x<pitch;x+=2){
        const int q=depth[x];
        // q/48 rounded down. 43691*48=2^21+16, so the maximum
        // upward error for a 16-bit q is below one 48th.
        const unsigned tolerance=(q*43691u)>>21;
        const auto ink=cones?(a.lightTuned?tunedCone(row,x*4+upper,q):gardenCone(row,x*4+upper,q)):gardenSample(row.ray,(x+top)*inv,q);
        color[x]=litGardenPixel(color[x],ink);
        auto use=[&](int k,int col,float phase,int offset,const GardenRow& dir){
          const int z=depth[k];
          const bool same=cones?unsigned(std::abs(z-q))<=tolerance:std::abs(z-q)*48<=q;
          const unsigned s=same?ink:(cones?(a.lightTuned?tunedCone(dir,col*4+offset,z):gardenCone(dir,col*4+offset,z)):
                                            gardenSample(dir.ray,(col+phase)*inv,z));
          color[k]=litGardenPixel(color[k],s);
        };
        use(x+1,x+1,top,upper,row);
        use(x+pitch,x,bottom,lower,next);
        use(x+pitch+1,x+1,bottom,lower,next);
      }
    }
  }
#if defined(ARDUINO)
  __attribute__((noinline))
#endif
  void ATLAS_HOT gardenBlocks(){gardenRowsLit<false>();}
#if defined(ARDUINO)
  __attribute__((noinline))
#endif
  void ATLAS_HOT gardenCones(){gardenRowsLit<true>();}
  // Consecutive anchors at equal q have exactly the same t and y.
  // Cache only the terms that depend on those. A run still evaluates
  // each ray and keeps all daylight, spray and depth discontinuities.
  template<bool columns>
  ATLAS_INLINE int lampRun(uint16_t* dst,const uint16_t* depth,int remaining,
                           const GardenRow& row,int quarter,const LampColumn* offset)const{
    const Lamps* c=gardenLamps();
    const int q=depth[0];
    const float t=distances.values[q],y=eye.y+t*row.ray.y;
    const float h=y-c->deck,dz=c->angle*h,bias=c->slope*h;
    const float rise=c->rise*h,loss=c->eight*std::abs(y-c->pool);
    const bool cloud=y<c->ceiling&&y>c->low;
    const int fog=cap(int(t)-7,0,20),flat=13-(fog>>1);
    int i=0;
#if defined(__GNUC__)
    dst=static_cast<uint16_t*>(__builtin_assume_aligned(dst,4));
#endif
    do{
      float x,z;
      if constexpr(columns){
        const auto p=*offset++;
        x=eye.x+t*(row.ray.x+p.dx);z=eye.z+t*(row.ray.z-p.dz);
      }else{
#if defined(__XTENSA__)
        float u;
        asm("float.s %0, %1, 2" : "=f"(u) : "a"(quarter));
#else
        const float u=quarter*.25f;
#endif
        const float off=u*row.inv;
        x=eye.x+t*(row.ray.x+ch*off);z=eye.z+t*(row.ray.z-sh*off);
      }
      const float along=z-dz;
      unsigned ink;
      if(y<c->floor||along>c->gate)ink=autoLight(x,y,z,t);
      else{
        int gain=flat+cap(int(along)-5,0,6),blue=fog,amber=0;
        if(along<c->north){
          const float side=x+z;
          if(side<c->split){
            const int lamp=std::max(0,22-int(c->three*std::abs(x-c->bulb)+c->four*std::abs(z-c->drain)));
            gain+=lamp;blue+=lamp>>1;
          }else if(cloud){
            const int spray=25-int(c->deck*std::abs(x-c->feed)+loss+c->deck*std::abs(z-c->sprayMid));
            blue+=std::max(0,spray);
          }
          if(side+rise>=c->sun){
            const float across=x+bias+c->tilt*along-c->slot;
            const float band=std::min(std::abs(across)*c->seven,std::abs(across+c->step)*c->ten);
            amber=std::max(0,31-int(band+c->gain*std::abs(along-c->west)));
            gain+=amber>>1;
          }
        }
        const auto& shades=tintTable();
        const auto packed=shades.value[amber>>2][(blue+2)>>2];
        ink=std::min(packed,(unsigned(std::max(8,gain))<<16)|(packed&65535));
      }
      std::memcpy(dst+i,&ink,4);
      i+=2;quarter+=8;
    }while(i<remaining&&depth[i]==q);
    return i;
  }
#if defined(ARDUINO)
  __attribute__((noinline))
#endif
  int ATLAS_HOT lightRun(uint16_t* dst,const uint16_t* depth,int remaining,
                         const GardenRow& row,int quarter)const{
    return lampRun<false>(dst,depth,remaining,row,quarter,nullptr);
  }
#if defined(ARDUINO)
  __attribute__((noinline))
#endif
  int ATLAS_HOT nativeRun(uint16_t* dst,const uint16_t* depth,int remaining,
                         const GardenRow& row,int column)const{
    const LampColumn* off=lampColumns+(unsigned(column)>>1);
    return lampRun<true>(dst,depth,remaining,row,0,off);
  }
  // One Native scanline. Share the height, fog and spray reach between
  // anchors at equal depth, even for runs of two. Avoid the extra
  // projection call for each break in the depth stream.
#if defined(ARDUINO)
  __attribute__((noinline))
#endif
  void ATLAS_HOT anchorStream(uint16_t* ink,const uint16_t* depth,
                              const GardenRow& row)const{
    const auto* c=gardenLamps();
    const auto* columns=lampColumns;
#if defined(__GNUC__)
    ink=static_cast<uint16_t*>(__builtin_assume_aligned(ink,4));
#endif
    unsigned last=65536;
    float t=0,y=0,h=0,dz=0,loss=0,reach=0;
    int fog=0;
    // A single induction variable for isolated samples and runs. No
    // lookahead, pointer rebuilds or separate loop exit on a depth edge.
    for(unsigned i=0;i<Span/2;i++){
      const unsigned q=depth[2*i];
      if(q!=last){
        if(q-1>=4095){
          const unsigned v=q?nativeCone(row,i,q):(32u<<16);
          std::memcpy(ink+2*i,&v,4);
          continue;
        }
        last=q;
        t=distances.values[q];y=eye.y+t*row.ray.y;
        h=y-c->deck;dz=c->angle*h;loss=c->eight*std::abs(y-c->pool);
        reach=sprayReach(c,y,loss);
        fog=cap(int(t)-7,0,20);
      }
      const auto p=columns[i];
      const float x=eye.x+t*(row.ray.x+p.dx),z=eye.z+t*(row.ray.z-p.dz);
      const unsigned v=y<c->floor?autoLight(x,y,z,t):deckLight(c,x,z,h,z-dz,fog,loss,reach);
      std::memcpy(ink+2*i,&v,4);
    }
  }
  // Light two RGB565 pixels with a shared 2x2 anchor in two multiplies.
  // Red and blue of pixel 0 share a word with green of pixel 1. The
  // complementary lanes shift down first, keeping five free bits above
  // every channel. Gain <=32 and Tints' headroom forbid cross-pixel carry.
  static ATLAS_INLINE void lightPair(uint16_t* dst,unsigned gain,unsigned tint){
    static_assert(alignof(Memory)>=4 && offsetof(Memory,color)%4==0);
    constexpr unsigned lanes=0x07e0f81fu;
    uint32_t v;
#if defined(__GNUC__)
    dst=static_cast<uint16_t*>(__builtin_assume_aligned(dst,4));
#endif
    std::memcpy(&v,dst,4);
    unsigned lo=(((v&lanes)*gain)>>5)&lanes;
    unsigned hi=(((v&~lanes)>>5)*gain)&~lanes;
    v=(lo|hi)+tint;
    std::memcpy(dst,&v,4);
  }
#if defined(ARDUINO)
  __attribute__((noinline))
#endif
  void ATLAS_HOT gardenPacked(){
    // The width and x are both even. Both RGB565 rows start at aligned
    // pairs, including the final short strip.
    static_assert(alignof(Memory)>=4 && offsetof(Memory,color)%4==0);
    const int pitch=width;
    const float inv=1/f;
    auto ray=[&](int y){
      const float up=(cy-y-.5f)*inv,forward=cp-up*sp;
      return GardenRow{{sh*forward,sp+up*cp,ch*forward},inv};
    };
    auto sample=[&](const GardenRow& row,int quarter,int q){
      return a.lightTuned?tunedCone(row,quarter,q):gardenCone(row,quarter,q);
    };
    for(int y=firstNew;y<end;y+=2){
      if(!(y&7))service();
      const GardenRow row=ray(y),next=ray(y+1);
      const float shift=sampleX(y);
      const int base=(y-first)*pitch;
      const auto* depth=m.depth+base;
      auto* src=m.color+base;
      int upper=int((.5f-cx+shift)*4);
      const int delta=int(-8*shift);
      // Hull classification and tail merging already released m.out.
      // Use disjoint aligned rows for the two producers. Neither core
      // submits to the panel until both shading passes are finished.
      static_assert(offsetof(Memory,out)%4==0);
      uint16_t* anchors=m.out+(helper?Span:0);
#if defined(__GNUC__)
      anchors=static_cast<uint16_t*>(__builtin_assume_aligned(anchors,4));
#endif
      const bool runs=a.lightTuned&&a.runTuned&&div==1;
      int ready=0;
      for(int x=0;x<pitch;x+=2,upper+=8){
        const unsigned q=depth[x];
        if(runs&&x>=ready&&x+4<pitch&&depth[x+2]==q&&depth[x+4]==q&&q-1u<4095)
          ready=x+lightRun(anchors+x,depth+x,pitch-x,row,upper);
        unsigned ink;
        if(x<ready)std::memcpy(&ink,anchors+x,4);
        else ink=sample(row,upper,q);
        const unsigned tolerance=(q*43691u)>>21;
        const unsigned low=q-tolerance,range=tolerance*2;
        auto* dst=src+x;
        // One unsigned range test implements both sides of |z-q|<=q/48.
        // Test discontinuities separately, keeping the anchor's exact ray.
        const unsigned ga=ink>>16,tint=uint16_t(ink)*0x10001u;
        const int a1=depth[x+1];
        if(a1-low<=range)lightPair(dst,ga,tint);
        else{
          dst[0]=litGardenPixel(dst[0],ink);
          dst[1]=litGardenPixel(dst[1],sample(row,upper+4,a1));
        }
        const int b0=depth[x+pitch],b1=depth[x+pitch+1];
        dst+=pitch;
        if(std::max(b0-low,b1-low)<=range)lightPair(dst,ga,tint);
        else{
          const int lower=upper+delta;
          dst[0]=litGardenPixel(dst[0],b0-low<=range?ink:sample(next,lower,b0));
          dst[1]=litGardenPixel(dst[1],b1-low<=range?ink:sample(next,lower+4,b1));
        }
      }
    }
  }

  // Native has no stagger, so all columns occupy the same half-pixel
  // lattice. Evaluate the anchors before touching their neighbours.
  // The fast pass has no ray calls or floating-point live values.
#if defined(ARDUINO)
  __attribute__((noinline))
#endif
  void ATLAS_HOT nativeAnchors(uint16_t* ink,const uint16_t* depth,
                               const GardenRow& row)const{
#if defined(__GNUC__)
    ink=static_cast<uint16_t*>(__builtin_assume_aligned(ink,4));
#endif
    constexpr int pitch=Span;
    // At the freight hatch, y>=4.6 and z<=5 exclude all four lights.
    // Multiplying by positive q lets the two boundaries be tested
    // without reconstructing the hit point. q>1250 also excludes fog.
    // Leave a .001 unit margin on both tests. For t<8 the rounding
    // error in either world coordinate is below .0001 in this sector.
    if(ch<-.5f&&eye.z<14.f){
      const float floor=eye.y-4.601f,deck=eye.z-4.999f;
      const float rise=-Scale*row.ray.y;
      for(int x=0;x<pitch;x+=2){
        const int q=depth[x];
        const float direction=row.ray.z-lampColumns[x/2].dz;
        unsigned v=13u<<16;
        if(unsigned(q-1251)>=65535-1251||q*floor<rise||q*deck>-Scale*direction)
          v=nativeCone(row,x/2,q);
        std::memcpy(ink+x,&v,4);
      }
      return;
    }
    if(a.fastLamp)return anchorStream(ink,depth,row);
    for(int x=0;x<pitch;){
      const unsigned q=depth[x];
      if(q-1<4095&&x+4<pitch&&depth[x+2]==q&&depth[x+4]==q){
        x+=nativeRun(ink+x,depth+x,pitch-x,row,x);
      }else{
        const unsigned v=q?nativeCone(row,x/2,q):(32u<<16);
        auto* dst=ink+x;
#if defined(__GNUC__)
        dst=static_cast<uint16_t*>(__builtin_assume_aligned(dst,4));
#endif
        std::memcpy(dst,&v,4);
        x+=2;
      }
    }
  }
  // A single range check settles about four Native blocks in five.
  // Defer the rest to preserve each individual depth-edge decision.
#if defined(ARDUINO)
  __attribute__((noinline))
#endif
  static int ATLAS_HOT nativeFill(uint16_t* color,const uint16_t* depth,
                                  const uint16_t* ink,uint16_t* edges){
    return fillBlocks<false>(color,depth,ink,edges);
  }
  // Shade the continuous pixels now. Queue only individual rays crossing
  // a depth discontinuity. With fastLamp, factors start at scratch+Span
  // and the queue at scratch. At most 3n entries after n blocks, while
  // the next unread factor starts at Span+2n. These cannot overlap.
  template<bool queue>
  static ATLAS_INLINE int fillBlocks(uint16_t* color,const uint16_t* depth,
                                     const uint16_t* ink,uint16_t* edges){
    constexpr int pitch=Span;
#if defined(__GNUC__)
    ink=static_cast<const uint16_t*>(__builtin_assume_aligned(ink,4));
#endif
    auto* edge=edges;
    for(unsigned x=0;x<pitch;x+=2){
      const unsigned q=depth[x],tolerance=(q*43691u)>>21;
      const unsigned low=q-tolerance;
      const unsigned top=depth[x+1]-low;
      const unsigned left=depth[x+pitch]-low,right=depth[x+pitch+1]-low;
      const unsigned range=tolerance*2;
      unsigned v;
      std::memcpy(&v,ink+x,4);
      const unsigned gain=v>>16,tint=uint16_t(v)*0x10001u;
      if(std::max(top,std::max(left,right))>range){
        if constexpr(queue){
          if(top>range){
            color[x]=litGardenPixel(color[x],v);
            *edge++=x+1;
          }else lightPair(color+x,gain,tint);
          if(std::max(left,right)>range){
            if(left>range)*edge++=x+pitch;
            else color[x+pitch]=litGardenPixel(color[x+pitch],v);
            if(right>range)*edge++=x+pitch+1;
            else color[x+pitch+1]=litGardenPixel(color[x+pitch+1],v);
          }else lightPair(color+x+pitch,gain,tint);
        }else *edge++=uint16_t(x);
        continue;
      }
      lightPair(color+x,gain,tint);
      lightPair(color+x+pitch,gain,tint);
    }
    return int(edge-edges);
  }
#if defined(ARDUINO)
  __attribute__((noinline))
#endif
  static int ATLAS_HOT nativeChanges(uint16_t* color,const uint16_t* depth,
                              const uint16_t* ink,uint16_t* edges){
    return fillBlocks<true>(color,depth,ink,edges);
  }
#if defined(ARDUINO)
  __attribute__((noinline))
#endif
  void ATLAS_HOT finishEdges(uint16_t* color,const uint16_t* depth,const uint16_t* edges,
                             int count,const GardenRow* rays)const{
    const auto* c=gardenLamps();
    for(int i=0;i<count;i++){
      const int k=edges[i],r=k>=Span,x=r?k-Span:k;
      const int col=(x>>1)+(x&1)*(Span/2);
      const int q=depth[k];
      if(!q||q==65535)continue;
      if(q>=4096){
        color[k]=litGardenPixel(color[k],nativeCone(rays[r],col,q));
        continue;
      }
      const auto d=rays[r].ray;
      const auto p=lampColumns[col];
      const float t=distances.values[q];
      const float X=eye.x+t*(d.x+p.dx),Y=eye.y+t*d.y,Z=eye.z+t*(d.z-p.dz);
      const float h=Y-c->deck,loss=c->eight*std::abs(Y-c->pool);
      const auto v=Y<c->floor?autoLight(X,Y,Z,t):
        deckLight(c,X,Z,h,Z-c->angle*h,cap(int(t)-7,0,20),loss,sprayReach(c,Y,loss));
      color[k]=litGardenPixel(color[k],v);
    }
  }
#if defined(ARDUINO)
  __attribute__((noinline))
#endif
  void ATLAS_HOT nativeLamps(){
    // Use the low half of m.out after classification, before staging.
    // Two rows per producer keep the factors and edge indices
    // disjoint from the stroke lists in the upper half of this buffer.
    static_assert(offsetof(Memory,out)%4==0&&sizeof(Memory::out)>=8*Span*sizeof(uint16_t));
    auto* scratch=m.out+(helper?2*Span:0);
    auto* ink=scratch+(a.fastLamp?Span:0);
    auto* edges=scratch+(a.fastLamp?0:Span);
    const float inv=1.f/f;
    constexpr int pitch=Span;
    auto ray=[&](int y){
      const float up=(cy-y-.5f)*inv,forward=cp-up*sp;
      return GardenRow{{sh*forward,sp+up*cp,ch*forward},inv};
    };
    for(int y=firstNew;y<end;y+=2){
      if(!(y&7))service();
      const GardenRow rays[]={ray(y),ray(y+1)};
      const auto& row=rays[0];
      const auto& next=rays[1];
      const auto* depth=m.depth+(y-first)*pitch;
      auto* color=m.color+(y-first)*pitch;
      nativeAnchors(ink,depth,row);
      if(a.fastLamp){
        const int n=nativeChanges(color,depth,ink,edges);
        if(n)finishEdges(color,depth,edges,n,rays);
        continue;
      }
      const int n=nativeFill(color,depth,ink,edges);
      for(int j=0;j<n;j++){
        const int x=edges[j],q=depth[x];
        unsigned v;
        std::memcpy(&v,ink+x,4);
        color[x]=litGardenPixel(color[x],v);
        auto edge=[&](int k,int col,const GardenRow& dir){
          const int z=depth[k];
          const unsigned factor=std::abs(z-q)*48<=q?v:tunedCone(dir,2-2*Span+4*col,z);
          color[k]=litGardenPixel(color[k],factor);
        };
        edge(x+1,x+1,row);
        edge(x+pitch,x,next);
        edge(x+pitch+1,x+1,next);
      }
    }
  }

  void lightGardenPairs(){
    if((a.perfMask&2)&&a.faceMode>=14&&!((width|firstNew|end)&1)){
      if(nativeGarden&&a.nativeLight&&a.lightTuned&&a.runTuned&&(a.tuning&2)&&a.blockTuned)nativeLamps();
      else if((a.tuning&2)&&a.blockTuned)gardenPacked();
      else if(a.tuning&2)gardenCones();
      else gardenBlocks();
      return;
    }
    if(a.faceMode>=8)lightGardenAuto();
    else lightPairs<false>();
  }
  // Same 2x2 anchors and discontinuity test as Auto. The common case is
  // a complete patch on one surface. Keep its four pixels in one pass,
  // and pay for another projection only where depth actually changes.
  template<bool tuned>
#if defined(ARDUINO)
  __attribute__((always_inline))
#endif
  inline void lightPairs(){
    const float inv=1/f;
    auto ray=[&](int y){
      const float up=(cy-y-.5f)*inv,forward=cp-up*sp;
      return Vec{sh*forward,sp+up*cp,ch*forward};
    };
    auto sample=[&](float x,const Vec& dir,int q,bool anchor=false)->unsigned{
      if(!q||q==65535)return 0;
      const float t=q<4096?distances.values[q]:Scale/q;
      const float off=(x+.5f-cx)*inv;
      const float X=eye.x+t*(dir.x+ch*off),Y=eye.y+t*dir.y,Z=eye.z+t*(dir.z-sh*off);
      // Inline the regular 2x2 anchor only. Depth discontinuities use
      // the shared out-of-line evaluator to bound IRAM consumption.
      if(tuned&&anchor&&a.faceMode>=14)return gardenFactors<true,true>(X,Y,Z,t,3);
      return tuned?autoLight(X,Y,Z,t):gardenLight(X,Y,Z,t,3);
    };
    for(int y=firstNew;y<end;y+=2){
      if(!(y&7))service();
      const Vec row=ray(y),next=ray(y+1);
      const float shift=sampleX(y);
      const int limit=y+1<end?width&~1:0;
      int x=0,j=(y-first)*width;
      for(;x<limit;x+=2,j+=2){
        const int q=m.depth[j];
        const unsigned ink=sample(x+shift,row,q,true);
        if(ink)m.color[j]=litGardenPixel(m.color[j],ink);
        auto use=[&](int k,int at,const Vec& dir){
          const int z=m.depth[k];
          // Equivalent to abs(z-q) <= floor(q/48) without a division.
          const unsigned s=std::abs(z-q)*48<=q?ink:sample(at+(k<j+width?shift:-shift),dir,z);
          if(s)m.color[k]=litGardenPixel(m.color[k],s);
        };
        use(j+1,x+1,row);
        use(j+width,x,next);
        use(j+width+1,x+1,next);
      }
      // Third may end in a single column or row, including portrait.
      for(;x<width;x+=2,j+=2){
        const int q=m.depth[j];
        const unsigned ink=sample(x+shift,row,q);
        if(ink)m.color[j]=litGardenPixel(m.color[j],ink);
        if(x+1<width||y+1<end){
          const bool across=x+1<width;
          const int k=j+(across?1:width),z=m.depth[k];
          const unsigned s=std::abs(z-q)*48<=q?ink:sample(x+across+(across?shift:-shift),across?row:next,z);
          if(s)m.color[k]=litGardenPixel(m.color[k],s);
        }
      }
    }
  }
#endif
  template<int wing,bool garden=false> void lightDeck(){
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
    // Camera pitch is constant across a row. Keep the exact ray formula
    // at every sample, including neighbours at depth discontinuities.
    auto beam=[&](int y){
      const float up=(cy-y-.5f)*inv,forward=cp-up*sp;
      return Vec{sh*forward,sp+up*cp,ch*forward};
    };
    auto ramp=[&](float x,const Vec& ray,int q)->unsigned{
        if(q<(garden?1:245)||q==65535)return 0;
#if defined(ATLAS_HANDHELD)
        const float t=q<4096?distances.values[q]:Scale/q;
#else
        const float t=Scale/q;
#endif
        const float off=(x+.5f-cx)*inv;
        const float X=eye.x+t*(ray.x+ch*off),u=X-16;
        if constexpr(garden)return gardenLight(X,eye.y+t*ray.y,eye.z+t*(ray.z-sh*off),t,mode);
        // The lamp term is at most 24 - 3*k*k. Three units away its
        // contribution is zero, even directly under the housing.
        const bool wall=(mode&1)&&std::abs(u)>8.5f&&std::abs(u)<14.5f;
        if(!wall && ((wing==1 && (!(mode&2)||std::abs(u+.5f)>=4)) ||
                     (wing==2 && (!(mode&4)||std::abs(u)>=7.2f))))return 0;
        const float Y=eye.y+t*ray.y,Z=eye.z+t*(ray.z-sh*off);
        int r=0,g=0,b=0;
        if(wall&&Y<16){
          // Warm practicals on the underside of recurring service bays.
          const float k=std::abs(u)-11.5f,v=Z-8*int(Z/8)-4;
          const int lamp=int(24-3*k*k-3*v*v-2*std::abs(Y-4*int(Y/4)-2));
          if(lamp>0){r=lamp*2;g=lamp;b=wing==3&&Y>4?lamp*2:lamp/3;}
        }
        if(wing==1&&(mode&2)&&std::abs(u+.5f)<4&&Z>10&&Z<32&&Y>4.97f){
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
        if(wing==2&&(mode&4)&&Z>33.7f&&Z<40.2f&&std::abs(u)<7.2f&&Y>5.95f&&Y<13.2f){
          int light=cap(int(78-8*std::abs(u)-8*std::abs(Y-8)),0,72);
          r+=light/2;g+=running?light:light/2;
        }
        if(wing==3&&(mode&8)){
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
    auto apply=[&](int j,unsigned shade){
      if constexpr(garden){
        m.color[j]=litGardenPixel(m.color[j],shade);
      }else m.color[j]=add(m.color[j],uint16_t(shade));
    };
    const int step=rich?1:2;
    // Select the local rig once. An isolated mask with no lights on this
    // deck must not spend time reconstructing world positions.
    if(!(mode&(1|(1<<wing))))return;
    int start=first;
#if defined(ATLAS_HANDHELD)
    if(fast)start=firstNew;
#endif
    for(int y=start;y<end;y+=step){
#if defined(ATLAS_HANDHELD)
      if((y&7)==0)service();
#endif
      int base=(y-first)*width;
      const auto row=beam(y),next=beam(y+1);
      const float shift=sampleX(y);
      for(int x=0;x<width;x+=step){
        int j=base+x,q=m.depth[j];
        const auto ink=ramp(x+shift,row,q);
        if(ink)apply(j,ink);
        if(step==1)continue;
        const int tolerance=q/48;
        auto neighbour=[&](int k,int X,const Vec& ray){
          const int z=m.depth[k];
          auto shade=std::abs(z-q)<=tolerance?ink:ramp(X+(k<j+width?shift:-shift),ray,z);
          if(shade)apply(k,shade);
        };
        if(x+1<width)neighbour(j+1,x+1,row);
        if(y+1<end){
          neighbour(j+width,x,next);
          if(x+1<width)neighbour(j+width+1,x+1,next);
        }
      }
    }
  }
