# Solostimmen: ein Studiomikrofon mit Popschutz auf kurzem Stativ
import sys,inspect,os; sys.path.insert(0,'/home/claude/q'); import m4; from m4 import *; import models
def solo():
    q=inspect.getsource(models.choir).replace('def choir','def solo_').replace('(0,.33,-3)','(0,.33,-1.25)').split('\n'); i=[k for k,z in enumerate(q) if 'mic(0,-.25,.55,1.05)' in z][0]; q[i]='    mic(0,0,.55,1.05)'; exec('\n'.join(q),models.__dict__); models.__dict__['solo_']()
    bl=blk_(); g=gold()
    lathe([(0,.05),(.05,.05),(.30,.028),(.34,.012),(.34,0),(0,0)],bl,(0,.35,-.78),n=96); tor(.335,.008,(0,.35,-.768),g)
    # Popschutz vorn links, Schwanenhals zum Stativ
    R=.25; p=(-.13,-.40,.78); o=Grp()
    with o as h:
        tor(R,.014,(0,0,0),bl,(pi/2,0,0)); tor(R-.016,.006,(0,0,0),g,(pi/2,0,0)); net=paint('netz',(.03,.03,.035),.7,0)
        for k in range(-10,11):
            x=k*R/10.6; z=math.sqrt(max(0,(R-.012)**2-x*x)); tube([(x,0,-z),(x,0,z)],.0016,net); tube([(-z,0,x),(z,0,x)],.0016,net)
    h.tf(T(p,rz=r(-16)))
    tube([(-.13+.02,-.39,.78-R),(-.16,-.30,.30),(-.18,0,.02),(-.10,.26,-.12),(0,.35,-.14)],.013,bl,True); cyl(.035,.09,(0,.35,-.14),bl)
m4.MOD['solovoice']=solo; m4.EL['solovoice']=.10; m4.BASE['solovoice']=14
if __name__=='__main__':
    if sys.argv[1]=='probe': os.makedirs('/tmp/o/sp6',exist_ok=True); rend('solovoice',24,300,8,'/tmp/o/sp6',[11])
    else: rend('solovoice',24,480,int(sys.argv[2]),'/home/claude/q/sp2')
