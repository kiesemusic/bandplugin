# Solostimme: ein Vokal, gleichmaessige Lautstaerke. Klangfarbe aus echten Toenen, zwischen den Tonhoehen weich ueberblendet
import numpy as np,soundfile as sf,pyworld as pw,glob,re,subprocess,os
from scipy.signal import fftconvolve,butter,sosfilt
from scipy.ndimage import gaussian_filter1d
R=44100;FP=.005;V='./' # Ordner mit den Aufnahmen
def hz(m): return 440*2**((m-69)/12)
def lies(p):
    x,r=sf.read(p); assert r==R; return (x.mean(1) if x.ndim>1 else x).astype(float)
def bank(muster,lo=75,hi=950,mind=.24,tol=.55):
    """alle sauber gehaltenen Stellen: (Tonhoehe, sp, ap) je Ton"""
    B=[]
    for p in sorted(sum([glob.glob(V+m) for m in muster],[])):
        x=lies(p); f,t=pw.harvest(x,R,f0_floor=lo,f0_ceil=hi,frame_period=5); f=pw.stonemask(x,f,t,R); sp=pw.cheaptrick(x,f,t,R); ap=pw.d4c(x,f,t,R)
        m=np.where(f>0,69+12*np.log2(np.maximum(f,1)/440),np.nan); a=None
        for i in range(len(m)+1):
            ok=i<len(m) and not np.isnan(m[i])
            if a is not None and (not ok or abs(m[i]-np.nanmedian(m[max(a,i-30):i]))>tol):
                if (i-a)*FP>=mind:
                    s=slice(a+8,i-8); e=sp[s].sum(1); g=e>np.median(e)*.35
                    if g.sum()>20: q=sp[s][g]; B.append((float(np.median(m[s])),q/q.sum(1,keepdims=True),ap[s][g],os.path.basename(p)))
                a=i if ok else None
            elif a is None and ok: a=i
    return sorted(B,key=lambda b:b[0])
def wander(n,L,rng):
    """zufaelliger, stetiger Gang durch die Bilder, damit sich nichts hoerbar wiederholt"""
    p=rng.uniform(0,L-1); d=1.; o=np.zeros(n)
    for i in range(n):
        o[i]=p; p+=d
        if p>=L-1 or p<=0 or rng.random()<.006: d=-d; p=min(max(p,0),L-1)
    return o.astype(int)
def sing(B,N,rng,form=1.,vib=.1,rate=5.1,hauch=0.,glide=.09,att=.14,rel=.35,nah=2,breite=1.6,hell=0.):
    """N: (Start, Dauer, Ton). Verbundene Toene gleiten ineinander, ohne neu anzusetzen"""
    ende=max(a+d for a,d,_ in N)+rel+.3; n=int(ende/FP); F=np.zeros(n); E=np.zeros(n); NT=np.zeros(n)
    N=sorted(N); m=np.full(n,np.nan)
    for a,d,t in N: i=int(a/FP); m[i:int((a+d)/FP)+1]=t
    for a,d,t in N:
        i0=int(a/FP); i1=min(n,int((a+d+rel)/FP)); t_=np.arange(i1-i0)*FP; vor=any(abs(b+e-a)<.03 for b,e,_ in N); nach=any(abs(b-(a+d))<.03 for b,_,_ in N)
        an=np.ones_like(t_) if vor else np.sin(np.clip(t_/att,0,1)*np.pi/2)**2; ab=np.ones_like(t_) if nach else np.cos(np.clip((t_-d)/rel,0,1)*np.pi/2)**2
        if nach: an=an[:int(d/FP)+2];ab=ab[:len(an)];i1=i0+len(an)
        E[i0:i1]=np.maximum(E[i0:i1],(an*ab)[:i1-i0])
    g=np.where(~np.isnan(m))[0]; m=np.interp(np.arange(n),g,m[g]) if len(g) else m
    idx=np.maximum.accumulate(np.where(np.r_[True,np.diff(m)!=0],np.arange(n),0)); seit=(np.arange(n)-idx)*FP
    M=gaussian_filter1d(m,glide/FP/2.2); z=gaussian_filter1d(rng.standard_normal(n),9); z2=gaussian_filter1d(rng.standard_normal(n),60); M=M+z/z.std()*.035+z2/z2.std()*.05
    M+=vib*np.clip((seit-.5)/.9,0,1)*np.sin(np.cumsum(2*np.pi*(rate+z2/z2.std()*.15)*FP))
    T=np.array([b[0] for b in B]); SP=np.zeros((n,1025)); AP=np.zeros((n,1025)); W=np.zeros(n); m2=np.clip(gaussian_filter1d(m,14),B[0][0]-.5,B[-1][0]+.5) # ausserhalb der Aufnahmen bleibt die Farbe des letzten echten Tons
    for b in B:
        w=np.exp(-.5*((m2-b[0])/breite)**2)+1e-7*np.exp(-np.abs(m2-b[0])/4); 
        if w.max()<1e-4: continue
        k=wander(n,len(b[1]),rng); SP+=np.log(b[1][k]+1e-14)*w[:,None]; AP+=b[2][k]*w[:,None]; W+=w
    SP=np.exp(gaussian_filter1d(SP/W[:,None],3,axis=0)); AP=AP/W[:,None]
    if form!=1:
        q=np.minimum(np.arange(1025)/form,1024); i=q.astype(int); j=np.minimum(i+1,1024); u=q-i; SP=np.exp(np.log(SP[:,i])*(1-u)+np.log(SP[:,j])*u); AP=AP[:,i]*(1-u)+AP[:,j]*u
    fr=np.linspace(0,R/2,1025); 
    if hell: SP=SP*10**(hell*np.clip((fr-2500)/6000,0,1)/10)
    AP=np.clip(AP+hauch*np.clip(fr/4000,.1,1),0,1); SP/=SP.sum(1,keepdims=True); y=pw.synthesize(hz(M),np.ascontiguousarray(SP),np.ascontiguousarray(AP),R,5.)
    # Lautstaerke glattziehen: 120-ms-RMS, danach nur die gewollte Huellkurve
    r=np.sqrt(np.maximum(gaussian_filter1d(y**2,.06*R),1e-14)); y=y/r; z3=gaussian_filter1d(rng.standard_normal(n),45); e=E*(1+.05*z3/z3.std()); return y*np.interp(np.arange(len(y)),np.arange(n)*FP*R,e)*.12
