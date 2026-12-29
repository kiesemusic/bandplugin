import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
def f(g,E):
    ev=g.evaluate; W=g.wait_for_timeout; ok=lambda n,b,x='':print('ok  ' if b else 'FEHL',n,x if not b else '')
    ev("()=>{BA.pc={...BA.pc,start:1,dev:1};BAtest.dev({l:[]});waehleSession(KAT.find(s=>s.n==='Eisenherz'),false);uebernimm();gehe('home')}"); W(500)
    # Intensitaet
    ev("()=>{const R=S.parts.filter(p=>p.t===1).sort((a,b)=>a.a-b.a);S._=R.map(p=>p.id);for(let b=R[0].a;b<R[0].b;b++)setzeKurve('band',b,.5);for(let b=R[1].a;b<R[1].b;b++)setzeKurve('band',b,.33);const B=S.parts.find(p=>p.t===5);if(B)for(let b=B.a;b<B.b;b++)setzeKurve('drums',b,.2);z()}"); W(500); ev("()=>sesGleich()"); W(200)
    ok('Kurve im Entwurf',ev("()=>!!DS.entw[S.edSong]&&!!DS.entw[S.edSong].kurve")); ev("()=>sesSpeichern(S.edSong,null,true)"); W(300)
    ev("()=>{const s=KAT.find(s=>s.n==='Eisenherz'),d=ausDatei('Metal/Eisenherz.session',alsDatei(s));BA.t1=JSON.stringify(d.kurve)===JSON.stringify(s.kurve);BA.pc={...BA.pc,dev:0};S.kurven={};z();waehleSession(KAT.find(s=>s.n==='Metallherz')||KAT[0],false);uebernimm();waehleSession(s,false);uebernimm();gehe('home')}"); W(400)
    x=ev("()=>{const R=S.parts.filter(p=>p.t===1).sort((a,b)=>a.a-b.a),B=S.parts.find(p=>p.t===5);return[BA.t1,kv('band',R[0].a),kv('band',R[1].a),kv('drums',B.a),kv('band',R[2].a)]}"); ok('Kurve fest, neu geladen, DEV aus',x[0] and abs(x[1]-.5)<.02 and abs(x[2]-.33)<.02 and abs(x[3]-.2)<.02 and x[4]>.6,x)
    # Groesse
    for z in (.5,.7,1):
        ev("z=>{pcSetz({gz:z});passe()}",z)
        for v in ('home','story','song','mix'):
            ev("v=>gehe(v)",v); W(500); g.screenshot(path=f'/tmp/g_{v}_{int(z*100)}.png')
    ev("()=>{S.grm=true;zeichne()}"); W(200); g.screenshot(path='/tmp/g_menue.png'); ev("()=>{S.grm=false;S.dhall={u:'drums',k:null};zeichne()}"); W(200); g.screenshot(path='/tmp/g_hall.png')
    g.get_by_text('Hall ohne Kick',exact=True).first.click(); W(100); ok('Kick raus',ev("()=>snd('drums').kickH===0&&konfig_().tracks.find(t=>t.u==='drums').snd.kickH===0")); ev("()=>{S.dhall=null;S.mixTeil='1';gehe('mix');pmSetz('drums',{snH:.5});zeichne()}"); W(100); x=ev("()=>konfig_().tracks.find(t=>t.u==='drums').tm.map(t=>t.length+':'+t[9])"); ok('Snare-Hall je Part',len(x)>0 and x[0].startswith('11:0.5'),x)
    ev("()=>{S.mixTeil=null;S.link=true;z()}"); a=ev("()=>S.tracks.map(t=>t.vol)")
    def ziehe(sel,dy):
        q=ev("s=>{const e=[...document.querySelectorAll(s)][1].getBoundingClientRect();return[e.left+e.width/2,e.top+e.height*.4]}",sel); g.mouse.move(*q); g.mouse.down(); g.mouse.move(q[0],q[1]+dy,steps=6); g.mouse.up(); W(150)
    ziehe('.fad',18); b=ev("()=>S.tracks.map(t=>t.vol)"); r=[y/x for x,y in zip(a,b)]; ok('LINK im Mixer',max(r)-min(r)<.004 and r[0]<.97,r); g.screenshot(path='/tmp/g_link.png'); m=ev("()=>S.mst"); 
    # Edit Mode
    ev("()=>{S.link=false;BA.pc={...BA.pc,dev:1};gehe('dev');dMassSetz('u','noten',1);devFeld('bass','R')}"); W(600); ev("()=>{S.link=true;zeichne()}"); W(100); a=ev("()=>D_().w.inst.map(q=>q.vol)"); ziehe('.lnk .fad',15); b=ev("()=>D_().w.inst.map(q=>q.vol)"); r=[y/x for x,y in zip(a,b)]; ok('LINK im Edit Mode',max(r)-min(r)<.004 and r[0]<.98,r); ziehe('.lnk .fad',-90); c=ev("()=>D_().w.inst.map(q=>q.vol)"); r=[y/x for x,y in zip(a,c)]; ok('LINK am Anschlag haelt Verhaeltnis',max(r)-min(r)<.004 and max(c)<=100.01,(r,c)); g.screenshot(path='/tmp/g_dev.png'); ev("()=>{S.link=false;devZurueck(-1);devZurueck(-1)}")
    # Playcursor
    for hoer in ('part','alles','pattern'):
        ev("h=>{devStopp&&laeuft()&&devStopp();devHoer(h);devFeld('bass','R');BA.log=[];if(!BA.s0)BA.s0=BA.send;BA.send=(t,d)=>{if(['sprung','teil','loop','vor'].includes(t))BA.log.push([t,d]);return BA.s0(t,d)}}",hoer); W(400)
        q=ev("()=>{const E=D_().E,c=[...document.querySelectorAll('canvas')].filter(c=>c.getBoundingClientRect().height>100).sort((a,b)=>b.getBoundingClientRect().width-a.getBoundingClientRect().width)[0].getBoundingClientRect();return[c.left+(58+(6.1-E.sx)*E.bp)*KF,c.top+c.height*.93]}"); g.mouse.click(*q); W(200)
        print(hoer,ev("()=>JSON.stringify([D_().von,D_().E.vp,BA.log,S.parts.find(p=>p.t===1).a])")); ev("()=>{BA.log=[];devPlay()}"); W(150); print('   Play',ev("()=>JSON.stringify(BA.log)")); g.screenshot(path=f'/tmp/g_cur_{hoer}.png')
seite(f,1600,900)
