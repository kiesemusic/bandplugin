import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
F=[0]
# Ein Block je Part: rechter Rand ueber mehrere Parts gezogen, verschoben, dupliziert
def f(g,E):
    ev=g.evaluate; W=g.wait_for_timeout
    def p(ok,t): F[0]+=not ok; print('ok  ' if ok else 'FEHL',t)
    ev("()=>{BA.uhrTest='2027-02-10T12:00';BA.eigenTest=1;S.parts=[[0,0,8],[4,8,12],[1,12,20],[0,20,28]].map((q,i)=>({id:900+i,t:q[0],a:q[1],b:q[2]}));S.tracks=[];gehe('home');lege('banjo',standard('banjo'),1);S.tracks[0].clips[0].ed=[[1,2,1,.5,0,-99,60]];z()}"); W(400)
    L=lambda: ev("()=>S.tracks[0].clips.map(c=>[c.a,c.b])")
    p(L()==[[0,8]],f'abgelegt: {L()}')
    r=ev("()=>{const r=document.querySelector('.clip .k:last-child').getBoundingClientRect();return[r.left+r.width/2,r.top+r.height/2,sicht().Z*KF]}")
    g.mouse.move(r[0],r[1]); g.mouse.down(); g.mouse.move(r[0]+r[2]*6,r[1],steps=4); g.mouse.move(r[0]+r[2]*12,r[1],steps=4); W(100); p(len(L())==1,'waehrend des Ziehens noch ein Block'); g.mouse.up(); W(300)
    p(L()==[[0,8],[8,12],[12,20]],f'losgelassen: ein Block je Part {L()}'); p(ev("()=>S.sel.length")==3 and ev("()=>new Set(S.tracks[0].clips.map(c=>c.id)).size")==3,'alle drei gewaehlt, eigene Nummern'); p(ev("()=>S.tracks[0].clips.every(c=>c.ed&&c.ed.length===1&&c.pat===S.tracks[0].clips[0].pat)"),'Pattern und eigene Noten in jedem Block')
    ev("()=>zurueck()"); W(200); p(L()==[[0,8]],f'Strg+Z holt den einen Block zurueck {L()}')
    ev("()=>{S.sel=[S.tracks[0].clips[0].id];kopiere();setzeEin(14)}"); W(200); p(L()==[[0,8],[14,20],[20,22]],f'eingefuegt ueber eine Grenze {L()}')
    ev("()=>{S.parts=[];S.tracks[0].clips=[{...S.tracks[0].clips[0],a:0,b:24}];S.sel=jePart([S.tracks[0].clips[0].id]);z()}"); p(L()==[[0,24]],'ohne Parts bleibt er ganz')
    p(not E,str(E[:3])); print('SUMME FEHL',F[0])
seite(f)
