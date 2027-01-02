#if defined(ATLAS_HANDHELD)
  // RGB565 in two complementary groups of three channels. Multiply before
  // adding tint, exactly as in litGardenPixel. The maxima (white through
  // each of the twelve ramps) stay below 65536, so tint cannot carry
  // out of the first pixel. Zero depth is always the sky.
  static ATLAS_INLINE void fieldPairs(const uint16_t* z,uint16_t* dst,int n,
                                      uint16_t sky,const unsigned* ramp,bool unity){
    constexpr uint32_t lanes=0x07e0f81fu;
    for(int x=0;x<n;x+=2){
      const unsigned a=z[x],b=z[x+1];
      if(unity&&a>=1250&&b>=1250)continue;
      auto key=[](unsigned q){return q>=718?(q>=1250?0:1):(q>=403?2:3);};
      const int i=key(a),j=key(b);
      if(!a||!b||i!=j){
        dst[x]=a?litGardenPixel(dst[x],ramp[i]):sky;
        dst[x+1]=b?litGardenPixel(dst[x+1],ramp[j]):sky;
        continue;
      }
      const unsigned f=ramp[i],mul=f>>16,tint=f&65535;
      uint32_t c;
      void* pair=dst+x;
#if defined(__GNUC__)
      pair=__builtin_assume_aligned(pair,4);
#endif
      std::memcpy(&c,pair,sizeof(c));
      const uint32_t lo=(((c&lanes)*mul)>>5)&lanes;
      const uint32_t hi=((((c&~lanes)>>5)*mul)&~lanes);
      c=(lo|hi)+tint+(tint<<16);
      std::memcpy(pair,&c,sizeof(c));
    }
  }
#endif
  // Fixed RGB565 ramps keep tint within each channel's headroom.
  void ATLAS_HOT fieldLight(){
    int lo=first;
#if defined(ATLAS_HANDHELD)
    if(fast)lo=firstNew;
#endif
    const bool dusk=w.wing==8,salt=w.wing==9;
    constexpr unsigned rain[]={32u<<16,(29u<<16)|0x08a2,(26u<<16)|0x1145,(23u<<16)|0x2228};
    constexpr unsigned blue[]={(26u<<16)|0x0021,(23u<<16)|0x0063,(20u<<16)|0x00c6,(16u<<16)|0x1169};
    constexpr unsigned rose[]={32u<<16,(30u<<16)|0x1041,(27u<<16)|0x28a3,(24u<<16)|0x3906};
    const auto* ramp=salt?rose:dusk?blue:rain;
    for(int y=lo;y<end;y++){
      const float v=sp+cp*(cy-y-.5f)/f;
      const int t=cap(int(v*155),0,100);
      const uint16_t sky=salt?(v<-.05f?rgb(48,25,61):rgb(252-2*t,130-t,93+t/5)):
        dusk?rgb(17-t/8,91-t*4/5,111-t*3/4):rgb(175-t,224-t,193-t/2);
      const int base=(y-first)*width;
      const auto* z=m.depth+base;
      auto* dst=m.color+base;
#if defined(ATLAS_HANDHELD)
      if(fast&&a.fastLamp&&a.fx&&!(width&1)&&!(reinterpret_cast<uintptr_t>(dst)&3)){
        fieldPairs(z,dst,width,sky,ramp,!dusk);
        continue;
      }
#endif
      for(int x=0;x<width;x++){
        const auto q=z[x];
        if(!q){dst[x]=sky;continue;}
        if(a.fx){
          const unsigned k=(q<1250)+(q<718)+(q<403);
          dst[x]=litGardenPixel(dst[x],ramp[k]);
        }
      }
    }
  }
