import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
def f(g,E):
    ev=g.evaluate; W=g.wait_for_timeout; ok=lambda n,b,x='':print('ok  ' if b else 'FEHL',n,x); P=lambda:ev("()=>S.parts.map(p=>[p.t,p.a,p.b])")
    z="C C G/B G/B Am Am F F".split()*9
    akk=lambda T:ev("([z,t])=>{BAtest.akk({z,src:1,demo:false,ton:'C-Dur',teile:t,info:'Akkorde vom Chord Detector: 36 Abschnitte'})}",[z,T])
    T=[[0.02,4,3,.9,''],[3.98,12,0,.86,''],[12,16.1,4,.6,''],[16,24,1,.95,''],[24,32,0,.8,''],[32,36,-1,.3,'Brücke']]
    ev("()=>{BA.pc={...BA.pc,start:1,songZ:8,songR:1};S.src=1;gehe('song')}"); akk(T); W(400)
    ok('Vorschlaege liegen grau',g.locator('.vt').count()>=6 and P()==[]); g.screenshot(path='/tmp/p1.png')
    g.locator('.vt').first.click(); W(200); ok('Klick uebernimmt einen',P()==[[3,0,4]],P()); akk(T); W(100); ok('gleiche Meldung stoert nicht',P()==[[3,0,4]] and ev("()=>S.vorsch.length")==5)
    g.get_by_role('button',name='Alle übernehmen').click(); W(200); ok('alle',P()==[[3,0,4],[0,4,12],[4,12,16],[1,16,24],[0,24,32],[2,32,36]],P()); ok('unbekannter Teil behaelt Namen',ev("()=>S.parts[5].n")=='Brücke')
    akk(T); W(100); ok('kommt nicht wieder',ev("()=>S.vorsch")is None); g.keyboard.press('Escape'); ev("()=>zurueck()"); W(100); ok('rueckgaengig',P()==[[3,0,4]] and ev("()=>S.vorsch.length")==5); ev("()=>vorwaerts()"); W(100)
    # Kante ueber den Zeilenumbruch ziehen
    ev("()=>{S.parts=[{id:'x',t:0,a:4,b:8}];S.vorsch=null;S.part='x';z()}"); W(200); g.screenshot(path='/tmp/p2.png')
    ras=ev("()=>{const r=document.querySelector('[data-raster]').getBoundingClientRect();return[r.x,r.y,r.width,KF]}"); zw=ev('()=>S.songG.zw*KF'); zh=ev('()=>(S.songG.Z[1].y-S.songG.Z[0].y)*KF')
    def zieh(x0,y0,x1,y1,shot=None):
        g.mouse.move(x0,y0); g.mouse.down(); g.mouse.move((x0+x1)/2,(y0+y1)/2,steps=3); g.mouse.move(x1,y1,steps=4); W(60)
        if shot: g.screenshot(path=shot)
        g.mouse.up(); W(100)
    y=lambda r:ras[1]+zh*r+10; X=lambda b:ras[0]+zw*b
    zieh(X(8)-8,y(0),X(2),y(1),'/tmp/p3.png'); ok('Ende in die naechste Zeile',P()==[[0,4,10]],P())
    zieh(X(2)-8,y(1),X(8)-8,y(0)); ok('und zurueck auf 8',P()==[[0,4,8]],P())
    zieh(X(0)+8,y(1),X(4),y(1)); ok('Griff am Anfang der naechsten Zeile',P()==[[0,4,12]],P())
    zieh(X(4)-8,y(1),X(4)-8,y(2)); ok('ganze Zeile weiter',P()==[[0,4,20]],P())
    zieh(X(4)+8,y(0),X(2)+4,y(0)); ok('Anfang ziehen',P()==[[0,2,20]],P())
    g.keyboard.down('Alt'); g.mouse.click(X(6),y(1)); g.keyboard.up('Alt'); W(100); ok('Alt+Klick teilt',P()==[[0,2,14],[0,14,20]],P())
    g.get_by_role('button',name='+4',exact=True).click(); W(80); g.get_by_role('button',name='−1',exact=True).click(); W(80); ok('Laenge per Knopf',P()==[[0,2,14],[0,14,23]],P())
    g.get_by_label('Art des Songteils').select_option('1'); W(80); g.get_by_role('button',name='Teilen',exact=True).click(); W(80); ok('Art und Teilen',P()==[[0,2,14],[1,14,18],[1,18,23]],P()); g.screenshot(path='/tmp/p4.png')
    zieh(X(2)-8,y(2),X(5),y(2)); ok('gemeinsame Kante schiebt den Nachbarn',P()==[[0,2,14],[1,14,21],[1,21,23]],P())
    ev("()=>{S.parts=[{id:'q',t:1,a:16,b:24}];z();}"); T2=[[0,8,0,.9,''],[8,20,1,.9,'']]; akk(T2); W(150); ok('neue Erkennung: Luecken',ev("()=>S.vorsch.length")==2 and g.get_by_role('button',name='Nur Lücken füllen').count()==1); g.get_by_role('button',name='Nur Lücken füllen').click(); W(100); ok('nur Luecken',P()==[[0,0,8],[1,16,24]],P())
seite(f,1270,800)
