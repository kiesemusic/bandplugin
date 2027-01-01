import os,sys
from PIL import Image
O='/home/claude/q/sp2/'; A='/home/claude/bandplugin/ui/a/'
for k in 'gtr drums piano aco bass ensemble lead pad pluck arp synbass organ violin cello viola kontrabass choir brass orchbrass woodwinds mallets epiano harpsichord churchorgan nylon steel banjo ukulele harmonica accordion percussion harp cinedrums soundfx beats solovoice'.split():
    m=O+k+'_11.png'
    if not os.path.exists(m) or (len(sys.argv)>2 and k not in sys.argv[2:]): continue
    im=Image.open(m).convert('RGBA'); b=im.getchannel('A').point(lambda v:255 if v>150 else 0).getbbox(); w=max(b[2]-b[0],b[3]-b[1])+8; cx,cy=(b[0]+b[2])/2,(b[1]+b[3])/2; im.crop((int(cx-w/2),int(cy-w/2),int(cx+w/2),int(cy+w/2))).resize((112,112),Image.LANCZOS).save(A+f'ic_{k}.webp',quality=88)
    S=Image.new('RGBA',(2880,1920)); n=0
    for i in range(24):
        f=O+f'{k}_{i:02d}.png'; n+=os.path.exists(f); S.paste(Image.open(f if os.path.exists(f) else m).convert('RGBA'),((i%6)*480,(i//6)*480))
    S.save(A+f'dreh_{k}.webp',quality=int(sys.argv[1]) if len(sys.argv)>1 else 80,alpha_quality=85,method=4 if n==24 else 0); print(k,n,os.path.getsize(A+f'dreh_{k}.webp')//1024)
