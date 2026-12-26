// Kiese als Figur: wann er was tut. Studio, Instrumentenansicht, Klicks, Leerlauf, Uebersteuerung, Bypass, Lippen
const KF_=(()=>{
const EV={Look:4.6,Watch:3.9,Cross:3.5,Floor:5.2,Clip:2.6,Bypass:2.4,Return:2.15,Wave:2.65,Shake:2.25,Fist:3.15,Storm:14},HALT=['Cross','Floor','Bypass'];
// Schlag, auf dem die Bewegung ihren Tiefpunkt hat (aus den Kurven gemessen). TAKTE: so viele Schlaege hat ein Clip
const PHASE={StudioNod:.042,Headbang:.083,Clap:0,Horns:0,VocalNod:.03,Groove:.333,DanceMid:.333,DanceBig:.34,Dumbheads:0,Emotion:0,High:0,Wide:0,Low:0,Sing:0};
const K={clip:'Studio',t:0,rueck:false,gewinkt:false,klicks:0,stempel:0,still:0,stufe:0,byp:false,clipAb:0,clipN:0,dreh:0,drehZ:0,zieh:null,uhr:0,mund:[0,0,0,0,0,0],dumm:0,feld:null,host:null,ms:0,qual:1,fps:0,modus:'Idle',modusZ:0,seit:0};
const now=()=>performance.now()/1000;
const FELD=[626,64,340,350],WEIT=[626,0,814,488];
function spiel(c,d=.25){if(K.clip===c&&!K.rueck)return;AV.merkAlt(d);K.clip=c;K.t=0;K.rueck=false;}
// ---- Musik: was laeuft gerade
const story=()=>S.probe&&S.probe.t==='story'?S.story:S.quelle;
function metal(){const s=story();if(s&&/^Metal/.test(s.g))return true;const p=S.probe;if(p&&p.t==='pat'&&inst(p.u)==='gtr')return(muster(p.u)[p.pat]||{}).k==='Metal';if(s)return false;const b=BA.beat||0;return S.tracks.some(t=>inst(t.u)==='gtr'&&!t.mute&&t.clips.some(c=>c.a<=b&&c.b>b&&(muster(t.u)[c.pat]||{}).k==='Metal'));}
function tanz(){if(metal())return'Headbang';const s=story(),p=teil(BA.beat||0),ref=p&&(p.t===1||p.t===6);if(ref&&s){if(s.g==='Rock'&&(p.b-p.a<8||(BA.beat-p.a)>=(p.b-p.a)/2))return'Horns';if((s.m||[]).some(m=>/Fröhlich|Euphorisch|Tanzbar|Sommerlich/.test(m)))return'Clap';}return'StudioNod';}
/** Stelle im Clip aus dem Schlag des Songs. Sehr schnelle Songs halb so schnell, aber immer auf dem Schlag */
function taktLage(c){const bpm=BA.live.bpm||120,b=(BA.beat||0)*4+.022*bpm/60;let q=b+(PHASE[c]||0);if(c==='Clap')q=(b+1)/2;else if(bpm>(c==='Headbang'?176:158))q=b/2+(PHASE[c]||0);else if(['Emotion','Sing','High','Wide','Low','Dumbheads'].includes(c)&&bpm>100)q=b/2;return((q%8)+8)%8/8;}
// ---- Mund: die Aufnahme, die man gerade hoert, fuehrt
const M={k:null,p:0,ts:0,dumm:false};
function mundDa(d){if(!d){M.k=null;return;}M.k=d[0];M.p=d[1];M.ts=performance.now();M.dumm=!!d[2];}
function mundZiel(){const J=AV.J,F=J.mund.presets;if(!M.k||performance.now()-M.ts>250)return null;const c=J.cues[M.k],p=M.p+Math.min(120,performance.now()-M.ts)+18;if(!c){const a=M.k==='?'?'O':{XBO:'O',XDO:'U',XDH:'A',XOO:'U',XLO:'O',XMH:'M',XOS:'U',XOP:'O'}[M.k.split(';')[0]]||'R';return F[a];}
 if(p<=c[0][0])return F.R;const l=c[c.length-1];if(p>=l[0])return c.length>8&&/^X(OO|LO|MH|OS|OP)/.test(M.k)?F[c[c.length-3][1]]:F.R;let a=0,b=c.length-1;while(a+1<b){const m=(a+b)>>1;if(c[m][0]<=p)a=m;else b=m;}const x=c[a],y=c[b],u=(p-x[0])/(y[0]-x[0]),m=u*u*(3-2*u);return F.R.map((_,i)=>F[x[1]][i]*x[2]*(1-m)+F[y[1]][i]*y[2]*m);}
const singt=()=>!!M.k&&performance.now()-M.ts<250;
// ---- Klicks, nur im Studio: einmal winken und dann sein Instrument oeffnen. Wer weiterklickt, aergert ihn
function klick(){const n=now();if(K.clip==='Storm'||S.v!=='home')return;if(n-K.stempel>2.2)K.klicks=0;K.stempel=n;K.klicks++;K.gewinkt=true;K.still=K.stufe=0;const e={1:'Wave',5:'Shake',10:'Fist',15:'Storm'}[K.klicks];K.auf=K.klicks<5?n+1.35:0;if(e)spiel(e,.12);if(e==='Storm')K.klicks=0;}
const zurueckgesetzt=()=>{K.klicks=0;K.auf=0;};
/** Zeiger auf Figur oder Stuhl: kurzer Klick auf die Figur zaehlt, Ziehen dreht den Stuhl */
function druck(e){if(!AV.ok||e.button)return;const r=AV.cv.getBoundingClientRect(),x=(e.clientX-r.left)/r.width,y=(e.clientY-r.top)/r.height;if(x<0||y<0||x>1||y>1)return;bild(0);const wer=AV.treffer(x,y);if(!wer)return false;e.preventDefault();e.stopPropagation();const X=e.clientX,Y=e.clientY,d0=K.drehZ;let mv=false;const raum=S.v==='home';if(!raum)return true;
 const m=q=>{const dx=q.clientX-X;if(!mv&&Math.hypot(dx,q.clientY-Y)<5)return;mv=true;if(raum&&!['Storm','Floor','Bypass','Return'].includes(K.clip))K.drehZ=d0+dx/KF*.0125;},u=()=>{removeEventListener('pointermove',m);removeEventListener('pointerup',u);K.zieh=null;if(!mv&&wer==='figur')klick();else if(mv){K.stand=1;const v=Math.PI*2;if(Math.abs(K.drehZ)>v){const w=Math.trunc(K.drehZ/v)*v;K.drehZ-=w;K.dreh-=w;}}zeichne();};K.zieh=1;addEventListener('pointermove',m);addEventListener('pointerup',u);return true;}
// ---- ein Bild
function wahlInstrument(){const an=laeuft();if(!an)return'Idle';if(!singt()){return K.letztGesungen&&now()-K.letztGesungen<1.6?K.modus:'VocalNod';}K.letztGesungen=now();const[a,n]=M.k.split(';');if(M.dumm||a==='XDH')return'Dumbheads';if(a==='XBO'||a==='XDO')return(BA.live.bpm||120)<96?'Groove':(BA.beat||0)%16<8?'DanceMid':'DanceBig';const t=now();if(+n<66)K.hochAb=t;if(+n>41)K.tiefAb=t;if(+n>=71&&t-K.hochAb>.35)return'Wide';if(t-K.hochAb>.6)return'High';if(t-K.tiefAb>1.2)return'Low';if(a==='XMH'||a==='XOS')return'Emotion';if(a==='XOP')return'High';return a==='XLO'?'VocalNod':'Sing';}
function denke(dt){const L=BA.live,an=laeuft(),raum=S.v==='home';if(K.auf&&raum&&now()>=K.auf){K.auf=0;K.klicks=0;oeffne('kiese','spiel');return;}if(K.sicht!==S.v){K.sicht=S.v;K.still=K.stufe=0;K.rueck=false;K.dreh=raum?K.drehZ:0;K.clip=raum?(L.byp?'Bypass':'Studio'):'Idle';K.t=raum&&L.byp?EV.Bypass:0;K.byp=!!L.byp;AV.merkAlt(.01);}const sig=an||(L.s&&Math.max(L.s[0],L.s[1])>.004),ev=EV[K.clip];
 if(!!L.byp!==K.byp){K.byp=!!L.byp;if(raum&&K.clip!=='Storm')spiel(K.byp?'Bypass':'Return',.2);}
 if(!K.gewinkt&&raum&&!K.byp){K.gewinkt=true;if(!an){spiel('Wave',.01);return;}}
 // Uebersteuerung: mehrere Meldungen hintereinander, danach Pause, bis es wieder vorkommt
 if((L.sp0||0)>1.22){K.clipN=Math.min(40,K.clipN+dt*25);K.leise=0;}else{K.leise=(K.leise||0)+dt;if(K.leise>1.5)K.clipN=0;}if(K.clipN>5&&now()>K.clipAb&&raum&&!K.byp&&(!ev||['Look','Watch','Cross'].includes(K.clip))){K.clipAb=now()+14;K.clipN=0;spiel('Clip',.15);return;}
 if(ev){K.t+=(K.rueck?-1:1)*dt;if(K.rueck&&K.t<=0){K.rueck=false;spiel('Studio',.2);}else if(K.t>=ev&&!K.rueck){if(HALT.includes(K.clip)){K.t=ev;}else{const b=K.byp&&raum;spiel(b?'Bypass':raum?'Studio':'Idle',.3);if(b)K.t=EV.Bypass;}}}else K.t+=dt;
 if(sig){if(K.stufe){if(K.clip==='Floor')K.rueck=true;else if(['Look','Watch','Cross'].includes(K.clip))spiel('Studio',.3);}K.still=K.stufe=0;}else if(raum&&!K.byp){K.still+=dt;const n=[10,30,60,120][K.stufe];if(n&&K.still>=n&&(!EV[K.clip]||K.clip==='Cross')){spiel(['Look','Watch','Cross','Floor'][K.stufe++],.3);return;}}
 if(EV[K.clip])return;let c;if(raum)c=an?tanz():'Studio';else{c=wahlInstrument();if(c!==K.modus&&now()-K.modusZ<(c==='Dumbheads'||K.modus==='Dumbheads'||K.modus==='Idle'||K.modus==='VocalNod'?.25:2.4))c=K.modus;else if(c!==K.modus){K.modus=c;K.modusZ=now();}}
 if(raum&&c!==K.clip&&now()-K.seit<1.2&&K.clip!=='Studio'&&an)c=K.clip;if(c!==K.clip){spiel(c,.35);K.seit=now();}}
function bild(dt){if(!AV.ok||!K.host||!K.host.isConnected)return;const raum=S.v==='home',ev=EV[K.clip],L=AV.J.clips[K.clip];if(!L)return;let u;if(ev)u=K.t/ev;else if(K.clip==='Studio'||K.clip==='Idle')u=K.t/L.s%1;else u=laeuft()?taktLage(K.clip):K.t/L.s%1;AV.probe(K.clip,u);
 // Stuhl: folgt der Maus mit etwas Schwung, fuer grosse Gesten dreht er sich nach vorn
 const vorn=['Storm','Floor','Bypass','Return'].includes(K.clip)||!raum;const z=vorn?0:K.drehZ;if(vorn&&raum&&['Storm','Floor'].includes(K.clip))K.drehZ=Math.abs(K.drehZ)<.02?0:K.drehZ*Math.exp(-dt*5);let dz=z-K.dreh;K.dreh+=dz*(1-Math.exp(-dt*(K.zieh?22:7)));if(!raum)K.dreh=0;
 // Gesicht: Gesten bringen ihre Mimik mit, gesungene Laute gehen vor
 const W=AV.lage.w,g=mundZiel(),c=K.mund,k=g||[0,0,0,0,0,0];for(let i=0;i<6;i++)c[i]+=(k[i]-c[i])*(1-Math.exp(-dt/(i===3?.012:g?.024:.06)));K.dumm+=((g&&M.dumm?1:0)-K.dumm)*(1-Math.exp(-dt/.07));const d=K.dumm,X=v=>v<.0004?0:v;if(g||c.some(v=>v>.002)||d>.002){const a=g?1:Math.max(...c)*0+Math.min(1,c.reduce((s,v)=>s+v,0)*3);W[0]=W[0]*(1-a)+X(c[0])*(1-.31*d);W[2]=X(c[1])*(1-.5*d);W[5]=X(c[2])*(1-.55*d);W[6]=X(c[3])*(1-d);W[7]=X(c[4])*(1-d);W[8]=X(c[5]);W[1]=Math.max(W[1]*(1-a),d);W[4]*=1-Math.max(a,d);W[3]*=1-d;W[9]=d*Math.min(1,c[3]+.94*c[4]);}
 K.uhr+=dt;const ph=K.uhr%11.2;let bl=0;for(const t of[2.17,5.83,6.14,9.97])bl=Math.max(bl,Math.exp(-(((ph-t)/.074)**2)));let gr=K.clip==='Wide'?1:0;const E=AV.J.ev[K.clip];if(E){const p=klemm(K.t/E.s,0,1)*(E.f.length-1),i=Math.floor(p),j=Math.min(E.f.length-1,i+1),r=p-i;bl=Math.max(bl,E.f[i][0]*(1-r)+E.f[j][0]*r);gr=E.f[i][1]*(1-r)+E.f[j][1]*r;}K.zu=(K.zu||0)+((K.clip==='Emotion'?1:0)-(K.zu||0))*(1-Math.exp(-dt*7));bl=Math.max(bl,K.zu);
 const R=raum?(K.clip==='Storm'?WEIT:FELD):[0,0,K.w,K.h],nur=!raum,q=Math.min(raum?(K.clip==='Storm'?2:3):2.6,KF*(devicePixelRatio||1)*(raum?(K.clip==='Storm'?1.5:2):1.6))*K.qual;/* feiner rechnen als angezeigt, das glaettet auch die Textur */const st=AV.cv.style;if(K.rs!==R.join()+nur){K.rs=R.join()+nur;st.left=R[0]+'px';st.top=R[1]+'px';st.width=R[2]+'px';st.height=R[3]+'px';st.webkitMaskImage=st.maskImage=nur?'linear-gradient(180deg,#000 80%,transparent 99%)':'';}
 const o={raum,rect:R,px:R[2]*q,py:R[3]*q,dreh:K.dreh,stuhl:raum,schatten:raum,nur,gesicht:W,augen:[6*Math.tanh(5*Math.sin(K.uhr*1.43)),2.3*Math.sin(K.uhr*2),bl],gross:gr,ton:raum?[.90,.80,.93]:[1,1,1]};
 if(raum){if(K.clip==='Storm')o.wegX=2.95;}else{o.kam=[.118,.68,K.clip==='Low'?6.3:5.35];const b=u*8;o.tief=K.clip==='Low'?1.42*(1-Math.cos(b*Math.PI/2))*.5:0;}
 AV.male(o,dt);}
/** kleines Kopfbild fuer Listen und Spuren, einmal aus der Figur gerechnet */
AV.nach(()=>{AV.probe('Idle',0);AV.male({raum:false,rect:[0,0,200,200],px:200,py:200,kam:[.118,-.05,3.7],nur:true,gesicht:AV.lage.w,augen:[0,0,0]},0);const c=document.createElement('canvas');c.width=c.height=120;const x=c.getContext('2d');x.imageSmoothingQuality='high';x.drawImage(AV.cv,0,0,120,120);BA.kIcon=c.toDataURL();zeichne();});
let zl=0,mess=0,mn=0,pause=0;
/** haengt an der Bildschleife der Oberflaeche. Ruhend 30 Bilder, mit Musik volle Rate, unsichtbar gar nichts */
ANI.add(dt=>{if(!AV.ok||!K.host||!K.host.isConnected||document.hidden){mess=mn=0;return;}
 // Bildrate der ganzen Oberflaeche beobachten. Wird es eng, zuerst groebere Figur, dann seltener zeichnen: Bedienung geht vor
 mess+=dt;mn++;if(mess>1.5){const f=mn/mess;K.fps=f;if(f<27){if(K.qual>.55)K.qual=Math.max(.5,K.qual*.72);else pause=Math.min(.5,Math.max(.05,pause*1.7));}else if(f>50&&pause)pause=pause<.06?0:pause*.7;mess=mn=0;}
 zl+=dt;const voll=laeuft()||K.zieh||(EV[K.clip]&&!HALT.includes(K.clip));if(zl<Math.max(voll?0:.031,pause))return;const d=Math.min(.5,zl);zl=0;const a=performance.now();denke(d);bild(d);K.ms+=(performance.now()-a-K.ms)*.05;});
/** Platz fuer die eine Leinwand: wandert zwischen Studio und Instrument */
function Platz({w,hh,raum}){const r=useRef();useEffect(()=>{const el=r.current,rein=()=>{if(!r.current)return;K.host=el;K.w=w;K.h=hh;K.rs='';el.appendChild(AV.cv);};AV.nach(rein);if(!AV.ok&&BA.avatar)AV.lade();return()=>{if(K.host===el)K.host=null;};},[w,hh,raum]);return html`<div ref=${r} class="abs" style=${raum?'left:0;top:0;width:1440px;height:488px;pointer-events:none;z-index:2':`left:0;top:0;width:${w}px;height:${hh}px`}></div>`;}
return{K,M,druck,mundDa,Platz,zurueckgesetzt,spiel,denke,bild,FELD};})();
