/* Магия поверх живых кадров: рунные круги, духи, искры, летающие карты, отклик на касание.
   Координаты в долях кадра: x от левого края, y от верхнего. Размеры в долях высоты кадра. */
const Magic=(()=>{
const TAU=Math.PI*2,mk=(w,h=w)=>{const c=document.createElement('canvas');c.width=w;c.height=h;return c};
/* руны старшего футарка штрихами: 0..1 */
const RUNES=['.3,0 .3,1|.3,.1 .75,0|.3,.4 .75,.25','.25,1 .25,0 .75,.35 .75,1','.35,0 .35,1|.35,.25 .7,.5 .35,.75','.4,0 .4,1|.4,0 .8,.25|.4,.3 .8,.55','.25,1 .25,0 .7,.22 .3,.48 .75,1','.7,.1 .3,.5 .7,.9','.2,0 .8,1|.8,0 .2,1','.25,0 .25,1|.75,0 .75,1|.25,.35 .75,.65','.5,0 .5,1|.25,.35 .75,.65','.5,0 .5,1|.5,0 .2,.3|.5,0 .8,.3','.5,0 .5,1|.5,.4 .15,0|.5,.4 .85,0','.2,1 .2,0 .5,.35 .8,0 .8,1','.5,0 .85,.35 .5,.7 .15,.35 .5,0|.5,.7 .15,1|.5,.7 .85,1','.2,0 .2,1|.8,0 .8,1|.2,0 .8,1|.8,0 .2,1'];
const rune=(g,k,x,y,w,h)=>{g.beginPath();for(const l of RUNES[k%RUNES.length].split('|'))l.split(' ').forEach((p,i)=>{const[a,b]=p.split(',');g[i?'lineTo':'moveTo'](x+(a-.5)*w,y+(b-.5)*h)});g.stroke()};
const cache={},glowStroke=(g,c,b)=>{g.strokeStyle=c;g.shadowColor=c;g.shadowBlur=b;g.lineCap=g.lineJoin='round'};
/* печать: внешнее кольцо с рунами и внутренняя звезда крутятся навстречу */
const seal=(part,c)=>cache[part+c]??=(()=>{const s=640,cv=mk(s),g=cv.getContext('2d');g.translate(s/2,s/2);glowStroke(g,c,14);const ring=(r,w)=>{g.lineWidth=w;g.beginPath();g.arc(0,0,r,0,TAU);g.stroke()};
 if(part==='o'){ring(300,3);ring(290,1.5);ring(232,2.5);for(let i=0;i<24;i++){g.save();g.rotate(i*TAU/24);g.lineWidth=3.2;rune(g,i*5+3,0,-261,20,34);g.rotate(TAU/48);g.lineWidth=1.5;g.beginPath();g.moveTo(0,-290);g.lineTo(0,-282);g.stroke();g.restore()}}
 else{ring(222,1.5);for(const st of[3,2]){g.lineWidth=st===3?2.6:1.2;g.beginPath();for(let i=0;i<=7;i++){const a=i*st*TAU/7-TAU/4;g[i?'lineTo':'moveTo'](Math.cos(a)*216,Math.sin(a)*216)}g.stroke()}ring(96,2);ring(86,1);for(let i=0;i<7;i++){const a=i*TAU/7-TAU/4;g.lineWidth=2;g.beginPath();g.arc(Math.cos(a)*216,Math.sin(a)*216,11,0,TAU);g.stroke()}g.lineWidth=5;rune(g,9,0,0,62,104)}return cv})();
const dot=c=>cache['d'+c]??=(()=>{const cv=mk(96),g=cv.getContext('2d'),q=g.createRadialGradient(48,48,0,48,48,48);q.addColorStop(0,'#fff');q.addColorStop(.09,c);q.addColorStop(.3,c+'55');q.addColorStop(1,c+'00');g.fillStyle=q;g.fillRect(0,0,96,96);return cv})();
const sign=(k,c)=>cache['r'+k+c]??=(()=>{const cv=mk(72,96),g=cv.getContext('2d');glowStroke(g,c,13);g.lineWidth=4.5;rune(g,k,36,48,32,58);rune(g,k,36,48,32,58);return cv})();
const card=k=>cache['c'+k]??=(()=>{const cv=mk(120,184),g=cv.getContext('2d');g.fillStyle='#1c1030';glowStroke(g,'#ffd98a',12);g.beginPath();g.roundRect(16,16,88,152,9);g.fill();g.lineWidth=3;g.stroke();g.lineWidth=1;g.strokeRect(24,24,72,136);g.lineWidth=2.5;g.beginPath();g.arc(60,92,25,0,TAU);g.stroke();g.lineWidth=4;rune(g,k,60,92,22,34);return cv})();
const T='#5fe9ff',V='#b48cff',A='#ffc766',N='#8dffb0',H=Math.sin,R=i=>{const x=Math.sin(i*127.1+11.7)*43758.5453;return x-Math.floor(x)};
const api=(g,P,S,t)=>{const at=(c,x,y,w,h,a)=>{if(a<=.004)return;g.globalAlpha=Math.min(1,a);g.drawImage(c,x-w/2,y-h/2,w,h)},o={t,
 glow(x,y,r,c,a){const[X,Y]=P(x,y);at(dot(c),X,Y,r*S*2,r*S*2,a)},
 /* k: наклон круга, 1 — лицом к нам, 0.2 — лежит на земле */
 seal(x,y,r,k,c,a,v=1,ring=0){const[X,Y]=P(x,y);for(const[p,w]of[['o',.05],['i',-.085]]){if(ring&&p==='i')continue;g.save();g.translate(X,Y);g.scale(1,k);g.rotate(t*w*v);at(seal(p,c),0,0,r*S*2.13,r*S*2.13,a);g.restore()}},
 rune(x,y,h,k,c,a){const[X,Y]=P(x,y);at(sign(k%14,c),X,Y,h*S*.75,h*S,a)},
 card(x,y,h,k,a,w){const[X,Y]=P(x,y);g.save();g.translate(X,Y);g.rotate(H(t*.7+k)*.12);g.scale(w,1);g.globalCompositeOperation='source-over';at(card(k),0,0,h*S*.65,h*S,a);g.restore()},
 /* духи: огонёк с хвостом */
 wisps(n,x,y,w,h,c,sp=1){for(let i=0;i<n;i++)for(let j=0;j<11;j++){const q=t*sp*(.16+.1*R(i))-j*.045+i*9,b=(.55+.45*H(t*.9+i*2.3))*(1-j/11);o.glow(x+w*(H(q*1.7+i)*.6+H(q*.9+i*4)*.4),y+h*(H(q*1.3+i*2)*.6+Math.cos(q*2.1+i)*.4),(.03-.0021*j)*(.7+.6*R(i+5)),c,b*(j?.38:.95))}},
 /* поток вверх: искры или руны */
 rise(n,x,y,w,h,c,s,runes,sp=1){for(let i=0;i<n;i++){const u=(t*sp*(.05+.05*R(i))+R(i+3))%1,e=Math.min(1,u*7)*(1-u)**1.2,X=x+(R(i+8)-.5)*w*(.45+u)+H(t*1.1+i)*.012,Y=y-h*u;runes?o.rune(X,Y,s*(.7+.6*R(i+2)),i,c,e):o.glow(X,Y,s*(.5+R(i)),c,e*(.7+.3*H(t*9+i*5)))}}};return o};
const breathe=(t,s=1,p=0)=>.72+.28*H(t*s+p);
/* сцены */
const SC={
hero(m,p){const t=m.t,[mx,my,mr]=p?[.515,.25,.045]:[.65,.172,.089],[ox,oy]=p?[.587,.569]:[.752,.692];m.seal(mx,my,mr*(p?2:1.7),1,T,.7*breathe(t,.6),1,1);m.glow(ox,oy,.10*breathe(t,2.1),T,.75);m.seal(p?.53:.70,p?.672:.90,p?.12:.22,.2,T,.75*breathe(t,.9),1.6);m.rise(p?6:10,p?.53:.70,p?.67:.89,p?.24:.2,.24,T,.026,1);m.wisps(p?4:6,p?.5:.42,.60,p?.42:.34,.07,V);m.wisps(2,p?.36:.4,.62,.14,.04,T,.8)},
start(m){const t=m.t;m.seal(.5,.50,.17,1,N,.8*breathe(t,.8));m.glow(.5,.50,.2,N,.3*breathe(t,.8));m.rise(16,.5,.84,.2,.55,'#fff0b0',.03,1,.8);m.wisps(5,.5,.62,.13,.10,N)},
moon(m){const t=m.t;m.seal(.412,.262,.215,1,V,.8*breathe(t,.5),1,1);for(let i=0;i<8;i++){const a=i*TAU/8+t*.06;m.glow(.412+Math.cos(a)*.262/1.778,.262+H(a)*.262,.022,'#cfe4ff',.8*breathe(t,1.2,i))}m.wisps(6,.42,.76,.22,.08,T);m.rise(12,.42,.92,.4,.4,V,.03,1,.7)},
card(m){const t=m.t,L=[];for(let i=0;i<7;i++){const a=t*.32+i*TAU/7;L.push([H(a),Math.cos(a),i])}m.glow(.505,.31,.26,V,.32*breathe(t,.9));for(const[s,c,i]of L.sort((a,b)=>a[1]-b[1]))m.card(.505+s*.115,.235+c*.045+H(t*1.1+i)*.012,.125+c*.03,i*2,.55+.4*(c*.5+.5),.35+.65*Math.abs(H(t*.32+i*TAU/7+1.57)));m.seal(.505,.80,.30,.17,V,.7*breathe(t,.7),1.4);m.rise(16,.505,.78,.24,.5,A,.017,0,1.4);m.wisps(3,.5,.6,.15,.12,V)},
meditation(m){const t=m.t;m.seal(.50,.85,.23,.24,T,.95*breathe(t,.63));for(let i=0;i<4;i++){const u=(t*.09+i/4)%1;m.ring?.(.5,.85,.05+.42*u,.22,T,(1-u)*.6)}m.glow(.50,.80,.09*breathe(t,.63),T,.9);m.rise(14,.5,.84,.2,.42,T,.026,1,.7);m.wisps(5,.48,.62,.2,.08,V)},
rituals(m){const t=m.t;m.seal(.5,.80,.50,.2,A,.85*breathe(t,1.1),1.5);m.rise(46,.5,.72,.16,.68,'#ff9a3c',.011,0,3.2);m.rise(9,.5,.5,.2,.45,A,.05,1,1.2);m.glow(.35,.285,.08*breathe(t,2),T,.75);m.glow(.577,.285,.08*breathe(t,2.3,1),T,.75);m.wisps(4,.5,.4,.26,.12,'#ff7a5c',1.3)},
herbs(m){const t=m.t;m.seal(.5,.71,.27,.3,N,.7*breathe(t,.8));m.glow(.5,.57,.10*breathe(t,1.2),N,.55);m.rise(20,.5,.56,.10,.42,N,.03,1,1.1);m.rise(16,.5,.57,.12,.4,A,.008,0,1.8);m.glow(.67,.70,.15*breathe(t,.9,1),V,.6);m.glow(.785,.79,.07*breathe(t,1.3,2),T,.5);m.glow(.373,.65,.06*breathe(t,1.1,3),T,.5);m.wisps(3,.55,.45,.26,.12,N)},
market(m){const t=m.t;m.seal(.535,.70,.25,.3,V,.7*breathe(t,.7));m.glow(.47,.60,.11*breathe(t,.9),V,.6);m.glow(.545,.62,.08*breathe(t,1.2,1),T,.6);m.glow(.595,.62,.07*breathe(t,1.1,2),A,.55);m.rise(16,.535,.60,.2,.46,V,.028,1,1.1);m.rise(22,.5,.7,.6,.55,A,.009,0,1.5);for(let i=0;i<7;i++)m.rune(.70+i*.026,.67-.05*H(i/6*Math.PI)+H(t*1.2+i)*.008,.04,i*2,A,.55*breathe(t,1.3,i));m.wisps(3,.5,.42,.3,.1,V)},
library(m){const t=m.t;m.glow(.41,.71,.18,A,.5*breathe(t,1.1));m.rise(30,.41,.72,.16,.62,A,.048,1,1.3);m.seal(.41,.34,.17,1,A,.55*breathe(t,.7));m.rise(16,.41,.72,.2,.5,'#fff0b0',.01,0,2)},
masters(m){const t=m.t;m.glow(.188,.285,.15*breathe(t,1.7),T,.7);m.glow(.446,.21,.17*breathe(t,1.5,1),V,.75);m.glow(.655,.335,.14*breathe(t,1.8,2),A,.65);m.rise(7,.188,.30,.10,.26,T,.034,1,1.1);m.rise(9,.446,.24,.11,.24,V,.038,1,1.1);m.rise(7,.655,.34,.10,.28,A,.034,1,1.1);m.seal(.47,.93,.52,.15,V,.7*breathe(t,.7),1.3);m.wisps(2,.25,.6,.12,.1,T);m.wisps(2,.68,.6,.12,.1,A)},
circle(m){const t=m.t;m.seal(.5,.755,.33,.28,A,.8*breathe(t,1.1),1.5);m.rise(34,.5,.68,.09,.6,'#ff9a3c',.010,0,2.8);m.rise(8,.5,.5,.14,.4,A,.04,1,1.1);m.glow(.295,.365,.07*breathe(t,2),T,.6);m.glow(.448,.385,.06*breathe(t,2.2,1),T,.6);m.glow(.695,.33,.08*breathe(t,1.9,2),V,.7);[[.122,.42,.09],[.335,.37,.06],[.533,.41,.06],[.728,.30,.08],[.945,.38,.1]].forEach(([x,y,h],i)=>{for(let k=0;k<3;k++)m.rune(x,y-h+k*h,h*.85,i*3+k,T,.85*breathe(t,1.1,i+k*.7))});m.wisps(5,.5,.4,.3,.12,V)}};
/* след от пальца или мыши и руна от касания */
const sparks=[];let lastMove=0;
const spark=(box,e,big)=>{const r=box.getBoundingClientRect(),x=(e.clientX-r.left)/r.width,y=(e.clientY-r.top)/r.height,t=performance.now()/1000;for(let i=0;i<(big?16:2);i++){const a=Math.random()*TAU,v=(big?.16:.03)*Math.random();sparks.push({box,x,y,vx:Math.cos(a)*v,vy:Math.sin(a)*v-.03,t,l:.8+Math.random(),c:[T,V,A][Math.random()*3|0]})}if(big)sparks.push({box,x,y,vx:0,vy:-.02,t,l:1.6,c:T,k:Math.random()*14|0});if(sparks.length>160)sparks.splice(0,sparks.length-160)};
addEventListener('pointermove',e=>{const n=performance.now();if(n-lastMove<35)return;lastMove=n;const b=e.target.closest?.('[data-live]');if(b)spark(b,e)},{passive:true});
addEventListener('pointerdown',e=>{const b=e.target.closest?.('[data-live]');if(b)spark(b,e,1)},{passive:true});
return{seal,draw(g,name,P,S,w,h,t,box,portrait){g.save();g.globalCompositeOperation='lighter';const m=api(g,P,S,t);
 m.ring=(x,y,r,k,c,a)=>{const[X,Y]=P(x,y);g.globalAlpha=a;g.strokeStyle=c;g.lineWidth=Math.max(1,S*.003);g.beginPath();g.ellipse(X,Y,r*S,r*S*k,0,0,TAU);g.stroke()};
 SC[name]?.(m,portrait);const s=api(g,(x,y)=>[x*w,y*h],h,t);for(let i=sparks.length;i--;){const p=sparks[i],u=(t-p.t)/p.l;if(u>1||u<0){sparks.splice(i,1);continue}if(p.box!==box)continue;const d=t-p.t;p.k!=null?s.rune(p.x,p.y+p.vy*d,.14,p.k,p.c,(1-u)*Math.min(1,u*8)):s.glow(p.x+p.vx*d*(h/w),p.y+p.vy*d,.012*(1.4-u),p.c,(1-u)**1.5)}g.restore()}}})();
