import sys; sys.path.insert(0,'/tmp'); from ui3 import *
from PIL import Image
def sheet(L,out,box=(330,0,780,488),sp=4,w=360):
    def f(g,E):
        W=w;H=int(w*box[3]/box[2]); c=Image.new('RGB',(W*sp,((len(L)+sp-1)//sp)*H))
        for i,(k,t,m) in enumerate(L):
            g.evaluate("([c,t,m])=>{const K=KF_.K;(0,eval)(m||'0');K.gewinkt=true;K.nah=0;K.clip=c;const A=AKT[c],s=A?A.s:null;K.km=null;KF_.kamera(9);const T=A&&!A.takt&&!A.bis?t:t;for(let i=0;i<3;i++){K.t=T;if(A&&(A.takt||A.bis))K.tb=T;KF_.bild(i?0:.3);}}",[k,t,m]); g.wait_for_timeout(80); g.screenshot(path='/tmp/x.png',clip=dict(x=box[0],y=56+box[1],width=box[2],height=box[3])); c.paste(Image.open('/tmp/x.png').convert('RGB').resize((W,H),Image.LANCZOS),((i%sp)*W,(i//sp)*H))
        c.save(out,quality=88)
    seite(f)
if __name__=='__main__':
    sheet([(a.split(':')[0],float(a.split(':')[1]),'') for a in sys.argv[2:]],sys.argv[1])
