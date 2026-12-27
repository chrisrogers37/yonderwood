"""Run through the installed editor once to author the empty farm level and vertex materials."""
import unreal as ue

tools = ue.AssetToolsHelpers.get_asset_tools()
assets = ue.EditorAssetLibrary
edit = ue.MaterialEditingLibrary
prop = ue.MaterialProperty
folder = '/Game/Farm'

def make_material(name, unlit=False, wind=False, grain=False):
    if assets.does_asset_exist(folder+'/'+name):
        return
    m = tools.create_asset(name, folder, ue.Material, ue.MaterialFactoryNew())
    m.set_editor_property('two_sided', True)
    def node(kind, x, y, **props):
        n = edit.create_material_expression(m, getattr(ue, 'MaterialExpression'+kind), x, y)
        for key, value in props.items():
            n.set_editor_property(key, value)
        return n
    color = node('VertexColor', -600, 20)
    if grain:
        # Only for fixed scenery. Work in centimetres and fade the fine grain
        # with distance so that a floorboard stays stable as the camera moves.
        world = node('WorldPosition', -1130, -250)
        args = []
        for label in ('Place', 'Pigment'):
            arg = ue.CustomInput()
            arg.set_editor_property('input_name', label)
            args.append(arg)
        grain_node = node('Custom', -420, -180, inputs=args,
                          output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3,
                          code="""
float3 p = (float3)Place;
float3 c = (float3)Pigment;
float wood = smoothstep(.014, .06, c.r - c.g) * (1.-smoothstep(.39, .63, c.g));
float3 q = p * float3(.075, .48, .49);
float drift = sin(q.x + 2. * sin(q.y*.051)) + .7 * sin(q.z*.65+q.y*.16+.25*q.x);
float rings = q.y + q.z + .52 * drift + sin(.30*q.y+.2*q.x);
float footprint = length(fwidth(p));
float fine = 1.-smoothstep(.15, 1.3, footprint);
float grain = .109*sin(rings) + .08*sin(2.7*rings+drift) + fine*.07*sin(7.3*rings+drift);
float3 t = frac(floor(p*4.1) * float3(.1031,.1030,.0973));
t += dot(t,t.yxz + 33.33);
float fleck = frac((t.x + t.y) * t.z) - .5;
float wear = .04*sin(dot(p, float3(.15, .27, .085)) + drift)+.18*fine*fleck;
return c * (1. + wear + wood*grain*(1.-smoothstep(.8,4.,footprint)));
""")
        assert edit.connect_material_expressions(world, '', grain_node, 'Place')
        assert edit.connect_material_expressions(color, '', grain_node, 'Pigment')
        color = grain_node
    if unlit:
        m.set_editor_property('shading_model', ue.MaterialShadingModel.MSM_UNLIT)
        assert edit.connect_material_property(color, '', prop.MP_EMISSIVE_COLOR)
    else:
        assert edit.connect_material_property(color, '', prop.MP_BASE_COLOR)
        ambient = node('ScalarParameter', -620, 260, parameter_name='Bounce', default_value=0.24)
        factor = node('Multiply', -270, 220)
        edit.connect_material_expressions(color, '', factor, 'A')
        edit.connect_material_expressions(ambient, '', factor, 'B')
        assert edit.connect_material_property(factor, '', prop.MP_EMISSIVE_COLOR)
        rough = node('Constant',-250, -140, r=0.87)
        edit.connect_material_property(rough, '', prop.MP_ROUGHNESS)
    if wind:
        # The farm updates the displacement vector once per frame.
        move = node('VectorParameter', -720, 530, parameter_name='Breeze')
        strength = node('Multiply', -320, 530)
        edit.connect_material_expressions(move,'',strength,'A')
        edit.connect_material_expressions(color,'A',strength,'B')
        assert edit.connect_material_property(strength,'', prop.MP_WORLD_POSITION_OFFSET)
    # Serialize the graph here. BuildCookRun compiles it for the target RHI.
    assert assets.save_loaded_asset(m)

def craft(handheld=False):
    """Wood, limewash, split stone, fired roof clay and earth at centimetre scale."""
    name = 'M_Detail' if handheld else 'M_Craft'
    if assets.does_asset_exist(folder+'/'+name):
        return
    m = tools.create_asset(name, folder, ue.Material, ue.MaterialFactoryNew())
    m.set_editor_property('two_sided', True)
    m.set_editor_property('tangent_space_normal', False)
    def node(kind, x, y, **props):
        n = edit.create_material_expression(m, getattr(ue, 'MaterialExpression'+kind), x, y)
        for key, value in props.items():
            n.set_editor_property(key, value)
        return n
    def custom(x, y, code, out, pins):
        args = []
        for key in pins:
            arg = ue.CustomInput()
            arg.set_editor_property('input_name', key)
            args.append(arg)
        n = node('Custom', x, y, code=code, inputs=args, output_type=out)
        for key, (src, channel) in pins.items():
            assert edit.connect_material_expressions(src, channel, n, key)
        return n
    world = node('WorldPosition', -1500, -210)
    color = node('VertexColor', -1500, 110)
    field = """
struct Field {
    float hash(float2 a){
        float3 t=frac(float3(a.xyx)*float3(.1031,.103,.0973));
        t+=dot(t,t.yzx+33.33);
        return frac((t.x+t.y)*t.z);
    }
    float noise(float2 a){
        float2 t=floor(a), u=frac(a);
        u=u*u*(3.-2.*u);
        return lerp(lerp(hash(t),hash(t+float2(1,0)),u.x),
                    lerp(hash(t+float2(0,1)),hash(t+float2(1,1)),u.x),u.y);
    }
    float rock(float2 a){
        return .53*noise(a)+.27*noise(a*2.17+9.)+.14*noise(a*4.32)+.06*noise(a*9.1);
    }
};
Field f;
"""
    if handheld:
        # Keep centimetre-sized threads, flour and cracks fixed to a moving prop.
        pins=dict(Coord=(node("TextureCoordinate",-1500,330),''),Pigment=(color,''),Kind=(color,'A'))
        texture = """
float2 uv=(float2)Coord;
float3 c=(float3)Pigment;
float d=length(fwidth(uv));
float fine=1.-smoothstep(.075,.29,d);
float a=f.rock(uv*.73);
float grain=f.noise(uv*5.7);
float h=0.,v=1.;
if(Kind<.3){
    float2 threads=sin(uv*float2(28.,26.)+1.3*a);
    float weave=dot(threads,float2(.45,.44))+.28*threads.x*threads.y;
    v=.73+.52*a+fine*(.24*weave+.29*(grain-.5));
    h=.028*a+.006*weave*fine;
}else if(Kind<.6){
    float pores=smoothstep(.6,.85,grain);
    float flour=smoothstep(.58,.85,a+.13*(grain-.5));
    v=.55+.82*a+fine*(.36*(grain-.5)-.35*pores);
    c=lerp(c,float3(.9,.72,.48),.38*flour);
    h=.11*a+fine*.023*(grain-.71*pores);
}else{
    v=.89+.22*a+fine*.1*(grain-.5);
    h=.032*a+.008*grain*fine;
}
return float4(c*max(.13,v),h*fine);
"""
    else:
        pins=dict(Place=(world,''),Pigment=(color,''),Kind=(color,'A'))
        texture = """
float3 p=(float3)Place, c=(float3)Pigment;
float d=length(fwidth(p));
float fine=1.-smoothstep(.4,2.8,d);
float2 uv=float2(p.x-.72*p.y,p.z+.56*p.y+.37*p.x);
float a=f.rock(uv*.024);
float b=f.rock(uv*.21);
float grit=f.noise(uv*2.36)-.5;
float v=1., h=0.;
if(Kind<.35){
    // The long axis follows the grain of each individual beam.
    float3 u=Kind<.15?p.xyz:(Kind<.25?p.yzx:p.zxy);
    float2 g=float2(u.x,(u.y+.83*u.z));
    float2 cell=floor(g/float2(80,17));
    float2 knot=frac(g/float2(80,17))-.5;
    knot.x+=(f.hash(cell)-.5)*.47;
    float r=length(knot*float2(2.8,1.65));
    float bend=exp(-19.*r*r)*step(.42,f.hash(cell+5.));
    float w=g.y+f.noise(g*float2(.026,.12))*1.65+.7*a+13.*knot.y*bend;
    float grain=f.rock(float2(g.x*.024,w*.92));
    float split=smoothstep(.72,.89,f.noise(float2(g.x*.046,w*1.9)));
    float dark=smoothstep(.63,.84,grain)+.35*split;
    float ring=sin(6.*w+2.6*grain+3.*b);
    v=.53+.63*a+.34*b+(grain-.5)*.87+.068*ring*fine-.55*dark*fine-.38*bend+.16*grit*fine;
    c=lerp(c,float3(.26,.215,.165),.21*smoothstep(.4,.89,a));
    h=.092*grain+.02*ring*fine-.12*dark*fine+.013*grit*fine;
}else if(Kind<.45){
    v=.69+.31*a+.27*b+.18*grit*fine;
    h=.16*b+.023*grit*fine;
}else if(Kind<.55){
    float vein=abs(f.noise(uv*.118+a*.41)-.48);
    v=.44+.43*a+.64*b+.31*grit*fine+.23*smoothstep(.18,.26,vein);
    c=lerp(c,float3(.104,.121,.042),smoothstep(.62,.79,a)*.66);
    h=.78*b+.12*vein+.084*grit*fine;
}else if(Kind<.65){
    float moss=smoothstep(.54,.77,a*.77+b*.23);
    c=lerp(c,float3(.106,.123,.032),moss*.83);
    v=.52+.49*a+.52*b+.18*grit*fine;
    h=.16*b+.026*grit*fine+.18*moss;
}else if(Kind<.75){
    float grass=smoothstep(.002,.04,c.g-c.r);
    v=.4+.66*a+.54*b+.33*grit*fine;
    c=lerp(c,c*float3(.79,.85,1.16),grass*(1.-a));
    h=.55*b+.10*grit*fine;
}else{
    v=.77+.19*a+.2*b+.12*grit*fine;
    h=.13*b+.023*grit*fine;
}
return float4(c*max(.16,v),h*(1.-smoothstep(3.,10.,d)));
"""
    rgba = custom(-1090, -140, field+texture, ue.CustomMaterialOutputType.CMOT_FLOAT4, pins)
    rgb = node('ComponentMask', -710, -200, r=True, g=True, b=True, a=False)
    assert edit.connect_material_expressions(rgba, '', rgb, '')
    normal = custom(-645, 290, """
float3 p=(float3)Place;
float3 n=normalize(Parameters.TangentToWorld[2].xyz);
float3 x=ddx(p),y=ddy(p);
float3 a=cross(y,n),b=cross(n,x);
float det=dot(x,a);
float3 slope=(ddx(Surface.a)*a+ddy(Surface.a)*b)*sign(det)/max(abs(det),.0001);
return normalize(n-clamp(slope,-.59,.59));
""",ue.CustomMaterialOutputType.CMOT_FLOAT3, dict(Place=(world,''),Surface=(rgba,'')))
    ambient = node('ScalarParameter', -700, 66, parameter_name='Bounce', default_value=.26)
    fill = node('Multiply', -330, 90)
    assert edit.connect_material_expressions(rgb,'',fill,'A')
    assert edit.connect_material_expressions(ambient,'',fill,'B')
    rough = node('Constant',-224,-90,r=.79)
    for n, slot in ((rgb,prop.MP_BASE_COLOR),(normal,prop.MP_NORMAL),(fill,prop.MP_EMISSIVE_COLOR),(rough,prop.MP_ROUGHNESS)):
        assert edit.connect_material_property(n,'',slot)
    assert assets.save_loaded_asset(m)

def lake():
    """Moving capillary waves over shore colours with grazing sky reflections."""
    name='M_Lake'
    if assets.does_asset_exist(folder+'/'+name):
        return
    m=tools.create_asset(name,folder,ue.Material,ue.MaterialFactoryNew())
    m.set_editor_property('two_sided',True)
    m.set_editor_property('tangent_space_normal',False)
    def node(kind,x,y,**props):
        n=edit.create_material_expression(m,getattr(ue,'MaterialExpression'+kind),x,y)
        for key,value in props.items():
            n.set_editor_property(key,value)
        return n
    def expression(x,y,code,**pins):
        args=[]
        for name in pins:
            p=ue.CustomInput()
            p.set_editor_property('input_name',name)
            args.append(p)
        n=node('Custom',x,y,inputs=args,code=code,output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3)
        for name,source in pins.items():
            assert edit.connect_material_expressions(source,'',n,name)
        return n
    position=node('WorldPosition',-1540,-130)
    pigment=node('VertexColor',-940,245)
    eye=node('CameraVectorWS',-970,-240)
    clock=node('ScalarParameter',-1540,84,parameter_name='Seconds',default_value=0.)
    sunlight=node('ScalarParameter',-991,-418,parameter_name='Daylight',default_value=1.)
    normal=expression(-1140,8,"""
float2 p=(float2)Place.xy;
float t=TickTime;
// Two independent currents disturb the wave fronts. Fade the finer
// capillary ripples where the projected pixel reaches their wavelength.
float2 q=p+float2(27.*sin(.012*p.y+t*.43)+13.*cos(.026*p.x+t*.64),
                  31.*cos(.018*p.x-.61*t)+17.*sin(.011*p.y+.36*t));
float2 s=p+float2(6.*cos(.056*q.y+.71*t)+13.*sin(.033*q.x),
                  11.*sin(.034*q.x-.41*t)+8.*cos(.057*q.y));
float2 slope=float2(.019,.018)*cos(dot(q,float2(.055,.041))+t*1.57);
slope+=float2(-.018,.031)*cos(dot(s,float2(-.038,.091))-t*2.14);
slope+=float2(.016,.012)*cos(dot(q,float2(.029,.024))+t*.94);
float d=length(fwidth(p));
float detail=1.-smoothstep(1.,11.,d);
slope+=detail*(float2(.014,.024)*cos(dot(s,float2(.086,.19))+t*3.79)
        +float2(.014,-.019)*sin(dot(q,float2(.21,-.28))+t*4.5)
        +float2(-.022,.006)*cos(dot(s,float2(-.18,.136))+t*2.25));
slope+=float2(.014,.008)*cos(dot(q+s,float2(.31,.17))+t*4.38)*(1.-smoothstep(.4,4.,d));
return normalize(float3(slope,1.));
""",Place=position,TickTime=clock)
    reflection=expression(-543,-235,"""
float3 n=normalize(Wave);
float3 v=normalize((float3)Look);
float3 r=reflect(-v,n);
float facing=1.-saturate(dot(n,v));
float fresnel=.06+.85*pow(facing,3.6);
float canopy=.165+.06*sin(r.x*18.)+.04*cos(r.y*37.)+.025*sin((r.y-r.x)*83.);
float sky=smoothstep(canopy-.08,canopy+.12,r.z);
float3 horizon=lerp(float3(.03,.063,.042),float3(.41,.62,.74),sky);
float3 fleck=float3(1.,.89,.66)*.86*smoothstep(.992,.9998,dot(r,normalize(float3(.6,.78,.23))));
float3 light=horizon*fresnel+fleck+Tint*.24;
return light*(.11+.89*Sunlight);
""",Wave=normal,Look=eye,Tint=pigment,Sunlight=sunlight)
    rough=node('Constant',-298,427,r=.23)
    spec=node('Constant',-298,551,r=.32)
    for n,slot in ((pigment,prop.MP_BASE_COLOR),(normal,prop.MP_NORMAL),(reflection,prop.MP_EMISSIVE_COLOR),
                   (rough,prop.MP_ROUGHNESS),(spec,prop.MP_SPECULAR)):
        assert edit.connect_material_property(n,'',slot)
    assert assets.save_loaded_asset(m)

lake()
craft()
craft(handheld=True)

make_material('M_Earth')
make_material('M_Worn', grain=True)
make_material('M_Light',unlit=True)
make_material('M_Leaves',wind=True)
if not assets.does_asset_exist(folder+'/Evening'):
    world = tools.create_asset('Evening', folder, ue.World, ue.WorldFactory())
    assert world and assets.save_loaded_asset(world)
ue.log('YONDERWOOD_ASSETS_COMPLETE')
