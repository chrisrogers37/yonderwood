"""Exercise the pause menu through real controller events in an isolated rehearsal."""


def menu_point(width, height, u, v):
    """Convert a position on the 16:9 menu to a fraction of the whole viewport."""
    scale = min(width / 1280, height / 720)
    return (.5 + (u - .5) * 1280 * scale / width,
            .5 + (v - .5) * 720 * scale / height)


def menu_walk(width=1280, height=720):
    from scenarios import Walk

    w = Walk()

    def click(slot, x=704):
        # Target visible slots, independently of which item the game scrolls into them.
        y = 164 + 39 * slot
        point = menu_point(width, height, x / 1280, y / 720)
        return w.do('pointer', *point).key('LeftMouseButton')

    w.option(0, count=0).mark('opened', menu=0, pace=328, rate=12, use_key='E',
                              active_rate=0, resolution=f'{width}x{height}')
    w.key('Up').shot('last', menu=24).key('Down').mark('first', menu=0)
    w.option(1).option(2).mark('changed', menu=2, pace=348, rate=15)
    w.option(2, 'Enter').shot('key_reset', menu=2, rate=12, pace=348, active_rate=0)
    w.option(21, 'Enter').shot('capture', menu=21, use_key='E')
    w.key('B').mark('conflict', menu=21, use_key='E')
    w.key('F').shot('key_bound', menu=21, use_key='F')

    # Use only pointer selection from here. Never confirm a protected row.
    click(7).key('Escape').mark('cancelled', menu=21, use_key='F')
    click(7).key('E').shot('click_bound', menu=21, use_key='E')
    for row in (22, 23, 24):
        click(row - 14, 1017).mark(f'protected_{row}', menu=row, pace=348)

    # Click the first visible item repeatedly until the top of the list is in view.
    for row in (14, 9):
        click(0).mark(f'back_{row}', menu=row)
    # The wait row applies on a body click without leaving pause.
    click(0).mark('back_4', menu=4, clock=18., active_rate=0)
    click(1, 952).mark('slower', menu=1, pace=328)
    click(1, 1017).mark('faster', menu=1, pace=348)
    click(2, 1017).mark('fast_clock', menu=2, pace=348, rate=15)
    click(2).shot('click_reset', menu=2, rate=12, pace=348, active_rate=0)
    for row in (10, 15, 20, 24):
        click(10).mark(f'forward_{row}', menu=row, pace=348)
    w.key('Down').mark('wrapped', menu=0)
    click(0).shot('resumed', menu=-1, pace=348, rate=12, use_key='E', active_rate=12)
    w.index = -1
    return w
