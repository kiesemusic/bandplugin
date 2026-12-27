# Misst jeden Synth-Klang (LUFS der Einzelspur) und schreibt Source/core/KlangKorr.h. Aufruf: klangkal.py render paket [schreiben]
import sys,re,subprocess,os,numpy as np,soundfile as sf
from concurrent.futures import ThreadPoolExecutor
from scipy.signal import lfilter
def lufs(x,sr=48000):
    a=[[1.53512485958697,-2.69169618940638,1.19839281085285],[1,-1.69065929318241,.73248077421585]]; b=[[1,-2,1],[1,-1.99004745483398,.99007225036621]]
    y=lfilter(b[0],b[1],lfilter(a[0],a[1],x,axis=0),axis=0); n=int(.4*sr); h=n//4; c=np.cumsum(np.vstack([np.zeros((1,y.shape[1])),y**2]),0); m=((c[n::h]-c[:-n:h][:len(c[n::h])])/n).sum(1); L=-.691+10*np.log10(m+1e-12); k=m[L>-70]
    if not len(k): return -99.
    r=-.691+10*np.log10(k.mean())-10; k=m[(L>-70)&(L>r)]; return -.691+10*np.log10(k.mean())
R,P=sys.argv[1:3]; IN=['pad','lead','pluck','arp','synbass','organ','pulse']; ZIEL={'pad':-19.5,'lead':-16.5,'pluck':-18.5,'arp':-19,'synbass':-16.5,'organ':-18.5,'pulse':-17.5}; os.makedirs('/tmp/kal',exist_ok=True)
def mess(i,k,extra=(),ch="Am F C G"):
    f=f'/tmp/kal/{i}_{k}'; subprocess.run([R,P,f+'.wav',ch,'120',f'{i}=0',f'{i}.klang={k}',f'{i}.hall=0',f'stems={f}','wdh=2',*extra],stdout=subprocess.DEVNULL); x,_=sf.read(f+f'_{i}.wav'); s=(lufs(x),20*np.log10(abs(x).max()+1e-9)); os.remove(f+'.wav'); os.remove(f+f'_{i}.wav'); return s
H='/home/claude/bandplugin/Source/core/KlangKorr.h'
if __name__=='__main__':
    T=eval('['+re.sub(r'(\d)\.?f',r'\1',open(H).read().split('= {')[1].split('};')[0]).replace('{','[').replace('}',']')+']'); T=T if len(T)==7 else T[0]; N=[19,20,15,12,15,7,14]
    J=[(a,i,k) for a,i in enumerate(IN) for k in range(N[a])]
    with ThreadPoolExecutor(2) as ex: E=list(ex.map(lambda j:mess(j[1],j[2]),J))
    for (a,i,k),(l,p) in zip(J,E): print(f'{i:8}{k:3} {l:7.1f} LUFS Spitze {p:6.1f}  Korrektur {ZIEL[i]-l:+.1f} dB'); T[a][k]=float(np.clip(T[a][k]*10**((ZIEL[i]-l)/20),.05,12))
    if len(sys.argv)>3: open(H,'w').write('#pragma once\n// gemessen mit tools/klangkal.py: alle Klaenge gleich laut\nstatic const float kKlangKorr[7][20] = {\n'+',\n'.join('{ '+', '.join(f'{x:.3f}f' for x in r)+' }' for r in T)+' };\n')
