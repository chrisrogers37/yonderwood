"""Check both ways through the cottage and both sides of the loft shutters."""
from check_catalog import Case, Feature
from cottage_walk import cottage_walk, installed_cottage

FEATURE = Feature(
    order=210,
    cases=(Case(cottage_walk, detail=True,
                evidence=('entry', 'patio', 'wardrobe', 'shutter', 'closed', 'down',
                          'outside_closed', 'supper', 'day_window', 'dusk_window')),),
    tests=('test_cottage_walk.py',),
    depends=('homestead_walks.py', 'world_reacts_walk.py', 'test_homestead.py', 'interaction_ids.py'),
    installed=installed_cottage,
)
