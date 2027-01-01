# Notenstrom: Instrument ziehen, Pattern vorhoeren, in Part und ganzen Song ziehen, Zoom, Umschalten auf Studio
import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
F=[0]
def ok(n,b,x=''): print('ok  ' if b else 'FEHL',n,x if not b else ''); F[0]+=not b
def f(g,E):
    ev=g.evaluate;W=g.wait_for_timeout
    ev("()=>{window.SENDE=[];const a=BA.send;BA.send=(t,d)=>{SENDE.push([t,JSON.stringify(d)]);a(t,d)};BA.pc={...BA.pc,start:1};S.src=0;S.ak=['Am','Am','F','F','C','C','G','G'];waehleSession(KAT.find(s=>s.n==='Letzte Frequenz'),false);uebernimm();gehe('home')}");W(900)
    ok('startet modern',ev("()=>modern()&&stromGross()&&!document.querySelector('[data-kamera]')")); ok('volle Hoehe',ev("()=>Math.abs(AG.h-(BH-56))<2"))
    mid=lambda q:(lambda r:(r['x']+r['width']/2,r['y']+r['height']/2))(g.locator(q).first.bounding_box())
    def zieh(a,z,bild=None,loslassen=True):
        g.mouse.move(*a);g.mouse.down();g.mouse.move(a[0]+9,a[1]+12);W(450);z=z() if callable(z) else z;g.mouse.move(*z,steps=6);W(150)
        if bild:g.screenshot(path=bild)
        if loslassen:g.mouse.up();W(500)
    n0=ev("()=>S.tracks.length"); g.locator('button.bibauf').click();W(700); ok('Bibliothek auf, Arranger kompakt',ev("()=>S.bib&&AG.h<420"))
    g.screenshot(path='/tmp/t1.png')
    zieh(mid('.bibb >> nth=22'),(700,760),'/tmp/t2.png'); u=ev("()=>S.cur"); ok('neue leere Spur, oben gleich Patterns',ev("()=>[S.v,S.tab,S.tracks.length,spur(S.cur)&&spur(S.cur).clips.length]")==['inst','spiel',n0+1,0],[u,ev("()=>[S.v,S.tab,S.tracks.length]")]); ok('Plaetze sichtbar',g.locator('.platz').count()>3); W(400); g.screenshot(path='/tmp/t3.png')
    ev("()=>{SENDE.length=0}"); g.locator('.card').nth(0).click();W(600); P=ev("()=>S.probe&&[S.probe.u===S.cur,S.mitBand]"); ok('spielt mit Band',P==[True,True],P); k=ev("()=>{const k=JSON.parse(SENDE.filter(x=>x[0]==='konfig').pop()[1]);return[k.tracks.length,k.tracks[0].clips.length,k.tracks[0].u===S.cur]}"); ok('Engine: alle Spuren, Pattern je Part',k[0]==n0+1 and k[1]>=10 and k[2],k); ok('kein Loop',['loop','[0,0]'] in ev("()=>SENDE"),ev("()=>SENDE.filter(x=>x[0]!=='konfig'&&x[0]!=='merk')"))
    ok('gestrichelt',g.locator('.clip.mit').count()>=10)
    ev("()=>{BAtest.live({vor:true,takt:5,bpm:120});SENDE.length=0}");W(450); g.locator('.card').nth(1).click();W(600); ok('wechselt',ev("()=>S.probe.pat")!=None); 
    px=ev("()=>{const p=S.parts.find(p=>p.t===5),r=APP().getBoundingClientRect();return[r.left+(AK+xb((p.a+p.b)/2))*KF,r.top+(AG.top+AG.h-120)*KF]}"); zieh(mid('.card >> nth=1'),px,'/tmp/t4.png'); C=ev("()=>spur(S.cur).clips.map(c=>[c.a,c.b])"); ok('nur in der Bridge',C==[ev("()=>{const p=S.parts.find(p=>p.t===5);return[p.a,p.b]}")],C); ok('bleibt bei den Patterns, Song laeuft weiter',ev("()=>S.v==='inst'&&!S.probe&&!SENDE.some(x=>x[0]==='vor'&&x[1]==='false')"),ev("()=>SENDE.filter(x=>x[0]!=='konfig'&&x[0]!=='merk')"))
    f_=lambda:ev("()=>{const f=nsFeld(),r=APP().getBoundingClientRect();return[r.left+(f.x+f.w/2)*KF,r.top+(AG.top+f.y+f.h/2)*KF]}"); zieh(mid('.card >> nth=2'),f_,'/tmp/t5.png'); ok('ganzer Song',ev("()=>spur(S.cur).clips.length===S.parts.length"),ev("()=>spur(S.cur).clips.map(c=>[c.a,c.b])")); ev("()=>zurueck()");W(200); ok('Strg+Z nimmt es zurueck',ev("()=>spur(S.cur).clips.length")==1)
    # zweite Spur desselben Instruments, ohne vorher eine anzulegen
    ev("()=>{bibAuf()}");W(600); ev("i=>oeffneNeu(i)",u.split('#')[0]);W(400); ok('Klick: noch keine Spur',ev("()=>!spur(S.cur)")); zieh(mid('.card >> nth=0'),px); ok('Pattern landet in der eigenen Spur',ev("()=>spur(S.cur).clips.length")==1 and ev("u=>spur(u).clips.length",u)==1)
    ev("()=>{probeAus(true,true);gehe('home');BAtest.live({vor:false,host:true,takt:20,bpm:120})}");W(900); ok('laeuft: nah',ev("()=>SM.nah>.9&&sicht().n<7"),ev("()=>[SM.nah,sicht().n,S.vz]")); g.screenshot(path='/tmp/t6.png'); ev("()=>BAtest.live({host:false})");W(900); ok('steht: ganzer Song',ev("()=>SM.nah===0&&S.Z===0")); 
    g.get_by_role('button',name='Ganzer Song',exact=True).click(); ev("()=>BAtest.live({host:true,takt:20})");W(700); ok('Ganzer Song bleibt',ev("()=>SM.nah===0&&S.Z===0")); ev("()=>BAtest.live({host:false})")
    g.locator('.spk').nth(2).click();W(400); ok('Klick auf Spur oeffnet Patterns',ev("()=>S.v==='inst'&&S.cur===S.tracks[2].u")); ev("()=>gehe('home')");W(500)
    g.get_by_role('button',name='Studio',exact=True).click();W(600); ok('Studio',ev("()=>!modern()&&!!document.querySelector('[data-kamera]')&&BA.pc.ansicht==='studio'")); g.screenshot(path='/tmp/t7.png'); g.get_by_role('button',name='Notenstrom',exact=True).click();W(600); ok('zurueck',ev("()=>modern()&&stromGross()"))
    ok('Solo: wie frueher vier Takte',ev("()=>{S.mitBand=false;oeffne('piano','spiel');SENDE.length=0;klickPat('piano',3);return 1}") and not W(300) and ev("()=>SENDE.some(x=>x[0]==='loop'&&x[1]!=='[0,0]')"))
    print('SUMME FEHL',F[0])
seite(f,1440,900)
