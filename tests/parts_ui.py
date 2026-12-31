import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
def f(g,E):
    ev=g.evaluate; W=g.wait_for_timeout; ok=lambda n,b,x='':print('ok  ' if b else 'FEHL',n,x if not b else '')
    ev("()=>{window.SENT=[];const a=BA.send;BA.send=(t,d)=>{SENT.push([t,JSON.parse(JSON.stringify(d??null))]);a(t,d);};BA.pc={...BA.pc,start:1,dev:1};BAtest.dev({l:[]});window.EH=KAT.find(s=>s.n==='Eisenherz').key;window.DW=u=>D_().w.inst.find(q=>q.u===u);S.parts=[[3,4],[0,8],[1,8],[0,8],[1,8]].map(((a)=>([t,l])=>{const p={id:id(),t,a,b:a+l};a+=l;return p;})(0));waehleSession(sesK(EH),false);uebernimm();gehe('dev');D_().ort='song'}"); W(700)
    lz=lambda t:ev("t=>{const x=SENT.filter(s=>s[0]===t);return x.length?x[x.length-1][1]:null}",t)
    ok('Laden aendert nichts',ev("()=>Object.keys(DS.entw).length")==0)
    ok('Spalten',ev("()=>[...document.querySelectorAll('.dpart')].map(e=>e.dataset.ziel.split(':')[1])")==['I','S','P','R','S2','R2','Z','B','G','L','O']); g.screenshot(path='/tmp/c1.png')
    a=ev("()=>{s2Fuell(D_().w);return D_().w.inst.map(q=>{const x=dZelle(q,'S2');return[q.u,x.auto||0,x.erbt||'',x.pat,x.vs||0]})}"); print(a); ok('Strophe 2 zeigt die Variation',any(x[1] for x in a))
    # stimmt mit dem ueberein, was der Song spielt
    ok('und genau so spielt es',ev("""()=>{const P=S.parts.filter(p=>p.t===0)[1];return D_().w.inst.every(q=>{const x=dZelle(q,'S2'),t=spur(q.u),c=t?t.clips.filter(c=>c.a>=P.a&&c.a<P.b):[];return x.leer?!c.length:c.length>0&&c[0].pat===x.pat&&(x.T||(c[0].seed||0)===(x.vs||grund(q.u,x.pat).seed||0))})}"""))
    # Rand ziehen
    def zieh(u,k,k2,seite='r'):
        d=g.locator(f'[data-ziel="zelle:{u}:{k}"] .dra.{seite}').bounding_box(); z=g.locator(f'[data-ziel="zelle:{u}:{k2}"]').bounding_box(); g.mouse.move(d['x']+4,d['y']+10); g.mouse.down(); g.mouse.move(z['x']+30,z['y']+10,steps=6); W(60); g.screenshot(path='/tmp/c2.png'); g.mouse.up(); W(150)
    ev("()=>{document.querySelector('.dpart').closest('.roll').scrollLeft=200}"); W(100); zieh('bass','R','Z'); ev("()=>{document.querySelector('.dpart').closest('.roll').scrollLeft=0}"); W(100); x=ev("()=>['R','S2','Z','B','G'].map(k=>k==='B'||nz(DW('bass'),k)===nz(DW('bass'),'R')||k)"); ok('nach rechts gezogen',x==[True,'S2',True,True,'G'] or x[0:1]==[True] and x[2]==True and x[3]==True,x); x=ev("()=>[dZelle(DW('bass'),'S2').pat===dZelle(DW('bass'),'R').pat,DW('bass').T.S2.c.length]"); ok('auch Strophe 2',x==[True,1],x)
    x=ev("()=>D_().w.inst.filter(q=>q.u!=='bass').map(q=>[q.u,dZelle(q,'S2').pat,dZelle(q,'S2').vs||0])"); ok('andere behalten ihre Variation',x==[[y[0],y[3],y[4]] for y in a if y[0]!='bass'] or all(p[1]==q[1] for p,q in zip(x,[[y[0],y[3]] for y in a if y[0]!='bass'])),x)
    g.keyboard.press('Control+z'); W(200); ok('ein Strg+Z',ev("()=>!DW('bass').T||!DW('bass').T.S2")); zieh('drums','R','P','l'); ok('nach links',ev("()=>nz(DW('drums'),'P')===nz(DW('drums'),'R')")); W(600); ok('im Song angekommen',ev("()=>DS.entw[EH].inst.find(q=>q.u==='drums').P===dZelle(DW('drums'),'R').pat"))
    # fehlender Part: Ersatz
    ev("()=>{SENT.length=0;BA.live.takt=0}"); g.locator('[data-ziel="part:G"] > div').click(); W(200); R=ev("()=>S.parts.find(p=>p.t===1)"); ok('springt auf den Refrain',lz('sprung')==R['a'],lz('sprung')); ok('Hinweis',g.get_by_text('gibt es in diesem Song nicht').count()>=1); k=lz('konfig') or ev("()=>JSON.parse(JSON.stringify(konfig()))"); pd=ev("()=>dZelle(DW('gtr'),'G').pat"); c=[t for t in k['tracks'] if t['u']=='gtr'][0]['clips']; c=[x for x in c if x[0]<=R['a']<x[1]]; ok('spielt das Breakdown-Pattern im Refrain',c and c[0][3]==pd,[c,pd]); ok('Part-Art fuer die Engine',[p for p in k['parts'] if p[0]==R['a']][0][2]==6); g.screenshot(path='/tmp/c3.png')
    ev("()=>devPlay()"); W(80); ok('Play: Schleife dort',(lz('teil') or [])[:2]==[R['a'],R['b']],lz('teil'))
    ev("()=>devFeld('gtr','B')"); W(150); k=ev("()=>JSON.parse(JSON.stringify(konfig()))"); pb=ev("()=>dZelle(DW('gtr'),'B').pat"); c=[x for x in [t for t in k['tracks'] if t['u']=='gtr'][0]['clips'] if x[0]<=R['a']<x[1]]; ok('Feld in der Bridge ebenso',c[0][3]==pb,[c,pb])
    ev("()=>devFeld('gtr','R')"); W(150); k=ev("()=>JSON.parse(JSON.stringify(konfig()))"); ok('Refrain wieder echt',[p for p in k['parts'] if p[0]==R['a']][0][2]==1); ok('Song selbst unberuehrt',ev("()=>S.parts.every(p=>!p.rk)&&S.parts.map(p=>p.t).join('')==='30101'"))
    # Strophe 2 eigener Mix
    ev("()=>{dpSetz('gtr','S2',{hall:.4})}"); W(100); x=ev("()=>pmFuer(D_().w.pm,'gtr',S.parts).map(x=>x[0])"); ok('Mix nur Strophe 2',x==[ev("()=>S.parts.filter(p=>p.t===0)[1].a")],x)
    # Solo eigenes Pattern, Datei
    ev("()=>{devTu(w=>{setzZ(w.inst.find(q=>q.u==='gtr'),'G',{pat:3});setzZ(w.inst.find(q=>q.u==='gtr'),'Z',{pat:4});setzZ(w.inst.find(q=>q.u==='gtr'),'S2',{pat:5});})}"); x=ev("()=>{const q=ausDatei('x/y.session',alsDatei(D_().w)).inst.find(q=>q.u==='gtr');return[q.G,q.Z,q.T.S2.c[0].pat]}"); ok('Datei',x==[3,4,5],x)
    W(600); x=ev("()=>spur('gtr').clips.filter(c=>c.a>=S.parts.filter(p=>p.t===0)[1].a&&c.a<S.parts.filter(p=>p.t===0)[1].b).map(c=>c.pat)"); ok('Strophe 2 im Song',x==[5],x)
    ev("()=>{const P=[...S.parts];P.push({id:id(),t:6,a:36,b:44});S.parts=P;}"); 
    # Schieber
    x=ev("()=>{const r=document.querySelector('.dtab2');return[r.scrollWidth>r.clientWidth,r.scrollWidth,r.clientWidth]}"); ok('Schieber da',x[0],x); ev("()=>{document.querySelector('.dtab2').scrollLeft=9999}"); W(150); g.screenshot(path='/tmp/c4.png')
    # DEV aus mit offenem
    g.get_by_role('button',name='DEV',exact=True).click(); W(200); ok('fragt nach',g.get_by_role('dialog').count()==1 and ev("()=>istDev()")); g.screenshot(path='/tmp/c5.png'); g.get_by_role('button',name='Zurück',exact=True).last.click(); W(100); ok('Zurueck',ev("()=>istDev()&&!S.devfr")); g.get_by_role('button',name='DEV',exact=True).click(); W(100); g.get_by_role('button',name='Alles speichern und ausschalten').click(); W(300); ok('gespeichert und aus',ev("()=>!istDev()&&S.v==='home'&&!DS.entw[EH]&&sesK(EH).inst.find(q=>q.u==='gtr').G===3"))
    g.get_by_role('button',name='DEV',exact=True).click(); W(200); g.get_by_role('button',name='DEV',exact=True).click(); W(200); ok('nichts offen: keine Frage',ev("()=>!istDev()&&!S.devfr")); g.screenshot(path='/tmp/c6.png')
seite(f,1600,900)
