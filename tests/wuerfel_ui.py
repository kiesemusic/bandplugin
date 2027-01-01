# Wuerfel: 300 Wuerfe auf Regeln pruefen, Knoepfe nur in der Session-Uebersicht
import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
F=[0]
def ok(n,b,x=''): print('ok  ' if b else 'FEHL',n,x if not b else ''); F[0]+=not b
def f(g,E):
    ev=g.evaluate;W=g.wait_for_timeout
    ev("()=>{BA.pc={...BA.pc,start:1};S.src=0;S.ak=['Am','Am','F','F','C','C','G','G'];gehe('home')}");W(400)
    R=ev("""()=>{const o={n:0,leer:0,fund:0,mel:0,ref:0,stro:0,gtr:0,dop:0,bes:new Set(),ung:0,zahl:{},fremd:0};for(const w of[0,1])for(const g of w?['']:genres())for(let k=0;k<(w?140:22);k++){const s=zSession(!!w,g),I=s.inst,r=I.map(zRolle);o.n++;o.zahl[I.length]=(o.zahl[I.length]||0)+1;if(!I.length)o.leer++;if(!r.includes('T')&&!r.includes('B'))o.fund++;if(r.filter(x=>x==='M').length>1)o.mel++;const c=k=>I.filter(q=>q[k]>=0).length;if(c('R')<c('S')){o.ref++;}if(c('S')<2)o.stro++;if(!I.some(q=>inst(q.u)==='gtr')&&I.some(q=>ZPART.some(k=>q[k]>=0&&/^Mit der Gitarre/.test(patN(q.u,q[k])))))o.gtr++;if(new Set(I.map(q=>q.u)).size!==I.length)o.dop++;for(const q of I)for(const k of ZPART)if(q[k]>=0&&!muster(q.u)[q[k]])o.ung++;if(!w&&s.g!==g)o.fremd++;o.bes.add(I.map(q=>q.u).sort().join());}o.bes=o.bes.size;return o;}""")
    print(R); ok('Regeln',R['leer']==R['fund']==R['mel']==R['stro']==R['gtr']==R['dop']==R['ung']==R['fremd']==0); ok('Refrain nie kleiner',R['ref']<=R['n']*.01,R['ref']); ok('viele Besetzungen',R['bes']>R['n']*.5)
    ok('Hauptfenster ohne Wuerfel',g.get_by_text('Alles wild').count()==0); ev("()=>gehe('story')");W(500); ok('Sessions mit Wuerfel',g.get_by_text('Alles wild').count()==1)
    g.get_by_text('Alles wild').click();W(500); a=ev("()=>S.story.n"); g.get_by_text('Alles wild').click();W(500); b=ev("()=>S.story.n"); ok('zwei Wuerfe',a!=b); ok('spielt',ev("()=>S.probe&&S.probe.t==='story'")); g.screenshot(path='/tmp/w1.png'); g.get_by_label('Voriger Wurf').click();W(400); ok('zurueck',ev("()=>S.story.n")==a)
    ev("()=>{S.fG=['Metal'];z()}");W(300); g.locator('[data-wurf]').click();W(400); ok('Genre',ev("()=>S.story.g")=='Metal')
    ev("()=>uebernimm()");W(500); ok('im Song, ohne fremde Session zu ueberschreiben',ev("()=>S.tracks.length>2&&S.edSong===null")); ev("()=>{dlgAuf('song')}");W(300); ok('speicherbar',ev("()=>!!S.dlg&&S.dlg.ueber===null")); ev("()=>{S.dlg=null;gehe('home')}");W(300); ok('wieder ohne Wuerfel',g.get_by_text('Alles wild').count()==0)
    print('SUMME FEHL',F[0])
seite(f,1440,900)
