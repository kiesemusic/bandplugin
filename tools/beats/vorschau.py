import sys,os,re; sys.path.insert(0,'/home/claude/beats'); os.chdir('/home/claude/beats')
from beats3 import *
R=[]
for i in range(20):
    Y=bau(i,140).mean(1); s=SR*60/140/4; B=[svf(Y,3500,.7,2),svf(svf(Y,600,.7,2),2500,.7,0),svf(Y,420,.7,0)]; L=[]
    for r,x in zip((1,4,6),B):
        e=np.array([np.sqrt((x[int(k*s):int(k*s+s*.6)]**2).mean()) for k in range(32)]); v=np.array([np.sqrt((x[max(0,int(k*s-s*.3)):max(1,int(k*s))]**2).mean()) for k in range(32)]); m=np.sort(e)[-5:].mean()
        L+=[(k*3,2,r,max(1,min(9,int(9*e[k]/m)))) for k in range(32) if e[k]>.42*m and e[k]>1.15*v[k]]
    R.append('"'+';'.join(','.join(map(str,q)) for q in sorted(L))+'"')
p='/home/claude/bandplugin/oberflaeche/vorschau.js'; t=open(p).read(); t,n=re.subn(r'beats:\[[^\]]*\]','beats:['+','.join(R)+']',t); assert n==1; open(p,'w').write(t)
