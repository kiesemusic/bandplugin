# erzeugt Source/core/Irs.h: Boxen und Klangkurven, an die abgenommenen Hoerproben angeglichen
import sys,os,json; sys.argv=['x']; sys.path[:0]=['/home/claude/smp','/home/claude/str','/home/claude/bs']; os.chdir('/home/claude/smp')
import numpy as np
from render3 import minfir
import klang,bass as BA
SR=48000; f=np.linspace(0,SR/2,4097); lf=np.log2(np.maximum(f,20)); K='/home/claude/bandplugin/tools/korr.json'; C=json.load(open(K)) if os.path.exists(K) else {}
BD=np.array([63,90,125,180,250,350,500,700,1000,1400,2000,2800,4000,5600,8000,11000])
def mit(ir,k,n=2048):
    ir=np.asarray(ir,float).ravel(); H=20*np.log10(abs(np.fft.rfft(ir,8192))+1e-7); d=np.array(C.get(k,[0]*16)); H=H+np.interp(lf,np.log2(BD),d); H=np.clip(H,H.max()-90,None); y=minfir(f,H,n); g=10**(C.get(k+'_g',0)/20); return y*g
box=np.load('box_alt.npy'); w=np.sqrt((box**2).sum())
E_=lambda F,D:minfir(f,np.interp(lf,np.log2(F),D),1024)
pre=E_([60,150,300,700,1200,2500,5000,12000],[-24,-9,-3,3,4,1,-3,-10]); dm=E_(BD,C.get('dimatch',[0]*16))
L=[mit(box/w,'metal'),mit(klang.cab(),'crunch'),mit(BA.CABS['warm'],'bwarm',1024),mit(BA.CABS['acht'],'bacht',1024),mit(BA.CABS['grit'],'bgrit',1024),mit(klang.cab(),'clean'),mit(box/w,'lead'),pre,dm]
o='// erzeugt von tools/irs.py\n#pragma once\n#include <vector>\nnamespace ba {\n'
for i,y in enumerate(L):
    n=len(y)
    while n>256 and abs(y[n-64:n]).max()<abs(y).max()*4e-4: n-=64
    o+='static const float kIr%d[] = { '%i+','.join('%.4gf'%v if ('.' in '%.4g'%v or 'e' in '%.4g'%v) else '%.4g.f'%v for v in y[:n])+' };\n'
o+='inline std::vector<float> irAt (int k, double fs)\n{\n    const float* d[] = { '+', '.join('kIr%d'%i for i in range(9))+' }; const int n[] = { '+', '.join('(int) (sizeof (kIr%d) / 4)'%i for i in range(9))+' };\n    std::vector<float> f; const double r = fs / 48000.; for (int i = 0; i < (int) (n[k] * r); ++i) { const double p = i / r; const int j = (int) p; const float u = (float) (p - j), a = d[k][j], b = j + 1 < n[k] ? d[k][j + 1] : 0.f; f.push_back ((a + (b - a) * u) / (float) r); } return f;\n}\n}\n'
open('/home/claude/bandplugin/Source/core/Irs.h','w').write(o)
