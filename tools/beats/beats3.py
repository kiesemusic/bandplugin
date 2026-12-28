# Dreizehn weitere Beats im freigegebenen Stil: nur Rhythmus, kein Ton. Alle 20 in jedem Tempo erzeugbar
from beats2 import *
import beats2 as b2
BPM=[None]
class T(beats.B):
    def __init__(s,bpm,T=4): super().__init__(BPM[0] or bpm,T)
beats.B=T; b2.B=T; B=T
R=lambda a=.35:(lambda k:a if k%2 else -a)
def tor(b,Y,M,fl=2.2):
    """Gate im Sechzehntelraster"""
    k=np.arange(b.N)/b.s; m=np.array([0 if c=='.' else int(c)/9 for c in M.replace(' ','')]); w=int(.002*SR); g=m[k.astype(int)%len(m)]*np.exp(-(k%1)*fl); return Y*np.convolve(g,np.ones(w)/w,'same')[:,None]
def fl(b,F,q=1.2,seed=1): x=b2.g0.standard_normal(b.N); y=b2.g0.standard_normal(b.N); return b.ein(np.c_[x,.6*x+.8*y],lambda z:svf(z,F,q,1))
def kolben():
    b=B(140); Y=b.spur(); b.muster(Y,'9.69 ..9. 69.. 9.6. 9.69 ..9. 69.6 9.69',lambda k,v:h(TOM[2],.1,okt=.9,hp=170,lp=1700,dr=7)); b.dazu(b.zer(Y,3),1)
    Y=b.spur(); b.muster(Y,'.7.. 7..7 ..7. .7.7',lambda k,v:nz(.06,900,5200,4),R(.45)); b.dazu(b.raum(b.zer(Y,2),.2,.25),.75)
    Y=b.spur(); b.muster(Y,'6353 6353 6353 6354',lambda k,v:h('Cabasa1_Hit_rr%d*.wav'%(1+k%2),.06,hp=1600,dr=4),R(.3)); b.dazu(Y,.55); return b.summe(180,1.7,6500)
def hochsp():
    b=B(140); Y=tor(b,fl(b,b.lfo(4,700,4200)),'9364 8364 9364 8375'); b.dazu(b.zer(Y,2.5),1)
    Y=b.spur(); b.muster(Y,'9..8 ..8. 9..8 ..8.',lambda k,v:h(TOM[k%2],.11,okt=1,hp=180,lp=1300,dr=7)); b.dazu(b.zer(Y,3),.8)
    Y=b.spur(); b.muster(Y,'.... 8... .... 8..6',lambda k,v:h('BrakeDrum1_Hammer_v3*.wav',.12,okt=1,hp=500,lp=5000,dr=6)); b.dazu(b.raum(Y,.35,.4),.5); return b.summe(180,1.7,7000)
def fraese():
    b=B(140); Y=b.spur(); b.muster(Y,'8.88 ..8. 8.88 ..8. 8.88 ..8. 8.8. 8888',lambda k,v:h(nz(.08,250,4200,7),.08,dr=5,cr=[4,6][k%2])); F=b.stufen([2600,1200,2600,900,3200,1200,1800,900]); b.dazu(b.ein(b.zer(Y,3),lambda x:svf(x,F,1.1,1)+.4*x),1)
    Y=b.spur(); b.muster(Y,'.... 7... .... 7...',lambda k,v:nz(.16,900,8000,4,.002,4)); b.dazu(b.raum(Y,.4,.35),.6)
    Y=b.spur(); b.muster(Y,'5354 5354 5354 5354',lambda k,v:h(sh[k%2],.06,hp=2500,dr=3),R(.4)); b.dazu(Y,.5); return b.summe(170,1.8,6500)
def tunnel():
    b=B(140); Y=b.spur(); b.muster(Y,'9... ..7. ..9. .... 9... ..7. ..9. ..7.',lambda k,v:h(TOM[k%2],.24,okt=1,hp=150,lp=2000,dr=7),lambda k:[-.3,.3][k//6%2]); b.dazu(b.raum(b.zer(Y,3),.6,.45,250),1)
    Y=tor(b,fl(b,b.lfo(2,900,3600),.9),'6253 7253 6253 7254',2.6); b.dazu(b.zer(Y,2),.8)
    Y=b.spur(); b.muster(Y,'.... .... 8... ....',lambda k,v:nz(.22,600,6000,5,.002,4)); b.dazu(b.raum(b.zer(Y,3),.5,.4),.6); return b.summe(150,1.8,6500)
def drehstrom():
    b=B(140); Y=b.spur(); P='953 853 953 853'     # Zwoelfer: rollende Triolen
    p=[int(c) for c in P.replace(' ','')]
    for k in range(48): v=p[k%12]/9; b.leg(Y,h(['Tamb1_Hit_v2*.wav','Tamb1_Hit_v1*.wav'][k%2],.09,hp=900,dr=4),k*4/3,v**1.25,R(.35)(k))
    b.dazu(b.zer(bew(b,Y,b.lfo(4,1000,4200)),2.5),1); Y=b.spur()
    for k in range(48):
        if k%12 in(0,2,5,6,8,11): b.leg(Y,h(TOM[2],.09,okt=.9,hp=180,lp=1400,dr=7),k*4/3,.9 if k%6==0 else .65,0)
    b.dazu(b.zer(Y,3),.85); Y=b.spur(); b.muster(Y,'.... 8... .... 8...',lambda k,v:h('Clap_rr%d.wav'%(1+k%5),.1,hp=600,dr=5)); b.dazu(b.raum(Y,.3,.35),.5); return b.summe(180,1.7,6800)
def funken():
    b=B(140); Y=b.spur(); b.muster(Y,'7..7 ..7. .7.7 ..7.',lambda k,v:h('Anvil_Hit2_v3*.wav',.09,okt=1.1,hp=1200,dr=5),R(.5)); b.dazu(b.raum(b.zer(Y,2.5),.25,.35),.8)
    Y=b.spur(); b.muster(Y,'9.6. 8.6. 9.6. 8.67',lambda k,v:nz(.075,350,3000,6)); b.dazu(b.zer(bew(b,Y,b.lfo(4,800,2800)),3),1)
    Y=b.spur(); b.muster(Y,'4243 4243 4243 4244',lambda k,v:nz(.03,4500,11000,2),R(.35)); b.dazu(Y,.5); return b.summe(190,1.6,7500)
def panzer():
    b=B(140); Y=b.spur(); b.muster(Y,'9..9 .... 9..9 ..9. 9..9 .... 9.99 ..9.',lambda k,v:h('BDrumNew_hit_v5*.wav',.13,okt=1.1,hp=140,lp=1100,dr=9)); b.dazu(b.zer(Y,4),1)
    Y=b.spur(); b.muster(Y,'..7. 7..7 ..7. 7...',lambda k,v:h('BrakeDrum2_Hammer3_v3*.wav',.1,okt=1,hp=400,lp=4500,dr=7,cr=3),R(.35)); b.dazu(b.raum(b.zer(Y,3),.25,.3),.8)
    Y=tor(b,fl(b,b.lfo(4,1800,5000),.8),'5355 5355 5355 5356',3); b.dazu(Y,.5); return b.summe(150,1.9,6500)
def raster():
    b=B(140); S=b.spur(); b.muster(S,'8686 .... 8686 .... 8686 .... 8.8. 8888',lambda k,v:nz(.05,700,6500,5),R(.25)); b.dazu(b.zer(S,3),.9)
    Y=b.spur(); b.muster(Y,'.... 9.7. .... 9.7. .... 9.7. .... 9...',lambda k,v:h(TOM[k%2],.11,okt=1,hp=180,lp=1500,dr=8,cr=5)); b.dazu(b.zer(Y,3),1)
    Y=b.spur(); b.muster(Y,'5354 6354 5354 6354',lambda k,v:h(sh[k%2],.07,hp=1500,dr=3),R(.4)); b.dazu(Y,.5); return b.summe(180,1.7,7000)
def nachtzug():
    b=B(128); Y=b.spur(); b.muster(Y,'9466 8466 9466 8467',lambda k,v:h('Cabasa1_Hit_rr%d*.wav'%(1+k%2),.085,hp=800,dr=5),R(.35)); b.dazu(b.pump(b.zer(bew(b,Y,b.lfo(4,900,3600)),2.5),.45),1)
    Y=b.spur(); b.muster(Y,'8..8 .8.. 8..8 .8..',lambda k,v:h(TOM[2],.08,okt=.9,hp=190,lp=1200,dr=6)); b.dazu(b.zer(Y,3),.8)
    Y=b.spur(); b.muster(Y,'..7. ..7. ..7. ..7.',lambda k,v:nz(.12,2200,10000,3,.002,4)); b.dazu(b.raum(Y,.2,.25),.55); return b.summe(190,1.6,7200)
def dunkel():
    b=B(140); Y=b.spur(); b.muster(Y,'9..6 6.9. .6.. 9.6. 9..6 6.9. .6.6 9...',lambda k,v:h('HDrumS_HitMuted_v3*.wav',.13,okt=1,hp=150,lp=1600,dr=7),lambda k:[-.2,.2][k%2]); b.dazu(b.raum(b.zer(Y,3),.35,.3,250),1)
    Y=b.spur(); b.muster(Y,'.5.5 .5.5 .5.5 .565',lambda k,v:nz(.045,1500,7000,3),R(.5)); b.dazu(b.zer(Y,2),.65)
    Y=b.spur(); n=int(2*b.s); t=np.arange(n)/n; x=svf(b2.g0.standard_normal(n),np.linspace(600,3500,n),1,1)*t**2*np.minimum(1,(1-t)*25); [b.leg(Y,x/np.abs(x).max(),p-2,1,q) for p,q in((12,-.3),(28,.3),(44,-.3),(60,.3))]; b.dazu(Y,.45); return b.summe(150,1.8,6000)
def strom():
    b=B(150); Y=b.spur(); b.muster(Y,'8.8. 6.88 .8.8 6.8.',lambda k,v:h(nz(.06,500,5000,7),.06,dr=5,cr=3)); b.dazu(b.zer(Y,3),1)
    Y=b.spur(); b.muster(Y,'9... 9... 9... 9.9.',lambda k,v:h(TOM[2],.1,okt=1,hp=160,lp=1000,dr=8)); b.dazu(b.zer(Y,3),.85)
    Y=tor(b,fl(b,b.lfo(2,2000,6000),.8),'3363 3363 3363 3365',2.4); b.dazu(Y,.6); return b.summe(170,1.7,7000)
def garage():
    b=B(140); Y=b.spur(); b.muster(Y,'.... 9... .... 9... .... 9... .... 9.67',lambda k,v:h('Clap_rr%d.wav'%(1+k%5),.16,okt=.9,hp=300,lp=4500,dr=6)); b.dazu(b.raum(b.zer(Y,3),.55,.5,250),.8)
    Y=b.spur(); b.muster(Y,'8.66 ..86 .66. 8.6.',lambda k,v:h(TOM[k%2],.08,okt=1,hp=200,lp=1500,dr=6),R(.3)); b.dazu(b.zer(Y,3),.95)
    Y=b.spur(); b.muster(Y,'6364 6364 6364 6365',lambda k,v:h(['Tamb1_Hit_v1*.wav',sh[0]][k%2],.07,hp=1400,dr=3,cr=2),R(.4)); b.dazu(bew(b,Y,b.lfo(4,1500,4500)),.7); return b.summe(170,1.7,6800)
def walze():
    b=B(140); Y=tor(b,fl(b,b.lfo(1,500,3800),1.0),'9576 9576 9576 9576',1.6); b.dazu(b.zer(Y,3),1)
    Y=b.spur(); b.muster(Y,'9..9 ..9. ..9. 9...',lambda k,v:h('BDrumNew_hit_v5*.wav',.12,okt=1.1,hp=150,lp=1300,dr=8)); b.dazu(b.zer(Y,3.5),.95)
    Y=b.spur(); b.muster(Y,'.... '*7+'5678',lambda k,v:h('Clap_rr%d.wav'%(1+k%5),.06,hp=700,dr=5),R(.5)); b.dazu(Y,.4); return b.summe(160,1.8,6500)
ALLE=[('Neon-Getriebe',beats.getriebe,1),('Kettenhemd',kette,7),('Druckluft',luft,8),('Nachtschicht',schicht,9),('Laufband',band_,10),('Kurzschluss',kurz,11),('Schwarzlicht',licht,12),('Kolben',kolben,13),('Hochspannung',hochsp,14),('Fraese',fraese,15),('Tunnelblick',tunnel,16),('Drehstrom',drehstrom,17),('Funkenflug',funken,18),('Panzerglas',panzer,19),('Raster',raster,20),('Nachtzug',nachtzug,21),('Dunkelziffer',dunkel,22),('Stromschlag',strom,23),('Tiefgarage',garage,24),('Dampfwalze',walze,25)]
def bau(i,bpm):
    n,f,s=ALLE[i]; BPM[0]=bpm; beats.rng=np.random.default_rng(11 if s==1 else 100+s); b2.g0=np.random.default_rng(200+s); return f()
if __name__=='__main__':
    for i,(n,f,s) in enumerate(ALLE):
        Y=bau(i,140); N=len(Y); X=np.abs(np.fft.rfft(Y.mean(1)))**2; fr=np.fft.rfftfreq(N,1/SR); q=[X[(fr>=a)&(fr<z)].sum()/X.sum() for a,z in((0,150),(150,600),(600,2500),(2500,8000),(8000,24000))]; e=np.sqrt(np.convolve(Y.mean(1)**2,np.ones(480)/480,'same'))[::480]; on=(np.diff(np.log(e+1e-3))>.35).sum()/(N/SR); sf.write(f'/tmp/b3_{i}.wav',Y,SR)
        print(f'{n:14s}','Ton %.1f dB %.0f Hz Linien %d'%ton(Y),[f'{v:.2f}' for v in q],f'{on:.1f}/s {lufs(Y):.1f} dB LR {np.corrcoef(Y.T)[0,1]:.2f}',flush=True)
