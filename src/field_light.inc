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
