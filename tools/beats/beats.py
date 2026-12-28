import numpy as np,soundfile as sf,glob,ctypes as C,subprocess,sys,os
from scipy.signal import resample_poly,resample,butter,sosfilt,fftconvolve
SR=48000; V='/tmp/li_VCSL/'; D=C.CDLL('./dsp.so'); P=C.POINTER(C.c_float); fp=lambda a:a.ctypes.data_as(P)
def f32(x): return np.ascontiguousarray(x,dtype=np.float32).copy()
def svf(x,fc,q=2,art=1):
    y=f32(x); f=np.full(len(y),fc,np.float32) if np.isscalar(fc) else f32(fc); D.svf(fp(y),fp(f),len(y),C.c_float(q),art,C.c_float(SR)); return y
def kamm(x,hz,fb=.85,damp=.6): y=f32(x); D.kamm(fp(y),len(y),int(SR/hz),C.c_float(fb),C.c_float(damp)); return y
_c={}
def q_(m):
    if m not in _c:
        f=sorted(glob.glob(V+'**/'+m,recursive=True))[0]; x,s=sf.read(f); x=x.mean(1) if x.ndim>1 else x
        if s!=SR: x=resample(x,int(len(x)*SR/s))
        i=np.argmax(np.abs(x)>.1*np.abs(x).max()); x=x[max(0,i-60):]; _c[m]=x/np.abs(x).max()
    return _c[m]
def hit(m,sek=.12,st=0,hp=0,lp=0,dr=1,cr=0,ring=0,rev=False,a=.001):
    x=q_(m) if isinstance(m,str) else m
    if st: k=2**(st/12); n=int(len(x)/k); x=np.interp(np.arange(n)*k,np.arange(len(x)),x)
    n=int(sek*SR); x=np.pad(x[:n],(0,max(0,n-len(x)))).astype(float); t=np.arange(n)/SR
    if ring: x=x*np.sin(2*np.pi*ring*t)
    if hp: x=svf(x,hp,.7,2)
    if lp: x=svf(x,lp,.7,0)
    x=x/(np.abs(x).max()+1e-9); x=np.tanh(dr*x)/np.tanh(dr)
    if cr: h=cr; x=np.repeat(x[::h],h)[:n]; x=np.round(x*12)/12
    e=np.exp(-t*4.5/sek)*np.minimum(1,t/a)
    if rev: e=e[::-1]*np.minimum(1,(sek-t)/.004); x=x[::-1]
    return x*e
rng=np.random.default_rng(11)
def fm(f,r,i,sek,fall=0): t=np.arange(int(sek*SR))/SR; e=np.exp(-t*5/sek); g=f*np.exp(-t*fall); ph=2*np.pi*np.cumsum(g)/SR; return np.sin(ph+i*e*np.sin(r*ph))*e
def rausch(sek,fc,q=3,dr=2): n=int(sek*SR); t=np.arange(n)/SR; x=svf(rng.standard_normal(n),fc,q,1); x/=np.abs(x).max(); return np.tanh(dr*x)*np.exp(-t*5/sek)
class B:
    def __init__(s,bpm,T=4): s.bpm=bpm; s.s=SR*60/bpm/4; s.N=int(round(s.s*16*T)); s.T=T; s.sp=[]
    def spur(s): return np.zeros((s.N,2))
    def leg(s,Y,x,pos,g=1,pan=0):
        i=int(round(pos*s.s)); idx=(i+np.arange(len(x)))%s.N; w=np.c_[x*np.cos((pan+1)*np.pi/4),x*np.sin((pan+1)*np.pi/4)]*g*1.3; np.add.at(Y,idx,w)
    def muster(s,Y,pat,f,pan=0,lag=0):
        p=pat.replace(' ',''); 
        for k in range(16*s.T):
            c=p[k%len(p)]
            if c!='.': v=int(c)/9; pp=pan(k) if callable(pan) else pan; s.leg(Y,f(k,v),k+lag+rng.normal(0,.012),v**1.25,pp)
    def rund(s,Y,fn): Z=np.concatenate([Y,Y]); R=fn(Z); return R[s.N:2*s.N]   # Filterzustand laeuft im Kreis
    def ein(s,Y,fn): return s.rund(Y,lambda Z:np.c_[fn(Z[:,0]),fn(Z[:,1])])
    def lfo(s,takte,lo,hi,ph=0,form='sin'):
        u=np.arange(2*s.N)/(s.s*16*takte)+ph; w=.5-.5*np.cos(2*np.pi*u) if form=='sin' else u%1; return lo*(hi/lo)**w
    def stufen(s,L,gl=.004):
        k=(np.arange(2*s.N)/s.s).astype(int); x=np.array(L,float)[k%len(L)]; m=int(gl*SR); return np.convolve(x,np.ones(m)/m,'same')+50
    def echo(s,Y,st=3,fb=.45,w=.35,hp=900):
        E=np.zeros_like(Y); g=w
        for k in range(1,7): R=np.roll(Y,int(k*st*s.s),0); E+=g*(R[:,::-1] if k%2 else R); g*=fb
        return Y+s.ein(E,lambda x:svf(x,hp,.7,2))
    def raum(s,Y,sek=.5,w=.2,hp=500):
        m=int(sek*SR); r=rng.standard_normal((m,2))*np.exp(-7*np.arange(m)/m)[:,None]; r/=np.sqrt((r**2).sum(0)); Z=np.concatenate([Y,Y]); R=np.c_[[fftconvolve(Z[:,c],r[:,c])[:len(Z)] for c in(0,1)]].T[s.N:]; return Y+w*s.ein(R,lambda x:svf(x,hp,.7,2))
    def pump(s,Y,tiefe=.6,st=4): u=(np.arange(s.N)/s.s%st)/st; return Y*(1-tiefe*np.exp(-u*5.5))[:,None]
    def zer(s,Y,dr): m=np.sqrt((Y**2).mean())*4+1e-9; return np.tanh(Y/m*dr)*m
    def dazu(s,Y,g): s.sp.append(Y/(np.sqrt((Y**2).mean())+1e-9)*g)
    def summe(s,hp=170,dr=1.5,lp=9000):
        Y=sum(s.sp); M=Y.mean(1,keepdims=True); S_=Y-M; b_=1.7
        while b_>.5 and np.corrcoef((M+S_*b_).T)[0,1]<.35: b_-=.1
        Y=M+S_*b_; Y=s.ein(Y,lambda x:.25*x+.75*svf(x,lp,.7,0)); Y=s.ein(Y,lambda x:svf(svf(x,hp,.7,2),hp,.7,2)); Y/=np.sqrt((Y**2).mean())*5
        def k(Z): l,r=f32(Z[:,0]),f32(Z[:,1]); D.komp(fp(l),fp(r),len(l),C.c_float(.22),C.c_float(3.5),C.c_float(.004),C.c_float(.07),C.c_float(SR)); return np.c_[l,r]
        K=s.rund(Y,k); Y=.6*Y+.9*K; Y=np.tanh(Y*dr*1.6); return Y/np.abs(Y).max()*.9
sh=['Mid_ShakerDouble_Down_rr*.wav','Mid_ShakerLowFaster_Down_rr*.wav']; wech=lambda a:(lambda k:a if k%2 else -a)
def getriebe():
    b=B(140); Y=b.spur(); b.muster(Y,'8364 7354 8463 7365',lambda k,v:hit(sh[k%2],.085 if k%4 else .12,st=[0,4,-3,2][k%4],hp=900,dr=3),wech(.35))
    F=b.lfo(2,700,5200); A=b.ein(Y,lambda x:svf(x,F,2.2,1)*1.6+svf(x,F*2.3,3,1)); b.dazu(b.zer(A+.35*Y,2.5),1)
    Y=b.spur(); st=[900,3200,1500,5200,700,2600,4100,1200,900,6000,1800,3000,700,2200,4800,7000]; b.muster(Y,'7.57 .75. 7.57 .7.7',lambda k,v:rausch(.055,st[(k*5)%16],5,3),wech(.6)); b.dazu(b.echo(Y,3,.5,.4),.65)
    Y=b.spur(); b.muster(Y,'8..5 ..8. .5.. 8.5. 8..5 ..8. .5.8 ..58',lambda k,v:hit('HDrumS_HitMuted_v3*.wav',.11,st=-2 if k%3 else 3,hp=170,lp=1500,dr=6)); b.dazu(b.zer(Y,3),.75)
    Y=b.spur(); b.muster(Y,'..6. .... ..7. ..6. ..6. .... .67. ..6.',lambda k,v:hit('Triangle1_HitFM_v1*.wav',.07,st=-9,ring=1730,dr=3,cr=3),wech(.75)); b.dazu(b.echo(b.raum(Y,.4,.4),3,.55,.5),.5)
    Y=b.spur()
    for k in range(8): b.leg(Y,fm(300+170*k,1.41,5,.05,6),60+k*.5,.4+.07*k,(-1)**k*.6)
    for p in(14,30,46): b.leg(Y,fm(2400,2.7,6,.14,18),p,.8,.3)
    b.dazu(Y,.35); return b.summe(180,1.6,5500)
def rost():
    b=B(140); Y=b.spur(); sr=['BrakeDrum1_Hammer_v3*.wav','BrakeDrum2_Hammer3_v3*.wav','Anvil_Hit2_v3*.wav']
    b.muster(Y,'9..6 ..9. .6.. 9.6. 9..6 ..9. .69. .669',lambda k,v:hit(sr[(k//3)%3],.16 if v>.8 else .07,st=[-12,-7,-15][k%3],hp=220,dr=5,cr=2),lambda k:[-.4,.4,0][k%3]); b.dazu(b.raum(b.zer(Y,3),.35,.35),1)
    Y=b.spur(); b.muster(Y,'6373 6473 6373 6475',lambda k,v:hit('Cabasa1_Rub_v%d*.wav'%(1+k%2),.09,st=[2,7][k%2],hp=1200,dr=4),wech(.5)); b.dazu(b.zer(Y,3),.75)
    Y=b.spur(); r=q_('Ratchet1_Fast_rr1*.wav')
    for p,l,g in((12,4,.7),(28,4,.8),(44,4,.7),(56,8,1)):
        n=int(l*b.s); x=np.resize(r[2000:30000],n)*np.linspace(.2,1,n)*(((np.arange(n)/b.s*2)%1)<.62); b.leg(Y,np.tanh(4*svf(x,np.linspace(500,4500,n),3,1)),p,g,0)
    b.dazu(Y,.5)
    Y=b.spur(); b.muster(Y,'8.6. 8.68 .6.8 6.8.',lambda k,v:rausch(.07,[260,340,260,420][k//4%4],2.5,4)); Y=b.ein(Y,lambda x:kamm(x,146.8,.82,.35)); b.dazu(b.zer(Y,4),.75)
    Y=b.spur(); [b.leg(Y,hit('slapstick_rr1.wav',.5,st=-10,hp=300,dr=4,rev=True),p-.5*SR/b.s,1,0) for p in(32,64)]; b.dazu(b.raum(Y,.8,.6),.3); return b.summe(170,1.8,8000)
def daten():
    b=B(140); Y=b.spur(); g=np.random.default_rng(5); tn=[587,1175,880,1760,2349,698,1397,3520]
    for t in range(4):
        for k in range(32):
            if g.random()<(.62 if k%4 else .95): b.leg(Y,hit(fm(tn[(k*3+t)%8],[1.5,2.76,3.5][k%3],4,.045,3),.045,cr=int(g.choice([2,4,6]))),t*16+k*.5,g.choice([.35,.6,1])*(1.1 if k%8==0 else .8),g.uniform(-.8,.8))
    b.dazu(b.echo(Y,1.5,.4,.3),.75)
    Y=b.spur(); b.muster(Y,'9375 8364 9375 8567',lambda k,v:hit('HiHat_HitC_v2*.wav',.05,st=[5,9,3,12][k%4],hp=3500,dr=4,cr=[1,3][k%2]),wech(.3)); b.dazu(Y,.75)
    Y=b.spur(); b.muster(Y,'7..7 ..7. 7..7 .7.7',lambda k,v:hit(rausch(.09,900,1.2,5),.09,cr=8,hp=250)); F=b.stufen([600,2400,900,3800,500,1500,5000,1100]); b.dazu(b.ein(b.zer(Y,3),lambda x:svf(x,F,3,1)),.9)
    S=sum(b.sp); q=int(b.s)       # Stotterer: kurze Stuecke bleiben haengen
    for p,l,r in((14,.5,4),(30,.25,8),(46,.5,4),(60,.25,16)):
        n=int(l*b.s); i=int(p*b.s); x=S[i:i+n].copy(); x*=np.minimum(1,np.minimum(np.arange(n),np.arange(n)[::-1])/60)[:,None]
        for k in range(r):
            j=i+k*n
            if j+n<=b.N: S[j:j+n]=x*(1-.03*k)
    b.sp=[S]; return b.summe(250,1.6)
def reaktor():
    b=B(140); n=2*b.N; t=np.arange(n)/SR; g=np.random.default_rng(2); no=g.standard_normal(b.N); no=np.concatenate([no,no])
    G=np.array([9,3,6,4,8,3,7,5,9,4,6,3,8,5,7,8])/9; k=(np.arange(n)/b.s); e=G[k.astype(int)%16]*np.exp(-(k%1)*2.3)*np.minimum(1,(k%1)*b.s/150)
    def m(ph,fq):
        x=kamm(no*.4*e,fq,.93,.5); x=np.tanh(3*x/np.sqrt((x**2).mean())/3); x=np.sin(2.6*x)      # gefaltet
        F=b.lfo(4,320,2600,ph)*(.6+.8*e); return svf(x,F,3.5,0)*1.0+.5*svf(x,F*1.9,4,1)
    Y=np.c_[m(0,98.3),m(.06,99.7)][b.N:]*e[b.N:,None]; b.dazu(b.zer(Y,3),1.1)
    Y=b.spur(); b.muster(Y,'..7. ..7. ..7. .77.',lambda k,v:hit('HiHat_HitO_rr1*.wav',.13,st=-5,hp=2500,dr=5,ring=410)); b.dazu(b.raum(Y,.3,.3),.5)
    Y=b.spur(); b.muster(Y,'.4.6 .4.6 .4.6 54.6',lambda k,v:hit(sh[k%2],.06,st=6,hp=4000,dr=3),wech(.6)); b.dazu(Y,.4)
    Y=b.spur(); b.muster(Y,'.... .... .... .... .... ...7 ..7. ....',lambda k,v:hit('Anvil_Hit1_v3*.wav',.3,st=-14,hp=300,dr=4,ring=233)); b.dazu(b.echo(b.raum(Y,.9,.7),3,.5,.5),.35); return b.summe(150,1.7)
def schwarm():
    b=B(128); Y=b.spur(); b.muster(Y,'4276 4286 4276 4387',lambda k,v:hit('Tamb1_Hit_v%d*.wav'%(1+k%2),.09,st=[3,8,0,5][k%4],hp=2500,dr=2.5),wech(.4)); b.dazu(b.pump(Y,.55),1)
    Y=b.spur(); [b.leg(Y,hit(fm([1047,1319,1568,2093][k%4],2.0,3,.07,1),.07,dr=2),k*3%64+0.0,.9 if k%4==0 else .6,.7*np.sin(k*1.9)) for k in range(22) if k*3<64]; b.dazu(b.pump(b.echo(b.raum(Y,.7,.5),3,.55,.55),.5),.5)
    Y=b.spur(); b.muster(Y,'..8. ..8. ..8. ..89',lambda k,v:hit(np.random.default_rng(k%4).standard_normal(9000),.16,hp=5000,dr=2)); b.dazu(b.raum(Y,.35,.35),.6)
    n=2*b.N; g=np.random.default_rng(7).standard_normal(b.N); x=np.concatenate([g,g]); k=np.arange(n)/b.s; F=b.lfo(4,500,6500); e=(np.array([0,.5,.9,.6]*4)[k.astype(int)%16])*np.exp(-(k%1)*1.4); Y=np.c_[svf(x,F,6,1),svf(x[::-1],F*1.07,6,1)][b.N:]*e[b.N:,None]; b.dazu(b.zer(Y,2),.6)
    Y=b.spur(); b.muster(Y,'.... .... .... .... .... .... ..5. 5567',lambda k,v:hit('Clap_rr%d.wav'%(1+k%6),.08,st=k%8-2,hp=700,dr=3),wech(.5)); b.dazu(b.echo(Y,1.5,.4,.3),.4); return b.summe(260,1.3,6000)
def presse():
    b=B(140); Y=b.spur(); T=['TomL_HitS_v3_rr1*.wav','TomL_HitS_v3_rr2*.wav','TomH_HitM_v3_rr2*.wav']
    b.muster(Y,'...7 ..9. .7.5 ..7. ...7 ..9. .7.9 5779',lambda k,v:hit(T[k%3],.26,st=[-2,-4,-1][k%3],hp=120,dr=6),lambda k:[-.35,.35,0][k%3]); b.dazu(b.raum(b.zer(Y,3.5),.7,.45,250),1.1)
    Y=b.spur(); b.muster(Y,'9... ..7. .... 7... 9... ..7. ...7 ..7.',lambda k,v:hit('BrakeDrum2_Hammer3_v3*.wav',.35,st=-17,hp=250,dr=5)); b.dazu(b.raum(b.ein(Y,lambda x:x+.6*kamm(x,73.4*2,.8,.4)),.6,.4),.75)
    Y=b.spur(); b.muster(Y,'7356 7346 7356 7467',lambda k,v:hit('Cabasa1_Hit_rr%d*.wav'%(1+k%2),.07,st=-3,hp=1500,dr=5,cr=2),wech(.45)); b.dazu(b.zer(Y,3),.6)
    Y=b.spur(); c=q_('susCymb1_cresc_2s.wav'); n=int(6*b.s); x=np.interp(np.linspace(0,min(len(c),2*SR)-1,n),np.arange(len(c)),c); x=np.tanh(5*x)*np.linspace(0,1,n)**2*(((np.arange(n)/b.s)%1)<.7); [b.leg(Y,x,p-6,1,q) for p,q in((32,-.3),(64,.3))]; b.dazu(Y,.4)
    Y=b.spur(); [b.leg(Y,hit(np.tanh(6*q_('gong_scrape_mf.wav'))[int(.4*SR):],.4,st=5,hp=600,dr=3),p,1,.2) for p in(20,52)]; b.dazu(b.echo(Y,3,.4,.4),.25); return b.summe(140,1.9)
L=[('Neon-Getriebe',getriebe,'metal'),('Rostkette',rost,'metal'),('Datenstrom',daten,'metal'),('Reaktor',reaktor,'metal'),('Stahlpresse',presse,'halb'),('Schwarm',schwarm,'edm')]
def lufs(x): return 10*np.log10(np.mean(svf(x.mean(1),100,.7,2)**2)+1e-9)
if __name__=='__main__':
    for i,(n,f,band) in enumerate(L,1):
        Y=f(); assert np.isfinite(Y).all(); N=len(Y); sf.write(f'/tmp/beat{i}.wav',Y,SR)
        m,s=sf.read(f'/tmp/bandaus/{band}.wav'); m=resample_poly(m,160,147,axis=0) if s==44100 else m; m=np.pad(m,((0,max(0,2*N-len(m))),(0,0)))[:2*N]; m=m/np.abs(m).max()*.8
        t=np.concatenate([Y,Y]); g=10**((lufs(m)-lufs(t)-6)/20); mix=m+t*g; mix=np.tanh(mix*1.1); mix*=.89/np.abs(mix).max(); solo=t*(10**((lufs(mix)-lufs(t)-1)/20)); solo*=min(1,.89/np.abs(solo).max()); Z=np.concatenate([solo,mix]); Z[-4000:]*=np.linspace(1,0,4000)[:,None]
        sf.write('/tmp/x.wav',Z,SR); subprocess.run(['ffmpeg','-loglevel','error','-y','-i','/tmp/x.wav','-b:a','256k',f'Beat {i} {n}.mp3'])
        X=np.abs(np.fft.rfft(Y.mean(1)))**2; fr=np.fft.rfftfreq(N,1/SR); T=X.sum(); q=[X[(fr>=a)&(fr<z)].sum()/T for a,z in((0,150),(150,600),(600,2500),(2500,8000),(8000,24000))]
        e=np.sqrt(np.convolve(Y.mean(1)**2,np.ones(480)/480,'same'))[::480]; on=(np.diff(np.log(e+1e-3))>.35).sum()/(N/SR)
        naht=abs(Y[0]-Y[-1]).max()/np.percentile(np.abs(np.diff(Y,axis=0)),99); print(f'{i} {n:14s} {N/SR:.2f}s Pegel {lufs(Y):.1f} Crest {-lufs(Y)-.9:.1f} Baender',[f'{v:.2f}' for v in q],f'Anschlaege/s {on:.1f} Naht {naht:.3f} L/R {np.corrcoef(Y.T)[0,1]:.2f}')
