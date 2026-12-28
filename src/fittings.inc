  // Submit detail once per frame. Clip against the same near plane as the
  // hull. Store a compact, variable-scale subpixel polygon, never a second
  // framebuffer. If heap is tight replay only the unbuffered tail per strip.
  struct Stamp {
    int16_t x[6],y[6];uint16_t q[6],ink;
    uint8_t n,shift;
    int16_t low,high;
  };
  static constexpr int TrimLimit=704;
  Stamp* stamps=nullptr;
  int used=0,submitted=0,replayFrom=-1;
  bool replay=false;
  int effects()const{return !a.fx?0:a.fxMask;}
  void facet(const Stamp& s){
    if(s.low>=end||s.high<=first)return;
    const float inv=1.f/(1<<s.shift);
    for(int y=std::max(first,int(s.low));y<std::min(end,int(s.high));++y){
      const int row=y<<s.shift;
      float l=1e8f,r=-1e8f,ql=0,qr=0;
      for(int j=0,k=s.n-1;j<s.n;k=j++){
        if((row<s.y[k])==(row<s.y[j]))continue;
        float t=float(row-s.y[k])/(s.y[j]-s.y[k]);
        float x=(s.x[k]+t*(s.x[j]-s.x[k]))*inv;
        float q=s.q[k]+t*(s.q[j]-s.q[k]);
        if(x<l){l=x;ql=q;}if(x>r){r=x;qr=q;}
      }
      int x0=std::max(0,int(std::ceil(l))),x1=std::min(width,int(std::ceil(r)));
      if(x0>=x1)continue;
      float dq=(qr-ql)/(r-l),q=ql+(x0-l)*dq;
      int i=(y-first)*width+x0;
      for(int x=x0;x<x1;++x,++i,q+=dq){
        if(int(q)<=m.depth[i])continue;
        m.depth[i]=uint16_t(q);m.color[i]=s.ink;m.glow[i]=0;
      }
    }
  }
  void submit(Vec A,Vec B,Vec C,Vec D,unsigned hex){
    int id=submitted++;
    if(replay&&id<replayFrom)return;
    if(!replay&&(!stamps||used>=TrimLimit)){if(replayFrom<0)replayFrom=id;return;}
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
    if(replay)facet(out);
  }
  static void submitTrim(void* ctx,Vec A,Vec B,Vec C,Vec D,unsigned hex){
    static_cast<Renderer*>(ctx)->submit(A,B,C,D,hex);
  }
  void rig(bool again){
    replay=again;submitted=0;
    if(!again&&w.wing){
      static Stamp* cache=new(std::nothrow) Stamp[TrimLimit];
      stamps=cache;
    }
    Trim d{w,w.shipActive(),2-(div-1),this,again?nullptr:emit,submitTrim};
    fittings(d,effects());
  }
  // Light masks are evaluated at the first visible surface, inside finite
  // volumes. No transparent full-screen post effect or light behind walls.
  void lighting(){
    const int mode=effects();
    if(!mode)return;
    const float inv=1/f;
    const bool rich=a.fx==2||div==1;
    for(int y=first;y<end;y++){
      const float up=(cy-y-.5f)*inv,forward=cp-up*sp;
      for(int x=0,j=(y-first)*width;x<width;x++,j++){
        int q=m.depth[j];
        if(q<245||q==65535)continue;
        const float t=Scale/q,off=(x+.5f-cx)*inv;
        const float X=eye.x+t*(sh*forward+ch*off),Y=eye.y+t*(sp+up*cp),Z=eye.z+t*(ch*forward-sh*off);
        int r=0,g=0,b=0;
        float u=X-16;
        if((mode&1)&&std::abs(u)>8&&Y<16){
          // Warm practicals on the underside of recurring service bays.
          const float k=std::abs(u)-11.5f,v=Z-8*int(Z/8)-4;
          const int lamp=int(24-3*k*k-3*v*v-2*std::abs(Y-4*int(Y/4)-2));
          if(lamp>0){r=lamp*2;g=lamp;b=w.wing==3&&Y>4?lamp*2:lamp/3;}
        }
        if(w.wing==1&&(mode&2)&&std::abs(u+.5f)<4&&Z>10&&Z<32&&Y>4.97f){
          const float fall=5+(Z-16)*.5f;
          if(Y<=(w.shipActive()?13.3f:9.3f)&&Y<fall+1.25f&&Y>fall-1.6f){
            int fog=cap(int(28-7*std::abs(u+.5f)),0,28);
            if(rich&&((int(10*Z+4*X)+int(a.artTime/5))&15)==0)fog+=32;
            r+=fog/2;g+=fog;b+=fog;
          }
        }
        if(w.wing==2&&(mode&4)&&Z>33.7f&&Z<40.2f&&std::abs(u)<7.2f&&Y>5.95f&&Y<13.2f){
          int light=cap(int(78-8*std::abs(u)-8*std::abs(Y-8)),0,72);
          r+=light/2;g+=w.shipActive()?light:light/2;
        }
        if(w.wing==3&&(mode&8)){
          if(Y>2.9f&&Y<15.1f&&Z>23&&Z<32){
            float dz=Z-27.5f;
            int spot=cap(int((w.shipActive()?58:32)-3*(u*u+dz*dz)),0,96);
            r+=spot;g+=spot;b+=spot;
          }else if(rich&&Y>9&&Y<12&&Z>21&&Z<33&&std::abs(u)>14.9f){
            int glint=cap(int(45-90*std::abs(Z-24-.55f*(Y-10)-sh)),0,40);
            r+=glint/2;g+=glint;b+=glint;
          }
        }
        if(r||g||b)m.color[j]=add(m.color[j],rgb(r,g,b));
      }
    }
  }
