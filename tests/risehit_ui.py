import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
def f(g,E):
    ev=g.evaluate;W=g.wait_for_timeout;ok=lambda n,b,x='':print('ok  ' if b else 'FEHL',n,x if not b else '')
    lz=lambda t:ev("t=>{const x=SENT.filter(s=>s[0]===t);return x.length?x[x.length-1][1]:null}",t)
    ev("()=>{window.SENT=[];const a=BA.send;BA.send=(t,d)=>{SENT.push([t,JSON.parse(JSON.stringify(d??null))]);a(t,d);};window.NR=n=>muster('soundfx').findIndex(m=>m.n===n);S.parts=[[3,4],[0,8],[4,4],[1,8],[0,8],[1,8]].map(((a)=>([t,l])=>{const p={id:id(),t,a,b:a+l};a+=l;return p;})(0));waehleSession(KAT.find(s=>s.n==='Eisenherz'),false);uebernimm();oeffne('soundfx','spiel')}");W(400)
    ok('alte Fassung nicht in der Auswahl',not ev("()=>katVon('soundfx').includes('Alt')") and g.get_by_text('Hit am Anfang, Riser am Ende').count()==0)
    def klick(n,takt,host=False,schl=None):
        ev("([n,t,h,s])=>{S.probe=null;S.sel=[];BA.live.host=h;BA.live.vor=false;S.schl=s;BA.live.takt=t;SENT.length=0;klickPat.t=0;hoerPat('soundfx',NR(n))}",[n,takt,host,schl]); W(60); return lz('sprung'),lz('loop'),lz('konfig')
    s,l,k=klick('Nur Riser am Part-Ende',5); ok('Riser: Strophe 4 bis 12',s==10 and l==[10,12],[s,l]); c=[t for t in k['tracks'] if t['u']=='soundfx'][0]['clips']; ok('Block bis Part-Ende',c[0][:2]==[8,12] and k['parts']==[[8,12,1]],[c,k['parts']])
    s,l,k=klick('Rise & Hit',5); ok('Rise & Hit laeuft weiter',s==10 and l==[10,14],[s,l])
    s,l,k=klick('Rise & Hit',5,True,[4,12,'x']); ok('in Reaper: Schleife geloest, Sprung knapp vor den Riser',s==9.875 and ev("()=>S.schl===null") and ev("()=>SENT.some(x=>x[0]==='teil'&&x[1]===null)"),[s,l])
    s,l,k=klick('Nur Riser am Part-Ende',5,True,[4,12,'x']); ok('nur Riser: Schleife bleibt',s==9.875 and ev("()=>!!S.schl"),s)
    s,l,k=klick('Großer Impact',5); ok('Impact wie bisher',l==[4,8],[s,l])
    s,l,k=klick('Nur Hit am Part-Anfang',9); ok('nur Hit: auf die Eins',s==4,[s,l])
    s,l,k=klick('Rise & Hit vor Refrain und Breakdown',1); ok('V-Pattern klingt ueberall',s==2 and len(k['parts'])==1,[s,k['parts']])
    ev("()=>{BA.live.host=false;S.schl=null;S.probe=null;S.seite={};z()}"); W(200); g.screenshot(path='/tmp/fx1.png')
    # Edit Mode
    ev("()=>{BA.pc={...BA.pc,dev:1};gehe('dev');const D=D_();D.ort='song';devFeld('soundfx','S')}"); W(400)
    ev("()=>{BA.live.host=true;BA.live.takt=5;const p=S.parts[1];S.schl=[p.a,p.b,p.id];D_().schl=1;SENT.length=0;devHoerPat('soundfx',NR('Rise & Hit'))}"); W(150); ok('Edit, laeuft: Sprung zum Riser, Schleife aus',lz('sprung')==9.875 and ev("()=>!S.schl"),[lz('sprung'),ev("()=>S.schl")])
    ev("()=>{D_().hp=null;BA.live.host=false;BA.live.vor=false;SENT.length=0;devHoerPat('soundfx',NR('Rise & Hit'))}"); W(150); k=lz('konfig'); print('Edit solo',lz('sprung'),lz('loop'),k and k['takte'],k and k['parts'])
    ev("()=>{devStopp();D_().hp=null;D_().ort='allein';SENT.length=0;BA.live.vor=true;BA.live.takt=1;devHoerPat('soundfx',NR('Rise & Hit'))}"); W(150); print('Edit Form',lz('sprung'),lz('loop'),ev("()=>D_().hp&&D_().hp.solo"))
    x=ev("()=>{const L=KAT.filter(s=>s.g==='Metal'||s.g==='Metalcore');return[L.length,L.filter(s=>s.inst.some(q=>inst(q.u)==='soundfx'&&/(Rise|Turbine) & |Raster-Rise &/.test(patN(q.u,q.R)))).length]}"); print('Sessions mit Rise & Hit',x)
seite(f,1600,900)
