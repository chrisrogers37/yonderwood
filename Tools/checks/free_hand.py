"""A Free Hand, from the barn to the well and back."""
from check_catalog import Case, Feature
from free_hand_walk import free_hand_walk, installed_pail

FEATURE = Feature(
    order=100,
    cases=(Case(free_hand_walk, detail=True, evidence=('waiting', 'tended', 'recovered', 'restart')),),
    rules=('pail_weight', 'support_transfer', 'pail_offer'),
    tests=('test_free_hand_walk.py',),
    depends=('homestead_walks.py', 'test_homestead.py'),
    installed=installed_pail,
)
