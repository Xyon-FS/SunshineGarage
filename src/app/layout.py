import sys
sys.path.insert(0,'../local/FruitBasket/sdk/layout')
from phonekit import App, look, ui
from phonekit.look import pt
from phonekit.game import beh, behaviors, joaat


class GarageApp(App):
    def _page_trees(self,pl):
        # Build the SDK's PAGE_TAB control, but keep APP_TABS zero. The
        # layout only has one page and L1/R1 must never call vpage_set.
        assert self.single and not self.tab_hotkey
        self.tab_hotkey=3
        try:
            trees=super()._page_trees(pl)
        finally:
            self.tab_hotkey=False
        assert joaat('page_tab')==0x9f0f1650 and joaat('next')==0x4bcd2941
        assert len(trees)==1 and len(textures)==271
        import copy
        from phonekit.game import replace_op
        screen=trees[0][2][0]
        links=ui.kid(ui.kid(screen,'BindingSet'),'LinkRequests')[3]
        path='BehaviorSet.Behaviors.back.Enabled'
        idx,=[i for i,v in enumerate(links) if ui.text(ui.kid(ui.kid(v,'MemberPath'),'Path'))==path]
        links[idx]=ui.bool_link(path,advance,3,'LESS')
        cancel=copy.deepcopy(beh(screen,'back'))
        ui.set_text(ui.kid(cancel,'Name'),'restoreBack')
        replace_op(cancel,ui.S('ScriptEventOp',ui.V('EventChannel','CELLPHONE'),
                   ui.V('HashParameter',ui.event('MG_RESTORE_BACK'))))
        ui.kid(ui.kid(screen,'BehaviorSet'),'Behaviors')[3].append(cancel)
        links.append(ui.bool_link('BehaviorSet.Behaviors.restoreBack.Enabled',advance,3))
        # Circle exits normally in the garage and during loading (4,5).
        # Only the panel-level command runs during restoration or details.
        from phonekit.game import named, set_bool
        def hotkey368(template,name,stage,op=None):
            hot=copy.deepcopy(beh(screen,template))
            ui.set_text(ui.kid(hot,'Name'),name)
            behaviors(screen)[3].append(hot)
            links.append(ui.bool_link('BehaviorSet.Behaviors.'+name+'.Enabled',advance,stage,op))
            return hot
        for stage in (4,5):
            hotkey368('back','busyBack'+str(stage),stage)
        hotkey368('restoreBack','detailsBack',6,'GREATER_EQUAL')
        refresh=hotkey368('restoreBack','refresh',3,'LESS')
        ui.set_text(ui.kid(refresh,'Message'),'rage__fwuiInputMessageToggle')
        ui.set_text(ui.kid(refresh,'HintText'),'SM_VIEW')
        set_bool(refresh,'HintVisible',False)
        ui.set_text(ui.kid(ui.kid(refresh,'ScriptEventOp'),'HashParameter'),'UPDATE')
        # Detach all other actions from focus while retaining horizontal input
        # on the currently selected fourth row under the passive details panel.
        for key in ('ROW_Scooter','ROW_Camera','ROW_Restore'):
            node=named([screen],key)
            ui.kid(ui.kid(node,'BindingSet'),'LinkRequests')[3].append(
                ui.bool_link('Visible',advance,6,'LESS'))
        entry=beh(named([screen],'ROW_Update'),'selectable')
        ui.set_text(ui.kid(ui.kid(entry,'ScriptEventOp'),'HashParameter'),ui.event('DETAILS'))
        assert ui.EVENTS.index('DETAILS')==29 and ui.EVENTS.index('UPDATE')==8
        ui.kid(screen,'Children')[3].append(footer361())
        ui.kid(screen,'Children')[3].append(details368())
        ui.kid(screen,'Children')[3].append(restore_panel())
        for stage,caption in [(4,'Refreshing list...'),(5,'Saving photo...')]:
            overlay=cover(stage,caption)
            overlay[3].append(ui.bind_if('Visible',advance,stage))
            ui.kid(screen,'Children')[3].append(overlay)
        layer=cover(False)
        layer[3].append(ui.bind_if('Visible',slot,len(textures)+1,'GREATER'))
        ui.kid(trees[0][2][0],'Children')[3].append(layer)
        size_header(screen)
        # Literal INT(0) paths in constant bindings would reserve a seventh slot.
        from phonekit.app import find
        for path in find(trees[0][2],lambda n:n[1]=='Path'):
            if ui.text(path)==ui.INT(0):
                ui.set_text(path,choice)
        return trees

app=GarageApp(name='Sunshine',slug='garagename',version='1.49',game='01.002.001',
        requires=[('Version verified','Waiting for GTA VI version check')],
        author='Sunshine',icon='Icon.png',glyph='APP_ICON_AI_ASSISTANT_SMALL',
        description='Delivery quote',**look.app_args())
look.use(app,{0:'Sunshine'})
app.reserve_int(2)  # MG165 review panel
choice=app.int('choice',max=16912)
ready=app.int('ready',max=1)
advance=app.int('advance',max=13)
status,counter=[app.text(k) for k in ('status','counter')]
rows=[app.text('r'+str(i)) for i in range(6)]
meta368=app.text('meta368')
icon='mg_scooter_dv7ebh9'
assert joaat(icon)==0xbb08193c and joaat('mg149_begin')==0x68446196

from PIL import Image
textures=open('../garage-auto112/build/textures.txt').read().splitlines()
picture=app.picture(Image.new('RGBA',(256,256),'#18202e'),256,tex='radio_mudclub',slot='archive')
picture_right=app.picture(Image.new('RGBA',(256,256),'#18202e'),256,tex='audio_mix_vyb_01',slot='archive_right')
personal=app.int('personal',max=6)
slot=app.int('slot',max=len(textures)+4)
from sunshine369 import paint,size_header,record_surface
paint(app,globals())
thumb=app.picture(Image.new('RGBA',(128,128),'#18202e'),128,tex='vehicle_underglow_off',slot='thumb')
# Dedicated runtime has no shared credits page. Append after the fixed photo slots.
record_bg=app.picture(record_surface(),128,tex='vehicle_anchor_off')
thumb_b=app.picture(Image.new('RGBA',(128,128),'#18202e'),128,tex='vehicle_anchor',slot='thumb_b')
thumb_c=app.picture(Image.new('RGBA',(128,128),'#18202e'),128,tex='vehicle_suspension',slot='thumb_c')
def camera():
    row=look.cell('ROW_Camera','Take or replace photo',h=pt(45),ev='CAMERA',enabled=(advance,2))
    sel=beh(row,'selectable')
    sel[3]=ui.selectable('LaunchFocusedApp')[3]
    behaviors(row)[3].append(ui.ITEM('uiFocusedScriptEventBehavior',
        ui.V('Name','focusEvent'),ui.V('EventChannel','CELLPHONE'),ui.V('HashParameter','CAMERA')))
    behaviors(row)[3].insert(-1,ui.ITEM('uiFocusedScriptEventBehavior',
        ui.V('Name','garageCameraRow'),ui.V('EventChannel','CELLPHONE'),ui.V('HashParameter','MG_CAMERA_ROW')))
    return row

@app.screen
def home():
    for event in ('VERIFY','READ_IDS','MG_GARAGE_FOCUS'):
        ui.event(event)
    def line(key,field,size):
        return ui.label(key,' ',lp=ui.CENTER(pt(288),pt(size+12)),size=pt(size),
                        halign='CENTER',color=look.INK,fit=True,binding=ui.bind_text(field))
    link=ui.icon_map(slot,['APP_ICON_AI_ASSISTANT_SMALL']+textures,first=1)

    image=ui.image('IMG_Catalog','APP_ICON_AI_ASSISTANT_SMALL',ui.CENTER(972,486),
                   color=look.INK,binding=ui.S('BindingSet',ui.S('LinkRequests',link)))
    def layer(key,value,child):
        return ui.panel(key,[child],ui.FILL(),binding=ui.S('BindingSet',ui.S('LinkRequests',ui.bool_link('Visible',personal,value,'GREATER' if value==0 else None))))
    private=ui.panel('PAN_Pair',[
        ui.image('IMG_Personal',picture,ui.LP(w=432,h=486,ha='HALIGN_LEFT'),fill=True),
        ui.image('IMG_PersonalRight',picture_right,ui.LP(w=432,h=486,ha='HALIGN_LEFT',m=(432,0,0,0)),fill=True)
    ],ui.FILL(),binding=ui.S('BindingSet',ui.S('LinkRequests',
        ui.bool_link('Visible',personal,4,'LESS'))))
    frame=ui.panel('PAN_Image',[ui.rect('RECT_Image',color=look.CELL,lp=ui.FILL()),
        ui.panel('PAN_Catalog',[image],ui.FILL()),
        layer('PAN_Personal',0,private),
        layer('PAN_Thumb',4,ui.image('IMG_Thumb',thumb,ui.FILL(),fill=True)),
        layer('PAN_ThumbB',5,ui.image('IMG_ThumbB',thumb_b,ui.FILL(),fill=True)),
        layer('PAN_ThumbC',6,ui.image('IMG_ThumbC',thumb_c,ui.FILL(),fill=True)),
        layer('PAN_WaitPhoto',2,ui.image('IMG_WaitPhoto',waiting_texture,ui.FILL(),fill=True))],ui.LP(w=864,h=486))
    launch=look.cell('ROW_Scooter','Retrieve vehicle',ev='PROBE',h=pt(45),enabled=(ready,1))
    # A disabled selectable still emits the grid focus event when reached.
    links=ui.kid(launch,'BindingSet')
    # Keep the action in place when the current vehicle is active.
    from phonekit.game import flowop,replace_op
    replace_op(beh(launch,'selectable'),flowop('mg257_quote'))
    behaviors(launch)[3].append(ui.ITEM('uiFocusedScriptEventBehavior',
        ui.V('Name','garageQuoteRow'),ui.V('EventChannel','CELLPHONE'),ui.V('HashParameter','MG_QUOTE_ROW')))
    behaviors(launch)[3].append(ui.ITEM('uiFocusedScriptEventBehavior',
        ui.V('Name','focusEvent'),ui.V('EventChannel','CELLPHONE'),ui.V('HashParameter',icon)))
    ui.event('NEXT')
    ui.event('PREV')
    ui.event('MG149_BEGIN')
    selector=ui.panel('ROW_Choose',[],ui.LP(h=pt(92)))
    ui.event('MG149_END')  # Reserve legacy event number without a selectable row.
    actions=[selector,launch,
             look.cell('ROW_Update','Refresh list',ev='UPDATE',h=pt(45))]
    actions.append(look.cell('ROW_Restore','Restore catalog photo',ev='RESTORE',
                             h=pt(45),enabled=(personal,1)))

    for event in ('CAMERA','LAUNCHFOCUSEDAPP','EXIT','SHOT','ARCHIVE','COPY','TRACE','LOAD','MATCH','READ','GARAGE','CAR','AUDIT'):
        ui.event(event)
    ui.event('MG_IDLE_CANCEL')
    ui.event('MG_CAMERA_ROW')
    ui.event('MG_QUOTE_ROW')
    for row in actions[2:]:
        behaviors(row)[3].append(ui.ITEM('uiFocusedScriptEventBehavior',
            ui.V('Name','focusEvent'),ui.V('EventChannel','CELLPHONE'),ui.V('HashParameter','MG_IDLE_CANCEL')))
    # Only move inside this group. No focus takeover or automatic activation.
    # MG165 accepts launch only at child 2. Keep the original top separator.
    # Keep launch at child 2. Use the existing SDK camera focus and action.
    selector,quote,refresh,restore=actions
    actions=[selector,quote,camera(),restore,refresh]
    ui.event('TAKE_PHOTO')
    ui.event('OPEN_GALLERY')
    for action in actions[1:]:
        behaviors(action)[3].append(ui.adjustable('NEXT'))
    group=look.group('Actions',actions)
    focus,binding=ui.set_focus(2)
    behaviors(group)[3].append(focus)
    group[3].append(ui.bind_map('BehaviorSet.Behaviors.setFocus.FocusIndex',advance,{1:2},2))
    return dress(frame,group,actions)

if __name__=='__main__': app.main()
