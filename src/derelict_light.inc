  // The eclipse stays on the ship's +Z axis as on the bridge.
  static uint16_t watchSky(float x,float y,float z){
    const float v=y-.34f*z;
    const float d=x*x+v*v,rad=.149f*z*z;
    if(z>0&&d<rad*3.5f){
      const float h=(d-rad)/rad;
      const float limb=std::max(.07f,.36f+1.54f*v-.81f*x);
      if(h<-.028f)return 0x0001;
      const int ice=int(limb*(h<.032f?230:100/(1+19*h)));
      return rgb(ice*2/3,ice+3,ice*5/4+12);
    }
    const float band=1.f-std::abs(y+.38f*x+.09f*z)*2.8f;
    if(band<=0)return 0x0001;
    const int dust=int(17*band*band);
    return rgb(dust/2,dust/2,8+dust);
  }
  // A single multiply shades red and blue, with five fractional bits
  // under each channel. At most two hot lobes and one beam contribute:
  // 31*52+4*94 < 2048. Saturate both lanes before dropping the fractions.
  static ATLAS_INLINE uint16_t watchPixel(unsigned p,unsigned mul,unsigned rb,unsigned green){
    unsigned lanes=(p&0xf81fu)*mul+rb;
    const unsigned carry=lanes&0x200400u;
    lanes|=carry-(carry>>5);
    const unsigned g=std::min(63u,((((p>>5)&63u)*mul)+green)>>5);
    return uint16_t(((lanes>>5)&0xf81fu)|(g<<5));
  }

  // Only empty depth samples can see the night sky. Process the existing
  // Auto pairs in left-to-right order, even at black extinction. Skipping
  // a single anchor there could move the following pair by one pixel.
  template<bool eva> ATLAS_INLINE void watchRows(){
    int lo=first;
#if defined(ATLAS_HANDHELD)
    if(fast)lo=firstNew;
#endif
    const bool on=w.shipActive();
    const int fx=a.fx;
    const float inv=1/f;
    const int phase=(a.artTime/6)%64;
    const float live=phase>=22&&phase<=24?.25f:1.f;
    for(int y=lo;y<end;y++){
      const float dy=(cy-y-.5f)*inv,front=cp-dy*sp,up=sp+dy*cp;
      const float dy2=(dy+.06f)*(dy+.06f),sx=sh*front,sz=ch*front;
      const int base=(y-first)*width;
      const auto* depth=m.depth+base;
      auto* color=m.color+base;
      if(!fx){
        for(int x=0;x<width;++x)if(!depth[x]){
          const float dx=(x+.5f-cx)*inv;
          color[x]=eva?watchSky(sx+ch*dx,up,sz-sh*dx):0;
        }
        continue;
      }
      // Horizontal decks and front-facing panels share depth, hence
      // height, extinction and torch falloff. Directions remain per ray.
      int last=0;
      float t=0,Y=0,fog=0,focus=0;
      for(int x=0;x<width;){
        const int q=depth[x];
        if(!q){
          const float dx=(x+.5f-cx)*inv;
          color[x++]=eva?watchSky(sx+ch*dx,up,sz-sh*dx):0;
          continue;
        }
        const bool pair=fx==1&&x+1<width&&24*(1+std::abs(q-int(depth[x+1])))<=q;
        if(!eva&&q<=500){
          color[x++]=0;
          if(pair)color[x++]=0;
          continue;
        }
        if(q!=last){
          last=q;
          // Outside, only the nearest six units change the hull gain.
          // q <= 1666 means 10000/q > 6, even after rounding.
          if(eva&&q<=1666)t=6.f;
          else
#if defined(ATLAS_HANDHELD)
          t=q<4096?distances.values[q]:quotient(Scale,float(q));
#else
          t=Scale/q;
#endif
          Y=eye.y+t*up;
          fog=std::min(1.f,(20-t)*.067f);
          focus=std::max(0.f,1-t*.095f);
        }
        float gain;
        unsigned r=0,g=0,b=0;
        if(eva){
          gain=.61f;
          if(t<6)gain+=.045f*(6-t);
          if(up<0){g=3;b=8;}
        }else{
          const float dx=(x+.5f-cx)*inv;
          const float Z=eye.z+t*(sz-sh*dx);
          const float cone=std::max(0.f,1.f-1.8f*(dx*dx+dy2));
          const float beam=cone*cone*focus;
          gain=.21f+.72f*beam;
          float hot=0,ice=0;
          if(Z<12){
            const float dz=std::min(std::abs(Z-5),std::abs(Z-11));
            hot=live*std::max(0.f,1-.38f*dz-.21f*std::abs(Y-7.3f));
          }else if(Z>=43){
            if(Z<53.7f)ice=std::max(0.f,.83f-std::abs(Z-53)*.085f-.09f*std::abs(Y-11));
            else gain=1.f;
          }else{
            const float X=eye.x+t*(sx+ch*dx),u=std::abs(X-16.f);
            if(Z<24&&u<7){
              ice=std::max(0.f,1.f-.24f*std::abs(u-5.3f)-.27f*std::abs(Y-6.4f));
              if(Z>21)ice*=.28f;
            }else if(Z<28){
              hot=live*std::max(0.f,1.f-.52f*std::abs(Z-(X<16?23:26)));
            }else{
              const float coil=std::max(0.f,1-std::abs(Z-40)*.17f-u*.085f-.10f*std::abs(Y-7.5f));
              if(on)ice=coil;else hot=coil;
              if(Y<4)hot+=std::max(0.f,1.f-u*.19f-.23f*std::abs(Z-37));
            }
          }
          gain+=.36f*(hot+ice);
          gain*=fog;
          // Only the powered coil can mix both colours. Collapse the
          // cold or warm source before the beam, preserving FP order.
          if(ice==0.f){
            r=int((hot*44+beam*6)*fog);
            g=int((hot*6+beam*7)*fog);
            b=int((hot*2+beam*8)*fog);
          }else if(hot==0.f){
            r=int((ice*5+beam*6)*fog);
            g=int((ice*22+beam*7)*fog);
            b=int((ice*29+beam*8)*fog);
          }else{
            r=int((hot*44+ice*5+beam*6)*fog);
            g=int((hot*6+ice*22+beam*7)*fog);
            b=int((hot*2+ice*29+beam*8)*fog);
          }
        }
        const unsigned mul=int(32*gain);
        const unsigned rb=(r<<13)+(b<<2),green=g<<3;
        // Both hot lobes and the beam can add at most 94 red, with
        // green bounded by 35 and blue by 39. Even white stays inside
        // each lane for gain <=20 (31*20+4*94 < 1024).
        // Multiply R0 B0 G1 together, and G0 R1 B1 after a five-bit
        // shift. Both channels still round only after adding the tint.
        if(!eva&&pair&&mul<=20){
          constexpr unsigned lanes=0x07e0f81fu;
          unsigned v=color[x]|(unsigned(color[x+1])<<16);
          unsigned lo=((v&lanes)*mul+rb+(green<<21))>>5;
          unsigned hi=((v&~lanes)>>5)*mul+(rb<<11)+green;
          v=(lo&lanes)|(hi&~lanes);
          color[x]=uint16_t(v);
          color[x+1]=uint16_t(v>>16);
          x+=2;
          continue;
        }
        color[x]=watchPixel(color[x],mul,rb,green);++x;
        if(pair){color[x]=watchPixel(color[x],mul,rb,green);++x;}
      }
    }
  }

#if defined(ATLAS_HANDHELD) && defined(ARDUINO)
  __attribute__((noinline))
#endif
  void ATLAS_HOT derelictLight(){
    if(w.wing==6)watchRows<true>();
    else watchRows<false>();
  }
