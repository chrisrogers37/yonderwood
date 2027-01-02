"""Scripted walks. All motion and interactions run through the controller.
Fixture starts are kept separate from complete traversals."""
import json
from pathlib import Path
from build import PROJECT
from probe import check
from place_sound_walk import place_sound_walk, place_sound_mix, place_sound_controls
from interaction_ids import Aim
from village_walk import village_kit, village_cost
from menu_walk import menu_point, menu_walk
from math import dist
from chamomile_walks import chamomile, herb_details, installed_chamomile
from living_garden_walks import living_garden, garden_return, installed_garden
from garden_binding_walk import garden_binding_walk
from living_kitchen_walks import living_kitchen, installed_kitchen
from kitchen_choice_walk import kitchen_choices
from hand_walks import hands_stress
from spoon_walk import spoon_angles
from landscape_walk import landscape_views
from medieval_walk import medieval_views
from footing_walk import footing_walk, installed_footing, footing_jump
from world_reacts_walk import world_reacts_walk, installed_reacts
from bend_walk import bend_walk
from climate_walk import climate_walk
from forecast_walk import forecast_walk
from climate_crossing_walk import climate_crossing
from settlement_walk import settlement_walk, settlement_reverse
from river_walk import readable_river
from nearby_walk import nearby_walk
from place_walk import place_walk
from check_catalog import catalog
from free_hand_walk import free_hand_walk, installed_pail
from portable_walk import portable_walk
from distant_walk import distant_walk, installed_distant
from resident_walks import resident_walk, installed_residents
from weight_walks import weight_walk
from offer_walk import offer_walk
from placement_walks import placement_walk
from contact_walks import contact_walk
from homestead_motion import homestead_motion
from village_walks import village_views, village_motion
from homestead_walks import homestead_walk, homestead_details, homestead_views
from storm_walk import storm_walk
from weather_walk import weather_views, weather_motion
from valley_weather_walk import valley_weather_views, valley_weather_motion
from road_walks import installed_road, road_walk, travel_pace
from pasture_walks import pasture_stay, pasture_controls, installed_pasture

DATA=json.loads((PROJECT/'Content/Tuning/farm.json').read_text())
LINES=json.loads((PROJECT/'Content/Tuning/trails.json').read_text())
def weight_walk_60():
    return weight_walk(60)

def weight_walk_120():
    return weight_walk(120)

def footing_jump_60():
    return footing_jump(60)

def footing_jump_120():
    return footing_jump(120)

def pixel(u,v):
    return round((512-v)*15.625),round((u-768)*15.625)
TRAILS={key:list(map(lambda uv:pixel(*uv),points)) for key,points in LINES.items()}
TRAILS['toLake'][1:5]=[(-583,-2720),(-570,-2420),(-543,-2016),(-471,-1580)]
SHELF=DATA['shelf']
PLACE=DATA['places']
STEP=DATA['steps']
ANIMAL=DATA['stray']
GATE=DATA['gate']
BERRY=DATA['berry']

class Walk:
    def __init__(self):
        self.steps=[]
        self.expected={}
        self.index=-1
    def do(self,*a):
        self.steps.append(' '.join(str(s) for s in a))
        return self
    def go(self,x,y,r=10):return self.do('go',x,y,r)
    def at(self,x,y):return self.do('fixture',x,y)
    def route(self,name):
        path=TRAILS[name.lstrip('-')]
        for p in (path[::-1] if name.startswith('-') else path):self.go(*p,23)
        return self
    def wait(self,s=.28):return self.do('wait',s)
    def look(self,h,t=-8):return self.do('look',h,t).wait(.18)
    def aim(self,p):return self.do('aim',*p).wait(.2)
    def down(self,k):return self.do('down',k)
    def up(self,k):return self.do('up',k)
    def key(self,k='E',hold=.055):return self.down(k).wait(hold).up(k).wait(.055)
    def mark(self,name,snap=False,**values):
        if name in self.expected:raise ValueError(name)
        self.expected[name]=values
        return self.do('shot' if snap else 'record',name)
    def shot(self,name,**kw):return self.mark(name,True,**kw)
    def text(self):return '\n'.join(self.steps)
    def option(self,index,key='Right',count=1):
        rows=25
        if type(index) is not int or not 0<=index<rows:
            raise ValueError(f"menu row must be an integer from 0 to {rows-1}")
        if self.index<0:
            self.key('Escape')
            self.index=0
        down=(index-self.index)%rows
        up=rows-down
        for _ in range(min(down,up)):
            self.key('Down' if down<=up else 'Up')
        self.index=index
        for _ in range(count):self.key(key)
        if key=='Enter' and index in (0,23):self.index=-1
        return self
    def close(self):
        if self.index>=0:self.key('Escape')
        self.index=-1
        return self
    def reset(self):return self.option(23,'Enter').wait(.3)
    def enter(self):return self.go(-328,-2984)
    def shelf(self):
        return self.go(-300,-2920).go(-300,-2648).aim(SHELF)
    def take(self):return self.shelf().key().wait(.87)
    def table(self,slot):return self.go(-300,-2890).go(PLACE[slot][0],-2850).aim(PLACE[slot])
    def set(self,slot):return self.table(slot).key().wait(.62)
    def leave(self):
        return self.go(-300,-2902).go(-328,-2984).go(*STEP)
    def invitation(self,first=0):
        return self.enter().take().set(first).wait(.25).take().set(1-first)
    def validate(self,states,report):
        errors=[]
        for key,want in self.expected.items():
            actual=states[key]
            if actual['blocked']:errors.append(f"{key} had {actual['blocked']} obstructed move(s)")
            for k,v in want.items():
                found=actual[k]
                if isinstance(v,tuple):ok=v[0]<=found<=v[1]
                elif isinstance(v,float):ok=abs(v-found)<.002
                else:ok=(found==v)
                if not ok: errors.append(f"{key}.{k} expected {v}, saw {found}")
            report['checks'].append(key)
        check(not errors,' / '.join(dict.fromkeys(errors))[:1800])

def first():
    w=Walk()
    w.wait(1).shot('step',inside=False,invites=0,water=0,berries=0,sheep='grazing')
    w.look(0).shot('door').enter().look(0,-10).shot('welcome',inside=True)
    w.shelf().shot('shelf',target=Aim.Shelf).key().wait(.87).shot('carrying',carried=True)
    w.table(0).shot('near',target=Aim.Near).key().wait(.79).shot('one',invites=0,woman='mending')
    w.take().table(1).shot('far',target=Aim.Far).key().wait(.62).mark('invite',invites=1)
    w.look(-130,-12).shot('glance',woman='glance').wait(1).shot('stitch')
    # Allow for seating even when the walk back from the table is short.
    w.go(-291,-2984).look(-10,-11).wait(2).shot('crossing').wait(7.5).shot('supper',woman='seated',seatings=1,seated_s=(8,12))
    w.go(-227,-2956).aim([83,-2750,134]).shot('across',woman='seated',seatings=1)
    w.go(-332,-2984).go(*STEP).look(180,-8).shot('outside',crossings=2)
    w.option(1,'Right').shot('options').close().reset().mark('fresh',inside=False,invites=0)
    return w

def lake():
    w=Walk().key('R').mark('depart',jog=True)
    w.route('toLake').look(65,-22).shot('shore',target=Aim.Lake,water=0)
    w.key('E',.76).shot('interrupted',water=0).wait(.7).mark('empty',fill_level=0)
    w.down('E').wait(.79).shot('dipping').wait(1.1).up('E').wait(.4).shot('full',water=1,fill_level=1)
    w.key('E').mark('duplicate',water=1)
    w.route('-toLake').look(0).key('Q').shot('back',water=1,crossings=0,invites=0)
    return w

def west():
    w=Walk().key('R').route('-cut')
    for p in TRAILS['west'][::-1][1:]:
        if p[0]>1980:break
        w.go(*p,19)
    w.go(BERRY[0]-106,BERRY[1]).look(0,-30).shot('bush',target=Aim.Berries)
    w.key('E').wait(.8).shot('basket',berries=1).key('E').mark('once',berries=1)
    w.go(2460,-8800).go(2703,-8969)
    for p in TRAILS['west'][:10][::-1]:w.go(*p,22)
    w.route('viewpoint').look(146,-10).shot('lookout').route('-viewpoint').route('-highTrail').look(63,-18).shot('east')
    return w

def bridge():
    w=Walk().key('R').route('-home').go(-4250,-937).go(-4810,-1016)
    w.look(-180,-9).shot('span').go(-5910,-1016).look(20,2).shot('uphill',notice=False)
    w.go(-7120,-647).look(180).shot('road',notice=False)
    w.go(-5870,-1016).go(-4800,-1016).go(-3594,-766).route('home').look(180).shot('clear',notice=False,invites=0)
    return w

FRESH=dict(inside=False,invites=0,seatings=0,bowl_a=0,bowl_b=0,water=0,berries=0,
           sheep='grazing',woman='mending',crossings=0,carried=False)
SEATED=dict(woman='seated',invites=1,seatings=1)
ALL=dict(water=1,berries=1,sheep='settled')

def path(w,points):
    for p in points:w.go(*p,17)
    return w

TO_STRAY=[*TRAILS['cut'][::-1][:5],(-2230,-3530),(-2720,-3940),(-3100,-4290),(-3340,-4290)]
TO_GATE=[*TRAILS['toLake'][:11],(-920,-215),(-445,-215)]
TO_FRUIT=[*TRAILS['cut'][::-1],*TRAILS['west'][::-1][1:19],(BERRY[0]-106,BERRY[1])]

def collect(w):
    return path(w,TO_FRUIT).look(0,-30).key().wait(.75).mark('picked',berries=1)

def flock(w):
    path(w,TO_STRAY).look(-104,-25).wait(.45).shot('lamb',sheep='following')
    return path(w,TO_STRAY[::-1]).wait(1).mark('at_step',sheep='following')

def pen(w):
    return path(w,TO_GATE).wait(3).look(0,-20).shot('inside_gate',sheep='settled')

def sheep():
    w=Walk().key('R')
    path(w,TO_STRAY).wait(.8).look(-104,-22).shot('found',sheep='following')
    w.down('LeftShift')
    path(w,TO_STRAY[::-1]).up('LeftShift').wait(.3).mark('apart',sheep='lost')
    path(w,TO_STRAY).wait(.55).mark('together',sheep='following')
    path(w,TO_STRAY[::-1][:5])
    path(w,TO_FRUIT[4:]).wait(.8).look(0,-30).key().wait(.7).shot('fruit_stop',sheep='following',berries=1)
    path(w,TO_FRUIT[::-1])
    pen(w).mark('done',water=0,berries=1,invites=0)
    return w

def mixed():
    w=Walk().enter().take().set(0).leave().key('R').shot('one_outside',bowl_a=2,bowl_b=0,invites=0)
    w.route('toLake').look(65,-22).key('E',1.93).mark('drawn',water=1).route('-toLake')
    collect(w)
    path(w,TO_FRUIT[::-1])
    flock(w).enter().look(-115,-14).shot('back_inside',bowl_a=2,bowl_b=0,woman='mending',sheep='waiting',water=1,berries=1)
    w.take().set(1).look(-130,-14).wait(1).shot('invited',invites=1,sheep='waiting')
    w.leave().wait(1).mark('reunited',sheep='following')
    pen(w)
    path(w,TO_GATE[::-1]).enter().look(27,-12).shot('both',**ALL,**SEATED,bowl_a=2,bowl_b=3)
    w.go(*STEP).key('Q').key('Enter').look(180,-27).shot('home',**ALL,**SEATED,crossings=6)
    return w.reset().shot('new_evening',**FRESH)

def reverse():
    w=Walk().key('R')
    pen(flock(w))
    path(w,TO_GATE[::-1])
    collect(w)
    path(w,TO_FRUIT[::-1]).route('toLake').look(65,-22).key('E',1.94).shot('last',**ALL)
    return w.route('-toLake').look(0,-23).key('Q').shot('returned',**ALL,invites=0,crossings=0)

def supper():
    w=Walk().enter().aim(SHELF).key().mark('too_far',carried=False,invites=0)
    w.take().key().wait(.8).mark('put_back',bowl_a=0,bowl_b=0)
    w.take().set(1).shot('far_first',bowl_a=3,bowl_b=0,invites=0,woman='mending')
    w.take().table(1).mark('occupied',target=Aim.Occupied).key().mark('busy',bowl_a=3,bowl_b=1,invites=0)
    w.do('pointer',.5,.5).key('LeftMouseButton').mark('still_busy',target=Aim.Occupied,bowl_a=3,bowl_b=1,invites=0)
    w.leave().shot('hands_free',bowl_a=3,bowl_b=0,carried=False,invites=0)
    w.enter().take().set(0).key().mark('one_invite',bowl_a=3,bowl_b=2,invites=1)
    # The faster walk brings us back before Etta has put down her sewing.
    w.leave().mark('away',inside=False,invites=1).enter().look(-21,-15).wait(2.35).shot('in_progress',woman='walking')
    w.go(*STEP).wait(10).enter().look(30,-10).shot('still_set',**SEATED,seated_s=(8,12),bowl_a=3,bowl_b=2)
    return w.table(0).key().table(1).key().mark('no_repeat',**SEATED,bowl_a=3,bowl_b=2)

def interruptions():
    w=Walk().invitation().go(84,-2895).look(-137,-11).wait(9).shot('obstacle',woman='blocked',invites=1,seatings=0)
    w.go(-210,-2940).look(28,-7).wait(6).shot('resumed',**SEATED)
    w.reset().invitation(1).wait(5).mark('walking',woman='walking')
    return w.reset().wait(13).shot('no_callback',**FRESH)

def quiet():
    w=Walk().mark('ready',**FRESH).key('R').route('toLake').look(65,-20).shot('daylight',target=Aim.Lake)
    w.option(4,'Right',3).option(4,'Enter').option(18,'Left',8).close().key('H')
    w.shot('night',clock=(21,21.1),volume=0,hud=False,preview=-1)
    w.route('-toLake').look(0,-2).shot('beacon',**FRESH,hud=False,volume=0)
    w.invitation(1).look(-112,-12).wait(.16).shot('firelight',woman='glance',hud=False,volume=0)
    w.go(-300,-2984).look(35,-11).wait(11).shot('night_supper',**SEATED,hud=False,volume=0,seated_s=(8,12))
    return w.option(22,'Enter').close().reset().mark('after',**FRESH,hud=True,volume=.76)

def outskirts():
    w=Walk().at(-14970,-647).look(180).down('W').wait(5.2).up('W')
    w.shot('stop',x=(-15535,-15470),notice=True).key('S',1).mark('returning',x=(-15214,-15198))
    w.at(2125,5734).look(90,-35).down('W').wait(4).up('W').shot('depth_limit',depth=(36,39),target=Aim.Lake)
    w.key('S',1).down('E').wait(.65).shot('wading',depth=(5,37),water=0,doing=Aim.Lake)
    w.look(-90,14).up('E').wait(.6).mark('interrupted',water=0,fill_level=0)
    w.look(90,-32).key('E',2).shot('held',water=1,fill_level=1)
    w.at(BERRY[0]-195,BERRY[1]).look(0,-25).key().wait(.65).mark('outofreach',target=Aim.NONE,berries=0)
    w.go(BERRY[0]-106,BERRY[1]).look(0,-30).key().look(180).wait(.7).mark('turned',berries=0)
    return w.look(0,-30).key().key().key().wait(.6).shot('single',berries=1,water=1,harvested=True,can_full=True)

def movement():
    w=Walk().mark('start',pace=328,rate=12,stamina=1)
    w.down('Up').wait(1).up('Up').mark('walk',distance=(327,329),stamina=1)
    w.down('C').wait(.6).shot('crouch',stance=(105,109)).up('C').key('SpaceBar').wait(.16).mark('jump',jump=(28,53))
    w.wait(1).mark('land',jump=0).key('R').key('W',1).mark('run',stamina=1,distance=(779,781))
    w.option(1,'Right',2).option(2,'Right').close().reset().key('W',1).mark('adjusted',distance=(367,369),pace=368,rate=15)
    w.option(10,'Right',8).option(11,'Left',2).close().reset()
    w.down('LeftShift').down('W').wait(1).mark('fast',sprinting=True,distance=(629,631),drain=.30,recovery=.16,stamina=(.66,.73))
    # Return along the path before the boulder. Pushing on rock stops exertion.
    w.wait(1).up('W').down('S').wait(1.48).mark('spent',exhausted=True).up('S').up('LeftShift')
    w.option(9).close().down('LeftShift').down('Up').wait(.28).mark('again',stamina_on=False,sprinting=True)
    w.wait(1.1).up('Up').down('Down').wait(1.15).up('Down').down('Up').wait(1.1).mark('sustained',sprinting=True,stamina_on=False)
    w.up('LeftShift').up('Up').option(9).close().wait(3.5).mark('breathing',exhausted=False,stamina=(.48,.74))
    return w.option(22,'Enter').close().reset().mark('default',**FRESH,drain=.14,recovery=.2,pace=328,rate=12)

def options():
    w=Walk().option(3).shot('preview',preview=0,clock=(16.7,16.8)).close().wait(.8).shot('midnight',preview=0,clock=(16.7,16.8))
    w.option(3,'Left').option(5).close().key('M').shot('sketch',sketch=True,navigation=True,preview=-1).key('M')
    w.option(6,'Left').option(7).option(8,'Right',2).close().at(2125,5734).look(65,-22)
    w.shot('unaided',target=Aim.Lake,assistant=0,fill_time=1.9,pick_time=.72).down('E').wait(1.72).mark('long_fill',water=0,doing=Aim.Lake)
    w.wait(.4).up('E').mark('filled',water=1).option(6,'Right',2).close()
    w.at(BERRY[0]-106,BERRY[1]).look(0,-30).shot('assisted',target=Aim.Berries,assistant=2)
    w.option(13).option(14).option(15).option(16).close().shot('plain',target=Aim.Berries,energy_overlay=False,prompts=False,highlight=False,road_overlay=False)
    w.key('H').key('H').mark('restored',hud=True,prompts=False,highlight=False,road_overlay=False,energy_overlay=False)
    w.option(21,'Enter').key('F').close().key().wait(.8).mark('rebound',use_key='F',berries=0)
    w.key('F').wait(.39).mark('reaching',doing=Aim.Berries,berries=0).wait(.5).shot('got_it',berries=1)
    w.option(17,'Left',6).close().wait(1).mark('ambient',interval=0,volume=.76,song_left=0)
    w.option(17).close().wait(15.6).mark('music',volume=.76,interval=.25,song_left=(20,24),songs=(1,3))
    return w.option(22,'Enter').close().reset().mark('defaults',**FRESH,assistant=1,prompts=True,interval=1.5,volume=.76,use_key='E',navigation=False)

def window():
    # Match the normal window request and record the actual drawable size.
    # Input remains simulated. Do not treat this as a physical trackpad test.
    w=Walk().wait(2).mark('warm',**FRESH,**GARDEN_START,cursor=True,locked=False)
    near_row(w).shot('path',target=Aim.Garden,garden_row=0).key().wait(3)
    w.go(*STEP).look(0,-12).key('Escape').shot('paused',cursor=True,locked=False,menu=0)
    w.key('Escape').enter().look(-45,-12).wait(8).mark('hearth',inside=True)
    w.go(*STEP).look(180,-9).wait(12).mark('yard',inside=False,crossings=2)
    w.enter().look(-42,-10).wait(10).mark('again',inside=True,crossings=3)
    w.go(*STEP).look(180,-9).wait(12).mark('last',inside=False,crossings=4)
    fill_at_lake(w.key('R')).key('R')
    near_row(w).wait(.5).mark('pour_start',water_left=14,target=Aim.Garden)
    return w.key().wait(1.35).mark('pour_end',water_left=7,wet_0=7,watered=1,splash=False)

def performance():
    w=Walk().wait(1).mark('warmup').key('R').route('-home').go(-4250,-937).go(-4810,-1016)
    w.mark('outbound').go(-5910,-1016).look(-20,5).go(-4800,-1016).go(-3594,-766).route('home').mark('inbound')
    w.key('R').enter().mark('doorway',inside=True).take().set(0).take().set(1).mark('table',invites=1)
    return w.look(-123,-11).go(-300,-2984).look(30,-10).wait(11).mark('response',**SEATED).go(*STEP).mark('exit',inside=False)

# The first bed is in reach from the garden opening. Always approach it
# on foot in full walks. Fixtures isolate clock, targeting and input edges.
GARDEN_START=dict(bed_0='dry',bed_1='dry',bunches=0,shared=0,pours=0,watered=0,picked=0,sown=0)
ROW0=(-873,-2605,19)
ROW1=(-873,-2487,19)

def near_row(w):
    return w.go(-837,-2769).aim(ROW0)

def fill_at_lake(w):
    return w.route('toLake').look(65,-22).key('E',2).route('-toLake')

def morning(w,click=False):
    w.key('Escape')
    if click:w.do('pointer',.285,.79).key('LeftMouseButton')
    else:w.key('N')
    return w.wait(.36)

def garden():
    w=Walk().wait(.5).mark('initial',**FRESH,**GARDEN_START)
    near_row(w).shot('seedlings',target=Aim.Garden,garden_row=0).key().wait(1)
    w.mark('needs_water',plants=1,**GARDEN_START)
    w.go(*STEP).key('R')
    fill_at_lake(w).mark('lake_one',pours=2,water=1,can_full=True)
    near_row(w).key().wait(.34).shot('pour',pour_row=0,wet_0=(1,4),water_left=(10,13),can_full=False,
                                    pour_animation=(.40,.91),watered=0,bed_0='dry',bed_1='dry')
    w.key().wait(1.3).mark('repeat',pours=1,watered=1,fill_level=.5)
    w.key().wait(2.8).shot('wet',bed_0='wet',watered=1,pours=1,bed_1='dry')
    w.key('Escape').shot('morning_control',menu=0).key('N').wait(.5)
    w.shot('ripe',bed_0='ripe',bed_1='dry',clock=(31,31.1),pours=1,menu=-1,invites=0)
    w.do('pointer',.5,.5).key('LeftMouseButton').key().wait(1.05)
    w.shot('basket',last_row=0,bed_0='bare',picked=1,bunches=1,sown=0)
    w.wait(2.6).shot('empty_row',bed_0='bare').key().wait(1.1)
    w.shot('new_seed',bed_0='dry',picked=1,sown=1,pours=1)
    # A second trip tests topping up a half-full can.
    fill_at_lake(w.go(*STEP)).mark('lake_two',pours=2,water=2,can_full=True,bunches=1,sown=1)
    near_row(w).do('pointer',.5,.5).key('LeftMouseButton').wait(1.5)
    w.mark('again',watered=2,pours=1,bed_0='wet',bed_1='dry',bunches=1)
    morning(w,True).shot('second_morning',bed_0='ripe',bed_1='dry',clock=(55,55.1),menu=-1)
    w.key().wait(1).key().wait(1).mark('twice',picked=2,sown=2,bunches=2,bed_0='dry',pours=1)
    w.go(*STEP).key('R').enter().go(-78,-3030).go(-6,-3154).aim([-6,-3272,124])
    w.shot('kettle',target=Aim.Pot,bunches=2,invites=0).key().key('Up').key('Enter').wait(1).key().wait(1.5)
    w.shot('soup',last_row=-1,shared=2,bunches=0,picked=2,invites=0,woman='mending')
    w.go(-95,-2984).go(-304,-2984).take().set(1).take().set(0).go(-300,-2984)
    w.look(28,-14).wait(12).shot('family',**SEATED,shared=2,sown=2)
    his_chair(w).key().wait(1.56).shot('our_soup',shared=2,bunches=0,at_supper=True,**VEGETABLES,**SEATED)
    w.wait(1.3).shot('garden_bite',crust=True,**VEGETABLES).wait(3).look(0,-20)
    w.shot('from_both_rows',crust=False,**VEGETABLES,**SEATED,**OVERNIGHT)
    w.key().wait(1.5).go(-300,-2890).go(-300,-2984).go(-194,-2984).go(-260,-3152)
    morning(w).aim(SEEDS).shot('beside_lunch',target=Aim.Seeds,shared=2,**ON_BOARD,**NEW_LUNCH,**SEATED)
    return w.reset().shot('fresh',**FRESH,**GARDEN_START,**EMPTY_TABLE)

def garden_field():
    # Isolate individual targets across the whole plot. A single dawn must
    # ripen each watered row, even with the clock frozen during field work.
    w=Walk().option(2,'Left',4).close().mark('start',rate=0,**GARDEN_START)
    rows=list(range(8))
    def select(row):
        return w.at(-837,-2769+118*row).aim([-873,-2605+118*row,19])
    for row in rows:
        if row%2==0:
            w.at(2125,5734).look(65,-22).key('E',2)
        select(row).key().wait(1.34).mark('water_%d'%row,garden_row=row,pours=1-row%2,
            watered=row+1,**{'bed_%d'%row:'wet'})
    w.at(-867,-2870).look(103,-20).key('H').shot('evening',pours=0,watered=8,water=4)
    morning(w).shot('morning',rate=0,hud=False,**{'bed_%d'%row:'ripe' for row in rows})
    w.key('H')
    for row in rows:
        select(row).key().wait(1.2).mark('pick_%d'%row,garden_row=row,bunches=row+1,last_row=row,
            **{'bed_%d'%row:'bare'})
        if row==2:w.shot('beets',bunches=3,last_row=2)
    w.at(-6,-3154).aim([-6,-3272,124]).key().do('pointer',260/1280,478/720).key('LeftMouseButton').wait(2.6)
    w.mark('all_shared',shared=8,bunches=0,picked=8,last_row=-1,invites=0)
    return w.reset().mark('clean',**GARDEN_START,**FRESH)

def garden_clock():
    w=to_step(by_window(Walk()).key()).key('B').wait(.56).key().wait(3.8)
    w.mark('ate',**SPENT).at(2125,5734).look(65,-22).key('E',2).mark('can',pours=2)
    w.at(-837,-2840).aim(ROW0).key().mark('too_far',target=Aim.NONE,pours=2,watered=0)
    w.at(-837,-2769).aim(ROW0).key().wait(1.4)
    w.option(3,'Right',8).close().wait(.4).shot('sky_only',preview=7,bed_0='wet',clock=(16.7,17))
    w.option(4,'Right',6).option(4,'Enter').close().mark('midnight',preview=-1,clock=(24,24.1),bed_0='wet',**SPENT)
    w.option(4,'Right',7).option(4,'Enter').close().shot('one_ready',hint='',bed_0='ripe',bed_1='dry',clock=(31,31.1),meals=1,lunch='window',parcel=True)
    morning(w).mark('missed',bed_0='ripe',bed_1='dry',bunches=0,pours=1,clock=(55,55.1))
    w.go(-856,-2612).aim(ROW1).mark('second',target=Aim.Garden,garden_row=1)
    w.key().wait(1.55).shot('recovered',bed_1='wet',bed_0='ripe',pours=0,fill_level=0,watered=2)
    w.option(4,'Left').option(4,'Enter').option(2,'Right',28).close()
    w.mark('before_sunrise',rate=96,clock=(78,78.1),bed_1='wet').wait(38.5)
    w.shot('natural_morning',clock=(79,79.2),bed_1='ripe',bed_0='ripe')
    w.key('H').do('pointer',.5,.5).key('LeftMouseButton').wait(1.1)
    w.shot('no_hud',hud=False,last_row=1,bed_1='bare',bed_0='ripe',bunches=1,picked=1)
    w.option(22,'Enter').close().reset().mark('clean',**GARDEN_START,**FRESH)
    return w

RACK=(-355,-452,107)
EWE=(-267,-216,116)
NEW_PEN=dict(fed=False,warm=False,familiar=False,welcomed=False,supply='none',covered=False,
             rack_hay=True,folded=True,carry_wool=False,carry_hay=False)

# The barn opens onto the yard. Walk around the west fence and through the
# pen gate in both directions so a dropped blanket fails the delivery checks.
PEN_TO_BARN=[(-445,-215),(-884,-215),(-884,-1040),(-425,-1210),(425,-1210),(1100,-1210)]

def blanket_shelf(w):
    return path(w,PEN_TO_BARN).go(1100,-1290).look(-90,-27)

def back_to_ewe(w):
    return path(w,PEN_TO_BARN[::-1]).go(-420,-254).aim(EWE)

def care():
    w=Walk().key('R')
    pen(flock(w)).aim(EWE).wait(1.5).shot('home',target=Aim.Pat,sheep='settled',gait=(0,.01),**NEW_PEN)
    w.wait(3).shot('quiet',target=Aim.Pat,familiar=False,at_ease=1,offer_cheek=0,muzzle_pitch=(-1.3,-1.1))
    w.go(-340,-320).aim(RACK).shot('hayrack',target=Aim.Hay)
    w.key().key().wait(1).shot('handful',**grips(right='hay'),carry_hay=True,rack_hay=False,supply='hay')
    w.key().wait(1).mark('hay_replaced',**NEW_PEN)
    w.aim(RACK).key().wait(1).mark('leave_with_hay',supply='hay',carry_hay=True)
    w.go(-450,-215).go(-782,-215).mark('left',**NEW_PEN)
    blanket_shelf(w).mark('barn_shelf',target=Aim.Blanket).key().wait(1).mark('unfolded',supply='blanket',carry_wool=True)
    w.key().wait(1).mark('replaced',target=Aim.Blanket,**NEW_PEN)
    # Only the blanket travels between the barn and pen. Swap it at the rack.
    back_to_ewe(w.key().wait(1)).go(-340,-320).aim(RACK).mark('brought_back',target=Aim.Hay,supply='blanket',folded=False)
    w.key().wait(1).mark('swapped',supply='hay',carry_wool=False,carry_hay=True,rack_hay=False,folded=True)
    w.key().wait(1).mark('rack_reset',**NEW_PEN)
    blanket_shelf(w).mark('shelf_again',target=Aim.Blanket)
    w.do('pointer',.5,.5).key('LeftMouseButton').wait(1.15).shot('quilt',**grips(left='cloth',right='cloth'),supply='blanket',folded=False,carry_wool=True)
    back_to_ewe(w).wait(1.15).shot('ready',target=Aim.Pat,supply='blanket',carry_wool=True)
    w.do('pointer',.5,.5).key('LeftMouseButton').key().wait(3).key('H')
    w.shot('snug',pats=0,fed=False,warm=True,covered=True,rest=(.99,1),folded=False,supply='none',hud=False)
    w.aim(EWE).key().wait(.43).shot('stroke',pats=1,warm=True).wait(1)
    blanket_shelf(w).key().wait(.95).mark('already_used',target=Aim.Blanket,supply='none',warm=True,folded=False)
    back_to_ewe(w).go(-345,-320).aim(RACK).key().wait(1).aim(EWE).mark('offer',target=Aim.Pat,supply='hay')
    w.key().key().wait(1.1).shot('clover',supply='none',pats=1,warm=True,fed=True,chew=(3,4.1),rack_hay=False)
    w.key('H').option(3,'Right',8).close().mark('sky_only',warm=True,fed=True,preview=7,familiar=False)
    w.option(4,'Right',6).option(4,'Enter').close().mark('midnight',clock=(24,24.1),covered=True,fed=True)
    w.go(-450,-215)
    path(w,TO_GATE[::-1]).invitation().go(-285,-3000).look(34,-10).wait(11)
    w.shot('late_supper',warm=True,fed=True,**SEATED)
    morning(w).mark('dawn',clock=(31,31.1),familiar=True,welcomed=False,folded=True,rack_hay=True,covered=False,**SEATED)
    morning(w,True).mark('missed',clock=(55,55.1),familiar=True,welcomed=False,sheep='settled',**SEATED)
    w.go(*STEP)
    path(w,TO_GATE).aim(EWE).wait(.24).shot('knows_me',welcomed=True,welcome=(1,3.4),target=Aim.Pat,**SEATED)
    w.go(-780,-215).wait(3.5).go(-435,-215).down('C').wait(.46).aim(EWE)
    w.shot('once',welcome=0,welcomed=True,at_ease=0,offer_cheek=0)
    w.key('Escape').wait(3).mark('paused_here',menu=0,at_ease=0,offer_cheek=0)
    w.key('Escape').wait(3).shot('cheek',welcome=0,welcomed=True,at_ease=1,offer_cheek=1,target=Aim.Pat,muzzle_roll=(-13.1,-12.9))
    w.key().wait(.58).shot('answers',pats=2,offer_cheek=0,right_grip='stroke',stroke_v=(.28,.80),muzzle_roll=(12.9,13.1)).up('C').wait(.52)
    w.go(-345,-314).aim(RACK).key().wait(.98).aim(EWE).key().wait(1).mark('just_hay',fed=True,warm=False)
    blanket_shelf(w).key().wait(1).mark('carrying',supply='blanket')
    morning(w).mark('folded_again',supply='none',fed=False,warm=False,carry_wool=False,rack_hay=True,folded=True)
    return w.reset().mark('clean',**FRESH,**NEW_PEN,**GARDEN_START)

def pasture():
    # A visit without prompts. Rebind Use, crouch and watch the ears.
    w=Walk().option(6,'Left').option(21,'Enter').key('F').close()
    blanket_shelf(pen(flock(w.key('R'))).key('H'))
    w.key().wait(1).mark('unbound',target=Aim.Blanket,supply='none',assistant=0,hud=False,use_key='F')
    w.key('F').wait(1.1).mark('in_hand',supply='blanket',carry_wool=True)
    back_to_ewe(w).mark('returned',target=Aim.Pat,supply='blanket').key('F').wait(3.1)
    w.go(-405,-95).down('C').wait(.6).aim((-288,-215,104))
    w.shot('straw',target=Aim.Pat,covered=True,rest=(.99,1),stance=(105,107),hud=False,assistant=0,fed=False)
    w.key('F').wait(1).shot('listening',pats=1,warm=True,hud=False)
    w.wait(2.5).up('C').go(-347,-67).down('C').wait(.52).aim((-285,-215,104))
    w.shot('wool',warm=True,covered=True,familiar=False)
    w.option(3,'Left',6).close().wait(.8).shot('sunset',preview=18,warm=True,covered=True,familiar=False)
    w.option(3,'Right',2).close().wait(.68).shot('night',preview=20,warm=True,familiar=False)
    morning(w).wait(.6).shot('hello',clock=(31,31.1),preview=-1,welcome=(1,3.4),welcomed=True,covered=False)
    w.up('C').option(22,'Enter').close().reset().mark('restored',assistant=1,hud=True,use_key='E',**FRESH,**NEW_PEN)
    return w

def supplies():
    # Start at individual resources to isolate both hands in the pen.
    w=to_step(by_window(Walk()).key()).at(2125,5734).look(65,-22).key('E',2).mark('water',pours=2)
    w.at(BERRY[0]-106,BERRY[1]).look(0,-30).key().wait(.78).mark('fruit',berries=1,pours=2)
    w.at(*STEP).key('R')
    pen(flock(w)).go(-340,-317).aim(RACK).key().wait(.95).key('Q').key('Enter')
    w.shot('both_hands',**grips('basket','hay'),supply='hay',carry_hay=True,pours=2,lifted=False,**ALL,**UNEATEN)
    w.key('B').mark('occupied',supply='hay',carry_hay=True,pours=2,**ALL,**UNEATEN)
    w.aim(EWE).key().wait(1.1).mark('fed_first',fed=True,warm=False,pours=2,**ALL)
    blanket_shelf(w).mark('fold',target=Aim.Blanket).key().wait(1.1)
    w.key('Q').key('Enter').wait(.22).mark('inspect_over_cloth',fruit_basket=True,
        supply='blanket',carry_wool=False,left_grip='basket')
    w.wait(4.4).mark('cloth_resumed',fruit_basket=False,carry_wool=True,**grips('cloth','cloth'))
    back_to_ewe(w).mark('deliver',target=Aim.Pat,supply='blanket',**ALL).key().wait(3)
    w.mark('together',fed=True,warm=True,covered=True,pours=2,**ALL)
    w.key('H').go(-422,-225).go(-357,-96).down('C').wait(.62).aim(EWE)
    w.shot('resting',target=Aim.Pat,stance=(105,107),covered=True,**ALL)
    w.key().wait(.95).shot('attention',pats=1,warm=True,right_grip='stroke',stroke_v=(.28,.8),stroke_wool_gap=(-1.2,1.2),**ALL).up('C')
    w.go(-435,-205).go(-773,-215).key('H').key('Q').key('Right').key('Right').key('Enter').look(0,-11)
    w.shot('intact',pours=2,can_full=True,warm=True,fed=True,supply='none',**ALL,**UNEATEN)
    w.key('B').wait(.62).shot('lunch_by_barn',pours=2,**UNWRAPPED,**ALL)
    w.key('B').key('Q').key('Enter')
    return w.mark('stowed',lifted=False,show_can=True,warm=True,fed=True,pours=2,**ALL,**UNEATEN)

def woodland():
    w=Walk().key('R').key('H')
    path(w,TRAILS['toLake'][:23]).look(0,-20).wait(.27)
    w.shot('flowers',butterflies=5,fireflies=0,preview=-1,hud=False,**FRESH)
    w.wait(.91).shot('wings',butterflies=5,fireflies=0)
    w.option(3,'Left',4).close().wait(.68).shot('evening',preview=20,butterflies=0,fireflies=(1,17),clock=(16.7,17))
    w.option(3,'Right',4).close().look(77,1).shot('trail',butterflies=5,fireflies=0,preview=-1)
    path(w,TRAILS['toLake'][23:]).look(65,-16).mark('beyond',butterflies=0,fireflies=0,**FRESH)
    w.route('-toLake').go(*STEP)
    path(w,TO_STRAY).look(-96,16).shot('old_oak',butterflies=5,fireflies=0,sheep='following')
    w.go(-3380,-4900).look(-33,-18).shot('understory',butterflies=5,sheep='following')
    return w.key('H').reset().mark('clean',**FRESH)

PARCEL=(-380,-3243,123)
UNEATEN=dict(lunch='packed',parcel=False,meals=0,linen=False,bread=False,cheese=False)
UNWRAPPED=dict(lunch='open',parcel=False,meals=0,linen=True,bread=True,cheese=True,show_can=False,target=Aim.Eat)
SPENT=dict(lunch='finished',parcel=False,meals=1,linen=False,bread=False,cheese=False)
NEW_LUNCH=dict(lunch='window',parcel=True,meals=0,linen=False,bread=False,cheese=False,lifted=False)

# At this distance the parcel and the seed bag are only a few degrees apart.
SEEDS=(-375,-3210,117)
NO_SEEDS=dict(seeds_pending=False,seeds_ready=False,seed_bag=False,seeds_kept=False)
OVERNIGHT=dict(seeds_pending=True,seeds_ready=False,seed_bag=False,seeds_kept=False)
ON_BOARD=dict(seeds_pending=False,seeds_ready=True,seed_bag=True,seeds_kept=False)
IN_PACK=dict(seeds_pending=False,seeds_ready=False,seed_bag=False,seeds_kept=True)

def share_roots(w):
    w.at(2125,5734).look(65,-22).key('E',2).at(-837,-2769).aim(ROW0).key().wait(1.45)
    morning(w).aim(ROW0).key().wait(1.25).mark('picked',bunches=1,**NO_SEEDS)
    w.at(-6,-3154).aim([-6,-3272,124]).key().wait(1).key()
    return w.mark('shared',bunches=0,shared=1,invites=0,**OVERNIGHT)

def seeds():
    w=Walk().at(-6,-3154).aim([-6,-3272,124]).key().wait(.4)
    morning(w).at(-260,-3152).aim(PARCEL).shot('usual',shared=0,target=Aim.Parcel,**NO_SEEDS,**NEW_LUNCH)
    share_roots(w).at(-260,-3152).aim(PARCEL)
    w.option(3,'Right',8).close().wait(.4).mark('preview_only',preview=7,**OVERNIGHT)
    w.key('Escape').wait(.6).mark('paused',menu=0,**OVERNIGHT).key('N').wait(.5)
    w.aim(SEEDS).shot('tomorrow',target=Aim.Seeds,shared=1,invites=0,**ON_BOARD,**NEW_LUNCH)
    morning(w,True).aim(SEEDS).shot('missed',target=Aim.Seeds,preview=-1,**ON_BOARD,**NEW_LUNCH)
    w.at(-156,-3122).aim((-178,-3260,132)).key().wait(.42).shot('looks_up',target=Aim.Greet,greetings=1,**ON_BOARD)
    w.wait(.97).shot('glance',greetings=1,head_yaw=(52,60),**ON_BOARD)
    w.wait(2.8).at(-295,-3160).aim(SEEDS).key('H').shot('stitches',hud=False,target=Aim.Seeds).key('H')
    w.do('pointer',.5,.5).key('LeftMouseButton').wait(1.15).shot('kept',target=Aim.NONE,**IN_PACK,**NEW_LUNCH)
    w.do('pointer',.5,.5).key('LeftMouseButton').key().wait(.45).mark('same_spot',target=Aim.NONE,**IN_PACK,**NEW_LUNCH)
    w.aim(PARCEL).key().wait(1.1).shot('both',invites=0,**IN_PACK,**UNEATEN)
    w.key('Q').wait(.38).shot('in_pack',**IN_PACK,**UNEATEN)
    w.key('Q').option(6,'Left').close().key('Q').wait(.4).shot('unassisted',assistant=0,hud=True,**IN_PACK)
    w.key('Enter').wait(.2).shot('seed_in_hand',seed_preview=True,satchel=False,held_mark=1)
    w.option(6,'Right').close()
    w.at(-837,-2769).aim(ROW0).key().wait(1.25).key().wait(1.5).mark('next_row',bed_0='wet',pours=0)
    morning(w).aim(ROW0).key().wait(1.25).mark('second_crop',bunches=1,**IN_PACK)
    w.at(-6,-3154).aim([-6,-3272,124]).key().wait(1).mark('shared_again',shared=2,bunches=0,**IN_PACK)
    morning(w).at(-260,-3152).aim(SEEDS).mark('later',shared=2,**IN_PACK,**UNEATEN)
    return w.reset().mark('reset',**NO_SEEDS,**NEW_LUNCH,**FRESH)

def seeds_lunch():
    w=share_roots(Walk().enter().wait(.85).mark('open',door_open=True,door_angle=1))
    w.at(-260,-3152).aim(PARCEL)
    w.option(4,'Right',12).option(4,'Enter').option(2,'Right',28).close()
    w.mark('early',clock=(54,54.1),rate=96,**OVERNIGHT).wait(38.5)
    w.shot('sunrise',target=Aim.Parcel,clock=(55,55.2),**ON_BOARD,**NEW_LUNCH)
    w.do('pointer',.5,.5).key('LeftMouseButton').wait(1.1).shot('lunch_first',target=Aim.NONE,**ON_BOARD,**UNEATEN)
    w.do('pointer',.5,.5).key('LeftMouseButton').key().wait(2.7).mark('still_here',target=Aim.NONE,**ON_BOARD,**UNEATEN)
    # Near the limit of the seed bag's reach, the open door sits in the
    # same interaction cone. Pressing again must leave it alone.
    w.at(-201,-3168).aim(SEEDS).mark('within_reach',target=Aim.Seeds,door_open=True).key().wait(1.15)
    w.shot('cleared',target=Aim.NONE,door_open=True,**IN_PACK,**UNEATEN)
    w.key().wait(.7).mark('no_second',target=Aim.NONE,door_open=True,**IN_PACK,**UNEATEN)
    w.option(2,'Enter').close()
    return w.reset().mark('fresh',rate=12,**NO_SEEDS,**NEW_LUNCH,**FRESH)

def by_window(w):
    return w.enter().go(-194,-2984).go(-260,-3152).aim(PARCEL)

def to_step(w):
    return w.go(-194,-2984).go(-328,-2984).go(*STEP).wait(.18)

PANTRY=(162,-2984,126)
BARE_DISH=dict(dish_visible=True,shelf_fruit=False,jar_visible=False,jam_waiting=False,jam_ready=False)
LEFT_FRUIT=dict(dish_visible=False,shelf_fruit=True,jar_visible=False,jam_waiting=True,jam_ready=False,jam_packed=False)
COOKED=dict(dish_visible=False,shelf_fruit=False,jar_visible=True,jam_waiting=False,jam_ready=True,jam_packed=False)
NEW_BERRIES=dict(**BARE_DISH,jam_packed=False,jam_visible=False,jam_on_bread=False,ripe_berries=True,
                 patch_visible=True,harvested=False,fruit_basket=False)

def pantry(w):
    return w.go(-165,-2984).go(56,-2984).aim(PANTRY)

def berry_trail():
    # Follow the same path home without a floating marker or interaction help.
    w=Walk().key('R').key('H')
    outward={1:('garden_turn',179,-12),2:('marker',-153,-21),12:('meadow',-81,-5),29:('turn_for_fruit',16,-5)}
    home={33:('leaving',143,-14),16:('way_back',141,-9),4:('toward_home',47,2)}
    for indices,views in [(range(len(TO_FRUIT)),outward),(reversed(range(len(TO_FRUIT))),home)]:
        for i in indices:
            w.go(*TO_FRUIT[i],17)
            if i in views:
                name,yaw,pitch=views[i]
                w.look(yaw,pitch).shot(name,hud=False,invites=0)
        if views is outward:
            w.look(0,-30).shot('ripe',hud=False,target=Aim.Berries).key().wait(.86)
            w.shot('picked',berries=1,hud=False,fruit_basket=True,patch_visible=False)
    pantry(w.go(*STEP).enter()).key().wait(1.14).shot('left',hud=False,**LEFT_FRUIT)
    morning(w).aim(PANTRY).shot('pot',hud=False,**COOKED)
    return w.key('H').reset().mark('home',hud=True,**FRESH,**NEW_BERRIES)

def preserves():
    # A complete walk in both directions, from the step to the patch to lunch.
    w=Walk().wait(.52).mark('start',**FRESH,**NEW_BERRIES).key('R')
    path(w,TO_FRUIT).look(0,-30).shot('bramble',target=Aim.Berries,**NEW_BERRIES)
    w.key().look(145,-10).wait(.6).mark('interrupted',doing=Aim.NONE,berries=0,**NEW_BERRIES)
    w.look(0,-30).do('pointer',.5,.5).key('LeftMouseButton').wait(.83)
    w.shot('basket',berries=1,harvested=True,ripe_berries=False,patch_visible=False,fruit_basket=True)
    w.key('Q').wait(.3).shot('bare',berries=1,harvested=True,patch_visible=False,fruit_basket=False)
    path(w,TO_FRUIT[::-1]).go(*STEP).key('R').enter()
    pantry(w).shot('dish',target=Aim.Pantry,harvested=True,**BARE_DISH)
    w.aim((153,-3070,166)).key().mark('post',target=Aim.Post,harvested=True,**BARE_DISH)
    w.aim(PANTRY).key().key().wait(1).shot('waiting',target=Aim.Pantry,harvested=False,**LEFT_FRUIT)
    w.key().wait(.45).mark('same_dish',berries=1,invites=0,**LEFT_FRUIT)
    to_step(w).mark('outside',inside=False,**LEFT_FRUIT)
    morning(w).mark('cooked',clock=(31,31.1),ripe_berries=True,patch_visible=True,**COOKED)
    pantry(w.enter()).shot('ready',target=Aim.Pantry,**COOKED,**NEW_LUNCH)
    w.do('pointer',.5,.5).key('LeftMouseButton').key().wait(1.2)
    w.shot('taken',jam_packed=True,jam_visible=False,**BARE_DISH,**NEW_LUNCH)
    w.go(-194,-2984).go(-260,-3152).aim(PARCEL).key().wait(1)
    to_step(w).look(174,-8).key('Q').shot('pocket',jam_packed=True,satchel=True,**UNEATEN)
    w.key('Enter').wait(.2).mark('jam_in_hand',jam_preview=True)
    w.key('B').wait(.7).shot('jam_open',jam_packed=True,jam_visible=True,**UNWRAPPED)
    w.key('B').mark('rewrapped',jam_packed=True,jam_visible=False,**UNEATEN)
    w.key('B').wait(.62).key().wait(2.14)
    w.shot('jam_raised',jam_packed=False,jam_visible=True,meals=1,lunch='eating',bread=True,cheese=False)
    w.wait(.78).mark('last_bite',bread=False,jam_visible=False).wait(1.1)
    w.mark('crumbs',jam_packed=False,jam_visible=False,jam_on_bread=False,invites=0,**SPENT)
    return w.reset().mark('fresh',**FRESH,**NEW_BERRIES,**NEW_LUNCH)

def jam_clock():
    # Separate start points isolate the clock and overlapping items from navigation.
    w=Walk().at(56,-2984).aim(PANTRY).key().shot('empty',target=Aim.Pantry,**NEW_BERRIES)
    w.at(*TO_FRUIT[-1]).look(0,-30).key().wait(.9)
    # One target in range, the other centered but just beyond reach.
    w.at(10,-2984).aim((153,-3070,166)).key().mark('far_post',target=Aim.NONE,harvested=True,**BARE_DISH)
    w.at(10,-3070).aim(PANTRY).do('pointer',.5,.5).key('LeftMouseButton')
    w.mark('far_dish',target=Aim.NONE,harvested=True,**BARE_DISH)
    w.at(56,-2984).aim(PANTRY).key().wait(1.1)
    w.option(3,'Right',8).close().wait(.4).mark('preview_only',preview=7,clock=(16.7,17),**LEFT_FRUIT)
    w.key('Escape').wait(.55).mark('paused',menu=0,**LEFT_FRUIT).key('Escape')
    w.option(4,'Right',12).option(4,'Enter').option(2,'Right',28).close()
    w.mark('early',clock=(30,30.1),rate=96,**LEFT_FRUIT).wait(38.5)
    w.shot('sunrise',clock=(31,31.2),target=Aim.Pantry,**COOKED)
    w.option(2,'Enter').close()
    morning(w,True).mark('missed',clock=(55,55.1),**COOKED)
    w.at(10,-2984).aim((153,-3070,166)).do('pointer',.5,.5).key('LeftMouseButton')
    w.mark('far_jar',target=Aim.NONE,**COOKED)
    w.at(-156,-3122).aim((-178,-3260,132)).key().wait(1.44)
    w.shot('pantry_glance',greetings=1,head_yaw=(-40,-25),**COOKED)
    w.at(-260,-3152).aim(PARCEL).key().wait(1.11).mark('lunch_first',**COOKED,**UNEATEN)
    w.at(*TO_FRUIT[-1]).look(0,-30).key().wait(1).mark('again',berries=2,harvested=True,**COOKED)
    morning(w).look(0,-30).key().wait(.84).mark('full',berries=2,harvested=True,patch_visible=True,**COOKED)
    w.at(56,-2984).aim(PANTRY).key().wait(.98).key().wait(.55)
    w.mark('no_overwrite',harvested=True,jam_packed=True,**BARE_DISH,**UNEATEN)
    morning(w).at(*STEP).look(174,-8).key('Q').key('Enter').wait(.38)
    w.shot('together',harvested=True,jam_packed=True,fruit_basket=True,**UNEATEN)
    w.key('B').wait(.55).do('pointer',.5,.5).key('LeftMouseButton').wait(.52)
    w.key('Escape').wait(.6).mark('paused_bite',lunch='eating',jam_visible=True,jam_packed=False)
    w.key('Escape').key('W',.25).mark('skipped_bite',jam_visible=False,jam_on_bread=False,**SPENT)
    w.at(56,-2984).aim(PANTRY).key().wait(1.1).shot('second_batch',berries=2,harvested=False,**LEFT_FRUIT)
    morning(w).aim(PANTRY).key().wait(.97).mark('second_jar',jam_packed=True,parcel=True,**BARE_DISH)
    # Inspect all five entries while carrying a second batch of berries.
    share_roots(w).at(-856,-2612).aim(ROW1).key().wait(1.4)
    morning(w).aim(ROW1).key().wait(1.3).mark('roots_too',bunches=1,jam_packed=True,**ON_BOARD)
    w.at(-260,-3152).aim(SEEDS).key().wait(1).aim(PARCEL).key().wait(3)
    w.at(*TO_FRUIT[-1]).look(0,-30).key().wait(1.03)
    w.shot('full_pack',berries=3,bunches=1,harvested=True,jam_packed=True,fruit_basket=False,lunch='packed',**IN_PACK)
    return w.reset().mark('reset',rate=12,**FRESH,**NEW_BERRIES,**NEW_LUNCH,**NO_SEEDS)

def lunch():
    w=Walk().key('B').mark('where',hint='She leaves my lunch by the window beside her chair.',**NEW_LUNCH)
    by_window(w).wait(.6).shot('waiting',inside=True,target=Aim.Parcel,**NEW_LUNCH)
    w.key().wait(.97).shot('parcel',lifted=True,**UNEATEN)
    w.aim((-178,-3260,134)).shot('look_up',target=Aim.Greet,greetings=0,**UNEATEN)
    w.aim(PARCEL).key().mark('no_second',invites=0,**UNEATEN)
    w.key('B').mark('indoors',hint="I'll take it out into the fresh air.",**UNEATEN)
    to_step(w).look(180,-6).key('Q').key('Enter').shot('pack',lifted=True,**UNEATEN)
    w.down('LeftMouseButton').wait(.16).key('B').wait(.59).up('LeftMouseButton').wait(.16)
    w.shot('open',**UNWRAPPED)
    w.key('B').mark('tied',**UNEATEN).key('B').wait(.54)
    w.key('W',.4).mark('walking',**UNEATEN).key('B').wait(.54).key('Q').mark('inspection',**UNEATEN)
    w.key('B').wait(.51).key().wait(.54).shot('first_bite',lunch='eating',meals=1,cheese=True,bread=True)
    w.key().wait(.68).shot('heel',lunch='eating',meals=1,cheese=False,bread=True)
    w.wait(1.55).mark('crumbs',lunch='eating',meals=1,cheese=False,bread=False,linen=True)
    w.wait(.91).key('B').shot('eaten',hint='Just crumbs left until morning.',**SPENT)
    w.go(*STEP).invitation().go(-285,-3000).look(34,-10).wait(11).shot('joined',**SEATED,**SPENT)
    return w.reset().mark('fresh',**FRESH,**NEW_LUNCH,**GARDEN_START,**NEW_PEN)

def picnic():
    w=to_step(by_window(Walk()).do('pointer',.5,.5).key('LeftMouseButton')).key('R')
    w.mark('depart',inside=False,jog=True,**UNEATEN)
    w.route('toLake').look(65,-12).shot('shore',target=Aim.Lake,depth=(0,3),**UNEATEN)
    w.key('H').look(88,-15).shot('rushes').wait(1.4).shot('ripples').key('H')
    w.look(65,-22).key('E',.6).key('B').wait(.75).mark('dry_lunch',water=0,can_dip=0,**UNWRAPPED)
    w.key('B').wait(.4).down('E').wait(.65).key('B').mark('busy',doing=Aim.Lake,water=0,**UNEATEN)
    w.wait(1.29).up('E').wait(.48).shot('water',pours=2,water=1,show_can=True,**UNEATEN)
    w.look(90,-32).key('W',2.5).key('B').shot('wet',depth=(4,39),hint='Best keep the bread dry. Back to the bank.',**UNEATEN)
    w.go(2125,5704).look(65,-8).key('B').wait(.78).shot('bank',pours=2,depth=(0,3),**UNWRAPPED)
    w.key('H').wait(.48).shot('lake_lunch',hud=False,**UNWRAPPED)
    w.look(92,-9).wait(.53).shot('lilies',hud=False,**UNWRAPPED)
    w.do('pointer',.5,.5).key('LeftMouseButton').wait(.5).mark('bite',lunch='eating',meals=1,water=1,doing=Aim.NONE)
    w.key('S',.48).key('H').shot('ready',pours=2,show_can=True,**SPENT)
    w.route('-toLake').go(*STEP).look(0).shot('back',water=1,pours=2,invites=0,inside=False,**SPENT)
    return w

def lunch_clock():
    w=to_step(by_window(Walk()).key())
    morning(w).mark('tomorrow',clock=(31,31.1),**UNEATEN)
    by_window(w).shot('no_extra',**UNEATEN)
    to_step(w).key('B').wait(.5).key('SpaceBar').wait(.16).mark('jump',jump=(28,53),**UNEATEN).wait(.64)
    w.option(21,'Enter').key('B').key('F').close().mark('bound',use_key='F')
    w.key('B').wait(.65).key('E').mark('wrong_key',**UNWRAPPED)
    w.key('F').wait(.6).key('Escape').wait(1.3).mark('paused',menu=0,lunch='eating',meals=1,bite_time=(.5,1.1))
    w.key('Escape').wait(4).option(3,'Left',4).close().mark('preview',preview=20,**SPENT)
    morning(w,click=True).mark('fresh_food',clock=(55,55.1),preview=-1,meals=1,lunch='window',parcel=True)
    by_window(w).shot('tomorrow_window',target=Aim.Parcel,meals=1,lunch='window',parcel=True)
    to_step(w.key('F')).key('B').wait(.58).key('F').wait(.5).mark('again',meals=2,lunch='eating')
    morning(w).mark('dawn',parcel=True,lunch='window',meals=2,linen=False)
    w.option(22,'Enter').close()
    return w.reset().mark('clean',use_key='E',**FRESH,**NEW_LUNCH)

def grips(left='empty',right='empty'):
    result=dict(left_grip=left,right_grip=right,visible_arms=int(left!='empty')+int(right!='empty'))
    if right=='handle':
        result['handle_error']=(0,.01)
    return result

def arms():
    # Isolate contact points with no HUD. Route checks cover reaching them.
    w=Walk().wait(.6).key('H').mark('idle',**grips())
    w.at(-3380,-4310).look(-90,-27).key().wait(.22)
    w.shot('stroke',pats=1,**grips(right='stroke')).wait(1.95).mark('release',**grips())
    w.at(BERRY[0]-106,BERRY[1]).look(0,-30).key().wait(.12)
    w.shot('pick',doing=Aim.Berries,berries=0,**grips(right='pick')).wait(1.12)
    w.shot('fruit',berries=1,**grips('basket','handle'))
    w.at(2125,5734).look(65,-22).key('E',1.98).wait(.25)
    w.shot('water',water=1,pours=2,**grips('basket','handle'))
    w.at(-837,-2769).aim(ROW0).key().wait(.31)
    w.shot('pour',pour_row=0,wet_0=(1,4),bed_0='dry',right_height=(-12,28),**grips(right='handle'))
    w.wait(1.1)
    morning(w).aim(ROW0).key().wait(.23).shot('pull',picked=0,**grips(right='stalk'))
    w.wait(.32).shot('one_basket',picked=1,fruit_basket=False,**grips('basket','stalk'))
    w.wait(.68).shot('produce',picked=1,pours=1,**grips('basket','handle'))
    w.reset().enter().take().shot('bowl',carried=True,**grips('cradle','rim'))
    w.key().wait(.81).mark('returned',carried=False,**grips())
    by_window(w.reset()).key().wait(.93).shot('parcel',lifted=True,**grips('basket'))
    to_step(w).look(174,-8).key('B').wait(.7)
    w.shot('cloth',**UNWRAPPED,**grips('cloth','cloth'))
    w.key().wait(.47).shot('cheese',lunch='eating',cheese=True,**grips('cloth','bite'))
    w.wait(.45).shot('raised',lunch='eating',**grips('cloth','bite'))
    w.wait(1.1).shot('bread',lunch='eating',bread=True,cheese=False,**grips('cloth','bite'))
    w.wait(1.83).mark('finished',**SPENT,**grips())
    return w.key('H').reset().mark('clean',hud=True,**FRESH,**grips())

EMPTY_TABLE=dict(at_supper=False,soup='none',two_bowls=False,roots=False,crust=True)
ONION=dict(soup='onion',two_bowls=True,roots=False,pin=False)
VEGETABLES=dict(soup='garden',two_bowls=True,roots=True,pin=False)
CHAIR=(-204,-2750,87)

def his_chair(w):
    return w.go(-300,-2900).go(-280,-2750).aim(CHAIR)

def shared_supper():
    w=Walk().wait(.55).mark('start',pin=True,**EMPTY_TABLE,**FRESH)
    w.enter().take().set(0).aim(PLACE[0]).key().mark('one_only',invites=0,**EMPTY_TABLE)
    w.take().set(1).go(-300,-2900).go(-280,-2750).aim(CHAIR).key()
    w.mark('not_yet',invites=1,seatings=0,**EMPTY_TABLE).wait(11)
    w.shot('chair',target=Aim.Join,**SEATED,**EMPTY_TABLE,pin=False)
    w.key().wait(.18).mark('settling',at_supper=True,soup='none',chair_blend=(.22,.55))
    w.key('S',.08).wait(.66).mark('cancelled',chair_blend=0,**EMPTY_TABLE)
    w.aim(CHAIR).do('pointer',.5,.5).key('LeftMouseButton').wait(1.22)
    w.shot('served',at_supper=True,chair_blend=1,view_height=146,cursor=True,locked=False,**ONION,**SEATED)
    w.wait(.37).shot('crust',crust=True,**grips(right='dip'),**ONION)
    w.wait(.92).shot('dip',supper_seconds=(1.65,2.35),crust=True,**grips(right='dip'),**ONION)
    w.key('Escape').mark('paused',menu=0).wait(1.45).mark('still',menu=0,crust=True,supper_seconds=(1.65,2.56))
    w.key('Escape').wait(.66).shot('taste',at_supper=True,served_recipe=0,kitchen_reply=True,**ONION)
    w.wait(2.4).shot('together',supper_seconds=4.4,meals=0,crust=False,**ONION,**SEATED,**grips())
    w.look(-29,-24).mark('free_look',heading=(-30,-28),at_supper=True,locked=False)
    w.key().wait(.53).mark('standing',at_supper=False,chair_blend=0,view_height=193,**ONION)
    w.go(-300,-2900).leave().mark('outside',inside=False,**SEATED,**ONION)
    w.enter().table(0).key().wait(1).shot('return',supper_seconds=4.4,crust=False,at_supper=True,kitchen_reply=False,**ONION,**SEATED)
    w.key('W',.17).wait(.5).mark('walk_off',at_supper=False,chair_blend=0,**ONION)
    return w.reset().shot('clean',pin=True,**EMPTY_TABLE,**FRESH)

def candlelight():
    w=Walk().option(4,'Right',3).option(4,'Enter').close().key('H')
    his_chair(w.invitation(1)).wait(11).mark('quiet',hud=False,**EMPTY_TABLE,**SEATED)
    w.option(21,'Enter').key('F').close().key().mark('old_key',use_key='F',**EMPTY_TABLE)
    w.key('F').wait(1.05).shot('evening',at_supper=True,hud=False,bowl_a=3,bowl_b=2,**ONION)
    w.wait(1.39).shot('supper',at_supper=True,**ONION,**grips(right='dip'))
    w.wait(3.3).shot('last_light',at_supper=True,**ONION,crust=False,**grips())
    w.do('pointer',.5,.5).key('LeftMouseButton').wait(.6).mark('up',at_supper=False,chair_blend=0,**ONION)
    w.aim(CHAIR).key('F').wait(1.05).mark('back',at_supper=True,**ONION,crust=False)
    morning(w).shot('light',at_supper=True,**ONION,**SEATED,crust=False,hud=False)
    return w.option(22,'Enter').close().reset().mark('again',hud=True,**EMPTY_TABLE,**FRESH)

CROCK=(-514,-3103,117)
VILLAGE_ROAD=[(-5910,-1016),(-6610,-725),(-7300,-610),(-8410,-620),(-9480,-240),
              (-10460,60),(-11320,-170),(-12610,-780),(-13980,-725)]
POTTER=(-14350,-2380,-447)
YARD=(-14350,-2180)
JAR_START=dict(jar_ready=True,has_jar=False,jar_returned=False,flowers=False,flowers_home=False,
               remembered=False,porch_jar=True,wheel_jar=False,porch_vase=False,porch_flowers=False)
ON_LOAN=dict(jar_ready=False,has_jar=True,jar_returned=False,flowers=False,flowers_home=False,
             remembered=False,porch_jar=False,wheel_jar=False,porch_vase=True,porch_flowers=False)
IN_BLOOM=dict(jar_ready=False,has_jar=False,jar_returned=True,flowers=True,flowers_home=False,
              porch_jar=False,wheel_jar=True,porch_vase=True,porch_flowers=False)
AT_HOME=dict(jar_ready=False,has_jar=False,jar_returned=True,flowers=False,flowers_home=True,
             porch_jar=False,wheel_jar=True,porch_vase=True,porch_flowers=True)

def click_reply(w,left):
    return w.do('pointer',.37 if left else .63,.90).key('LeftMouseButton')

def neighbor_walk(w):
    w.aim(CROCK).shot('porch',target=Aim.Crock,**JAR_START)
    w.key().wait(.6).shot('request',reply=Aim.Crock,speaker='Etta',**JAR_START)
    w.key().wait(1.2).shot('lift',holding_jar=True,holding_flowers=False,reply=Aim.NONE,**ON_LOAN)
    w.key('R').route('-home').go(-4250,-937).go(-4810,-1016).look(-180,-9).shot('span',**ON_LOAN)
    path(w,VILLAGE_ROAD[:3]).look(180,-4).shot('woods',notice=False)
    path(w,VILLAGE_ROAD[3:7]).look(-160,0).key('H').wait(.4).shot('village',hud=False,notice=False)
    path(w,VILLAGE_ROAD[7:]).look(-139,-9).key('H').shot('sign',notice=False)
    w.go(-14140,-1250).look(-98,4).key('H').wait(.4).shot('workshop',hud=False,notice=False)
    w.go(-14350,-1820).go(*YARD).look(-90,-21).wait(.5).shot('potter',hud=False,target=Aim.Potter,notice=False)
    w.key('H').key().wait(.55).shot('choice',reply=Aim.Potter,speaker='Potter',**ON_LOAN)
    click_reply(w,True).wait(1.2).shot('gift',holding_flowers=True,holding_jar=False,reply=Aim.NONE,remembered=False,**grips('hay','empty'),**IN_BLOOM)
    w.wait(4).look(-56,-23).shot('beside_wheel',holding_flowers=False,**IN_BLOOM)
    w.go(-14350,-1820).go(-14140,-1250).look(104,-12).shot('way_home',notice=False)
    path(w,VILLAGE_ROAD[::-1]).go(-4800,-1016).go(-3594,-766).route('home').go(*STEP)
    w.aim(CROCK).shot('vase',target=Aim.Crock,**IN_BLOOM).key().wait(1.2)
    w.shot('bouquet',speaker='Etta',holding_flowers=False,invites=0,**AT_HOME)
    return morning(w).shot('tomorrow',reply=Aim.NONE,remembered=False,**AT_HOME)

def borrowed_jar():
    return neighbor_walk(Walk().wait(.5))

class PotterVisit(Walk):
    def validate(self,states,report):
        super().validate(states,report)
        near=states['welcome']
        check(abs(near['potter_yaw']-states['path']['potter_yaw'])>6,'Potter did not turn toward the visitor')
        check(abs(near['wheel_yaw']-states['turning']['wheel_yaw'])>20,'Wheel did not turn')
        for axis in ('wheel_yaw','potter_yaw'):
            check(abs(states['stopped'][axis]-states['still'][axis])<.01,axis+' changed during pause')

def potter_visit():
    w=PotterVisit().wait(.5).at(-13490,-780).look(-158,-8).shot('turn')
    w.at(-13980,-725).look(-103,-6).shot('path').at(*YARD).aim(POTTER)
    w.key().wait(.65).shot('welcome',speaker='Potter',reply=Aim.NONE,**JAR_START)
    w.wait(.52).mark('turning').key('Escape').mark('stopped',menu=0)
    w.wait(.72).mark('still',menu=0).key('Escape')
    w.key('H').at(-14350,-2270).look(-90,-29).wait(.5).shot('hands',target=Aim.Potter,hud=False)
    w.at(-13904,-2150).look(-90,-6).shot('pots').at(-14795,-2010).look(-90,-15).shot('kiln')
    w.option(3,'Right',21).close().at(-14140,-1250).look(-98,4).wait(.75).shot('dusk')
    w.at(*YARD).look(-90,-21).wait(.55).shot('evening_wheel')
    w.option(22,'Enter').close().reset().aim(CROCK).key().wait(.5).key().wait(1)
    w.at(*YARD).aim(POTTER).key().wait(.5).key('B').mark('later',reply=Aim.NONE,**ON_LOAN)
    w.key().wait(.55).go(-14350,-1790).mark('walk_out',reply=Aim.NONE,**ON_LOAN)
    morning(w).go(*YARD).aim(POTTER).key().wait(.5).mark('again',reply=Aim.Potter,**ON_LOAN)
    w.key().wait(1.1).key().wait(.45).mark('same_visit',reply=Aim.NONE,remembered=False,**IN_BLOOM)
    w.go(-14350,-1790).wait(.45).mark('away',remembered=False,**IN_BLOOM)
    morning(w).go(*YARD).aim(POTTER).key().wait(.55).shot('recognized',remembered=True,speaker='Potter',reply=Aim.NONE,words='Cade! No jar this time. You came to see me!',**IN_BLOOM)
    w.at(*STEP).aim(CROCK).key().wait(1).key().mark('arranged_once',remembered=True,**AT_HOME)
    morning(w).at(*YARD).aim(POTTER).key().wait(.5).shot('still_friends',remembered=True,reply=Aim.NONE,**AT_HOME)
    return w.reset().shot('fresh',reply=Aim.NONE,**JAR_START,**FRESH)

def jar_choices():
    w=Walk().wait(.6).aim(CROCK).key().key().mark('double_tap',reply=Aim.Crock,**JAR_START)
    w.wait(5).mark('reading',reply=Aim.Crock,active_rate=1,rate=12,clock=(16.703,16.707),**JAR_START)
    w.key('B').mark('declined',reply=Aim.NONE,speaker='Etta',words='Leave it on the step for now.',**JAR_START,**NEW_LUNCH)
    click_reply(w.key().wait(.5),False).mark('later_click',reply=Aim.NONE,**JAR_START)
    w.key().wait(.5).look(115,0).mark('turned',reply=Aim.NONE,**JAR_START)
    w.aim(CROCK).do('pointer',.37,.90).down('LeftMouseButton').key().wait(.5).up('LeftMouseButton')
    w.wait(.1).mark('stale_release',reply=Aim.Crock,**JAR_START)
    w.key('Escape').wait(.5).mark('paused',reply=Aim.Crock,menu=0,active_rate=0,**JAR_START)
    w.key('Escape').wait(.4).key('H')
    click_reply(w,True).mark('hidden_click',reply=Aim.Crock,hud=False,**JAR_START)
    w.key().mark('hidden_use',reply=Aim.Crock,hud=False,**JAR_START).key('H')
    morning(w).mark('unanswered',reply=Aim.NONE,active_rate=12,**JAR_START)
    to_step(by_window(w).key().wait(1)).aim(CROCK).key().wait(.6)
    click_reply(w,True).wait(1.1).shot('packed',holding_jar=True,lifted=False,**UNEATEN,**ON_LOAN)
    w.key('Escape').wait(.5).mark('paused_pack',menu=0,**ON_LOAN).key('Escape')
    w.option(3,'Right',8).close().wait(.4).mark('preview',preview=7,**ON_LOAN)
    w.key('B').wait(.7).shot('lunch',holding_jar=False,**UNWRAPPED,**ON_LOAN)
    w.key('B').wait(.5).mark('rewrapped',**UNEATEN,**ON_LOAN)
    morning(w).aim(CROCK).key().wait(.6).mark('taken_once',reply=Aim.NONE,**ON_LOAN)
    his_chair(w.invitation()).wait(11).key().wait(2).shot('supper_with_jar',at_supper=True,**SEATED,**ON_LOAN)
    return w.reset().mark('cleared',reply=Aim.NONE,holding_jar=False,**JAR_START,**FRESH)

MILLER=(-4630,990,-241)
SACK=(-4630,740)
MILL_PATH=[(-5910,-1016),(-5925,-800),(-5710,-530),(-5270,-60),(-4870,310)]
MILL_FRESH=dict(mill_near=False,mill_busy=False,mill_ready=False,mill_spoken=False,mill_familiar=False)
MILL_GREETING="There. That'll hold. Good to see you down this way."

def mill_round_trip(w,speak=True):
    w.key('R').route('-home').go(-4250,-937).go(-4810,-1016).look(180,-8).shot('mill_bridge')
    w.go(-5480,-1016).look(145,-3).shot('wheel_sign')
    w.go(*MILL_PATH[0]).look(105,-6).shot('mill_fork',**MILL_FRESH)
    path(w,MILL_PATH[1:-1]).look(67,5).key('H').wait(.35).shot('mill_yard',hud=False,notice=False)
    w.go(*MILL_PATH[-1]).go(*SACK).look(90,-12).shot('tying',hud=False,target=Aim.Fergus,mill_busy=True)
    if speak:
        w.wait(3).shot('miller',hud=False,mill_ready=True,mill_attention=1.,speaker='')
        w.key().mark('silent',hud=False,mill_ready=True,mill_spoken=False,speaker='')
        w.key('H').key().wait(.5).shot('greeting',speaker='Fergus',words=MILL_GREETING,mill_spoken=True)
    else:
        w.key('H').mark('passerby',speaker='',mill_spoken=False)
    w.go(*MILL_PATH[-1]).look(-134,-6).shot('mill_return',mill_near=False,speaker='',mill_familiar=speak)
    w.go(*MILL_PATH[-2]).look(-145,-9).shot('home_sign')
    path(w,MILL_PATH[2::-1]).go(-4800,-1016).go(-3594,-766).route('home').go(*STEP)
    return w.mark('mill_home',inside=False,mill_near=False,mill_familiar=speak,invites=0,**JAR_START)

def mill_walk():
    return mill_round_trip(Walk().wait(.5))

class MillVisit(Walk):
    def validate(self,states,report):
        super().validate(states,report)
        for axis in ('mill_pitch','fergus_pitch','mill_tie','mill_attention'):
            check(abs(states['paused'][axis]-states['held'][axis])<.001,axis+' changed during pause')
        check(abs(states['early']['mill_pitch']-states['turn']['mill_pitch'])>1,'Stationary mill wheel')
        check(abs(states['early']['fergus_pitch']-states['finished']['fergus_pitch'])>6,'Fergus did not look up')

def mill_visit():
    w=MillVisit().wait(.5).at(*SACK).aim(MILLER).key().shot('early',target=Aim.Fergus,mill_busy=True,speaker='')
    w.wait(.45).mark('turn',mill_busy=True,mill_tie=(.01,.98))
    w.key('Escape').mark('paused',menu=0).wait(.85).mark('held',menu=0).key('Escape')
    w.key('R').go(*MILL_PATH[-1]).mark('interrupted',mill_tie=0.,speaker='',**MILL_FRESH)
    w.go(*SACK).aim(MILLER).key().mark('no_queue',mill_busy=True,speaker='')
    w.wait(3).shot('finished',mill_ready=True,mill_tie=1.,mill_attention=1.,mill_spoken=False,speaker='')
    w.do('pointer',.5,.5).key('LeftMouseButton').wait(.4).shot('click',speaker='Fergus',words=MILL_GREETING)
    w.key().wait(5).key().mark('once',mill_spoken=True,speaker='')
    w.go(*MILL_PATH[-1]).mark('departed',mill_near=False,mill_spoken=False,mill_familiar=True)
    morning(w).go(*SACK).aim(MILLER).wait(3).key().wait(.5)
    w.shot('returning',speaker='Fergus',words="Back again? You'll know that wheel by ear soon.",mill_familiar=True,**JAR_START)
    return w.reset().mark('restart',speaker='',**MILL_FRESH,**JAR_START)

def mill_light():
    w=mill_round_trip(Walk().wait(.5),speak=False)
    morning(w).key('H').at(-5270,-60).look(67,5).wait(.6).shot('daylight',hud=False,**MILL_FRESH)
    w.at(-4040,500).look(108,8).wait(.7).shot('mill_stream',hud=False)
    w.at(-3970,900).look(71,-2).wait(.45).shot('wheel_bank').wait(.7).shot('wheel_lift')
    w.at(-4630,795).look(90,-21).wait(.45).shot('knot',mill_busy=True).wait(3).shot('eyes',mill_ready=True)
    w.option(3,'Right',21).close().at(-5270,-60).look(67,5).wait(.75).shot('mill_dusk',**MILL_FRESH)
    return w.at(-3970,900).look(71,-2).wait(.6).shot('wheel_dusk')

def village():
    # Look back from the locations that showed the old workshop. Then walk
    # empty-handed to the village, past the pottery and back to the farm.
    w=Walk().wait(.6).key('H').look(174,-5).shot('from_porch',hud=False,**JAR_START)
    w.look(131,-2).shot('toward_mill',hud=False)
    w.at(-960,-2900).look(157,-4).shot('farm_view',hud=False)
    w.at(-1400,-1400).look(-170,-4).shot('from_field').look(145,-2).shot('from_paddock')
    w.at(-2950,-2000).look(-174,-4).shot('pasture').at(-4250,-937).look(178,-6).shot('approach')
    w.at(-6950,-2180).look(-90,-12).mark('old_yard',target=Aim.NONE,reply=Aim.NONE,**JAR_START)
    w.at(-4810,-1016).key('R')
    path(w,VILLAGE_ROAD[:4]).look(162,-3).shot('bend',notice=False)
    path(w,VILLAGE_ROAD[4:7]).go(-11950,-510).look(-176,4).shot('street',notice=False,**JAR_START)
    w.go(*VILLAGE_ROAD[7]).go(-13250,-730).look(-66,2).shot('fruit_stall')
    w.go(*VILLAGE_ROAD[-1]).look(-103,-3).shot('pottery_lane',notice=False)
    w.go(-14140,-1250).go(-14350,-1820).go(*YARD).aim(POTTER).key('H').key().wait(.5)
    w.shot('empty_visit',target=Aim.Potter,speaker='Potter',words='Come closer. See how the clay spins on the wheel?',reply=Aim.NONE,**JAR_START)
    w.go(-14350,-1820).go(-14140,-1250).go(*VILLAGE_ROAD[-1])
    w.go(-15100,-625).look(180,-7).shot('edge',notice=True)
    path(w,VILLAGE_ROAD[::-1]).go(-4800,-1016).go(-3594,-766).route('home').go(*STEP)
    return w.mark('back_from_village',notice=False,reply=Aim.NONE,invites=0,mill_familiar=False,**JAR_START)

# The well is solid. Keep the approach and the exit on the open side of it.
SQUARE=(-13880,-435)
RIVER_LANE=[SQUARE,(-13540,-320),(-13540,230),(-13560,820),
            (-13760,1320),(-14060,1820),(-14060,2340),(-13810,2920),(-13850,3520)]
AT_WELL=dict(x=(-13910,-13850),y=(-465,-405),notice=False,river_level=0.)
ON_BANK=dict(x=(-13880,-13820),y=(3490,3550),depth=0,notice=False)

def to_square(w):
    w.key('R').route('-home').go(-4250,-937).go(-4810,-1016)
    return path(w,VILLAGE_ROAD[:-1]).go(*SQUARE).key('R')

def home_from_square(w,label='river_home'):
    path(w.key('R'),VILLAGE_ROAD[-2::-1]).go(-4800,-1016).go(-3594,-766)
    return w.route('home').go(*STEP).mark(label,inside=False,notice=False,river_level=0.,
                                         invites=0,**JAR_START,**MILL_FRESH)

def follow_lane(w):
    w.look(90,14).key('H').wait(.45).shot('well',hud=False,**AT_WELL)
    w.go(*RIVER_LANE[1]).look(96,0).shot('lane_mouth',hud=False,notice=False)
    path(w,RIVER_LANE[2:4]).look(112,-4).shot('green_lane',hud=False)
    path(w,RIVER_LANE[4:6]).look(78,-6).shot('halfway',hud=False,notice=False)
    path(w,RIVER_LANE[6:8]).look(92,-9).shot('reveal',hud=False)
    w.go(*RIVER_LANE[-1]).look(75,-11).wait(.6).shot('river',hud=False,river_level=(.01,1.),**ON_BANK)
    w.look(127,-12).wait(.6).shot('upstream',hud=False,**ON_BANK)
    w.look(-86,-3).shot('river_return',hud=False,**ON_BANK)
    path(w,RIVER_LANE[-2:4:-1]).look(-74,-4).shot('into_town',hud=False)
    path(w,RIVER_LANE[4:2:-1]).look(-110,0).shot('well_return',hud=False)
    path(w,RIVER_LANE[2::-1]).look(90,14).wait(.4).shot('square_again',hud=False,**AT_WELL)
    return w.key('H')

class RiverWalk(Walk):
    def validate(self,states,report):
        super().validate(states,report)
        start,mid,end=(states[n]['distance'] for n in ('well','river','square_again'))
        check(3800<mid-start<4600 and abs((end-mid)-(mid-start))<130,'Unexpected detour or shortcut')
        check(states['river']['river_level']>states['halfway']['river_level']>states['well']['river_level'],
              'The sound of water must build as the bank approaches')

def river_walk():
    return home_from_square(follow_lane(to_square(RiverWalk().wait(.6))))

def river_turn():
    # Leave at the bend without approaching the water. Repeat with no sound or map.
    w=Walk().wait(.6).at(*SQUARE).look(90,14).shot('before_turn',**AT_WELL)
    path(w,RIVER_LANE[1:6]).look(-60,-6).shot('turn_early',notice=False)
    path(w,RIVER_LANE[4::-1]).look(90,14).wait(.35).shot('turned_back',**AT_WELL)
    w.option(18,'Left',8).close().key('H').mark('quiet_well',volume=0,hud=False,**AT_WELL)
    path(w,RIVER_LANE[1:]).look(90,-15).wait(.5).shot('quiet_bank',river_level=0.,volume=0,hud=False,**ON_BANK)
    # Walking beyond the lip must stop at the actual waterline. A held key
    # is deliberate here. An unreachable go target would count as a stalled route.
    w.key('W',2.65).shot('waterline',y=(3739,3752),depth=0.,river_level=0.,volume=0)
    w.go(*RIVER_LANE[-1]).mark('back_from_edge',**ON_BANK)
    path(w,RIVER_LANE[-2:2:-1]).look(-110,0).shot('quiet_return',hud=False,river_level=0.,volume=0)
    path(w,RIVER_LANE[2::-1]).wait(.45).mark('quiet_square',navigation=False,volume=0,**AT_WELL)
    return w.option(22,'Enter').close().reset().mark('quiet_reset',volume=.76,river_level=0.,**FRESH)

class RiverLight(Walk):
    def validate(self,states,report):
        super().validate(states,report)
        check(abs(states['flow']['river_drift']-states['current']['river_drift'])>12,'Current did not advance')
        check(abs(states['river_pause']['river_drift']-states['river_held']['river_drift'])<.001,
              'Current advanced during pause')

def river_light():
    w=RiverLight().wait(.6).at(*SQUARE).key('H').look(48,-4).shot('market_day',hud=False)
    w.at(-13250,-730).look(134,-3).shot('square_day')
    w.at(*RIVER_LANE[3]).look(-110,0).shot('well_view').look(112,-4).shot('beyond_shops')
    w.at(*RIVER_LANE[-1]).look(75,-11).wait(.8)
    w.shot('flow',river_level=(.01,1.),audio_sources=10,**ON_BANK).wait(1.1).shot('current',**ON_BANK)
    w.key('Escape').mark('river_pause',menu=0,river_level=0.).wait(.8).mark('river_held',menu=0,river_level=0.)
    w.key('Escape').wait(.35).mark('river_resumed',river_level=(.01,1.),**ON_BANK)
    w.option(3,'Right',21).close().look(75,-11).wait(.8).shot('river_dusk',preview=20,hud=False)
    path(w.key('R'),RIVER_LANE[-2:2:-1]).look(-110,0).shot('return_dusk',notice=False)
    path(w,RIVER_LANE[2::-1]).look(90,14).wait(.5).shot('well_dusk',**AT_WELL)
    w.at(-13250,-730).look(134,-3).shot('square_dusk')
    return w.option(22,'Enter').close().reset().mark('light_reset',river_level=0.,**FRESH)

LAMP=(-511,-2880,191)
TIN=(-286,-3351,107)
HERBS=(211,-3186,204)
SEAT=(-872,-3360,48)
HOME_START=dict(lamp_lit=True,lamp_open=1.,tin_lid=0.,brush_age=10.,petal_visible=False,on_bench=False,bench_blend=0.,object_audio=0.)

def at_home(w):
    # Continuous walk from the door, taking nothing and inviting nobody.
    w.aim(LAMP).mark('step_lamp',target=Aim.Lantern,door_open=False).look(0,-22).mark('step_latch',target=Aim.Door)
    w.go(-603,-2895).aim(LAMP).mark('lamp_found',target=Aim.Lantern,**HOME_START)
    w.key('H').shot('lantern',hud=False).key().wait(.25).shot('shutter',lamp_lit=False,lamp_open=(.15,.95),object_audio=(.25,.65))
    w.wait(.72).shot('shaded',lamp_open=0.,hud=False).go(-731,-3035).go(-779,-3160)
    w.aim(SEAT).shot('woodwork',lamp_lit=False,hud=False).go(-872,-3212).aim(SEAT).mark('sit_here',target=Aim.Bench)
    w.key().wait(1.15).shot('garden_seat',bench_blend=1.,on_bench=True,hud=False,invites=0,
                            eye_x=-872.,eye_y=-3353.,bearing=(111.9,112.1))
    w.key('W',.26).wait(.55).mark('up_again',on_bench=False,bench_blend=0.,lamp_open=0.)
    w.go(-705,-2984).go(-608,-2886).aim(LAMP).mark('still_shaded',target=Aim.Lantern,lamp_lit=False)
    # Pass the end of the open door before turning back to the window.
    w.key().wait(.96).go(*STEP).enter().go(-194,-2984).go(-260,-3152).go(-286,-3274).aim(TIN)
    w.shot('tin_closed',inside=True,target=Aim.Workbox,tin_lid=0.,lamp_lit=True,hud=False)
    w.key().wait(.25).shot('hinge',tin_lid=(.12,.9),object_audio=(.25,.65)).wait(.9).shot('tin_open',tin_lid=1.,hud=False)
    w.go(-260,-3152).go(-194,-2984).go(-92,-2984).go(80,-2984).go(80,-3186).aim(HERBS)
    w.shot('drying',target=Aim.Lavender,tin_lid=1.,hud=False).key().wait(.37).shot('sprigs',brush_age=(.35,.8))
    w.wait(.55).shot('florets',brush_age=(.9,1.4),petal_visible=True,petal_z=(100.,185.),hud=False).go(80,-2984).go(-92,-2984).leave()
    return w.key('H').mark('home_loop',inside=False,crossings=2,invites=0,greetings=0,tin_lid=1.,
                           lamp_open=1.,on_bench=False,hud=True,brush_age=(3.,10.))

def home_objects():
    return at_home(Walk().wait(.7)).reset().mark('clear_home',**HOME_START,**FRESH)

def home_details():
    # Isolated reverse order, pointer, pause, close, repeated input and evening light.
    def click():return w.do('pointer',.5,.5).key('LeftMouseButton')
    w=Walk().wait(.6).at(119,-3186).aim(HERBS).shot('find_herbs',target=Aim.Lavender)
    click().wait(.34).key('Escape').wait(.9).mark('frozen',menu=0,brush_age=(.25,.7),object_audio=(.15,.6))
    w.key('Escape').wait(.62).key().mark('still_falling',brush_age=(1.,1.8)).wait(2.2)
    w.mark('on_floor',petal_visible=True,petal_z=(22.,22.6),object_audio=0.)
    w.key().wait(.3).mark('brush_again',brush_age=(.25,.6),tin_lid=0.)
    w.wait(1).at(-276,-3198).aim(TIN).shot('sewing_corner',target=Aim.Workbox)
    click().wait(.9).mark('unlatched_tin',tin_lid=1.,invites=0)
    click().wait(.9).mark('shut_tin',tin_lid=0.,greetings=0)
    w.at(-875,-3240).aim(SEAT).shot('garden_bench',target=Aim.Bench)
    click().wait(1).shot('rest',on_bench=True,bench_blend=1.).look(140,4).wait(.25)
    w.mark('look_around',on_bench=True,bearing=(139.9,140.1)).key().wait(.55).mark('risen',bench_blend=0.)
    w.at(-600,-2895).aim(LAMP).option(3,'Left',5).close().wait(.55).shot('lamp_prompt',preview=19,target=Aim.Lantern)
    w.key('H').shot('evening_lit',hud=False)
    click().key().wait(.96).shot('evening_shaded',lamp_open=0.,lamp_lit=False,hud=False)
    w.at(-830,-2990).look(10,-7).wait(.35).shot('shade_pool',hud=False)
    w.at(-600,-2895).aim(LAMP).key().wait(1).at(-830,-2990).look(10,-7).wait(.35)
    w.shot('warm_pool',lamp_open=1.,hud=False).key('H').option(18,'Left',8).close()
    w.at(-600,-2895).aim(LAMP).key().wait(.15).mark('hushed',volume=0,lamp_lit=False,object_audio=0.)
    return w.reset().mark('relit',**FRESH,**HOME_START)

# Check the yard bucket separately from the garden can and the village well.
BUCKETS_HOME=dict(pail=-1,pail_full=False,bucket_visible=False,bucket_water=False,bucket_busy=False,bucket_stream=False,
                  yard_bucket_0=True,yard_bucket_1=True)
YARD_FRESH=dict(spin_age=10.,bell_age=10.,stone_age=10.,oak_door=0.,barn_full=False,pasture_full=False,
                pebble=False,spray=False,ripple=False,wing_roll=-26.,bell_roll=0.,oak_yaw=0.,**BUCKETS_HOME)

def yard_path(w):
    w.go(-665,-2830).look(108,-11).mark('found_bird',target=Aim.Spinner,**YARD_FRESH)
    w.key('H').shot('garden_bird',hud=False).key().wait(.27).shot('flap',target=Aim.Spinner,spin_age=(.31,.61),
            wing_roll=(2.,65.),object_audio=(3.3,3.85)).wait(.5)
    w.shot('turning',spin_age=(.8,1.3),hud=False).go(-574,-2828).go(-545,-2050).go(-448,-1590)
    w.go(-173,-1420).go(385,-1300).go(425,-1210).look(0,-4).mark('open_barn',inside=False,target=Aim.NONE)
    w.go(420,-991).look(3,2).shot('bell_rope',target=Aim.Bell,spin_age=(4.,10.),wing_roll=-26.,hud=False)
    w.key().wait(.23).shot('strike',bell_age=(.30,.53),bell_roll=(-30.,-4.),object_audio=(2.15,2.6))
    w.wait(2.6).shot('bell_still',bell_roll=0.,object_audio=0.).go(425,-1210).go(940,-1210)
    w.go(940,-1280).look(-90,-42).shot('tools',target=Aim.Pail,hud=False,**BUCKETS_HOME)
    w.key().wait(.8).shot('barn_bucket',pail=0,pail_full=False,bucket_visible=True,yard_bucket_0=False)
    w.go(904,-1210).go(152,-1210).go(146,-1880).go(-557,-1920).go(-547,-3012).go(-1011,-3190)
    w.look(180,-25).shot('garden_well',target=Aim.DrawWater,pail=0,water=0).key().wait(1.15)
    w.shot('drawn_bucket',pail=0,pail_full=True,bucket_water=True,water=0).go(-547,-3012)
    path(w,TO_GATE).look(0,-15).shot('open_pen',pail_full=True,sheep='grazing',invites=0)
    w.go(223,-215).go(223,-487).look(-90,-39).shot('pasture_trough',target=Aim.Trough,pasture_full=False)
    w.key().wait(.4).shot('tipping',bucket_busy=True,bucket_visible=True,bucket_stream=True)
    w.wait(1.55).shot('fresh_water',pasture_full=True,barn_full=False,water=0,**BUCKETS_HOME)
    path(w.go(223,-215),TO_GATE[::-1]).look(0,-22).key('H').mark('at_latch',target=Aim.Door,pasture_full=True,invites=0,water=0)
    return w

def oak_path(w):
    path(w.key('R'),TO_STRAY).wait(.5).go(-3458,-5010).go(-3460,-5170).key('R').look(-90,-46)
    w.mark('at_oak',target=Aim.Hollow,oak_door=0.,sheep='following').key('H').shot('little_door',hud=False)
    w.key().wait(.28).shot('opening_oak',oak_door=(.20,.73)).wait(.88)
    w.shot('acorns',oak_door=1.,oak_yaw=(120.9,121.1),invites=0,hud=False)
    w.go(-3460,-5010).key('H').key('R')
    return path(w,TO_STRAY[::-1]).go(*STEP).key('R').mark('oak_home',inside=False,oak_door=1.,invites=0)

def bridge_path(w):
    w.key('R').route('-home').go(-4250,-937).go(-4810,-1016).go(-5019,-1020).key('R')
    w.look(76,-23).mark('on_span',target=Aim.Stone,stone_age=10.).key('H').shot('pebbles',hud=False)
    w.key().wait(.49).shot('airborne',pebble=True,spray=False,ripple=False)
    w.wait(.38).shot('splash',pebble=False,spray=True,ripple=True,hud=False)
    w.wait(.75).shot('rings',ripple=True,spray=False,hud=False).wait(2.1)
    w.shot('clear_water',ripple=False,stone_age=(3.8,5.2)).key('H').key('R')
    w.go(-4800,-1016).go(-3594,-766).route('home').go(*STEP).key('R')
    return w.mark('back_from_span',inside=False,water=0,invites=0,notice=False)

def farm_walk():
    w=yard_path(Walk().wait(.7))
    bridge_path(w).mark('still_full',pasture_full=True,oak_door=0.)
    oak_path(w).mark('after_oak',pasture_full=True,oak_door=1.,inside=False)
    w.invitation().go(-300,-2984).look(28,-14).wait(12)
    w.shot('back_to_supper',pasture_full=True,barn_full=False,oak_door=1.,inside=True,**SEATED)
    return w.reset().mark('begin_again',**YARD_FRESH,**FRESH)

def farm_details():
    # Separate close views and mouse-only trials, in a different order.
    w=Walk().wait(.6)
    def click():return w.do('pointer',.5,.5).key('LeftMouseButton')
    w.at(-3460,-5186).down('C').wait(.55).look(-90,-30).shot('oak_prompt',target=Aim.Hollow)
    click().key().wait(1.).key('H').shot('cups',oak_door=1.,oak_yaw=(120.9,121.1),hud=False)
    click().wait(1).up('C').key('H').mark('shut',oak_door=0.,oak_yaw=0.)
    w.at(-5019,-1020).look(90,-27).shot('rail',target=Aim.Stone)
    click().wait(.38).key('Escape').wait(1.1).mark('suspended',menu=0,stone_age=(.36,.78),pebble=True,spray=False)
    w.key('Escape').wait(.9).key().mark('still_rings',stone_age=(1.2,2.3),ripple=True,pebble=False)
    w.wait(2.6).look(90,-27)
    click().look(58,-19).wait(.72).key('H').shot('water',hud=False,spray=True,ripple=True)
    w.wait(.72).shot('current_rings',hud=False,spray=False,ripple=True).wait(2.)
    w.at(328,-487).look(-90,-42).shot('pen_bucket',target=Aim.Pail,hud=False,**BUCKETS_HOME)
    click().wait(.95).shot('lifted_bucket',pail=1,pail_full=False,yard_bucket_1=False,bucket_visible=True,hud=False)
    click().wait(.95).key('H').mark('returned_bucket',pasture_full=False,**BUCKETS_HOME)
    w.at(408,-995).look(2,-5).shot('bell_prompt',target=Aim.Bell)
    click().wait(.8).key().mark('decay',bell_age=(.9,1.5),object_audio=(1.3,1.97))
    w.wait(2).option(18,'Left',8).close().look(0,-6)
    click().wait(.31).mark('silent_bell',volume=0,object_audio=0.,bell_age=(.3,.6))
    # Teleporting from the bell can arrive before the reaching hand is free.
    w.at(-680,-2800).look(104,-9)
    click().mark('still_reaching',target=Aim.Spinner,spin_age=10.,bell_age=(.64,.89))
    w.wait(.55).shot('bird_prompt',target=Aim.Spinner,right_grip='empty')
    click().wait(.72).key('H').shot('wing',hud=False,volume=0,object_audio=0.,spin_age=(.8,1.25))
    w.key().mark('spinning',spin_age=(1.,1.7)).wait(3.25).mark('resting',wing_roll=-26.)
    w.at(-1490,-2800).aim((-1400,-2720,68)).shot('small_trail',hud=False)
    w.at(-1650,-2710).look(26,-18).shot('healing_border',hud=False)
    w.at(-195,-1400).look(14,7).shot('barn_face',hud=False)
    w.option(3,'Left',5).close().at(-1330,-3020).look(29,0).wait(.5).shot('evening_garden',preview=19,hud=False)
    return w.option(22,'Enter').close().reset().mark('restored_yard',hud=True,**YARD_FRESH,**FRESH)

# The woodland road, square and river remain open without taking an errand.
ROAD_FRESH=dict(mouse_age=10.,chime_age=10.,scale_age=10.,well_age=10.,boat_age=10.,
                mouse_out=False,chime_pitch=0.,pan_z=-444.,pail_z=-553.,well_splash=False,
                boat_y=(3781.,3783.))

def along_road(w):
    w.key('R').route('-home').go(-4250,-937).go(-4810,-1016)
    path(w,VILLAGE_ROAD[:3]).key('H').look(179,-4).shot('woodroad',hud=False,**ROAD_FRESH)
    w.go(-8120,-627).look(-145,-9).shot('fallen_tree',hud=False)
    w.go(-8400,-745).look(-90,-34).shot('knothole',target=Aim.Rustle,hud=False).key()
    w.wait(.21).shot('tap',mouse_out=False,mouse_age=(.27,.41),object_audio=(2.72,3.02))
    w.wait(1.04).shot('visitor',mouse_out=True,mouse_age=(1.32,1.65),hud=False)
    w.wait(1.94).mark('hidden',mouse_out=False,object_audio=0.)
    w.go(-8410,-620).go(*VILLAGE_ROAD[4]).go(-10000,-81).look(149,0).shot('turn',hud=False)
    w.go(-10460,152).look(90,-11).shot('pottery',target=Aim.Chimes,chime_pitch=0.)
    w.key().wait(.48).shot('music',chime_age=(.53,.74),chime_pitch=(3.,30.),object_audio=(2.8,3.25))
    w.wait(3.3).mark('chimes_quiet',chime_pitch=0.,object_audio=0.)
    w.go(*VILLAGE_ROAD[5]).go(*VILLAGE_ROAD[6]).go(-11950,-510).look(-176,4)
    w.shot('arrival',hud=False,notice=False).go(*VILLAGE_ROAD[7]).go(-12755,-730)
    w.look(90,-12).shot('cart',hud=False).go(-12755,-1080).look(-90,-18)
    w.shot('apples',target=Aim.Scales,pan_z=-444.,hud=False).key().wait(.37)
    w.shot('tilt',pan_z=(-460,-451),scale_age=(.42,.62)).wait(.38)
    w.shot('rock',pan_z=(-443,-433)).wait(2.5).mark('level',pan_z=-444.,object_audio=0.)
    return w.go(-12755,-735).go(*VILLAGE_ROAD[-1]).key('R')

def edge_of_water(w):
    w.go(*SQUARE).go(-13698,-307).go(-13698,13).look(-131,-17)
    w.shot('crank',target=Aim.Well,pail_z=-553.,hud=False).key().wait(.72)
    w.shot('wind',pail_z=(-533.,-481.),object_audio=(3.2,3.6))
    w.wait(1.02).shot('pail',pail_z=(-463.,-462.),water=0,hud=False)
    w.wait(1.84).shot('draw',pail_z=-553.,well_splash=True)
    w.wait(.8).mark('still',well_splash=False,water=0,object_audio=0.)
    w.go(-13540,0).key('R').go(*RIVER_LANE[2]).look(109,-4).shot('gardens',hud=False)
    path(w,RIVER_LANE[3:]).go(-13870,3695).key('R').look(90,-52)
    w.shot('tied',target=Aim.Boat,boat_y=(3781.,3783.),hud=False).key().wait(1.46)
    w.shot('sail',boat_y=(3832.,3857.),object_audio=(3.7,4.15),water=0)
    w.wait(.72).shot('drift',boat_y=(3859.,3870.),hud=False)
    w.wait(3.45).shot('moored',boat_y=(3781.,3783.),object_audio=0.,water=0)
    path(w.key('R'),RIVER_LANE[::-1]).key('H').key('R')
    return w.mark('town_again',invites=0,water=0,**AT_WELL)

def lane_walk():
    # Carry Etta’s jar the whole way to the bank, then see the potter.
    w=Walk().wait(.6).aim(CROCK).key().wait(.6).key().wait(1.2).mark('packed',**ON_LOAN)
    edge_of_water(along_road(w)).mark('unchanged',**ON_LOAN,**MILL_FRESH)
    w.key('R').go(*VILLAGE_ROAD[-1]).go(-14140,-1250).go(-14350,-1820).go(*YARD)
    w.look(-90,-21).wait(.6).key().wait(.55).shot('visit',speaker='Potter',reply=Aim.Potter,**ON_LOAN)
    click_reply(w,True).wait(1.25).mark('flowers',**IN_BLOOM)
    w.go(-14350,-1820).go(-14140,-1250)
    path(w,VILLAGE_ROAD[::-1]).go(-4800,-1016).go(-3594,-766).route('home').go(*STEP)
    w.aim(CROCK).key().wait(1.2).mark('brought_back',invites=0,**AT_HOME)
    w.invitation().go(-285,-3000).look(34,-10).wait(11)
    w.shot('after_market',water=0,**SEATED,**AT_HOME)
    return w.reset().mark('again',**ROAD_FRESH,**FRESH,**JAR_START)

def lane_details():
    # Pointer with independent starting positions, pause and repeat during motion.
    w=Walk().wait(.7)
    def click():return w.do('pointer',.5,.5).key('LeftMouseButton')
    w.at(-13870,3715).down('C').wait(.5).look(90,-47).shot('boat_hint',target=Aim.Boat)
    click().wait(.75).key('Escape').wait(.85).mark('hold',menu=0,boat_age=(.8,1.18))
    w.key('Escape').wait(.5).key().mark('moving',boat_age=(1.4,2.2),boat_y=(3820,3868))
    w.wait(4.35).key('H').shot('up_close',boat_y=(3781.,3783.),hud=False).up('C').key('H')
    w.at(-13710,-167).wait(.6).look(110,-21).shot('well_hint',target=Aim.Well)
    click().wait(1.5).key('H').shot('duck',pail_z=(-463.,-462.),hud=False)
    w.key().mark('still_full',well_age=(1.7,2.4)).wait(2.8).key('H')
    w.at(-12740,-1100).look(-95,-18).shot('scale_hint',target=Aim.Scales)
    click().wait(.36).mark('down',pan_z=(-460.,-451.)).wait(3.)
    w.at(-8400,-750).look(-90,-34).shot('mouse_hint',target=Aim.Rustle)
    click().wait(.98).key('H').shot('whiskers',mouse_out=True,hud=False)
    w.wait(2.5).key('H').at(-10460,142).look(90,-12).shot('chime_hint',target=Aim.Chimes)
    click().wait(.48).mark('sound',chime_pitch=(3.,30.),object_audio=(2.8,3.25))
    w.wait(3.4).option(18,'Left',8).close().look(90,-12)
    click().wait(.45).mark('muted',volume=0,object_audio=0.,chime_age=(.45,.7))
    w.key('H').at(-12733,-456).look(90,-30).wait(.25).shot('baker',hud=False)
    w.option(3,'Left',5).close().at(-11950,-510).look(-176,4).wait(.65)
    w.shot('street_dusk',preview=19,hud=False).at(-13698,13).look(-131,-17)
    click().wait(1.75).shot('blue_hour',pail_z=(-463.,-462.),volume=0,hud=False)
    w.option(22,'Enter').close().reset()
    return w.mark('clean',hud=True,**ROAD_FRESH,**FRESH,**JAR_START)

# Same road and errand rules. Passing through or waiting is sufficient.
class StreetWalk(Walk):
    def validate(self,states,report):
        super().validate(states,report)
        if 'stopped' in states:
            for key in ['baker_time','loaf_height','street_wind','awning','baker_pitch']:
                check(abs(states['stopped'][key]-states['held'][key])<.001,key+' moved while paused')
            for key in ['street_wind','awning','baker_time']:
                check(abs(states['hello'][key]-states['busy'][key])>.005,key+' did not move')
        if 'hover' in states:
            for key in ['kingfisher','bird_y']:
                check(abs(states['hover'][key]-states['hold_flight'][key])<.001,key+' moved during pause')

def meet_baker(w):
    return (w.at(-13286,275).look(10,-16).wait(.65)
            .shot('hello',baker_look=(.98,1.),baker_pitch=(-14,19),market_level=(.0001,1.),hud=False)
            .wait(3.35).shot('busy',baker_look=0.,baker_pitch=(-39,-22),hud=False))

def market_life():
    w=StreetWalk().wait(.65).mark('undisturbed',market_level=0.,woods_level=0.,**FRESH)
    meet_baker(w.key('H')).key('Escape').mark('stopped',menu=0,market_level=0.)
    w.wait(.8).mark('held',menu=0,market_level=0.).key('Escape').wait(1.1)
    w.mark('no_repeat',baker_look=0.,market_level=(.0001,1.),**JAR_START)
    w.go(-13540,230).go(-13560,820).look(-56,-3).shot('farther',baker_look=0.)
    w.go(-13540,230).go(-13286,275).look(10,-16).shot('recognized',baker_look=(.65,1.))
    w.go(-13360,275).go(-13360,554).go(-13232,554).wait(.5).look(-5,-9).shot('bird_study',hud=False)
    w.at(-12755,-404).look(90,-27).shot('flour',hud=False)
    w.at(-13962,-2351).down('C').wait(.5).look(-85,-49).shot('shards',hud=False).up('C')
    w.at(-13698,13).wait(.6).look(-131,-17).key().wait(.19).shot('grip',target=Aim.Well,visible_arms=1)
    w.wait(.15).shot('turning',visible_arms=1).wait(4.5)
    w.at(-11950,-510).look(-176,4).shot('main_street',hud=False).wait(1.2).shot('breeze',hud=False)
    w.look(146,25).shot('flue',hud=False)
    w.option(18,'Left',8).close().at(-13350,110).look(40,0).wait(.8).mark('quiet_market',volume=0,market_level=0.)
    w.at(-7300,-610).wait(.4).mark('quiet_woods',woods_level=0.,volume=0)
    w.option(22,'Enter').close().reset().wait(.3).mark('home',market_level=0.,woods_level=0.,**FRESH)
    return w

def wild_banks():
    w=StreetWalk().wait(.62).key('H')
    w.at(-7293,-611).look(179,-9).wait(.45).shot('feeding',flock=-1.,woods_level=(.0001,1.),market_level=0.)
    w.at(-7450,-613).look(169,-10).wait(.26).shot('flutter',flock=(.34,.77))
    w.wait(1.6).look(153,-4).shot('branch',flock=1.4)
    w.at(-7180,-627).wait(1.65).mark('settled',flock=-1.)
    w.at(-13856,3575).look(85,-14).wait(.4).shot('waiting',kingfisher=-1.,market_level=0.,bird_ring=False)
    w.at(-13856,3630).wait(.63).shot('launch',kingfisher=(.55,.78))
    w.key('Escape').mark('hover',menu=0).wait(.7).mark('hold_flight',menu=0)
    w.key('Escape').wait(.68).shot('dive',bird_ring=True,kingfisher=(1.4,2.05))
    w.wait(1.05).shot('skim',kingfisher=(2.4,3.2))
    w.wait(2.1).shot('far_rock',kingfisher=(4.35,5.58),bird_y=(4750,4830),bird_ring=False)
    w.wait(4.8).shot('upstream_return',kingfisher=(9.,10.6)).wait(3.)
    w.at(-13775,3660).look(83,-15).shot('perch',kingfisher=-1.,bird_y=(3800,3840))
    w.at(-13870,3715).down('C').wait(.6).look(90,-47).key().wait(.15)
    w.shot('nudge',target=Aim.Boat,visible_arms=1,kingfisher=-1.).wait(5.9).up('C')
    w.at(-13850,3410).wait(.4).at(-13856,3630).wait(.53).mark('second',kingfisher=(.41,.74))
    return w.reset().wait(.35).mark('river_reset',kingfisher=-1.,flock=-1.,bird_ring=False,**FRESH)

def market_time():
    # Thirty real seconds at a single viewpoint, with no input during the sample.
    w=Walk().wait(1).at(-13457,49).key('H').look(39,-7).wait(1.)
    w.mark('watch_start',hud=False,market_level=(.0001,1.)).wait(30.)
    return w.mark('watch',hud=False,market_level=(.0001,1.),baker_look=0.,**JAR_START)

def installed():
    w=Walk().wait(.8).shot('doorstep',**FRESH,distance=0,pace=328,rate=12,cursor=True,locked=False,door_open=False)
    w.key('R').route('toLake').look(65,-22).down('E').wait(1.13)
    w.mark('installed_dip',can_dip=1,can_rim=(66,70),can_ripple=True).wait(.87).up('E').wait(.1)
    w.shot('can',water=1,can_full=True)
    w.route('-toLake').key('R').look(0).shot('door',water=1,target=Aim.Door).do('pointer',.5,.5).key('LeftMouseButton').wait(.75).mark('unlatched',door_angle=1,door_uses=1)
    w.invitation().look(-123,-11).wait(.2).shot('look',invites=1,water=1,woman='glance')
    w.go(-285,-3000).look(34,-10).wait(11).shot('joined',**SEATED,bowl_a=2,bowl_b=3,water=1,seated_s=(8,12))
    his_chair(w).key().wait(3).shot('at_table',at_supper=True,water=1,**ONION,**SEATED)
    w.key().wait(.6).go(-300,-2900).go(-300,-2984)
    w.go(*STEP).look(180).shot('out',inside=False,crossings=2,**SEATED,water=1,at_supper=False,**ONION)
    near_row(w).key().wait(1.65).shot('wet',bed_0='wet',pours=1,**SEATED)
    morning(w).shot('ready',bed_0='ripe',bed_1='dry',**SEATED,**ONION)
    w.key().wait(.23).mark('installed_stalk',right_grip='stalk',picked=0,stem_error=(0,.08))
    w.wait(.87).shot('harvest',bed_0='bare',bunches=1,**SEATED)
    w.key().wait(1).mark('resown',bed_0='dry',sown=1,**SEATED)
    w.go(*STEP).enter().go(-78,-3030).go(-6,-3154).aim([-6,-3272,124]).key().wait(1)
    w.mark('remembered',shared=1,recipe=1,served_recipe=0,bowl0_roots=0,bowl1_roots=0,
           kitchen_reply=False,**OVERNIGHT,**SEATED,**ONION)
    w.go(-95,-2984).go(-194,-2984).go(-260,-3152)
    morning(w).aim(SEEDS).shot('saved_seeds',target=Aim.Seeds,**ON_BOARD,**SEATED,**NEW_LUNCH)
    w.key().wait(1).mark('collected',**IN_PACK,**SEATED,**NEW_LUNCH)
    blanket_shelf(pen(flock(w.reset().key('R')))).mark('installed_shelf',target=Aim.Blanket,folded=True).key().wait(1)
    w.key('H').shot('fold_in_hand',hud=False,carry_wool=True,wool_drop=(1.90,1.92),
                    wool_left=(0.,.01),wool_right=(0.,.01))
    w.key().wait(.95).mark('fold_returned',folded=True,carry_wool=False,weight_contacts=1,home_contact=13)
    w.key().wait(1).key('H')
    back_to_ewe(w).mark('installed_blanket',target=Aim.Pat,supply='blanket',carry_wool=True)
    w.key().wait(2.9).shot('tucked_in',sheep='settled',warm=True,covered=True,rest=(.98,1))
    w.go(-780,-215)
    morning(w).go(-435,-215).aim(EWE).wait(6.6).shot('familiar',familiar=True,offer_cheek=1)
    to_step(by_window(w.reset()).key()).look(175,-9).key('B').wait(.64).shot('bread_and_cheese',jam_visible=False,**UNWRAPPED,**grips('cloth','cloth'))
    w.key().wait(3.85).mark('lunch_finished',**SPENT,**grips())
    collect(w.reset().key('R'))
    pantry(path(w,TO_FRUIT[::-1]).go(*STEP).enter()).key().wait(1).mark('berries_home',**LEFT_FRUIT)
    morning(w).aim(PANTRY).key().wait(1).mark('packed_jam',jam_packed=True,**BARE_DISH)
    w.go(-194,-2984).go(-260,-3152).aim(PARCEL).key().wait(.96)
    to_step(w).look(174,-8).key('B').wait(.7).shot('jam',jam_visible=True,jam_packed=True,**UNWRAPPED)
    neighbor_walk(w.reset())
    mill_round_trip(w.reset())
    home_from_square(follow_lane(to_square(w.reset())))
    at_home(w.reset())
    yard_path(w.reset())
    bridge_path(w)
    oak_path(w)
    home_from_square(edge_of_water(along_road(w.reset())),'from_market')
    meet_baker(w.reset().key('H'))
    w.at(-13856,3630).look(85,-14).wait(1.38).shot('dive',bird_ring=True,hud=False)
    installed_chamomile(w.key('H').reset())
    installed_kitchen(installed_garden(w.reset()))
    installed_pasture(w)
    installed_road(w.reset())
    installed_footing(w.reset())
    for step in catalog().installed:
        step(w.reset())
    installed_residents(w.reset())
    installed_distant(w.reset())
    installed_reacts(w.reset())
    return w.reset().shot('fresh',hud=True,recipe=0,seed_type=-1,held_mark=0,kitchen=False,kingfisher=-1.,flock=-1.,baker_look=0.,**ROAD_FRESH,**YARD_FRESH,**HOME_START,**MILL_FRESH,**JAR_START,**NEW_BERRIES,distance=0,door_open=False,door_uses=0,cursor=True,locked=False,**FRESH,**GARDEN_START,**NEW_PEN,**NEW_LUNCH,**EMPTY_TABLE)

def navigation():
    w=Walk().key('R')
    for i,p in enumerate(TRAILS['toLake']):
        w.go(*p,23)
        if i==7:w.look(150,-10).shot('pasture')
        if i==31:w.look(68,-8).shot('approach')
    w.look(65,-16).key('Q').shot('no_water',water=0,berries=0)
    for i in range(len(TRAILS['toLake'])-1,-1,-1):
        w.go(*TRAILS['toLake'][i],23)
        if i in (28,22,19,16,13,10,8,5):
            w.aim((-82,-2984,412)).shot('roof_%02d'%i,**FRESH)
    return w.look(0,-20).key('Q').shot('empty_can',**FRESH)

def keys():
    w=Walk().key('W',1).mark('forward',distance=(327,329),stamina=1).reset()
    w.down('W').down('Up').wait(1).up('W').up('Up').mark('combined',distance=(327,329)).reset()
    w.down('W').down('D').wait(1).up('W').up('D').mark('diagonal',distance=(327,329)).reset()
    # Four 30 Hz ticks in each direction stay on the clear part of the step.
    w.key('Left',.13).key('Right',.13).key('Up',.13).key('Down',.13).mark('arrows',distance=(174,176),x=(-501,-499),y=(-2985,-2983))
    w.key('A',.13).key('D',.13).key('W',.13).key('S',.13).mark('letters',distance=(349,351),x=(-501,-499),y=(-2985,-2983))
    w.reset().option(2,'Left',4).close().mark('still_clock',rate=0,clock=(16.7,16.72))
    w.down('W').wait(.5).up('W').mark('still_move',clock=(16.7,16.72),distance=(163,165))
    w.option(10).mark('drain_only',drain=.16,recovery=.2,stamina=1,pace=328)
    w.option(11).mark('recovery_only',drain=.16,recovery=.22,stamina=1,pace=328)
    return w.option(22,'Enter').close().reset().mark('restored',rate=12,**FRESH)

def homefront():
    # Keep the approach on the porch side of the new garden well.
    w=Walk().wait(.65).go(-1180,-3000).go(-1320,-3110).look(8,10).shot('cottage',door_open=False,door_angle=0,resolution='1920x1080')
    w.go(-1180,-3000).go(*STEP).look(0,-22).shot('latch',target=Aim.Door).key().wait(.78)
    w.shot('open',door_open=True,door_uses=1,door_angle=1).key().wait(.78).mark('shut',door_open=False,door_angle=0)
    w.do('pointer',.5,.5).key('LeftMouseButton').wait(.75).mark('click',door_open=True,door_uses=3)
    w.enter().look(180,-20).key().mark('clearance',inside=True,door_open=True,door_uses=3)
    w.go(-209,-2975).look(180,-13).key().wait(.75).shot('inside',door_angle=0,door_uses=4,target=Aim.Door)
    w.key().wait(.75).mark('reopen',door_open=True,door_angle=1,door_uses=5)
    w.go(-156,-3122).aim([-178,-3260,120]).shot('mending',target=Aim.Greet)
    w.key('LeftMouseButton').wait(.66).aim([-178,-3260,129]).shot('silver',greetings=1,woman='mending',invites=0)
    w.go(-164,-3166).aim([-178,-3260,129]).key('H').shot('portrait',greetings=1).key('H')
    w.go(-158,-3181).aim([-178,-3260,132]).key('H').shot('expression',target=Aim.Greet,greetings=1).wait(3.4)
    w.shot('sewing_again',greetings=1,woman='mending',invites=0).key('H')
    w.go(-184,-2984).leave().go(-837,-2769).aim([-870,-2605,20]).mark('plot',target=Aim.Garden)
    w.key().wait(.26).shot('leaves',plants=1).reset().mark('again',plants=0,greetings=0,door_angle=0,door_uses=0)
    # Isolated close approaches, separate from the sheep and farm routes.
    w.at(-3380,-4310).look(-90,-27).mark('wool',target=Aim.Pat).key('LeftMouseButton').wait(.24)
    w.shot('pet',pats=1,invites=0)
    w.at(-452,-1370).look(8,7).shot('hayloft')
    w.at(425,-1210).look(0,-4).shot('barn',target=Aim.NONE).go(835,-1210).go(835,-1280).look(-90,-39)
    w.mark('barn_trough',target=Aim.Trough).key().mark('needs_water',barn_full=False,hint='I can top this up with a bucket from the well.')
    w.at(50,-3070).aim([153,-3070,166]).mark('height',target=Aim.Post)
    w.key().mark('stool',hint='She had to stand on the stool for the last few marks.')
    w.at(-6,-3135).aim([-6,-3272,110]).mark('pot',target=Aim.Pot)
    w.key().mark('onions',hint='Onions browning in butter. I know that smell.')
    w.at(-95,-2880).aim([-60,-2750,110]).key().mark('table',target=Aim.Table,invites=0,hint='The blue bowls are on the shelf by the window.')
    w.reset().go(-1180,-3000).go(-1320,-3110).look(8,10).option(3,'Left',5).close().key('H')
    return w.wait(.5).shot('porch_dusk',preview=19,hud=False,door_open=False)

def pointer(width=1280, height=720):
    free=dict(cursor=True,locked=False,drag=False,temporary_capture=True)
    w=Walk().wait(.6).mark('launch',heading=180,rate=12,**free)
    w.do('axis','MouseX',100).wait(.18).mark('browse',heading=180,**free)
    w.do('pointer',.5,.5).down('LeftMouseButton').do('axis','MouseX',100).wait(.16)
    w.mark('turn',drag=True,heading=(192.9,193.1)).up('LeftMouseButton').wait(.1)
    w.do('axis','MouseX',100).wait(.18).mark('released',heading=(192.9,193.1),hint='',**free)
    w.down('LeftMouseButton').do('axis','MouseX',50).wait(.1).key('Tab').up('LeftMouseButton')
    w.shot('pause',menu=0,hide_drag=False,**free).key('Escape').mark('play',menu=-1,**free)
    w.down('LeftMouseButton').do('axis','MouseX',50).wait(.1).do('deactivate',1).wait(.2)
    w.mark('switched',menu=0,hide_drag=False,**free).key('Escape')
    w.option(1).option(2,'Right',22).mark('fast_clock',rate=78,pace=348).option(2,'Enter')
    w.shot('reset_clock',rate=12,pace=348,menu=2).option(2,'Right').do('pointer',*menu_point(width,height,.55,.334))
    w.key('LeftMouseButton').mark('clock_click',rate=12,pace=348,menu=2).close()
    w.at(2125,5734).look(65,-22).do('pointer',.5,.5).key('LeftMouseButton',.5).wait(.62)
    w.mark('cancel',water=0,fill_level=0,**free).key('LeftMouseButton',1.95)
    return w.shot('water_click',water=1,can_full=True,**free)

def canopy_walk():
    from canopy_walk import canopy_walk as matched_groves
    return matched_groves()
