"""Creates The Last Beacon's materials and map. Run headless:
UnrealEditor-Cmd.exe TheLastBeacon.uproject -run=pythonscript -script=Scripts/setup_level.py
"""
import unreal

AT = unreal.AssetToolsHelpers.get_asset_tools()
MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
MP = unreal.MaterialProperty
BASE = "/Game/Beacon/Materials"


def new_material(name):
    path = f"{BASE}/{name}"
    if EAL.does_asset_exist(path):
        EAL.delete_asset(path)
    return AT.create_asset(name, BASE, unreal.Material, unreal.MaterialFactoryNew())


def expr(mat, cls, x, y):
    return MEL.create_material_expression(mat, cls, x, y)


def vparam(mat, name, value, x, y):
    e = expr(mat, unreal.MaterialExpressionVectorParameter, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", unreal.LinearColor(*value))
    return e


def sparam(mat, name, value, x, y):
    e = expr(mat, unreal.MaterialExpressionScalarParameter, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", value)
    return e


def link(a, b, pin_b, pin_a=""):
    MEL.connect_material_expressions(a, pin_a, b, pin_b)


# --- M_BeaconColor: opaque lit, Color / Emissive / Roughness ------------------
m = new_material("M_BeaconColor")
c = vparam(m, "Color", (0.5, 0.5, 0.5, 1), -500, -100)
e = vparam(m, "Emissive", (0, 0, 0, 1), -500, 100)
r = sparam(m, "Roughness", 0.7, -500, 300)
MEL.connect_material_property(c, "", MP.MP_BASE_COLOR)
MEL.connect_material_property(e, "", MP.MP_EMISSIVE_COLOR)
MEL.connect_material_property(r, "", MP.MP_ROUGHNESS)
MEL.recompile_material(m)
EAL.save_loaded_asset(m)

# --- M_BeaconBeam: additive unlit light shaft --------------------------------
m = new_material("M_BeaconBeam")
m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property("two_sided", True)
col = vparam(m, "Color", (1.0, 0.85, 0.6, 1), -900, -200)
inten = sparam(m, "Intensity", 0.05, -900, 0)
fres = expr(m, unreal.MaterialExpressionFresnel, -900, 200)
fres.set_editor_property("exponent", 1.5)
soft = expr(m, unreal.MaterialExpressionOneMinus, -700, 200)
link(fres, soft, "")
wp = expr(m, unreal.MaterialExpressionWorldPosition, -1200, 400)
mask = expr(m, unreal.MaterialExpressionComponentMask, -1000, 400)
mask.set_editor_property("r", True)
mask.set_editor_property("g", True)
mask.set_editor_property("b", False)
mask.set_editor_property("a", False)
link(wp, mask, "")
zero = expr(m, unreal.MaterialExpressionConstant2Vector, -1000, 520)
dist = expr(m, unreal.MaterialExpressionDistance, -800, 420)
link(mask, dist, "A")
link(zero, dist, "B")
div = expr(m, unreal.MaterialExpressionDivide, -650, 420)
div.set_editor_property("const_b", 3400.0)
link(dist, div, "A")
sat = expr(m, unreal.MaterialExpressionSaturate, -500, 420)
link(div, sat, "")
fade = expr(m, unreal.MaterialExpressionOneMinus, -380, 420)
link(sat, fade, "")
m1 = expr(m, unreal.MaterialExpressionMultiply, -600, -100)
link(col, m1, "A")
link(inten, m1, "B")
m2 = expr(m, unreal.MaterialExpressionMultiply, -400, 0)
link(m1, m2, "A")
link(soft, m2, "B")
m3 = expr(m, unreal.MaterialExpressionMultiply, -220, 100)
link(m2, m3, "A")
link(fade, m3, "B")
MEL.connect_material_property(m3, "", MP.MP_EMISSIVE_COLOR)
MEL.recompile_material(m)
EAL.save_loaded_asset(m)

# --- M_BeaconWater: dark glossy sea with two panning normal layers -----------
m = new_material("M_BeaconWater")
col = vparam(m, "Color", (0.004, 0.012, 0.018, 1), -600, -300)
MEL.connect_material_property(col, "", MP.MP_BASE_COLOR)
rough = sparam(m, "Roughness", 0.12, -600, -150)
MEL.connect_material_property(rough, "", MP.MP_ROUGHNESS)
spec = expr(m, unreal.MaterialExpressionConstant, -600, -50)
spec.set_editor_property("r", 0.7)
MEL.connect_material_property(spec, "", MP.MP_SPECULAR)

tex = unreal.load_asset("/Engine/Functions/Engine_MaterialFunctions02/ExampleContent/Textures/water_n.water_n")
wp = expr(m, unreal.MaterialExpressionWorldPosition, -1600, 200)
mask = expr(m, unreal.MaterialExpressionComponentMask, -1400, 200)
mask.set_editor_property("r", True)
mask.set_editor_property("g", True)
mask.set_editor_property("b", False)
mask.set_editor_property("a", False)
link(wp, mask, "")

normals = []
for i, (scale, sx, sy) in enumerate([(1.0 / 900.0, 0.012, 0.006), (1.0 / 380.0, -0.008, 0.014)]):
    mul = expr(m, unreal.MaterialExpressionMultiply, -1200, 100 + i * 250)
    mul.set_editor_property("const_b", scale)
    link(mask, mul, "A")
    pan = expr(m, unreal.MaterialExpressionPanner, -1000, 100 + i * 250)
    pan.set_editor_property("speed_x", sx)
    pan.set_editor_property("speed_y", sy)
    link(mul, pan, "Coordinate")
    ts = expr(m, unreal.MaterialExpressionTextureSample, -800, 100 + i * 250)
    if tex:
        ts.set_editor_property("texture", tex)
    ts.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    link(pan, ts, "UVs")
    normals.append(ts)

add = expr(m, unreal.MaterialExpressionAdd, -550, 200)
link(normals[0], add, "A", "RGB")
link(normals[1], add, "B", "RGB")
flat = expr(m, unreal.MaterialExpressionConstant3Vector, -550, 350)
flat.set_editor_property("constant", unreal.LinearColor(0, 0, 1, 1))
lerp = expr(m, unreal.MaterialExpressionLinearInterpolate, -350, 250)
lerp.set_editor_property("const_alpha", 0.22)
link(flat, lerp, "A")
link(add, lerp, "B")
MEL.connect_material_property(lerp, "", MP.MP_NORMAL)
MEL.recompile_material(m)
EAL.save_loaded_asset(m)

# --- Map ---------------------------------------------------------------------
if not EAL.does_asset_exist("/Game/Maps/Beacon"):
    world = AT.create_asset("Beacon", "/Game/Maps", unreal.World, unreal.WorldFactory())
    EAL.save_loaded_asset(world)

unreal.log("BEACON_SETUP_OK")
