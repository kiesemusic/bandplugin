# Schreibt oberflaeche/pegel.js: Master je Werks-Session, damit vor dem Begrenzer Platz bleibt.
# Aufruf: pegel.py messung.txt [messung2.txt ...]   (Ausgabe von "batest pegel", gemessen mit Master 82; mit anderem Master: datei.txt@53, ersetzt fruehere Werte). ZIEL = hoechste Spitze in dB
import sys,os
ZIEL=-6.; Z={}; M={}
for p in sys.argv[1:]:
    p,_,m=p.partition('@'); m=float(m or 82)
    for l in open(p,encoding='utf8'):
        k,s,lu,_=l.rstrip('\n').split('\t'); Z[k]=max(Z.get(k,-99),float(s)) if M.get(k,m)==m else float(s); M[k]=m
W={k:round(min(82,M[k]*10**((ZIEL-s)/40)),1) for k,s in Z.items()}
open(os.path.join(os.path.dirname(__file__),'../oberflaeche/pegel.js'),'w').write('// gemessen mit "batest pegel", geschrieben von tools/pegel.py: Master je Werks-Session, lauteste Spitze bei %g dB. So bleibt beim Mischen Platz nach oben\nconst WPEG={%s};\n'%(ZIEL,','.join(f'"{k}":{v:g}' for k,v in sorted(W.items()))))
print(len(Z),'gemessen,',sum(v<82 for v in W.values()),'leiser gestellt')
