// Depth-tested decoration, access tokens and exploration targets.
// Share the world projection and depth buffer. The icons are camera-aligned
// triangles in world units, so a closed door hides even a bright token.
async function createProps(canvas,map,frames,url){
  const gl=canvas.getContext("webgl2");
  const prog=gl.createProgram();
  const vs=`#version 300 es
  layout(location=0) in vec3 pos;
  layout(location=1) in vec2 uv;
  layout(location=2) in vec2 shade;
  uniform vec3 eye,forward,right,up;
  uniform vec2 lens;
  out vec2 st,light;
  void main(){
    vec3 d=pos-eye;
    float q=dot(forward,d);
    gl_Position=vec4(vec2(dot(d,right),dot(d,up))*lens,1.00024417*q-2.00024417,q);
    st=uv; light=shade;
  }`;
  const fs=`#version 300 es
  precision highp float;
  uniform sampler2D art;
  in vec2 st,light;
  out vec4 pixel;
  void main(){
    if(light.y>0.5){
      vec2 a=abs(st*2.-1.);
      float d=length(a);
      if(d>1. || (d<.75 && d>.4 && min(a.x,a.y)>.08)) discard;
      vec3 col=light.y<1.5?vec3(1.,.25,.07):vec3(1.,.78,.22);
      pixel=vec4(d<.27?vec3(1.,.94,.76):col*light.x,1.);
    }else{
      vec4 c=texture(art,st);
      if(c.a<.5)discard;
      pixel=vec4(c.rgb*light.x,1.);
    }
  }`;
  for(const [type,src] of [[gl.VERTEX_SHADER,vs],[gl.FRAGMENT_SHADER,fs]]){
    const sh=gl.createShader(type);gl.shaderSource(sh,src);gl.compileShader(sh);
    if(!gl.getShaderParameter(sh,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(sh));
    gl.attachShader(prog,sh);gl.deleteShader(sh);
  }
  gl.linkProgram(prog);
  if(!gl.getProgramParameter(prog,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(prog));
  const img=new Image();img.src=url;await img.decode();
  gl.useProgram(prog);
  const u={};
  for(const k of ['lens','eye','right','forward','up','art'])u[k]=gl.getUniformLocation(prog,k);
  const sheet=gl.createTexture();
  gl.activeTexture(gl.TEXTURE5);gl.bindTexture(gl.TEXTURE_2D,sheet);
  gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,gl.RGBA,gl.UNSIGNED_BYTE,img);
  for(const k of [gl.TEXTURE_MAG_FILTER,gl.TEXTURE_MIN_FILTER])gl.texParameteri(gl.TEXTURE_2D,k,gl.NEAREST);
  gl.uniform1i(u.art,5);
  const vao=gl.createVertexArray(),vbo=gl.createBuffer();
  gl.bindVertexArray(vao);gl.bindBuffer(gl.ARRAY_BUFFER,vbo);
  [3,2,2].forEach((size,i)=>{
    gl.enableVertexAttribArray(i);
    gl.vertexAttribPointer(i,size,gl.FLOAT,false,28,[0,12,20][i]);
  });
  const objects=[];
  // Append optional dressing so the index of every saved pickup stays
  // identical to its index in the supplied map.
  map.things.concat(map.decor||[]).forEach(([x,y,angle,type,flags,sector],i)=>{
    if(sector==null||!(flags&2)||(flags&16)||!frames[type]||sector<0)return;
    const key=!!SectorWalk.colors[type],pickup=SectorWalk.items.has(type);
    const lit=key||[34,35,41,42,44,45,46,55,56,57,70,85,86,2028,83,2013,2022,2024,2045].includes(type);
    const hanging=(type>=49&&type<=53)||(type>=59&&type<=63)||(type>=73&&type<=78);
    objects.push({x,y,sector,i,key,lit,pickup,hanging,tiles:frames[type]});
  });
  const buffer=new Float32Array((objects.length+map.things.length+4)*6*7);
  gl.bufferData(gl.ARRAY_BUFFER,buffer.byteLength,gl.DYNAMIC_DRAW);
  function draw(w,now,gloom=true){
    const player=w.player,sn=Math.sin(player.yaw),cs=Math.cos(player.yaw);
    const p=Math.sin(player.pitch),q=Math.cos(player.pitch);
    gl.useProgram(prog);gl.bindVertexArray(vao);gl.bindBuffer(gl.ARRAY_BUFFER,vbo);
    gl.activeTexture(gl.TEXTURE5);gl.bindTexture(gl.TEXTURE_2D,sheet);
    gl.uniform3f(u.eye,player.x,player.y,player.z);
    gl.uniform3f(u.forward,q*cs,q*sn,p);gl.uniform3f(u.right,sn,-cs,0);
    gl.uniform3f(u.up,-p*cs,-p*sn,q);
    const lens=Math.min(1.52,Math.max(1.12,canvas.width/canvas.height));
    const horizontal=lens*canvas.height/canvas.width;
    gl.uniform2f(u.lens,horizontal,lens);
    let at=0;
    function quad(x,y,z,width,height,s0,t0,s1,t1,gain,kind){
      // Reject whole quads outside the camera frustum. Conservatively use
      // the further/nearer endpoint in pitch so tall fixtures never pop.
      const vx=x-player.x,vy=y-player.y,d=vx*cs+vy*sn,h=z+height*.5-player.z;
      const far=q*d+p*h+Math.abs(p)*height*.5;
      if(far<1 || (Math.abs(vx*sn-vy*cs)-width*.5)*horizontal>far ||
         (Math.abs(q*h-p*d)-q*height*.5)*lens>far)return;
      const dx=sn*width*.5,dy=-cs*width*.5;
      function point(n,top){
        buffer[at++]=x+n*dx;buffer[at++]=y+n*dy;buffer[at++]=top?z+height:z;
        buffer[at++]=n<0?s0:s1;buffer[at++]=top?t0:t1;
        buffer[at++]=gain;buffer[at++]=kind;
      }
      point(-1,0);point(1,0);point(1,1);point(-1,0);point(1,1);point(-1,1);
    }
    for(const {x,y,sector,i,key,lit,pickup,hanging,tiles} of objects){
      if(w.picked.has(i)||w.floors[sector]>=w.ceils[sector])continue;
      const [a,b,width,height]=tiles[(Math.floor(now/(key?250:155))+i)%tiles.length];
      const z=hanging?w.ceils[sector]-height:w.floors[sector]+(key?4+2*Math.sin(now*.004):0);
      const level=w.lights[sector];
      let gain=key?1.3:lit?1.13:pickup ? .94+level/1000 : .42+level/310;
      if(!lit){
        const distance=Math.hypot(x-player.x,y-player.y,z+height*.5-player.z);
        if(!pickup)gain/=1+distance*.00065;
        // Match sector.js's smooth black falloff at the prop centre.
        if(gloom&&level<144){
          const t=Math.max(0,Math.min(1,(distance-48)/Math.max(224,368+8*(level-96))));
          gain*=1-Math.min(1,(144-level)/32)*t*t*(3-2*t);
        }
      }
      quad(x,y,z,width,height,a/img.width,b/img.height,(a+width)/img.width,(b+height)/img.height,gain,0);
    }
    for(const t of w.targets)if(!t.hit){
      const r=t.radius;
      quad(t.x,t.y,t.z-r,2*r,2*r,0,0,1,1,.88+.12*Math.sin(now*.006),t.type===68?2:1);
    }
    if(at){
      gl.bufferSubData(gl.ARRAY_BUFFER,0,buffer,0,at);
      gl.drawArrays(gl.TRIANGLES,0,at/7);
    }
  }
  draw.dispose=()=>{gl.deleteTexture(sheet);gl.deleteBuffer(vbo);gl.deleteVertexArray(vao);gl.deleteProgram(prog)};
  return draw;
}
