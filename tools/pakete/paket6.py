# Beats, Sound FX, Kino Drums, Harfe -> BandArchitect_6.bapack
import sys,os,re,struct; sys.path.insert(0,'/home/claude/beats'); os.chdir('/home/claude/beats')
from beats3 import *; import beats3
from scipy.signal import butter,sosfilt
Z='/home/claude/pk/BandArchitect_6.bapack'; OUT=open('/home/claude/p6/d.bin','wb'); H=[]; pos=0; g=np.random.default_rng(6)
def add(nm,x,note,dyn=0,rr=0,st=0,cent=0.,an=0,peak=None,rms=None,fade=.05):
    global pos
    x=np.asarray(x,float); x=x[:,None] if x.ndim==1 else x; x=x.copy(); m=min(int(fade*SR),len(x)//3)
    if m: x[-m:]*=(np.cos(np.linspace(0,np.pi/2,m))**2)[:,None]
    pk=peak or float(abs(x).max())+1e-9; r=x[an:an+int(.35*SR)]; rms=rms or float(np.sqrt((r**2).mean()))+1e-9; d=np.round(np.clip(x/pk,-1,1)*32000).astype('<i2'); OUT.write(d.tobytes()); H.append(f'{nm};{st};{note};{dyn};{rr};{cent:.2f};{x.shape[1]};{len(x)};{pos};{an};0;0;{pk/32000:.6g};{rms:.6g};0;0;'); pos+=d.nbytes
def stand(n): print(n,len(H),'%.0f MB'%(pos/1e6),flush=True)
# ---- Beats: sechs Tempi, viertelweise geschnitten, Nahtstellen ergeben zusammen genau 1
TEMPI=[84,100,118,140,166,197]; F_=240
for i in range(len(ALLE)):
    for t,bpm in enumerate(TEMPI):
        Y=bau(i,bpm); Y=Y*10**((-14-lufs(Y))/20); N=len(Y); s4=SR*60/bpm; pk=float(abs(Y).max())+1e-9
        for q in range(16):
            a,z=int(round(q*s4)),int(round((q+1)*s4)) if q<15 else N; x=Y[np.arange(a-F_,z)%N].copy(); u=(np.arange(F_)+.5)/F_; x[:F_]*=u[:,None]; x[-F_:]*=(1-u)[:,None]; add('Bt',x,t*16+q,st=i,an=F_,peak=pk,rms=.2,fade=0)
stand('Beats')
# ---- Hilfen
def lies(p,mono=False):
    f=sorted(glob.glob(V+'**/'+p,recursive=True)); assert f,p; x,s=sf.read(f[0],always_2d=True); x=x[:,:2]; x=np.c_[x,x][:,:2] if x.shape[1]==1 else x
    if s!=SR: from math import gcd; k=gcd(SR,s); x=resample_poly(x,SR//k,s//k,axis=0)
    e=abs(x).max(1); i=int(np.argmax(e>.12*e.max())); return x[max(0,i-96):]
nr=lambda x,p=1.: x*p/(abs(x).max()+1e-12)
def flt(x,f,art): return sosfilt(butter(2,f,art,fs=SR,output='sos'),x,axis=0)
def rate(x,st): k=2**(st/12); n=int(len(x)/k); u=np.arange(n)*k; return np.c_[np.interp(u,np.arange(len(x)),x[:,0]),np.interp(u,np.arange(len(x)),x[:,1])]
def hall(x,sek,w,hoch=5500,tief=120,vor=.012):
    m=int(sek*SR); r=g.standard_normal((m,2))*np.exp(-6.2*np.arange(m)/m)[:,None]; r=flt(flt(r,hoch,'low'),tief,'high'); r/=np.sqrt((r**2).sum(0)); v=int(vor*SR); L=len(x)+m+v; y=np.zeros((L,2)); y[:len(x)]=x; 
    for c in(0,1): y[v:v+len(x)+m-1,c]+=w*fftconvolve(x[:,c],r[:,c])
    return y
def stapel(L,breit=.7,streu=.012,sek=None):
    n=max(map(len,L))+int(streu*SR)+1; Y=np.zeros((n,2))
    for k,x in enumerate(L): a=int((0 if k==0 else g.random()*streu)*SR); p=(0 if k==0 else (-1)**k*breit*(.4+.6*g.random())); m=x.mean(1); w=.5*x+.5*np.c_[m*np.cos((p+1)*np.pi/4),m*np.sin((p+1)*np.pi/4)]*1.41; Y[a:a+len(x)]+=w
    return Y[:int(sek*SR)] if sek else Y
def sat(x,d): return np.tanh(nr(x)*d)/np.tanh(d)
def ab(x,s): n=min(len(x),int(s*SR)); x=x[:n].copy(); m=int(n*.45); x[-m:]*=(np.cos(np.linspace(0,np.pi/2,m))**2)[:,None]; return x
def an_(x): e=abs(x).max(1); return int(np.argmax(e>.3*e.max()))
def leg(x,p,d,r,s=5.,d_=1.4): x=ab(x,s); x=sat(x,d_); add('Kd',x,p,d,r,an=min(480,an_(x)))
def subk(sek,f0,f1,fall,dr=1.6): t=np.arange(int(sek*SR))/SR; y=np.tanh(dr*np.sin(2*np.pi*np.cumsum(f1+(f0-f1)*np.exp(-t*fall))/SR))*np.exp(-t*4.2/sek)*np.minimum(1,t/.002); return np.c_[y,y]
# ---- Kino Drums
BD=[[ 'BDrumNew_hit_v3_rr%d_Sum.wav'],['BDrumNew_hit_v5_rr%d_Sum.wav'],['BDrumNew_hit_v7_rr%d_Sum.wav']]
for d in range(3):
    for r in range(4):
        x=nr(lies(BD[d][0]%(1+r%2))); y=nr(lies('HDrumL_Hit_v%d_rr%d_Sum.wav'%(2 if d==0 else 3,1+r%2))); z=nr(lies('TomL_HitM_v%d_rr%d_Mid.wav'%(2+d,1+(r//2)))); w=nr(lies(['bassdrum_hit_mf1.wav','bassdrum_hit_f.wav','bassdrum_hit_ff.wav'][d])); de=g.uniform(-.7,.7)
        E=stapel([rate(x,-1+de),rate(y,-4+de),rate(z,-5-de)*.8,w*.8,rate(x,1.2)*.5],.7,.010); E=nr(E); s=subk(1.3,95,41,16)*(.45+.12*d); E[:len(s)]+=s[:len(E)]; leg(hall(ab(E,3.2),2.6,.30+.05*d),0,d,r,5.2,1.3+.35*d)      # Donner: viele Trommeln auf einmal
        leg(hall(ab(rate(x,de*.5),3),1.8,.18),1,d,r,4,1.2+.2*d)                                                                                                                       # eine grosse Trommel
        a=[nr(lies('TomL_HitM_v%d_rr%d_Mid.wav'%(2+d,1+k%2))) for k in range(2)]; b=[nr(lies('HDrumL_Hit_v%d_rr%d_Sum.wav'%(2 if d==0 else 3,1+k%2))) for k in range(2)]; leg(hall(ab(nr(stapel([rate(a[r%2],-3+de),rate(a[1-r%2],-4.5),rate(b[r%2],-1),rate(b[1-r%2],-2.2-de)],.9,.014)),1.8),1.6,.28),2,d,r,3,1.5+.3*d)   # tiefe Trommelreihe
        a=[nr(lies('TomH_HitM_v%d_rr%d_Mid.wav'%(2+d,1+k%2))) for k in range(2)]; b=[nr(lies('HDrumS_Hit_v%d_rr%d_Sum.wav'%(2 if d==0 else 3,1+k%2))) for k in range(2)]; leg(hall(ab(nr(stapel([rate(a[r%2],1+de),rate(a[1-r%2],-.5),rate(b[r%2],2),rate(b[1-r%2],.8-de)],.9,.013)),1.2),1.4,.24),3,d,r,2.4,1.5+.3*d)  # hohe Trommelreihe
        c=[nr(lies('HDrum%s_HitMuted_v%d_rr%d_Sum.wav'%(q,2 if d==0 else 3,1+(k+r)%2))) for k,q in enumerate('LSLS')]; leg(hall(ab(nr(stapel([rate(k,1+de*.6+j*.7) for j,k in enumerate(c)],.9,.009)),.5),.7,.16),4,d,r,1.1,1.6)   # gedaempfte Reihe, treibt
        c=[nr(lies('Tom%s_rimS_v%d_rr%d_Mid.wav'%(q,2 if d<2 else 4,1+(k+r)%2))) for k,q in enumerate('LHLH')]; leg(hall(ab(nr(stapel([rate(k,2+de+j*.6) for j,k in enumerate(c)],.95,.010)),.45),.8,.18),5,d,r,1.1,1.4)   # Raender
    for r in range(3): leg(hall(ab(rate(lies('Anvil_Hit%d_v%d_rr1_Mid.wav'%(r+1,d+1)),-2),1.6),1.6,.25),6,d,r,3,1.2)
    for r,n in enumerate(('BrakeDrum1_Hammer_v%d_rr1_Mid.wav'%(d+1),'BrakeDrum2_Hammer3_v%d_rr1_Mid.wav'%(d+1))): leg(hall(ab(rate(lies(n),-1),1.4),1.4,.25),7,d,r,2.6,1.4)
    x=lies(['gong_mf.wav','gong_f.wav','gong_fff.wav'][d]); x=nr(x); s=subk(1.6,80,38,14)*(.2+.15*d); x[:len(s)]+=s; leg(x,8,d,0,8,1.2); x=lies(['gong_2_mp.wav','gong_2_f.wav','gong_fff.wav'][d]); leg(rate(x,1.3),8,d,1,7,1.2)
    leg(hall(ab(lies(['susCymb1_hit_mp1.wav','susCymb1_hit_f1.wav','susCymb1_hit_fff1.wav'][d]),5),1.5,.12),9,d,0,5.5,1.2)
for r in range(1,4): leg(hall(ab(rate(lies(f'slapstick_rr{r}.wav'),-3),.5),1.6,.4),11,0,r,1.8,1.8)
LEN=[1.2,1.6,2.2,3.,4.,5.5,7.5]; CR={1.5:'1.5s',2:'2s',4:'4s',7.5:'7.5s'}
def dehn(x,sek): n=int(sek*SR); u=np.linspace(0,len(x)-1,n); return np.c_[np.interp(u,np.arange(len(x)),x[:,0]),np.interp(u,np.arange(len(x)),x[:,1])]
for i,s in enumerate(LEN):
    q=min(CR,key=lambda k:abs(np.log(k/s))); x,_s=sf.read(glob.glob(V+f'**/susCymb1_cresc_{CR[q]}.wav',recursive=True)[0],always_2d=True); x=np.c_[x,x][:,:2]; x=resample_poly(x,480,_s//100,axis=0) if _s!=SR else x; e=np.sqrt(np.convolve((x**2).mean(1),np.ones(2400)/2400,'same')); p=int(e.argmax()); x=nr(dehn(x[max(0,p-int(q*SR)):p],s)); u=np.arange(len(x))/len(x); add('Kd',x*(u**.6)[:,None],1000+i,an=0,rms=.2,fade=.03)
    b=lies('bassdrum_roll_fast_f.wav'); b=np.tile(b[int(.3*SR):int(min(len(b),2.3*SR))],(6,1))[:int(s*SR)]; u=np.arange(len(b))/len(b); b=sat(hall(b*(u**1.7)[:,None],1.2,.25)[:len(u)],1.6); add('Kd',b,1200+i,an=0,rms=.2,fade=.03)
# Pauken mit Tonhoehe
def tonh(x,lo=60,hi=190):
    y=x[int(.12*SR):int(1.1*SR)].mean(1); n=1<<18; X=abs(np.fft.rfft(y*np.hanning(len(y)),n)); f=np.fft.rfftfreq(n,1/SR); m=(f>lo)&(f<hi); return f[m][X[m].argmax()]
for k in range(1,6):
    f=[89.7,122.1,142.6,168.8,191.3][k-1]; mi=69+12*np.log2(f/440); no=int(round(mi)); print('Pauke',k,'%.1f Hz'%f,no,'%.0f ct'%((mi-no)*100))
    for d,v in enumerate((2,3,4)):
        for r,p in enumerate(sorted(glob.glob(V+f'**/Timpani{k}_Hit_v{v}_rr*_Sum.wav',recursive=True))[:2]): x=ab(lies(os.path.basename(p)),3.2); x=sat(hall(x,1.8,.18),1.2+.15*d); add('Kt',x,no,d,r,cent=(mi-no)*100,an=min(480,an_(x)))
stand('Kino Drums')
# ---- Harfe
NN={'C':0,'D':2,'E':4,'F':5,'G':7,'A':9,'B':11}
for p in sorted(glob.glob(V+'**/KSHarp_*.wav',recursive=True)):
    m=re.search(r'_([A-G])(\d)_(\w+?)\d\.wav',p); no=NN[m[1]]+12*(int(m[2])+1); x=lies(os.path.basename(p)); w=440*2**((no-69)/12); y=x[int(.08*SR):int(.9*SR)].mean(1); n=1<<18; X=abs(np.fft.rfft(y*np.hanning(len(y)),n)); f=np.fft.rfftfreq(n,1/SR); q=(f>w*.94)&(f<w*1.06); c=1200*np.log2(f[q][X[q].argmax()]/w); c=c if abs(c)<60 else 0.; x=ab(x,6 if no<60 else 4.5 if no<84 else 2.8); add('HHa',x,no,int(m[3]=='f'),0,cent=c,an=min(300,an_(x))); print(no,round(c),end=' | ')
stand('\nHarfe')
# ---- Sound FX
no_=lambda n:g.standard_normal((n,2))
def ein(x,fc,q=1.2,art=1): return np.c_[svf(x[:,0],fc,q,art),svf(x[:,1],fc,q,art)]
def rfx(x,t,i,h=0.,d=1.5): x=sat(x,d); add('Fx',x,t*100+i,an=0,rms=.2,fade=.012 if t<6 else .05)
for i,s in enumerate(LEN):
    n=int(s*SR); u=np.arange(n)/n
    y=ein(no_(n),200*60**u,1.6)*(u**2.0)[:,None]+.35*ein(no_(n),500*30**u,4)*(u**3)[:,None]; rfx(hall(y,.9,.2)[:n],0,i)                                                    # 0 Wind
    f=55*2**(3.6*u**1.5); tr=.5+.5*np.sin(2*np.pi*np.cumsum(4*7**u)/SR); L=[]
    for c in(0,1): ph=2*np.pi*np.cumsum(f*(1+(.006 if c else -.006)))/SR; L.append(np.tanh(2.5*(np.sin(ph+1.8*np.sin(1.414*ph))+.7*np.sin(2.76*ph)))) 
    y=ein(np.stack(L,1),400*22**u,1.)*(u**1.8*(.35+.65*tr))[:,None]+.7*ein(no_(n),700*18**u,1.2)*(u**2.4)[:,None]; rfx(hall(y,.8,.2)[:n],1,i,d=1.8)                          # 1 Turbine
    for t,st in((2,16),(3,32)):                                                                                                                                       # 2, 3 Raster: ein oder zwei Takte Sechzehntel, zuletzt doppelt
        k=u*st; k2=np.where(u<.75,k%1,(2*k)%1); ga=np.exp(-k2*2.4)*np.minimum(1,k2*n/st/90); y=ein(np.tanh(3*ein(no_(n),350*24**u,2.2)),9000,.7,0)*(ga*(.15+.85*u**1.4))[:,None]; rfx(y,t,i,d=2.2)
    x=nr(lies('susCymb1_hit_fff1.wav')); x=dehn(x[:int(min(len(x),4.5*SR))],s)[::-1]; rfx(x*(u**1.3)[:,None],4,i,d=1.2)                                                         # 4 Becken rueckwaerts
    y=ein(no_(n),9000*.03**u,1.5)*((1-u)**1.6*np.minimum(1,u*60))[:,None]; f=520*.09**u; ph=2*np.pi*np.cumsum(f)/SR; y+=.35*(np.sin(ph+1.5*np.sin(1.41*ph))*(1-u)**1.8)[:,None]; rfx(hall(y,1,.25)[:n],5,i)    # 5 Abwaerts
def schlag(sek,f0,f1,fa,no,lp,dr,rs): t=np.arange(int(sek*SR))/SR; x=subk(sek,f0,f1,fa)*1.; x+=no*flt(no_(len(t)),lp,'low')*np.exp(-t*rs)[:,None]; return np.tanh(dr*x)
lege=lambda A,B,k=1.: (lambda n:np.pad(A,((0,n-len(A)),(0,0)))+k*np.pad(B,((0,n-len(B)),(0,0))))(max(len(A),len(B)))
d7=nr(lies('BDrumNew_hit_v7_rr1_Sum.wav')); go=nr(lies('gong_fff.wav')); am=nr(rate(lies('Anvil_Hit1_v3_rr1_Mid.wav'),-5)); br=nr(rate(lies('BrakeDrum2_Hammer3_v3_rr1_Mid.wav'),-7)); cy=nr(lies('susCymb1_hit_fff1.wav'))
IM=[lege(lege(schlag(2.6,230,36,24,.6,3500,2.5,7),rate(d7,-3),.8),ab(cy,3),.25),            # 0 gross
    lege(schlag(.7,260,45,34,.8,5000,3.5,16),ab(rate(d7,2),.4),.8),                         # 1 trocken
    lege(lege(schlag(1.8,200,40,28,.4,2500,2.5,9),ab(am,2.2),.55),ab(br,1.6),.6),            # 2 Metall
    lege(schlag(3.2,120,32,9,.5,900,2.2,4),ab(rate(go,-4),5),.6),                            # 3 dunkel
    lege(schlag(2.4,300,34,30,1.3,7000,4.,3.2),rate(d7,-5),.6),                              # 4 Explosion
    lege(ab(go,6),lege(schlag(2,180,38,20,.5,3000,2.4,8),rate(d7,-1),.9),1.)]                # 5 Kino
for i,x in enumerate(IM): x=nr(x); x=ab(hall(x,[2.8,.5,2.2,3.6,2.4,3][i],[.3,.12,.3,.35,.28,.25][i],4500),[5.5,1.2,3.6,6,4.5,6.5][i]); rfx(x,6,i,d=1.7)
def dropv(sek,hz,fa,dr,ab_): t=np.arange(int(sek*SR))/SR; f=41.203*(1+hz*np.exp(-t*fa)); y=np.tanh(dr*np.sin(2*np.pi*np.cumsum(f)/SR))/np.tanh(dr)*np.exp(-t*ab_)*np.minimum(1,t/.004); return np.c_[y,y]
for i,(s,hz,fa,dr,a) in enumerate(((3.4,2.2,2.4,1.5,1.0),(1.5,3.0,6.,2.,2.2),(3.,1.6,3.2,6.,1.2),(5.,3.4,1.3,1.8,.7))): add('Fs',ab(dropv(s,hz,fa,dr,a),s),28,i,0,an=0,rms=.35)      # Subdrops enden auf dem Grundton
def braam(sek,v):
    t=np.arange(int(sek*SR))/SR; L=[]
    for c in(0,1):
        y=0
        for h,a in((1,1),(2,.8),(3,.35),(4,.3)):
            for de in(-.004,.0035,.0008): ph=2*np.pi*41.203*h*(1+de*(1 if c else -1.2))*t+c+h; y=y+a*(2*((ph/2/np.pi)%1)-1)
        L.append(y)
    y=np.stack(L,1); e=np.minimum(1,t/(.02 if v==0 else .006))*np.exp(-t*(1.1 if v==0 else 2.6)); fc=140+2600*np.exp(-t*(1.6 if v==0 else 4))*np.minimum(1,t/.09)+(300 if v else 0); y=np.tanh(1.1*ein(y,fc,1.1,0)*e[:,None])+.05*no_(len(t))*np.exp(-t*9)[:,None]; return nr(y)
for i,s in((0,4.2),(1,1.6)): x=nr(ab(hall(np.tanh(2.2*braam(s,i)),2.4 if i==0 else 1.,.28,4000),s+.8)); add('Fb',x,28,i,0,an=0,rms=.3)
HI=[(lambda: h('BrakeDrum1_Hammer_v3*.wav',.35,okt=1,hp=180,dr=6)),(lambda: h('Clap_rr1.wav',.3,okt=1,hp=250,dr=6,cr=3)),(lambda: nz(.28,250,6000,7,.001,4)),(lambda: h('Anvil_Hit1_v3*.wav',.4,okt=1,hp=300,dr=6))]
for i,f in enumerate(HI): x=f(); x=np.c_[x,np.roll(x,9)]; s=subk(.45,170,52,30)*.7; x=nr(x); m=min(len(x),len(s)); x[:m]+=s[:m]; rfx(ab(hall(x,.8,.25),1.1),8,i,d=2)
# Glitches: ein Viertel lang, vier Laengen
GL=[.32,.43,.58,.8]
def glitch(v,sek):
    r=np.random.default_rng(900+v); n=int(sek*SR); y=np.zeros((n,2)); M=[[4,4,8,8],[8,8,8,8],[2,4,16],[3,6,12],[16,16],[4,8,16,32],[1,8],[6,6,6,12]][v]; p=0; teil=n/len(M)
    for k,m in enumerate(M):
        a=int(k*teil); l=int(teil); st=max(1,int(round(m/len(M)*2))) if m>4 else 1; b=l//st; roh=[nz(2*int(max(.02,b/SR)*SR/2+1)/SR+4e-6,300+500*(k%3),7000,6),h(sh[k%2],2*int(max(.03,b/SR)*SR/2+1)/SR+4e-6,hp=900,dr=6,cr=4),h(TOM[k%3],2*int(max(.03,b/SR)*SR/2+1)/SR+4e-6,okt=1,hp=200,lp=3000,dr=7,cr=[3,7][k%2])][(v+k)%3]; roh=roh[:b]
        for q in range(st): z=roh*(1-.25*q/st)*np.minimum(1,(len(roh)-np.arange(len(roh)))/90); i0=a+q*b; e=min(n,i0+len(z)); pa=.7*(-1)**q; y[i0:e,0]+=z[:e-i0]*np.sqrt((1-pa)/2); y[i0:e,1]+=z[:e-i0]*np.sqrt((1+pa)/2)
    return y
for v in range(8):
    for i,s in enumerate(GL): rfx(glitch(v,s),10,v*10+i,d=2)
stand('Sound FX'); OUT.close(); h_='\n'.join(H).encode(); o=(16+len(h_)+4095)//4096*4096
with open(Z,'wb') as q: q.write(b'BAPACK02'+struct.pack('<II',len(h_),o)+h_+b'\0'*(o-16-len(h_))); q.write(open('/home/claude/p6/d.bin','rb').read())
os.remove('/home/claude/p6/d.bin'); print(os.path.getsize(Z)/1e6,'MB')
