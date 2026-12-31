import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
F=[0]
def f(g,E):
    ev=g.evaluate; W=g.wait_for_timeout
    def ok(n,b,i=''): F[0]+=not b; print('ok  ' if b else 'FEHL',n,'' if b else i)
    ev("()=>{BA.pc={...BA.pc,start:1,dev:1};BAtest.dev({l:[]});window.EH=KAT.find(s=>s.n==='Eisenherz').key;waehleSession(sesK(EH),false);uebernimm()}"); W(400)
    ev(AUF); W(500); ok('Edit Mode offen',ev("()=>S.v==='dev'&&!!D_().w"))
    pkt=lambda:ev("()=>[...document.querySelectorAll('[data-spielt]')].map(e=>e.dataset.spielt)")
    zu=lambda t,h=1,v=0:ev("([t,h,v])=>{BA.live.takt=t;BA.live.neu=true;BA.live.host=!!h;BA.live.vor=!!v}",[t,h,v])
    zu(0,0); W(150); ok('steht: kein Punkt',pkt()==[],pkt())
    for p in ev("()=>S.parts.map(p=>[p.a,p.b,rolleVon(p,S.parts)])"):
        for t in(p[0]+.05,p[1]-.3): zu(t); W(120); ok(f'Song Takt {t:.2f}: {p[2]}',pkt()==([] if p[2]=='D' else [p[2]]),pkt())
    # anderen Part anklicken: der Punkt bleibt beim spielenden, nach dem Sprung wandert er mit
    R=ev("()=>S.parts.filter(p=>rolleVon(p,S.parts)==='R2')[0]"); zu(1); W(120); a=pkt(); g.locator('[data-ziel="part:R2"] > div').click(); W(80); zu(R['a']+.02); W(150); ok('nach Klick auf Refrain 2 und Sprung',pkt()==['R2'],(a,pkt()))
    zu(R['a']+.5,0); W(150); ok('Stopp: Punkt weg',pkt()==[],pkt())
    # nur ein Pattern anhoeren
    ev("()=>{BA.live.host=false;devFeld('gtr','R2');devHoerPat('gtr',3)}"); zu(1,0,1); W(150); ok('einzelnes Pattern: kein Punkt',ev("()=>devNur()") and pkt()==[],pkt())
    # Session ohne Song
    ev("()=>{BA.live.vor=false;D_().hp=null;D_().ort='session';D_().hoer='alles';zeichne()}")
    for p in ev("()=>{const P=formTeile(D_().w);return P.map(p=>[p.a,p.b,rolleVon(p,P)])}"): zu(p[0]+.5,0,1); W(120); ok(f'Session Takt {p[0]}: {p[2]}',pkt()==([] if p[2]=='D' else [p[2]]),pkt())
    ok('keine Fehler',not E,E[:3])
import re
src=open('/home/claude/bandplugin/tests/editmode_ui.py').read(); m=re.search(r"uebernimm\(\);(geh.*?)\}\"\)",src); AUF="()=>{"+m[1]+"}"; print(AUF[:200])
seite(f,1920,980); print('Fehler:',F[0])
