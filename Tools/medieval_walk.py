"""Architecture views shot from the yard, square and work areas in three lights."""

from landscape_walk import matched_views

# The player turns along the shortest arc. Keep consecutive headings within
# half a turn, including the jump from the last view back to the gate.
VIEWS = (
    # Name, x, y, ground z (cm), heading, pitch (degrees)
    ('gate', -9397.27, -3714.23, -300, 266, 3),
    ('farmhouse', -9500, -4710, -300, 290, 12),
    ('gable', -8400, -4860, -300, 226, 4),
    ('market', -11947.64, -508.74, -560, 184, 5),
    ('fruit', -13249.11, -730.07, -560, 294, 9),
    ('bakery', -13750, 310, -560, 360, 7),
    ('workshop', -14141.51, -1254.55, -560, 262, 5),
    ('kiln', -14800, -1820, -560, 270, 8),
    ('shelves', -13904, -2150, -560, 270, 12),
    ('wheel', -3970, 900, -365, 92, 4),
    ('mill', -5279.71, -70.39, -396.49, 67, 6),
    ('hoist', -4040, 500, -365.02, 108, 12),
)


def medieval_views():
    return matched_views(VIEWS)
