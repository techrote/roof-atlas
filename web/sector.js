// Player space and geometry both use native map units, with +Z up. Textures
// retain their top-left origin. Heights can move without changing the BSP.
async function createSector(canvas, map, images) {
  const gl = canvas.getContext("webgl2", {alpha:false, antialias:true, depth:true});
  if (!gl) throw new Error("This walk requires WebGL 2.");
  const {materials, sectors, walls, lines} = map;
  const vs = `#version 300 es
  layout(location=0) in vec3 xyz;
  layout(location=1) in vec2 uv;
  layout(location=2) in vec3 face;
  layout(location=3) in vec4 shade;
  uniform vec3 eye, forward, right, up;
  uniform vec2 lens;
  uniform highp sampler2D lightMap;
  uniform bool gloom;
  uniform float scroll;
  out vec3 pos;
  out vec2 st;
  out vec3 norm;
  out vec4 lighting;
  out vec2 haze;
  void main(){
    vec3 v=xyz-eye;
    float q=dot(v,forward);
    // Near and far at one and 8192 map units.
    gl_Position=vec4(vec2(dot(v,right),dot(v,up))*lens,1.00024417*q-2.00024417,q);
    pos=xyz; st=uv; norm=face; lighting=shade;
    lighting.x=texelFetch(lightMap,ivec2(int(shade.x),0),0).r;
    // MAP02: 96 for the culvert, 112 for the lower channel, 128 on
    // transitions, 144+ on the landing and in open rooms. The values are
    // from the moving light table, not a list of hard-coded sector IDs.
    float raw=lighting.x*255.;
    haze.x=gloom?clamp((144.-raw)/32.,0.,1.):0.;
    haze.y=1./max(224.,368.+8.*(raw-96.));
    if(shade.w>=2.){
      st.x+=scroll*(shade.w-2.);
      lighting.w=0.;
    }
  }`;
  const fs = `#version 300 es
  precision highp float;
  in vec3 pos,norm;
  in vec2 st;
  in vec4 lighting;
  in vec2 haze;
  uniform vec3 eye,forward;
  uniform sampler2D paint,bump,orm,spill;
  uniform vec4 extent;
  uniform int material;
  uniform bool pbr;
  out vec4 pixel;
  const float PI=3.14159265;
  float sq(float x){return x*x;}
  // Only the coloured texels of a control emit light. Keep the original
  // switch face, lever and metal surround lit like the rest of the wall.
  vec3 indicators(vec3 shaded,vec3 paint){
    if(material==3){
      float red=smoothstep(.22,.58,paint.r-max(paint.g,paint.b));
      return max(shaded,vec3(.4+.85*paint.r,.095,.045)*red);
    }
    if(material==5 || material==6){
      float red=smoothstep(.15,.4,paint.r-max(paint.g,paint.b));
      // SW2COMM has separate red and green lenses. The exit plate only
      // has one lamp, whose bright centre changes colour when engaged.
      float on=material==5?smoothstep(.048,.14,paint.g-max(paint.r,paint.b)):
                            red*smoothstep(.38,.74,paint.r);
      vec3 lit=vec3(.12,.55+.86*(material==5?paint.g:paint.r),.32);
      return mix(shaded*(1.-.64*red),lit,on);
    }
    if(material==7){
      float tint=max(paint.r,paint.b)-paint.g;
      float lit=smoothstep(.04,.19,tint);
      vec3 panel=paint.r>paint.b?vec3(.56+paint.r,.13,.055):vec3(.11,.45,.57+paint.b);
      return max(shaded,panel*lit);
    }
    return shaded;
  }
  vec3 metalLight(vec3 n,vec3 v,vec3 l,vec3 f0,float rough){
    vec3 h=normalize(v+l);
    float nh=max(0.,dot(n,h)), nv=max(0.001,dot(n,v)), nl=max(0.,dot(n,l));
    float a2=sq(sq(rough)), k=sq(rough+1.)*.125;
    float D=a2/(PI*sq(1.+nh*nh*(a2-1.)));
    float G=nl/(mix(nl,1.,k)*mix(nv,1.,k));
    vec3 f=f0+(1.-f0)*pow(1.-clamp(dot(h,v),0.,1.),5.);
    return min(vec3(.95),f*D*G*.25);
  }
  void main(){
    vec3 dv=eye-pos;
    float distanceToEye=max(length(dv),.001);
    vec3 v=dv/distanceToEye;
    if(material==1){
      // Four repetitions around the horizon. Sample by ray, never by the
      // shape of the floorplan. Suppress the mip seam across the meridian.
      vec2 sky=vec2(atan(-v.y,v.x)*2./PI,clamp(.77+v.z*.98,.01,.99));
      pixel=vec4(textureLod(paint,sky,0.).rgb*1.16,1.);
      return;
    }
    // Retain palette edges on close walls with a screen-width blend.
    vec2 ts=vec2(textureSize(paint,0));
    vec2 uv=st*ts, width=clamp(fwidth(uv),vec2(.25),vec2(1.));
    vec2 center=floor(uv)+.5;
    vec2 paintUV=(center+clamp((uv-center)/width,-.5,.5))/ts;
    vec4 texel=textureGrad(paint,paintUV,dFdx(st),dFdy(st));
    if(texel.a<.44) discard;
    if(!gl_FrontFacing && lighting.w<.5) discard;
    float level=lighting.x;
    float visibility=1.-haze.x*smoothstep(0.,1.,(distanceToEye-48.)*haze.y);
    if(material==2)visibility=max(.72,visibility);
    vec3 N=gl_FrontFacing ? norm : -norm;
    float faceBias=1.+.09*abs(N.y)-.075*abs(N.x);
    if(!pbr){
      vec3 shaded=texel.rgb*faceBias*clamp(.19+level,0.,1.14)*exp2(-distanceToEye*.00085);
      pixel=vec4(indicators(shaded*visibility,texel.rgb),1.);
      return;
    }
    vec3 t=abs(norm.z)>.5?vec3(1.,0.,0.):vec3(-norm.y,norm.x,0.);
    vec3 b=abs(norm.z)>.5?vec3(0.,-1.,0.):vec3(0.,0.,-1.);
    vec3 local=texture(bump,st).xyz*2.-1.;
    vec3 n=normalize(N*local.z+1.85*(t*local.x+b*local.y));
    vec3 masks=texture(orm,st).rgb;
    float ao=mix(.2,1.,masks.r);
    float rough=clamp(masks.g,.24,1.);
    float metal=masks.b;
    vec3 base=texel.rgb*texel.rgb;
    vec3 f0=mix(vec3(.038),base,metal);
    // Soft top light from the sector's own ceiling, plus a short cone
    // from the player. Mask the latter outside the forward hemisphere.
    vec3 key=normalize(vec3(.43,-.38,.81));
    float sky=lighting.y;
    float light=sq(.10+level);
    float nv=max(dot(v,n),0.);
    float edge=lighting.z;
    float foot=abs(N.z)<.5?.72+.28*smoothstep(0.,17.,edge):1.;
    vec3 map=texture(spill,(pos.xy-extent.xy)*extent.zw).rgb;
    float contact=clamp(map.r*.72+(N.z>0.?map.b*.48:0.),0.,.91);
    float cavity=abs(N.z)>.5?1.-contact:1.-map.r*.14;
    ao*=cavity;
    float shine=map.g*max(0.,.56+.44*n.z);
    vec3 ambient=mix(vec3(.82,.91,1.),vec3(1.14,.89,.65),sky);
    vec3 tint=mix(vec3(1.,.90,.72),vec3(1.,.78,.55),sky);
    float beam=smoothstep(.48,.995,dot(-forward,v))/(1.+sq(distanceToEye/175.));
    vec3 direct=tint*max(dot(n,key),0.)*light*1.12+vec3(.84,.93,1.)*beam*nv*.86;
    vec3 diffuse=ambient*(.115+light*.94)*faceBias*foot+direct;
    diffuse+=shine*vec3(.92,1.22,1.06);
    vec3 color=ao*base*diffuse*(1.-.24*metal);
    color+=ao*(metalLight(n,v,key,f0,rough)*light*.72+metalLight(n,v,v,f0,rough)*beam*.58);
    color+=f0*ao*(.045+.18*sq(1.-nv))*(1.-rough);
    if(material==2)color+=base*smoothstep(.45,.96,texel.r+texel.g*.43)*1.5;
    if(material==4)color+=vec3(.004,.02,.08)*(.4+sq(1.-nv));
    float fog=exp2(-distanceToEye*mix(.00134,.00065,sky));
    color=mix(mix(vec3(.0016,.0023,.0032),vec3(.047,.028,.017),sky),color,fog);
    // Shoulder only in the highlights to retain the paint's palette.
    color=color/(1.+.25*color);
    pixel=vec4(indicators(sqrt(max(vec3(0.),color))*visibility,texel.rgb),1.);
  }`;
  const program=gl.createProgram();
  for(const [stage,source] of [[gl.VERTEX_SHADER,vs],[gl.FRAGMENT_SHADER,fs]]){
    const shader=gl.createShader(stage);
    gl.shaderSource(shader,source);
    gl.compileShader(shader);
    if(!gl.getShaderParameter(shader,gl.COMPILE_STATUS))throw new Error(gl.getShaderInfoLog(shader));
    gl.attachShader(program,shader);
    gl.deleteShader(shader);
  }
  gl.linkProgram(program);
  if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw new Error(gl.getProgramInfoLog(program));
  gl.useProgram(program);
  const u={};
  for(const key of ["eye","forward","right","up","lens","material","pbr","scroll","gloom"])
    u[key]=gl.getUniformLocation(program,key);
  const maps=["color","normal","orm"];
  ["paint","bump","orm"].forEach((key,j)=>gl.uniform1i(gl.getUniformLocation(program,key),j));
  // Do not apply browser colour management to tangent vectors or masks.
  gl.pixelStorei(gl.UNPACK_COLORSPACE_CONVERSION_WEBGL,gl.NONE);
  gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL,false);
  const aniso=gl.getExtension("EXT_texture_filter_anisotropic");
  const limit=aniso?Math.min(4,gl.getParameter(aniso.MAX_TEXTURE_MAX_ANISOTROPY_EXT)):1;
  async function upload(path){
    const img=new Image();
    img.src=images[path];
    await img.decode();
    const tex=gl.createTexture();
    gl.bindTexture(gl.TEXTURE_2D,tex);
    gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,gl.RGBA,gl.UNSIGNED_BYTE,img);
    gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.LINEAR_MIPMAP_LINEAR);
    gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,gl.LINEAR);
    if(aniso)gl.texParameterf(gl.TEXTURE_2D,aniso.TEXTURE_MAX_ANISOTROPY_EXT,limit);
    gl.generateMipmap(gl.TEXTURE_2D);
    return tex;
  }
  const textures=[];
  // Shared campaign materials keep their global IDs. Only upload images
  // used by this level, including animation and activated switch frames.
  const used=map.used??materials.map((_,i)=>i);
  for(let first=0;first<used.length;first+=8){
    await Promise.all(used.slice(first,first+8).map(async id=>{
      textures[id]=await Promise.all(maps.map(k=>upload(materials[id][k])));
    }));
  }
  const kinds=materials.map(({name},i)=>i===map.sky?1:
    name==='SW2COMM'?5:name==='SW2EXIT'?6:/^DOOR(RED|BLU)/.test(name)?7:
    /LITE|EXITSIGN/.test(name)?2:/^SW[12]/.test(name)?3:/^FWATER/.test(name)?4:0);

  // Bake contacts from the actual linedefs once. The first channel
  // darkens floor and ceiling junctions, the second carries diffuse lamp
  // spill, the third is the narrow band at a change in floor height.
  // Moving sectors are excluded from static step shadows.
  const points=lines.flatMap(l=>[l.a,l.b]);
  const xs=points.map(p=>p[0]),ys=points.map(p=>p[1]);
  const minX=Math.min(...xs)-48,minY=Math.min(...ys)-48;
  const surface=document.createElement("canvas"),scale=.25;
  surface.width=Math.ceil((Math.max(...xs)-minX+48)*scale);
  surface.height=Math.ceil((Math.max(...ys)-minY+48)*scale);
  const ctx=surface.getContext("2d");
  ctx.fillStyle="black";ctx.fillRect(0,0,surface.width,surface.height);
  ctx.setTransform(scale,0,0,scale,-minX*scale,-minY*scale);
  ctx.globalCompositeOperation="lighter";
  ctx.lineCap="round";
  function glow(a,b,r,color){
    ctx.strokeStyle=color;
    ctx.lineWidth=r;
    ctx.beginPath();ctx.moveTo(...a);ctx.lineTo(...b);ctx.stroke();
  }
  for(const {a,b,front,back} of lines){
    const left=sectors[front],right=sectors[back];
    if(!right){
      for(const r of [10,18,34,60,98])glow(a,b,r,"#320000");
    }else if(left.floorTarget==null && right.floorTarget==null && left.floor!==right.floor){
      for(const r of [6,12,24])glow(a,b,r,"#000051");
    }
  }
  function fixture(x,y,r){
    const light=ctx.createRadialGradient(x,y,0,x,y,r);
    light.addColorStop(0,"#009f00");light.addColorStop(.4,"#004500");
    light.addColorStop(1,"#000000");
    ctx.fillStyle=light;ctx.fillRect(x-r,y-r,r*2,r*2);
  }
  for(const w of walls){
    const name=materials[w.tex].name;
    if(/LITE|SW1|SW2/.test(name))
      fixture((w.a[0]+w.b[0])/2,(w.a[1]+w.b[1])/2,124);
  }
  for(const s of sectors){
    if(!/LITE/.test(materials[s.top].name))continue;
    for(const [a,b,c,d,e,f] of s.tris)
      fixture((a+c+e)/3,(b+d+f)/3,142);
  }
  gl.uniform4f(gl.getUniformLocation(program,"extent"),minX,minY,
               scale/surface.width,scale/surface.height);
  gl.uniform1i(gl.getUniformLocation(program,"spill"),3);
  gl.activeTexture(gl.TEXTURE3);
  const mask=gl.createTexture();
  gl.bindTexture(gl.TEXTURE_2D,mask);
  gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,gl.RGBA,gl.UNSIGNED_BYTE,surface);
  gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.LINEAR_MIPMAP_LINEAR);
  gl.generateMipmap(gl.TEXTURE_2D);

  // One interleaved buffer sorted by material. Its world geometry remains
  // resident through camera motion. Doors, lifts and switches invalidate it.
  const vao=gl.createVertexArray();
  gl.bindVertexArray(vao);
  const buffer=gl.createBuffer();
  gl.bindBuffer(gl.ARRAY_BUFFER,buffer);
  const stride=12;
  let offset=0;
  [3,2,3,4].forEach((count,index)=>{
    gl.enableVertexAttribArray(index);
    gl.vertexAttribPointer(index,count,gl.FLOAT,false,stride*4,offset*4);
    offset+=count;
  });
  let runs=[], lastKey=null;
  // Light pulses and switches update a single row of intensities instead
  // of rebuilding every vertex in a sector on each flicker.
  const ambient=new Uint8Array(sectors.length);
  const lightMap=gl.createTexture();
  gl.uniform1i(gl.getUniformLocation(program,"lightMap"),4);
  gl.activeTexture(gl.TEXTURE4);
  gl.bindTexture(gl.TEXTURE_2D,lightMap);
  gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.NEAREST);
  gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,gl.NEAREST);
  gl.texImage2D(gl.TEXTURE_2D,0,gl.R8,sectors.length,1,0,gl.RED,gl.UNSIGNED_BYTE,null);
  const sky=sectors.map(s=>s.top===map.sky?1:0);
  function build(ceils,floors,switched,flats){
    const groups=materials.map(()=>[]);
    sectors.forEach((s,i)=>{
      if(floors[i]>=ceils[i])return;
      for(const top of [false,true]){
        const z=top?ceils[i]:floors[i];
        const data=groups[top?s.top:(flats?.[i]??s.flat)];
        for(const tri of s.tris){
          for(let j=0;j<3;j++){
            const k=top?4-2*j:2*j;
            const x=tri[k],y=tri[k+1];
            data.push(x,y,z,x/64,-y/64,0,0,top?-1:1,i,sky[i],0,0);
          }
        }
      }
    });
    function wall(w,id,lo,hi,two=false){
      if(hi<=lo)return;
      const mat=materials[id], data=groups[id];
      const [x,y]=w.a, [X,Y]=w.b, i=w.sector;
      const length=Math.hypot(X-x,Y-y);
      if(!length)return;
      const j=w.follow,k=w.floorFollow;
      let ref=w.ref+w.offset[1];
      if(j>=0)ref+=ceils[j]-sectors[j].ceil;
      if(k>=0)ref+=floors[k]-sectors[k].floor;
      if(two){
        // The near side of a masked wall can change as a lift passes.
        ref=w.offset[1]+(k>=0?Math.max(floors[i],floors[w.other])+mat.h:
                                  Math.min(ceils[i],ceils[w.other]));
        hi=Math.min(hi,ref);
        lo=Math.max(lo,ref-mat.h);
        if(hi<=lo)return;
      }
      const mode=two?1:lines[w.line]?.special===48?2+1/mat.w:0;
      function vertex(right,z){
        data.push(right?X:x,right?Y:y,z,
          (w.offset[0]+(right?length:0))/mat.w,(ref-z)/mat.h,
          (Y-y)/length,(x-X)/length,0,i,sky[i],z-floors[i],mode);
      }
      vertex(false,lo);vertex(true,lo);vertex(true,hi);
      vertex(false,lo);vertex(true,hi);vertex(false,hi);
    }
    for(const w of walls){
      const i=w.sector,j=w.other;
      if(floors[i]>=ceils[i])continue;
      const id=w.alternate!=null&&switched.has(w.line)?w.alternate:w.tex;
      if(j<0)wall(w,id,floors[i],ceils[i]);
      else if(w.part==="upper")wall(w,id,Math.max(floors[i],ceils[j]),ceils[i]);
      else if(w.part==="lower")wall(w,id,floors[i],Math.min(ceils[i],floors[j]));
      else wall(w,id,Math.max(floors[i],floors[j]),Math.min(ceils[i],ceils[j]),true);
    }
    // Join unlike sky ceiling heights with the same infinite ray sample.
    for(const line of lines){
      const i=line.front,j=line.back;
      if(j<0||!sky[i]||!sky[j]||ceils[i]===ceils[j])continue;
      const high=ceils[i]>ceils[j];
      const face={sector:high?i:j, a:high?line.a:line.b, b:high?line.b:line.a,
                  offset:[0,0], ref:0, follow:-1, floorFollow:-1};
      wall(face,map.sky,Math.min(ceils[i],ceils[j]),Math.max(ceils[i],ceils[j]));
    }
    const stream=new Float32Array(groups.reduce((n,g)=>n+g.length,0));
    runs=[];
    let at=0;
    groups.forEach((g,id)=>{
      if(!g.length)return;
      stream.set(g,at);
      runs.push([id,at/stride,g.length/stride]);
      at+=g.length;
    });
    gl.bindBuffer(gl.ARRAY_BUFFER,buffer);
    gl.bufferData(gl.ARRAY_BUFFER,stream,gl.DYNAMIC_DRAW);
  }
  gl.enable(gl.DEPTH_TEST);
  gl.clearColor(.026,.032,.042,1);
  function draw(player,ceils,floors,switched,pbr=true,walk,gloom=true){
    gl.useProgram(program);
    gl.bindVertexArray(vao);
    gl.disable(gl.BLEND);
    gl.disable(gl.CULL_FACE);
    gl.enable(gl.DEPTH_TEST);
    gl.depthMask(true);
    gl.depthFunc(gl.LESS);
    gl.activeTexture(gl.TEXTURE3);
    gl.bindTexture(gl.TEXTURE_2D,mask);
    gl.activeTexture(gl.TEXTURE4);
    gl.bindTexture(gl.TEXTURE_2D,lightMap);
    for(let i=0;i<sectors.length;i++)
      ambient[i]=Math.max(0,Math.min(255,walk?.lights?.[i]??sectors[i].light));
    gl.texSubImage2D(gl.TEXTURE_2D,0,0,0,sectors.length,1,gl.RED,gl.UNSIGNED_BYTE,ambient);
    const key=[ceils.join(),floors.join(),Array.from(switched).join(),walk?.flats?.join()].join("|");
    if(key!==lastKey){build(ceils,floors,switched,walk?.flats);lastKey=key;}
    gl.viewport(0,0,canvas.width,canvas.height);
    gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);
    const sn=Math.sin(player.yaw),cs=Math.cos(player.yaw);
    const p=Math.sin(player.pitch),q=Math.cos(player.pitch);
    gl.uniform3f(u.eye,player.x,player.y,player.z);
    gl.uniform3f(u.forward,q*cs,q*sn,p);
    gl.uniform3f(u.right,sn,-cs,0);
    gl.uniform3f(u.up,-p*cs,-p*sn,q);
    const lens=Math.min(1.52,Math.max(1.12,canvas.width/canvas.height));
    gl.uniform2f(u.lens,lens*canvas.height/canvas.width,lens);
    gl.uniform1i(u.pbr,pbr?1:0);
    gl.uniform1i(u.gloom,gloom?1:0);
    const tic=performance.now()*.035;
    gl.uniform1f(u.scroll,tic%2048);
    const frame=Math.floor(tic/8);
    for(const [base,first,n] of runs){
      const cycle=materials[base].frames;
      const id=cycle?cycle[frame%cycle.length]:base;
      gl.uniform1i(u.material,kinds[id]);
      textures[id].forEach((tex,i)=>{
        gl.activeTexture(gl.TEXTURE0+i);
        gl.bindTexture(gl.TEXTURE_2D,tex);
      });
      gl.drawArrays(gl.TRIANGLES,first,n);
    }
  }
  draw.dispose=()=>{
    gl.bindVertexArray(null);
    gl.useProgram(null);
    gl.deleteVertexArray(vao);
    gl.deleteBuffer(buffer);
    gl.deleteTexture(mask);
    gl.deleteTexture(lightMap);
    for(const id of used)textures[id].forEach(t=>gl.deleteTexture(t));
    gl.deleteProgram(program);
  };
  return draw;
}
