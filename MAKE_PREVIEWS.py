"""Software render of Swift-free UIKit coordinates; illustrative session, not a device capture."""
from PIL import Image, ImageDraw,ImageFont
from pathlib import Path
import math,sys
ROOT=Path(__file__).resolve().parent; A=ROOT/'Resources/Assets'; S=2
F='/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf'
R='/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
gold='#f6c66c'; pale='#e1c6ba'; dim='#b89cad'
def xy(b):x,y,w,h=b;return tuple(round(i*S) for i in (x,y,x+w,y+h))
def make(mode):
 global im,d
 im=Image.open(A/'engine-shell.png').convert('RGBA').resize((850*S,390*S),Image.Resampling.LANCZOS);d=ImageDraw.Draw(im)
 def rr(b,c,r=6,o=None,wi=1):d.rounded_rectangle(xy(b),radius=round(r*S),fill=c,outline=o,width=round(wi*S))
 def tx(s,b,size=11,c=gold,left=False,font=F):
  x,y,w,h=b;f=ImageFont.truetype(font,round(size*S))
  if d.textlength(s,font=f)>w*S:
   while len(s)>1 and d.textlength(s+'…',font=f)>w*S:s=s[:-1]
   s+='…'
  d.text(((x+2 if left else x+w/2)*S,(y+h/2)*S),s,font=f,fill=c,anchor='lm' if left else 'mm')
 def sprite(n,b):
  x,y,w,h=b;p=Image.open(A/(n+'.png')).convert('RGBA').resize((round(w*S),round(h*S)),Image.Resampling.LANCZOS);im.alpha_composite(p,(round(x*S),round(y*S)))
 def panel(b):
  x,y,w,h=b;rr(b,'#140b15',10,'#573449');rr((x+2,y+2,w-4,h-4),None,8,'#281522')
 def btn(b,s,on=False):
  x,y,w,h=b;rr((x,y+2,w,h),'#090509');rr(b,'#55314f' if on else '#31192d',6,'#c29350' if on else '#663e5c');tx(s,b,11,gold if on else pale)
 def lamp(x,y,on):d.ellipse(xy((x-4,y-4,8,8)),fill='#ffb62c' if on else '#56314c');d.ellipse(xy((x-1.6,y-1.6,3.2,3.2)),fill='#ffe8a2' if on else '#56314c')
 def knob(b,v,fx=False,learn=False):
  x,y,w,h=b;sprite('engine-knob-gold' if fx else 'engine-knob',b)
  rad=w/2;a=-2.35+4.7*v;x+=rad;y+=h/2
  d.line([(round((x+math.sin(a)*rad*.50)*S),round((y-math.cos(a)*rad*.50)*S)),(round((x+math.sin(a)*rad*.78)*S),round((y-math.cos(a)*rad*.78)*S))],fill='#3a2010' if fx else gold,width=round(1.8*S))
  if learn:d.ellipse(xy((b[0]-1,b[1]-1,w+2,h+2)),outline=gold,width=2*S)
 def dial(b,name,v,txt,fx=False,learn=False):
  x,y,w,h=b;side=min(w-7,h-28);tx(name,(x,y,w,14),10);knob((x+(w-side)/2,y+15,side,side),v,fx,learn);tx(txt,(x,y+15+side,w,14),10,dim,font=R)
 def orbit(b):
  x,y,w,h=b;rr(b,'#080408',9,'#5b3049');cx=x+w/2;cy=y+h/2-8;rx=w*.37;ry=h*.24;ang=-.28
  def p(a):return cx+rx*math.cos(a)*math.cos(ang)-ry*math.sin(a)*math.sin(ang),cy+rx*math.cos(a)*math.sin(ang)+ry*math.sin(a)*math.cos(ang)
  for i in range(120):
   px,py=p(i*2*math.pi/120);rr((px,py,2,2),'#8b3ca4' if i%3 else '#d77dee',0)
  for dy in range(-20,20,3):
   for dx in range(-20,20,3):
    if dx*dx+dy*dy<15*15:rr((cx+dx,cy+dy,3,3),'#ffc54c' if dy<0 else '#e38b24',0)
  for q in [.7,2.3,4.9]:
   px,py=p(q);rr((px-3,py-3,6,6),'#ffbd30',1)
  tx('C maj7 9',(x+3,y+h-25,w-6,22),17)
 # Header
 sprite('engine-wordmark',(20,20,102,18))
 for i,n in enumerate(['PLAY','SEQ','ENGINE']):btn((133+67*i,11,63,37),n,i==mode)
 btn((336,11,62,37),'LEARN',False)
 for i in range(4):
  btn((406+i*46,11,43,37),f'T{i+1}',i==0);lamp(441+i*46,19,i<2)
 btn((596,11,54,37),'STOP',True);btn((654,11,56,37),'REC',True);rr((658,21,7,7),'#f14b69',4);btn((714,11,116,37),'EXPORT ↑')
 if mode==0:
  panel((17,55,260,206));panel((285,55,256,206));panel((549,55,283,206));tx('CHORD MODIFIERS',(28,58,235,15),10)
  for j,n in enumerate(['DIM','MIN','MAJ','SUS','6','b7','MAJ7','9']):
   x=27+(j%4)*60;y=77+(j//4)*62;on=j in [2,6,7]
   rr((x,y+3,52,45),'#080409',10);rr((x,y,52,45),'#412039',10,'#986647' if on else '#744367')
   # Concave circular centre, same colors/shading as the native CoreGraphics gradient.
   cx=x+26;cy=y+22.5
   for r in range(19*S,0,-1):
    blend=r/(19*S);cc=tuple(round(a+(b-a)*blend) for a,b in zip((24,11,27),(87,48,74)))
    d.ellipse((int(cx*S-r),int(cy*S-r),int(cx*S+r),int(cy*S+r)),fill=cc)
   tx(n,(x,y+45,43,15),10);lamp(x+47,y+52,on)
  for j,n in enumerate(['VOICING','SPREAD','INVERT']):
   x=26+80*j;knob((x+20,206,36,36),[.5,.5,0][j]);tx(n,(x,242,76,13),9)
  btn((295,63,236,39),'Prism Poly');orbit((295,108,236,104))
  for b,n,on in [((295,217,48,35),'C',False),((347,217,55,35),'MAJ',False),((406,217,51,35),'LOCK',False),((461,217,70,35),'Build',True)]:btn(b,n,on)
  tx('PERFORMANCE / FX',(559,58,260,14),10)
  for j,n in enumerate(['CHORUS','DELAY','REVERB']):dial((557+91*j,74,89,71),n,[.35,.22,.47][j],['35%','22%','47%'][j],True)
  for j,n in enumerate(['STRUM','SLOP','HARP']):dial((557+91*j,145,89,65),n,[.5,.23,.3][j],['64','29','38'][j])
  btn((559,216,87,36),'ARP 1/8',True);btn((650,216,85,36),'UP');btn((739,216,84,36),'1 OCT')
 elif mode==1:
  panel((17,55,815,206));btn((24,61,38,31),'−');tx('120 BPM',(63,61,77,31),12);btn((140,61,38,31),'+');btn((186,61,76,31),'4 BARS');btn((269,61,88,31),'Q 1/16 ✓',True)
  for j in range(4):btn((365+51*j,61,47,31),f'BAR {j+1}',j==0)
  tx('STEP ROOT 60',(572,61,138,31),11,dim);btn((719,61,105,31),'CLEAR TRACK')
  sample=[{0,4,8,12},{0,3,6,8,12,15},{2,6,10,14},{0,8}]
  for t,n in enumerate(['Prism Poly','Molten Bass','Bedroom Poly','Glass Bass']):
   y=97+t*39;rr((24,y,800,35),'#302034' if t==0 else '#1b101c',5);tx(f'{t+1} {n}',(29,y,86,35),10,gold,True);btn((116,y+3,29,28),'M');btn((148,y+3,29,28),'S')
   for step in range(16):
    on=step in sample[t];b=(180+40*step,y+4,37,27);rr(b,'#8850a0' if on else '#492b47' if step%4==0 else '#302031',5,'#ca8de9' if on else '#59405a')
    if step==4:rr((b[0]+1,b[1]+1,b[2]-2,b[3]-2),None,4,'#ffcb70',2)
    tx(str(step+1),b,10,'#ffeaff' if on else dim)
 else:
  panel((17,55,214,206));panel((238,55,594,206));btn((26,63,196,35),'Prism Poly');btn((26,103,94,34),'FILES');btn((125,103,97,34),'VOL 80%');orbit((26,142,196,111));btn((247,61,43,31),'‹');btn((779,61,44,31),'›');tx('SOUND  1/14',(293,61,480,31),12)
  items=[('GAIN',.58,'58%'),('ATTACK',.21,'0.037 s'),('DECAY',.33,'0.43 s'),('SUSTAIN',.68,'68%'),('RELEASE',.41,'0.50 s'),('BRIGHT',.8,'16000 Hz'),('TEXTURE',.5,'1.00'),('MOTION',.5,'1.00 x'),('DRIFT',.15,'6 ct'),('SUB',.38,'38%'),('MODEL',.35,'35%'),('DRIVE',.22,'22%')]
  for j,(n,v,val) in enumerate(items):dial((246+96*(j%6),93+81*(j//6),94,80),n,v,val)
 # Keyboard: two octaves, real desktop shading, touch-lit example.
 kr=(22,272,806,100);rr(kr,'#090409',8,'#633a5b');w=806/14
 for j in range(14):
  n=[0,2,4,5,7,9,11][j%7]+12*(j//7)+60;b=(22+j*w+1,273,w-2,98);sprite('key-purple',b)
  if n in [60,64,67,71]:
   glow=Image.new('RGBA',(round((w-4)*S),190));gp=glow.load()
   for yy in range(glow.height):
    for xx in range(glow.width):
     r=math.hypot(xx-glow.width/2,yy-glow.height*.78)/(glow.height*.62)
     if r<1:gp[xx,yy]=(204,99,255,round(199*(1-r)))
   im.alpha_composite(glow,(round((b[0]+1)*S),round((b[1]+2)*S)))
  tx('CDEFGAB'[j%7]+str(n//12-1),(b[0],b[1]+78,b[2],18),10,'#f5d9f1')
 for j in range(14):
  if j%7 in [2,6]:continue
  b=(22+(j+1)*w-w*.30,273,w*.60,63);sprite('key-black',b)
 tx('− OCT',(25,373,62,14),9,dim);tx('+ OCT',(754,373,72,14),9,dim);tx('SATURN MOBILE',(110,373,630,14),9,dim)
 return im.convert('RGB')
for mode,name in enumerate(['Play','Sequencer','Engine']):
 make(mode).save(ROOT/f'{name}-Preview.png',optimize=True)
