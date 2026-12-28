"""Sunshine 07. Shared artwork for the app and the passive host transition."""
from phonekit import ui,look
from phonekit.look import pt
from phonekit.game import named,kid,kids
import struct
from pathlib import Path

# Sunshine runs standalone, so it can explicitly reuse the four MVFG tab icons.
# Keep the order identical for the app and the host's passive transition.
SKY_TILES=('vehicle_trailer','vehicle_trailer_off','vehicle_pick_up_bed','vehicle_pick_up_bed_off')
keys=['Word0','Word1','Header','Picker','Plum','Word2']+['Action'+str(i) for i in range(3)]+["SpecPill","Word3"]
def box(x,y,w,h):
    return ui.LP(pt(w),pt(h),ha='HALIGN_LEFT',va='VALIGN_TOP',m=(pt(x),pt(y),0,0))
def label(name,text,x,y,w,h,size,field=None,color=look.INK,align='CENTER',binding=None):
    return ui.label('TXT_'+name,text,lp=box(x,y,w,h),size=pt(size),color=color,
                    fit=True,halign=align,binding=ui.bind_text(field) if field else binding)
def img(name,tex,lp,binding=None,tint=None):
    return ui.image('IMG_'+name,tex,lp,fill=True,binding=binding,color=tint)
def brand(tex,x,y,w,h,key='Brand'):
    return [img(key+str(i) if i else key,tex['Word'+str(i)],box(x+i*w/4,y,w/4,h)) for i in range(4)]
def pill(key,x,y,w,h):
    return ui.rect('RECT_'+key,'COLOR_ORANGE',pt(h/2),box(x,y,w,h))
def cover_art(tex,caption,car=None):
    sky=[img('Sunset'+str(i),tile,ui.LP(w=432,h=768,ha='HALIGN_LEFT',
            m=(432*(i%2),768*(i//2),0,0))) for i,tile in enumerate(SKY_TILES)]
    return [ui.rect('RECT_Base',look.BG),*sky,
        ui.panel('PAN_Emblem',[img('Dusk',tex['Sun'],box(88,129,144,144)),
            *brand(tex,46,285,228,35,"LoadingBrand"),
            label('Signature','by  Sunshine  Autos',32,324,256,19,11)],ui.FILL()),
        label('Opening',caption,12,426,296,23,14),
        label('LoadingCar',' ',12,449,296,21,12,car,'COLOR_ORANGE'),
        ui.meter('METER_Load',pt(136),pt(5.5),color='COLOR_ORANGE',track=look.INK,
                 track_alpha=42,lp=box(92,483,136,5.5),
                 binding=ui.merge(ui.bind_const('Maximum',529),ui.bind('Value',ui.INT(0))))]

def size_header(screen):
    lp=kid(named([screen],'SV_Options'),'LayoutParams')
    lp[3][:]=[a for a in lp[3] if a[1]!='topMargin']
    grid=named([screen],'GRD_Content')
    rows=kids(kid(kid(grid,'SpecializedLayoutParams'),'rows'),'Item')
    for row,h in zip(rows,[70,499]):
        row[3][0][3]=struct.pack('<d',h)

def record_surface():
    """Concept C CSS gradient and border in logical UI coordinates, before BC7."""
    from PIL import Image
    import numpy as np
    # Supersample in display space so the radius stays circular when stretched.
    w,h,r=286,44,8.3
    y,x=np.mgrid[0:512,0:1024]
    x=(x+.5)*w/1024
    y=(y+.5)*h/512
    edge=np.hypot(np.maximum(abs(x-w/2)-w/2+r,0),
                  np.maximum(abs(y-h/2)-h/2+r,0))-r
    t=(x+y*np.tan(np.deg2rad(20)))/(w+h*np.tan(np.deg2rad(20)))
    # linear-gradient(110deg, #ff9e7a1e, #ffd8950c), border #ffd7a91a
    a=(1-t)*30
    b=t*12
    rim=(edge>-.72)*(26/255)
    alpha=(a+b)*(1-rim)+255*rim
    rgb=[((a*l+b*u)*(1-rim)+255*rim*c)/alpha
         for l,u,c in zip((255,158,122),(255,216,149),(255,215,169))]
    rgba=np.stack([*rgb,np.where(edge<=0,alpha,0)],axis=-1)
    return Image.fromarray(np.rint(rgba).astype('uint8')).resize((128,128),Image.Resampling.BOX)

def glass_picker():
    """Mirror the existing vertical gradient, with one C2 rim per half."""
    from PIL import Image, ImageDraw
    # Studio C uses 9.4cqw, radius 2.7cqw and a 1px rim at 451px.
    k=8
    with Image.open(Path(__file__).with_name('Picker.png')) as src:
        base=src.convert('RGBA').resize((160*k,52*k),Image.Resampling.BICUBIC)
    bounds=tuple(round(v*k) for v in (16.96,10.96,47.04,41.04))
    for color,stroke in (('#fff0d919',0),('#ffe6cb50',6)):
        layer=Image.new('RGBA',base.size)
        ImageDraw.Draw(layer).rounded_rectangle(bounds,round(8.64*k),
            fill=None if stroke else color,outline=color if stroke else None,width=stroke)
        base=Image.alpha_composite(base,layer)
    return base.resize((128,128),Image.Resampling.LANCZOS)

def paint(app,ns):
    tex={k:app.picture(glass_picker() if k=='Picker' else str(Path(__file__).with_name(k+'.png').resolve()),128) for k in keys}
    ns['waiting_texture']=tex['Plum']
    tex['Sun']=app.picture(str(Path(__file__).with_name('Sun.png')),256,tex='audio_mix_joh_01')
    from PIL import Image
    with Image.open(Path(__file__).with_name('Sky.png')) as sky:
        assert sky.size==(256,256)
        for i,tile in enumerate(SKY_TILES):
            x,y=128*(i%2),128*(i//2)
            assigned=app.picture(sky.crop((x,y,x+128,y+128)),128,tex=tile)
            assert assigned==tile
    for k in ('Gauges',):
        tex[k]=app.picture(str(Path(__file__).with_name(k+'.png')),256,tex='audio_mix_haitian',slot='gauges')
    app.background=app.header_bg='COLOR_PURPLE_XDARK'
    def plum(name,lp):return img(name,tex['Plum'],lp)
    def header():
        return [img('Header',tex['Header'],ui.FILL()),img('Day',tex['Sun'],box(16,12,46,46)),*brand(tex,73,18,138,23),
                label('By','by  Sunshine  Autos',70,42,144,13,9),
                label('Count',' ',224,21,80,28,11.5,ns['counter'])]
    app.header_items=header
    def cover(active,caption='Opening garage...'):
        return ui.panel('PAN_Load'+str(active) if active else 'PAN_Continuity',
            cover_art(tex,caption,ns['rows'][0] if active==5 else None),ui.FILL())
    ns['cover']=cover
    def modal():
        catalog=ui.icon_map(ns['slot'],ns['textures'],first=2)
        preview=ui.image('IMG_RestorePreview','APP_ICON_AI_ASSISTANT_SMALL',box(22,278,276,138),
            binding=ui.S('BindingSet',ui.S('LinkRequests',catalog)))
        return ui.panel('PAN_RestoreConfirm',[
            ui.rect('RECT_Shade',app.background,alpha=78),
            plum('Dialog',box(0,164,320,405)),
            label('Target',' ',21,180,278,19,12,ns['rows'][0],'COLOR_ORANGE','LEFT'),
            label('Question','Restore photo?',20,204,280,32,23,align='LEFT'),
            label('Explanation','Your custom photo will be removed.',20,236,280,19,14,align='LEFT'),
            label('Replacement','The catalog photo will be shown.',20,255,280,19,14,align='LEFT'),
            ui.panel('PAN_RestorePreview',[preview],ui.FILL(),
                     binding=ui.bind_if('Visible',ns['slot'],1,'GREATER')),
            pill('Confirm',20,444,280,42),
            label('Yes','X   Restore',20,444,280,42,15,color=look.BG),
            label('No','Circle   Cancel',20,494,280,40,15)
        ],ui.FILL(),binding=ui.bind_if('Visible',ns['advance'],3))
    ns['restore_panel']=modal
    def dress(frame,group,actions):
        rows=ns['rows']
        # Alpha on a panel did not hide its children in game. Hide the entire
        # subtree until the selected route matches, including on first paint.
        def badges(tag,title,codes,x,color):
            def make():
                key=tag+str(next(serial))
                return ui.panel('PAN_Badge'+key,[
                    ui.rect('RECT_'+key,app.background,pt(12),box(x,9,311-x,24),alpha=90),
                    ui.rect('RECT_Dot'+key,color,pt(4),box(x+9,17,8,8)),
                    label(key,title,x+20,9,285-x,24,12)],ui.FILL())
            serial=iter(range(len(codes)))
            return ui.shown_on(tag,ns['choice'],codes,make)
        children=kid(frame,'Children')[3]
        children.extend(badges('OnRoad','Active',(1,),238,'COLOR_GREEN'))
        children.extend(badges('Depot','Impounded',(2,),211,'COLOR_RED_BRIGHT'))
        parts=kid(actions[0],'Children')[3]
        parts[:]=[plum('Selector',ui.FILL()),img('Picker',tex['Picker'],box(0,0,160,52)),
                  ui.image('IMG_PickerRight',tex['Picker'],box(160,0,160,52),fill=True,flip=True),
                  label('Name',' ',55,1,210,49,24,rows[0]),
                  label('NameWeight',' ',55.6,1,210,49,24,rows[0])]
        # Reserved review slot, display copy only. Neither value is a quote.
        for cx,sign,code,glyph in ((32,-1,151,'\u2039'),(288,1,152,'\u203a')):
            tag=str(code)
            parts.extend([
                label('Arrow'+tag,glyph,cx-15,9,30,32,21,
                      binding=ui.bind_if('Visible',ui.INT(2),code,'NOT_EQUAL')),
                ui.rect('RECT_Press'+tag,app.background,pt(7.86),
                        box(cx-13.68,12.32,27.36,27.36),alpha=40,
                        binding=ui.bind_if('Visible',ui.INT(2),code)),
                label('Press'+tag,glyph,cx-15+sign*1.6,9,30,32,17.22,color='COLOR_ORANGE',
                      binding=ui.bind_if('Visible',ui.INT(2),code))])
        for k,idx in enumerate((4,0,5)):
            x=13+100*k
            parts.extend([label('Neighbour'+str(k),' ',x,52,94,26,12,rows[idx],
                                'COLOR_ORANGE' if k==1 else look.INK),
                          ui.rect('RECT_Line'+str(k),'COLOR_ORANGE' if k==1 else look.INK,
                                  lp=box(x,79,94,2),alpha=100 if k==1 else 16)])
        captions=['Retrieve vehicle','Take or replace photo','Restore photo','Vehicle details']
        for i,row in enumerate(actions[1:]):
            gate={0:(ns['ready'],1),1:(ns['advance'],2),2:(ns['personal'],1)}.get(i)
            def contents(hot=False,off=False):
                suffix=str(i)+('Hot' if hot else 'Off' if off else '')
                ink=look.BG if hot else look.GRAY if off else look.INK
                if i==3:
                    icon=[ui.rect('RECT_List'+suffix+str(k)+str(j),ink if hot or off else 'COLOR_ORANGE',
                          pt(1),box(24+5*j,15+k*6,12 if j else 2,1.8)) for k in range(3) for j in range(2)]
                else:
                    icon=[img('Action'+suffix,tex['Action'+str(i)],box(22,12,21,21),
                            tint=look.BG if hot else look.GRAY if off else None)]
                return [*icon,
                        label('Action'+suffix,captions[i],53,0,219,45,15,color=ink,align='LEFT'),
                        label('Next'+suffix,'›',280,0,18,45,20,color=ink)]
            parts=kid(row,'Children')[3]
            parts[:]=[plum('Row'+str(i),ui.FILL()),
                ui.rect('RECT_Sep',look.INK,lp=box(10,44,300,1),alpha=16),
                *contents()]
            if gate:
                parts.append(ui.panel('PAN_Off'+str(i),[plum('Off'+str(i),box(0,0,320,44)),*contents(off=True)],
                                      ui.FILL(),binding=ui.shown_if(gate,off=True)))
            active=ui.panel('PAN_Active'+str(i),[pill('Hot'+str(i),10,0,300,45),
                            *contents(hot=True)],ui.FILL(),binding=ui.shown_if(gate) if gate else None)
            if gate:
                # The inactive row must also indicate focus.
                active=ui.panel('PAN_Gates'+str(i),[active,
                    ui.rect('RECT_OffFocus'+str(i),'COLOR_ORANGE',pt(22),box(10,0,300,45),
                            alpha=22,binding=ui.shown_if(gate,off=True))],ui.FILL())
            parts.append(ui.panel('PAN_Focus'+str(i),[active],ui.FILL(),binding=ui.focus_binding()))
        def button(key,x,title):
            return [ui.rect('RECT_Ring'+key,look.INK,pt(7),box(x,24,13,13)),
                    ui.rect('RECT_Core'+key,app.background,pt(6),box(x+1.3,25.3,10.4,10.4)),
                    label(key,title,x+17,18,78,24,12,align='LEFT')]
        def triangle():
            # The phone font has no triangle. Overlap one-pixel strokes at both slopes.
            return [ui.rect('RECT_TriBase','COLOR_YELLOW',pt(.6),box(216,35,14,1.5))]+[
                ui.rect('RECT_Tri'+str(i)+str(j),'COLOR_YELLOW',pt(.6),
                        box(222.2+j*i*.52,24+i,1.65,1.8))
                for i in range(12) for j in (-1,1)]
        ns['footer361']=lambda:ui.panel('PAN_Details',[plum('Footer',ui.FILL()),
            label('Status',' ',4,3,312,21,12,ns['status']),
            label('Cross','X',23,18,14,24,13),label('Select','Select',41,18,78,24,12,align='LEFT'),
            *button('Back',121,'Back'),*triangle(),label('Refresh','Refresh',234,18,76,24,12,color='COLOR_YELLOW',align='LEFT')],ui.LP(w=864,h=118,m=(0,1418,0,0)))
        return ui.stack('STACK_Live',[frame,group],ui.LP(),padding=0)
    ns['dress']=dress
    def number(key,x,y,w,h,size,field,alpha=None):
        # Warm tint via the phone palette. The offset reinforces the heavier face.
        def layer(suffix,dx,color):
            return ui.label('TXT_'+key+suffix,' ',style='WIDGET_HEADER_TEXT',
                lp=box(x+dx,y,w,h),size=pt(size),fit=True,halign='RIGHT',
                binding=ui.bind_text(field),color=color)
        if key.startswith('Value'):
            return [layer('',0,look.INK),layer('Bold',-.4,look.INK)]
        tint=layer('Warm',-.4,'COLOR_YELLOW')
        tint[3].append(['A','Alpha',0x10,struct.pack('<q',alpha)])
        return [layer('',0,'COLOR_ORANGE'),tint]
    def details():
        y0=300
        def at(y):return y-y0
        nodes=[plum('Specs',ui.FILL()),
               label('Classes',' ',10,at(300),300,23,11,ns['meta368'],'COLOR_ORANGE'),
               label('L1','L1',14,at(322),26,34,11,color='COLOR_ORANGE'),
               label('R1','R1',280,at(322),26,34,11,color='COLOR_ORANGE'),
               # Darken the plum background independently of the phone's purple palette.
               ui.rect('RECT_Sections',look.BG,pt(17.5),box(51,at(322),218,35),alpha=19)]
        for left in (True,False):
            tag='Specs' if left else 'Stats'
            controls=[img('SpecPill' if left else 'StatsPill',tex['SpecPill'],box(54 if left else 160,at(325.5),106,28)),
                      label(tag+'TabA','Specs',54,at(325.5),106,28,12.5,color=look.BG if left else look.INK),
                      label(tag+'TabB','My stats',160,at(325.5),106,28,12.5,color=look.INK if left else look.BG)]
            nodes.append(ui.panel('PAN_Rail'+tag,controls,ui.FILL(),
                binding=ui.bind_if('Visible',ns['advance'],10,'LESS' if left else 'GREATER_EQUAL')))
        rows=ns['rows']
        fields=rows[1:]+[ns['status']]
        nodes.append(ui.panel('PAN_Stats',[img('StatsSun',tex['Sun'],box(140,at(397),40,40)),
            label('Waiting',' ',16,at(442),288,24,14,rows[1]),
            label('Pulse',' ',16,at(464),288,24,21,rows[2],'COLOR_ORANGE')],
                              ui.FILL(),binding=ui.bind_if('Visible',ns['advance'],10)))
        for i in range(3):
            y=at(365+i*51)
            key=str(i)
            caption=label('Kind'+key,' ',30,y,107,44,13,fields[2*i],look.INK,'LEFT')
            caption[3].append(['A','Alpha',0x10,struct.pack('<q',81)])
            record=[img('Record'+key,ns['record_bg'],box(17,y,286,44)),
                    caption,*number('Value'+key,138,y,152,44,19,fields[2*i+1])]
            nodes.append(ui.panel('PAN_Record'+key,record,ui.FILL(),
                         binding=ui.bind_if('Visible',ns['advance'],10+i,'GREATER')))
        meters=[img('Gauges',tex['Gauges'],box(128,at(350),154,148))]
        for i,title in enumerate(('Speed','Acceleration','Road handling','Off-road handling','Strength')):
            y=at(350+(16+i*24)*148/128-14)
            meters.extend([label('Metric'+str(i),title,16,y,110,28,12.5,align='LEFT'),
                *number('Score'+str(i),281,y,24,28,12.5,(rows[2:]+[ns['status']])[i],62)])
        nodes.append(ui.panel('PAN_Ratings',meters,ui.FILL(),binding=ui.bind_if('Visible',ns['advance'],8,'LESS')))
        for stage,y in ((6,498),(8,362)):
            nodes.append(ui.panel('PAN_Shop'+str(stage),[
                ui.rect('RECT_ShopLine'+str(stage),'COLOR_ORANGE',lp=box(16,at(y),288,1),alpha=24),
                label('Mod'+str(stage),'Mod shop',16,at(y),103,36,12.5,align='LEFT'),
                label('Workshop'+str(stage),' ',119,at(y),185,36,12.5,rows[1],'COLOR_YELLOW','RIGHT')],
                ui.FILL(),binding=ui.bind_if('Visible',ns['advance'],stage)))
        nodes.extend([ui.rect('RECT_SpecLine',look.INK,lp=box(14,at(534),292,1),alpha=18),
                      label('Prev','‹  Previous',10,at(536),99,30,11.5),
                      ui.rect('RECT_BackRing',look.INK,pt(7),box(136,at(545),13,13)),
                      ui.rect('RECT_BackCore',app.background,pt(6),box(137.3,at(546.3),10.4,10.4)),
                      label('Return','Back',153,at(536),48,30,11.5,align='LEFT'),
                      label('Next','Next  ›',211,at(536),99,30,11.5,color='COLOR_YELLOW')])
        return ui.panel('PAN_Specs',nodes,box(0,y0,320,569-y0),binding=ui.bind_if('Visible',ns['advance'],5,'GREATER'))
    ns['details368']=details
