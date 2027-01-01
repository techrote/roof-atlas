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
  // Only empty depth samples can see the night sky.
  void derelictLight(){
    int lo=first;
#if defined(ATLAS_HANDHELD)
    if(fast)lo=firstNew;
#endif
    const bool eva=w.wing==6,on=w.shipActive();
    const float inv=1/f;
    const int phase=(a.artTime/6)%64;
    const float live=phase>=22&&phase<=24?.25f:1.f;
    for(int y=lo;y<end;y++){
      const float dy=(cy-y-.5f)*inv,front=cp-dy*sp,up=sp+dy*cp;
      const float dy2=(dy+.06f)*(dy+.06f);
      for(int x=0;x<width;){
        const int i=(y-first)*width+x,q=m.depth[i];
        const float dx=(x+.5f-cx)*inv;
        const float rx=sh*front+ch*dx,rz=ch*front-sh*dx;
        if(!q){m.color[i]=eva?watchSky(rx,up,rz):0;++x;continue;}
        if(!a.fx){++x;continue;}
        const int stride=a.fx==1&&x+1<width&&std::abs(q-int(m.depth[i+1]))<q/24?2:1;
        const float t=Scale/q;
        float gain;
        int r=0,g=0,b=0;
        if(eva){
          gain=.61f;
          if(t<6)gain+=.045f*(6-t);
          if(up<0){g=3;b=8;}
        }else{
          const float X=eye.x+t*rx,Y=eye.y+t*up,Z=eye.z+t*rz;
          const float u=std::abs(X-16.f);
          const float cone=std::max(0.f,1.f-1.8f*(dx*dx+dy2));
          const float beam=cone*cone*std::max(0.f,1-t*.095f);
          gain=.21f+.72f*beam;
          float hot=0,ice=0;
          if(Z<12){
            const float dz=std::min(std::abs(Z-5),std::abs(Z-11));
            hot=live*std::max(0.f,1-.38f*dz-.21f*std::abs(Y-7.3f));
          }else if(Z<24&&u<7){
            ice=std::max(0.f,1.f-.24f*std::abs(u-5.3f)-.27f*std::abs(Y-6.4f));
            if(Z>21)ice*=.28f;
          }else if(Z<28){
            hot=live*std::max(0.f,1.f-.52f*std::abs(Z-(X<16?23:26)));
          }else if(Z<43){
            const float coil=std::max(0.f,1-std::abs(Z-40)*.17f-u*.085f-.10f*std::abs(Y-7.5f));
            if(on)ice=coil;else hot=coil;
            if(Y<4)hot+=std::max(0.f,1.f-u*.19f-.23f*std::abs(Z-37));
          }else if(Z<53.7f){
            ice=std::max(0.f,.83f-std::abs(Z-53)*.085f-.09f*std::abs(Y-11));
          }else gain=1.f;
          gain+=.36f*(hot+ice);
          // Black extinction on the walls, trim and suit light together.
          const float fog=std::max(.0f,std::min(1.f,(20-t)*.067f));
          gain*=fog;
          r=int((hot*44+ice*5+beam*6)*fog);
          g=int((hot*6+ice*22+beam*7)*fog);
          b=int((hot*2+ice*29+beam*8)*fog);
        }
        const int mul=int(32*gain);
        for(int k=0;k<stride;k++){
          unsigned p=m.color[i+k];
          m.color[i+k]=rgb(((p>>11)*mul>>2)+r,(((p>>5)&63)*mul>>3)+g,((p&31)*mul>>2)+b);
        }
        x+=stride;
      }
    }
  }
