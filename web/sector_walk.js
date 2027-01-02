// Exploration rules in classic map units. The map is immutable: movers,
// changed flats, blinking lights and consumed triggers all belong to a visit.
class SectorWalk {
  // D = local door, S = use, G = hit with a ray, W = cross. The second
  // letter marks a repeatable trigger. Speed is world units per second.
  static rules=(()=>{
    const rules={};
    function add(op,speed,groups){
      for(const [mode,list] of Object.entries(groups))
        for(const n of list)rules[n]={op,speed,via:mode[0],repeat:mode[1]==='R'};
    }
    add('door',70,{DR:[1,26,27,28],S:[29],SR:[63],W:[4],WR:[90]});
    add('open',70,{D:[31,32,33,34],S:[103],SR:[61],W:[2],WR:[86],GR:[46]});
    add('close',70,{S:[50],SR:[42],W:[3],WR:[75]});
    add('reopen',70,{W:[16],WR:[76]});
    add('door',280,{DR:[117],S:[111],SR:[114],W:[108],WR:[105]});
    add('open',280,{D:[118],S:[112,133,135,137],SR:[99,115,134,136],W:[109],WR:[106]});
    add('close',280,{S:[113],SR:[116],W:[110],WR:[107]});
    add('lift',140,{S:[21],SR:[62],W:[10],WR:[88]});
    add('lift',280,{S:[122],SR:[123],W:[121],WR:[120]});
    add('cycle',35,{W:[53],WR:[87]});
    add('stopLift',0,{W:[54],WR:[89]});
    add('stairs',8.75,{W:[8],S:[7]});
    add('stairs',140,{W:[100],S:[127]});
    add('donut',17.5,{S:[9]});
    add('next',35,{S:[18],SR:[69],W:[119],WR:[128]});
    add('next',140,{S:[131],SR:[132],W:[130],WR:[129]});
    add('nextFlat',17.5,{S:[20],SR:[68],G:[47],W:[22],WR:[95]});
    add('toRoof',35,{S:[101],SR:[64],G:[24],W:[5],WR:[91]});
    add('squeeze',35,{S:[55],SR:[65],W:[56],WR:[94]});
    add('up24',35,{W:[58],WR:[92]});
    add('up24Flat',35,{W:[59],WR:[93]});
    add('up24Flat',17.5,{S:[15],SR:[66]});
    add('up32Flat',17.5,{S:[14],SR:[67]});
    add('tower',35,{S:[140]});
    add('texture',35,{W:[30],WR:[96]});
    add('lowest',35,{S:[23],SR:[60],W:[38],WR:[82]});
    add('lowestFlat',35,{W:[37],WR:[84]});
    add('highest',35,{W:[19],S:[102],SR:[45],WR:[83]});
    add('lip',140,{W:[36],S:[71],SR:[70],WR:[98]});
    add('ceiling',35,{W:[40]});
    add('seal',35,{S:[41],SR:[43]});
    add('lower',35,{W:[44],WR:[72]});
    add('crusher',35,{S:[49],W:[25,141],WR:[73]});
    add('crusher',70,{W:[6],WR:[77]});
    add('stopCrusher',0,{W:[57],WR:[74]});
    add('dark',0,{W:[35],WR:[79],SR:[139]});
    add('light',0,{W:[13],WR:[81],SR:[138]});
    add('brightest',0,{W:[12],WR:[80]});
    add('dimmest',0,{W:[104]});
    add('strobe',0,{W:[17]});
    add('teleport',0,{W:[39],WR:[97]});
    add('exit',0,{S:[11],W:[52]});
    add('secret',0,{S:[51],W:[124]});
    // 48 scrolls a texture in the renderer. 125/126 are monster-only.
    return rules;
  })();
  static colors={5:'Blue',40:'Blue',6:'Yellow',39:'Yellow',13:'Red',38:'Red'};
  static locks={26:5,32:5,99:5,133:5,27:6,34:6,136:6,137:6,28:13,33:13,134:13,135:13};
  static pickups={
    8:'Backpack',17:'Cell pack',82:'Super shotgun',83:'Megasphere',
    2001:'Shotgun',2002:'Chaingun',2003:'Rocket launcher',2004:'Plasma rifle',2005:'Chainsaw',
    2006:'BFG',2007:'Clip',2008:'Shells',2010:'Rocket',2011:'Stimpack',2012:'Medikit',
    2013:'Soulsphere',2014:'Health bonus',2015:'Armor bonus',2018:'Armor',2019:'Blue armor',
    2022:'Invulnerability',2023:'Berserk',2024:'Invisibility',2025:'Radiation suit',2026:'Map',
    2045:'Light goggles',2046:'Rockets',2047:'Energy cell',2048:'Ammunition',2049:'Shell box'
  };
  static items=new Set(Object.keys(SectorWalk.pickups).map(Number));
  constructor(map,frames=null){
    this.map=map;
    const {sectors,lines,things=[]}=map;
    this.edges=sectors.map(()=>[]);
    this.neighbors=sectors.map(()=>new Set());
    this.tags=new Map();
    this.guns=[];
    this.grid=new Map();
    // Separate spatial buckets for point location and swept-radius collision.
    const insert=(kind,value,x0,y0,x1,y1)=>{
      for(let y=Math.floor(y0/128);y<=Math.floor(y1/128);y++)for(let x=Math.floor(x0/128);x<=Math.floor(x1/128);x++){
        const k=x+y*1024;
        if(!this.grid.has(k))this.grid.set(k,{tris:[],lines:[],items:[],use:[]});
        this.grid.get(k)[kind].push(value);
      }
    };
    lines.forEach((l,i)=>{
      const {front:f,back:b,a:[x,y],b:[u,v]}=l;
      this.edges[f].push(i);
      if(b>=0&&b!==f){
        this.edges[b].push(i);
        this.neighbors[f].add(b);
        this.neighbors[b].add(f);
      }
      if(SectorWalk.rules[l.special]?.via==='G')this.guns.push(i);
      const a=Math.min(x,u),b0=Math.min(y,v),c=Math.max(x,u),d=Math.max(y,v);
      insert('lines',i,a-18,b0-18,c+18,d+18);
      insert('use',i,a-72,b0-72,c+72,d+72);
    });
    this.neighbors=this.neighbors.map(s=>[...s]);
    sectors.forEach((s,i)=>{
      if(s.tag){
        if(!this.tags.has(s.tag))this.tags.set(s.tag,[]);
        this.tags.get(s.tag).push(i);
      }
      for(const t of s.tris){
        const [x,y,u,v,a,b]=t;
        insert('tris',[i,...t],Math.min(x,u,a),Math.min(y,v,b),Math.max(x,u,a),Math.max(y,v,b));
      }
    });
    this.landings=new Map();
    this.relays=[];
    things.forEach(([x,y,deg,type,flags,s],i)=>{
      if(!(flags&2)||(flags&16))return;
      const sector=s??this.locate(x,y);
      if(sector<0)return;
      const name=map.name;
      if(type===14){
        const tag=sectors[sector].tag,prev=this.landings.get(tag);
        if(!prev||prev.sector>sector)this.landings.set(tag,{x,y,sector,yaw:deg*Math.PI/180});
      }else if(SectorWalk.colors[type]||(SectorWalk.items.has(type)&&(!frames||frames[type]))){
        insert('items',{x,y,type,sector,i},x-40,y-40,x+40,y+40);
      }else if((name==='MAP07'&&(type===67||type===68))||
               (name==='MAP30'&&type===88)||(name==='MAP32'&&type===72)){
        this.relays.push({x,y,type,sector,radius:type===88?11:type===72?22:30});
      }
    });
    this.reset();
  }
  cell(x,y){return this.grid.get(Math.floor(x/128)+1024*Math.floor(y/128))}
  reset(){
    const {spawn:[x,y,z,yaw],sectors}=this.map;
    this.ceils=sectors.map(s=>s.ceil);
    this.floors=sectors.map(s=>s.floor);
    this.flats=sectors.map(s=>s.flat);
    this.lights=sectors.map(s=>s.light);
    this.effects=sectors.map(s=>s.special);
    this.clock=0;
    this.doors=new Map();
    this.lifts=new Map();
    this.buttons=new Map();
    this.switched=new Set();
    this.used=new Set();
    this.secret=new Set();
    this.keys=new Set();
    this.picked=new Set();
    this.player={x,y,z:z+41,yaw,pitch:0,sector:this.map.start??this.locate(x,y),feet:z,vz:0,vx:0,vy:0};
    this.complete=this.secretExit=false;
    this.message='';
    this.lastPickup='';
    this.duration=this.freeze=0;
    this.targets=this.relays.map(t=>({...t,hit:false}));
    this.relayHeights();
    this.lamps=new Map();
    this.effects.forEach((fx,i)=>{
      if([1,2,3,4,8,12,13,17].includes(fx))this.lamp(i,fx);
      if(fx===10)this.doors.set(i,{op:'close',goal:this.floors[i],speed:70,wait:30});
      if(fx===14)this.doors.set(i,{op:'door',goal:this.doorHeight(i),speed:70,wait:300});
    });
  }
  snapshot(){
    const s={version:1,map:this.map.name,lines:this.map.lines.length,player:this.player,
      clock:this.clock,complete:this.complete,secretExit:this.secretExit,freeze:this.freeze,
      hits:this.targets.map(t=>t.hit)};
    for(const k of ['ceils','floors','flats','lights','effects','used','switched','secret',
                    'keys','picked','doors','lifts','buttons','lamps'])s[k]=[...this[k]];
    return JSON.parse(JSON.stringify(s));
  }
  restore(state){
    if(!state||state.version!==1||state.map!==this.map.name||state.lines!==this.map.lines.length)return false;
    const s=JSON.parse(JSON.stringify(state));
    const arrays=['ceils','floors','flats','lights','effects'];
    const sets=['used','switched','secret','keys','picked'];
    const maps=['doors','lifts','buttons','lamps'];
    if(!s.player||!Number.isFinite(s.clock)||!Number.isFinite(s.freeze)||
       Object.keys(this.player).some(k=>!Number.isFinite(s.player[k]))||
       !this.map.sectors[s.player.sector]||this.locate(s.player.x,s.player.y)<0||
       !Array.isArray(s.hits)||s.hits.length!==this.targets.length||
       arrays.some(k=>!Array.isArray(s[k])||s[k].length!==this.floors.length||!s[k].every(Number.isFinite))||
       sets.some(k=>!Array.isArray(s[k])||!s[k].every(Number.isInteger))||
       maps.some(k=>!Array.isArray(s[k])||s[k].some(a=>!Array.isArray(a)||!Number.isInteger(a[0])||
         (k==='buttons'?!Number.isFinite(a[1]):!this.map.sectors[a[0]]||!a[1]||typeof a[1]!=='object'))))return false;
    for(const k of arrays)this[k]=s[k];
    for(const k of sets)this[k]=new Set(s[k]);
    for(const k of maps)this[k]=new Map(s[k]);
    for(const k of ['player','clock','freeze','complete','secretExit'])this[k]=s[k];
    this.targets.forEach((t,i)=>t.hit=!!s.hits[i]);
    this.relayHeights();
    this.lastPickup=this.message='';this.duration=0;
    return true;
  }
  say(text,time=1.75){this.message=text;this.duration=time}
  locate(x,y){
    const cell=this.cell(x,y);
    if(!cell)return -1;
    for(const [i,a,b,c,d,e,f] of cell.tris){
      if((c-a)*(y-b)-(d-b)*(x-a)>=-1e-6&&(e-c)*(y-d)-(f-d)*(x-c)>=-1e-6&&
         (a-e)*(y-f)-(b-f)*(x-e)>=-1e-6)return i;
    }
    return -1;
  }
  static closest(l,x,y){
    const [a,b]=l.a,dx=l.b[0]-a,dy=l.b[1]-b;
    const t=Math.max(0,Math.min(1,((x-a)*dx+(y-b)*dy)/(dx*dx+dy*dy||1)));
    return (x-a-t*dx)**2+(y-b-t*dy)**2;
  }
  static side(l,x,y){
    return (l.b[0]-l.a[0])*(y-l.a[1])-(l.b[1]-l.a[1])*(x-l.a[0]);
  }
  intersect(l,x,y,dx,dy){
    const u=l.b[0]-l.a[0],v=l.b[1]-l.a[1],a=l.a[0]-x,b=l.a[1]-y;
    const det=dx*v-dy*u;
    if(!det)return Infinity;
    const t=(a*v-b*u)/det,k=(a*dy-b*dx)/det;
    return k>=0&&k<=1&&t>=0?t:Infinity;
  }
  blocks(l,feet){
    if((l.flags&1)||l.back<0)return true;
    const floor=Math.max(this.floors[l.front],this.floors[l.back]);
    return floor>feet+24||Math.min(this.ceils[l.front],this.ceils[l.back])<Math.max(floor,feet)+56;
  }
  target(){
    const p=this.player,u=Math.cos(p.yaw),v=Math.sin(p.yaw);
    let hit=-1,dist=72;
    // A closed portal stops use rays. An open railing can be reached over.
    for(const i of this.cell(p.x,p.y)?.use||[]){
      const l=this.map.lines[i];
      const t=this.intersect(l,p.x,p.y,u,v);
      if(t>=dist)continue;
      const rule=SectorWalk.rules[l.special];
      if((rule?.via==='D'||rule?.via==='S')&&!this.used.has(i)&&SectorWalk.side(l,p.x,p.y)<=0){
        hit=i;dist=t;
      }else if(l.back<0||Math.min(this.ceils[l.front],this.ceils[l.back])<=
                         Math.max(this.floors[l.front],this.floors[l.back])){
        hit=-1;dist=t;
      }
    }
    return hit;
  }
  locked(special){
    const id=SectorWalk.locks[special];
    return id&&!this.keys.has(id)&&!this.keys.has(id===5?40:id===6?39:38)?SectorWalk.colors[id]:'';
  }
  prompt(i=this.target()){
    if(i<0)return '';
    const {special}=this.map.lines[i],lock=this.locked(special);
    if(lock)return lock+' key needed';
    const op=SectorWalk.rules[special].op;
    return ({door:'Open',open:'Open',close:'Close',exit:'Exit',secret:'Secret exit',lift:'Call lift',
             stairs:'Raise stairs',tower:'Raise tower',dark:'Dim',light:'Lights'})[op]||'Activate';
  }
  // Test the actual crosshair in 3D through each open portal, including
  // windows too low to walk through. Railings block motion but pass a ray.
  clear(distance){
    const p=this.player,u=Math.cos(p.yaw),v=Math.sin(p.yaw),slope=Math.tan(p.pitch);
    for(const l of this.map.lines){
      const d=this.intersect(l,p.x,p.y,u,v);
      if(d>=distance-.0001)continue;
      const z=p.z+d*slope;
      if(l.back<0||z<=Math.max(this.floors[l.front],this.floors[l.back])||
         z>=Math.min(this.ceils[l.front],this.ceils[l.back]))return false;
    }
    return true;
  }
  shootTarget(){
    const p=this.player,u=Math.cos(p.yaw),v=Math.sin(p.yaw);
    let hit=-1,dist=Infinity;
    for(const i of this.guns){
      if(this.used.has(i))continue;
      const l=this.map.lines[i],d=this.intersect(l,p.x,p.y,u,v);
      if(d>=dist)continue;
      const z=p.z+d*Math.tan(p.pitch);
      if(z<this.floors[l.front]||z>this.ceils[l.front])continue;
      hit=i;dist=d;
    }
    return hit>=0&&this.clear(dist)?hit:-1;
  }
  relayHeights(){
    for(const t of this.targets){
      const ceiling=this.ceils[t.sector];
      t.z=t.type===72?ceiling-34:t.type===88?ceiling-24:Math.min(ceiling-30,this.floors[t.sector]+36);
    }
  }
  objective(){
    if(!this.targets.length||this.complete)return '';
    if(this.map.name==='MAP30')return this.towerReady()?'Ride the tower · shoot through the aperture':'Raise the tower at the upper switch';
    const type=this.targets.find(t=>!t.hit&&t.type===67)?.type??this.targets.find(t=>!t.hit)?.type;
    if(!type)return this.map.name==='MAP32'?'Exit door open':'Central step raised';
    const group=this.targets.filter(t=>t.type===type);
    const label=type===67?'Inner relays':type===68?'Outer relays':'Hanging relays';
    return label+' · '+group.filter(t=>t.hit).length+'/'+group.length;
  }
  towerReady(){
    return [...this.used].some(i=>this.map.lines[i]?.special===140);
  }
  aim(){
    const p=this.player,u=Math.cos(p.yaw),v=Math.sin(p.yaw),slope=Math.tan(p.pitch);
    let hit=-1,dist=Infinity;
    for(let i=0;i<this.targets.length;i++){
      const t=this.targets[i];
      if(t.hit||(t.type===68&&this.targets.some(a=>a.type===67&&!a.hit)))continue;
      if(t.type===88&&(!this.towerReady()||this.map.sectors[p.sector].tag!==2))continue;
      const x=t.x-p.x,y=t.y-p.y,d=x*u+y*v;
      if(d<=0||d>=dist)continue;
      if((y*u-x*v)**2+(p.z+d*slope-t.z)**2>t.radius*t.radius)continue;
      dist=d;hit=i;
    }
    return hit>=0&&this.clear(dist)?hit:-1;
  }
  shoot(){
    const i=this.aim();
    if(i<0)return this.trigger(this.shootTarget(),'G');
    const t=this.targets[i];
    t.hit=true;
    if(t.type===88){this.complete=true;return true}
    if(!this.targets.some(a=>!a.hit&&a.type===t.type)){
      const op=t.type===67?'lowest':t.type===68?'texture':'open';
      for(const id of this.tags.get(t.type===68?667:666)||[])
        this.effect(id,{op,speed:op==='open'?70:35},{});
    }
    this.say(this.objective());
    return true;
  }
  activate(i=this.target()){
    return this.trigger(i,'S');
  }
  trigger(i,via){
    const l=this.map.lines[i],rule=SectorWalk.rules[l?.special];
    if(!rule||this.used.has(i)||(rule.via!==via&&!(via==='S'&&rule.via==='D')))return false;
    const lock=this.locked(l.special);
    if(lock){this.say(lock+' key needed');return false}
    let changed=false;
    if(rule.op==='exit'||rule.op==='secret'){
      this.complete=true;
      this.secretExit=rule.op==='secret';
      changed=true;
    }else if(rule.op==='teleport'){
      const dest=this.landings.get(l.tag);
      if(!dest)return false;
      const feet=this.floors[dest.sector];
      Object.assign(this.player,dest,{feet,z:feet+41,pitch:0,vx:0,vy:0,vz:0});
      this.freeze=.32;
      changed=true;
    }else{
      const ids=rule.via==='D'?[l.back]:this.tags.get(l.tag)||[];
      for(const id of ids)if(id>=0&&this.effect(id,rule,l))changed=true;
    }
    if(!changed)return false;
    if(!rule.repeat)this.used.add(i);
    if(via!=='W'){
      this.switched.add(i);
      if(rule.repeat)this.buttons.set(i,1);
    }
    return true;
  }
  doorHeight(i){
    const list=this.neighbors[i].map(n=>this.ceils[n]);
    return Math.max(this.floors[i],list.length?Math.min(...list)-4:this.ceils[i]);
  }
  // Determine destinations when activated. Earlier puzzle steps may have
  // changed neighboring heights, flats or the light in the next chamber.
  effect(i,{op,speed,via},line){
    const ns=this.neighbors[i],f=this.floors[i],c=this.ceils[i];
    const lift=this.lifts.get(i),door=this.doors.get(i);
    if(op==='light'||op==='dark'||op==='brightest'||op==='dimmest'||op==='strobe'){
      if(op==='strobe')this.lamp(i,3);
      else{
        this.lamps.delete(i);
        const values=ns.map(n=>this.lights[n]);
        this.lights[i]=op==='light'?255:op==='dark'?35:
          op==='brightest'?Math.max(0,...values):Math.min(this.lights[i],...values);
      }
      return true;
    }
    if(op==='stopLift'||op==='stopCrusher'){
      const active=op==='stopLift'?lift:door;
      if(!active||active.op!==(op==='stopLift'?'cycle':'crusher'))return false;
      active.paused=true;
      return true;
    }
    if(door||lift){
      const active=door||lift;
      if(active.op===op&&active.paused){active.paused=false;return true}
      if(via==='D'&&door?.op==='door'&&op==='door'){
        door.goal=door.goal<=f?this.doorHeight(i):f;
        door.wait=0;
        return true;
      }
      return false;
    }
    const floors=ns.map(n=>this.floors[n]);
    const low=Math.min(f,...floors),high=ns.length?Math.max(...floors):f;
    const next=floors.filter(h=>h>f);
    let goal=f;
    switch(op){
      case 'door':case 'open':case 'close':case 'reopen':
        goal=op==='door'||op==='open'?this.doorHeight(i):f;
        this.doors.set(i,{goal,speed,op,top:op==='reopen'?c:goal,wait:0});
        return true;
      case 'seal':case 'lower':case 'ceiling':case 'crusher':
        goal=op==='seal'?f:op==='ceiling'?Math.max(c,...ns.map(n=>this.ceils[n])):f+8;
        this.doors.set(i,{goal,speed,op,top:c,wait:0});
        return true;
      case 'stairs':{
        const height=speed>35?16:8;
        let k=i,h=f;
        while(k>=0){
          h+=height;
          this.lifts.set(k,{op,speed,goal:h,wait:0});
          let following=-1;
          for(const j of this.edges[k]){
            const {front,back}=this.map.lines[j];
            if(front===k&&back>=0&&this.flats[back]===this.flats[i]&&!this.lifts.has(back)&&!this.doors.has(back)){
              following=back;break;
            }
          }
          k=following;
        }
        return true;
      }
      case 'donut':{
        const ring=ns[0],model=this.neighbors[ring]?.find(k=>k!==i);
        if(model==null||this.lifts.has(ring)||this.doors.has(ring))return false;
        goal=this.floors[model];
        this.lifts.set(ring,{op,speed,goal,wait:0,flat:this.flats[model],fx:0});
        break;
      }
      case 'lift':case 'cycle':
        this.lifts.set(i,{op,speed,goal:low,low,high:op==='lift'?f:Math.max(high,f),wait:0});
        return true;
      case 'next':case 'nextFlat':goal=next.length?Math.min(...next):f;break;
      case 'toRoof':case 'squeeze':goal=Math.min(c,...ns.map(n=>this.ceils[n]))-(op==='squeeze'?8:0);break;
      case 'tower':goal=f+512;break;
      case 'up24':case 'up24Flat':goal=f+24;break;
      case 'up32Flat':goal=f+32;break;
      case 'texture':{
        const heights=this.edges[i].map(j=>this.map.lines[j]).filter(l=>l.back>=0&&l.lowerHeight>0).map(l=>l.lowerHeight);
        if(!heights.length)return false;
        goal=f+Math.min(...heights);
        break;
      }
      case 'lowest':case 'lowestFlat':goal=low;break;
      case 'highest':goal=high;break;
      case 'lip':goal=high+(high===f?0:8);break;
      default:return false;
    }
    const motion={op,speed,goal,wait:0};
    if(op==='lowestFlat'){
      const n=ns.find(n=>this.floors[n]===low);
      if(n!=null){motion.flat=this.flats[n];motion.fx=this.effects[n]}
    }else if(op.endsWith('Flat')){
      this.flats[i]=this.flats[line.front];
      if(op==='nextFlat')this.effects[i]=0;
      if(line.special===59||line.special===93)this.effects[i]=this.effects[line.front];
    }
    this.lifts.set(i,motion);
    return true;
  }
  lamp(i,fx){
    const hi=this.lights[i],lo=Math.min(hi,...this.neighbors[i].map(n=>this.lights[n]));
    this.lamps.set(i,{fx,hi,lo:lo===hi?0:lo,phase:fx===12||fx===13?0:(i*17)%31});
  }
  animate(dt){
    this.clock+=dt;
    if(this.duration>0&&(this.duration-=dt)<=0)this.message='';
    for(const [i,left] of this.buttons){
      if(left>dt)this.buttons.set(i,left-dt);
      else{this.buttons.delete(i);this.switched.delete(i)}
    }
    const tic=Math.floor(this.clock*35);
    for(const [i,{fx,lo,hi,phase}] of this.lamps){
      const t=tic+phase,r=(Math.imul((t>>2)+1,1103515245)>>>16)%16;
      if(fx===8)this.lights[i]=Math.max(lo,hi-Math.abs((t*8)%(2*(hi-lo)||1)-(hi-lo)));
      else if(fx===17)this.lights[i]=Math.min(hi,Math.max(lo+16,hi-(r%4)*16));
      else if(fx===1)this.lights[i]=r>2?hi:lo;
      else this.lights[i]=t%(fx===3||fx===12?40:20)<5?hi:lo;
    }
    const p=this.player;
    for(const [i,d] of this.doors){
      if(d.paused)continue;
      if(d.wait>0){d.wait-=dt;continue}
      const delta=d.goal-this.ceils[i],next=this.ceils[i]+Math.sign(delta)*Math.min(Math.abs(delta),dt*d.speed);
      if(i===p.sector&&next<p.feet+56&&delta<0){
        // Exploration is non-lethal: reopen on obstruction, even in a crusher.
        if(d.op==='door'||d.op==='crusher')d.goal=d.top;
        continue;
      }
      this.ceils[i]=next;
      if(Math.abs(delta)>dt*d.speed)continue;
      if(d.op==='door'&&d.goal>this.floors[i]){d.wait=150/35;d.goal=this.floors[i]}
      else if(d.op==='reopen'){d.wait=30;d.goal=d.top;d.op='open'}
      else if(d.op==='crusher')d.goal=d.goal===d.top?this.floors[i]+8:d.top;
      else this.doors.delete(i);
    }
    for(const [i,a] of this.lifts){
      if(a.paused)continue;
      if(a.wait>0){a.wait-=dt;continue}
      const delta=a.goal-this.floors[i],move=Math.sign(delta)*Math.min(Math.abs(delta),dt*a.speed);
      if(i===p.sector){
        if(this.floors[i]+move+56>this.ceils[i]&&move>0)continue;
        if(p.feet===this.floors[i])p.feet+=move;
      }
      this.floors[i]+=move;
      if(Math.abs(delta)>dt*a.speed)continue;
      if(a.op==='cycle'||(a.op==='lift'&&a.goal===a.low&&a.low!==a.high)){
        a.goal=a.goal===a.low?a.high:a.low;a.wait=3;
      }else{
        if(a.flat!=null){this.flats[i]=a.flat;this.effects[i]=a.fx}
        this.lifts.delete(i);
      }
    }
    this.relayHeights();
  }
  collect(){
    const p=this.player;
    if(this.effects[p.sector]===9&&p.feet===this.floors[p.sector]&&!this.secret.has(p.sector)){
      this.secret.add(p.sector);
      this.say('Secret found');
    }
    for(const item of this.cell(p.x,p.y)?.items||[]){
      const {x,y,sector,type,i}=item;
      if(this.picked.has(i)||Math.abs(p.x-x)>=36||Math.abs(p.y-y)>=36)continue;
      const dz=this.floors[sector]-p.feet;
      if(dz>56||dz< -8)continue;
      // Nearby items in a neighbouring room must stay on their side of
      // the wall until there is a clear path to them.
      if(sector!==p.sector&&this.cell(p.x,p.y).use.some(j=>{
        const l=this.map.lines[j];
        return this.intersect(l,p.x,p.y,x-p.x,y-p.y)<1&&this.blocks(l,p.feet);
      }))continue;
      if(SectorWalk.colors[type]){
        this.keys.add(type);
        this.say(SectorWalk.colors[type]+(type>13?' skull':' keycard'));
      }else if(!this.message||this.message===this.lastPickup){
        // Collections are visit-local. No health, ammo or combat simulation.
        this.lastPickup=SectorWalk.pickups[type]+' collected';
        this.say(this.lastPickup,.92);
      }
      this.picked.add(i);
    }
  }
  move(dx,dy){
    const p=this.player,x=p.x+dx,y=p.y+dy;
    const cell=this.cell(x,y);
    if(!cell)return;
    let events;
    for(const i of cell.lines){
      const l=this.map.lines[i];
      if(this.blocks(l,p.feet)){
        const d=SectorWalk.closest(l,x,y);
        if(d<14*14&&d<SectorWalk.closest(l,p.x,p.y)-1e-6)return;
      }else if(SectorWalk.rules[l.special]?.via==='W'){
        const front=SectorWalk.side(l,p.x,p.y)<=0;
        if(front===(SectorWalk.side(l,x,y)<=0)||(!front&&(l.special===39||l.special===97)))continue;
        const t=this.intersect(l,p.x,p.y,dx,dy);
        if(t<=1)(events??=[]).push([t,i]);
      }
    }
    const s=this.locate(x,y);
    if(s<0||this.floors[s]>p.feet+24||this.ceils[s]-Math.max(p.feet,this.floors[s])<56)return;
    p.x=x;p.y=y;p.sector=s;
    if(events)for(const [,i] of events.sort((a,b)=>a[0]-b[0])){
      this.trigger(i,'W');
      if(this.freeze||this.complete)break;
    }
  }
  step(dt,forward=0,right=0,run=false){
    const p=this.player,n=Math.ceil(dt*200);
    if(!n||this.complete)return;
    const h=dt/n;
    const s=Math.sin(p.yaw),c=Math.cos(p.yaw);
    const speed=(run?560:160)/Math.max(1,Math.hypot(forward,right));
    for(let i=0;i<n&&!this.complete;i++){
      this.animate(h);
      if(this.freeze>0){this.freeze=Math.max(0,this.freeze-h);this.collect();continue}
      // Retain momentum during a run off a ledge. Walking and fine turns
      // remain direct, preserving the precision of the original evaluator.
      const ground=p.feet<=this.floors[p.sector]+.001;
      const blend=ground?(run?1-Math.exp(-16*h):1):1-Math.exp(-2*h);
      p.vx+=((c*forward+s*right)*speed-p.vx)*blend;
      p.vy+=((s*forward-c*right)*speed-p.vy)*blend;
      if(p.vx)this.move(p.vx*h,0);
      if(p.vy&&!this.freeze&&!this.complete)this.move(0,p.vy*h);
      if(this.freeze)break;
      const floor=this.floors[p.sector];
      p.vz-=1225*h;
      p.feet+=p.vz*h;
      if(p.feet<=floor){p.feet=floor;p.vz=0}
      p.z=Math.min(this.ceils[p.sector]-8,p.z+(p.feet+41-p.z)*(1-Math.exp(-16*h)));
      this.collect();
    }
  }
}
