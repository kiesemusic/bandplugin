# Build 59: Start in den Sessions, Arranger einklappen, View-Menue, Songtext-Zeile, Kiese nickt nicht beim Singen
import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
F=[0]
def ok(n,b,x=''): print('ok  ' if b else 'FEHL',n,x if not b else ''); F[0]+=not b
def f(g,E):
    ev=g.evaluate;W=g.wait_for_timeout;W(300)
    ok('leerer Song: Sessions zuerst',ev("()=>[S.v,S.tracks.length]")==['story',0]); ok('Reiter Main',g.get_by_role('button',name='Main',exact=True).count()==1 and g.get_by_text('Notenstrom').count()==0); g.screenshot(path='/tmp/n1.png')
    h0=ev("()=>AG.h"); g.get_by_label('Arranger einklappen').click();W(700); ok('eingeklappt, Leiste bleibt',ev("()=>AG.zu&&AG.h===37&&!!document.querySelector('.arr.zu')")); b=g.locator('.arr').bounding_box(); ok('Leiste ganz unten',abs(b['y']+b['height']-900)<1.5 and b['height']<39,b); g.screenshot(path='/tmp/n2.png')
    a=g.locator('.szn').nth(3).bounding_box(); g.mouse.move(a['x']+60,a['y']+20);g.mouse.down();g.mouse.move(a['x']+90,a['y']+60,steps=3);W(600); ok('Ziehen klappt auf',ev("()=>AG.h>200&&!AG.zu")); g.mouse.up();W(600); ok('ohne Ablegen wieder zu',ev("()=>AG.zu"))
    g.get_by_label('Arranger ausklappen').click();W(700); ok('wieder da',ev("()=>AG.h")==h0)
    ev("()=>{S.src=0;S.ak=['Am','Am','F','F','C','C','G','G'];waehleSession(KAT.find(s=>s.n==='Letzte Frequenz'),false);uebernimm();gehe('home')}");W(700); z0=ev("()=>ZEIL()"); ok('ohne Text keine Zeile',ev("()=>TEXTH()")==0)
    ev("""()=>{const t='walk alone across the frozen river the morning sun is hiding from my eyes I left my heart beside the open window and every road is made of broken ice'.split(' '),w=[];let a=4;t.forEach((x,i)=>{w.push([a,a+.2,x,'777']);a+=.25+(i%8===7?1.2:0);});BAtest.text({w,st:2,pr:100,sp:'en'})}""");W(400); ok('mit Text eine Zeile mehr',ev("()=>ZEIL()")==z0+27); g.screenshot(path='/tmp/n3.png')
    ev("()=>{window.__t=4.55;window.__i=setInterval(()=>BAtest.live({host:true,takt:__t,bpm:.01}),30)}");W(1300); g.screenshot(path='/tmp/n4.png'); ok('kein Zoom von allein',ev("()=>S.Z===0")); ev("()=>{KAM.z=AW/6}");W(900); g.screenshot(path='/tmp/n4.png')
    hell=lambda:ev("()=>{const c=[...document.querySelectorAll('canvas')].find(c=>c.getAttribute('aria-label')===sag('Songtext')),d=c.getContext('2d').getImageData(0,0,c.width,c.height).data;let n=0;for(let i=0;i<d.length;i+=4)if(d[i]>250&&d[i+1]>250&&d[i+2]>250&&d[i+3]>240)n++;return n}"); h1=hell(); ok('ein Wort leuchtet',h1>20,h1)
    ev("()=>{allesZeigen()}");W(900); g.screenshot(path='/tmp/n5.png'); ok('ganzer Song: Zeile leuchtet auch',hell()>20,hell())
    s=lambda t:ev("t=>{BA.beat=t;BA.live.bpm=120;return KF_.singtZeile()}",t); ev("()=>clearInterval(__i)"); ev("()=>BAtest.live({host:true,bpm:120})"); R=[s(3.5),s(3.9),s(4.5),s(6.1),s(8.5)]; ok('singt nur an Textstellen',s(4.22) and s(4.5) and not s(2) and not s(20),R); ev("()=>{BA.pc={...BA.pc,mitsingen:0}}"); ok('aus: nickt wie frueher',not s(4.5)); ev("()=>{BA.pc={...BA.pc,mitsingen:1};BAtest.live({host:false})}")
    g.get_by_role('button',name='View',exact=True).click();W(300); g.screenshot(path='/tmp/n6.png'); ok('zwei Groessen',g.locator('.menue .dgr').count()==2); g.get_by_label('Größe im Plugin: 5 % kleiner').click();W(700); ok('Plugin kleiner, DEV unveraendert',ev("()=>[BA.pc.gz,(BA.pc.devT||{}).z??1]")==[.95,1],ev("()=>[BA.pc.gz,(BA.pc.devT||{}).z]")); g.get_by_label('Größe im DEV Mode: 5 % kleiner').click();W(700); ok('DEV eigen',ev("()=>[BA.pc.gz,BA.pc.devT.z]")==[.95,.95])
    g.get_by_text('KieseMusic Studio View').click();W(700); ok('Studio',ev("()=>!modern()&&!!document.querySelector('[data-kamera]')&&!S.grm")); g.screenshot(path='/tmp/n7.png'); g.get_by_role('button',name='View',exact=True).click();W(200); g.get_by_text('Main View').click();W(600); ok('Main',ev("()=>stromGross()"))
    g.get_by_role('button',name='View',exact=True).click();W(200); g.mouse.click(600,500);W(300); ok('Klick daneben schliesst das Menue',ev("()=>!S.grm"))
    print('SUMME FEHL',F[0])
seite(f,1440,900)
