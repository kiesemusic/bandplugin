# Solostimmen: Instrument da, drei Klaenge, Patterns mit Vorschau, Werks-Sessions richtig gelesen
import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
F=[0]
def ok(n,b,x=''): print('ok  ' if b else 'FEHL',n,x if not b else ''); F[0]+=not b
def f(g,E):
    ev=g.evaluate;W=g.wait_for_timeout;W(300)
    ok('Sessions ohne Fehler',ev("()=>[...(window.WERKFEHLER||[]),...WERKKAT.flatMap(s=>s.fehl||[])]")==[],ev("()=>[...(window.WERKFEHLER||[]),...WERKKAT.flatMap(s=>s.fehl||[])].slice(0,5)"))
    N=ev("()=>KATALOG.filter(k=>/solovoice/.test(k[7])).map(k=>k[0])"); ok('28 Sessions mit Solostimmen',len(N)==28,len(N))
    ok('drei Klaenge',ev("()=>KL.solovoice.map(x=>x.n)")==['Solo Frau','Solo Mann','Kinderchor'],ev("()=>KL.solovoice")); ok('Patterns da',ev("()=>MU.solovoice.length")>=17,ev("()=>MU.solovoice.map(x=>x.n)"))
    for n,k in(('Atemzug',0),('Letzter Brief',1),('Kinderzimmer',2)):
        ev("n=>{S.src=1;waehleSession(KAT.find(s=>s.n===n),false);uebernimm();gehe('home')}",n);W(700)
        t=ev("()=>{const t=S.tracks.find(t=>String(t.u||t.i||t.id).startsWith('solovoice'));return t?JSON.stringify(t):null}"); ok(n+': Spur da',bool(t),ev("()=>JSON.stringify(S.tracks[0])")); g.screenshot(path=f'/tmp/so_{k}.png')
    ev("()=>{S.cur='solovoice';gehe('inst')}");W(900); g.screenshot(path='/tmp/so_inst.png')
    ok('Staccato beim Kinderchor',ev("()=>katVon('solovoice').includes('Staccato')")); ev("()=>{S.kat.solovoice='Staccato';z()}");W(500); g.screenshot(path='/tmp/so_st.png'); ok('acht Staccato-Patterns mit Vorschau',ev("()=>{const L=MU.solovoice.map((m,i)=>[m,i]).filter(([m])=>m.k==='Staccato');return L.length===8&&L.every(([,i])=>(VORSCHAU.solovoice[i]||'').length>10)&&L[0][1]===17}"))
    ok('beim Solo Mann kein Staccato',ev("()=>{const a=S.snd.solovoice.klang;S.snd.solovoice.klang=1;const r=!katVon('solovoice').includes('Staccato')&&katVon('solovoice').includes('Melodie');S.snd.solovoice.klang=a;return r}"))
    ok('Kopfleiste ohne Ueberlappung',ev("()=>{const a=document.querySelector('[aria-label=\"'+sag('Wiederherstellen')+'\"]').getBoundingClientRect(),b=document.querySelector('.haupt[title]').getBoundingClientRect();return b.left>=a.right}"))
    ok('keine Seitenfehler',not E,E[:3]); print('FEHLER',F[0])
seite(f)
