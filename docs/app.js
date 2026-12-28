{
const BOT=''; // имя Telegram-бота без @: появится кнопка в подвале
const $=i=>document.getElementById(i),all=s=>[...document.querySelectorAll(s)],esc=s=>String(s??'').replace(/[&<>"']/g,c=>'&#'+c.charCodeAt(0)+';');
const _t=(ru,uk)=>LANG==='uk'?uk:ru,IN=_t('в ',''),cap=x=>x[0].toUpperCase()+x.slice(1);
const now=new Date(),Y=now.getFullYear(),M=now.getMonth(),D=now.getDate(),key=d=>`${d.getFullYear()}-${String(d.getMonth()+1).padStart(2,'0')}-${String(d.getDate()).padStart(2,'0')}`;
const ti=dayInfo(Y,M,D),group=n=>n===0?'new':n<4?'wax':n===4?'full':'wane',fdate=(d,o={day:'numeric',month:'long'})=>d.toLocaleDateString(LOC,o);

/* ---------- Места мира: раздел, имя, подпись, кадр, эффекты ---------- */
const PLACES=[['start','Тропа новичка','Семь дней с нуля, по одному простому шагу','start',{mist:1.3,flies:.5}],['moon','Поляна луны','Фаза, знак и совет на каждый день','moon',{px:0.37,mist:.3,flies:.6}],['card','Шатёр карт','Одна карта на день и ваш дневник','card',{mist:1,flies:1}],['meditation','Озеро тишины','Восемь медитаций со звуками леса','meditation',{mist:1.1,flies:0,water:.6}],['rituals','Костёр','Двенадцать обрядов шаг за шагом','rituals',{mist:.7,flies:.8,fire:1}],['herbs','Стол травницы','Значения 26 трав, свечей и камней','herbs',{mist:.1,flies:.4}],['market','Ярмарка','Продать, купить, обменять','market',{px:.52,mist:.1,flies:.4}],['library','Дерево историй','Что прочесть и посмотреть','library',{px:0.37,mist:.3,flies:.7}],['masters','Хранители огня','Найти своего проводника','masters',{px:.46,mist:.5,flies:.5}],['circle','Каменный круг','Спросить, поделиться, встретиться','circle',{mist:.7,flies:.4,fire:1}]];
/* функция раздела, название места, текст кнопки */
const NAMES={'start': ['Тропа новичка', 'Для новичков', 'Начать тропу'], 'moon': ['Лунный календарь', 'Поляна луны', 'Открыть календарь'], 'card': ['Карта дня', 'Шатёр карт', 'Вытянуть карту'], 'meditation': ['Медитации', 'Озеро тишины', 'Выбрать медитацию'], 'rituals': ['Ритуалы', 'Костёр', 'Смотреть ритуалы'], 'herbs': ['Травы, свечи, камни', 'Стол травницы', 'Открыть травник'], 'market': ['Ярмарка', 'Торговые ряды', 'Зайти на ярмарку'], 'library': ['Книги и фильмы', 'Дерево историй', 'Выбрать историю'], 'masters': ['Мастера', 'Хранители огня', 'Найти мастера'], 'circle': ['Общение', 'Каменный круг', 'Войти в круг']};
const GROUPS=[['Сегодня','Короткая практика на утро или вечер',['card','moon','meditation']],['Учиться и практиковать','От первого шага до своих обрядов',['start','rituals','herbs','library']],['Люди и вещи','Найти своих, мастера или нужную свечу',['masters','market','circle']]];
$('world').innerHTML=GROUPS.map(([h,d,ids])=>`<section class="group"><h2>${h}</h2><p class="soft">${d}</p><div class="places n${ids.length}">${ids.map(id=>{const p=PLACES.find(x=>x[0]===id),n=NAMES[id];return`<a class="place" href="#${id}"><span class="view" data-live="${id}"><img src="img/${p[3]}.jpg" alt="" loading="lazy"></span><span class="info"><span class="where">${n[1]}</span><b>${n[0]}</b><span class="what">${p[2]}</span><span class="go">${n[2]}</span></span></a>`}).join('')}</div></section>`).join('');
/* меню: категория → раздел → подразделы (сразу включают нужный фильтр) */
const SUBS={rituals:[['today','Подходит сегодня'],...['Защита','Очищение','Изобилие'].map(x=>[_(x),x])],herbs:[['t','Травы'],['c','Свечи'],['s','Камни']],library:[['read','Книги'],['watch','Фильмы'],['feel','Вдохновение']],masters:[['Таро','Таро'],['Руны','Руны'],['Астрология','Астрология']],market:[['Продаю','Продают'],['Куплю','Ищут'],['Обменяю','Меняют']]};
const SHORT=['Сегодня','Практика','Люди'];
$('tabs').innerHTML=SHORT.map((t,i)=>`<button type="button" data-t="${i}" aria-expanded="false" aria-controls="menu">${t}</button>`).join('')+'<a href="#join">Мастерам</a>';
$('menu').innerHTML=GROUPS.map(([h,d,ids],i)=>`<div class="sheet" data-s="${i}">${ids.map(id=>`<div class="mitem"><a href="#${id}"><img src="img/${PLACES.find(p=>p[0]===id)[3]}.jpg" alt="" loading="lazy"><span><b>${NAMES[id][0]}</b><span class="soft">${NAMES[id][1]}</span></span></a>${SUBS[id]?`<div class="row">${SUBS[id].map(x=>`<a class="chip" href="#${id}" data-sub="${id}:${x[0]}">${x[1]}</a>`).join('')}</div>`:''}</div>`).join('')}</div>`).join('');
$('menu').addEventListener('click',e=>{const l=e.target.closest('a');if(!l)return;const[p,v]=(l.dataset.sub||'').split(':');
 if(p==='rituals'){rtoday=v==='today';goal=rtoday?'':v;rites()}if(p==='herbs'){kind=v;$('hq').value='';herbs()}if(p==='library'){lib=v;libs()}if(p==='masters'){craft=v;list()}if(p==='market'){$('gd').value=v;goods()}
 if(l.hash===location.hash){menu(false);scrollTo(0,0)}});
for(const e of all('.realm')){const p=PLACES.find(x=>x[0]===e.dataset.art);e.dataset.live=p[0];e.insertAdjacentHTML('afterbegin',`<img src="img/${p[3]}.jpg" alt="" loading="lazy">`)}
/* кадр оживает, когда подходит к экрану; одновременно работают только видимые */
const fx={hero:{water:.64,waterP:.58,mist:.8,flies:1.1},...Object.fromEntries(PLACES.map(p=>[p[0],p[4]]))};
const liveIO=new IntersectionObserver(es=>{for(const e of es)if(e.isIntersecting){liveIO.unobserve(e.target);Live(e.target,fx[e.target.dataset.live])}},{rootMargin:'150px'});all('[data-live]').forEach(e=>liveIO.observe(e));
$('enter').onclick=()=>$('world').scrollIntoView({behavior:matchMedia('(prefers-reduced-motion:reduce)').matches?'auto':'smooth'});
/* menu(номер вкладки) открывает её, menu(false) закрывает */
let tab=false;const menu=o=>{tab=o;const on=o!==false;$('menu').hidden=!on;document.body.classList.toggle('menu-open',on);all('#tabs button').forEach((b,i)=>b.setAttribute('aria-expanded',i===o));all('.sheet').forEach((x,i)=>x.hidden=i!==o)};
const here=()=>{const h=location.hash.slice(1);all('#tabs button').forEach((b,i)=>b.classList.toggle('here',GROUPS[i][2].includes(h)));$('tabs').lastElementChild.classList.toggle('here',h==='join');all('#menu .mitem>a').forEach(l=>l.hash==='#'+h?l.setAttribute('aria-current','page'):l.removeAttribute('aria-current'))};
$('tabs').onclick=e=>{const b=e.target.closest('button');if(b)menu(tab===+b.dataset.t?false:+b.dataset.t)};
addEventListener('keydown',e=>{if(e.key==='Escape'&&tab!==false){const b=all('#tabs button')[tab];menu(false);b.focus()}});
addEventListener('click',e=>{if(tab!==false&&!e.target.closest('#menu .mitem,nav'))menu(false)});
const pages=all('[data-p]').map(e=>e.dataset.p);
const route=()=>{const h=location.hash.slice(1),p=pages.includes(h)?h:'home';for(const e of all('[data-p]'))e.hidden=e.dataset.p!==p;menu(false);here();if(p!=='meditation')stopMed();document.body.classList.toggle('at-home',p==='home');scrollTo(0,0)};

/* ---------- Личное: карты, тропа, избранное ---------- */
let me={cards:{},path:[],fav:[]},db=null,uid=null,synced=false,saving=Promise.resolve();
try{me={...me,...JSON.parse(localStorage.paporot||'{}')}}catch{}
me.fav=me.fav.map(f=>{const i=LIB.findIndex(l=>l[0]+':'+l[1]===f);return i<0?f:'l'+i});
const save=()=>{const k=Object.keys(me.cards).sort().slice(-90);me.cards=Object.fromEntries(k.map(x=>[x,me.cards[x]]));try{localStorage.paporot=JSON.stringify(me)}catch{}
 if(synced){const copy=JSON.parse(JSON.stringify(me));saving=saving.then(()=>db.doc(`data/users/${uid}/me`).set(copy)).catch(()=>{})}};
const toggle=(a,x)=>{const i=a.indexOf(x);i<0?a.push(x):a.splice(i,1);save()};
const pills=(el,a,cur,txt)=>{$(el).innerHTML=(txt?[['',txt]]:[]).concat(a.map(x=>Array.isArray(x)?x:[x,x])).map(([v,t])=>`<button type="button" data-v="${v}" aria-pressed="${v===cur}">${t}</button>`).join('')};
const pick=(el,f)=>$(el).onclick=e=>{const b=e.target.closest('button');if(b)f(b.dataset.v)};

/* ---------- Луна ---------- */
const svgMoon=e=>`<svg viewBox="-102 -102 204 204" aria-hidden="true">${moonSvg(e)}</svg>`;
$('today').innerHTML=`${svgMoon(ti.e)}<div><h2>${PHASES[ti.n][0]} ${IN}${SIGNS[ti.sign][0]}</h2><p style="margin-top:8px">${LDAY[moonDay(Y,M,D)-1]}</p></div><a class="btn main" href="#card">Вытянуть карту дня</a>`;
let cy=Y,cm=M,sel=D;
const showDay=()=>{const i=dayInfo(cy,cm,sel),d=new Date(cy,cm,sel),k=moonDay(cy,cm,sel),p=PHASES[i.n],s=SIGNS[i.sign],w=WEEK[i.wd];
 $('day').innerHTML=`<div class="head">${svgMoon(i.e)}<div><h2>${fdate(d,{day:'numeric',month:'long',weekday:'long'})}</h2><p class="soft">${p[0]}${i.at?_t(', около ',', близько ')+i.at.toLocaleTimeString(LOC,{hour:'2-digit',minute:'2-digit'}):''}, ${_t('освещено','освітлено')} ${i.lit}%</p></div></div><p class="tip">${LDAY[k-1]}</p><dl><dt>День цикла</dt><dd>${k}-й ${_t('от новолуния','від нового місяця')}: ${p[1].toLowerCase()}</dd><dt>Луна</dt><dd>${cap(IN+s[0])}: ${s[1].toLowerCase()}</dd><dt>Хорошо</dt><dd>${p[2]}. ${s[2]}</dd><dt>Осторожно</dt><dd>${p[3]}. ${s[3]}</dd><dt>День ${w[3]}</dt><dd>${_t('Свеча','Свічка')} ${w[1]}, трава: ${w[2]}</dd></dl>`};
const cal=()=>{$('mname').textContent=new Date(cy,cm).toLocaleDateString(LOC,{month:'long'})+' '+cy;const n=new Date(cy,cm+1,0).getDate(),off=(new Date(cy,cm,1).getDay()+6)%7;let h=['Пн','Вт','Ср','Чт','Пт','Сб','Вс'].map(x=>`<span>${x}</span>`).join('')+'<i></i>'.repeat(off);
 for(let d=1;d<=n;d++){const i=dayInfo(cy,cm,d);h+=`<button data-d="${d}" class="${cy===Y&&cm===M&&d===D?'today1':''}" aria-pressed="${d===sel}" aria-label="${d}, ${PHASES[i.n][0]}">${svgMoon(i.e)}${d}</button>`}$('grid').innerHTML=h;showDay()};
$('grid').onclick=e=>{const b=e.target.closest('button');if(!b)return;sel=+b.dataset.d;all('#grid button').forEach(x=>x.setAttribute('aria-pressed',x===b));showDay()};
const step=k=>{const d=new Date(cy,cm+k,1);cy=d.getFullYear();cm=d.getMonth();sel=cy===Y&&cm===M?D:1;cal()};$('prev').onclick=()=>step(-1);$('next').onclick=()=>step(1);$('tod').onclick=()=>{cy=Y;cm=M;sel=D;cal()};cal();
$('wheel').innerHTML=wheelNext(new Date(Y,M,D)).map(([d,n,t])=>`<li><b>${fdate(d)}</b><span>${n}<br><span class="small">${t}</span></span></li>`).join('');

/* ---------- Карта дня ---------- */
const CARDPIC='start moon rituals herbs masters start meditation card library moon meditation meditation masters herbs market circle moon market circle start card hero herbs circle'.split(' ');
const glyph=c=>`<svg class="glyph" viewBox="0 0 100 100" aria-hidden="true">${DECK[c][1]}</svg>`,dkey=key(now);
const drawCard=()=>{const t=me.cards[dkey];$('fanbox').hidden=!!t;$('drawn').hidden=!t;
 if(t){const c=DECK[t.c];$('face').innerHTML=`<span></span>${glyph(t.c)}<b>${c[0]}</b>`;$('face').style.backgroundImage=`linear-gradient(#07140f66,#07140f22 45%,#07140fdd),url(img/${CARDPIC[t.c]}.jpg)`;$('mean').innerHTML=`<h2>${c[0]}</h2><p class="small" style="margin:6px 0 16px">${_t('Ваша карта на','Ваша карта на')} ${fdate(now)}</p><dl><dt>Свет</dt><dd>${c[2]}</dd><dt>Тень</dt><dd>${c[3]}</dd><dt>Сделать</dt><dd>${c[4]}</dd><dt>Вопрос</dt><dd>${c[5]}</dd></dl>`;if(document.activeElement!==$('note'))$('note').value=t.n||''}
 const past=Object.keys(me.cards).filter(k=>k!==dkey&&DECK[me.cards[k].c]).sort().reverse();$('pastbox').hidden=!past.length;$('past').innerHTML=past.map(k=>{const[y,m,d]=k.split('-'),x=me.cards[k];return`<div>${glyph(x.c)}<b style="display:block">${DECK[x.c][0]}</b><span class="small">${fdate(new Date(y,m-1,d))}</span><p class="small">${esc(x.n||'')}</p></div>`}).join('')};
$('fan').innerHTML=[-18,-12,-6,0,6,12,18].map((a,i)=>`<button aria-label="Карта ${i+1}" style="transform:rotate(${a}deg) translateY(${a*a/12}px)"><svg viewBox="-50 -80 100 160" fill="none" stroke="#f4f0c4" stroke-width="2.5"><circle r="30"/><path d="M8-22A23 23 0 1 0 8 22A17 17 0 1 1 8-22ZM0-72V-40M0 40V72M-42 0H-32M32 0H42M-34-52L-22-38M34-52L22-38M-34 52L-22 38M34 52L22 38"/></svg></button>`).join('');
$('fan').onclick=e=>{if(!e.target.closest('button')||me.cards[dkey])return;me.cards[dkey]={c:crypto.getRandomValues(new Uint32Array(1))[0]%DECK.length,n:''};save();drawCard()};
$('nsave').onclick=()=>{me.cards[dkey].n=$('note').value.trim().slice(0,1000);save();$('nmsg').textContent='Записано'};
$('deck').innerHTML=DECK.map((c,i)=>`<details><summary><h3>${c[0]}</h3></summary><div class="head" style="align-items:start"><span style="color:var(--moon)">${glyph(i)}</span><p>${_('Свет')}: ${c[2].toLowerCase()}. ${_('Тень')}: ${c[3].toLowerCase()}.</p></div></details>`).join('');drawCard();

/* ---------- Медитации ---------- */
let med=0,mins=10,run=null,ac=null,nodes=[],snd='';
const SND=[['bowl','Чаша'],['rain','Дождь'],['fire','Костёр'],['silent','Тишина']];snd=MEDS[0][2];
const quiet=()=>{for(const n of nodes)if(typeof n==='number')clearInterval(n);else try{n.stop()}catch{}nodes=[]};
const play=()=>{quiet();if(snd==='silent')return;try{ac??=new AudioContext();ac.resume();const ding=()=>{for(const[f,v]of[[174,.16],[348,.07],[523,.035]]){const o=ac.createOscillator(),g=ac.createGain(),t=ac.currentTime;o.frequency.value=f;g.gain.setValueAtTime(0,t);g.gain.linearRampToValueAtTime(v,t+.04);g.gain.exponentialRampToValueAtTime(.0001,t+9);o.connect(g).connect(ac.destination);o.start();o.stop(t+9.1);o.onended=()=>{nodes=nodes.filter(n=>n!==o)};nodes.push(o)}};
 if(snd==='bowl'){ding();nodes.push(setInterval(ding,12000));return}
 const b=ac.createBuffer(1,ac.sampleRate*4,ac.sampleRate),x=b.getChannelData(0);let l=0;for(let i=0;i<x.length;i++){const w=Math.random()*2-1;if(snd==='rain')x[i]=w*.3+(Math.random()<.0006?w:0);else{l=(l+.03*w)/1.03;x[i]=l*2}}
 if(snd==='fire')for(let k=0;k<34;k++){const s=Math.random()*(x.length-900)|0;for(let i=0;i<800;i++)x[s+i]+=(Math.random()*2-1)*.55*Math.exp(-i/110)}
 const n=ac.createBufferSource(),f=ac.createBiquadFilter(),g=ac.createGain();n.buffer=b;n.loop=true;f.type='lowpass';f.frequency.value=snd==='rain'?1900:3200;g.gain.value=snd==='rain'?.16:.4;n.connect(f).connect(g).connect(ac.destination);n.start();nodes=[n]}catch{}};
const mdraw=()=>{const m=MEDS[med],k=run?Math.min(m[3].length-1,Math.floor(run.t/(mins*60)*m[3].length)):-1;$('player').classList.toggle('on',!!run?.on);$('mname2').textContent=m[0];if(run?.k!==k||!run)$('mtext').textContent=run?.end?'Медитация завершена. Не торопитесь вставать.':k<0?m[1]:m[3][k];if(run)run.k=k;
 $('bar').firstElementChild.style.width=(run?run.t/(mins*60)*100:0)+'%';const left=Math.max(0,Math.ceil(mins*60-(run?.t||0)));$('left').textContent=`${left/60|0}:${String(left%60).padStart(2,'0')}`;$('mgo').textContent=run?.on?'Пауза':run&&!run.end?'Продолжить':'Начать';
 pills('mmin',[['5','5 мин'],['10','10 мин'],['20','20 мин']],String(mins));pills('msnd',SND,snd)};
const tick=()=>{const t=Date.now();run.t+=(t-run.last)/1000;run.last=t;if(run.t>=mins*60){run.t=mins*60;run.on=false;run.end=true;clearInterval(run.id);quiet()}const k=Math.floor(run.t/(mins*60)*MEDS[med][3].length);if(run.end||k!==run.k)mdraw();else{$('bar').firstElementChild.style.width=run.t/(mins*60)*100+'%';const l=Math.ceil(mins*60-run.t);$('left').textContent=`${l/60|0}:${String(l%60).padStart(2,'0')}`}$('orb').textContent=run.on?((t-run.s)/1000%10<4?'Вдох':'Выдох'):''};
function stopMed(){if(run){clearInterval(run.id);run=null}quiet();$('orb').textContent='';mdraw()}
$('mgo').onclick=()=>{if(run?.on){run.on=false;clearInterval(run.id);quiet();$('orb').textContent=''}else{if(!run||run.end)run={t:0};run.on=true;run.s=run.last=Date.now();run.id=setInterval(tick,250);play()}mdraw()};
$('mstop').onclick=stopMed;pick('mmin',v=>{mins=+v;stopMed()});pick('msnd',v=>{snd=v;if(run?.on)play();mdraw()});
$('meds').innerHTML=MEDS.map((m,i)=>`<article class="card"><h3>${m[0]}</h3><p>${m[1]}</p><footer><button data-i="${i}">Выбрать</button></footer></article>`).join('');
$('meds').onclick=e=>{const i=e.target.dataset.i;if(i==null)return;med=+i;snd=MEDS[med][2];stopMed();$('player').scrollIntoView();$('mgo').focus({preventScroll:true})};

const lamp='#ffd98a';
/* ---------- Ритуалы, травник, библиотека, тропа ---------- */
const MOONS={new:'Новолуние',wax:'Растущая луна',full:'Полнолуние',wane:'Убывающая луна',any:'Любая луна'};let goal='',kind='t',lib='',rtoday=false;
const rites=()=>{pills('goals',[['today','Подходит сегодня'],...new Set(RITES.map(r=>r[1]))],rtoday?'today':goal,'Все');const x=RITES.filter(r=>rtoday?(r[2]===group(ti.n)||r[2]==='any'):(!goal||r[1]===goal));
 $('rites').innerHTML=x.map(r=>`<details><summary><h3>${r[0]}</h3><span class="small">${r[1]}. ${_(MOONS[r[2]])}. ${r[3]} ${_t('минут','хвилин')}. ${r[4]}</span></summary><div><b>Понадобится</b><p>${r[5].join(', ')}</p><ol>${r[6].map(s=>`<li>${s}</li>`).join('')}</ol></div></details>`).join('')};
pick('goals',v=>{rtoday=v==='today';goal=rtoday?'':v;rites()});rites();
const herbArt=(k,c)=>k==='c'?`<path d="M-11-12H11V34H-11Z" fill="${c}"/><path d="M0-34C9-23 7-15 0-13C-7-15-9-23 0-34Z" fill="${lamp}"/>`:k==='s'?`<path d="M-26 4L-10-28H12L28 0L6 32Z" fill="${c}"/><path d="M-10-28L2 2L28 0M2 2L6 32M2 2L-26 4" stroke="#17362b" stroke-width="2" fill="none"/>`:`<path d="M0 36V-26" stroke="#6f8f3f" stroke-width="3"/>${[-24,-12,0,12].map(y=>`<ellipse cx="-11" cy="${y}" rx="11" ry="5" fill="${c}" transform="rotate(28 -11 ${y})"/><ellipse cx="11" cy="${y}" rx="11" ry="5" fill="${c}" transform="rotate(-28 11 ${y})"/>`).join('')}<circle cy="-32" r="6" fill="${c}"/>`;
const herbs=()=>{pills('kinds',[['t','Травы'],['c','Свечи'],['s','Камни']],kind);const q=$('hq').value.trim().toLowerCase();$('herbs').innerHTML=HERBS.filter(h=>h[1]===kind&&h.join(' ').toLowerCase().includes(q)).map(h=>`<article class="card"><div class="head"><svg viewBox="-42 -42 84 84" aria-hidden="true"><circle r="42" fill="#2f6650"/>${herbArt(h[1],h[5])}</svg><div><h3>${h[0]}</h3><span class="soft">${h[2]}</span></div></div><p>${h[3]}</p>${h[4]?`<p class="rose">${h[4]}</p>`:''}</article>`).join('')||'<div class="none"><h3>Такого здесь нет</h3><p>Попробуйте другую вкладку или слово.</p></div>'};
pick('kinds',v=>{kind=v;herbs()});$('hq').oninput=herbs;herbs();
const libs=()=>{pills('libs',[['read','Прочесть'],['watch','Посмотреть'],['feel','Вдохновиться'],['fav','Моё']],lib,'Всё');const x=LIB.map((l,i)=>[...l,'l'+i]).filter(l=>!lib||l[0]===lib||lib==='fav'&&me.fav.includes(l[4]));$('lib').innerHTML=x.map(l=>`<article><div><h3>${l[1]}</h3><span class="small">${l[2]}</span></div><button data-f="${l[4]}" aria-pressed="${me.fav.includes(l[4])}">${me.fav.includes(l[4])?'Сохранено':'Сохранить'}</button><p>${l[3]}</p></article>`).join('')||'<div class="none"><h3>Полка пуста</h3><p>Нажмите «Сохранить» у того, что откликнулось.</p></div>'};
pick('libs',v=>{lib=v;libs()});$('lib').onclick=e=>{const f=e.target.dataset.f;if(f){toggle(me.fav,f);libs()}};libs();
const path=()=>{$('path').innerHTML=PATH.map((p,i)=>{const d=me.path.includes(i);return`<div class="step ${d?'done':''}"><button data-i="${i}" aria-pressed="${d}" aria-label="${_t('Отметить','Позначити')}: ${p[0]}">${d?'✓':i+1}</button><div><h3>${p[0]}</h3><p>${p[1]}</p></div><a class="btn" href="#${p[2]}">${p[3]}</a></div>`}).join('');$('pdone').textContent=me.path.length===7?'Тропа пройдена. Дальше вы сами выбираете дорогу.':_t(`Пройдено ${me.path.length} из 7`,`Пройдено ${me.path.length} з 7`)};
$('path').onclick=e=>{const i=e.target.dataset.i;if(i!=null){toggle(me.path,+i);path()}};path();
$('terms').innerHTML=TERMS.map(t=>`<div><h3>${t[0]}</h3><p class="soft">${t[1]}</p></div>`).join('');

/* ---------- Мастера, ярмарка, круг ---------- */
let admin=false,real=[],docs=[],shops=[],apps=[],craft='',topic='',good='',reply=null,ready=false;
const NO='Не получилось сохранить. Нужен вход в аккаунт и доступ участника от владельца сайта.',BADTG='Проверьте Telegram: нужен username от 5 латинских букв, цифр или _.';
const tg=s=>{const m=String(s||'').trim().replace(/^(https?:\/\/)?t\.me\//,'').replace(/^@/,'');return/^[A-Za-z0-9_]{5,32}$/.test(m)?m:''},write=t=>tg(t)?`<a class="btn main" href="https://t.me/${tg(t)}">Написать</a>`:'';
const mcard=(m,foot)=>`<article class="card"><div><h3>${esc(m.name)}</h3><span class="rose">${esc(_(m.craft))}</span></div><p>${esc(m.about)}</p><p class="small">${esc([m.city,_(m.format)].filter(Boolean).join(', '))}</p><footer><b>${esc(m.price||'Цена по запросу')}</b>${foot}</footer></article>`;
const list=()=>{pills('crafts',CRAFTS,craft,'Все');const src=real.length?real:DEMO_M.map(a=>({demo:1,name:a[0],craft:a[1],city:a[2],format:a[3],price:a[4],about:a[5]})),q=$('q').value.trim().toLowerCase(),f=$('fmt').value.toLowerCase();$('mnote').hidden=!!real.length;
 $('list').innerHTML=src.filter(m=>(!craft||m.craft===craft)&&(!f||String(m.format).toLowerCase().includes(f))&&(!q||[m.name,m.city,m.about,_(m.craft)].join(' ').toLowerCase().includes(q))).map(m=>mcard(m,m.demo?'<span class="small">Пример анкеты</span>':write(m.tg)+(admin?`<button data-off="${esc(m.id)}">Снять</button>`:''))).join('')||'<div class="none"><h3>Никого не нашлось</h3><p>Попробуйте другое направление или формат.</p></div>'};
pick('crafts',v=>{craft=v;list()});$('q').oninput=$('fmt').onchange=list;
$('list').onclick=async e=>{const i=e.target.dataset.off;if(!i)return;e.target.disabled=true;try{await db.doc('masters/'+i).delete()}catch{e.target.disabled=false;e.target.textContent='Не вышло, ещё раз'}};
$('acraft').innerHTML=CRAFTS.map(c=>`<option value="${c}">${c}</option>`).join('');$('gcat').innerHTML=GOODS.map(c=>`<option value="${c}">${c}</option>`).join('');
const flat=a=>a.flatMap(d=>(Array.isArray(d.items)?d.items:[]).map(p=>({...p,name:d.name,u:d.id})));
const goods=()=>{pills('gcats',GOODS,good,'Всё');const r=flat(shops),src=r.length?r.sort((a,b)=>b.at-a.at):DEMO_G.map(g=>({demo:1,deal:g[0],cat:g[1],title:g[2],price:g[3],city:g[4],text:g[5]})),q=$('gq').value.trim().toLowerCase(),d=$('gd').value;$('gnote').hidden=!!r.length;
 $('goods').innerHTML=src.filter(g=>(!good||g.cat===good)&&(!d||g.deal===d)&&(!q||[g.title,g.text,g.city].join(' ').toLowerCase().includes(q))).map(g=>`<article class="card"><span class="rose">${esc(_(g.deal))}. ${esc(_(g.cat))}</span><h3>${esc(g.title)}</h3><p>${esc(g.text)}</p><p class="small">${esc([g.name,g.city].filter(Boolean).join(', '))}</p><footer><b>${esc(g.price||'Цена по договорённости')}</b>${g.demo?'<span class="small">Пример</span>':write(g.tg)+(g.u===uid||admin?`<button data-del="${esc(g.id)}" data-u="${esc(g.u)}">Снять</button>`:'')}</footer></article>`).join('')||'<div class="none"><h3>На прилавке пусто</h3><p>Разместите объявление о покупке, и мастера откликнутся.</p></div>'};
pick('gcats',v=>{good=v;goods()});$('gq').oninput=$('gd').onchange=goods;
const TP=['Вопрос','Практика','Травы','Луна','Встреча'];
const feed=()=>{pills('topics',TP,topic,'Все темы');const a=flat(docs),one=(p,sub)=>`<article class="post"><b>${esc(p.name)}</b> <span class="small">${sub?'':esc(_(p.topic))+', '}${new Date(+p.at||0).toLocaleString(LOC,{day:'numeric',month:'short',hour:'2-digit',minute:'2-digit'})}</span><p>${esc(p.text)}</p>${sub?'':`<button data-re="${esc(p.id)}" data-n="${esc(p.name)}">Ответить</button>`}${p.u===uid||admin?`<button data-del="${esc(p.id)}" data-u="${esc(p.u)}">Удалить</button>`:''}${sub?'':a.filter(c=>c.to===p.id).sort((x,y)=>x.at-y.at).map(c=>one(c,1)).join('')}</article>`;
 $('feed').innerHTML=a.filter(p=>!p.to&&(!topic||p.topic===topic)).sort((x,y)=>y.at-x.at).map(p=>one(p)).join('')||`<div class="none"><h3>${topic?'В этой теме тихо':'Круг ещё не разожжён'}</h3><p>${ready?'Напишите первое сообщение.':'Сообщения появятся здесь после входа в аккаунт.'}</p></div>`};
pick('topics',v=>{topic=v;feed()});
const setReply=(id,n)=>{reply=id;$('plabel').textContent=id?_t('Ответ для ','Відповідь для ')+n:'Сообщение';$('pcancel').hidden=!id};$('pcancel').onclick=()=>setReply(null);
/* у каждого человека свой документ: чужие записи он изменить не может */
const mine=async(c,u)=>{const s=await db.doc(c+'/'+u).get(),d=s.exists?s.data():{};return{name:d.name||'',items:[...(d.items||[])]}};
const add=async(c,name,item,max)=>{const x=await mine(c,uid);x.items.push({id:crypto.randomUUID(),at:Date.now(),...item});await db.doc(c+'/'+uid).set({name,items:x.items.slice(-max)})};
const del=async(c,b,msg)=>{b.disabled=true;try{const x=await mine(c,b.dataset.u);x.items=x.items.filter(p=>p.id!==b.dataset.del);await db.doc(c+'/'+b.dataset.u).set(x)}catch{b.disabled=false;$(msg).textContent=NO}};
$('goods').onclick=e=>e.target.dataset.del&&del('market',e.target,'gmsg');
$('feed').onclick=e=>{const d=e.target.dataset;if(d.re){setReply(d.re,d.n);$('ptext').focus()}if(d.del)del('feed',e.target,'pmsg')};
const form=(f,btn,msg,fn)=>$(f).onsubmit=async e=>{e.preventDefault();if(!db||!uid){$(msg).textContent=NO;return}$(btn).disabled=true;$(msg).textContent='Отправляю';try{$(msg).textContent=await fn()}catch{$(msg).textContent=NO}$(btn).disabled=false};
const val=i=>$(i).value.trim();
form('pf','psend','pmsg',async()=>{if(!val('ptext')||!val('pname'))return'Заполните имя и сообщение.';await add('feed',val('pname'),{topic:val('ptopic'),text:val('ptext'),...(reply?{to:reply}:{})},100);$('ptext').value='';setReply(null);return'Опубликовано'});
form('gf','gsend','gmsg',async()=>{const t=tg(val('gtg'));if(!t)return BADTG;await add('market',val('gname'),{deal:val('gdeal'),cat:val('gcat'),title:val('gtitle'),price:val('gprice'),city:val('gcity'),text:val('gtext'),tg:t},30);$('gf').reset();return'Объявление на прилавке'});
form('af','asend','amsg',async()=>{const t=tg(val('atg'));if(!t)return BADTG;await db.doc('applications/'+uid).set({name:val('aname'),craft:val('acraft'),city:val('acity'),format:val('afmt'),price:val('aprice'),about:val('aabout'),tg:t,at:Date.now()});$('af').reset();return'Анкета отправлена на проверку.'});
const drawApps=()=>{$('mod').hidden=!admin;$('apps').innerHTML=apps.map(m=>mcard(m,`<span class="small">@${esc(m.tg)}</span><span class="row"><button class="main" data-ok="${esc(m.id)}">Опубликовать</button><button data-no="${esc(m.id)}">Отклонить</button></span>`)).join('')||'<p class="soft">Новых анкет нет</p>'};
$('apps').onclick=async e=>{const{ok,no}=e.target.dataset,i=ok||no;if(!i)return;e.target.disabled=true;try{if(ok){const{id,...m}=apps.find(a=>a.id===ok);await db.doc('masters/'+ok).set(m)}await db.doc('applications/'+i).delete()}catch{e.target.disabled=false;e.target.textContent='Не вышло, ещё раз'}};
list();goods();feed();
if(BOT)$('bot').innerHTML=`<a class="btn main" href="https://t.me/${BOT}">Луна в Telegram</a>`;
/* печать за картой дня */
{const f=$('face'),c=document.createElement('div');c.className='sigil';c.setAttribute('aria-hidden','true');for(const p of['o','i']){const s=Magic.seal(p,'#ffc766'),k=document.createElement('canvas');k.width=k.height=640;k.getContext('2d').drawImage(s,0,0);c.append(k)}const w=document.createElement('div');w.className='altar';f.before(w);w.append(c,f)}
for(const e of all('[data-live]')){const x=fx[e.dataset.live].px;if(x!=null)e.querySelector('img').style.objectPosition=x*100+'% 50%'}
const solid=()=>document.body.classList.toggle('scrolled',scrollY>innerHeight*.45);addEventListener('scroll',solid,{passive:true});solid();
all('#lang button').forEach(b=>{b.setAttribute('aria-pressed',b.dataset.l===LANG);b.onclick=()=>{if(b.dataset.l===LANG)return;try{localStorage.paporotLang=b.dataset.l}catch{}location.reload()}});
addEventListener('hashchange',route);route();

/* сайт открыт вне Claude, базы нет: вместо форм честно показываем «Скоро открытие» */
if(!window.claude?.use){const soon=(f,h,t)=>{const d=document.createElement('div');d.className='none';d.innerHTML=`<h3>${h}</h3><p>${t}</p>`;$(f).replaceWith(d)};
 soon('pf','Скоро открытие','Здесь можно будет писать, спрашивать и звать на встречи.');soon('gf','Прилавки скоро откроются','Готовим размещение объявлений. Пока можно посмотреть примеры.');soon('af','Приём анкет скоро откроется','Готовим кабинет для мастеров. Правила уже можно прочесть рядом.');
 $('topics').hidden=true;$('feed').innerHTML='<div class="none"><h3>Круг ещё не разожжён</h3><p>Общение откроется вместе с регистрацией.</p></div>'}
const rows=s=>s.docs.map(d=>({...d.data(),id:d.id}));
(async()=>{if(!window.claude?.use)return;const[d,u]=await Promise.all([claude.use('db'),claude.use('user')]);if(!d)return;db=d;try{uid=await u?.id()}catch{}
 db.collection('masters').onSnapshot(s=>{real=rows(s);list()},()=>{});db.collection('market').onSnapshot(s=>{shops=rows(s);goods()},()=>{});
 db.collection('feed').onSnapshot(s=>{docs=rows(s);ready=true;feed()},()=>{});
 db.collection('applications').onSnapshot(s=>{admin=true;apps=rows(s);drawApps();list();goods();feed()},()=>{});
 if(uid)try{const s=await db.doc(`data/users/${uid}/me`).get();if(s.exists){const r=s.data();me={cards:{...me.cards,...r.cards},path:[...new Set([...me.path,...(r.path||[])])],fav:[...new Set([...me.fav,...(r.fav||[])])]};drawCard();path();libs()}if(!s.metadata?.fromCache)synced=true}catch{}})().catch(()=>{});
}
