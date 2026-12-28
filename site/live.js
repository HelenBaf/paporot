/* Живые кадры: картинка + карта глубины в WebGL. Движение взгляда, рябь на воде, туман, светлячки, огонь.
   Без WebGL или при просьбе уменьшить движение остаётся обычная фотография. */
const Live=(()=>{
const VS='attribute vec2 p;varying vec2 v;void main(){v=p*.5+.5;gl_Position=vec4(p,0.,1.);}';
const FS=`precision highp float;varying vec2 v;uniform sampler2D c,d;uniform vec2 res,img,look;uniform float t,px,water,mist,flies,fire;
float h(vec2 p){p=fract(p*vec2(123.34,456.21));p+=dot(p,p+45.32);return fract(p.x*p.y);}
float n(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h(i),h(i+vec2(1,0)),f.x),mix(h(i+vec2(0,1)),h(i+1.),f.x),f.y);}
float fb(vec2 p){float s=0.,a=.5;for(int i=0;i<4;i++){s+=a*n(p);p=p*2.03+7.1;a*=.5;}return s;}
void main(){float ra=res.x/res.y,ia=img.x/img.y;vec2 s=ra>ia?vec2(1.,ia/ra):vec2(ra/ia,1.);
 s*=.945-.012*sin(t*.11);vec2 u=(v-.5)*s+.5;u.x+=(px-.5)*(1.-s.x);u.y=1.-u.y;
 float z=texture2D(d,u).r;for(int i=0;i<3;i++){vec2 q=u-look*(z-.25);z=mix(z,texture2D(d,q).r,.6);}
 u-=look*(z-.25);
 if(water>0.&&u.y>water){float k=u.y-water,far=1.-smoothstep(.18,.34,z);vec2 w=vec2(u.x*26./(k*9.+.6),7./(k+.035));float r=n(w+vec2(t*.35,t*.9))+n(w*1.9-vec2(t*.5,-t*.7))-1.;u.x+=r*.0045*far*smoothstep(0.,.05,k);u.y+=r*.006*far*smoothstep(0.,.05,k);}
 if(fire>0.){float k=smoothstep(.13,.0,abs(u.x-.5))*smoothstep(.75,.55,u.y)*smoothstep(.1,.3,u.y);u.x+=(n(vec2(u.y*9.+t*3.2,t*.9))-.5)*.022*k;u.y+=(n(vec2(u.x*14.,u.y*6.+t*3.6))-.5)*.03*k;}
 vec3 o=texture2D(c,u).rgb;float lum=dot(o,vec3(.3,.6,.1));
 float warm=smoothstep(.12,.45,o.r-o.b);o*=1.+warm*(fire>0.?.16:.07)*(n(vec2(t*4.,3.))+.5*n(vec2(t*9.,8.))-.75);
 vec2 a=vec2((u.x-.5)*ia,u.y);float f=fb(a*vec2(2.2,5.5)+vec2(t*.035,0.))*fb(a*vec2(3.4,7.)-vec2(t*.022,t*.006)+9.);
 float band=smoothstep(.25,.62,u.y)*(1.-smoothstep(.7,1.,u.y));o+=mist*band*(1.-z)*smoothstep(.12,.42,f)*mix(vec3(.10,.15,.20),o*.9+.03,.6);
 if(flies>0.)for(int i=0;i<16;i++){float k=float(i),q=h(vec2(k,3.7)),y=.52+.4*h(vec2(k,9.1));vec2 p=vec2((h(vec2(k,1.3))-.5)*min(ia,ra)*1.05,y)+vec2(sin(t*.23*(1.+q)+k*2.),sin(t*.31+k*5.)*.6)*.05;float e=length(a-look*vec2(1.6,1.)*(.3+q)-p),b=pow(max(0.,sin(t*(.5+q*.6)+k*1.7)),2.);o+=flies*b*(vec3(1.,.85,.35)*.000016/(e*e+.000012)*(.35+q)+vec3(.5,.6,.1)*.05*exp(-e*42.));}
 gl_FragColor=vec4(o+(h(v*res+t)-.5)*.012,1.);}`;
const still=matchMedia('(prefers-reduced-motion:reduce)').matches,load=s=>new Promise((y,n)=>{const i=new Image;i.onload=()=>y(i);i.onerror=n;i.src=s});
let look=[0,0],aim=[0,0];
addEventListener('pointermove',e=>{if(e.pointerType==='mouse')aim=[e.clientX/innerWidth-.5,e.clientY/innerHeight-.5]});
/* один WebGL на весь сайт: кадры рисуются по очереди и копируются в свои canvas, поэтому телефон не упирается в лимит */
let G=null,P,U,gc,q=Math.min(devicePixelRatio||1,1.5),slow=0,last=0,on=false,dead=still;const items=new Map();
const init=()=>{gc=document.createElement('canvas');const g=gc.getContext('webgl',{alpha:false,antialias:false,preserveDrawingBuffer:true});if(!g)throw Error('no webgl');
 const sh=(k,s)=>{const x=g.createShader(k);g.shaderSource(x,s);g.compileShader(x);if(!g.getShaderParameter(x,g.COMPILE_STATUS))throw Error(g.getShaderInfoLog(x));return x};P=g.createProgram();g.attachShader(P,sh(g.VERTEX_SHADER,VS));g.attachShader(P,sh(g.FRAGMENT_SHADER,FS));g.linkProgram(P);if(!g.getProgramParameter(P,g.LINK_STATUS))throw Error('link');g.useProgram(P);
 g.bindBuffer(g.ARRAY_BUFFER,g.createBuffer());g.bufferData(g.ARRAY_BUFFER,new Float32Array([-1,-1,3,-1,-1,3]),g.STATIC_DRAW);const L=g.getAttribLocation(P,'p');g.enableVertexAttribArray(L);g.vertexAttribPointer(L,2,g.FLOAT,false,0,0);
 U=Object.fromEntries(['c','d','res','img','look','t','px','water','mist','flies','fire'].map(k=>[k,g.getUniformLocation(P,k)]));g.uniform1i(U.c,0);g.uniform1i(U.d,1);
 gc.addEventListener('webglcontextlost',()=>{dead=true;for(const s of items.values())s.cv.remove()});return g};
const tex=x=>{const g=G,t=g.createTexture();g.bindTexture(g.TEXTURE_2D,t);g.texImage2D(g.TEXTURE_2D,0,g.RGB,g.RGB,g.UNSIGNED_BYTE,x);for(const[k,v]of[[g.TEXTURE_WRAP_S,g.CLAMP_TO_EDGE],[g.TEXTURE_WRAP_T,g.CLAMP_TO_EDGE],[g.TEXTURE_MIN_FILTER,g.LINEAR],[g.TEXTURE_MAG_FILTER,g.LINEAR]])g.texParameteri(g.TEXTURE_2D,k,v);return t};
const frame=ms=>{const vis=[...items.values()].filter(s=>s.vis);if(dead||!vis.length||document.hidden){on=false;return}requestAnimationFrame(frame);const dt=ms-last;if(dt<30)return;last=ms;if(dt>65&&dt<400){if(++slow>14&&q>.6){q*=.75;slow=0}}else if(slow>0)slow-=.2;
 const g=G,t=ms/1000;look[0]+=(aim[0]-look[0])*.04;look[1]+=(aim[1]-look[1])*.04;
 for(const s of vis){const r=s.box.getBoundingClientRect(),w=Math.round(r.width*q),h=Math.round(r.height*q);if(!w||!h)continue;if(gc.width!==w||gc.height!==h){gc.width=w;gc.height=h}g.viewport(0,0,w,h);if(s.cv.width!==w||s.cv.height!==h){s.cv.width=w;s.cv.height=h}
  g.activeTexture(g.TEXTURE0);g.bindTexture(g.TEXTURE_2D,s.c);g.activeTexture(g.TEXTURE1);g.bindTexture(g.TEXTURE_2D,s.d);const o=s.o;g.uniform2f(U.img,s.w,s.h);g.uniform1f(U.water,(s.h>s.w?o.waterP:o.water)||0);g.uniform1f(U.mist,o.mist??1);g.uniform1f(U.flies,o.flies??1);g.uniform1f(U.fire,o.fire??0);const px=s.h>s.w?.5:o.px??.5;g.uniform1f(U.px,px);
  const sc=Math.max(-1,Math.min(1,(r.top+r.height/2-innerHeight/2)/innerHeight));g.uniform1f(U.t,t%2000);g.uniform2f(U.res,w,h);const lx=look[0]*.05+Math.sin(t*.17)*.010,ly=look[1]*.02+sc*.022+Math.sin(t*.13)*.003;g.uniform2f(U.look,lx,ly);g.drawArrays(g.TRIANGLES,0,3);s.x.drawImage(gc,0,0);
  /* те же координаты, что в шейдере: магия держится за кадр */
  const ra=w/h,ia=s.w/s.h,zm=.945-.012*Math.sin((t%2000)*.11),sx=(ra>ia?1:ra/ia)*zm,sy=(ra>ia?ia/ra:1)*zm;
  Magic.draw(s.x,s.box.dataset.live,(x,y)=>[((x-.5-(px-.5)*(1-sx)+lx*.05)/sx+.5)*w,((y-.5+ly*.05)/sy+.5)*h],h/sy,w,h,t,s.box,s.h>s.w);if(!s.in){s.in=true;s.cv.classList.add('in')}}};
const wake=()=>{if(!on&&!dead){on=true;last=0;requestAnimationFrame(frame)}};document.addEventListener('visibilitychange',wake);
const io=new IntersectionObserver(es=>{for(const e of es){const s=items.get(e.target);if(s)s.vis=e.isIntersecting}wake()});
/* box: элемент с <img>; o: water (доля высоты, где начинается вода), mist, flies, fire */
return async(box,o={})=>{if(dead||items.has(box))return;try{const im=box.querySelector('img');if(!im.currentSrc)await new Promise(y=>{im.onload=im.onerror=y});const src=im.currentSrc||im.src,[c,d]=await Promise.all([load(src),load(src.replace('.jpg','-d.jpg'))]);G??=init();const cv=document.createElement('canvas');cv.setAttribute('aria-hidden','true');items.set(box,{box,o,cv,x:cv.getContext('2d',{alpha:false}),c:tex(c),d:tex(d),w:c.width,h:c.height,vis:false});box.append(cv);io.observe(box)}catch(e){console.warn('live',e.message||e)}}})();
