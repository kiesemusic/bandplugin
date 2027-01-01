// Notenstrom: Arranger und Hauptfenster in einem. Die Bloecke zeigen ihre echten Noten (Nachricht "strom" der Engine).
// Nah: beim Abspielen fliesst der Song an der Linie vorbei. Sonst ist immer der ganze Song zu sehen.
const modern=()=>!(BA.pc&&BA.pc.ansicht==='studio'),imStudio=()=>S.v==='home'&&!modern(),stromGross=()=>modern()&&S.v==='home'&&!S.bib;
const SM={h:0,ziel:0,nah:0,halt:false,y:0},FUSS=()=>modern()?46:0;
const FARBE={drums:'255,138,61',beats:'255,179,71',cinedrums:'255,106,77',percussion:'255,160,92',bass:'232,69,95',synbass:'255,85,119',kontrabass:'217,86,111',gtr:'255,123,84',aco:'240,168,104',nylon:'232,184,122',steel:'240,196,140',banjo:'226,176,96',ukulele:'238,190,110',harp:'214,208,150',lead:'255,210,87',pulse:'79,210,224',arp:'95,224,200',pluck:'127,230,168',pad:'143,139,255',ensemble:'111,177,255',violin:'140,196,255',viola:'122,168,245',cello:'111,155,255',choir:'215,155,255',kiese:'255,166,92',piano:'159,227,210',epiano:'143,214,232',organ:'178,160,235',churchorgan:'186,150,225',harpsichord:'200,220,170',accordion:'232,150,150',mallets:'170,232,240',brass:'255,194,77',orchbrass:'255,207,112',woodwinds:'168,220,140',harmonica:'205,200,160',soundfx:'176,168,192'};
const sfarbe=u=>FARBE[inst(u)]||'207,196,186';
/** Hoehe einer Spurzeile: wenige Spuren duerfen hoch sein, sonst wird gerollt */
const ZH=()=>modern()?Math.floor(klemm((AG.h-ZEIL()-FUSS()-22)/Math.max(1,S.tracks.length+(S.v==='inst'&&S.cur&&!spur(S.cur)?1:0)),38,82)):38;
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
function maleStrom(g,W,H,el,dt){const s=sicht(),an=laeuft(),zh=ZH(),sc=(el.closest('.arr').querySelector('[data-zeilen]')||{}).scrollTop||0,sig=[s.Z,S.X,sc,zh,W,H,nsNr,S.tracks.length,el._k].join();
 /* steht alles still, wird nichts neu gemalt */if(!an&&!funken.length&&el._s===sig&&el._b===BA.beat)return;el._s=sig;el._b=BA.beat;g.clearRect(0,0,W,H);const px=s.Z/4,X0=S.X*4,t1=X0,t2=X0+W/px,T=(BA.beat||0)*4,xp=(T-X0)*px,solo=S.tracks.some(t=>t.solo),L=S.tracks.map(t=>({u:t.u,C:t.clips,st:t.mute||solo&&!t.solo}));const P=S.probe;if(S.v==='inst'&&S.cur&&!spur(S.cur))L.push({u:S.cur,C:mitProbe(S.cur)?[{a:0,b:s.L,pat:P.pat}]:[],st:false});
 L.forEach((t,i)=>{const y=i*zh-sc;if(y>H||y+zh<0)return;const mp=mitProbe(t.u),C=mp?[{a:0,b:s.L,pat:mp.pat}]:t.C;if(!C.length)return;const N=NS[t.u]||ersatz(t.u,C),f=sfarbe(t.u),tr=istTr(inst(t.u)),ly=zh>50?17:15,nh=zh-ly-7,sp=Math.max(tr?3:7,N.hi-N.lo),h=klemm(nh*.12,1.6,5.5),st=t.st?.28:1,k0=ab(N.t,N.n,t1-16),l=Math.min(1,Math.max(...lv(t.u))*1.5);let fl=0;
  if(an&&xp>0&&!t.st&&SM.nah>.02){const G=g.createLinearGradient(0,0,xp,0);G.addColorStop(0,`rgba(${f},0)`);G.addColorStop(1,`rgba(${f},${.20*l*SM.nah})`);g.fillStyle=G;g.fillRect(0,y+3,xp,zh-6);}
  for(let k=k0;k<N.n;k++){const a=N.t[k];if(a>t2)break;const d=N.d[k],x=(a-X0)*px,w=Math.min(d*px-1,W);if(x+Math.max(w,3)<0)continue;const yy=y+ly+nh*(.93-(N.p[k]-N.lo)/sp*.86),v=N.v[k]/127,vorbei=a<T,sing=an&&vorbei&&a+d>T,al=(sing?.95:an&&vorbei&&SM.nah>.02?klemm(.52-(T-a)*.045*SM.nah,.17,.52):.34+.42*v)*st;g.fillStyle=`rgba(${f},${al.toFixed(2)})`;
   if(tr){if(px>12){g.beginPath();g.arc(x+1.5,yy,Math.max(1.3,h*.5+1.1*v),0,7);g.fill();}else g.fillRect(x,yy-h/2,Math.max(1.3,px*.15),h);}
   else{const b=Math.max(1.6,w);if(px>12&&b>4){g.beginPath();g.roundRect(x,yy-h/2,b,h,h/2);g.fill();}else g.fillRect(x,yy-h/2,b,h);if(sing){g.fillStyle=`rgba(255,255,255,${.6*st})`;g.fillRect(x,yy-h/2,Math.max(0,Math.min(xp-x,b)),h);}}
   const alt=T-a;if(an&&!t.st&&alt>=0&&alt<.4){if(fl++<4){const r=(1-alt/.4)*klemm(zh*.45,9,26)*(.5+v);g.globalCompositeOperation='lighter';g.globalAlpha=.7*(1-alt/.4);g.drawImage(glanz(f),xp-r,yy-r,2*r,2*r);g.globalAlpha=1;g.globalCompositeOperation='source-over';}if(SM.nah>.5&&alt<dt*BA.live.bpm/60&&funken.length<240)for(let j=0;j<2;j++)funken.push([xp,yy,40+Math.random()*110,(Math.random()-.5)*110,1,f]);}}
  g.globalCompositeOperation='source-over';});
 g.globalCompositeOperation='lighter';for(let i=funken.length;i--;){const q=funken[i];q[4]-=dt*2;if(q[4]<=0){funken.splice(i,1);continue;}q[0]-=q[2]*dt;q[1]+=q[3]*dt;g.fillStyle=`rgba(${q[5]},${q[4].toFixed(2)})`;g.fillRect(q[0],q[1],2,2);}g.globalCompositeOperation='source-over';}
// ---------------------------------------------------------------- Bewegung: Hoehe des Arrangers und Zoom gleiten
const stromZiel=()=>stromGross()?BH-56:ahVon();
function stromLauf(dt){if(!da||S.v==='dev')return;let neu=false;const z=stromZiel();if(!modern()||!SM.h||S.teilt||matchMedia('(prefers-reduced-motion:reduce)').matches){if(SM.h!==z){SM.h=z;neu=true;}}else if(SM.h!==z){SM.h+=(z-SM.h)*(1-Math.exp(-dt*11));if(Math.abs(SM.h-z)<1)SM.h=z;neu=true;}
 const will=stromGross()&&laeuft()&&S.vz!=='fern'&&S.vz!=='frei'&&!S.drag?1:0;if(SM.nah!==will&&!(SM.halt&&will)){SM.nah+=(will-SM.nah)*(1-Math.exp(-dt*7));if(Math.abs(SM.nah-will)<.004)SM.nah=will;if(!SM.nah&&S.vz!=='frei'){S.Z=0;S.X=0;}neu=true;}
 if(SM.nah>0&&!SM.halt){const m=SM.nah,Z0=AW/Math.max(16,laenge()+Math.max(2,Math.round(laenge()*.06))),Z1=Math.max(Z0,AW/6);S.Z=Math.exp(Math.log(Z0)+(Math.log(Z1)-Math.log(Z0))*m);S.X=Math.max(0,((BA.beat||0)-.27*AW/S.Z)*m);neu=true;}
 if(neu)zeichne();}
ANI.add(stromLauf);
/** solange die Maus im Arranger gedrueckt ist, bleibt das Bild stehen */
addEventListener('pointerdown',e=>{if(e.target.closest&&e.target.closest('.arr'))SM.halt=true;},true);for(const n of['pointerup','pointercancel','blur'])addEventListener(n,()=>{SM.halt=false;},true);
/** eine Spur ins Bild rollen */
function spurSicht(u){const r=()=>{const el=document.querySelector('[data-zeilen]');if(!el)return;const i=S.tracks.findIndex(t=>t.u===u),k=i<0?S.tracks.length:i,zh=ZH(),o=k*zh;if(o<el.scrollTop+4||o+zh>el.scrollTop+el.clientHeight-50)el.scrollTop=Math.max(0,o+zh-el.clientHeight+54);};setTimeout(r,30);setTimeout(r,360);}
const ansicht=v=>{S.bib=false;S.vz='nah';KF_.zurueckgesetzt();pcSetz({ansicht:v});gehe('home');};
/** Leiste unten links: der wichtigste Knopf immer an derselben Stelle */
function Fuss(){return html`<div class="abs row g8" style=${`left:12px;bottom:6px;height:${FUSS()-8}px;right:16px;pointer-events:none`}><button class="bibauf" style="pointer-events:auto" title="Instrument aussuchen, dafür entsteht eine neue Spur" onClick=${()=>bibAuf()}><svg width="15" height="15" viewBox="0 0 16 16" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linejoin="round"><path d="M2.5 2.5h4v4h-4zM9.5 2.5h4v4h-4zM2.5 9.5h4v4h-4zM9.5 9.5h4v4h-4z"/></svg>Alle Instrumente</button>${stromGross()&&html`<span style="pointer-events:auto"><${Seg} k l=${[['nah','Nah'],['fern','Ganzer Song']]} v=${S.vz||'nah'} set=${v=>{S.vz=v;if(v==='fern'||!laeuft()){S.Z=0;S.X=0;}z();}}/></span>`}</div>`;}
