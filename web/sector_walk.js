// Sector collision and moving geometry in native map coordinates.
class SectorWalk {
  constructor(map){
    this.map=map;
    this.edges=map.sectors.map(()=>[]);
    this.triangles=[];
    map.lines.forEach((l,i)=>{
      this.edges[l.front].push(i);
      if(l.back>=0&&l.back!==l.front)this.edges[l.back].push(i);
    });
    map.sectors.forEach((s,i)=>s.tris.forEach(t=>this.triangles.push([i,...t])));
    this.reset();
  }
  reset(){
    const {spawn:[x,y,z,yaw],sectors}=this.map;
    this.ceils=sectors.map(s=>s.ceil);
    this.floors=sectors.map(s=>s.floor);
    this.doors=new Map();
    this.lifts=new Map();
    this.switched=new Set();
    this.secret=new Set();
    this.player={x,y,z:z+41,yaw,pitch:0,sector:this.locate(x,y)};
    this.complete=false;
  }
  locate(x,y){
    for(const [i,a,b,c,d,e,f] of this.triangles){
      const cross=(x0,y0,x1,y1)=>(x1-x0)*(y-y0)-(y1-y0)*(x-x0);
      if(cross(a,b,c,d)>=-1e-6&&cross(c,d,e,f)>=-1e-6&&cross(e,f,a,b)>=-1e-6)return i;
    }
    return -1;
  }
  static closest(l,x,y){
    const [a,b]=l.a,dx=l.b[0]-a,dy=l.b[1]-b;
    const t=Math.max(0,Math.min(1,((x-a)*dx+(y-b)*dy)/(dx*dx+dy*dy||1)));
    return (x-a-t*dx)**2+(y-b-t*dy)**2;
  }
  blocks(l,feet){
    if((l.flags&1)||l.back<0)return true;
    const floor=Math.max(this.floors[l.front],this.floors[l.back]);
    return floor>feet+24||Math.min(this.ceils[l.front],this.ceils[l.back])<Math.max(floor,feet)+56;
  }
  intersect(l,x,y,dx,dy){
    const u=l.b[0]-l.a[0],v=l.b[1]-l.a[1],a=l.a[0]-x,b=l.a[1]-y;
    const det=dx*v-dy*u;
    if(!det)return Infinity;
    const t=(a*v-b*u)/det,k=(a*dy-b*dx)/det;
    return k>=0&&k<=1&&t>=0?t:Infinity;
  }
  target(){
    const p=this.player,u=Math.cos(p.yaw),v=Math.sin(p.yaw);
    let hit=-1,dist=72;
    this.map.lines.forEach((l,i)=>{
      const t=this.intersect(l,p.x,p.y,u,v);
      if(t>=dist)return;
      if(l.special&&l.special!==2&&(!this.switched.has(i)||l.special===62)){
        hit=i;dist=t;
      }else if(l.back<0||Math.min(this.ceils[l.front],this.ceils[l.back])<=this.floors[p.sector]){
        hit=-1;dist=t;
      }
    });
    return hit;
  }
  activate(i=this.target()){
    if(i<0)return;
    const l=this.map.lines[i];
    this.switched.add(i);
    if(l.special===11)this.complete=true;
    for(const id of l.doors)this.doors.set(id,this.map.sectors[id].target);
    for(const id of l.floors)if(!this.lifts.has(id))
      this.lifts.set(id,{goal:this.map.sectors[id].floorTarget,returning:l.special===62,wait:0});
  }
  move(dx,dy){
    const p=this.player,x=p.x+dx,y=p.y+dy;
    const f=this.floors[p.sector];
    for(const l of this.map.lines){
      if((x<l.a[0]-14&&x<l.b[0]-14)||(x>l.a[0]+14&&x>l.b[0]+14)||
         (y<l.a[1]-14&&y<l.b[1]-14)||(y>l.a[1]+14&&y>l.b[1]+14))continue;
      if(this.blocks(l,f)){
        const d=SectorWalk.closest(l,x,y);
        if(d<14*14&&d<SectorWalk.closest(l,p.x,p.y)-1e-6)return;
      }
    }
    const s=this.locate(x,y);
    if(s<0||this.floors[s]>f+24||this.ceils[s]-this.floors[s]<56)return;
    if(s!==p.sector)for(const i of this.edges[p.sector]){
      const l=this.map.lines[i];
      if(l.special===2&&this.intersect(l,p.x,p.y,dx,dy)<=1)this.activate(i);
    }
    p.x=x;p.y=y;p.sector=s;
    if(this.map.sectors[s].special===9)this.secret.add(s);
  }
  step(dt,forward,right){
    const p=this.player;
    for(const [i,top] of this.doors){
      this.ceils[i]=Math.min(top,this.ceils[i]+90*dt);
      if(this.ceils[i]===top)this.doors.delete(i);
    }
    for(const [i,lift] of this.lifts){
      if(lift.wait>0){lift.wait-=dt;continue}
      const delta=lift.goal-this.floors[i];
      this.floors[i]+=Math.sign(delta)*Math.min(Math.abs(delta),120*dt);
      if(this.floors[i]===lift.goal){
        if(lift.returning){lift.returning=false;lift.wait=4;lift.goal=this.map.sectors[i].floor}
        else this.lifts.delete(i);
      }
    }
    if(forward||right){
      const s=Math.sin(p.yaw),c=Math.cos(p.yaw);
      const n=Math.ceil(dt*160/3),speed=dt*160/(Math.max(1,Math.hypot(forward,right))*n);
      for(let i=0;i<n;i++){
        this.move((c*forward+s*right)*speed,0);
        this.move(0,(s*forward-c*right)*speed);
      }
    }
    const z=this.floors[p.sector]+41;
    p.z=Math.min(this.ceils[p.sector]-8,p.z+(z-p.z)*(1-Math.exp(-16*dt)));
  }
}
