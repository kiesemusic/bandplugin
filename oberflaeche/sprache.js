/* Sprache der Oberflaeche. Quelltext, Pattern- und Session-Namen bleiben unveraendert, uebersetzt wird erst beim Zeichnen:
   jeder sichtbare Text, jeder Tooltip und jeder Platzhalter laeuft durch sag(). Eingabefelder (value) nie. */
const SPRACHE=()=>typeof BA!=='undefined'&&BA.pc&&BA.pc.sprache==='en'?'en':'de';
const TON_EN={Des:'Db',Dis:'D#',Es:'Eb',Ges:'Gb',Fis:'F#',Gis:'G#',As:'Ab',B:'Bb',H:'B',Cis:'C#',Ais:'A#'};
const sprBau=W=>{const T=[];for(const k in W)if(k.includes('§')&&/[A-Za-zÄÖÜäöüß]{2}|[„“·+]/.test(k)){const st=k.split('§');T.push([st.join('').length,new RegExp('^'+st.map(x=>x.replace(/[.*+?^${}()|[\]\\]/g,'\\$&')).join('([^]*?)')+'$'),W[k],st.reduce((a,b)=>b.length>a.length?b:a,'')]);}return T.sort((a,b)=>b[0]-a[0]);};
const SPRT={de:sprBau(WORTE.de),en:sprBau(WORTE.en)},SPRM={de:new Map(),en:new Map()};
/* sehr kurze Muster gelten nur, wenn auch das Eingesetzte bekannt ist, sonst traefen sie eigene Namen */
const SPRENG=new Set(['§ and §','Only §','only §','§ or §']);
/** genau ein Text, ohne Rand. null = kein Eintrag */
function sagE(s,l,tief){const W=WORTE[l];if(Object.prototype.hasOwnProperty.call(W,s))return W[s];
 if(l==='en'){const m=/^([A-Ha-h](?:is|es|s|b|#)?)-(Dur|Moll)$/.exec(s);if(m){const t=m[1][0].toUpperCase()+m[1].slice(1);return(TON_EN[t]||t)+(m[2]==='Dur'?' major':' minor');}}
 {/* Anhaengsel an Namen: geaendert (*), Variation v3, Strophe 2, Verse ? */const m=/^(: ?)?(.+?)( \*| v\d+| \d+| \?| …)?$/.exec(s);if(m&&(m[1]||m[3])&&Object.prototype.hasOwnProperty.call(W,m[2]))return(m[1]||'')+W[m[2]]+(m[3]||'');}
 if(tief<4)for(const[,re,z,lit]of SPRT[l]){if(!s.includes(lit))continue;const m=re.exec(s);if(!m)continue;if(SPRENG.has(z)&&m.slice(1).some(x=>sagE(x,l,tief+1)==null))continue;let i=0;return z.replace(/§/g,()=>sagT(m[++i],l,tief+1));}
 return null;}
/** mit Rand und Notloesung: Aufzaehlungen Stueck fuer Stueck */
function sagT(s,l,tief){const m=/^(\s*)([^]*?)(\s*)$/.exec(s);if(!m[2])return s;let r=sagE(m[2],l,tief);
 if(r==null&&/[A-Za-zÄÖÜäöü]{2}/.test(m[2])&&tief<4&&/^· | · |, |: | \(|\) |\. /.test(m[2])){let da=false;const q=m[2].split(/(^· | · |, |: | \(|\) |\)$|\. )/).map((x,i)=>{if(i%2||!x)return x;const y=sagE(x,l,tief+1);if(y!=null)da=true;return y??x;});if(da)r=q.join('');}
 if(r==null)r=l==='en'?m[2].replace(/„([^“]*)“/g,'“$1”').replace(/^„$/,'“').replace(/(\d),(\d)/g,/^[^A-Za-z]*\d+,\d+( ?(dB|k?Hz|s|ms|x|%|BPM))?$/.test(m[2])?'$1.$2':'$1,$2'):m[2];
 if(l==='de')r=r.replace(/„([^“]+)“/g,(a,x)=>{const y=sagE(x,l,4);return y==null?a:'„'+y+'“';});
 return m[1]+r+m[3];}
function sag(s,l=SPRACHE()){if(typeof s!=='string'||!s)return s;const M=SPRM[l];let r=M.get(s);if(r===undefined){r=sagT(s,l,0);if(M.size>6000)M.clear();M.set(s,r);if(typeof SPRLOG!=='undefined')SPRLOG(s,r,l);}return r;}
/* Namen der mitgelieferten Sessions erscheinen in beiden Sprachen englisch, gespeichert bleibt der alte Name. SESDOPPEL: heissen genauso wie ein Pattern oder Klang, deshalb nur dort, wo sicher eine Session gemeint ist */
const SESDOPPEL={'Herzschlag':'Heartbeat','Alle zusammen':'All Together','Nordlicht':'Northern Lights','Tiefsee':'Deep Sea','Kinderzimmer':"Children's Room"},sesT=n=>SESDOPPEL[n]||n,/** im Eingabefeld */sesFN=n=>SESDOPPEL[n]||WORTE.de[n]||n,/** zurueck vom Eingabefeld zum gespeicherten Namen */sesNR=n=>{const q=(n||'').trim();if(typeof KAT==='undefined')return q;const s=KAT.find(s=>s.n!==q&&sesFN(s.n)===q);return s?s.n:q;};
/** Suchtext: gespeicherter und angezeigter Name */
const suchT=(...x)=>x.filter(Boolean).map(y=>y+' '+sag(y,'de')+' '+sag(y,'en')).join(' ').toLowerCase();
/* der gleiche Text ohne Eintrag: dann lassen sich nebeneinander liegende Stuecke einzeln uebersetzen */
const sagGanz=(s,l)=>{const m=/^(\s*)([^]*?)(\s*)$/.exec(s),r=m[2]?sagE(m[2],l,0):null;return r==null?null:m[1]+r+m[3];};
const sprKind=(c,l)=>{if(typeof c==='string')return sag(c,l);if(!Array.isArray(c))return c;const o=[];for(let i=0;i<c.length;i++){const t=x=>typeof x==='string'||typeof x==='number';if(!t(c[i])){o.push(sprKind(c[i],l));continue;}let j=i;while(j+1<c.length&&t(c[j+1]))j++;if(j>i){const g=sagGanz(c.slice(i,j+1).join(''),l);if(g!=null){o.push(g);for(let k=i+1;k<=j;k++)o.push(null);i=j;continue;}}for(let k=i;k<=j;k++)o.push(typeof c[k]==='string'?sag(c[k],l):c[k]);i=j;}return o;};
const SPRA=['title','aria-label','placeholder'],sprH=l=>function(t,p,...c){if(typeof t==='string'&&t!=='style'&&t!=='script'){if(p)for(const a of SPRA)if(typeof p[a]==='string'){const n=sag(p[a],l);if(n!==p[a])p={...p,[a]:n};}
  if(p&&p.children!==undefined&&!c.length)p={...p,children:sprKind(p.children,l)};c=sprKind(c,l);}return htmPreact.h(t,p,...c);};
/* je Sprache ein eigenes html, weil htm feste Teile zwischenspeichert */
const HTML={de:htmPreact.htm.bind(sprH('de')),en:htmPreact.htm.bind(sprH('en'))};
{const P=CanvasRenderingContext2D.prototype,f=P.fillText;P.fillText=function(t,...r){return f.call(this,typeof t==='string'&&/[A-Za-z]{3}/.test(t)?sag(t):t,...r);};}
/** Umschalter: gilt sofort und fuer jedes Projekt auf diesem PC */
function SprWahl({ohne}){const l=SPRACHE();return HTML[l]`<div class="row g6" title="Sprache der Oberfläche und aller Hilfetexte">${!ohne&&HTML[l]`<span class="klein grau">Sprache</span>`}<div class="seg k">${[['de','Deutsch'],['en','English']].map(([a,n])=>HTML[l]`<button class=${a===l?'an':''} aria-pressed=${a===l} onClick=${()=>{pcSetz({sprache:a});document.documentElement.lang=a;}}>${n}</button>`)}</div></div>`;}
