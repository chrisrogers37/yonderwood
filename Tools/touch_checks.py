"""Bounds for measurements of a closed hand in the packaged game."""
from math import nextafter


def held(side, profile):
    """Return Walk expectations for a closed grip. Distances are in centimetres."""
    if side not in ('left', 'right') or profile not in ('bail', 'upright', 'rung'):
        raise ValueError((side, profile))
    # Walk ranges are inclusive. The nail dot and thumb slope have strict limits.
    nail = .85 if profile == 'upright' else .65
    bounds = dict(wrist_width=(6.5, 7.6), wrist_depth=(4.52, 5.4), palm_width=(9.48, 10.8),
                  skin=(0., .08), nail_out=(nextafter(nail, 1.), 1.))
    if profile == 'upright':
        bounds.update(thumb_height=(3., 4.5), thumb_drop=(-1., nextafter(.5, 0.)))
    else:
        # A higher thumb braces the rung. Catch a stale bake after a grip change.
        bounds['thumb_height'] = (2.3, 2.9) if profile == 'rung' else (1.6, 2.2)
    return {side + '_' + key: value for key, value in bounds.items()}
