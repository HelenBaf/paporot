/* Астрономия: сокращённые ряды Меёса, фазы точны до нескольких минут */
const RAD=Math.PI/180,sn=x=>Math.sin(x*RAD),mod=x=>(x%360+360)%360,cen=t=>(t/864e5+2440587.5-2451545)/36525;
const moonLon=t=>{const T=cen(t),D=297.8501921+445267.1114034*T,M=357.5291092+35999.0502909*T,P=134.9633964+477198.8675055*T,F=93.272095+483202.0175233*T;
return mod(218.3164477+481267.88123421*T+6.288774*sn(P)+1.274027*sn(2*D-P)+.658314*sn(2*D)+.213618*sn(2*P)-.185116*sn(M)-.114332*sn(2*F)+.058793*sn(2*D-2*P)+.057066*sn(2*D-M-P)+.053322*sn(2*D+P)+.045758*sn(2*D-M)-.040923*sn(M-P)-.03472*sn(D)-.030383*sn(M+P)+.015327*sn(2*D-2*F))};
const sunLon=t=>{const T=cen(t),M=357.5291092+35999.0502909*T;return mod(280.46646+36000.76983*T+1.914602*sn(M)+.019993*sn(2*M)-.0057)};
const elong=t=>mod(moonLon(t)-sunLon(t));
const dayInfo=(y,m,d)=>{const a=+new Date(y,m,d),b=+new Date(y,m,d+1),q=t=>Math.floor(elong(t)/90),noon=(a+b)/2;let n,at=null;
 if(q(a)!==q(b)){let l=a,h=b,s=q(a);while(h-l>3e4){const c=(l+h)/2;q(c)===s?l=c:h=c}at=new Date(h);n=q(b)*2}else n=q(noon)*2+1;
 const e=elong(noon);return{n,at,e,lit:Math.round((1-Math.cos(e*RAD))*50),sign:Math.floor(moonLon(noon)/30),wd:new Date(y,m,d).getDay()}};
/* номер дня: день новолуния считается первым */
const moonDay=(y,m,d)=>{for(let k=0;k<30;k++){const x=new Date(y,m,d-k);if(dayInfo(x.getFullYear(),x.getMonth(),x.getDate()).n===0)return k+1}return 30};
const moonSvg=(e,R=100)=>{const w=e<180,k=Math.abs(Math.cos(e*RAD))*R,c=e<90||e>270,s=w?(c?0:1):(c?1:0);
 return`<circle r="${R}" fill="#2b5a47"/><path d="M0 ${-R}A${R} ${R} 0 0 ${w?1:0} 0 ${R}A${k} ${R} 0 0 ${s} 0 ${-R}Z" fill="#f4f3cf"/>`};
/* ближайшие праздники колеса года по положению Солнца */
const wheelNext=from=>{const o=[];let p=sunLon(+from);for(let i=1;i<=366;i++){const t=+from+i*864e5,s=sunLon(t);for(const w of WHEEL){if(mod(s-w[0])<mod(p-w[0])&&mod(s-w[0])<5){let l=t-864e5,h=t;while(h-l>6e4){const c=(l+h)/2;mod(sunLon(c)-w[0])>180?l=c:h=c}o.push([new Date(h),w[1],w[2]])}}p=s}return o};
