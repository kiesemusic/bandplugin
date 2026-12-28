import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
def f(g,E):
    ev=g.evaluate; W=g.wait_for_timeout
    ev("()=>{BA.pc={...BA.pc,start:1,dev:1};BAtest.dev({l:[]});waehleSession(KAT.find(s=>s.n==='Eisenherz'),false);uebernimm();gehe('dev');dMassSetz('u','noten',1)}")
    ev("()=>{devFeld('drums','R')}"); W(600)
    ev("()=>edTu(E=>{const T=edTake(E);T.n=T.n.filter(n=>n.t<9).map(n=>({...n,n:0}))})"); W(400)
    ev("()=>{gehe('studio')}"); W(900)
    m="()=>[...document.querySelectorAll('.clip .bdg')].map(b=>b.title+'|'+b.textContent)"
    print('offen',ev(m)); g.screenshot(path='/tmp/r5a.png')
    ev("()=>sesSpeichern(S.edSong,null,true)"); W(400); print('fest',ev(m)); g.screenshot(path='/tmp/r5b.png')
    print(ev("()=>{const s=KAT.find(s=>s.n==='Eisenherz'),t=JSON.parse(alsDatei(s));const e=spur('drums').clips.find(c=>c.ed).ed;return JSON.stringify(t).includes(JSON.stringify(e))}"))
    ev("()=>{BA.pc={...BA.pc,dev:0};z()}"); W(300); ev("()=>{waehleSession(KAT.find(s=>s.n==='Eisenherz'),false);uebernimm();gehe('studio')}"); W(600); print('neu gewaehlt, DEV aus',ev(m))
seite(f,1600,900)
