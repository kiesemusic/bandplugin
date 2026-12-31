import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
F=[0]
# Voller Arranger: Instrument auf + NEUE SPUR ziehen, danach ist die Spur zu sehen
def f(g,E):
    ev=g.evaluate; W=g.wait_for_timeout
    def p(ok,t): F[0]+=not ok; print('ok  ' if ok else 'FEHL',t)
    ev("()=>{BA.uhrTest='2027-02-10T12:00';waehleSession(KAT.find(s=>s.n==='Götter aus Beton')||KAT[0],false);uebernimm();gehe('home');bibAuf()}"); W(500)
    n0=ev("()=>S.tracks.length"); print('Spuren',n0,'Teile',ev("()=>S.parts.length"))
    def kachel(n): return ev("n=>{const b=[...document.querySelectorAll('.stage *,.bib *')].find(e=>e.children.length===0&&e.textContent.trim()===n);b.scrollIntoView({block:'center'});const r=b.getBoundingClientRect();return[r.left+r.width/2,r.top+r.height/2]}",n)
    unten=lambda: ev("()=>{const z=document.querySelector('[data-zeilen]').getBoundingClientRect(),L=[...document.querySelectorAll('[data-zeilen] .spk')],r=L[L.length-1].getBoundingClientRect();return[r.top>=z.top-1&&r.bottom<=z.bottom+1,L[L.length-1].textContent]}")
    k=kachel('Banjo'); W(100); k=kachel('Banjo'); g.mouse.move(*k); g.mouse.down(); g.mouse.move(k[0]+30,k[1]+30); W(100)
    r=ev("()=>{const e=document.querySelector('.neufeld');if(!e)return null;const r=e.getBoundingClientRect();return[r.left,r.top,r.width,r.height]}"); p(bool(r),f'Feld erscheint beim Ziehen {r}'); g.screenshot(path='/tmp/ns1.png')
    g.mouse.move(r[0]+r[2]/2,r[1]+r[3]/2); W(200); p(ev("()=>document.querySelector('.neufeld.an')!=null&&document.querySelector('.zz')!=null"),'Feld leuchtet, Platzhalter zu sehen'); g.screenshot(path='/tmp/ns2.png'); g.mouse.up(); W(400)
    p(ev("()=>S.tracks.length")==n0+1 and ev("()=>S.tracks[S.tracks.length-1].u")=='banjo','neue Spur unten'); u=unten(); p(u[0],f'neue Spur im Bild: {u[1]}'); g.screenshot(path='/tmp/ns3.png'); p(ev("()=>document.querySelector('.neufeld')==null"),'Feld wieder weg')
    # zweites Mal dasselbe Instrument: eigene zweite Spur. Danach nach rechts in einen Part ziehen
    ev("()=>{document.querySelector('[data-zeilen]').scrollTop=0;if(!S.bib)bibAuf()}"); W(200); k=kachel('Banjo'); g.mouse.move(*k); g.mouse.down(); g.mouse.move(k[0]+30,k[1]+30); g.mouse.move(r[0]+r[2]/2,r[1]+r[3]/2); W(150)
    z=ev("()=>{const p=S.parts.find(p=>p.t===5)||S.parts[3];return[p.a,p.b,AK+(p.a+1-S.X)*sicht().Z]}"); g.mouse.move(z[2],r[1]+r[3]-8,steps=6); W(150); zz=ev("()=>{const e=document.querySelector('.zz');return e&&e.textContent}"); g.mouse.up(); W(400)
    c=ev("()=>{const t=S.tracks[S.tracks.length-1];return[t.u,t.clips[0].a,t.clips[0].b]}"); p(c==['banjo#2',z[0],z[1]],f'weitergezogen in den Part: {c}, Platzhalter „{zz}“'); p(unten()[0],'auch diese Spur im Bild')
    # vorhandene Bedienung: einfach irgendwo in den vollen Arranger
    ev("()=>{document.querySelector('[data-zeilen]').scrollTop=0;if(!S.bib)bibAuf()}"); W(200); k=kachel('Ukulele'); g.mouse.move(*k); g.mouse.down(); g.mouse.move(k[0]+30,k[1]+30); y=ev("()=>document.querySelector('[data-zeilen]').getBoundingClientRect().top+50"); g.mouse.move(700,y); W(150); p(ev("()=>{const e=document.querySelector('.zz');const r=e.getBoundingClientRect();return r.bottom<=innerHeight}"),'Platzhalter für neue Spur bleibt im Bild'); g.mouse.up(); W(400); p(unten()[0] and ev("()=>S.tracks[S.tracks.length-1].u")=='ukulele',f'irgendwo abgelegt: Spur im Bild {unten()}')
    p(not E,str(E[:3])); print('SUMME FEHL',F[0])
seite(f)
