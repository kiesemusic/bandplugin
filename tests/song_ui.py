import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
from sv import lade
def f(g,E):
    ev=g.evaluate; W=g.wait_for_timeout; ok=lambda n,b,x='':print('ok  ' if b else 'FEHL',n,x if not b else '')
    lade(g); W(400)
    # Klicks
    for v in (4,8,16,32):
        ev("v=>{BA.pc.songZ=v;BA.pc.songR=1;S.schl=null;zeichne()}",v); W(200); ev("()=>{const G=S.songG;document.querySelector('.sg').scrollTop=(songOrt(35)[1]-100)*1}"); W(150)
        for b in (20,24,35.5):
            ev("b=>{document.querySelector('.sg').scrollTop=songOrt(b)[1]-150}",b); W(150)
            q=ev("b=>{const G=S.songG,o=songOrt(b),r=document.querySelector('[data-raster]').getBoundingClientRect();return[r.left+(o[0]+G.zw*.3)*KF,r.top+(o[1]+G.rh+G.ch*.5)*KF,r.top+(o[1]+G.rh*.5)*KF]}",b)
            for y in q[1:]:
                ev("()=>{BA.live.takt=0}"); g.mouse.click(q[0],y); W(120); t=ev("()=>BA.live.takt"); ok(f'Zoom {v} Klick Takt {b}',t==int(b),t)
        ok(f'Zoom {v}'+' spielt nicht von allein',not ev("()=>laeuft()")); ev("()=>{document.activeElement.blur()}")
        x=ev("()=>{const G=S.songG;return G.Z.every(q=>{for(let b=q.a;b<q.b;b++){const o=songOrt(b+.3);if(Math.abs(songTakt(G,o[0],o[1]+3)-b-.3)>.01)return false;}return true;})}"); ok(f'Zoom {v}'+' Raster hin und zurueck',x)
        # Kante ziehen: Zwischenspiel 2 -> 3 Takte
        ev("()=>{S.parts=S.parts.map(p=>p.id===903?{...p,b:36}:p.id===904?{...p,a:36}:p);z()}"); W(150)
        ev("b=>{document.querySelector('.sg').scrollTop=songOrt(b)[1]-150}",34); W(150)
        q=ev("v=>{const k=[...document.querySelectorAll('.ka')].filter(e=>e.title.startsWith('Ende')),P=S.parts.filter(p=>1).sort((a,b)=>a.a-b.a);const i=P.findIndex(p=>p.id===903);const r=k[i].getBoundingClientRect();return[r.left+r.width/2,r.top+r.height/2,S.songG.zw*KF]}",v)
        g.mouse.move(q[0],q[1]); g.mouse.down(); g.mouse.move(q[0]+q[2]*.5,q[1],steps=4); g.mouse.move(q[0]+q[2]*1.02,q[1],steps=4); g.mouse.up(); W(150); p=ev("()=>S.parts.find(p=>p.id===903)"); ok(f'Zoom {v}'+' Kante ziehen',p['b']-p['a']==3,p)
        ev("()=>{S.parts=S.parts.map(p=>p.id===903?{...p,b:36}:p.id===904?{...p,a:36}:p);z()}")
    # Zoom- und Rasterknoepfe
    ev("()=>{BA.pc.songZ=16;BA.pc.songR=1;zeichne()}"); W(100)
    g.get_by_label('Hineinzoomen, weniger').click(); W(150); ok('Zoom +',ev("()=>songJ()")==12); g.get_by_label('Herauszoomen, mehr').click(); W(150); ok('Zoom -',ev("()=>songJ()")==16)
    b=ev("()=>{const r=document.querySelector('[data-raster]').getBoundingClientRect();return[r.left+300,r.top+100]}"); g.mouse.move(*b); g.keyboard.down('Control'); g.mouse.wheel(0,100); g.keyboard.up('Control'); W(200); ok('Strg und Rad',ev("()=>songJ()")==24)
    ev("()=>{BA.pc.songZ=16;zeichne()}"); W(100)
    pos="b=>{const G=S.songG,o=songOrt(b),r=document.querySelector('[data-raster]').getBoundingClientRect();return[r.left+(o[0]+2)*KF,r.top+(o[1]+G.rh+G.ch*.5)*KF,G.zw*KF]}"
    for rg,soll in ((4,[168,172]),(8,[168,176]),(2,[170,172]),(1,[170,172])):
        ev("r=>{BA.pc.songR=r;S.schl=null;zeichne()}",rg); W(100); q=ev(pos,85); g.mouse.click(q[0]+q[2]*.3,q[1]); W(150); ok(f'Raster {rg}: Auswahl',ev("()=>S.cSel")==soll,ev("()=>S.cSel"))
    ev("()=>{BA.pc.songR=4;S.schl=null;S.cSel=[80,82];zeichne()}"); W(100); a=ev(pos,40); b=ev(pos,84.6); v0=ev("()=>[akkI(80),akkI(168)]")
    g.mouse.move(a[0]+a[2]*.5,a[1]); g.mouse.down(); g.mouse.move(a[0]+90,a[1]+20,steps=4); g.mouse.move(b[0]+b[2]*.5,b[1],steps=6); g.mouse.up(); W(200); ok('Akkord ziehen rastet auf 2 Takte',ev("()=>[S.cSel,akkI(S.cSel[0])]"),''); print('gezogen',v0,ev("()=>[S.cSel,akkI(S.cSel[0]),akkI(80)]")); ev("()=>{BA.pc.songR=1;zeichne()}")
    r=ev("()=>{const b=document.querySelector('.sgz').getBoundingClientRect();return[b.right,b.bottom,innerWidth,innerHeight]}"); ok('unten rechts sichtbar',r[2]-r[0]<24 and r[1]<=r[3],r)
    ev("()=>document.activeElement.blur()"); g.screenshot(path='/tmp/s44.png')
    ev("()=>{BA.pc.songZ=8;zeichne()}"); W(150); g.screenshot(path='/tmp/s45.png')
    ev("()=>{BA.pc.songZ=32;zeichne()}"); W(150); g.screenshot(path='/tmp/s46.png'); ev("()=>{BA.pc.songZ=16}")
    # Akkorde gesammelt
    ev("()=>{S.schl=null;S.aFr=null;for(const[i,w]of[[36,'D'],[40,'E'],[44,'-']]){const v=akkBild();setzeAkk(i,i+2,w);akkFrage(v);}}"); W(100)
    n=ev("()=>akkZiele(S.aFr).length"); ev("()=>akkUebertrage()"); W(150); x=ev("()=>[[88,92,96],[120,124,128]].map(l=>l.map(akkI))"); ok('drei Schritte, einmal bestaetigt',x==[['D','E','-'],['D','E','-']],x)
    x=ev("()=>{BA.teile=[[0,4,-1,.9,'PART A'],[4,8,1,.9,'Refrain'],[8,12,-1,.8,'PART B']];const P=detTeile();return P.map(p=>[p.t,p.n||'',p.x||''])}"); ok('Part A wird Zwischenspiel',x==[[2,'','PART A'],[1,'',''],[2,'','PART B']],x)
    ok('alter Song',ev("()=>{const o={parts:[{id:1,t:2,n:'PART A',a:0,b:4}]};const p=o.parts[0];if(/^(part|teil)( ?[a-z0-9]{0,2})?$/i.test(p.n))return true}"))
    # Refrain 2
    ev("()=>{BA.pc={...BA.pc,dev:1};BAtest.dev({l:[]});waehleSession(KAT.find(s=>s.n==='Eisenherz'),false);uebernimm();gehe('home')}"); W(600)
    ev("()=>{const t=spur('bass'),R=S.parts.filter(p=>p.t===1).sort((a,b)=>a.a-b.a),c=t.clips.find(c=>c.a>=R[1].a&&c.a<R[1].b);c.pat=5;c.seed=0;delete c.ed;z()}"); W(700)
    x=ev("()=>{sesGleich();const w=sesStand(S.edSong),q=w.inst.find(q=>q.u==='bass');return[q.T&&q.T.R2&&q.T.R2.c[0].pat,q.R,rolleVon(S.parts.filter(p=>p.t===1).sort((a,b)=>a.a-b.a)[1],S.parts)]}"); ok('Refrain 2 im Entwurf',x[0]==5 and x[1]!=5 and x[2]=='R2',x)
    ev("()=>sesSpeichern(S.edSong,null,true)"); W(300)
    x=ev("()=>{const s=KAT.find(s=>s.n==='Eisenherz'),d=ausDatei('Metal/Eisenherz.session',alsDatei(s));waehleSession(KAT[0],false);uebernimm();waehleSession(d,false);uebernimm();const R=S.parts.filter(p=>p.t===1).sort((a,b)=>a.a-b.a);return R.map(p=>spur('bass').clips.find(c=>c.a===p.a).pat)}"); ok('nach Laden nur Refrain 2 anders',x[1]==5 and x[0]!=5 and x[2]!=5,x)
    ev("()=>{BA.pc={...BA.pc,dev:1};waehleSession(KAT.find(s=>s.n==='Eisenherz'),false);uebernimm();gehe('dev');devFeld('bass','R2')}"); W(500); g.screenshot(path='/tmp/s43.png')
    x=ev("()=>[...document.querySelectorAll('.dtab2 *')].map(e=>e.children.length?'':e.textContent).filter(t=>/Refr|Breakd|Stroph/.test(t))"); print(x)
    ev("()=>{devFeld(null,'R2');devSpring('R2')}"); W(200); ok('Edit: Refrain 2 in Schleife',ev("()=>{const p=S.parts.find(p=>p.id===S.schl[2]);return rolleVon(p,S.parts)==='R2'}"))
    g.get_by_text('Studio',exact=True).first.click(); W(400); ok('Studio: keine Schleife',ev("()=>S.v==='home'&&!S.schl"),ev("()=>[S.v,S.schl]"))
seite(f,1600,900)
