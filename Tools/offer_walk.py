"""Exercise the four object prompts through real controller input at fixed 30 fps."""
from interaction_ids import Aim


def offer_walk():
    from scenarios import CROCK, FRESH, HERBS, HOME_START, JAR_START, SEAT, STEP, Walk

    w = Walk()
    mouse = 'LeftMouseButton'
    unavailable = dict(offer_ready=False, offer_verb='')
    sit = dict(target=Aim.Bench, offer_ready=True, offer_verb='Sit a while', on_bench=False)
    brush = dict(target=Aim.Lavender, offer_ready=True, offer_verb='Brush the lavender')
    spin = dict(target=Aim.Spinner, offer_ready=True, offer_verb='Spin the little bird')
    ring = dict(target=Aim.Bell, offer_ready=True, offer_verb='Ring the yard bell')
    visible = dict(hud=True, prompts=True, use_key='E', hint='', menu=-1)
    line = dict(reply=Aim.NONE, speaker='Etta', words='Leave it on the step for now.', active_rate=1)

    def click(x=.5):
        return w.do('pointer', x, .5).key(mouse)

    def decline(name):
        w.aim(CROCK).key().wait(.4).mark(name + '_choice', reply=Aim.Crock, active_rate=1,
                                        **unavailable, **JAR_START)
        w.key('B').mark(name + '_line', **line, **JAR_START)

    # Isolate the declined jar line. The fixture jump keeps the same speech
    # timer running through each test, including the no-input control.
    crouching = dict(target=Aim.Bench, stance=(106, 107), on_bench=False, **line, **unavailable)
    for mode in ('idle', 'use', 'pointer'):
        if mode != 'idle':
            w.reset()
        w.wait(.6)
        decline(mode)
        w.at(-875, -3240).down('C').wait(.5).aim(SEAT).mark(mode + '_before', **crouching)
        if mode == 'use':
            w.key()
        elif mode == 'pointer':
            click()
        else:
            w.wait(.055).wait(.055)
        w.wait(.1).mark(mode + '_after', snap=mode == 'pointer', hud=True, **crouching)
        w.look(25, 0).mark(mode + '_away', target=Aim.NONE, on_bench=False, **line, **unavailable)
        w.up('C').wait(.6)

    # An available action still takes priority over the tail of the line.
    seated = dict(target=Aim.NONE, on_bench=True, bench_blend=1., words='', active_rate=12, **unavailable)
    w.aim(SEAT).shot('bench_offer', **visible, **sit, **line)
    w.key().wait(1).shot('bench_seated', hud=True, **seated)
    w.key().mark('rising', on_bench=False, bench_blend=(.4, .9), **unavailable)
    w.wait(.55).aim(SEAT).mark('bench_again', bench_blend=0., **sit)
    click().wait(1).mark('bench_clicked', **seated)
    w.key().wait(.55).aim(SEAT)

    # Sidestep beyond the allowed approach, then walk back into range.
    w.key('A', .4).aim(SEAT).key().mark('wrong_side', x=(-1008, -1004), on_bench=False,
                                        **unavailable)
    w.go(-875, -3240).aim(SEAT).down('D').wait(.04).key()
    w.mark('walking', target=Aim.Bench, on_bench=False, **unavailable)
    w.up('D').wait(.2).aim(SEAT).mark('stopped', **sit)
    hint = 'She leaves my lunch by the window beside her chair.'
    w.down('C').wait(.5).aim(SEAT).key('B').key()
    w.mark('hint_use', hint=hint, target=Aim.Bench, on_bench=False, **unavailable)
    click().mark('hint_click', hint=hint, target=Aim.Bench, on_bench=False, **unavailable).up('C')

    # The short reach ends before the lavender can be brushed again.
    w.reset().at(119, -3186).aim(HERBS).shot('lavender_offer', brush_age=10., **visible, **brush)
    brushing = dict(target=Aim.Lavender, **unavailable)
    w.key().wait(.37).shot('lavender_brushed', hud=True, brush_age=(.4, .65),
                           petal_visible=True, **brushing)
    click().mark('brush_reach', brush_age=(.55, .85), **brushing)
    w.wait(.35).at(*STEP)
    decline('jar')
    w.at(119, -3186).aim(HERBS).mark('brush_cooling', brush_age=(1.7, 2.5), **brushing, **line)
    w.key().mark('brush_use', brush_age=(1.9, 2.7), **brushing, **line)
    click().shot('lavender_line', hud=True, brush_age=(2., 2.95), **brushing, **line)
    w.wait(1).mark('brush_again', brush_age=(3., 4.), **brush, **line)
    click().wait(.34).key('Tab').wait(3.2)
    w.mark('brush_paused', menu=0, active_rate=0, brush_age=(.3, .65), words='', **brushing)
    w.key('Tab').wait(.6).key().mark('brush_resumed', menu=-1, brush_age=(1., 1.8), **brushing)

    # Start a fresh reach and face a different, otherwise ready object.
    w.wait(2.2).key().at(-680, -2800).look(104, -9)
    click().mark('busy_hand', target=Aim.Spinner, brush_age=(.4, .8), spin_age=10., **unavailable)
    w.wait(.65).option(6).close().wait(.3)
    w.shot('bird_offer', assistant=2, highlight=True, spin_age=10., **visible, **spin)
    w.do('pointer', .5, .5).down(mouse).wait(.16).do('axis', 'MouseX', 100).wait(.2)
    w.mark('dragging', drag=True, spin_age=10.).up(mouse).wait(.2).look(104, -9)
    w.mark('released', drag=False, spin_age=10., **spin)
    click(.95).mark('missed_bird', spin_age=10., **spin)
    spinning = dict(target=Aim.Spinner, **unavailable)
    w.key().wait(.27).shot('bird_spinning', hud=True, spin_age=(.31, .61),
                           wing_roll=(2., 65.), **spinning)
    click().mark('bird_reach', spin_age=(.5, .85), **spinning)
    w.wait(2.95).key().mark('bird_cooling', spin_age=(3.5, 3.98), **spinning)
    w.wait(.5).mark('bird_again', wing_roll=-26., **spin)
    click().wait(.72).mark('bird_clicked', spin_age=(.7, 1.), **spinning)

    w.at(408, -995).look(2, -5).wait(.3).shot('bell_offer', bell_age=10., **visible, **ring)
    ringing = dict(target=Aim.Bell, **unavailable)
    w.key().wait(.23).shot('bell_ringing', hud=True, bell_age=(.3, .53),
                          bell_roll=(-30., -4.), object_audio=(2.15, 2.6), **ringing)
    click().wait(1.85).key().mark('bell_cooling', bell_age=(2.4, 2.77), **ringing)
    w.wait(.5).mark('bell_again', bell_roll=0., **ring)
    click().wait(.8).mark('bell_clicked', bell_age=(.8, 1.1), **ringing)

    w.wait(2.1).option(21, 'Enter').key('F').close().key()
    w.shot('bell_remapped', hud=True, use_key='F', bell_age=(2.8, 4.), **ring)
    w.key('H').mark('hidden', hud=False, **ring).key('F')
    w.mark('hidden_ring', hud=False, bell_age=(.05, .3), **ringing)
    w.key('H').option(14).option(18, 'Left', 8).close().wait(3)
    w.down('D').wait(.04).mark('walking_bell', hud=True, prompts=False, y=(-975, -971), **ring)
    w.down('F').wait(.03).up('D').up('F').wait(.4)
    w.mark('silent_ring', volume=0., object_audio=0., prompts=False, bell_age=(.35, .65), **ringing)

    # Check a carried bowl separately from the transient hand animation.
    w.option(22, 'Enter').close().reset().enter().take().at(119, -3186).aim(HERBS)
    w.key().mark('occupied', carried=True, brush_age=10., **unavailable)
    return w.reset().mark('fresh', use_key='E', prompts=True, hud=True, spin_age=10.,
                          bell_age=10., **FRESH, **HOME_START, **JAR_START)
