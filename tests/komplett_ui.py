# Fenster "Alle Samples in eine Datei": wird einmal angeboten, zeigt Fortschritt, fragt nach dem Aufraeumen
import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
F=[0]
def ok(n,b,x=''): print('ok  ' if b else 'FEHL',n,x if not b else ''); F[0]+=not b
def f(g,E):
    ev=g.evaluate;W=g.wait_for_timeout; ev("()=>{window.GES=[];const s=BA.send;BA.send=(t,d)=>{GES.push(t);return s.call(BA,t,d)};BA.keinPack=false;BA.test=false;BA.pc={...BA.pc,kplNein:undefined};BA.pack='Samples: C:\\\\x\\\\BandArchitect.bapack + 2 + 3';S.kpl=null;kplAnbieten(10)}"); W(300)
    D='[role=dialog]'; ok('wird angeboten',g.locator(D).count()==1); g.screenshot(path='/tmp/kpl1.png')
    g.locator(D+' button').nth(1).click(); W(200); ok('packt los',ev("()=>GES.includes('komplett')&&S.kpl.st==='packt'"))
    ev("()=>emp.kompl({st:'packt',p:42,n:0,o:''})"); W(150); ok('zeigt 42 %','42 %' in g.locator(D).inner_text()); g.locator(D+' button').click(); W(150); ok('Hintergrund schliesst das Fenster',g.locator(D).count()==0)
    ev("()=>emp.kompl({st:'fertig',p:100,n:7,o:'C:\\\\Users\\\\x\\\\Documents\\\\KieseMusic\\\\Band Architect'})"); W(200); ok('fertig meldet sich wieder',g.locator(D).count()==1); g.screenshot(path='/tmp/kpl2.png'); g.locator(D+' button').nth(1).click(); W(150); ok('Aufraeumen nur auf Klick',ev("()=>GES.includes('teileWeg')&&S.kpl.st==='prueft'")); ev("()=>emp.kompl({st:'weg'})"); W(100); ok('zu',g.locator(D).count()==0)
    ev("()=>{BA.pack='Samples: BandArchitect_Komplett.bapack + 2';kplAnbieten(10)}"); W(150); ok('bei einer Datei kein Angebot',g.locator(D).count()==0); ok('keine Seitenfehler',not E,E[:3]); print('FEHLER',F[0])
seite(f)
