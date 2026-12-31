import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
# Entfallene Werks-Sessions: unberuehrte weg, bearbeitete, mit Entwurf oder Status bleiben
def f(g,E):
    print(g.evaluate("""()=>{const r=[],alt=BA.send;BA.send=(t,d)=>{if(t==='datei')r.push(d);};BA.pc={...BA.pc,werk:11,werkAlt:undefined};BA.dsDa=false;const m=(n,o={})=>{const k={key:'w-'+n.toLowerCase().replace(/[^a-z0-9]+/g,'-'),n,g:'EDM',m:[],e:.9,ch:['Am'],bpm:'140',werk:11,inst:[{u:'drums',vol:80,pan:0,S:0,R:0,B:-1,D:-1,st:.5}]};return['EDM/'+n+'.session',alsDatei(k,o)];};
     dateienDa({ort:'x',l:[m('Lagerhaus'),m('Rave 94',{geaendert:true}),m('Basswelle'),m('Hauptbühne'),m('Blechdose')]});const vor=KAT.length;DS.entw={'w-basswelle':{}};BAtest.dev({l:[['Entwurf 1.json',JSON.stringify({k:'w-basswelle',e:{inst:[]}})],['status.json',JSON.stringify({status:{'w-blechdose':'fertig'}})]]});BA.send=alt;return JSON.stringify([vor,KAT.map(s=>s.n),r.filter(x=>x.weg.length).map(x=>x.weg),r[0]&&r[0].schreib.length]);}""")); print('FEHLER',E[:3])
seite(f)
