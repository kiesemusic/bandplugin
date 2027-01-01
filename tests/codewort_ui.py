import sys; sys.path.insert(0,'/tmp')
from ui3 import *
def f(g,E):
    ev=g.evaluate; W=g.wait_for_timeout
    ev("()=>{BA.pc={...BA.pc,ansicht:'studio'};BA.uhrTest='2027-02-10T12:00';BAtest.live({byp:false,sp0:0,s:[0,0]});gehe('home');window.gespielt=[];}")
    def neu(): ev("()=>{KF_.reset();document.activeElement&&document.activeElement.blur();gehe('home')}"); W(60)
    st=lambda: ev("()=>[KLD.stand(),KF_.K.clip,!!KF_.K.nah]")
    L=ev("()=>KF_.WORT"); bad=[]
    for w in L:
        neu(); a=ev("()=>JSON.stringify([KLD.stand(),KF_.K.clip,!!KF_.K.nah])"); g.keyboard.type(w.lower(),delay=4); r=st()
        if r==['||','Studio',False]: bad.append((w,r))
    print(len(L),'Woerter; ohne sichtbare Wirkung:',bad)
    for t,soll in(('girrl','GIRL||'),('gril','GIRL||'),('girl','GIRL||'),('GIRL','GIRL||')):
        neu(); g.keyboard.type(t,delay=30); W(1100); r=st(); print('ok' if r[0]==soll else 'FEHLT',t,r)
    for t in('showyourtats','showyourtast','showyortats','showyourttats','showyoutats'):
        neu(); g.keyboard.type(t,delay=30); W(1100); r=st(); print('ok' if r[1]=='SHOWYOURTATS' else 'FEHLT',t,r)
    for t in('hallo','test','gitarre'):
        neu(); g.keyboard.type(t,delay=30); W(1100); print('Unsinn',t,st())
    neu(); g.keyboard.type('showyourtats'); W(50); g.keyboard.type('girl'); W(100); print('Look waehrend Auftritt',st())
    neu(); g.keyboard.type('girl'); g.keyboard.type('girl'); print('zweimal girl',st()); W(5100); g.keyboard.type('girl'); print('spaeter nochmal',st())
    neu(); g.keyboard.type('come'); W(100); g.keyboard.type('showyourtats'); print('nach COME',st())
    for i in range(20):
        ev("()=>{for(let i=0;i<40;i++)KF_.denke(.05)}"); W(200); r=st()
        if r[1]=='SHOWYOURTATS': break
    print('  spaeter',r)
    neu(); ev("()=>gehe('dev')"); W(300); g.keyboard.type('girl'); W(1100); print('Edit Mode',st())
    print(E[:4])
seite(f)
