import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
F=[0]
def f(g,E):
    ev=g.evaluate; W=g.wait_for_timeout
    def p(ok,t): F[0]+=not ok; print('ok  ' if ok else 'FEHL',t)
    p(ev("()=>WERKKAT.every(s=>s.mst>20&&s.mst<=82)"),'jede Werks-Session hat einen Master')
    p(ev("()=>S.mst")==58,'neuer Song beginnt mit Reserve')
    ev("()=>{waehleSession(WERKKAT.find(s=>s.n==='Hammerwerk'),false);S.probe={t:'story'}}"); a=ev("()=>konfig().master"); ev("()=>{S.probe=null;uebernimm();}"); W(200); b=ev("()=>konfig().master"); p(abs(a-b)<1e-6 and a<.6,f'Vorschau und Song gleich laut: {a} {b}')
    r=ev("()=>{const s=WERKKAT.find(s=>s.n==='Rechtfertigung'),t=JSON.parse(alsDatei({...s,mst:undefined},{geaendert:true}));const x=ausDatei('Metalcore/Rechtfertigung.session',JSON.stringify(t));t.gesamt=70;const y=ausDatei('Metalcore/Rechtfertigung.session',JSON.stringify(t));return[x.mst,s.mst,y.mst]}"); p(r[0]==r[1] and r[2]==70,f'bearbeitete Session ohne eigenen Master bekommt den gemessenen, eigener bleibt {r}')
    # altes Projekt: Song aus einer Session, Master noch 82. Er bleibt so laut und es entsteht kein Entwurf
    r=ev("""()=>{const s=WERKKAT.find(s=>s.n==='Hammerwerk');KAT=WERKKAT;waehleSession(s,false);uebernimm();S.mst=82;S.mstS=0;const m=JSON.parse(JSON.stringify(merk()));const D=JSON.parse(JSON.stringify(DS.entw));DS.entw={};BA.pc={...BA.pc,dev:0};lade(m);BA.pc={...BA.pc,dev:1};BAtest.dev({l:[]});gehe('home');z();sesGleich();return[S.mst,S.edSong,Object.keys(DS.entw),DS.entw[s.key]&&DS.entw[s.key].mst];}"""); W(500); print(r,ev("()=>[S.mst,Object.keys(DS.entw)]"))
    p(not E,str(E[:3])); print('SUMME FEHL',F[0])
seite(f)
