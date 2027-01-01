// Main: Arranger und Hauptfenster in einem. Die Bloecke zeigen ihre echten Noten (Nachricht "strom" der Engine).
// Kein Zoom von allein: der Ausschnitt bleibt beim Abspielen und im Stand genau so, wie Kiese ihn einstellt.
const modern=()=>!(BA.pc&&BA.pc.ansicht==='studio'),imStudio=()=>S.v==='home'&&!modern(),stromGross=()=>modern()&&S.v==='home'&&!S.bib;
const SM={h:0,halt:false},FUSS=()=>modern()?46:0;
const FARBE={drums:'255,138,61',beats:'255,179,71',cinedrums:'255,106,77',percussion:'255,160,92',bass:'232,69,95',synbass:'255,85,119',kontrabass:'217,86,111',gtr:'255,123,84',aco:'240,168,104',nylon:'232,184,122',steel:'240,196,140',banjo:'226,176,96',ukulele:'238,190,110',harp:'214,208,150',lead:'255,210,87',pulse:'79,210,224',arp:'95,224,200',pluck:'127,230,168',pad:'143,139,255',ensemble:'111,177,255',violin:'140,196,255',viola:'122,168,245',cello:'111,155,255',choir:'215,155,255',solovoice:'255,170,214',kiese:'255,166,92',piano:'159,227,210',epiano:'143,214,232',organ:'178,160,235',churchorgan:'186,150,225',harpsichord:'200,220,170',accordion:'232,150,150',mallets:'170,232,240',brass:'255,194,77',orchbrass:'255,207,112',woodwinds:'168,220,140',harmonica:'205,200,160',soundfx:'176,168,192'};
const sfarbe=u=>FARBE[inst(u)]||'207,196,186';
/** Hoehe einer Spurzeile. Ohne eigene Wahl fuellen die Spuren das Fenster, Umschalt+Mausrad macht sie hoeher oder niedriger */
const zhAuto=()=>modern()?Math.floor(klemm((AG.h-ZEIL()-FUSS()-22)/Math.max(1,S.tracks.length+(S.v==='inst'&&S.cur&&!spur(S.cur)?1:0)),38,82)):38,ZH=()=>S.zh>0?klemm(S.zh,30,190):zhAuto();
/** wie nah der Ausschnitt ist, 0 bis 1: danach richten sich Leuchten und Funken */
const NAH=()=>klemm((sicht().Z-50)/70,0,1);
/** das Pattern, das gerade live zum Song mitspielt */
const mitProbe=u=>{const P=S.probe;return P&&P.t==='pat'&&P.u===u&&S.mitBand&&!P.fe&&S.v!=='dev'?P:null;};
/** wo es ueberall spielt: je Part ein Stueck, damit die Uebergaenge stimmen, dazu die Luecken */
function probeStuecke(L){const P=[...S.parts].sort((a,b)=>a.a-b.a),r=[];let x=0;for(const p of P){if(p.a>x)r.push([x,p.a]);if(p.b>x)r.push([Math.max(x,p.a),p.b]);x=Math.max(x,p.b);}if(L>x)r.push([x,L]);return r;}
// ---------------------------------------------------------------- Noten
const NS={};let nsNr=0;
function stromDa(d){for(const u in d){if(!d[u]){delete NS[u];continue;}const r=atob(d[u]),n=r.length/7|0,o={n,t:new Float32Array(n),d:new Float32Array(n),p:new Uint8Array(n),v:new Uint8Array(n),lo:200,hi:0};for(let i=0,k=0;i<n;i++,k+=7){const b=j=>r.charCodeAt(k+j);o.t[i]=(b(0)|b(1)<<8|b(2)<<16)/24;o.d[i]=(b(3)|b(4)<<8)/24;o.p[i]=b(5);o.v[i]=b(6);if(b(5)<o.lo)o.lo=b(5);if(b(5)>o.hi)o.hi=b(5);}NS[u]=o;}nsNr++;}
/** bis die Engine geantwortet hat: die Noten aus den Vorschaubildern */
const ersatzC={};function ersatz(u,C){const s=u+JSON.stringify(C.map(c=>[c.a,c.b,c.pat]));if(ersatzC[u]&&ersatzC[u].s===s)return ersatzC[u].o;const N=[],i=inst(u),T=VIER(i)?6:12,L=96/T;for(const c of C){const V=vNoten(i,c.pat).N;for(let a=c.a*4;a<c.b*4;a+=L)for(const[t,d,n,v]of V)if(t<96&&a+t/T<c.b*4)N.push([a+t/T,d/T,n,v*14]);}N.sort((a,b)=>a[0]-b[0]);const o={n:N.length,t:N.map(x=>x[0]),d:N.map(x=>x[1]),p:N.map(x=>x[2]),v:N.map(x=>x[3]),lo:Math.min(200,...N.map(x=>x[2])),hi:Math.max(0,...N.map(x=>x[2]))};ersatzC[u]={s,o};return o;}
const ab=(a,n,x)=>{let l=0,h=n;while(l<h){const m=l+h>>1;if(a[m]<x)l=m+1;else h=m;}return l;};
const GLANZ={};const glanz=f=>{if(GLANZ[f])return GLANZ[f];const e=document.createElement('canvas');e.width=e.height=64;const q=e.getContext('2d'),g=q.createRadialGradient(32,32,0,32,32,32);g.addColorStop(0,`rgba(${f},1)`);g.addColorStop(.35,`rgba(${f},.4)`);g.addColorStop(1,`rgba(${f},0)`);q.fillStyle=g;q.fillRect(0,0,64,64);return GLANZ[f]=e;};
const funken=[];
function maleStrom(g,W,H,el,dt){const s=sicht(),an=laeuft(),zh=ZH(),sc=(el.closest('.arr').querySelector('[data-zeilen]')||{}).scrollTop||0,nah_=NAH(),sig=[s.Z,S.X,sc,zh,W,H,nsNr,S.tracks.length,el._k].join();
 /* steht alles still, wird nichts neu gemalt */if(!an&&!funken.length&&el._s===sig&&el._b===BA.beat)return;el._s=sig;el._b=BA.beat;g.clearRect(0,0,W,H);const px=s.Z/4,X0=S.X*4,t1=X0,t2=X0+W/px,T=(BA.beat||0)*4,xp=(T-X0)*px,solo=S.tracks.some(t=>t.solo),L=S.tracks.map(t=>({u:t.u,C:t.clips,st:t.mute||solo&&!t.solo}));const P=S.probe;if(S.v==='inst'&&S.cur&&!spur(S.cur))L.push({u:S.cur,C:mitProbe(S.cur)?[{a:0,b:s.L,pat:P.pat}]:[],st:false});
 L.forEach((t,i)=>{const y=i*zh-sc;if(y>H||y+zh<0)return;const mp=mitProbe(t.u),C=mp?[{a:0,b:s.L,pat:mp.pat}]:t.C;if(!C.length)return;const N=NS[t.u]||ersatz(t.u,C),f=sfarbe(t.u),tr=istTr(inst(t.u)),ly=zh>50?17:15,nh=zh-ly-7,sp=Math.max(tr?3:7,N.hi-N.lo),h=Math.max(klemm(nh*.12,1.6,5.5),Math.min(5.5+klemm((nh-60)/14,0,7),tr?9:nh*.86/sp*.9)),st=t.st?.28:1,k0=ab(N.t,N.n,t1-16),l=Math.min(1,Math.max(...lv(t.u))*1.5);let fl=0;
  if(an&&xp>0&&!t.st&&nah_>.02){const G=g.createLinearGradient(0,0,xp,0);G.addColorStop(0,`rgba(${f},0)`);G.addColorStop(1,`rgba(${f},${.20*l*nah_})`);g.fillStyle=G;g.fillRect(0,y+3,xp,zh-6);}
  for(let k=k0;k<N.n;k++){const a=N.t[k];if(a>t2)break;const d=N.d[k],x=(a-X0)*px,w=Math.min(d*px-1,W);if(x+Math.max(w,3)<0)continue;const yy=y+ly+nh*(.93-(N.p[k]-N.lo)/sp*.86),v=N.v[k]/127,vorbei=a<T,sing=an&&vorbei&&a+d>T,al=(sing?.95:an&&vorbei&&nah_>.02?klemm(.52-(T-a)*.045*nah_,.17,.52):.34+.42*v)*st;g.fillStyle=`rgba(${f},${al.toFixed(2)})`;
   if(tr){if(px>12){g.beginPath();g.arc(x+1.5,yy,Math.max(1.3,h*.5+1.1*v),0,7);g.fill();}else g.fillRect(x,yy-h/2,Math.max(1.3,px*.15),h);}
   else{const b=Math.max(1.6,w);if(px>12&&b>4){g.beginPath();g.roundRect(x,yy-h/2,b,h,h/2);g.fill();}else g.fillRect(x,yy-h/2,b,h);if(sing){g.fillStyle=`rgba(255,255,255,${.6*st})`;g.fillRect(x,yy-h/2,Math.max(0,Math.min(xp-x,b)),h);}}
   const alt=T-a;if(an&&!t.st&&alt>=0&&alt<.4){if(fl++<4){const r=(1-alt/.4)*klemm(zh*.45,9,26)*(.5+v);g.globalCompositeOperation='lighter';g.globalAlpha=.7*(1-alt/.4);g.drawImage(glanz(f),xp-r,yy-r,2*r,2*r);g.globalAlpha=1;g.globalCompositeOperation='source-over';}if(nah_>.5&&alt<dt*BA.live.bpm/60&&funken.length<240)for(let j=0;j<2;j++)funken.push([xp,yy,40+Math.random()*110,(Math.random()-.5)*110,1,f]);}}
  g.globalCompositeOperation='source-over';});
 g.globalCompositeOperation='lighter';for(let i=funken.length;i--;){const q=funken[i];q[4]-=dt*2;if(q[4]<=0){funken.splice(i,1);continue;}q[0]-=q[2]*dt;q[1]+=q[3]*dt;g.fillStyle=`rgba(${q[5]},${q[4].toFixed(2)})`;g.fillRect(q[0],q[1],2,2);}g.globalCompositeOperation='source-over';}
// ---------------------------------------------------------------- Songtext unter den Parts
const TEXTH=()=>stromGross()&&textDa()?27:0;
/** Zeilen des Texts: nach einer Pause oder spaetestens nach zwoelf Woertern beginnt eine neue */
const TB=new Map(),TZ={w:null,z:[]};function textZeilen(){const W=BA.text&&BA.text.w||[];if(TZ.w===W)return TZ.z;TZ.w=W;const r=[];for(const w of W){const l=r[r.length-1];if(l&&w[0]-l[l.length-1][1]<.3&&l.length<12)l.push(w);else r.push([w]);}return TZ.z=r;}
/** wie klein die Schrift sein muss, damit die Woerter dicht gesungener Zeilen an ihrer Stelle stehen. Eine Groesse fuer den ganzen Song */
const TE={w:null,z:0,k:1};function textEng(Z,breit,lz){const L=textZeilen();if(TE.w===L&&Math.abs(TE.z-Z)<.01)return TE.k;const r=[];for(const l of L){if(l.length<3)continue;let b=0;for(let i=0;i<l.length-1;i++)b+=breit(l[i][2])+lz;r.push((l[l.length-1][0]-l[0][0])*Z/b);}r.sort((a,b)=>a-b);TE.w=L;TE.z=Z;return TE.k=r.length?klemm(r[Math.floor(r.length*.15)],.76,1):1;}
function maleText(g,W,H,el){const s=sicht(),T=BA.beat||0,an=laeuft(),sek=240/(BA.live.bpm||120),sig=[s.Z,S.X,W,H,T,an,KAM.z!=null].join();if(el._s===sig&&el._w===BA.text)return;el._s=sig;el._w=BA.text;/* beim Zoomen blendet die Zeile weich zwischen den beiden Darstellungen um */el.style.opacity=KAM.z!=null?klemm(Math.abs(s.Z-80)/22,0,1):1;g.clearRect(0,0,W,H);g.textBaseline='middle';g.textAlign='left';const gr=14,y=H/2+1,nah=s.Z>=80;g.font='650 '+gr+'px Manrope';const lz=g.measureText(' ').width+1,breit=t=>{let b=TB.get(t);if(b==null){g.font='650 '+gr+'px Manrope';b=g.measureText(t).width;if(document.fonts.check('650 14px Manrope'))TB.set(t,b);}return b;};
 const wort=(w,x,b)=>{/* weich an, weich aus */const e=Math.max(w[1],w[0]+.06/sek),gl=!an?0:T<w[0]?klemm(1-(w[0]-T)*sek/.07,0,1):T<=e?1:klemm(1-(T-e)*sek/.28,0,1);if(gl>0){g.save();g.globalAlpha=gl;g.shadowColor='rgba(255,166,86,.95)';g.shadowBlur=13*KF*(window.devicePixelRatio||1);g.fillStyle='#ffe2bd';g.fillText(w[2],x,y);g.restore();}g.globalAlpha=gl>.5?1:an&&T>e?.5:.82;g.fillStyle=gl>.3?'#fff':'#e6dbd0';g.fillText(w[2],x,y);g.globalAlpha=1;};
 if(nah){/* stehen die Woerter dicht, wird die Zeile etwas kleiner, damit jedes Wort dort steht, wo es gesungen wird */let p=-1e9;const k=textEng(s.Z,breit,lz),a=S.X-8,b=S.X+s.n+.2;for(const l of textZeilen()){if(l[0][0]>b)break;if(l[l.length-1][1]<a)continue;g.font='650 '+gr*k+'px Manrope';for(const w of l){const x=Math.max(xb(w[0])+2,p+lz*k);p=x+breit(w[2])*k;if(p>0&&x<W)wort(w,x);}}return;}
 /* ganzer Song: dort ist kein Platz fuer jedes Wort, also steht die Zeile da, die gerade dran ist, bei ihrer Stelle im Song */const Z=textZeilen();let i=Z.findIndex(l=>l[l.length-1][1]+.25/sek>=T);if(i<0)return;const l=Z[i];if(an&&l[0][0]-T>4)return;const B=l.map(w=>g.measureText(w[2]).width),ges=B.reduce((a,b)=>a+b+lz,-lz);let x=klemm(xb(l[0][0]),6,Math.max(6,W-ges-6));l.forEach((w,k)=>{wort(w,x);x+=B[k]+lz;});}
// ---------------------------------------------------------------- Bewegung: Hoehe des Arrangers und Zoom gleiten
/** eingeklappt bleibt nur die Leiste stehen */const stromZiel=()=>stromGross()?BH-56:S.low[S.v]?37:ahVon();
function stromLauf(dt){if(!da||S.v==='dev')return;let neu=false;const z=stromZiel();if(!modern()||!SM.h||S.teilt||matchMedia('(prefers-reduced-motion:reduce)').matches){if(SM.h!==z){SM.h=z;neu=true;}}else if(SM.h!==z){SM.h+=(z-SM.h)*(1-Math.exp(-dt*11));if(Math.abs(SM.h-z)<1)SM.h=z;neu=true;}
 if(neu)zeichne();kamera(dt);}
// ---------------------------------------------------------------- Kamera: alles gleitet, nichts springt
/** z = Ziel der Zoomstufe in Pixeln je Takt (0 = ganzer Song), x = Ziel links in Takten, h = Ziel der Spurhoehe (0 = von allein) */
const KAM={z:null,x:null,h:null,off:0,schub:0,rad:0,b:null,an:false,dyn:false,frei:false,hy:0,sc:null};
const dynLauf=()=>BA.pc.lauf==='dyn',zPad=L=>Math.max(2,Math.round(L*.06)),zFit=()=>{const L=laenge();return AW/Math.max(16,L+(S.tracks.length||S.parts.length?zPad(L):0));},zMax=()=>Math.max(240,AW/1.5);
/** wie weit das Bild nach links und rechts darf. Beim dynamischen Durchlauf steht der Playcursor auch am Anfang und am Ende in der Mitte */
function grenzen(Z){const L=laenge(),n=AW/Z,nf=AW/zFit(),m=Math.max(0,nf-n+Math.max(0,L+8-nf)*klemm((Z/zFit()-1)/.5,0,1));return dynLauf()?[-n/2,Math.max(m,L-n/2)]:[0,m];}
/** zoomt auf den Playcursor zu. Ist er zu sehen, bleibt er genau an seiner Stelle stehen, sonst gleitet er in die Mitte */
function zoom(f){const Z0=zFit(),j=KAM.z!=null?KAM.z||Z0:sicht().Z,n=klemm(j*f,Z0,zMax());KAM.z=n<=Z0*1.001?0:n;{const x=((BA.beat||0)-S.X)*sicht().Z;KAM.mitte=x<-1||x>AW+1;}KAM.x=null;KAM.frei=false;zeichne();}
function allesZeigen(){KAM.z=0;KAM.x=null;KAM.frei=false;if(S.zh>0)KAM.h=0;zeichne();}
function kameraRad(e){const z=e.deltaMode===1?33:e.deltaMode===2?300:1,d=(Math.abs(e.deltaY)>=Math.abs(e.deltaX)?e.deltaY:e.deltaX)*z;if(!d)return;const strg=e.ctrlKey||e.metaKey,[x]=pt(e);
 /* ueber den Spurnamen rollt das Rad wie gewohnt durch die Spuren */if(!strg&&!e.shiftKey&&x<AK)return;e.preventDefault();if(SM.halt||S.low[S.v])return;
 if(strg){zoom(Math.exp(-d*(e.deltaMode||Math.abs(d)>=40?.0024:.009)));return;}
 if(e.shiftKey){const el=document.querySelector('[data-zeilen]');KAM.hy=el?klemm((e.clientY-el.getBoundingClientRect().top)/KF,0,el.clientHeight):0;KAM.h=klemm((KAM.h!=null?KAM.h||zhAuto():ZH())*Math.exp(-d*.0016),30,190);zeichne();return;}
 const Z=sicht().Z;if(laeuft()&&dynLauf()){/* kurz zur Seite schauen, danach kommt der Playcursor zurueck in die Mitte */KAM.schub+=d/Z;KAM.rad=1.6;return;}
 const[a,b]=grenzen(Z);KAM.x=klemm((KAM.x??S.X)+d/Z,Math.min(a,S.X),Math.max(b,S.X));KAM.frei=true;}
function kamera(dt){const ruhig=matchMedia('(prefers-reduced-motion:reduce)').matches,k=v=>ruhig?1:1-Math.exp(-dt*v),b=BA.beat||0,an=laeuft(),halt=SM.halt||!!S.drag||!!S.teilt,hopp=KAM.b!=null&&Math.abs(b-KAM.b)>.4,los=an&&!KAM.an;KAM.b=b;KAM.an=an;let neu=false;
 if(S.low[S.v]){KAM.z=KAM.x=KAM.h=null;KAM.dyn=false;return;}
 const el=KAM.sc!=null&&document.querySelector('[data-zeilen]');if(el)el.scrollTop=KAM.sc;KAM.sc=null;
 if(KAM.h!=null){const z0=ZH(),zi=KAM.h||zhAuto();let n=z0+(zi-z0)*k(14);if(Math.abs(zi-n)<.25)n=Math.round(zi);S.zh=n;const r=document.querySelector('[data-zeilen]');if(r)KAM.sc=Math.max(0,(r.scrollTop+KAM.hy)*n/z0-KAM.hy);if(n===Math.round(zi)){if(!KAM.h)S.zh=0;KAM.h=null;}neu=true;}
 if(KAM.z!=null){const Z0=sicht().Z,zi=KAM.z||zFit(),q=k(12);let n=Z0*Math.pow(zi/Z0,q);const fertig=Math.abs(Math.log(zi/n))<.0015;if(fertig)n=zi;let xs=(b-S.X)*Z0;if(KAM.mitte)xs+=(AW/2-xs)*q;const[a,e]=grenzen(n);S.Z=n;S.X=klemm(b-xs/n,a,e);if(fertig){if(!KAM.z){S.Z=0;if(!dynLauf()||!an)S.X=0;}KAM.z=null;}neu=true;}
 if(an&&dynLauf()&&!halt){const n=sicht().n,T=b-n/2;KAM.x=null;if(!KAM.dyn||hopp)KAM.off=S.X-T;KAM.dyn=true;if(KAM.rad>0&&(KAM.rad-=dt)<=0)KAM.schub=0;KAM.off+=(KAM.schub-KAM.off)*k(7);if(Math.abs(KAM.off-KAM.schub)*sicht().Z<.3)KAM.off=KAM.schub;S.X=T+KAM.off;neu=true;}
 else{KAM.dyn=false;KAM.schub=KAM.rad=0;if(!halt){const n=sicht().n,da_=b>=S.X-1e-6&&b<=S.X+n;if(da_){if(KAM.x==null)KAM.frei=false;}
  /* Playcursor laeuft aus dem Bild: weich weiter zur naechsten Ansicht. Wer selbst woanders hingerollt ist, bleibt dort */
  else if(S.Z>0&&KAM.x==null&&KAM.z==null&&(an&&!KAM.frei||hopp||los)){KAM.frei=false;KAM.x=Math.max(0,b-n*.05);if(Math.abs(KAM.x-S.X)*S.Z<1)KAM.x=null;}
  if(KAM.x!=null){S.X+=(KAM.x-S.X)*k(11);if(Math.abs(KAM.x-S.X)*sicht().Z<.4){S.X=KAM.x;KAM.x=null;}neu=true;}}}
 if(neu)zeichne();}
ANI.add(stromLauf);
/** solange die Maus im Arranger gedrueckt ist, bleibt das Bild stehen */
addEventListener('pointerdown',e=>{if(e.target.closest&&e.target.closest('.arr'))SM.halt=true;},true);for(const n of['pointerup','pointercancel','blur'])addEventListener(n,()=>{SM.halt=false;},true);
/** eine Spur ins Bild rollen */
function spurSicht(u){const r=()=>{const el=document.querySelector('[data-zeilen]');if(!el)return;const i=S.tracks.findIndex(t=>t.u===u),k=i<0?S.tracks.length:i,zh=ZH(),o=k*zh;if(o<el.scrollTop+4||o+zh>el.scrollTop+el.clientHeight-50)el.scrollTop=Math.max(0,o+zh-el.clientHeight+54);};setTimeout(r,30);setTimeout(r,360);}
const ansicht=v=>{S.bib=false;KF_.zurueckgesetzt();pcSetz({ansicht:v});gehe('home');};
/** Leiste unten links: der wichtigste Knopf immer an derselben Stelle */
function Fuss(){return html`<div class="abs row g8" style=${`left:12px;bottom:6px;height:${FUSS()-8}px;right:16px;pointer-events:none`}><button class="bibauf" style="pointer-events:auto" title="Instrument aussuchen, dafür entsteht eine neue Spur" onClick=${()=>bibAuf()}><svg width="15" height="15" viewBox="0 0 16 16" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linejoin="round"><path d="M2.5 2.5h4v4h-4zM9.5 2.5h4v4h-4zM2.5 9.5h4v4h-4zM9.5 9.5h4v4h-4z"/></svg>Alle Instrumente</button></div>`;}
