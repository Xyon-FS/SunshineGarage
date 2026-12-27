import os
"""Rasterize the static parts of Interactive Studio 07 at build time."""
from PIL import Image, ImageDraw, ImageFont
import numpy as np

def gradient(w,h,stops,angle=0,glow=0):
    y,x=np.mgrid[0:h,0:w]
    t=(y/(h-1)+angle*x/(w-1))/(1+angle)
    colors=np.array([list(bytes.fromhex(c)) for _,c in stops])
    pixels=np.stack([np.interp(t,[s for s,_ in stops],v) for v in colors.T],axis=-1)
    if glow:
        a=np.maximum(0,1-np.hypot((x/w-.5)/.58,(y/h-.49)/.46))[:,:,None]*glow
        pixels=pixels*(1-a)+np.array([255,179,90])*a
    return Image.fromarray(pixels.astype('uint8')).convert('RGBA')

def build(folder):
    def save(key,img):
        size=256 if key in ("Sun","Sky","Icon") else 128
        img.resize((size,size),Image.Resampling.LANCZOS).save(folder/(key+'.png'))
    def sun(big):
        im=gradient(512,512,[(0,'fff9be' if big else 'fff4a8'),(.6,'ffb43b' if big else 'ffa345'),(1,'ff6260' if big else 'ff575e')])
        mask=Image.new('L',im.size)
        d=ImageDraw.Draw(mask)
        d.ellipse((0,0,511,511),255)
        for a,b in [(49,53),(62,67),(75,81),(87,93)]:d.rectangle((0,round(a*5.12),511,round(b*5.12)),0)
        im.putalpha(mask)
        return im
    save('Sun',sun(True))
    header=gradient(1280,280,[(0,'471f54'),(1,'a93d61')])
    d=ImageDraw.Draw(header,'RGBA')
    d.rounded_rectangle((895,88,1216,192),52,fill='#69254a',outline='#be7387',width=3)
    save('Header',header)
    sky=gradient(640,1138,[(0,'2c143e'),(.04,'2c143e'),(.42,'b83b64'),(.57,'ff9065'),(.572,'381535'),(.82,'21112f'),(1,'21112f')],glow=.46)
    d=ImageDraw.Draw(sky)
    for y in range(652,924):
        z=(y-651)/272
        for k in range(-9,10):
            x=320+k*52*(1+4*z)
            d.line((x,y,x+1,y),fill=(round(89-52*z),24,54))
        if (y-652)/(1+z*3)%13<1.6/(1+z*3):d.line((0,y,639,y),(round(99-54*z),35,60))
    save('Sky',sky)
    icon=gradient(512,512,[(0,'301344'),(.58,'ac315c'),(1,'331339')])
    icon.alpha_composite(sun(True).resize((370,370),Image.Resampling.LANCZOS),(71,71))
    save('Icon',icon)
    dot=Image.new('RGBA',(256,256))
    ImageDraw.Draw(dot).ellipse((2,2,253,253),fill='#44ef91')
    save('Dot',dot)
    im=Image.new('RGBA',(1370,220))
    d=ImageDraw.Draw(im)
    f=ImageFont.truetype(os.environ['SUNSHINE_FONT'],190)
    for offset,color in [(15,'#a93053'),(0,'#fff4d5')]:
        x=60
        for c in 'SUNSHINE':
            d.text((x,170+offset),c,font=f,anchor='ls',fill=color)
            x+=f.getlength(c)-12
    im=im.transform(im.size,Image.Transform.AFFINE,(1,.24,-48,0,1,0),Image.Resampling.BICUBIC)
    im=im.crop(im.getbbox())
    word=im.resize((512,128),Image.Resampling.LANCZOS)
    for i in range(4):save('Word'+str(i),word.crop((128*i,0,128*(i+1),128)))
    selector=gradient(1280,208,[(0,'864152'),(.95,'2b143a'),(1,'2b143a')])
    save('Picker',selector)
    save('Plum',Image.new('RGBA',(128,128),'#2b143a'))
    for i in range(4):
        im=Image.new('RGBA',(384,384))
        d=ImageDraw.Draw(im)
        def line(*coords):
            points=[(x*16,y*16) for x,y in coords]
            d.line(points,'#ffb580',26,joint='curve')
            for x,y in points:d.ellipse((x-15,y-15,x+15,y+15),'#ffb580')
        if i==0:
            line((6,5),(4,5),(4,22),(20,22),(20,5),(18,5))
            line((8,3),(16,3),(16,7),(8,7),(8,3))
            line((8,12),(16,12))
            line((8,16),(13,16))
        elif i==1:
            line((2,7),(7,7),(9,4),(15,4),(17,7),(22,7),(22,20),(2,20),(2,7))
            d.ellipse((116,132,268,284),outline='#ffb580',width=32)
        elif i==2:
            d.arc((36,36,348,348),193,508,fill='#ffb580',width=32)
            line((3,4),(3,10),(9,10))
            line((12,8),(12,13),(15,15))
        else:
            for y in (6,12,18):
                line((3,y),(5,y))
                line((9,y),(22,y))
        save('Action'+str(i),im)
