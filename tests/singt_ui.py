# Kiese singt den Songtext mit: Laute, Zeiten, Pausen, Lautstaerke, abschaltbar
import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
F=[0]
def ok(n,b,x=''): print('ok  ' if b else 'FEHL',n,x if not b else ''); F[0]+=not b
def f(g,E):
    ev=g.evaluate;W=g.wait_for_timeout
    P="{R:[0,0,0,0,0,0],A:[.88,0,0,0,0,0],E:[.41,0,.81,0,0,0],I:[.043,0,1,0,0,0],O:[.56,.84,0,0,0,0],U:[.046,1,0,0,0,0],M:[0,0,0,1,0,0],B:[0,0,0,1,0,0],F:[0,0,0,0,1,0],H:[.025,.49,0,0,.68,0],L:[.27,0,.21,0,0,1],N:[.13,0,.18,0,0,.49],S:[.104,.05,.36,0,0,0]}"
    L=lambda w:ev("w=>KF_.laute(w).map(x=>x[0]).join('')",w); print({w:L(w) for w in['Mama','love','schön','time','Haus','fire','Herz','mmh','night','you']}); ok('Laute',L('Mama')=='MAMA' and L('love')=='LOF' and L('Haus')=='AUS' and L('time')=='NIM',[L('Mama'),L('love'),L('Haus'),L('time')])
    ev("()=>BAtest.text({w:[[1,1.25,'Mama','9999'],[1.3,1.5,'du','2222'],[3,4,'Liebe','55555555555555555555']],st:2,pr:100,sp:'de'})"); ev("()=>{BAtest.live({host:true,bpm:120})}"); z=lambda t:ev("t=>{BA.beat=t;return KF_.mundText("+P+")}",t)
    ok('vorher zu',z(.5) is None); m=[z(1+i*.005) for i in range(50)]; ok('M: Lippen zu',max(x[3] for x in m if x)>.8); ok('A: Mund weit auf',max(x[0] for x in m if x)>.8,max(x[0] for x in m if x)); u=[z(1.3+i*.005) for i in range(40)]; ok('U rund, leise kleiner',.4<max(x[1] for x in u if x)<.8,max(x[1] for x in u if x)); ok('Pause zu',z(2.3) is None)
    l=[z(3.3+i*.02) for i in range(20)]; ok('gehaltener Ton bleibt offen',all(x and max(x)>.2 for x in l)); ok('danach zu',z(4.5) is None)
    d=[z(1+i*.001) for i in range(500)]; sp=max(max(abs(a-b) for a,b in zip(p,q)) for p,q in zip(d,d[1:]) if p and q); ok('keine Spruenge',sp<.2,sp)
    ev("()=>{BA.pc={...BA.pc,mitsingen:0}}"); ok('abschaltbar',z(1.1) is None); ev("()=>{BA.pc={...BA.pc,mitsingen:1};BAtest.live({host:false})}"); ok('steht: Mund zu',z(1.1) is None)
    ev("()=>{BAtest.text({w:[[1,1.2,'alt']],st:2});BAtest.live({host:true})}"); ok('alter Chord Detector ohne Lautstaerke geht auch',bool(z(1.1))); ev("()=>{BAtest.text(null)}"); ok('ohne Text nichts',z(1.1) is None)
    ev("()=>{BAtest.text({w:[[1,1.2,'alt']],st:2});ansicht('studio')}");W(500); ok('Knopf im Studio',g.get_by_role('button',name='Kiese singt mit').count()==1); g.screenshot(path='/tmp/sg.png'); ev("()=>ansicht('strom')")
    print('SUMME FEHL',F[0])
seite(f,1440,900)
