import sys; sys.path.insert(0,'/tmp')
from ui2 import seite
def lade(g):
    g.evaluate("""()=>{const P=[[3,0,10],[0,10,18],[1,18,34],[2,34,36],[0,36,44],[1,44,60],[1,60,68],[8,68,77]];BA.pc={...BA.pc,start:1};
 const R='B B F# F# B B G# C# B B/D#m F# F# B B G# C#'.split(' '),S1='F# B F# C# F# B F#/C# F#'.split(' '),ch=[...'F# F# F# F# F# F# F# F# F# F#/F'.split(' '),...S1,...R,'F#','F#',...S1,...R,...R.slice(0,8),...'F# F# B B F# F# C# F# F#'.split(' ')];
 S.src=0;S.ak=ch.flatMap(c=>{const[a,b]=c.split('/');return[a,b||a];});S.parts=P.map(([t,a,b],i)=>({id:900+i,t,a,b}));S.ton=[6,0];S.cSel=[36,38];gehe('song');sprung(18);z();}""")
if __name__=='__main__':
    def f(g,E):
        lade(g); g.wait_for_timeout(500)
        for v in 'ABC':
            g.evaluate("v=>{S.songV=v;zeichne()}",v); g.wait_for_timeout(400); g.screenshot(path=f'/tmp/sv_{v}.png')
    seite(f,1920,1080)
