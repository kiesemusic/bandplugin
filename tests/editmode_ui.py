import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
def f(g,E):
    ev=g.evaluate; W=g.wait_for_timeout; ok=lambda n,b,x='':print('ok  ' if b else 'FEHL',n,x if not b else '')
    ev("()=>{window.SENT=[];const a=BA.send;BA.send=(t,d)=>{SENT.push([t,JSON.parse(JSON.stringify(d??null))]);a(t,d);};BA.pc={...BA.pc,start:1,dev:1};BAtest.dev({l:[]});window.EH=KAT.find(s=>s.n==='Eisenherz').key;waehleSession(sesK(EH),false);uebernimm();gehe('dev');D_().ort='song';dMassSetz('z',.8,1);passe();dMassSetz('u','noten',1);devFeld('drums','R')}"); W(700)
    lz=lambda t:ev("t=>{const x=SENT.filter(s=>s[0]===t);return x.length?x[x.length-1][1]:null}",t); P=ev("()=>S.parts.map(p=>[p.t,p.a,p.b])"); print(P)
    H=lambda k:g.locator(f'[data-ziel="part:{k}"] > div').click()
    ev("()=>{SENT.length=0;BA.live.takt=0}"); H('S'); W(100); s0=[p for p in P if p[0]==0]; r0=[p for p in P if p[0]==1]; ok('springt zur Strophe',lz('sprung')==s0[0][1],lz('sprung')); H('S2'); W(100); ok('Strophe 2: zweite Strophe',lz('sprung')==s0[1][1],lz('sprung')); H('R'); W(100); ok('Refrain nach dem Cursor',lz('sprung')==r0[1][1],[lz('sprung'),r0])
    ev("()=>devPlay()"); W(100); ok('Play: dieser Part in Schleife',(lz('teil') or [])[:2]==r0[1][1:],lz('teil')); g.screenshot(path='/tmp/b1.png')
    ev("()=>devHoer('alles')"); W(100); ok('Session: Schleife weg',lz('teil') is None and ev("()=>!S.schl")); H('B'); W(100); ok('springt auch so',lz('sprung')==[p for p in P if p[0]==5][0][1],lz('sprung'))
    # Solo im Part-Mixer
    n=g.locator('button[title="Solo, nur zum Abhören"]').count(); m=ev("()=>D_().w.inst.length"); ok('Solo unten je Kanal',n==2*m,n); g.locator('button[title="Solo, nur zum Abhören"]').nth(m+1).click(); W(100); k=lz('konfig'); ok('Solo wirkt',[t['solo'] for t in k['tracks']].count(True)==1 and k['tracks'][1]['solo']); ev("()=>{D_().so={};dpSetz('drums','B',{hall:.3})}"); W(100); ok('Hinweis automatisch gesichert',g.get_by_text('Automatisch gesichert').count()==1); g.screenshot(path='/tmp/b2.png'); g.get_by_role('button',name='Session speichern').click(); W(200); ok('fest gespeichert',ev("()=>!DS.entw[EH]&&!!sesK(EH).pm['5'].drums.hall"))
    # Kopieren
    ev("()=>{devFeld('drums','R')}"); W(500); ev("()=>{const E=D_().E;E.s=edTake(E).n.filter(n=>n.t<4&&n.n===12).map(n=>n.i);window.Q=E.s.length;if(!Q){E.s=edTake(E).n.filter(n=>n.t<4).slice(0,3).map(n=>n.i);Q=E.s.length;}D_().fokus='noten';zeichne()}"); g.keyboard.press('Control+c'); W(100)
    q=ev("()=>{const E=D_().E,c=[...document.querySelectorAll('canvas')].filter(c=>c.getBoundingClientRect().height>100).sort((a,b)=>b.getBoundingClientRect().width-a.getBoundingClientRect().width)[0].getBoundingClientRect();return[c.left+(58+(9.6-E.sx)*E.bp)*KF,c.top+(20+.5*c.height/KF/18)*KF]}"); g.mouse.click(q[0],q[1]); W(500); print('Klick',ev("()=>D_().E.cur")); n0=ev("()=>edTake(D_().E).n.length"); g.keyboard.press('Control+v'); W(200); x=ev("n=>{const T=edTake(D_().E).n;return[T.length-n,Math.min(...edSel(D_().E).map(n=>n.t)),D_().E.s.length,Q]}",n0); ok('eingefuegt an der Klickstelle',x[2]==x[3] and abs(x[1]-9.5)<.26,x); g.screenshot(path='/tmp/b3.png'); g.keyboard.press('Control+z'); W(200); ok('Strg+Z',ev("()=>edTake(D_().E).n.length")==n0)
    # Schlagzeug: ganzes Bild
    ev("()=>{edTu(E=>{const T=edTake(E);T.n=T.n.filter(n=>n.n===0);})}"); W(200); x=ev("()=>{const q=D_().w.inst.find(q=>q.u==='drums').ed.R;return[q[0][5],q.slice(1).every(e=>e[4]===1&&e[6]===0),q.length]}"); ok('Bild vollstaendig gespeichert',x[0]==-99 and x[1],x)
    ev("()=>{devFeld('gtr','R')}"); W(500); ev("()=>{edTu(E=>{const T=edTake(E);T.n=T.n.filter(n=>n.t<4||n.t>=8);})}"); W(200); x=ev("()=>D_().w.inst.find(q=>q.u==='gtr').ed.R.filter(e=>e[5]===98)"); ok('leerer Takt bleibt leer',len(x)>=1 and abs(sum(e[2] for e in x)-4)<.6,x)
    # Linie
    ev("()=>devFeld('drums','R')"); W(400)
    for i,t in enumerate((.12,.5,.8)): ev("t=>{dMassSetz('t',t,1)}",t); W(400); g.screenshot(path=f'/tmp/b{4+i}.png')
    ev("()=>{devFeld(null,'R');dMassSetz('t',.12,1)}"); W(300); g.screenshot(path='/tmp/b7.png')
seite(f,1920,980)
