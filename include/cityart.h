#pragma once
// Included inside art.cpp's private namespace. All fittings use world coordinates.
void cityRails(Pen& p, int tier, float left, float right, float y, float z) {
  const int posts = int(right-left)/(tier ? 1 : 2);
  p.line({left,y,z},{right,y,z},Ice,8,2);
  if(tier) p.line({left,y-.26f,z},{right,y-.26f,z},Ice,5);
  for(int i=0;i<=posts;++i) {
    float x=left+(right-left)*i/posts;
    p.line({x,y-.55f,z},{x,y,z},Ice,6);
    if(i==0 || i==posts) p.line({x,y,z},{x,y+.08f,z},Gold,13,2);
  }
}

// Centrifugal pumps below the street and a larger terminal exhaust above it.
// The blades are behind a fixed guard. Keep the drive and the bearing still
// when the breaker is open, even if the rest of the district is moving.
void cityRotor(Pen& p,int tier,Vec c,float r,int spin,bool live,bool pump) {
  const int n=12+8*tier;
  auto point=[&](int a,float radius,float z) {
    return plus(c,r*radius*cosine(a),r*radius*wave(a),r*z);
  };
  auto circle=[&](float radius,float z,int sides,Ink ink,int energy) {
    p.stroke(sides,[&](int i){return point(angle(i,sides),radius,z);},ink,energy);
  };
  circle(1,0,n,Ice,6);
  circle(.17f,-.11f,6+3*tier,live?Aqua:Amber,live?12:8);
  const int blades=pump?4:5;
  for(int i=0;i<blades;++i) {
    const int a=spin+angle(i,blades);
    Vec root=point(a,.18f,-.05f),outer=point(a+4000,.89f,-.03f);
    Vec tip=point(a+7400,.82f,-.09f);
    p.line(root,outer,Ice,live?11:7,2);
    p.line(outer,tip,live?Gold:Amber,live?12:8);
    p.line(tip,root,Ice,5);
    if(tier) {
      p.line(root,point(a+5800,.85f,-.06f),Ice,8);
      p.line(point(a+1300,.45f,-.05f),tip,Ice,6);
    }
    if(tier==2)for(int j=1;j<=3;++j)
      p.line(root,point(a+4000+j*850,.88f-.016f*j,-.03f-.015f*j),Ice,5);
  }
  if(tier) {
    circle(1,-.13f,n,Amber,7);
    for(int i=0;i<8;++i) {
      int a=angle(i,8);
      p.line(point(a,1,0),point(a,1,-.13f),Amber,9);
    }
  }
  if(tier==2) {
    circle(.72f,-.14f,n,Ice,4);
    for(int i=0;i<4;++i) {
      int a=angle(i,4)+Turn/8;
      p.line(point(a,.17f,-.14f),point(a,1,-.14f),Ice,5);
      p.line(point(a,1.08f,0),point(a,1,-.13f),Gold,10,2);
    }
  }
}

// A pressure gauge connects the two outlets. With the contactor open the
// needle rests against its left stop. Under load it hunts below the red arc.
void cityGauge(Pen& p,bool live,int tier) {
  auto dial=[&](int a,float r){
    return Vec{16-r*cosine(a),2.5f+r*wave(a),32.79f};
  };
  int n=10+4*tier;
  p.stroke(n,[&](int j){return dial(angle(j,n),.33f);},Ice,9);
  p.stroke(3,[&](int j){return dial(24800+j*2600,.27f);},Red,10);
  int needle=live?21200+int(980*wave(p.phase*12)):1100;
  p.line(dial(0,0),dial(needle,.26f),live?Gold:Amber,15,2);
  if(tier)for(int j=0;j<=6;++j){
    int a=angle(j,12);
    p.line(dial(a,.26f),dial(a,.32f),Gold,9);
  }
  for(int j=-1;j<=1;j+=2) {
    float x=16+.08f*j;
    p.line({x,1.34f,32.85f},{x,2.18f,32.85f},Amber,9);
    p.line({16+.33f*j,2.5f,32.85f},{16+.48f*j,2.5f,32.85f},Ice,9);
  }
}

void cityPumps(Pen& p,const World& w,int tier) {
  const bool live=w.cityPower;
  cityGauge(p,live,tier);
  p.line({13.02f,1.34f,32.85f},{18.98f,1.34f,32.85f},Ice,8,2);
  p.line({13.02f,1.13f,32.85f},{18.98f,1.13f,32.85f},Amber,7);
  for(int i=0;i<2;++i) {
    float x=14.5f+3*i;
    int spin=live?(i? -6:6)*p.phase:0;
    cityRotor(p,tier,{x,2.5f,32.96f},1.03f,spin+2600*i,live,true);
    for(int j=-1;j<=1;j+=2) {
      p.line({x+.63f*j,1.69f,32.83f},{x+.85f*j,1.34f,32.85f},Ice,8);
      p.line({x+.44f*j,1.57f,32.83f},{x+.44f*j,1.34f,32.85f},Ice,6);
      if(tier)for(int k=0;k<4;++k) {
        float u=x+j*(.42f+.14f*k);
        p.line({u,1.14f,32.85f},{u+.08f,1.33f,32.85f},Gold,10);
      }
    }
    // The paired outlet pipes turn into the overhead service trunk.
    const int sign=i?1:-1;
    for(int j=-1;j<=1;j+=2) {
      float u=x+sign*(1.26f+.09f*j);
      p.line({x+sign*.96f,2.5f+.09f*j,32.83f},{u,2.5f+.09f*j,32.83f},Amber,9);
      p.line({u,2.5f+.09f*j,32.83f},{u,3.68f,32.83f},Amber,9);
      p.line({u,3.68f,32.83f},{u,3.93f,32.58f},Amber,9);
      p.line({u,3.93f,32.58f},{u,3.93f,27.96f},Amber,7);
      if(tier) for(int k=0;k<4;++k)
        p.line({u,3.93f,28.6f+k},{u,4,28.6f+k},Ice,7);
    }
    float u=x+sign*1.26f;
    for(int k=0;k<3;++k) {
      float y=2.72f+.33f*k;
      bool lit=live&&wave(4*p.phase-angle(k,3))>.2f;
      p.line({u-.13f,y,32.81f},{u+.13f,y,32.81f},lit?Aqua:Ice,lit?14:6,2);
    }
    float rail=i?25.96f:6.04f;
    for(int j=0;j<=tier;++j) {
      float y=3.17f+.22f*j;
      p.line({rail,y,11},{rail,y,41},j?Ice:Amber,7);
    }
    for(int k=0;k<10;++k) {
      float z=12.3f+k*3.f;
      p.line({rail,3.1f,z},{rail,3.9f,z},Ice,6);
      if(tier) {
        p.line({rail,3.2f,z},{rail-.41f*sign,3.2f,z},live?Gold:Amber,live?13:8,2);
        p.line({rail-.41f*sign,3.2f,z},{rail-.41f*sign,4,z},Ice,5);
      }
    }
  }
}

// Freight line symbol in the one-cell beam. The running light travels
// east, towards the high lift, on both sides of the viaduct.
void transitSign(Pen& p,bool live,int tier,float z) {
  auto at=[&](float x,float y){return Vec{16+x,8.5f+y,z};};
  const int n=10+4*tier;
  const Ink lamp=live?Aqua:Gold;
  p.stroke(n,[&](int i){int a=angle(i,n);return at(.43f*cosine(a),.43f*wave(a));},lamp,14,2);
  p.line(at(-.23f,.17f),at(.23f,.17f),lamp,15,2);
  p.line(at(0,.17f),at(0,-.22f),lamp,15,2);
  for(int j=-1;j<=1;j+=2) {
    p.line(at(.55f*j,0),at(4.82f*j,0),lamp,9);
    int dashes=2+2*tier;
    for(int k=0;k<dashes;++k) {
      float x=j*(5.f+.92f*k/dashes);
      p.line(at(x,-.28f),at(x+.13f*j,.28f),Gold,10,2);
    }
    if(tier) {
      p.line(at(.75f*j,.12f),at(4.82f*j,.12f),Ice,5);
      for(int k=1;k<=4;++k)p.line(at(float(k*j),-.11f),at(float(k*j),.11f),lamp,10);
    }
  }
  if(live) {
    float x=(int((unsigned(p.phase)*4)&65535u)-32768)*(4.53f/32768);
    if(std::fabs(x)>.66f)p.line(at(x-.17f,0),at(x+.17f,0),Ice,15,3);
  }
}

void cityOverhead(Pen& p,const World& w,int tier) {
  const int steps=8+4*tier;
  // Paired feeders between the sockets above the first crossing.
  for(int j=0;j<(tier?2:1);++j) {
    p.stroke(steps,[&](int i){
      const float u=float(i)/steps;
      return Vec{9+14*u,9.7f-4*u*(1-u)*(1.47f-.51f*j),8.5f+.26f*j};
    },Ice,5);
  }
  if(tier)for(int k=1;k<8;++k) {
    float u=k*.125f;
    float y=9.7f-4*u*(1-u)*1.47f;
    p.line({9+14*u,y,8.5f},{9+14*u,y+4*u*(1-u)*.51f,8.76f},Ice,5);
  }
  for(int i=0;i<6;++i) {
    float x=i&1?20.5f:11.5f,z=i<2?11.5f:i<4?33.5f:43.5f;
    p.line({x-.37f,7.95f,z},{x+.37f,7.95f,z},Gold,w.cityPower?15:10,3);
    if(tier) {
      for(int j=-1;j<=1;j+=2) {
        p.line({x-.37f,7.95f,z+.21f*j},{x+.37f,7.95f,z+.21f*j},Amber,12,2);
        if(tier==2)p.line({x+.37f*j,7.95f,z-.25f},{x+.37f*j,7.95f,z+.25f},Ice,7);
      }
    }
  }
  for(int i=0;i<2;++i) {
    Vec b{3.5f+3*i,20,31.5f},c=plus(b,0,1.6f,0);
    p.line(b,c,Ice,5,2);
    if(tier)for(int s=-1;s<=1;s+=2)
      p.line(plus(b,.4f*s,0,0),plus(c,0,-.41f,0),Ice,5);
    // Independent obstruction light and wind-driven cup anemometer.
    if(!i) {
      int e=wave(9*p.phase)>.62f?15:7;
      p.line(c,plus(c,0,.24f,0),Red,e,3);
      p.line(plus(c,-.12f,.12f,0),plus(c,.12f,.12f,0),Red,e,2);
    } else for(int j=0;j<3;++j) {
      int a=angle(j,3)+5*p.phase;
      Vec end=plus(c,.83f*cosine(a),0,.83f*wave(a));
      p.line(c,end,Ice,7);
      p.line(plus(end,0,-.14f,0),plus(end,0,.14f,0),Gold,10,2);
      if(tier) {
        Vec cup=plus(end,.2f*wave(a),0,-.2f*cosine(a));
        p.line(plus(end,0,.14f,0),cup,Ice,8);
        p.line(plus(end,0,-.14f,0),cup,Ice,8);
      }
    }
  }
}

void cityArt(Pen& p,const World& w,int tier) {
  if(!w.city) return;
  // The street slab occludes the other set of installations at each stop.
  if(w.feet<3.f) {
    cityPumps(p,w,tier);
    return;
  }
  cityRails(p,tier,12,20,13.55f,34.15f);
  cityRails(p,tier,12,20,13.55f,36.85f);
  cityRails(p,tier,13,19,9.55f,20.15f);
  cityRails(p,tier,13,19,9.55f,26.85f);
  transitSign(p,w.cityPower,tier,19.95f);
  transitSign(p,w.cityPower,tier,27.05f);
  cityOverhead(p,w,tier);
  cityRotor(p,tier,{21,8,49.94f},1.76f,w.cityPower?4*p.phase:0,w.cityPower,false);
  for(int i=0;i<4;++i) {
    float x=i&1?1.f:-1.f,y=i&2?1.f:-1.f;
    Vec corner{21+1.87f*x,8+1.87f*y,49.95f};
    p.line(corner,{21+1.24f*x,8+1.24f*y,49.71f},Amber,9);
    if(tier) {
      p.line(corner,plus(corner,-.55f*x,0,0),Ice,7);
      p.line(corner,plus(corner,0,-.55f*y,0),Ice,7);
    }
  }
}
