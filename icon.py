# Regenerate the icon from the original CatPet tray geometry (optional).
from PIL import Image,ImageDraw
im=Image.new('RGBA',(1024,1024))
d=ImageDraw.Draw(im)
def shape(fill,r=0):
    d.ellipse(tuple(int(x*32) for x in (2-r,8-r,30+r,30+r)),fill)
    for x in (7,25):
        d.polygon([(int(a*32),int(b*32)) for a,b in [(x,2-1.6*r),(x-6-1.2*r,15),(x+6+1.2*r,15)]],fill)
shape('#392d43',.92)
shape('#eee8da')
for x in (10,22):
    d.ellipse(tuple(int(v*32) for v in (x-2.65,16.35,x+2.65,21.65)),'#1c1a19')
im.save('cat.ico',sizes=[(x,x) for x in (16,20,24,32,40,48,64,96,128,256)])
