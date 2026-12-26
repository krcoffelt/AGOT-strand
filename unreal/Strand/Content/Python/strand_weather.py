"""Makes what the weather needs in Unreal: the shared numbers MPC_Weather, which StrandWeatherView.cpp sets every frame, and the falling rain M_Rain.

    build()              called by init_unreal.py, before the materials that read the weather are made
    read(m, name, y)     a node with one of the shared numbers, for any other material
    GUST                 the same gusts as FWeather::Gust in Core/StrandWeather.cpp, as HLSL. Change both together
"""
import hashlib
import unreal

ROOT = '/Game/Strand/Weather'
# Wind: the way it blows along Unreal's x and y, metres a second, and how far it swings as a share. The defaults are the fair weather everything was made for.
VECTORS = {'Wind': (0.9021, -0.4314, 2.55, 0.2)}
SCALARS = {'Travel': 0.0, 'Flutter': 0.0, 'Soak': 0.0, 'Rain': 0.0}

GUST = '''
struct FAir { float Gust(float2 P, float2 Ahead, float Travel) { float A = dot(P, Ahead) - Travel, C = dot(P, float2(Ahead.y, -Ahead.x));
  return 0.5 * sin(0.031 * A + 1.3 * sin(0.011 * C)) + 0.3 * sin(0.083 * A + 0.029 * C + 2.0) + 0.2 * sin(0.197 * A - 0.071 * C + 4.0); } }; FAir Air;
'''
# Each drop falls for ever through a box that goes along with the eye: what leaves it below comes in again above. Seven of ten fall in a small box close by.
FALL = '''
float3 Box = Kind.x > 0.5 ? float3(76, 76, 40) : float3(26, 26, 18), C = Eye * 0.01, F = frac((Spot * Box + Fallen - C) / Box) - 0.5, Q = C + F * Box;
float Z = distance(Q, C), Edge = saturate((0.5 - max(abs(F.x), max(abs(F.y), abs(F.z)))) * 8);
if (Kind.y > Share || Z < 0.7) return -WorldPos;      // folded away to nothing
float3 Way = normalize(Fall), Side = normalize(cross(Way, Q - C) + 1e-4);
return (Q + Way * (length(Fall) * 0.018 * (UV.y - 0.5)) + Side * (max(0.0024, Z * 0.0011) * Edge * (UV.x - 0.5))) * 100 - WorldPos;
'''


def _stamp(): return hashlib.md5(open(__file__, 'rb').read()).hexdigest()


def read(m, name, y=1900, x=-1500):
    e = unreal.MaterialEditingLibrary.create_material_expression(m, unreal.MaterialExpressionCollectionParameter, x, y)
    e.set_editor_property('collection', unreal.load_asset(f'{ROOT}/MPC_Weather')); e.set_editor_property('parameter_name', name); return e


def _collection(assets, tools):
    path = f'{ROOT}/MPC_Weather'
    c = unreal.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset('MPC_Weather', ROOT, unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew())
    # a number that is there already is kept, because the materials that read it know it by its id
    scalars, vectors = list(c.get_editor_property('scalar_parameters')), list(c.get_editor_property('vector_parameters'))
    have = {str(p.get_editor_property('parameter_name')) for p in scalars + vectors}
    for name, value in SCALARS.items():
        if name not in have: p = unreal.CollectionScalarParameter(); p.set_editor_property('parameter_name', name); p.set_editor_property('default_value', value); scalars.append(p)
    for name, value in VECTORS.items():
        if name not in have: p = unreal.CollectionVectorParameter(); p.set_editor_property('parameter_name', name); p.set_editor_property('default_value', unreal.LinearColor(*value)); vectors.append(p)
    if len(have) < len(SCALARS) + len(VECTORS):
        c.set_editor_property('scalar_parameters', scalars); c.set_editor_property('vector_parameters', vectors); assets.save_loaded_asset(c)


def build(force=False):
    """The shared numbers must be there, or the grass, ground and flags cannot be made. Rain that fails to build only means a battle without visible drops."""
    _collection(unreal.EditorAssetLibrary, unreal.AssetToolsHelpers.get_asset_tools())
    try: _rain(force)
    except Exception as e: unreal.log_error(f'Tumbleton: the falling rain could not be made: {e}')


def _rain(force):
    E = unreal; lib, assets, tools, P = E.MaterialEditingLibrary, E.EditorAssetLibrary, E.AssetToolsHelpers.get_asset_tools(), E.MaterialProperty
    mark, path = _stamp(), f'{ROOT}/M_Rain'
    if not force and assets.does_asset_exist(path) and assets.get_metadata_tag(E.load_asset(path), 'StrandWeather') == mark: return

    def node(kind, x, y, **props):
        e = lib.create_material_expression(m, kind, x, y)
        for k, v in props.items(): e.set_editor_property(k, v)
        return e
    def custom(code, inputs, size, y):
        slots = []
        for name in inputs: s = E.CustomInput(); s.set_editor_property('input_name', name); slots.append(s)
        e = node(E.MaterialExpressionCustom, -400, y, code=code, inputs=slots, output_type=E.CustomMaterialOutputType.CMOT_FLOAT3 if size == 3 else E.CustomMaterialOutputType.CMOT_FLOAT1)
        for name, (source, pin) in inputs.items():
            if not lib.connect_material_expressions(source, pin, e, name): raise RuntimeError(f'M_Rain: could not connect {name}')
        return e
    def out(source, prop):
        if not lib.connect_material_property(source, '', prop): raise RuntimeError(f'M_Rain: could not connect {prop}')

    if assets.does_asset_exist(path): m = E.load_asset(path); lib.delete_all_material_expressions(m)
    else: m = tools.create_asset('M_Rain', ROOT, E.Material, E.MaterialFactoryNew())
    for k, v in dict(blend_mode=E.BlendMode.BLEND_TRANSLUCENT, shading_model=E.MaterialShadingModel.MSM_DEFAULT_LIT, two_sided=True, translucency_lighting_mode=E.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL).items(): m.set_editor_property(k, v)
    data = lambda first, y: (node(E.MaterialExpressionPerInstanceCustomData3Vector, -1000, y, data_index=first), '')
    vector = lambda name, y, value: (node(E.MaterialExpressionVectorParameter, -1000, y, parameter_name=name, default_value=E.LinearColor(*value)), 'RGB')
    uv = (node(E.MaterialExpressionTextureCoordinate, -1000, 0), '')
    out(custom(FALL, {'UV': uv, 'Spot': data(0, 100), 'Kind': data(3, 220), 'Fall': vector('Fall', 340, (2.3, -1.1, -8.6, 0)), 'Fallen': vector('Fallen', 500, (0, 0, 0, 0)), 'Share': (node(E.MaterialExpressionScalarParameter, -1000, 660, parameter_name='Share', default_value=0.0), ''),
                      'Eye': (node(E.MaterialExpressionCameraPositionWS, -1000, 740), ''), 'WorldPos': (node(E.MaterialExpressionWorldPosition, -1000, 820, world_position_shader_offset=E.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS), '')}, 3, 400), P.MP_WORLD_POSITION_OFFSET)
    out(custom('float A = 1 - abs(UV.x * 2 - 1), B = saturate((1 - abs(UV.y * 2 - 1)) * 2.2), S = saturate((Behind - Depth) / 12); return 0.26 * A * B * S / (1 + Depth * 0.00012);',
               {'UV': uv, 'Depth': (node(E.MaterialExpressionPixelDepth, -1000, 920), ''), 'Behind': (node(E.MaterialExpressionSceneDepth, -1000, 1000), '')}, 1, 900), P.MP_OPACITY)
    out(node(E.MaterialExpressionConstant3Vector, -400, 0, constant=E.LinearColor(0.62, 0.66, 0.7, 1)), P.MP_BASE_COLOR); out(node(E.MaterialExpressionConstant, -400, 150, r=0.6), P.MP_ROUGHNESS); out(node(E.MaterialExpressionConstant, -400, 220, r=0.0), P.MP_SPECULAR)
    lib.set_material_usage(m, E.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES); lib.recompile_material(m); assets.set_metadata_tag(m, 'StrandWeather', mark); assets.save_loaded_asset(m)
    E.log('Tumbleton: the weather is ready.')
