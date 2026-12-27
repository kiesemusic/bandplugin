// Kiese als Echtzeitfigur: eigener kleiner WebGL2-Renderer. Liest BandArchitect_Kiese.km (aus KM_B18_Studio.glb gewandelt), kennt nur Zahlen, keine Bibliothek
const AV=(()=>{
let g=null,cv=null,J=null,P={},ok=false,laedt=false,fehlt=false,verloren=false,platz=null,bereit=[];const Z=()=>performance.now()/1000;
// ---- kleine Mathematik, alles spaltenweise
const E4=()=>[1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1];
function mul(a,b,o){for(let i=0;i<16;i++){const c=i&3,k=i-c;o[i]=a[c]*b[k]+a[c+4]*b[k+1]+a[c+8]*b[k+2]+a[c+12]*b[k+3];}return o;}
function ausQT(q,k,t,j,o){const x=q[k],y=q[k+1],z=q[k+2],w=q[k+3];o[0]=1-2*(y*y+z*z);o[1]=2*(x*y+z*w);o[2]=2*(x*z-y*w);o[3]=0;o[4]=2*(x*y-z*w);o[5]=1-2*(x*x+z*z);o[6]=2*(y*z+x*w);o[7]=0;o[8]=2*(x*z+y*w);o[9]=2*(y*z-x*w);o[10]=1-2*(x*x+y*y);o[11]=0;o[12]=t[j];o[13]=t[j+1];o[14]=t[j+2];o[15]=1;return o;}
const drehY=(a,z)=>{const c=Math.cos(a),s=Math.sin(a);return[c,0,-s,0,0,1,0,0,s,0,c,0,-s*z,0,z-c*z,1];};
const VS=`#version 300 es
precision highp float;precision highp int;precision highp isampler2D;
layout(location=0) in vec3 p;layout(location=1) in vec3 n;layout(location=2) in vec2 uv;layout(location=3) in vec3 c;layout(location=4) in uvec4 j;
uniform mat4 kn[52];uniform mat4 M;uniform mat3 Nm;uniform float S,ms,ns;uniform int nm;uniform highp isampler2D mp;uniform highp isampler2D mn;uniform float w[10];
out vec3 N,K,local;out vec2 st;
void main(){vec3 q=p*S,a=n/127.;if(gl_VertexID<nm)for(int i=0;i<10;i++)if(w[i]>.0005){int k=gl_VertexID+i*nm;ivec2 t=ivec2(k&2047,k>>11);q+=vec3(texelFetch(mp,t,0).xyz)*(ms*w[i]);a+=vec3(texelFetch(mn,t,0).xyz)*(ns*w[i]);}
float f=float(j.z)/255.;mat4 b=kn[j.x]*f+kn[j.y]*(1.-f);gl_Position=M*(b*vec4(q,1.));N=Nm*(mat3(b)*a);K=c;st=uv.x>1.?vec2(-1.):uv*(65535./65000.);local=p*S;}`;
const FS=`#version 300 es
precision highp float;in vec3 N;in vec3 K;in vec2 st;in vec3 local;out vec4 frag;uniform sampler2D skin;uniform sampler2D vorn;uniform vec3 eyes;uniform float wide;uniform vec3 ton;uniform float alfa;uniform vec4 feld;uniform float raum;uniform float glatze;uniform float geist;
vec4 haut(vec2 q){return texture(skin,q,raum>.5?-.8:-.35);}
void main(){vec3 n=normalize(N);if(n.z<0.)n=-n;
float l=max(dot(n,normalize(vec3(-.5,.75,.9))),0.);
vec3 rim=mix(vec3(.09,.66,.95),vec3(.98,.19,.53),smoothstep(-.4,.4,n.x));
if(eyes.z>.26&&st.x<0.&&abs(local.x)<.72&&abs(local.x)>.18&&local.y>-.05&&local.y<.27&&K.r>.87)discard;
float deck=1.;if(raum>.5){deck=1.-texture(vorn,feld.xy+vec2(gl_FragCoord.x,-gl_FragCoord.y)*feld.zw).r;if(deck<.02)discard;}
vec3 alb=K;float grain=fract(sin(dot(floor(local*670.),vec3(73.23,31.12,26.57)))*43856.3)-.5;if(raum>.5)grain=0.;
if(st.x>-.5){alb=haut(st).rgb;
vec2 dims=vec2(2048.,5120.);vec2 px=st*dims;vec2 mitte=vec2(px.x<1024.?850.:1198.,591.);vec2 eye=px-mitte;
if(abs(eye.x)<105.&&abs(eye.y)<65.){
if(wide>0.){float fall=1.-smoothstep(.42,1.,length(eye/vec2(128.,65.)));vec2 e2=eye/vec2(1.+.24*fall*wide,1.+.62*fall*wide);eye=e2;alb=haut((e2+mitte)/dims).rgb;}
float edge=eye.x/88.;float arch=clamp(1.-edge*edge,0.,1.);
float lid=13.+3.*abs(edge)-43.*arch;float bottom=16.+16.*arch;
float cover=smoothstep(lid-5.,lid+3.,eye.y)*(1.-smoothstep(bottom-3.,bottom+5.,eye.y))*smoothstep(.0,.18,arch);
vec3 pupil=haut((eye+mitte)/dims-eyes.xy/dims*(1.-smoothstep(35.,80.,abs(eye.x)))).rgb;
alb=mix(alb,pupil,cover);
float line=mix(lid,bottom-5.,eyes.z);
vec3 flesh=haut(vec2(st.x,(591.+lid-11.-max(0.,line-eye.y)*.32)/5120.)).rgb;
float zone=smoothstep(lid-13.,lid-3.,eye.y)*(1.-smoothstep(bottom+2.,bottom+12.,eye.y))*smoothstep(0.,.26,arch);
float crease=exp(-pow(abs(eye.y-line)*.25,2.));
alb=mix(alb,flesh*(1.08-.52*crease),zone*(1.-smoothstep(line+2.,line+7.,eye.y))*smoothstep(.0,.18,eyes.z));}
if(glatze>.5&&st.y<.5&&local.y>.2){float g=smoothstep(.30,.52,local.y+.10*abs(local.x));alb=mix(alb,vec3(.80,.60,.51)*(1.+.06*grain),g);}
if(st.y<.50){if(st.y>.30&&st.y<.4616){alb*=1.-.32*smoothstep(-.58,.14,local.z)*(smoothstep(-2.01,-1.26,local.y))*(1.-smoothstep(.2,.72,abs(local.x)));}if(st.y<.27)alb*=1.-.19*smoothstep(.22,.6,local.y);if(st.y<.27)alb*=1.-.12*smoothstep(-.58,.14,local.z)*(1.-smoothstep(-1.23,-.86,local.y));}
else if(st.y<.8&&st.x>.625){alb+=grain*.026;alb*=.85+.22*l;}}else{alb+=grain*.031;}
if(local.y<-8.37&&local.y>-17.67&&abs(local.x)<1.99&&st.x<0.){alb*=1.-.16*(1.-smoothstep(.0,.54,abs(local.x)))*(smoothstep(-10.8,-9.6,local.y));alb*=1.-.29*smoothstep(-8.97,-8.39,local.y);}
float shiny=local.y<-2.05?.39:1.;if(st.y>.5&&st.y<.795&&st.x>.625&&local.y>-3.1){shiny=.28*smoothstep(.55,1.58,abs(local.x));alb=mix(vec3(.085,.087,.124),alb,smoothstep(-3.1,-2.62,local.y));}
vec3 c=alb*(.68+.419*l)+rim*pow(1.-n.z,2.4)*.51*shiny+.062*shiny*pow(max(dot(n,normalize(vec3(-.3,.44,1.))),0.),30.);
c*=ton*geist;frag=vec4(c*deck,alfa*geist*deck);}`;
const VB=`#version 300 es
layout(location=0) in vec2 e;uniform mat4 M;uniform vec4 o;out vec2 u;void main(){u=e;gl_Position=M*vec4(o.x+e.x*o.z,-18.80,o.y+e.y*o.w,1.);}`;
// Requisiten: eigene kleine Netze mit fester Farbe, gleiche Beleuchtung und gleiche Verdeckung wie die Figur
const VR=`#version 300 es
layout(location=0) in vec3 p;layout(location=1) in vec3 n;layout(location=2) in vec3 c;uniform mat4 M;uniform mat4 A;uniform mat3 Nm;out vec3 N;out vec3 K;void main(){gl_Position=M*(A*vec4(p,1.));N=Nm*(mat3(A)*n);K=c;}`;
const FR=`#version 300 es
precision highp float;in vec3 N;in vec3 K;out vec4 frag;uniform sampler2D vorn;uniform vec4 feld;uniform vec3 ton;uniform float alfa;uniform float maske;void main(){vec3 n=normalize(N);if(n.z<0.)n=-n;float deck=1.;if(maske>.5){deck=1.-texture(vorn,feld.xy+vec2(gl_FragCoord.x,-gl_FragCoord.y)*feld.zw).r;if(deck<.02)discard;}float l=max(dot(n,normalize(vec3(-.5,.75,.9))),0.);vec3 rim=mix(vec3(.09,.66,.95),vec3(.98,.19,.53),smoothstep(-.4,.4,n.x));vec3 c=K*(.62+.46*l)+rim*pow(1.-n.z,2.4)*.4+.10*pow(max(dot(n,normalize(vec3(-.3,.44,1.))),0.),30.);float a=alfa<.9?alfa*(.5+1.3*pow(1.-n.z,1.5)):alfa;a=min(a,.98);frag=vec4(c*ton*a*deck,a*deck);}`;
const FB=`#version 300 es
precision highp float;in vec2 u;out vec4 frag;uniform float st;uniform sampler2D vorn;uniform vec4 feld;void main(){float d=length(u);float a=st*pow(max(0.,1.-d),1.6);a*=1.-texture(vorn,feld.xy+vec2(gl_FragCoord.x,-gl_FragCoord.y)*feld.zw).r;frag=vec4(0.,0.,0.,a);}`;
function prog(v,f){const p=g.createProgram();for(const[t,s]of[[g.VERTEX_SHADER,v],[g.FRAGMENT_SHADER,f]]){const k=g.createShader(t);g.shaderSource(k,s);g.compileShader(k);if(!g.getShaderParameter(k,g.COMPILE_STATUS)&&!g.isContextLost())throw Error(g.getShaderInfoLog(k));g.attachShader(p,k);}g.linkProgram(p);if(!g.getProgramParameter(p,g.LINK_STATUS)&&!g.isContextLost())throw Error(g.getProgramInfoLog(p));const u={};const n=g.getProgramParameter(p,g.ACTIVE_UNIFORMS);for(let i=0;i<n;i++){const x=g.getActiveUniform(p,i).name.replace('[0]','');u[x]=g.getUniformLocation(p,x);}return{p,u};}
const MB=[.72,-1.75,-.25,-.35];let IDX;let pr,pg,pb,va,vb,rq,rt,rw,knoten,lage,gl_,FM,FN,W_=new Float32Array(10),VOR=0;
async function aufbau(B){const dv=new DataView(B);if(dv.getUint32(0,false)!==0x4B4D4156)throw Error('Datei');const n=dv.getUint32(8,true);J=JSON.parse(new TextDecoder().decode(new Uint8Array(B,12,n)));const O=12+n,A=k=>{const[o,t,c]=J.d[k];return new({'<i2':Int16Array,'<u2':Uint16Array,'|i1':Int8Array,'|u1':Uint8Array,'<f4':Float32Array,'<u4':Uint32Array}[t])(B,O+o,c);};
 const [o,,c]=J.d.tex,bild=await createImageBitmap(new Blob([new Uint8Array(B,O+o,c)],{type:'image/webp'}),{premultiplyAlpha:'none',colorSpaceConversion:'none'});const vor=new Image();vor.src='a/studio_vorn.webp';await vor.decode().catch(()=>{});
 pg=prog(VS,FS);pb=prog(VB,FB);pr=prog(VR,FR);g.useProgram(pr.p);g.uniform1i(pr.u.vorn,3);va=g.createVertexArray();g.bindVertexArray(va);const buf=(k,i,s,t,no,int)=>{g.bindBuffer(g.ARRAY_BUFFER,g.createBuffer());g.bufferData(g.ARRAY_BUFFER,A(k),g.STATIC_DRAW);g.enableVertexAttribArray(i);if(int)g.vertexAttribIPointer(i,s,t,0,0);else g.vertexAttribPointer(i,s,t,no,k==='p'?8:k==='u'?4:4,0);};
 buf('p',0,3,g.SHORT,false);buf('n',1,3,g.BYTE,false);buf('c',3,3,g.UNSIGNED_BYTE,true);buf('j',4,4,g.UNSIGNED_BYTE,false,true);
 // uv: 65535 heisst ohne Bild. Normiert waere das 1.0, darum eigener Weg ueber den Wert groesser 1
 {const u=A('u'),f=new Float32Array(u.length);for(let i=0;i<u.length;i++)f[i]=u[i]===65535?2:u[i]/65535;g.bindBuffer(g.ARRAY_BUFFER,g.createBuffer());g.bufferData(g.ARRAY_BUFFER,f,g.STATIC_DRAW);g.enableVertexAttribArray(2);g.vertexAttribPointer(2,2,g.FLOAT,false,0,0);}
 g.bindBuffer(g.ELEMENT_ARRAY_BUFFER,g.createBuffer());{/* Cap in der Fernansicht ans Ende sortieren, damit man sie weglassen kann */const X=A('i'),c=A('c'),u=A('u'),p=A('p'),[o,n]=J.teile[1],q=X.slice(o,o+n),a=[],b=[],cap=i=>{if(u[i*2]!==65535)return false;const y=p[i*4+1]*J.S,r=c[i*4],v=c[i*4+1],w=c[i*4+2];return y>.12&&((r===21&&v===21&&w===35)||y>.42);};/* Mund und Zaehne aus der feinen Nahansicht: in der vereinfachten Figur sind obere und untere Zaehne verschmolzen und ziehen beim Oeffnen Faeden */const mu=i=>{const x=p[i*4]*J.S-.115,y=p[i*4+1]*J.S,z=p[i*4+2]*J.S;return Math.abs(x)<MB[0]&&y>MB[1]&&y<MB[2]&&z>MB[3];};{const[o0,n0]=J.teile[0];for(let i=o0;i<o0+n0;i+=3)if(mu(X[i])||mu(X[i+1])||mu(X[i+2]))a.push(X[i],X[i+1],X[i+2]);J.mundN=a.length/3;}for(let i=0;i<n;i+=3){if(mu(q[i])&&mu(q[i+1])&&mu(q[i+2]))continue;const t=cap(q[i])&&cap(q[i+1])&&cap(q[i+2])?b:a;t.push(q[i],q[i+1],q[i+2]);}IDX=new Uint32Array(X.length+a.length+b.length);IDX.set(X);IDX.set(a,X.length);IDX.set(b,X.length+a.length);J.teile[1]=[X.length,a.length+b.length];J.ohneCap=a.length;{const N=A('n'),f=[];for(const i of b)f.push(p[i*4]*J.S-.11,p[i*4+1]*J.S-.95,p[i*4+2]*J.S-.3,N[i*4]/127,N[i*4+1]/127,N[i*4+2]/127,c[i*4]/255,c[i*4+1]/255,c[i*4+2]/255);J.cap=f;}}g.bufferData(g.ELEMENT_ARRAY_BUFFER,IDX,g.STATIC_DRAW);g.bindVertexArray(null);
 vb=g.createVertexArray();g.bindVertexArray(vb);g.bindBuffer(g.ARRAY_BUFFER,g.createBuffer());g.bufferData(g.ARRAY_BUFFER,new Float32Array([-1,-1,1,-1,-1,1,1,1]),g.STATIC_DRAW);g.enableVertexAttribArray(0);g.vertexAttribPointer(0,2,g.FLOAT,false,0,0);g.bindVertexArray(null);
 const tx=(e)=>{const t=g.createTexture();g.activeTexture(g.TEXTURE0+e);g.bindTexture(g.TEXTURE_2D,t);return t;};g.pixelStorei(g.UNPACK_ALIGNMENT,1);
 tx(0);g.texImage2D(g.TEXTURE_2D,0,g.RGBA,g.RGBA,g.UNSIGNED_BYTE,bild);g.generateMipmap(g.TEXTURE_2D);g.texParameteri(g.TEXTURE_2D,g.TEXTURE_MIN_FILTER,g.LINEAR_MIPMAP_LINEAR);const an=g.getExtension('EXT_texture_filter_anisotropic');if(an)g.texParameterf(g.TEXTURE_2D,an.TEXTURE_MAX_ANISOTROPY_EXT,4);if(bild.close)bild.close();
 const zeilen=Math.ceil(J.nm*10/2048);for(const[e,k,i,t]of[[1,'mp',g.RGBA16I,g.SHORT],[2,'mn',g.RGBA8I,g.BYTE]]){tx(e);const q=A(k),v=new q.constructor(2048*zeilen*4);v.set(q);g.texImage2D(g.TEXTURE_2D,0,i,2048,zeilen,0,g.RGBA_INTEGER,t,v);g.texParameteri(g.TEXTURE_2D,g.TEXTURE_MIN_FILTER,g.NEAREST);g.texParameteri(g.TEXTURE_2D,g.TEXTURE_MAG_FILTER,g.NEAREST);}
 tx(3);if(vor.naturalWidth)g.texImage2D(g.TEXTURE_2D,0,g.RGBA,g.RGBA,g.UNSIGNED_BYTE,vor);else g.texImage2D(g.TEXTURE_2D,0,g.RGBA,1,1,0,g.RGBA,g.UNSIGNED_BYTE,new Uint8Array([0,0,0,255]));for(const[p,v]of[[g.TEXTURE_MIN_FILTER,g.LINEAR],[g.TEXTURE_WRAP_S,g.CLAMP_TO_EDGE],[g.TEXTURE_WRAP_T,g.CLAMP_TO_EDGE]])g.texParameteri(g.TEXTURE_2D,p,v);
 // Bewegungen aus der Datei herausloesen, damit der grosse Puffer frei wird
 rq=A('r').slice();rt=A('t').slice();rw=A('w').slice();gl_=A('b').slice();knoten=J.joints.map(x=>x[0]);IX={};knoten.forEach((n,i)=>IX[n]=i);const L=54;FM=Array.from({length:52},()=>new Float32Array(E4()));FN=new Float32Array(52*16);lage={q:new Float32Array(L*4),t:new Float32Array(L*3),w:new Float32Array(10)};for(const k in J.d)if(k!=='i')delete J.d[k];
 for(const[p,u]of[[pg.p,pg.u],[pb.p,pb.u]]){g.useProgram(p);if(u.skin)g.uniform1i(u.skin,0);if(u.mp)g.uniform1i(u.mp,1);if(u.mn)g.uniform1i(u.mn,2);if(u.vorn)g.uniform1i(u.vorn,3);}
 g.useProgram(pg.p);g.uniform1f(pg.u.S,J.S);g.uniform1f(pg.u.ms,J.ms);g.uniform1f(pg.u.ns,J.ns);g.uniform1i(pg.u.nm,J.nm);g.enable(g.DEPTH_TEST);g.enable(g.BLEND);g.blendFunc(g.ONE,g.ONE_MINUS_SRC_ALPHA);g.clearColor(0,0,0,0);}
async function lade(url='api/kiese'){if(ok||laedt)return;laedt=true;fehlt=false;try{if(!cv){cv=document.createElement('canvas');cv.style.cssText='position:absolute;pointer-events:none';cv.addEventListener('webglcontextlost',e=>{e.preventDefault();ok=false;verloren=true;});cv.addEventListener('webglcontextrestored',()=>{verloren=false;laedt=false;lade(url);});}
 if(!g)g=cv.getContext('webgl2',{alpha:true,antialias:true,premultipliedAlpha:true,powerPreference:'low-power'});if(!g)throw Error('Kein WebGL 2');const a=Z(),r=await fetch(url);if(!r.ok)throw Error('Figur nicht da');await aufbau(await r.arrayBuffer());ok=true;LD=Z()-a;BA.send('steht','Kiese-Figur bereit in '+LD.toFixed(2)+' s');for(const f of bereit.splice(0))f();if(S.v==='home'||S.v==='inst')zeichne();}catch(e){fehlt=true;BA.send('steht','Kiese-Figur: '+e.message);}laedt=false;}
let LD=0;
// ---- Haltung: Clip abtasten, weich von der letzten Haltung herueberblenden
const RUHE=()=>{for(let i=0;i<52;i++){const x=J.joints[i];lage.q.set(x[3],i*4);lage.t.set(x[2],i*3);}lage.q.set([0,0,0,1,0,0,0,1],208);lage.t.set(J.stuhl.Chair_Base,156);lage.t.set(J.stuhl.Chair_Seat,159);lage.w.fill(0);};
function probe(name,u){RUHE();const c=J.clips[name];if(!c)return;const nimm=(o,n,k,a,ziel,z,q)=>{const f=Math.min(u,1)*(n-1),i=Math.min(n-1,Math.floor(f)),j=Math.min(n-1,i+1),r=f-i;let l=0;for(let d=0;d<k;d++){const v=(a[(o+i)*k+d]*(1-r)+a[(o+j)*k+d]*r)*q;ziel[z+d]=v;l+=v*v;}if(k===4){l=Math.sqrt(l)||1;for(let d=0;d<4;d++)ziel[z+d]/=l;}};
 const wo=n=>n==='Chair_Base'?52:n==='Chair_Seat'?53:IX[n];for(const n in c.r){const i=wo(n);if(i!=null)nimm(c.r[n][0],c.r[n][1],4,rq,lage.q,i*4,1/32767);}for(const n in c.t){const i=wo(n);if(i!=null)nimm(c.t[n][0],c.t[n][1],3,rt,lage.t,i*3,1);}if(c.w)nimm(c.w[0],c.w[1],10,rw,lage.w,0,1/255);}
let IX={},alt=null,misch=1,dauer=.25;
function merkAlt(d){if(!lage)return;alt={q:lage.q.slice(),t:lage.t.slice(),w:lage.w.slice()};misch=0;dauer=d;}
/** Haltung beiseitelegen, waehrend etwas anderes gezeichnet wird */let hold=null;const merk=()=>{hold=[lage.q.slice(),lage.t.slice(),lage.w.slice(),alt,misch];alt=null;},zurueck=()=>{lage.q.set(hold[0]);lage.t.set(hold[1]);lage.w.set(hold[2]);alt=hold[3];misch=hold[4];};
function mische(dt){if(!alt)return;misch=Math.min(1,misch+dt/dauer);if(misch>=1){alt=null;return;}const u=misch*misch*(3-2*misch),A=alt,L=lage;for(let i=0;i<54;i++){const k=i*4;let s=0;for(let d=0;d<4;d++)s+=A.q[k+d]*L.q[k+d];const v=s<0?-1:1;let l=0;for(let d=0;d<4;d++){const x=A.q[k+d]*(1-u)+v*L.q[k+d]*u;L.q[k+d]=x;l+=x*x;}l=Math.sqrt(l)||1;for(let d=0;d<4;d++)L.q[k+d]/=l;}for(let i=0;i<162;i++)L.t[i]=A.t[i]*(1-u)+L.t[i]*u;for(let i=0;i<10;i++)L.w[i]=A.w[i]*(1-u)+L.w[i]*u;}
// ---- Kamera. Studio: dieselbe Kamera wie im gerenderten Bild. Nah: wie in der Vorschau
const ORT={x:.61,y:.26,s:.1165};
function raumMatrix(r,ort=[0,0,0]){const s=ORT.s,cz=1.04,D=Math.hypot(11,1.14),f=[0,11/D,-1.14/D],up=[0,1.14/D,11/D];
 // Weltpunkt = (x + s X, y - s (Z - cz), s (Y + 18.814)); Kamera bei (0,-11,2)
 const V=[s,0,0,0, 0,s*up[2],-s*f[2],0, 0,-s*up[1],s*f[1],0, 0,0,0,1];const p=[ORT.x+s*ort[0],ORT.y+s*cz+11-s*ort[2],s*18.814-2+s*ort[1]];V[12]=p[0];V[13]=p[1]*up[1]+p[2]*up[2];V[14]=-(p[1]*f[1]+p[2]*f[2]);
 const th=18/39.6,asp=1440/484,n=1,F=30,Q=[1/th,0,0,0, 0,asp/th,0,0, 0,0,-(F+n)/(F-n),-1, 0,0,-2*F*n/(F-n),0];const cx=(r[0]+r[2]/2)/720-1,cy=1-(r[1]+r[3]/2)/244,C=[1440/r[2],0,0,0,0,488/r[3],0,0,0,0,1,0,-cx*1440/r[2],-cy*488/r[3],0,1];const M=mul(C,mul(Q,V,[]),[]);const c=Math.hypot(up[2],up[1]);return{M,N:[1,0,0,0,up[2]/c,-f[2],0,-up[1],f[1]]};}
/** w = Breite des Feldes, in dem er steht, W = Breite der Leinwand (beim Rausrennen bis zum Fensterrand) */
function nahMatrix(k,tief,w,h,W){const[x,y,sp]=k,z=2/sp*Math.min(w*(sp>18?2.75:sp>10?1.86:1.04),h),zx=z/W,zy=z/h;return{M:[zx,0,0,0,0,zy,0,0,0,0,-.03,0,-x*zx+w/W-1,(y+tief)*zy,0,1],N:[1,0,0,0,1,0,0,0,1]};}
const tmp=E4(),t2=E4(),t3=E4();
/** zeichnet eine Haltung. o: raum, rect, dreh (Bogenmass), stuhl, teilNah, gesicht, augen */
function male(o,dt){const L=lage;mische(dt);let B=drehY(o.dreh||0,1.04),KP=null;if(o.kipp){const a=o.kipp*Math.PI/180,c=Math.cos(a),q=Math.sin(a),y=-18.7,z=-2.4;KP=[1,0,0,0,0,c,q,0,0,-q,c,0,0,y-c*y+q*z,z-q*y-c*z,1];const B0=B;B=mul(B0,KP,[]);KP=mul(B,drehY(-(o.dreh||0),1.04),[]);}if(o.wegX)L.t[IX.Hips*3]=J.joints[IX.Hips][2][0]+(L.t[IX.Hips*3]-J.joints[IX.Hips][2][0])*o.wegX;
 for(let i=0;i<52;i++){ausQT(L.q,i*4,L.t,i*3,tmp);const p=J.joints[i][1];if(p<0)mul(B,tmp,FM[i]);else mul(FM[p],tmp,FM[i]);const b=gl_.subarray(i*16,i*16+16);if(o.kopf>1&&i===IX.Head&&!o.k1){const k=o.kopf,m=FM[i],a=J.joints[IX.Neck][2],s=E4();s[0]=s[5]=s[10]=k;s[13]=.25*(k-1);mul(m,s,tmp);m.set(tmp);}mul(FM[i],b,t2);FN.set(t2,i*16);}
 if(o.klein&&o.klein!==1){const k=o.klein,m=E4(),c=o.kleinUm||[0,-14,.4];m[0]=m[5]=m[10]=k;for(let i=0;i<3;i++)m[12+i]=c[i]*(1-k)+(i===2&&!o.kleinUm?3.1*(1-k):0)+(o.kleinAb?o.kleinAb[i]:0);for(let i=0;i<52;i++){mul(m,FN.subarray(i*16,i*16+16),t2);FN.set(t2,i*16);mul(m,FM[i],t2);FM[i].set(t2);}}
 const DM=o.req&&o.req.length?o.req.map(q=>q.an<0?(KP&&!q.frei?mul(KP,q.m,new Float32Array(16)):q.m):mul(FN.subarray(q.an*16,q.an*16+16),q.m,new Float32Array(16))):[];
 const w=Math.max(1,Math.round(o.px)),h=Math.max(1,Math.round(o.py));if(cv.width!==w||cv.height!==h){cv.width=w;cv.height=h;}g.viewport(0,0,w,h);g.clear(g.COLOR_BUFFER_BIT|g.DEPTH_BUFFER_BIT);const K=o.raum?raumMatrix(o.rect,o.ort):nahMatrix(o.kam,o.tief||0,o.rect[2],o.rect[3],o.rect[2]);
 const feld=o.raum?[o.rect[0]/1440,(o.rect[1]+o.rect[3])/488,o.rect[2]/1440/w,o.rect[3]/488/h]:[0,0,0,0];
 if(o.stuhl&&o.schatten!==0&&o.schatten){g.useProgram(pb.p);g.bindVertexArray(vb);g.disable(g.DEPTH_TEST);g.uniformMatrix4fv(pb.u.M,false,K.M);g.uniform4fv(pb.u.feld,feld);const hx=FM[IX.Hips][12],hy=FM[IX.Hips][13],hz=FM[IX.Hips][14];for(const[x,z,rx,rz,s]of[[L.t[156],L.t[158]+1.04,7.5,6,.62],[L.t[156],L.t[158]+1.04,4,3.4,.5],[hx,hz+(hy<-14?2:0),hy<-14?7:4,4.5,.42]]){g.uniform4f(pb.u.o,x,z,rx,rz);g.uniform1f(pb.u.st,s);g.drawArrays(g.TRIANGLE_STRIP,0,4);}g.enable(g.DEPTH_TEST);}
 g.useProgram(pg.p);g.bindVertexArray(va);const U=pg.u;g.uniformMatrix4fv(U.M,false,K.M);g.uniformMatrix3fv(U.Nm,false,K.N);g.uniformMatrix4fv(U.kn,false,FN);g.uniform1fv(U.w,o.gesicht);g.uniform3f(U.eyes,o.augen[0],o.augen[1],o.augen[2]);g.uniform1f(U.wide,o.gross||0);g.uniform3fv(U.ton,o.ton||[1,1,1]);g.uniform1f(U.raum,0);g.uniform4fv(U.feld,feld);g.uniform1f(U.alfa,1);g.uniform1f(U.glatze,o.ohneCap?1:0);const T=J.teile;
 const kp_=()=>{const tl=o.nur?T[0]:T[1];if(o.weg)return;const n=o.nur?tl[1]:o.ohneCap?J.ohneCap:tl[1],los=()=>g.drawElements(g.TRIANGLES,n,g.UNSIGNED_INT,tl[0]*4);if(o.geist<1){/* erst nur Tiefe, dann Farbe: man sieht durch ihn hindurch, aber nicht in ihn hinein */g.colorMask(false,false,false,false);los();g.colorMask(true,true,true,true);g.depthFunc(g.LEQUAL);g.uniform1f(U.geist,o.geist);los();g.depthFunc(g.LESS);g.uniform1f(U.geist,1);}else los();};g.uniform1f(U.geist,1);if(!(o.geist<1))kp_();const FK=o.geist<1&&o.stuhl?FN.slice():null;
 if(o.stuhl){g.uniform1f(U.alfa,.99);if(o.tonS)g.uniform3fv(U.ton,o.tonS);const eins=(m,T_)=>{FN.set(m,0);g.uniformMatrix4fv(U.kn,false,FN);g.uniform1fv(U.w,NULL10);g.drawElements(g.TRIANGLES,T_[1],g.UNSIGNED_INT,T_[0]*4);};{const w=ausQT(L.q,208,L.t,156,tmp);eins(KP?mul(KP,w,t3):w,T[2]);}ausQT(L.q,212,L.t,159,tmp);
  // Sitz: Netz steht um seine eigene Achse, die Drehung der Maus kommt davor
  eins(mul(B,tmp,t2),T[3]);if(FK){FN.set(FK);g.uniform3fv(U.ton,o.ton);g.uniformMatrix4fv(U.kn,false,FN);g.uniform1fv(U.w,o.gesicht);g.uniform1f(U.alfa,1);kp_();}}
 if(DM.length){g.useProgram(pr.p);const R=pr.u;g.uniformMatrix3fv(R.Nm,false,K.N);g.uniform4fv(R.feld,feld);const K0=o.raum?raumMatrix(o.rect):K;const z=(i)=>{const q=o.req[i];g.uniformMatrix4fv(R.M,false,q.an<0&&q.frei?K0.M:K.M);g.uniform1f(R.maske,0);g.uniform3fv(R.ton,q.ton||o.ton||[1,1,1]);g.uniform1f(R.alfa,q.alfa);g.uniformMatrix4fv(R.A,false,DM[i]);g.bindVertexArray(q.n.va);g.drawArrays(g.TRIANGLES,0,q.n.n);};DM.forEach((_,i)=>{if(o.req[i].alfa>=.9)z(i);});g.depthMask(false);DM.forEach((_,i)=>{if(o.req[i].alfa<.9)z(i);});g.depthMask(true);}
 g.bindVertexArray(null);}
/** Netz aus Ort, Richtung, Farbe je Punkt */
function netz(f){const v=g.createVertexArray();g.bindVertexArray(v);g.bindBuffer(g.ARRAY_BUFFER,g.createBuffer());g.bufferData(g.ARRAY_BUFFER,f,g.STATIC_DRAW);for(let i=0;i<3;i++){g.enableVertexAttribArray(i);g.vertexAttribPointer(i,3,g.FLOAT,false,36,i*12);}g.bindVertexArray(null);return{va:v,n:f.length/9};}
const NULL10=new Float32Array(10);
const treffer=(x,y)=>{const p=new Uint8Array(4);g.readPixels(Math.floor(x*cv.width),Math.floor((1-y)*cv.height),1,1,g.RGBA,g.UNSIGNED_BYTE,p);return p[3]>253?'figur':p[3]>120?'stuhl':'';};
return{lade,male,netz,merk,zurueck,probe,merkAlt,treffer,RUHE,ORT,raumMatrix,get cv(){return cv;},get ok(){return ok;},get fehlt(){return fehlt;},get J(){return J;},get lage(){return lage;},nach(f){ok?f():bereit.push(f);},zeit:()=>LD};
})();
