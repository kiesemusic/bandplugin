from beats import *
import beats
from scipy.signal import welch,medfilt
from scipy.ndimage import median_filter
g0=np.random.default_rng(77)
def entton(x,okt=.6):
    """Farbe und Huellkurve bleiben, Tonhoehe verschwindet: Rauschen mit geglaettetem Spektrum des Originals"""
    n=len(x); m=max(4096,n); X=np.abs(np.fft.rfft(x,m)); fr=np.arange(len(X))+1.; c=np.r_[0,np.cumsum(X**2)]; a=np.clip((fr*2**-okt).astype(int),0,len(X)-1); b=np.clip((fr*2**okt).astype(int)+1,1,len(X)); S=np.sqrt((c[b]-c[a])/(b-a))
    r=np.fft.irfft(np.fft.rfft(g0.standard_normal(m))*S)[:n]; w=int(.0015*SR); e=np.sqrt(np.convolve(x**2,np.ones(w)/w,'same')); er=np.sqrt(np.convolve(r**2,np.ones(4*w)/(4*w),'same'))+1e-9; y=r/er*e; return y/(np.abs(y).max()+1e-9)
def h(m,sek=.1,okt=.6,dr=3,cr=0,**k): x=entton(hit(m,sek,dr=1,**k),okt); x=np.tanh(dr*x)/np.tanh(dr); return np.round(np.repeat(x[::cr],cr)[:len(x)]*14)/14 if cr else x
def nz(sek,lo,hi,dr=2,a=.001,form=5): n=int(sek*SR); t=np.arange(n)/SR; x=svf(svf(g0.standard_normal(n),lo,.7,2),hi,.7,0); x/=np.abs(x).max(); return np.tanh(dr*x)*np.exp(-t*form/sek)*np.minimum(1,t/a)
def bew(b,Y,F,q=1.3,trocken=.4): return b.ein(Y,lambda x:svf(x,F,q,1)*1.8+trocken*x)
TOM=['TomL_HitS_v3_rr1*.wav','TomL_HitS_v3_rr2*.wav','HDrumS_HitMuted_v3*.wav']
def kette():
    b=B(140); Y=b.spur(); b.muster(Y,'9354 7354 9354 7365',lambda k,v:h(['Tamb1_Hit_v2*.wav','Tamb1_Hit_v1*.wav'][k%2],.1 if k%4==0 else .07,hp=1000,dr=4),wech(.35)); b.dazu(b.zer(bew(b,Y,b.lfo(2,1100,4200)),2.5),1)
    Y=b.spur(); b.muster(Y,'8..7 ..8. ..7. 8...',lambda k,v:h('BrakeDrum1_Hammer_v3*.wav',.09,okt=.9,hp=250,lp=3500,dr=6),lambda k:[-.3,.3][k//3%2]); b.dazu(b.raum(b.zer(Y,3),.25,.25),.95)
    Y=b.spur(); b.muster(Y,'.... 7... .... 7..5',lambda k,v:nz(.09,700,5000,4)); b.dazu(b.raum(Y,.3,.3),.5)
    Y=b.spur(); b.muster(Y,'.... '*12+'.... .... .... 5678',lambda k,v:h('Cabasa1_Hit_rr1*.wav',.07,hp=1500,dr=5),wech(.6)); b.dazu(Y,.3); return b.summe(190,1.7,7000)
def luft():
    b=B(140); Y=b.spur(); b.muster(Y,'7343 8343 7343 8345',lambda k,v:nz(.05 if k%4 else .08,1800,9000,2),wech(.3)); b.dazu(bew(b,Y,b.lfo(4,2000,5500),1.0,.5),.8)
    Y=b.spur(); b.muster(Y,'..9. ..9. ..9. ..97',lambda k,v:nz(.13,400,4200,5,.003,4)); b.dazu(b.raum(b.zer(Y,3),.2,.25),.95)
    Y=b.spur(); b.muster(Y,'8..8 .... 8..8 ..8.',lambda k,v:h(TOM[2],.09,okt=.9,hp=170,lp=1400,dr=6)); b.dazu(b.zer(Y,3),.8)
    Y=b.spur(); n=int(3*b.s); t=np.arange(n)/n; x=svf(g0.standard_normal(n),np.linspace(900,5000,n),1,1)*t**2.5*np.minimum(1,(1-t)*30); [b.leg(Y,x/np.abs(x).max(),p-3,1,q) for p,q in((32,-.3),(64,.3))]; b.dazu(Y,.3); return b.summe(180,1.6,7000)
def schicht():
    b=B(140); Y=b.spur(); b.muster(Y,'..9. ...7 ..9. ....',lambda k,v:h(TOM[k%2],.2,okt=1,hp=160,lp=2600,dr=7),lambda k:.25 if k%8==2 else -.25); b.dazu(b.raum(b.zer(Y,3),.45,.35,250),1)
    Y=b.spur(); b.muster(Y,'7353 6353 7353 6354',lambda k,v:h('Cabasa1_Hit_rr%d*.wav'%(1+k%2),.08,hp=900,dr=5,cr=2),wech(.4)); b.dazu(bew(b,b.zer(Y,2.5),b.lfo(4,900,3200)),.85)
    Y=b.spur(); b.muster(Y,'.... .... .... ..8.',lambda k,v:h('Anvil_Hit1_v3*.wav',.25,okt=1,hp=500,dr=5)); b.dazu(b.raum(Y,.8,.6),.35); return b.summe(150,1.8,6500)
def band_():
    b=B(140); Y=b.spur(); b.muster(Y,'9.67 8.67 9.67 8.67',lambda k,v:h(sh[k%2],.075 if k%4 else .1,hp=700,dr=4),wech(.3)); b.dazu(b.zer(bew(b,Y,b.lfo(2,800,3400)),2.5),1)
    Y=b.spur(); b.muster(Y,'8.66 8.66 8.66 8.66',lambda k,v:h(TOM[2],.07,okt=.9,hp=190,lp=1100,dr=6)); b.dazu(b.zer(Y,3),.85)
    Y=b.spur(); b.muster(Y,'.... 8... .... 8...',lambda k,v:h('Clap_rr%d.wav'%(1+k%5),.09,hp=600,dr=5)); b.dazu(b.raum(Y,.25,.3),.5)
    Y=b.spur(); b.muster(Y,'.... '*7+'.678 '+'.... '*7+'5678',lambda k,v:nz(.05,900,6000,5),wech(.5)); b.dazu(Y,.35); return b.summe(180,1.7,6500)
def kurz():
    b=B(140); Y=b.spur(); b.muster(Y,'8.6. 8.67 8.6. 8.67',lambda k,v:h(nz(.07,300,3000,6),.07,dr=4,cr=5)); F=b.stufen([1400,1400,2600,2600,900,900,2000,3200]); b.dazu(b.ein(b.zer(Y,3),lambda x:svf(x,F,1.2,1)+.3*x),1)
    Y=b.spur(); b.muster(Y,'6354 6354 6354 6354',lambda k,v:nz(.035,3500,10000,2),wech(.45)); b.dazu(Y,.55)
    Y=b.spur(); k_=(np.arange(b.N)/b.s); p=(np.array([0,0,0,0,0,0,1,1,0,0,0,0,0,0,1,1])[k_.astype(int)%16]); z=(g0.random(b.N)<.012)*g0.choice([-1,1],b.N)*g0.random(b.N); Y+=svf(z*p,2500,.9,1)[:,None]; b.dazu(b.raum(b.zer(Y,4),.2,.3),.45)
    Y=b.spur(); b.muster(Y,'8... ..8. .... 8...',lambda k,v:h(TOM[0],.1,okt=1,hp=180,lp=1500,dr=8,cr=6)); b.dazu(b.zer(Y,3),.7); return b.summe(180,1.7,7000)
def licht():
    b=B(128); Y=b.spur(); b.muster(Y,'4376 4386 4376 4387',lambda k,v:h(sh[k%2],.085,hp=1300,dr=3),wech(.35)); b.dazu(b.pump(bew(b,b.zer(Y,2),b.lfo(4,1500,4800)),.5),1)
    Y=b.spur(); b.muster(Y,'..9. ..9. ..9. ..9.',lambda k,v:nz(.15,2500,11000,2,.002,4)); b.dazu(b.raum(Y,.25,.3),.6)
    Y=b.spur(); b.muster(Y,'...7 ..7. .7.. ..7.',lambda k,v:h('Clap_rr%d.wav'%(1+k%5),.06,okt=.9,hp=350,lp=2600,dr=5),wech(.4)); b.dazu(b.pump(b.raum(b.zer(Y,3),.3,.35),.4),.75)
    Y=b.spur(); n=b.N; x=svf(np.tile(g0.standard_normal(n),2),b.lfo(4,700,5000),.9,1)[n:]*(np.array([.0,.5,1,.7]*4)[(np.arange(n)/b.s).astype(int)%16]); w=int(.004*SR); x=np.convolve(x,np.ones(3)/3,'same'); Y+=x[:,None]; b.dazu(b.pump(Y,.8),.35); return b.summe(200,1.5,7500)
def ton(Y):
    f,p=welch(Y.mean(1),SR,nperseg=16384,noverlap=12288); d=10*np.log10(p+1e-14); s=median_filter(d,size=81); m=(f>120)&(f<8000); e=(d-s)[m]; i=np.argmax(e); return e[i],f[m][i],(e>7).sum()
if __name__=='__main__':
    for i in(1,2,4,6): Y,_=sf.read(f'alt/{i}.wav'); print('alt',i,'Tonspitze %.1f dB bei %.0f Hz, Linien %d'%ton(Y))
    L=[(7,'Kettenhemd',kette,'metal'),(8,'Druckluft',luft,'metal'),(9,'Nachtschicht',schicht,'halb'),(10,'Laufband',band_,'metal'),(11,'Kurzschluss',kurz,'metal'),(12,'Schwarzlicht',licht,'edm')]
    for i,n,f,band in L:
        beats.rng=np.random.default_rng(100+i); g0=np.random.default_rng(200+i); Y=f(); N=len(Y); sf.write(f'/tmp/beat{i}.wav',Y,SR)
        m,s=sf.read(f'/tmp/bandaus/{band}.wav'); m=resample_poly(m,160,147,axis=0) if s==44100 else m; m=np.pad(m,((0,max(0,2*N-len(m))),(0,0)))[:2*N]; m=m/np.abs(m).max()*.8
        t=np.concatenate([Y,Y]); mix=m+t*10**((lufs(m)-lufs(t)-6)/20); mix=np.tanh(mix*1.1); mix*=.89/np.abs(mix).max(); solo=t*(10**((lufs(mix)-lufs(t)-1)/20)); solo*=min(1,.89/np.abs(solo).max()); Z=np.concatenate([solo,mix]); Z[-4000:]*=np.linspace(1,0,4000)[:,None]
        sf.write('/tmp/x.wav',Z,SR); subprocess.run(['ffmpeg','-loglevel','error','-y','-i','/tmp/x.wav','-b:a','256k',f'Beat {i} {n}.mp3'])
        X=np.abs(np.fft.rfft(Y.mean(1)))**2; fr=np.fft.rfftfreq(N,1/SR); q=[X[(fr>=a)&(fr<z)].sum()/X.sum() for a,z in((0,150),(150,600),(600,2500),(2500,8000),(8000,24000))]; e=np.sqrt(np.convolve(Y.mean(1)**2,np.ones(480)/480,'same'))[::480]; on=(np.diff(np.log(e+1e-3))>.35).sum()/(N/SR)
        print(i,n,'Tonspitze %.1f dB bei %.0f Hz, Linien %d'%ton(Y),[f'{v:.2f}' for v in q],f'Anschlaege/s {on:.1f} Pegel {lufs(Y):.1f} L/R {np.corrcoef(Y.T)[0,1]:.2f}')
