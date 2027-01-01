# Fade-In an Uebergaengen: Vorgabe, Ziehen, Wegnehmen, Speichern in der Session
import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
F=[0]
def ok(n,b,x=''): print('ok  ' if b else 'FEHL',n,x if not b else ''); F[0]+=not b
def f(g,E):
    ev=g.evaluate;W=g.wait_for_timeout;W(300)
    r=ev("""()=>{const o={n:0,mit:0,ui:{ja:{},nein:{}},s:0};for(const s of KAT){let x0=0;const P=FORM.map(([t,l],i)=>({id:-i-1,t,a:x0,b:x0+=l})),A=alleSpuren(kopie(s),P);let da=0;for(const t of A)for(const c of t.clips){if(!vlEcht(t,c))continue;o.n++;const i=inst(t.u),f=fiVon(t,c),k=i+': '+patN(t.u,c.pat);if(f){o.mit++;da=1;}(o.ui[f?'ja':'nein']??={})[k]=1;}o.s+=da;}o.ja=Object.keys(o.ui.ja);o.nein=Object.keys(o.ui.nein);delete o.ui;return o}""")
    print(r['n'],'Uebergaenge,',r['mit'],'mit Fade-In, in',r['s'],'Sessions'); open('/tmp/fade.txt','w').write('JA\n'+'\n'.join(sorted(r['ja']))+'\n\nNEIN\n'+'\n'.join(sorted(r['nein']))); ok('Drums und Gezupftes nie',not any(x.split(':')[0] in('drums','beats','cinedrums','percussion','piano','harp','gtr','bass','arp','pulse') for x in r['ja'])); ok('Flaechen schon',r['mit']>50)
    ev("()=>{S.src=0;S.ak=['Am','Am','F','F','C','C','G','G'];waehleSession(KAT.find(s=>s.n==='Letzte Frequenz'),false);uebernimm();gehe('home')}");W(900)
    c=ev("()=>{const t=S.tracks.find(t=>inst(t.u)==='ensemble');const q=t.clips.find(c=>c.a>8);q.vl=2;delete q.fi;const d=S.tracks.find(t=>t.u==='drums'),e=d.clips[0];e.vl=1;z();window.Q=()=>S.tracks.flatMap(t=>t.clips).find(c=>c.id===q.id);KAM.z=100;KAM.h=90;return [q.a,S.tracks.indexOf(t),fiVon(t,q),liegend('ensemble',q.pat),e.a,fiVon(d,e)]}"); print(c); ev("a=>{S.X=Math.max(0,a-4);BAtest.live({takt:a-3})}",c[0]);W(1200); ok('Drums ohne Fade',c[5]==0)
    ok('Symbol an jedem sichtbaren Uebergang',ev("()=>document.querySelectorAll('.ank').length===document.querySelectorAll('.fadeg').length&&document.querySelectorAll('.fadeg').length>0")); g.screenshot(path='/tmp/f1.png')
    h=g.locator('.fadeg').filter(visible=True); i=ev("()=>{const a=[...document.querySelectorAll('.fadeg')];return a.findIndex(e=>e.getAttribute('aria-label').startsWith(sag(spurName(S.tracks.find(t=>inst(t.u)==='ensemble')))))}"); b=g.locator('.fadeg').nth(i).bounding_box(); f0=ev("()=>fiVon(S.tracks.find(t=>inst(t.u)==='ensemble'),Q())"); k=ev("()=>KF*sicht().Z")
    x,y=b['x']+b['width']/2,b['y']+b['height']/2; g.mouse.move(x,y);g.mouse.down();g.mouse.move(x+.5*k,y,steps=5);W(150);g.screenshot(path='/tmp/f2.png');g.mouse.up();W(200); ok('Ziehen macht ihn laenger',abs(ev("()=>Q().fi")-(f0+.5))<.05,(f0,ev("()=>Q().fi"))); ok('Uebergang selbst bleibt',ev("()=>Q().vl")==2)
    ok('geht an die Engine',ev("()=>konfig().tracks.some(t=>t.clips.some(c=>Math.abs((c[9]||0)-Q().fi)<.002&&c[8]===2))"))
    s=ev("()=>{const s=ausSong();const d=ausDatei('X/Y.session',alsDatei({...s,key:'t1',n:'Y'}));const q=d.inst.find(q=>inst(q.u)==='ensemble');return [q.fi,Object.values(q.fi||{}).includes(Q().fi)]}"); ok('steht in der Session-Datei',s[1],s)
    b=g.locator('.fadeg').nth(i).bounding_box(); g.mouse.click(b['x']+5,b['y']+5,button='right');W(200); ok('Rechtsklick: weg',ev("()=>Q().fi")==0); b=g.locator('.fadeg').nth(i).bounding_box(); g.mouse.dblclick(b['x']+5,b['y']+5);W(200); ok('Doppelklick: Vorgabe',ev("()=>Q().fi")is None); g.keyboard.press('Control+z');W(200); ok('Rueckgaengig',ev("()=>Q().fi")==0)
    b=g.locator('.fadeg').nth(i).bounding_box(); x,y=b['x']+b['width']/2,b['y']+b['height']/2; g.mouse.move(x,y);g.mouse.down();g.mouse.move(x+1*k,y,steps=5);g.mouse.up();W(200); ok('aus dem Nichts aufziehen',abs(ev("()=>Q().fi")-1)<.12,ev("()=>Q().fi"))
    print('SUMME FEHL',F[0])
seite(f,1440,900)
