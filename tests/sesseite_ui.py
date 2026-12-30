import sys; sys.path.insert(0,'/tmp')
from ui2 import seite,SP_L
F=[0]
def f(g,E):
    ev=g.evaluate; W=g.wait_for_timeout
    def ok(n,b,i=''): F[0]+=not b; print('ok  ' if b else 'FEHL',n,'' if b else i)
    ev("()=>{waehleSession(KAT.find(s=>s.n==='Eisenherz'),false);gehe('story')}"); W(500); g.screenshot(path=f'/tmp/ss1_{SP_L}.png')
    K=ev("()=>stSpalten(S.story)"); ok('Spalten',all(k in K for k in['I','S','P','R','S2','R2','B','L','O']),K)
    x=ev("()=>{const n=S.story.inst.length;return[document.querySelectorAll('.spz').length,n*stSpalten(S.story).length]}"); ok('alle Felder',x[0]==x[1],x)
    # Pfeil vor und zurueck
    a=ev("()=>{const q=S.story.inst[0];return[q.u,stName(q,dZelle(q,'B'))]}"); s=f'[data-stf="{a[0]}:B"]'
    r=ev("()=>{const L=stListe(S.story.inst[0].u),R=[];for(let i=0;i<L.length+1;i++){stBlaettern(S.story.inst[0],'B',1);R.push(stName(S.story.inst[0],dZelle(S.story.inst[0],'B')));}return[L.length,new Set(R).size,R.includes('Pause')]}"); ok('Pfeile gehen durch alle Patterns',r[2] and r[1]>=r[0]*.95,r)
    # Menue
    for sp in('S','S2','B','O'):
        el=g.locator(f'[data-stf="gtr:{sp}"] .n') if ev("()=>S.story.inst.some(q=>q.u==='gtr')") else g.locator(f'[data-stf="{a[0]}:{sp}"] .n'); el.scroll_into_view_if_needed(); el.click(); W(120)
        ok(sp+' Menue auf',g.locator('[data-pmenue="1"]').count()==1); k=g.locator('[data-pmenue="1"] button[aria-haspopup]'); n=k.count(); k.nth(min(1,n-1)).hover(); W(300); u=g.locator('[data-pmenue="2"]'); ok(sp+' Untermenue',u.count()==1)
        b1=g.locator('[data-pmenue="1"]').bounding_box(); b2=u.bounding_box(); ok(sp+' im Fenster',b2['x']+b2['width']<=1441 and b2['x']>=0 and b2['y']>=0 and b2['y']+b2['height']<=901 and b1['y']+b1['height']<=901,(b1,b2))
        if sp=='S': g.screenshot(path=f'/tmp/ss2_{SP_L}.png')
        w=u.locator('button').nth(1); t=w.locator('span').inner_text(); vor=ev("()=>S.story.inst.map(q=>JSON.stringify([q.S,q.R,q.B,S2A.get(q)&&S2A.get(q).c]))"); w.click(); W(200)
        nn=ev("([u,k])=>{const q=S.story.inst.find(q=>q.u===u);return sag(stName(q,dZelle(q,k)))}",['gtr' if ev("()=>S.story.inst.some(q=>q.u==='gtr')") else a[0],sp]); ok(sp+' gewaehlt '+t,nn==t,nn); ok(sp+' Menue zu',g.locator('[data-pmenue]').count()==0)
    ok('Strophe 2 der anderen bleibt lebendig',ev("()=>S.story.inst.filter(q=>q.T&&q.T.S2).length>=1"))
    # Pause und wieder wie
    el=g.locator('[data-stf="gtr:S2"] .n'); el.scroll_into_view_if_needed(); el.click(); W(100); g.locator('[data-pmenue="1"] button').nth(0).click(); W(150); ok('Pause',ev("()=>!!dZelle(S.story.inst.find(q=>q.u==='gtr'),'S2').leer"))
    el.click(); W(100); g.locator('[data-pmenue="1"] button').nth(1).click(); W(150); ok('wie Strophe 1',ev("()=>dZelle(S.story.inst.find(q=>q.u==='gtr'),'S2').erbt==='S'"))
    el.click(); W(100); g.keyboard.press('Escape'); W(100); ok('Escape',g.locator('[data-pmenue]').count()==0 and ev("()=>S.v==='story'")); el.click(); W(100); g.mouse.click(700,20); W(100); ok('daneben klicken',g.locator('[data-pmenue]').count()==0)
    # jeden Part allein hoeren
    for k in ev("()=>SPALLE"):
        r=ev("k=>{BA.log=[];kAlt='';S.stP=null;stHoer(k);const P=storyTeile(),l=BA.log.filter(x=>x[0]==='loop').pop()[1],p=P.find(p=>p.a===l[0]&&p.b===l[1]),c=BA.log.filter(x=>x[0]==='konfig').pop();return[p&&rolleVon(p,P),!!c,c&&c[1].parts.length]}",k); ok('Part '+k+' allein',r[0]==k and r[1],r)
    ev("()=>{BA.live.vor=true;S.stP='B';stHoer('B')}"); ok('noch ein Klick beendet',ev("()=>!S.probe&&!S.stP")); ev("()=>{BA.live.vor=false}")
    # Aenderung kommt im Song an
    ev("()=>{const q=S.story.inst.find(q=>q.u==='gtr');stSetz('gtr','B',{pat:3});S.parts=[];uebernimm()}"); W(400)
    r=ev("()=>{const p=S.parts.find(p=>rolleVon(p,S.parts)==='B');const c=p&&spur('gtr').clips.find(c=>c.a>=p.a&&c.a<p.b);return[c&&c.pat,!!p]}"); ok('Bridge kommt so im Song an',r[0]==3 or not r[1],r)
    ev("()=>gehe('story')"); W(200); g.get_by_role('button',name='Alle Parts').first.click(); W(500); g.screenshot(path=f'/tmp/ss3_{SP_L}.png'); r=ev("()=>{const e=document.querySelector('.stt');return[e.scrollWidth,e.clientWidth,document.querySelector('[data-stliste]')===null]}"); ok('nichts verschoben',ev("()=>[...document.querySelectorAll('*')].filter(e=>e.scrollLeft&&!e.classList.contains('stt')).map(e=>e.className+' '+e.scrollLeft+' '+e.scrollWidth+' '+e.clientWidth)")==[],ev("()=>[...document.querySelectorAll('*')].filter(e=>e.scrollLeft&&!e.classList.contains('stt')).map(e=>e.className+' '+e.scrollLeft+' '+e.scrollWidth+' '+e.clientWidth)")); ok('alle Parts passen',r[0]<=r[1]+1 and r[2],r)
    # Songtext
    ev('''()=>{const W='Und wenn die Nacht uns wieder fragt wer wir sind dann sagen wir nichts und gehen einfach weiter durch das Licht'.split(' '),w=[];S.parts.forEach((p,i)=>{if(p.t===3||i%5===4)return;let t=p.a+.1,n=0;while(t<p.b-.3){w.push([t,t+.15,W[n%W.length]]);t+=n%7===6?.6:.2;n++;}});BAtest.text({w,st:2,pr:100,sp:'de'});BAtest.akk({z:Array.from({length:120},(_,i)=>['Am','Am','F','F','C','C','G','G'][i%8]),src:1,info:'Akkorde vom Chord Detector: 60 Abschnitte · Songtext 43 %',ton:'a-Moll'});S.src=1;S.cSel=[0,2];gehe('song');zeichne()}'''); W(400)
    for z in(4,8,12,16,24,32):
        ev("z=>{BA.pc.songZ=z;S.folge=null;zeichne()}",z); W(250); g.screenshot(path=f'/tmp/ss4_{SP_L}_{z}.png')
        r=ev("()=>{let a=0,b=0;for(const e of document.querySelectorAll('.stx'))b+=e.title.split(' ').length,a+=e.children.length;const R=[...document.querySelectorAll('.stx')].flatMap(e=>{const L=[...e.children].map(c=>c.getBoundingClientRect());return L.filter((x,i)=>L.some((y,j)=>j>i&&Math.abs(x.top-y.top)<3&&x.right>y.left+.5&&x.left<y.right-.5));}).length;return[a,b,R]}"); ok(f'Songtext Zoom {z}: {r[0]} von {r[1]} Woertern',r[2]==0 and r[0]>=r[1]*(.97 if z<24 else .5),r)
    n=ev("()=>songOrt(20)"); q=ev("()=>{const e=document.querySelector('.stx').getBoundingClientRect();return[e.left+30,e.top+6]}"); ev("()=>{BA.log=[]}"); g.mouse.click(*q); W(150); ok('Klick auf den Text springt',ev("()=>BA.log.some(x=>x[0]==='sprung')"))
    ev("()=>{BAtest.text({w:[],st:0,pr:0,sp:''})}"); W(150); ok('ohne Text keine leere Zeile',g.locator('.stx').count()==0 and ev("()=>S.songG.lh===0"))
    ok('keine Fehler',not E,E[:3])
seite(f); print('Fehler:',F[0])
