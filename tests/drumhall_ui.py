import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
def f(g,E):
    ev=g.evaluate;W=g.wait_for_timeout;ok=lambda n,b,x='':print('ok  ' if b else 'FEHL',n,x if not b else '')
    ev("()=>{waehleSession(KAT.find(s=>s.n==='Eisenherz'),false);uebernimm();S.cur='drums';S.tab='klang';gehe('inst')}");W(500)
    ok('alter Knopf weg',g.get_by_text('Kick- und Snare-Hall').count()==0)
    b=g.locator('.kh').first; ok('anfangs an',b.get_attribute('aria-pressed')=='true'); b.click(); W(100); ok('Kick trocken',ev("()=>konfig_().tracks.find(t=>t.u==='drums').snd.kickH===0")); g.screenshot(path='/tmp/kh.png',clip={'x':700,'y':100,'width':900,'height':790}); b.click(); W(80); ok('wieder an',ev("()=>snd('drums').kickH===1"))
    k=g.get_by_text('Reverb Snare',exact=True).first; r=k.bounding_box(); g.mouse.move(r['x']+r['width']/2,r['y']-24); g.mouse.down(); g.mouse.move(r['x']+r['width']/2,r['y']-90,steps=5); g.mouse.up(); W(100); x=ev("()=>konfig_().tracks.find(t=>t.u==='drums').snd.snH"); ok('Reverb Snare wirkt',x>.1,x)
    ev("()=>{setSnd('drums',{kickH:1,snH:.3});S.dhall={u:'drums',k:null};gehe('mix')}"); W(300); g.screenshot(path='/tmp/kh2.png')
seite(f,1600,900)
