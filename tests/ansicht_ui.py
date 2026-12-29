import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
def f(g,E):
    ev=g.evaluate;W=g.wait_for_timeout;ok=lambda n,b,x='':print('ok  ' if b else 'FEHL',n,x if not b else '')
    ev("""()=>{BA.pc={...BA.pc,start:1,dev:1};BAtest.dev({l:[]});S.src=0;S.ak=['F#','F#','B','B','D#m','D#m','C#','C#','G','G','A','A','D','D','Bm','Bm'];S.schleife=true;BA.z=S.ak;BA.demo=false;S.parts=[{id:1,t:3,a:0,b:4},{id:2,t:0,a:4,b:8},{id:3,t:1,a:8,b:16}];waehleSession(KAT.find(s=>s.n==='Regen am Fenster'),false);uebernimm();gehe('dev');dMassSetz('u','noten',1);devFeld('piano','I')}""");W(900)
    D="D_().E"; ch=lambda:ev("()=>D_().E.D&&D_().E.D.ch.join(' ')"); hk=lambda:ev("()=>JSON.parse(D_().E.hk)[0].join(' ')")
    ev("()=>{D_().ort='story';zeichne()}");W(400); a=hk(); N1=ev("()=>edTake(D_().E).n.map(n=>n.n)"); ok('Eigene Akkorde',a=='Am Am F F C C G G',a)
    ev("()=>{D_().ort='song';zeichne()}");W(400); b=hk(); N2=ev("()=>edTake(D_().E).n.map(n=>n.n)"); ok('Aktueller Song im Intro',b=='F# F# B B D#m D#m C# C#',b); ok('Noten sind andere',N1!=N2)
    ev("()=>{devFeld('piano','S')}");W(600); ok('Strophe: Akkorde von dort',hk()=='G G A A D D Bm Bm',hk())
    ok('nichts veraendert',ev("()=>Object.keys(DS.entw).length")==0)
    ok('Umschalter da',g.get_by_text('AKTUELLE CHORDS',exact=True).count()==1); g.screenshot(path='/tmp/an1.png')
    r0=ev("()=>edTake(D_().E).n.map(n=>n.n)"); g.get_by_text('C-DUR',exact=True).click();W(200); g.screenshot(path='/tmp/an2.png'); ok('echte Noten bleiben',ev("()=>edTake(D_().E).n.map(n=>n.n)")==r0)
    ok('hin und zurueck',ev("()=>{const E=D_().E;for(const v of['dur','moll']){D_().av=v;for(let t=0;t<16;t+=.5)for(let n=30;n<100;n++)if(edEcht(E,edZ(E,n,t),t)!==n)return false;}D_().av='dur';return true;}"))
    ok('Dreiklaenge liegen auf C E G',ev("()=>{const E=D_().E;return[0,4,8,12].every(t=>edBezug(E,t).slice(0,3).map(p=>edZ(E,60+p,t)%12).sort((a,b)=>a-b).join()==='0,4,7')}"))
    # Note malen auf E im Takt 4 (Bm) -> D
    p=ev("()=>{const E=D_().E;const c=[...document.querySelectorAll('canvas')].find(c=>c.closest('[style*=touch-action]')&&c.getBoundingClientRect().height>150);const r=c.getBoundingClientRect();const bw=E.bp,y=20+(NOBEN-76-E.sy+.5)*E.rh;return[r.left+(58+(13.05)*bw)*KF,r.top+y*KF,E.sy,E.vr]}")
    g.mouse.dblclick(p[0],p[1]);W(400); x=ev("()=>D_().E.s.map(i=>edTake(D_().E).n.find(n=>n.i===i)).map(n=>[n.n%12,n.t,edZ(D_().E,n.n,n.t)])"); ok('Klick auf E5 im Bm-Takt wird D',x and x[0][2]==76 and x[0][0]==ev("()=>D_().E.D.pc[6][1]"),x)
    e1=ev("()=>JSON.stringify(edStand(D_().E))"); ev("()=>{D_().ort='story'}");W(500); e2=ev("()=>JSON.stringify(edStand(D_().E))"); ev("()=>{D_().ort='song'}");W(500); e3=ev("()=>JSON.stringify(edStand(D_().E))"); ok('Akkorde wechseln aendert die Bearbeitung nicht',e1==e2==e3,[e1[:200],e2[:200],e3[:200]])
    g.get_by_text('C-MOLL',exact=True).click();W(200); g.screenshot(path='/tmp/an3.png'); ok('gemerkt',ev("()=>BA.pc.notAns")=='moll')
    # laeuft: Fenster folgt
    ev("()=>{devFeld('piano','R');D_().av='akt';BAtest.live({host:true,takt:8,bpm:60})}");W(500); a=hk(); ev("()=>{BAtest.live({host:true,takt:12.5,bpm:60})}");W(500); b=hk(); ok('folgt beim Spielen',a!=b,[a,b])
    ev("()=>{BAtest.live({host:false});devFeld('gtr','R')}") ; W(300)
    g.set_viewport_size(dict(width=1274,height=801));W(400);ev("()=>{devFeld('piano','I')}");W(500);g.screenshot(path='/tmp/an4.png')
seite(f,1600,900)
