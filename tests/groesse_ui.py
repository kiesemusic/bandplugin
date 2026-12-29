import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
def f(g,E):
    ev=g.evaluate;W=g.wait_for_timeout;ok=lambda n,b,x='':print('ok  ' if b else 'FEHL',n,x if not b else '')
    ev("()=>{BA.pc={...BA.pc,start:1};gehe('home')}");W(300)
    if g.locator('.gra').count()==0: g.locator('button[title="Größe von Schrift und Knöpfen"]').click(); W(200)
    kl=g.locator('.gra').first
    for _ in range(3): kl.click()
    W(700); ok('dreimal kleines A: 85 %',abs(ev("()=>BA.pc.gz")-.85)<1e-6,ev("()=>BA.pc.gz"))
    if g.locator('.gra').count()==0: g.locator('button[title="Größe von Schrift und Knöpfen"]').click(); W(200)
    g.screenshot(path='/tmp/gr.png'); g.locator('.gra').nth(1).click(); W(700); ok('grosses A: 90 %',abs(ev("()=>BA.pc.gz")-.9)<1e-6)
    ev("()=>{BA.pc={...BA.pc,dev:1};gehe('dev')}");W(500); g.locator('.gra').first.click(); W(700); ok('Edit Mode eigene Groesse',ev("()=>[dMass('z',1),BA.pc.gz]")==[.95,.9],ev("()=>[dMass('z',1),BA.pc.gz]"))
seite(f,1600,900)
