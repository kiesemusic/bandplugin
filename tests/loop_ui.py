import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
F=[0]
def f(g,E):
    ev=g.evaluate; W=g.wait_for_timeout
    def ok(n,b,i=''): F[0]+=not b; print('ok  ' if b else 'FEHL',n,'' if b else i)
    # was die Engine gerade in Schleife haette
    ev("()=>{window.LP=null;const a=BA.send;BA.send=(t,d)=>{a.call(BA,t,d);if(t==='teil'||t==='schlNeu'||t==='loop')LP=Array.isArray(d)&&d[1]>d[0]?[d[0],d[1]]:null;};BA.pc={...BA.pc,start:1,dev:1};BAtest.dev({l:[]});waehleSession(KAT.find(s=>s.n==='Eisenherz'),false);uebernimm();gehe('home')}"); W(400)
    lp=lambda:ev("()=>[LP,!!S.schl]"); label=lambda:g.get_by_text('(Loop)').count()
    kl=lambda i:ev("i=>teilKlick(S.parts[i])",i)
    ok('ohne Klick keine Schleife',lp()==[None,False],lp())
    kl(3); W(150); a=ev("()=>[S.parts[3].a,S.parts[3].b]"); ok('Klick: Schleife und (Loop)',lp()==[a,True] and label()>=1,(lp(),label())); kl(3); W(150); ok('nochmal: beides weg',lp()==[None,False] and label()==0,lp())
    kl(3); W(100); ev("()=>{S.part=S.parts[3].id;S.sel=[];loesche()}"); W(150); ok('Part geloescht',lp()==[None,False],lp()); ev("()=>zurueck()"); W(150); ok('Undo danach',lp()==[None,False],lp())
    kl(4); W(100); ev("()=>{S.parts=S.parts.map((p,i)=>i===4?{...p,id:9999}:p);zeichne()}"); W(150); ok('Part ersetzt',lp()==[None,False],lp())
    kl(3); W(100); ev("()=>{const p=S.parts[3];p.b-=4;zeichne()}"); W(150); r=ev("()=>[S.parts[3].a,S.parts[3].b]"); ok('Part gekuerzt: Schleife zieht mit',lp()==[r,True],(lp(),r))
    ev("()=>{waehleSession(KAT.find(s=>s.n!=='Eisenherz'&&s.g==='Metal'),false);uebernimm();}"); W(200); ok('andere Session in den Song',lp()==[None,False] or label()>0 and lp()[1],lp())
    ev("()=>{S.schl&&teilAus();gehe('home')}"); kl(1); W(100); ev("()=>{gehe('dev')}"); W(300); ok('Edit Mode oeffnen: Arranger-Schleife endet',lp()==[None,False],lp())
    ev("()=>{D_().ort='song';BA.live.host=true;D_().hoer='part';devFeld(null,'R');devSpring('R')}"); W(200); x=lp(); ok('Edit Mode, Part angeklickt und spielt: Schleife',x[1] and x[0] is not None,x)
    ev("()=>{BA.live.host=false;gehe('home')}") if 0 else ev("()=>devVerlassen('home')"); W(250); ok('Edit Mode verlassen: Schleife weg',lp()==[None,False],lp()); ev("()=>{BA.live.host=false}")
    ev("()=>hoerPat('gtr',2)"); W(100); y=lp(); ev("()=>probeAus(true,true)"); W(150); ok('Pattern vorhoeren und Schluss',lp()==[None,False],(y,lp()))
    ev("()=>{BA.lp=1;LP=[0,4]}"); W(150); ok('haengengebliebene Schleife wird beendet',lp()[0] is None,lp())
    p=ev("()=>[S.parts[2].a,S.parts[2].b]"); ev("p=>BAtest.schl(p)",p); W(100); ok('Fenster neu geoeffnet: (Loop) steht wieder da',ev("()=>S.schl&&S.schl[2]===S.parts[2].id") and label()>=1); ev("()=>teilAus()"); ev("()=>{BA.log=[];BAtest.schl([1.5,3])}"); W(100); ok('Schleife ohne Part: aus',ev("()=>BA.log.some(x=>x[0]==='teil'&&x[1]==null)&&!S.schl"))
    ok('keine Fehler',not E,E[:3])
seite(f); print('Fehler:',F[0])
