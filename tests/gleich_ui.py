import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
FE=[]
def f(g,E):
    ev=g.evaluate; W=g.wait_for_timeout
    def ok(n,b,x=''):
        print('ok  ' if b else 'FEHL',n,x if not b else ''); 
        if not b: FE.append(n)
    ok('startet normal',ev("()=>!istDev()"))
    ev("()=>{BA.pc={...BA.pc,start:1,dev:1};BAtest.dev({l:[]});window.EH=KAT.find(s=>s.n==='Eisenherz').key;window.DW=(u)=>D_().w.inst.find(q=>q.u===u);S.parts=[[3,4],[0,8],[1,8],[0,8],[1,8],[7,8]].map(((a)=>([t,l])=>{const p={id:id(),t,a,b:a+l};a+=l;return p;})(0));}")
    reset="()=>{if(S.v==='dev')devVerlassen('home');S.edSong=null;BA.eb=BA.es=null;S.story=null;S.tracks=[];S.koff={};DS.entw={};S.dev=null;BA.letzt=null;BA.fz={};S.ps={};S.pmix={};S.snd={};S.mst=82;S.mstS=0;S.sum=[0,0,0,.35,0];S.sumS=0;KAT=KAT.map(s=>WERKKAT.find(w=>w.key===s.key)||s)}"
    lad="()=>{waehleSession(sesK(EH));uebernimm();gehe('mix')}"
    # Laden allein aendert nichts
    ev(reset); ev(lad); W(600); ev("()=>gehe('dev')"); W(500); ok('nur laden: kein Entwurf',ev("()=>Object.keys(DS.entw).length")==0,ev("()=>{const a=JSON.parse(BA.eb.c);return JSON.stringify(DS.entw).slice(0,500)}"))
    ev("()=>devVerlassen('home')"); W(500); ok('Edit und zurueck: kein Entwurf',ev("()=>Object.keys(DS.entw).length")==0)
    # alle Sessions: Rundreise ohne Unterschied
    r=ev("""()=>{const F=[];for(const s of KAT){waehleSession(s,false);uebernimm();const a=JSON.parse(songKand(s.key)),w=kopie(sesK(s.key)),n=sesMisch(w,a,a,{song:1});const st=stText(sesK(s.key));/* Song gegen Datei: gleiche Inhalte? */let d=0;const q=kopie(sesK(s.key));for(const x of a.inst){const y=q.inst.find(z=>z.u===x.u);if(!y){d++;continue;}for(const k of a.da)if(k!=='S'&&nz(x,k)!==nz(y,k))d++;}sesGleich();if(n||d||Object.keys(DS.entw).length)F.push([s.n,n,d,Object.keys(DS.entw).length]);DS.entw={};}return[KAT.length,F.length,F.slice(0,6)]}"""); ok('alle Sessions: laden ist verlustfrei',r[1]==0,r)
    for weg in('neu','schon offen','gespeichert','gespeichert+offen'):
        ev(reset)
        if 'offen' in weg: ev("()=>{gehe('dev');devSession(EH,true);devVerlassen('home')}"); W(100)
        ev(lad); W(500); ev("()=>{const t=spur('bass');t.vol=33;setSnd('bass',{komp:.91});S.mst=60;const a=[...S.sum];a[2]=3;setG({sum:a});}"); W(100)
        if 'gesp' in weg: W(500); ev("()=>festSpeichern(fZiel('bass','kanal'),'kanal')"); ok(weg+': Entwurf weg, Datei neu',ev("()=>!DS.entw[EH]&&sesK(EH).inst.find(q=>q.u==='bass').vol===33&&sesK(EH).mst===60"))
        ev("()=>gehe('dev')"); W(100)
        x=ev("()=>[D_().w.n,DW('bass').vol,DW('bass').snd.komp,D_().w.mst,D_().w.sum&&D_().w.sum[2]]"); ok('Mixer -> Edit Mode, '+weg,x==['Eisenherz',33,.91,60,3],x)
    # Edit Mode -> Song
    ev("()=>{devTu(w=>{const q=w.inst.find(q=>q.u==='bass');q.vol=44;q.snd={...q.snd,komp:.2};w.ps={'1':{gtr:{hall:.77}}};});dmMst(71);const q=DW('bass'),n=(dZelle(q,'R').pat+3)%8;window.NP=n;devTu(w=>setzZ(w.inst.find(q=>q.u==='bass'),'R',{pat:n}));}"); W(700)
    x=ev("()=>[spur('bass').vol,S.snd.bass.komp,S.mst,S.ps,spur('bass').clips.filter(c=>S.parts.some(p=>p.t===1&&c.a>=p.a&&c.a<p.b)).map(c=>c.pat===NP),spur('bass').clips.filter(c=>S.parts.some(p=>p.t===0&&c.a>=p.a&&c.a<p.b)).map(c=>c.pat===NP)]"); ok('Edit Mode -> Song',x[0]==44 and x[1]==.2 and x[2]==71 and x[3]=={'1':{'gtr':{'hall':.77}}} and x[4] and all(x[4]) and not any(x[5]),x)
    ev("()=>devVerlassen('story')"); W(300); ok('Edit Mode -> Sessions-Ansicht',ev("()=>S.story.inst.find(q=>q.u==='bass').vol")==44)
    n0=ev("()=>JSON.stringify(DS.entw[EH])"); W(600); ok('Ruhe: Entwurf bleibt stehen',ev("()=>JSON.stringify(DS.entw[EH])")==n0)
    # Sessions-Ansicht -> ueberall
    ev("()=>{const q=S.story.inst.find(q=>q.u==='drums');q.vol=21;storyGeaendert();}"); W(700); ev("()=>gehe('dev')"); W(100); ok('Sessions -> Edit Mode und Song',ev("()=>[DW('drums').vol,spur('drums').vol]")==[21,21],ev("()=>[DW('drums').vol,spur('drums').vol]"))
    # Arranger: Pattern in der Strophe tauschen, Staerke, Instrument raus
    ev("()=>{devVerlassen('home');schritt();const p=S.parts.find(p=>p.t===7),c=spur('gtr').clips.find(c=>c.a>=p.a&&c.a<p.b);window.GP=(c.pat+2)%9;c.pat=GP;c.seed=0;delete c.ed;z();}"); W(700); ev("()=>gehe('dev')"); W(100); ok('Arranger -> Edit Mode',ev("()=>dZelle(DW('gtr'),'D').pat===GP"))
    ev("()=>{devVerlassen('home');S.tracks=S.tracks.filter(t=>t.u!=='bass');z();}"); W(700); ev("()=>gehe('dev')"); W(100); ok('Instrument raus',ev("()=>!DW('bass')"))
    ev("()=>{devZurueck(-1)}"); W(600); ok('Strg+Z im Edit Mode holt es zurueck, auch im Song',ev("()=>!!DW('bass')&&!!spur('bass')&&spur('bass').clips.length>2"))
    # andere Session nur anhoeren trennt den Song nicht
    ev("()=>{devVerlassen('home');waehleSession(KAT.find(s=>s.key!==EH));gehe('mix');spur('gtr').vol=17;z();}"); W(700); ok('Anhoeren trennt nicht',ev("()=>S.edSong===EH&&DS.entw[EH].inst.find(q=>q.u==='gtr').vol===17")); ev("()=>gehe('dev')"); ok('Mixer oeffnet die Session des Songs',ev("()=>D_().w.key===EH&&DW('gtr').vol===17"))
    ev("()=>{devVerlassen('home');waehleSession(KAT.find(s=>s.key!==EH));gehe('dev')}"); W(100); ok('aus Sessions die angeklickte',ev("()=>D_().w.key!==EH"))
    # andere Session laden, Strg+Z: nichts vermischt
    ev("()=>{devVerlassen('home');window.E1=JSON.stringify(DS.entw[EH]);window.K2=KAT.find(s=>s.g==='Pop').key;uebernimm(null,sesK(K2));}"); W(600); ev("()=>zurueck()"); W(600); ok('Strg+Z ueber Sessionwechsel',ev("()=>S.edSong===EH&&!DS.entw[K2]&&JSON.stringify(DS.entw[EH])===E1&&spur('gtr').vol===17"),ev("()=>[S.edSong,!!DS.entw[K2],spur('gtr').vol]")); ev("()=>vorwaerts()"); W(600); ok('und wieder vor',ev("()=>S.edSong===K2&&!DS.entw[K2]&&JSON.stringify(DS.entw[EH])===E1"))
    # Neustart: merk und Entwurf
    ev(reset); ev(lad); W(500); ev("()=>{spur('bass').vol=12;z()}"); W(600); ev("()=>{const m=JSON.parse(JSON.stringify(merk()));lade(m);z()}"); W(600); ev("()=>gehe('dev')"); ok('Neustart',ev("()=>DW('bass').vol")==12)
    ev("()=>{devVerlassen('home');spur('bass').vol=13;z()}"); W(600); ok('danach weiter',ev("()=>DS.entw[EH].inst.find(q=>q.u==='bass').vol")==13)
    # Ziele: Part, Pattern
    ev(reset); ev(lad); W(500); z=ev("()=>fZiele('gtr','eq').map(z=>[z[0],z[2]])"); print(z); ok('Ziele',[a for a,_ in z][:2]==['t','b'] and 'a:1' in [a for a,_ in z] and [a for a,_ in z][-3:]==['p','s','i'])
    ev("()=>{setSnd('gtr',{hall:.9});festZiel('gtr','kanal','a:1')}"); x=ev("()=>[S.snd.gtr.hall??null,S.ps['1'].gtr.hall,snd('gtr').hall]"); ok('Wert wandert in den Part',x[0]!=.9 and x[1]==.9 and x[2]==.9,x)
    k=ev("()=>{const t=konfig().tracks.find(t=>t.u==='gtr');return S.parts.map(p=>[p.t,t.kt&&(t.kt.find(k=>p.a+1>=k[0]&&p.a+1<k[1])||[])[2]?.hall])}"); ok('klingt nur im Refrain',all((h==.9)==(t==1) for t,h in k if h is not None),k); W(600)
    ev("()=>gehe('dev')"); W(100); ok('Part-Klang im Edit Mode',ev("()=>D_().w.ps['1'].gtr.hall")==.9); k=ev("()=>{const t=devKonfig().tracks.find(t=>t.u==='gtr');return t.kt&&new Set(t.kt.map(k=>k[2].hall)).size>1}"); ok('und klingt dort',k)
    ev("()=>{devVerlassen('mix');festSpeichern(fZiel('gtr','kanal'),'kanal')}"); ok('Datei traegt Part-Klang',ev("()=>ausDatei('x/y.session',alsDatei(sesK(EH))).ps['1'].gtr.hall")==.9)
    ev("()=>{BA.fz={eq:'b'};setSnd('drums',{eqAn:true})}"); ok('nur dieses Pattern in der Session',ev("()=>Object.keys(S.ps).some(k=>k.startsWith('p:')&&S.ps[k].drums)"),ev("()=>S.ps"))
    # Noten: Doppelklick Arranger -> EDIT -> nur Session
    ev(reset); ev(lad); W(400); ev("()=>{const p=S.parts.find(p=>p.t===1),c=spur('drums').clips.find(c=>c.a>=p.a&&c.a<p.b);window.DP=c.pat;S.sel=[c.id];oeffne('drums','spiel');S.sel=[c.id];const m=muster('drums')[DP];devVon('drums',m.k,false,{...m,nr:DP,n:patN('drums',DP)})}"); W(500)
    x=ev("()=>[D_().modus,D_().w.key===EH,D_().sel,nzZiel()[0],nzZiele().map(r=>r[2]+' '+r[0]+' '+r[1])]"); print(x); ok('Noten-Fenster der Session',x[0]=='story' and x[1] and x[3]=='t'); g.screenshot(path='/tmp/g1.png')
    ev("()=>{edTu(E=>{edTake(E).n.forEach(n=>{if(n.n===0)n.v=.2;});edTake(E).n.push(noteNeu(1,.5,0,.2));})}"); W(300); g.get_by_role('button',name='Noten speichern').first.click(); W(300)
    x=ev("()=>{const s=sesK(EH),q=s.inst.find(q=>q.u==='drums');return[!DS.entw[EH],nzFelder(s,'drums',DP).length,nzFelder(s,'drums',DP,(u,c)=>!!(c.ed&&c.ed.length)).length,!((pe('drums').basis||{})[patO('drums',DP)]),spur('drums').clips.filter(c=>c.pat===DP).length,spur('drums').clips.filter(c=>c.pat===DP&&c.ed&&c.ed.length).length]}"); ok('nur Session: alle Stellen, Pattern unberuehrt, Song dabei',x[0] and x[1]==x[2]>0 and x[3] and x[4]==x[5]>0,x)
    # nur Part
    ev("()=>{D_().nz='a:'+D_().E.k;edTu(E=>{edTake(E).n.push(noteNeu(3,.5,1,.3));})}"); W(200); ev("()=>nzSpeichern()"); W(100); x=ev("()=>{const q=sesK(EH).inst.find(q=>q.u==='drums');return new Set(RREIHE.map(k=>nz(q,k)).filter(Boolean)).size}"); ok('nur dieser Part weicht ab',x>=2,x)
    # ueberall
    ev("()=>{D_().nz='p';edTu(E=>{edTake(E).n.push(noteNeu(5,.5,1,.3));});nzSpeichern()}"); W(200); ok('Pattern ueberall',ev("()=>!!((pe('drums').basis||{})[patO('drums',DP)])&&!DS.entw[EH]"),ev("()=>[Object.keys(pe('drums').basis||{}),!!DS.entw[EH]]"))
    # Pattern-Modus, nur Session
    ev("()=>{BA.pc.pats={};D_().modus='pattern';D_().u='bass';const L=devPats(),n=dZelle(DW('bass'),'S').pat;window.BP=n;devPattern(L.find(p=>p.nr===n&&!p.eig))}"); W(400); x=ev("()=>nzZiele().map(r=>r[0])"); ok('Pattern-Fenster bietet Session an',x[0]=='t' and x[-1]=='p',x)
    g.locator('select[aria-label="Noten speichern für"]').first.select_option('t'); ev("()=>edTu(E=>{edTake(E).n.push(noteNeu(1,.5,33,.4));})"); W(200); g.screenshot(path='/tmp/g2.png'); g.keyboard.press('Control+s'); W(400); x=ev("()=>[D_().modus,!Object.keys(DS.entw).length,!Object.keys(pe('bass').basis||{}).length,nzFelder(sesK(EH),'bass',BP,(u,c)=>!!(c.ed&&c.ed.length)).length]"); ok('Pattern-Fenster, nur Session gespeichert',x[0]=='story' and x[1] and x[2] and x[3]>0,x)
    # Rettung
    ev(reset); ev("()=>{const s=sesK(EH),alt=alsDatei(s);DS.entw[EH]=ohneNeu({...kopie(s)});DS.entw[EH].inst.find(q=>q.u==='gtr').vol=99;s.inst=kopie(s.inst);s.inst.find(q=>q.u==='bass').vol=31;BA.pc={...BA.pc,rett:0,klog:[{a:'t',k:EH,id:'x',zeit:'1',n:'x',text:alt}]};waehleSession(WERKKAT.find(w=>w.key===EH),false);DS.x=1;}"); ev("()=>{const e=DS.entw[EH];delete DS.entw[EH];BA.pc.rett=1;uebernimm(null,sesK(EH));DS.entw[EH]=e;spur('bass').pan=.4;BA.pc.rett=0;S.koff={['t|'+EH+'|bass']:{w:{komp:1},u:'bass',n:'x'}};z()}"); W(700); x=ev("()=>{const q=u=>DS.entw[EH].inst.find(q=>q.u===u);return[q('gtr').vol,q('bass').vol,q('bass').pan]}"); ok('Rettung: Datei, Entwurf und Song zusammen',x[1]==31 and x[2]==.4,x); print(x)
    ev(reset); ev(lad); W(400); g.screenshot(path='/tmp/g3.png'); ev("()=>oeffne('bass','klang')"); W(300); g.screenshot(path='/tmp/g4.png'); g.get_by_role('button',name='Session Mixer').click(); W(200); ok('Session Mixer',ev("()=>S.v")=='mix'); ev("()=>{gehe('dev');devFeld('bass','S');dMassSetz('u','smix',1)}"); W(300); g.screenshot(path='/tmp/g5.png')
seite(f); print('SUMME FEHL',FE)
