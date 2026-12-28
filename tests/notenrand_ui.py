import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
def f(g,E):
    ev=g.evaluate; W=g.wait_for_timeout; ok=lambda n,b,x='':print('ok  ' if b else 'FEHL',n,x if not b else '')
    ev("()=>{BA.pc={...BA.pc,start:1,dev:1};BAtest.dev({l:[]});waehleSession(KAT.find(s=>s.n==='Eisenherz'),false);uebernimm();gehe('dev');dMassSetz('u','noten',1)}")
    for u in('drums','bass'):
        ev("u=>{devFeld(u,'R')}",u); W(600); ev("()=>{const E=D_().E;edTu(E=>{const T=edTake(E),n=T.n.reduce((a,b)=>b.t>=4&&b.t<8&&Math.abs(b.t-6)<Math.abs(a.t-6)?b:a);T.n=[{...n,t:6,d:.5,n:istTr(inst(E.u))?0:n.n}];E.s=[];});D_().q=.25;edPasse(E);zeichne()}"); W(300)
        def zieh(x,dx,shift=False):
            q=ev("x=>{const E=D_().E,n=edTake(E).n[0],c=[...document.querySelectorAll('canvas')].filter(c=>c.getBoundingClientRect().height>100).sort((a,b)=>b.getBoundingClientRect().width-a.getBoundingClientRect().width)[0].getBoundingClientRect(),tr=istTr(inst(E.u)),r=tr?NTR(E.u).findIndex(t=>t[0]===n.n):NOBEN-n.n;return[c.left+(58+(n.t+(x==='r'?n.d:0)-E.sx)*E.bp+(x==='r'?-4:3))*KF,c.top+(20+(r-E.sy+.6)*E.rh)*KF,E.bp*KF]}",x)
            if shift: g.keyboard.down('Shift')
            g.mouse.move(q[0],q[1]); g.mouse.down(); g.mouse.move(q[0]+dx*q[2],q[1],steps=5); g.mouse.up(); 
            if shift: g.keyboard.up('Shift')
            W(120); return ev("()=>{const n=edTake(D_().E).n[0];return[n.t,n.d]}")
        a=zieh('r',.60); ok(u+' rechts laenger, eingerastet',a[0]==6 and a[1] in(1,1.25),a); a=zieh('r',-3); ok(u+' kuerzer, mindestens ein Raster',a==[6,.25],a); a=zieh('l',-.6); ok(u+' links laenger, Ende steht',abs(a[0]+a[1]-6.25)<.01 and a[0] in(5.5,5.25),a); a=zieh('l',.3); ok(u+' links kuerzer',a[0]%.25==0 and abs(a[0]+a[1]-6.25)<.01,a); a=zieh('r',.33,True); ok(u+' Umschalt frei',(a[0]+a[1])%.25>.01,a)
        n=ev("()=>edTake(D_().E).n.length"); g.keyboard.press('Control+z'); W(100); ok(u+' Strg+Z',ev("()=>{const n=edTake(D_().E).n[0];return Math.abs((n.t+n.d)-6.25)<.01}"))
    ev("()=>{devFeld('drums','R')}"); W(600); frei="()=>{const E=D_().E,Z={};let u=0;for(const n of edTake(E).n)(Z[n.n]=Z[n.n]||[]).push(n);for(const k in Z){const L=Z[k].sort((a,b)=>a.t-b.t);L.forEach((n,i)=>{if(L[i+1]&&n.t+n.d>L[i+1].t+.002)u++;});}return[u,edTake(E).n.length]}"
    ev("()=>{edTu(E=>{const T=edTake(E);T.n=[];for(let i=0;i<32;i++)T.n.push(noteNeu(i*.25,.5,0,.8));})}"); W(300); x=ev(frei); ok('Doublebass ohne Ueberlappung',x==[0,32],x); ok('Laenge = Abstand',ev("()=>edTake(D_().E).n.filter(n=>n.t<7.7).every(n=>Math.abs(n.d-.25)<.001)")); g.screenshot(path='/tmp/r1.png')
    ev("()=>{edTu(E=>{const T=edTake(E),n=T.n.find(n=>Math.abs(n.t-1)<.01);E.s=[n.i];n.t=2;})}"); W(200); x=ev(frei); ok('auf eine andere gezogen: keine doppelt',x==[0,31],x)
    ev("()=>BAtest.dev({l:[]})"); x=ev("()=>ohneUeberlapp([[0,.5,0,1],[.25,.5,0,1],[0,2,3,1]])"); ok('vom Plugin',x[0][1]==.25 and x[2][1]==2,x)
seite(f,1600,900)
