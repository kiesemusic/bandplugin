# Kalibrierung: Einzelspur der Engine gegen die abgenommene Hoerprobe, Terz-Pegel vergleichen
import sys,os,json,subprocess; import numpy as np,soundfile as sf
from scipy.signal import welch
from scipy.ndimage import uniform_filter1d
R='/home/claude/smp/'; PK='/home/claude/pk/BandArchitect.bapack'; SR=48000
BD=np.array([63,90,125,180,250,350,500,700,1000,1400,2000,2800,4000,5600,8000,11000])
def lt(y):
    y=y.mean(1) if y.ndim==2 else y; e=uniform_filter1d(y**2,4800).clip(0); y=y[e>e.max()*.02]; f,P=welch(y,SR,nperseg=8192); return np.array([10*np.log10(P[(f>=b/1.19)&(f<b*1.19)].sum()+1e-20) for b in BD])
def lade(p):
    if p.endswith('.wav'): return sf.read(p)[0]
    r=subprocess.run(['ffmpeg','-v','error','-i',p,'-f','f32le','-ar','48000','-ac','2','-'],capture_output=True).stdout; return np.frombuffer(r,np.float32).reshape(-1,2)
def ren(ch,bpm,*a,stem=None):
    subprocess.run(['/tmp/render',PK,'/tmp/o/k.wav',ch,str(bpm),*a,'stems=/tmp/o/k'],check=True,capture_output=True); return sf.read('/tmp/o/k_%s.wav'%stem)[0] if stem else sf.read('/tmp/o/k.wav')[0]
def rms(y): e=uniform_filter1d((y**2).mean(1),4800).clip(0); a=e>e.max()*.12; return 10*np.log10((y[a]**2).mean()+1e-20)
def ref(n):
    import glob; return lade(sorted(glob.glob(R+'out*/'+n))[-1])
def bau(): subprocess.run('cd /home/claude/bandplugin && g++ -std=c++17 -O3 -march=x86-64-v2 Source/core/*.cpp tools/render.cpp -o /tmp/render',shell=True,check=True)
