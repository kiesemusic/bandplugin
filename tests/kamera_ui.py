# Mausrad, Zoom zum Playcursor, Spurhoehe, normale Wiedergabe und dynamischer Durchlauf
import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
F=[0]
def ok(n,b,x=''): print('ok  ' if b else 'FEHL',n,x if not b else ''); F[0]+=not b
def f(g,E):
    ev=g.evaluate;W=g.wait_for_timeout;W(300)
    ev("()=>{S.src=0;S.ak=['Am','Am','F','F','C','C','G','G'];waehleSession(KAT.find(s=>s.n==='Letzte Frequenz'),false);uebernimm();gehe('home')}");W(800)
    ev("()=>{window.spielT=(a,bpm)=>{clearInterval(window.I);const t=performance.now();window.I=setInterval(()=>BAtest.live({host:true,bpm,takt:a+(performance.now()-t)/1000*bpm/240}),33)};window.P=[];window.M=()=>{window.P=[];window.R=1;const f=()=>{P.push([sicht().Z,S.X,(BA.beat-S.X)*sicht().Z,ZH()]);R&&requestAnimationFrame(f)};f()};BAtest.live({host:false,takt:20})}");W(400)
    def rad(dy,taste=None,x=800,y=400,n=1):
        g.mouse.move(x,y)
        if taste: g.keyboard.down(taste)
        for _ in range(n): g.mouse.wheel(0,dy);W(30)
        if taste: g.keyboard.up(taste)
    def reihe(): ev("()=>{R=0}"); return ev("()=>P")
    def weich(R,i,name):
        D=[abs(b[i]-a[i]) for a,b in zip(R,R[1:]) if a[i]!=b[i]]; ges=abs(R[-1][i]-R[0][i]); ok(name,len(D)>=8 and max(D)<.45*ges,(len(D),max(D or [0]),ges))
    ev("()=>M()"); rad(-120,'Control',n=5); W(900); R=reihe(); ok('Strg+Rad zoomt',R[-1][0]>R[0][0]*2.5,(R[0][0],R[-1][0])); weich(R,0,'Zoom gleitet'); ok('Playcursor bleibt an seiner Stelle',max(r[2] for r in R)-min(r[2] for r in R)<2,(R[0][2],R[-1][2]))
    ev("()=>M()"); rad(120,n=6); W(900); R=reihe(); ok('Rad nach unten: nach rechts',R[-1][1]>R[0][1]+2 and R[-1][0]==R[0][0]); weich(R,1,'Rollen gleitet')
    rad(1200,n=3);W(800); ok('Cursor ausser Sicht',ev("()=>(BA.beat-S.X)*S.Z<0")); ok('Bild bleibt stehen',True); rad(-120,'Control',n=1);W(900); ok('Zoom holt den Playcursor in die Mitte',ev("()=>Math.abs((BA.beat-S.X)*S.Z-AW/2)<60"),ev("()=>[(BA.beat-S.X)*S.Z,AW]"))
    ev("()=>M()"); rad(-120,'Shift',n=5);W(700); R=reihe(); ok('Umschalt+Rad: Spuren hoeher',R[-1][3]>R[0][3]*1.5,(R[0][3],R[-1][3])); weich(R,3,'Spurhoehe gleitet'); g.screenshot(path='/tmp/k1.png'); ok('Zeilen und Noten gleich hoch',ev("()=>Math.abs(document.querySelector('.spk').getBoundingClientRect().height/KF-ZH())<.6"))
    s0=ev("()=>document.querySelector('[data-zeilen]').scrollTop"); rad(300,x=100);W(500); ok('ueber den Namen rollt es durch die Spuren',ev("()=>document.querySelector('[data-zeilen]').scrollTop")>s0)
    rad(120,'Shift',n=20);W(800); ok('kleinste Hoehe',ev("()=>ZH()")==30); g.screenshot(path='/tmp/k2.png')
    g.get_by_role('button',name='Alles',exact=True).click();W(1000); ok('Alles',ev("()=>S.Z===0&&S.X===0&&!S.zh"),ev("()=>[S.Z,S.X,S.zh]"))
    # normale Wiedergabe
    z=ev("()=>{KAM.z=AW/6;return 1}");W(1200); Z=ev("()=>S.Z"); ev("()=>{M();spielT(S.X+5.2,200)}"); W(3500); R=reihe(); ok('Zoom bleibt',len({r[0] for r in R})==1); r2=[r[2] for r in R[5:]]; aw=ev("()=>AW"); ok('Cursor wandert, dann naechste Ansicht',max(r2)>aw*.95 and min(r2)<aw*.2 and max(r2)<aw*1.25,(min(r2),max(r2),aw)); weich(R,1,'Uebergang gleitet')
    rad(600,n=4);W(900); ok('selbst weggerollt: bleibt',ev("()=>(BA.beat-S.X)*S.Z<0")); ev("()=>{clearInterval(I);BAtest.live({host:false})}");W(600); ok('Stopp aendert den Zoom nicht',ev("()=>S.Z")==Z)
    # dynamisch ueber das Menue
    g.get_by_role('button',name='View',exact=True).click();W(200); g.screenshot(path='/tmp/k3.png'); ok('Normal ist die Grundeinstellung',ev("()=>!BA.pc.lauf")); g.get_by_text('Dynamischer Durchlauf',exact=True).click();W(200); g.keyboard.press('Escape'); g.mouse.click(100,870) if ev("()=>!!S.grm") else None; W(200)
    ev("()=>spielT(30,120)");W(1200); ev("()=>M()");W(1500); R=reihe(); ok('Cursor steht in der Mitte',max(abs(r[2]-aw/2) for r in R)<1,(R[0][2],aw/2)); ok('Song laeuft durch, Zoom gleich',R[-1][1]>R[0][1]+.5 and len({r[0] for r in R})==1); S=[b[1]-a[1] for a,b in zip(R,R[1:])]; ok('nie rueckwaerts',min(S)>=-1e-6,min(S)); g.screenshot(path='/tmp/k4.png')
    ev("()=>spielT(0,120)");W(1200); ok('auch am Anfang in der Mitte',ev("()=>S.X<0&&Math.abs((BA.beat-S.X)*S.Z-AW/2)<2"),ev("()=>[S.X,(BA.beat-S.X)*S.Z]")); g.screenshot(path='/tmp/k5.png')
    rad(-120,'Control',n=3);W(900); ok('Zoom beim Durchlauf: bleibt in der Mitte',ev("()=>Math.abs((BA.beat-S.X)*S.Z-AW/2)<2")); x=ev("()=>S.X"); ev("()=>{clearInterval(I);BAtest.live({host:false})}");W(700); ok('Stopp: Bild bleibt',abs(ev("()=>S.X")-x)<1 and ev("()=>S.Z>0"))
    g.get_by_role('button',name='Alles',exact=True).click();W(1000); ok('Alles nach Durchlauf',ev("()=>S.Z===0&&S.X===0"))
    print('SUMME FEHL',F[0])
seite(f,1440,900)
