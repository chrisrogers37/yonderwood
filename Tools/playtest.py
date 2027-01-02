import sys
import time
import json
from pathlib import Path
import scenarios
from build import version,ROOT
from probe import CODES, app_at,run

def test(name,app=None,output=None,*,shortcut=False):
    walk=getattr(scenarios,name)()
    if app is None:app=app_at(ROOT/'Builds'/version())
    if output is None:output=ROOT/'Evidence'/version()/(name+'-'+str(time.time_ns()))
    print('Testing',app,'at',output,flush=True)
    result=run(app,output,walk.text(),walk.validate,seconds=600, fixed=name not in ('village_cost','market_time','performance','window'),
               fps=getattr(walk,'fps',30), shortcut=shortcut,
               detail=name in ('storm_walk','valley_weather_views','valley_weather_motion','climate_crossing','forecast_walk','climate_walk','bend_walk','place_sound_walk','village_kit','readable_river','canopy_walk','settlement_walk','settlement_reverse','portable_walk','distant_walk','nearby_walk','place_walk','world_reacts_walk','footing_walk','weight_walk','resident_walk','free_hand_walk','offer_walk','placement_walk','contact_walk','village_motion','village_views','homestead_motion','homestead_walk','homestead_details','homestead_views','weather_views','weather_motion','medieval_views','landscape_views','road_walk','travel_pace','pasture_stay','pasture_controls','hands_stress','spoon_angles','living_kitchen','kitchen_choices','living_garden','garden_return','garden_binding_walk','chamomile','herb_details','market_life','wild_banks','market_time','lane_walk','lane_details','farm_walk','farm_details','home_objects','home_details','river_walk','river_turn','river_light','village','mill_walk','mill_visit','mill_light','borrowed_jar','potter_visit','jar_choices','installed','preserves','jam_clock','berry_trail','seeds','seeds_lunch','care','homefront','garden','picnic','lunch','arms','shared_supper','candlelight'),native_window=name=='window')
    return result

if __name__=='__main__':
    raise SystemExit(CODES[test(sys.argv[1])['result']])
