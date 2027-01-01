# Staccato fuer die Solostimmen (Solo Frau klar, Kinderchor) -> Teil S von Paket 7. Aufruf: staccato.py Ordner-mit-fast-WAVs Ziel. Danach TEIL=Z paket7.py ... Ziel
# Quelle: VocalSet (CC BY 4.0), die Uebungen "fast" von f5 und f9 auf u und o: echte kurz gesungene Toene, mit eigenem Einsatz
import sys,os,glob,re,pickle
import numpy as np,soundfile as sf,pyworld as pw
from fractions import Fraction
from scipy.signal import resample_poly
from scipy.ndimage import gaussian_filter1d
R=44100; V=sys.argv[1].rstrip('/')+'/'; ZIEL=sys.argv[2]; W={}
def wav(n):
    if n not in W: x,r=sf.read(V+n+'.wav'); assert r==R; W[n]=(x.mean(1) if x.ndim>1 else x).astype(float)
    return W[n]
def suche(n):
    """kurze Einzeltoene: an Pausen und tiefen Pegeltaelern trennen"""
    x=wav(n); f,t=pw.dio(x,R,f0_floor=70,f0_ceil=1300,frame_period=5); f=pw.stonemask(x,f,t,R); m=np.where(f>0,69+12*np.log2(np.maximum(f,1)/440),np.nan)
    h=int(R*.005); e=np.sqrt(np.convolve(x**2,np.ones(3*h)/(3*h),'same')[::h][:len(m)]+1e-12); db=20*np.log10(e/e.max()); d=np.diff(np.r_[0,(db>-26).astype(int),0]); s2=gaussian_filter1d(db,2); G=[]; o=[]
    for a,b in zip(np.where(d==1)[0],np.where(d==-1)[0]):
        g=a
        for i in range(a+8,b-8):
            if s2[i]==s2[i-6:i+7].min() and min(s2[max(a,i-22):i].max(),s2[i:min(b,i+22)].max())-s2[i]>9: G.append((g,i)); g=i
        G.append((g,b))
    for a,b in G:
        q=m[a:b]; q=q[~np.isnan(q)]
        if b-a<12 or b-a>90 or len(q)<8: continue
        tief=db[a:b].max()-max(db[max(0,a-3):a+2].min(),db[b-2:b+3].min())
        if np.percentile(q,80)-np.percentile(q,20)<1 and tief>10 and .07<(b-a)*.005<.45 and db[a:b].max()>-16: o.append(dict(n=n,a=a*.005,d=(b-a)*.005,m=float(np.median(q))))
    return o
def laut(y): return y/np.sqrt(np.mean(np.sort(y**2)[-int(.06*R):])+1e-12)
def schnitt(t,lmax=.34):
    x=wav(t['n']); a=max(0,int((t['a']-.02)*R)); y=x[a:int((t['a']+min(t['d'],lmax)+.045)*R)].copy(); i=int(.012*R); y[:i]*=np.linspace(0,1,i)**2; q=int(.07*R); y[-q:]*=np.cos(np.linspace(0,1,q)*np.pi/2)**2; return laut(y)
def zieh(y,cent): f=Fraction(2**(-cent/1200)).limit_denominator(400); return resample_poly(y,f.numerator,f.denominator)
def kind(t,note,form,rng):
    x=schnitt(t); f,tt=pw.harvest(x,R,f0_floor=150,f0_ceil=1300,frame_period=5); f=pw.stonemask(x,f,tt,R); sp=pw.cheaptrick(x,f,tt,R); ap=pw.d4c(x,f,tt,R); q=np.minimum(np.arange(1025)/form,1024); i=q.astype(int); j=np.minimum(i+1,1024); u=q-i
    sp=np.ascontiguousarray(np.exp(np.log(sp[:,i]+1e-16)*(1-u)+np.log(sp[:,j]+1e-16)*u)); ap=np.ascontiguousarray(np.clip(ap[:,i]*(1-u)+ap[:,j]*u+.06,0,1)); return laut(pw.synthesize(f*2**((note-t['m'])/12+rng.normal(0,.1)/12),sp,ap,R,5.))
H=[]; OUT=bytearray()
def einsatz(m):
    e=np.sqrt(np.convolve(m**2,np.ones(132)/132,'same')); return int(np.argmax(e>.25*e.max()))
def add(nm,x,note,rr):
    x=resample_poly(x,160,147,axis=0); x=x[:,None] if x.ndim==1 else x; pk=abs(x).max(); d=np.round(x/pk*32000).astype('<i2'); m=x.mean(1); rms=float(np.sqrt(np.sort(m**2)[-int(.06*48000):].mean())); pos=len(OUT); OUT.extend(d.tobytes()); H.append(f'{nm};0;{note};0;{rr};0.00;{x.shape[1]};{len(x)};{pos};{einsatz(m)};0;0;{pk/32000:.6g};{rms:.6g};0;0;')
def alle(s,vok,art='forte|piano'): return sum([suche(os.path.basename(p)[:-4]) for p in sorted(glob.glob(V+'*.wav')) if re.match(rf'{s}_\w+_[cf]_fast_({art})_[{vok}]\.wav$',os.path.basename(p))],[])
rng=np.random.default_rng(74); F=alle('f5','u'); K=alle('f[59]','u')+alle('f[59]','o','piano'); print(len(F),'Toene Frau,',len(K),'fuer den Kinderchor'); weit=[]
for n in range(58,80):
    L=sorted(F,key=lambda t:abs(t['m']-n))[:4]; L=[t for i,t in enumerate(L) if i==0 or abs(t['m']-n)<2.6] # lieber weniger Wechsel als weit verschobene Toene
    for rr,t in enumerate(L): add('SWk',zieh(schnitt(t),(n-t['m'])*100)*.1,n,rr); weit.append(abs(n-t['m']))
print('Frau: verschoben im Mittel',round(np.mean(weit),1),'hoechstens',round(max(weit),1))
FO=[1.12,1.19,1.17,1.14,1.2,1.16,1.22,1.24,1.13]
for n in range(57,83,2):
    for rr in range(4):
        Y=np.zeros((int(.5*R),2))
        for i,fo in enumerate(FO): g=np.array([abs(t['m']-n)+rng.uniform(0,3) for t in K]); y=kind(K[int(g.argmin())],n,fo,rng)*rng.uniform(.8,1.1); a=int(abs(rng.normal(0,.012))*R); y=y[:len(Y)-a]; p=.15+.7*i/8; Y[a:a+len(y),0]+=y*np.sqrt(1-p); Y[a:a+len(y),1]+=y*np.sqrt(p)
        e=abs(Y).max(1); l=np.where(e>1e-3*e.max())[0][-1]+1; add('SKk',Y[:l]*.03,n,rr)
pickle.dump((H,bytes(OUT)),open(ZIEL+'.S','wb')); print(len(H),'Toene',round(len(OUT)/1e6,1),'MB')
