"""Concept C. Compose five independent BC7 rows without runtime image encoding."""
import sys
from pathlib import Path
import numpy as np
from PIL import Image,ImageDraw
# Set PYTHONPATH to the pinned FruitBasket sdk/layout directory.
from phonekit import picture

def gradient(im,box,a,b):
    x,y,w,h=box
    mask=Image.new('L',(w,h))
    ImageDraw.Draw(mask).rounded_rectangle((0,0,w-1,h-1),h//2,fill=255)
    colors=np.linspace(a,b,w,dtype=np.uint8)[None,:,:]
    im.paste(Image.fromarray(colors).resize((w,h)),(x,y),mask)

def strip(n):
    im=Image.new('RGBA',(1024,64))
    gradient(im,(8,8,1008,48),(70,49,83),(70,49,83))
    if n:gradient(im,(8,8,max(48,round(n*10.08)),48),(255,114,124),(255,219,141))
    return im.resize((256,16),Image.Resampling.LANCZOS)

def build(source):
    im=Image.new('RGBA',(864,224))
    gradient(im,(0,0,864,224),(255,225,154),(255,148,131))
    im.resize((128,128),Image.Resampling.LANCZOS).save(source/'SpecPill.png')
    order=picture.tile_order(64,64)
    positions=[]
    blank=Image.new('RGBA',(256,256))
    for i in range(5):
        y=24+i*48
        blank.paste(strip(0),(0,y))
        positions.append(order[y*16:y*16+256])
    blank.save(source/'Gauges.png')
    strips=[]
    for base in range(0,101,16):
        sheet=Image.new('RGBA',(256,256))
        for i in range(16):sheet.paste(strip(min(100,base+i)),(0,16*i))
        encoded=picture.bc7(np.array(sheet))
        for i in range(min(16,101-base)):
            strips.append(b''.join(encoded[o*16:o*16+16] for o in order[i*256:i*256+256]))
    check=bytearray(bytes([64]+[0]*15)*4096)
    for row,n in zip(positions,[0,25,50,75,100]):
        for k,pos in enumerate(row):check[pos*16:pos*16+16]=strips[n][16*k:16*k+16]
    decoded=picture.decode_bc7_mode6(check,64,64)
    for i in range(5):
        line=decoded[32+i*48]
        assert abs(int((line[:,0]>180).sum())-round(i*252/4))<=2
        if i:assert line[5,1]<line[i*60,1]
    def array(rows):return ',\n'.join('{'+','.join(map(str,row))+'}' for row in rows)
    (source/'gauges369.h').write_text('static const unsigned char strips369[101][4096]={'+array(strips)+'};\nstatic const unsigned short pos369[5][256]={'+array(positions)+'};\n')
