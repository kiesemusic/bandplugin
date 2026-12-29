# Sprachumschalter: alles wechselt sofort, wird gemerkt, Daten und eigene Namen bleiben gleich, nichts laeuft ueber
import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
def ok(n,b,*w): print('ok  ' if b else 'FEHL',n,*([] if b else w))
UEB='''()=>[...document.querySelectorAll('.b,.nw,h3,th,.seg button')].filter(e=>e.offsetParent&&e.scrollWidth>e.clientWidth+3&&e.clientWidth>0&&getComputedStyle(e).display!=='inline'&&!e.querySelector('svg,input,select')&&e.textContent.trim()).map(e=>e.textContent.trim().slice(0,40)+' '+e.scrollWidth+'>'+e.clientWidth)'''
def f(g,E):
    t=lambda:g.evaluate("()=>document.body.innerText"); w=lambda n=250:g.wait_for_timeout(n)
    g.evaluate("()=>{pcSetz({sprache:'de'});BA.sprLog=[];const a=BA.send;BA.send=(t,d)=>{if(t==='pc')BA.sprLog.push(d.sprache);a(t,d);};}"); w()
    g.locator('button[title="Größe von Schrift und Knöpfen"]').click(); w(); g.locator('.menue button',has_text='English').click(); w(400)
    x=t(); ok('sofort englisch','Render' in x and 'All Instruments' in x and 'Exportieren' not in x); ok('gemerkt',g.evaluate("()=>BA.sprLog.at(-1)")=='en'); g.keyboard.press('Escape'); g.evaluate("()=>{S.grm=false;zeichne();}")
    erg={}
    for l in('de','en'):
        g.evaluate("l=>pcSetz({sprache:l})",l); w(); a=[]
        def seh(n): w(450); a.extend(n+': '+q for q in g.evaluate(UEB)); g.screenshot(path=f'/tmp/sv_{l}_{n}.png')
        g.evaluate("()=>{const s=KAT.find(s=>s.n==='Eisenherz');S.v='home';if(!S.tracks.length)uebernimm(null,s);z();}"); seh('home')
        for v in('story','song','mix'): g.evaluate("v=>{S.v=v;z();}",v); seh(v)
        for i in('gtr','drums','piano','synbass'):
            if g.evaluate("i=>{const t=S.tracks.find(t=>inst(t.u)===i);if(!t)return false;S.cur=t.u;S.v='inst';z();return true;}",i): seh(i)
        g.evaluate("()=>{S.v='dev';z();}"); seh('dev'); g.evaluate("()=>{S.v='home';z();}"); w()
        erg[l]=(g.evaluate("()=>JSON.stringify([S.tracks.map(t=>[t.u,t.n,t.clips]),S.parts,S.ton,KAT.map(s=>s.n)])"),a)
    ok('Daten in beiden Sprachen gleich',erg['de'][0]==erg['en'][0])
    neu=[q for q in erg['en'][1] if q.split(' ')[0]] ; print('Ueberlauf DE',len(erg['de'][1]),sorted(set(erg['de'][1]))[:60]); print('Ueberlauf EN',len(neu),sorted(set(neu))[:90])
    g.evaluate("()=>pcSetz({sprache:'de'})"); w(400); x=t(); ok('zurueck auf deutsch','Exportieren' in x and 'Render' not in x)
    ok('Tonarten',g.evaluate("()=>[sag('Fis-Dur','en'),sag('b-Moll','en'),sag('H-Dur','en'),sag('Des-Dur','en')].join()")=='F# major,Bb minor,B major,Db major')
    ok('eigener Name bleibt',g.evaluate("()=>[sag('Nur ein Wort','en'),sag('Mein Lied und Du','en')].join()")=='Nur ein Wort,Mein Lied und Du')
def f2(g,E):
    w=lambda n=300:g.wait_for_timeout(n); g.evaluate("()=>{pcSetz({sprache:'de',dev:1});S.v='story';z();}"); w(500); x=g.evaluate("()=>document.body.innerText")
    ok('Session-Namen auch auf Deutsch englisch','Rain on the Window' in x and 'Heartbeat' in x and 'Regen am Fenster' not in x and 'Exportieren' in x)
    ok('Pattern heisst weiter deutsch',g.evaluate("()=>sag('Herzschlag','de')")=='Herzschlag')
    g.evaluate("()=>{S.such='regen am';z();}"); w(); a=g.evaluate("()=>gefiltert().map(s=>s.n)"); g.evaluate("()=>{S.such='rain on the w';z();}"); w(); ok('Suche alt und neu',a==g.evaluate("()=>gefiltert().map(s=>s.n)")==['Regen am Fenster'],a)
    ok('Einblendung',g.evaluate("()=>sag('„Eisenherz“ ist im Song.','de')+sag('„Eisenherz“ ist im Song.','en')")=='„Iron Heart“ ist im Song.“Iron Heart” is in the song.')
    ok('Umbenennen ohne Aenderung laesst den Namen',g.evaluate("()=>{const s=KAT.find(s=>s.n==='Eisenherz'),k=s.key;edUmbenennen(s,'Iron Heart');return KAT.find(x=>x.key===k).n;}")=='Eisenherz')
    g.evaluate("()=>{const s=KAT.find(s=>s.n==='Eisenherz');BA.k0=KAT.length;edUmbenennen(s,'Kieses Hammer');z();}"); w(); ok('eigener Name gilt',g.evaluate("()=>KAT.some(s=>s.n==='Kieses Hammer')&&!KAT.some(s=>s.n==='Eisenherz')&&KAT.length===BA.k0"))
seite(f); seite(f2)
