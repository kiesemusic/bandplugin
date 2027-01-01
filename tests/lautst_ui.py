# Lautstaerke je Spur im Arranger, Plugin-Lautstaerke, Hoehe von Intensitaet und Uebergaengen
import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
F=[0]
def ok(n,b,x=''): print('ok  ' if b else 'FEHL',n,x if not b else ''); F[0]+=not b
def f(g,E):
    ev=g.evaluate;W=g.wait_for_timeout;W(300); ok('Grundeinstellung: Intensitaet offen, Uebergaenge zu',ev("()=>S.kAuf===1&&S.uZu===1"))
    ev("()=>{delete S.v113;lade({kAuf:0,uZu:0,v111:1,tracks:[]})}"); ok('altes Projekt: einmal umgestellt',ev("()=>S.kAuf===1&&S.uZu===1")); ev("()=>{lade({...merk(),kAuf:0})}"); ok('danach bleibt die eigene Wahl',ev("()=>S.kAuf===0")); ev("()=>{S.kAuf=1}")
    ev("()=>{S.src=0;S.ak=['Am','Am','F','F','C','C','G','G'];waehleSession(KAT.find(s=>s.n==='Letzte Frequenz'),false);uebernimm();gehe('home')}");W(900)
    n=ev("()=>S.tracks.length"); ok('kleine Spuren: Knobs',g.locator('.sknob').count()==n and g.locator('.svol').count()==0)
    k=g.locator('.sknob').nth(0).bounding_box(); v=ev("()=>S.tracks[0].vol"); g.mouse.move(k['x']+10,k['y']+10);g.mouse.down();g.mouse.move(k['x']+10,k['y']-22,steps=4);W(100); ok('Knob zeigt dB',g.locator('.svt').count()==1); g.screenshot(path='/tmp/l1.png'); g.mouse.up();W(200); v2=ev("()=>S.tracks[0].vol"); ok('Knob macht lauter',v2>v+10,(v,v2)); ok('oeffnet das Instrument nicht',ev("()=>S.v")=='home')
    ev("()=>gehe('mix')");W(500); ok('Mixer steht gleich',abs(float(g.locator('.fad').nth(0).get_attribute('aria-valuenow'))-v2)<=.6); ev("()=>{S.tracks[0].vol=40;z();gehe('home')}");W(600); ok('Knob folgt dem Mixer',g.locator('.sknob').nth(0).get_attribute('aria-valuenow')=='40')
    ev("()=>{KAM.h=80}");W(900); ok('hohe Spuren: Slider',g.locator('.svol').count()==n and g.locator('.sknob').count()==0); s=g.locator('.svol input').nth(1); b=s.bounding_box(); g.mouse.click(b['x']+b['width']*.3,b['y']+b['height']/2);W(200); ok('Slider setzt die Spur',20<ev("()=>S.tracks[1].vol")<40 and ev("()=>S.v")=='home'); s.dblclick();W(200); ok('Doppelklick 0 dB',ev("()=>S.tracks[1].vol")==78 and ev("()=>S.v")=='home')
    # Plugin-Lautstaerke
    a=g.get_by_label('Plugin-Lautstärke'); m=ev("()=>[S.mst,S.alle]"); a.fill('39');W(300); ok('Plugin-Lautstaerke -12 dB',abs(ev("()=>konfig().aus")-.25)<1e-4,ev("()=>konfig().aus")); ok('Master unberuehrt',ev("()=>[S.mst,S.alle]")==m)
    ev("()=>{waehleSession(KAT[3],false);uebernimm()}");W(400); ok('neue Session aendert sie nicht',ev("()=>S.aus")==39); ok('im Projekt gespeichert',ev("()=>merk().aus")==39); ev("()=>{BA.pc={...BA.pc,dev:1};gehe('dev')}");W(700); ok('gilt im Edit Mode',abs(ev("()=>konfig().aus")-.25)<1e-4 and g.get_by_label('Plugin-Lautstärke').count()==1); ev("()=>gehe('home')");W(600)
    # Zeilenhoehe
    zh=ev("()=>ZH()"); ev("()=>{S.uZu=1;S.kAuf=1;z()}");W(200); b=g.locator('.teiler.z').bounding_box(); g.mouse.move(700,b['y']+5);g.mouse.down();g.mouse.move(700,b['y']+125,steps=6);g.mouse.up();W(300); ok('Intensitaet hoeher',abs(ev("()=>LANE()")-178)<3 and ev("()=>BA.pc.kh")>170,ev("()=>LANE()")); ok('Spurhoehe bleibt',ev("()=>ZH()")==zh)
    c=ev("()=>{const c=[...document.querySelectorAll('canvas')].find(c=>c.getAttribute('aria-label')===sag('Intensität'));return[c.height/c.clientHeight,Math.min(2.5,devicePixelRatio*KF)]}"); ok('volle Aufloesung',abs(c[0]-c[1])<.02,c)
    ev("()=>{S.uZu=0;z()}");W(300); ok('zwei Kanten',g.locator('.teiler.z').count()==2); b=g.locator('.teiler.z').nth(1).bounding_box(); u0=ev("()=>ULANE()"); g.mouse.move(700,b['y']+5);g.mouse.down();g.mouse.move(700,b['y']+45,steps=5);g.mouse.up();W(300); ok('Uebergaenge hoeher',abs(ev("()=>ULANE()")-u0-40)<3)
    g.mouse.move(700,500);g.keyboard.down('Shift');g.mouse.wheel(0,-300);g.keyboard.up('Shift');W(700); ok('Umschalt+Rad laesst beide Zeilen in Ruhe',abs(ev("()=>LANE()")-178)<3 and abs(ev("()=>ULANE()")-u0-40)<3); g.screenshot(path='/tmp/l2.png')
    g.locator('.teiler.z').nth(0).dblclick();W(300); ok('Doppelklick stellt zurueck',ev("()=>LANE()")==58)
    ev("()=>{const p=S.parts[1];teilKlick?0:0}") if False else None; ev("()=>{S.schl=[S.parts[1].a,S.parts[1].b,S.parts[1].id];zeichne()}");W(300); r=ev("()=>{const k=[...document.querySelectorAll('.ausr,.ausr~button,.ausr~*')].map(e=>e.getBoundingClientRect().right/KF);return[Math.max(...k),BB]}"); ok('Kopfzeile passt auch mit Loop-Feld',r[0]<=r[1],r); g.screenshot(path='/tmp/l3.png')
    U=ev("()=>{const k=[...document.querySelectorAll('.ausr')][0].parentElement,L=[...k.querySelectorAll('button,[data-jetzt],[data-bpm]')].filter(e=>!e.closest('.menue')&&e.offsetWidth).map(e=>e.getBoundingClientRect()).sort((a,b)=>a.left-b.left);return L.slice(1).filter((r,i)=>r.left<L[i].right-2).length}"); ok('Kopfzeile: nichts ueberlappt',U==0,U); g.screenshot(path='/tmp/l3.png')
    print('SUMME FEHL',F[0])
seite(f,1440,900)
