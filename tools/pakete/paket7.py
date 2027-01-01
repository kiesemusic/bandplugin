# Solostimmen -> BandArchitect_7.bapack. Quelle: VocalSet (CC BY 4.0), siehe CREDITS.md. Aufruf: paket7.py Ordner-mit-WAVs Ziel
# Jeder Ton wird aus den echten Aufnahmen auf volle Laenge gebracht: ein Vokal, gleichbleibende Lautstaerke, ohne Vibrato, mit unhoerbarer Schleife
import sys,os,struct; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import numpy as np, stimme as T
from stimme import *
T.V=sys.argv[1].rstrip('/')+'/'; ZIEL=sys.argv[2]; SR=48000; H=[]; OUT=bytearray(); DAU=7.2; A_=2.2; X_=.35
def auf48(x):
    from scipy.signal import resample_poly
    return resample_poly(x,160,147,axis=0)
def schleife(x):
    """Ende weich in den Anfang der Schleife ueberblenden, an der Stelle mit der groessten Aehnlichkeit"""
    a=int(A_*SR); X=int(X_*SR); m=x.mean(1); ref=m[a-X:a]; best=(-2,0); ende=int((DAU-.45)*SR)
    for z in range(ende-int(1.6*SR),ende,4):
        s=m[z-X:z]; c=float(np.dot(ref,s)/np.sqrt(np.dot(ref,ref)*np.dot(s,s)+1e-12)); best=max(best,(c,z))
    c,z=best; u=np.linspace(0,1,X)[:,None]; w1=np.cos(u*np.pi/2); w0=np.sin(u*np.pi/2); n=np.sqrt(w1**2+w0**2+2*max(0.,c)*w1*w0); y=x[:z+int(.05*SR)].copy(); y[z-X:z]=(x[z-X:z]*w1+x[a-X:a]*w0)/n; y[z:]=x[a:a+len(y)-z]; return y,a,z,c
def add(nm,x,note,rr,an):
    x=auf48(x); x=x[:,None] if x.ndim==1 else x; y,a,z,c=schleife(x); pk=abs(y).max()+1e-9; q=y[int(.6*SR):int(2*SR)]; rms=float(np.sqrt((q**2).mean())); d=np.round(y/pk*32000).astype('<i2'); pos=len(OUT); OUT.extend(d.tobytes()); H.append(f'{nm};0;{note};0;{rr};0.00;{y.shape[1]};{len(y)};{pos};{an};{a};{z};{pk/32000:.6g};{rms:.6g};0;0;'); return c
def ton(B,m,rng,**k): return sing(B,[(0,DAU+.3,m)],rng,vib=0,rel=.1,**k)[:int((DAU+.2)*T.R)]
def gut(nm,B,m,q,r):
    """bis zu sechs Anlaeufe, der mit der unauffaelligsten Schleife bleibt"""
    best=None
    for _ in range(6):
        x=ton(B,m,r,att=.11); y=auf48(x); c=schleife(y[:,None])[3]
        if best is None or c>best[0]: best=(c,x)
        if c>.93: break
    return add(nm,best[1],m,q,int(.055*SR))
import pickle; TEIL=os.environ.get('TEIL','FMK')   # TEIL=F, M oder K rechnet nur einen Teil und legt ihn neben das Ziel, TEIL=Z setzt zusammen
if 'F' in TEIL: # ---- Frau, hauchig auf u
    B=bank(['f2_scales_breathy_u.wav','f2_arpeggios_breathy_u.wav']); r=np.random.default_rng(71); C=[gut('SWu',B,m,q,r) for m in range(56,80) for q in range(2)]; print('Frau Schleifen',round(min(C),2),round(np.mean(C),2))
if 'M' in TEIL: # ---- Mann, hauchig auf u
    B=bank(['m3_scales_breathy_u.wav','m3_arpeggios_breathy_u.wav']); r=np.random.default_rng(72); C=[gut('SMu',B,m,q,r) for m in range(43,64) for q in range(2)]; print('Mann Schleifen',round(min(C),2),round(np.mean(C),2))
# ---- Kinderchor: neun Stimmen, jede mit eigener Klangfarbe, Stimmung und eigenem Einsatz
if 'K' in TEIL:
    r=np.random.default_rng(73)
    def st(s): return bank([f'{s}_scales_straight_u.wav',f'{s}_arpeggios_straight_u.wav',f'{s}_long_straight_u.wav'])
    L=(('f4',1.12),('f9',1.19),('f6',1.17),('f7',1.14),('f2',1.2),('f1',1.16),('f3',1.22),('f4',1.24),('f9',1.13)); BK={s:st(s) for s,_ in L}; C=[]
    for m in range(57,83,2):
        for q in range(2):
            y=None
            for i,(s,fo) in enumerate(L):
                e=r.uniform(0,.045); x=sing(BK[s],[(e,DAU+.4,m+r.normal(0,.07))],r,form=fo,vib=0,hauch=r.uniform(.04,.13),att=r.uniform(.07,.14),rel=.1,hell=-2)[:int((DAU+.2)*T.R)]*r.uniform(.8,1.1); p=.15+.7*i/8; x=np.stack([x*np.sqrt(1-p),x*np.sqrt(p)],1); y=x if y is None else y+x
            C.append(add('SKu',y,m,q,int(.06*SR)))
    print('Kinderchor Schleifen',round(min(C),2),round(np.mean(C),2))
if TEIL in('F','M','K'): pickle.dump((H,bytes(OUT)),open(ZIEL+'.'+TEIL,'wb')); sys.exit()
if TEIL=='Z':
    for t in 'FMKS':
        h,o=pickle.load(open(ZIEL+'.'+t,'rb')); n=len(OUT); OUT.extend(o)
        for l in h: w=l.split(';'); w[8]=str(int(w[8])+n); H.append(';'.join(w))
def ruhig(x,a,z,st=.85):
    """neun Stimmen auf demselben Ton schweben gegeneinander. Die tiefen Loecher dieser Schwebung auffuellen, gemeinsam fuer links und rechts, damit der Ton gleichmaessig steht"""
    from scipy.ndimage import gaussian_filter1d
    n=len(x); y=np.concatenate([x[:z],x[a:z],x[a:z]]); p=(y**2).sum(1); q=p[::48][:len(p)//48]; w=np.maximum(gaussian_filter1d(q,20),1e-3*q.max()); soll=np.median(w[600:]); g=np.clip((soll/w)**(.5*st),.5,4.); ein=np.clip(np.arange(len(g))/500,0,1); g=1+(g-1)*ein   # Einsatz bleibt, wie er ist
    g=np.interp(np.arange(len(y)),np.arange(len(g))*48,g); l=z-a; d=int(.25*SR); u=np.linspace(0,1,d); G=g[:n].copy(); G[z-d:z]=G[z-d:z]*(1-u)+g[a-d:a]*u; G[z:]=g[a:a+n-z]; return x*G[:,None]
AL=bytes(OUT); OUT=bytearray()
for i,l in enumerate(H):
    w=l.split(';'); ch,N,pos=int(w[6]),int(w[7]),int(w[8]); d=np.frombuffer(AL[pos:pos+2*N*ch],'<i2').reshape(-1,ch).astype(float)*float(w[12])
    if w[0]=='SKu': d=ruhig(d,int(w[10]),int(w[11])); pk=abs(d).max()+1e-9; m=d[int(.6*SR):int(2*SR)]; w[12]=f'{pk/32000:.6g}'; w[13]=f'{np.sqrt((m**2).mean()):.6g}'; roh=np.round(d/pk*32000).astype('<i2').tobytes()
    else: roh=AL[pos:pos+2*N*ch]
    w[8]=str(len(OUT)); OUT.extend(roh); H[i]=';'.join(w)
k='\n'.join(H).encode()+b'\n'; of=(16+len(k)+4095)//4096*4096; open(ZIEL,'wb').write(b'BAPACK02'+struct.pack('<II',len(k),of)+k+b'\0'*(of-16-len(k))+bytes(OUT)); print(len(H),'Toene,',round(os.path.getsize(ZIEL)/1e6,1),'MB')
