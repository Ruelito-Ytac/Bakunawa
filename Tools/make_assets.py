"""Creates Bakunawa's script-made assets (run inside Unreal, headless):

    UnrealEditor-Cmd.exe <project> -run=pythonscript -script=Tools/make_assets.py -unattended

Materials (all under /Game/Bakunawa/Materials), the empty map and the imported sounds.
Re-running replaces everything it made.
"""
import os
import unreal

ROOT = "/Game/Bakunawa"
MAT_DIR = ROOT + "/Materials"
MAP_PATH = ROOT + "/Maps/Village"
AUDIO_DIR = ROOT + "/Audio"
SOUNDS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "Sounds")

mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
MP = unreal.MaterialProperty


def log(msg):
    unreal.log("[make_assets] " + msg)


def new_material(name):
    path = MAT_DIR + "/" + name
    if eal.does_asset_exist(path):
        eal.delete_asset(path)
    return tools.create_asset(name, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())


def vparam(m, name, rgba, x=-600, y=0):
    e = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", unreal.LinearColor(*rgba))
    return e


def sparam(m, name, value, x=-600, y=0):
    e = mel.create_material_expression(m, unreal.MaterialExpressionScalarParameter, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", value)
    return e


def node(m, cls, x, y, **props):
    e = mel.create_material_expression(m, cls, x, y)
    for k, v in props.items():
        e.set_editor_property(k, v)
    return e


def link(a, a_out, b, b_in):
    if not mel.connect_material_expressions(a, a_out, b, b_in):
        raise RuntimeError("link failed: %s.%s -> %s.%s" % (a.get_name(), a_out, b.get_name(), b_in))


def to_prop(e, out, prop):
    if not mel.connect_material_property(e, out, prop):
        raise RuntimeError("property link failed: %s.%s -> %s" % (e.get_name(), out, prop))


def custom(m, x, y, code, inputs, out_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3, desc="Custom"):
    e = mel.create_material_expression(m, unreal.MaterialExpressionCustom, x, y)
    e.set_editor_property("code", code)
    e.set_editor_property("output_type", out_type)
    e.set_editor_property("description", desc)
    ins = []
    for n in inputs:
        ci = unreal.CustomInput()
        ci.set_editor_property("input_name", n)
        ins.append(ci)
    e.set_editor_property("inputs", ins)
    return e


def finish(m):
    mel.layout_material_expressions(m)
    mel.recompile_material(m)
    eal.save_loaded_asset(m)
    log("saved " + m.get_path_name())


def world_pos(m, x, y, exclude_offsets=False):
    e = node(m, unreal.MaterialExpressionWorldPosition, x, y)
    if exclude_offsets:
        e.set_editor_property("world_position_shader_offset",
                              unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    return e


# ---------------------------------------------------------------- M_Lit
def make_lit():
    m = new_material("M_Lit")
    m.set_editor_property("used_with_skeletal_mesh", True)   # the mannequins are painted with it
    col = vparam(m, "Color", (0.5, 0.5, 0.5, 1))
    rough = sparam(m, "Roughness", 0.85, y=150)
    metal = sparam(m, "Metallic", 0.0, y=250)
    emis = vparam(m, "Emissive", (0, 0, 0, 1), y=350)
    emis_k = sparam(m, "EmissiveStrength", 0.0, y=500)
    rim_c = vparam(m, "RimColor", (1.0, 0.35, 0.2, 1), y=600)
    rim_k = sparam(m, "RimStrength", 0.0, y=750)
    rim_p = sparam(m, "RimPower", 3.0, y=850)
    to_prop(col, "", MP.MP_BASE_COLOR)
    to_prop(rough, "", MP.MP_ROUGHNESS)
    to_prop(metal, "", MP.MP_METALLIC)
    e_mul = node(m, unreal.MaterialExpressionMultiply, -300, 400)
    link(emis, "", e_mul, "A")
    link(emis_k, "", e_mul, "B")
    fres = node(m, unreal.MaterialExpressionFresnel, -450, 800)
    link(rim_p, "", fres, "ExponentIn")
    r_mul = node(m, unreal.MaterialExpressionMultiply, -300, 700)
    link(rim_c, "", r_mul, "A")
    link(fres, "", r_mul, "B")
    r_mul2 = node(m, unreal.MaterialExpressionMultiply, -200, 750)
    link(r_mul, "", r_mul2, "A")
    link(rim_k, "", r_mul2, "B")
    add = node(m, unreal.MaterialExpressionAdd, -100, 500)
    link(e_mul, "", add, "A")
    link(r_mul2, "", add, "B")
    to_prop(add, "", MP.MP_EMISSIVE_COLOR)
    finish(m)


# ---------------------------------------------------------------- M_Translucent
def make_translucent():
    m = new_material("M_Translucent")
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("two_sided", True)
    col = vparam(m, "Color", (1, 1, 1, 0.3))
    k = sparam(m, "Strength", 1.0, y=200)
    mul = node(m, unreal.MaterialExpressionMultiply, -300, 0)
    link(col, "", mul, "A")
    link(k, "", mul, "B")
    to_prop(mul, "", MP.MP_EMISSIVE_COLOR)
    to_prop(col, "A", MP.MP_OPACITY)
    finish(m)


# ---------------------------------------------------------------- M_Unlit
def make_unlit():
    m = new_material("M_Unlit")
    m.set_editor_property("used_with_instanced_static_meshes", True)   # the star field is instanced
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    col = vparam(m, "Color", (1, 1, 1, 1))
    k = sparam(m, "Strength", 1.0, y=200)
    mul = node(m, unreal.MaterialExpressionMultiply, -300, 0)
    link(col, "", mul, "A")
    link(k, "", mul, "B")
    to_prop(mul, "", MP.MP_EMISSIVE_COLOR)
    finish(m)


# ---------------------------------------------------------------- M_GroundRing
# Rings painted on the ground (2026-12-15 fix list: "improve the 2d lines", "the red circles yellow circles"): the door
# rings, the bell's reach and the serpent's attack circles. One disc per ring (a flat cylinder, ObjectPosition = its
# centre), the ring drawn from the distance to that centre: soft edges at any size, rounded dashes that can turn, and
# a disc that fills outward (an attack's countdown). Units: cm.
RING_CODE = r"""
float2 d = WP.xy - OP.xy;
float r = length(d);
float hw = Width * 0.5;
float ring;
if (Dashes > 0.5)
{
    float a = atan2(d.y, d.x) / 6.2831853 + 0.5 + T * Spin;
    float per = 6.2831853 * Radius / Dashes;
    float u = (frac(a * Dashes) - 0.5) * per;
    float hl = max(DashFill * per * 0.5 - hw, 0.0);
    float dd = length(float2(max(abs(u) - hl, 0.0), r - Radius));
    ring = 1.0 - smoothstep(hw - Soft, hw + Soft, dd);
}
else
{
    ring = 1.0 - smoothstep(hw - Soft, hw + Soft, abs(r - Radius));
}
float fr = Fill * Radius;
float inner = (1.0 - smoothstep(fr - Soft * 3.0, fr + Soft, r)) * FillAlpha * step(0.001, Fill);
// the filling disc's rim: a bright line where it grows
inner = max(inner, (1.0 - smoothstep(Soft, Soft * 3.0, abs(r - fr))) * FillAlpha * 1.8 * step(0.001, Fill) * step(fr, Radius - hw));
float halo = smoothstep(Radius * 0.45, Radius - hw, r) * (1.0 - smoothstep(Radius - hw, Radius + hw, r)) * Halo;
return saturate(max(max(ring, inner), halo));
"""


def make_ground_ring():
    m = new_material("M_GroundRing")
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    wp = world_pos(m, -1000, 0)
    op = node(m, unreal.MaterialExpressionObjectPositionWS, -1000, 120)
    t = node(m, unreal.MaterialExpressionTime, -1000, 220)
    names = [("Radius", 100.0), ("Width", 10.0), ("Soft", 2.0), ("Dashes", 0.0), ("DashFill", 0.5), ("Spin", 0.0),
             ("Fill", 0.0), ("FillAlpha", 0.0), ("Halo", 0.0)]
    c = custom(m, -650, 0, RING_CODE, ["WP", "OP", "T"] + [n for n, _ in names],
               unreal.CustomMaterialOutputType.CMOT_FLOAT1, "GroundRing")
    link(wp, "", c, "WP")
    link(op, "", c, "OP")
    link(t, "", c, "T")
    for i, (n, v) in enumerate(names):
        link(sparam(m, n, v, x=-1000, y=320 + 90 * i), "", c, n)
    col = vparam(m, "Color", (1.0, 0.85, 0.5, 1), x=-650, y=400)
    glow = sparam(m, "Glow", 1.0, x=-650, y=550)
    e = node(m, unreal.MaterialExpressionMultiply, -400, 450)
    link(col, "", e, "A")
    link(glow, "", e, "B")
    to_prop(e, "", MP.MP_EMISSIVE_COLOR)
    a = node(m, unreal.MaterialExpressionMultiply, -400, 100)
    link(c, "", a, "A")
    link(sparam(m, "Alpha", 1.0, x=-650, y=650), "", a, "B")
    to_prop(a, "", MP.MP_OPACITY)
    finish(m)


# ---------------------------------------------------------------- M_SoundRing
# The drum waves (2026-12-16: "improve the VFX in soundwaves attacking the bakunawa, its weird"; the unlit orbs read as
# flat pale discs on the web, which has no bloom). A thin disc (a flat cylinder) whose ring is drawn in its own plane,
# around its axis (ObjectOrientation), so a ring can face along the wave's path or at the camera. Alpha-blended warm
# gold, not additive: added light washed out to white on the bright moonlit sky (2026-12-16 shots). Ring = the soft line, Fill = a faint ripple rising to the line, Core = a soft round glow. Units: cm.
SOUND_RING_CODE = r"""
float3 d = WP - OP;
float3 n = normalize(N);
float r = length(d - dot(d, n) * n);
float hw = Width * 0.5;
float ring = (1.0 - smoothstep(hw - Soft, hw + Soft, abs(r - Radius))) * Ring;
float fill = smoothstep(Radius * 0.2, Radius - hw, r) * (1.0 - smoothstep(Radius - hw, Radius + Soft, r)) * Fill;
float core = 1.0 - smoothstep(0.0, Radius, r);
core = core * core * Core;
return saturate(max(max(ring, fill), core));
"""


def make_sound_ring():
    m = new_material("M_SoundRing")
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("two_sided", True)
    wp = world_pos(m, -1000, 0)
    op = node(m, unreal.MaterialExpressionObjectPositionWS, -1000, 120)
    n = node(m, unreal.MaterialExpressionObjectOrientation, -1000, 220)
    names = [("Radius", 100.0), ("Width", 8.0), ("Soft", 3.0), ("Ring", 1.0), ("Fill", 0.25), ("Core", 0.0)]
    c = custom(m, -650, 0, SOUND_RING_CODE, ["WP", "OP", "N"] + [k for k, _ in names],
               unreal.CustomMaterialOutputType.CMOT_FLOAT1, "SoundRing")
    link(wp, "", c, "WP")
    link(op, "", c, "OP")
    link(n, "", c, "N")
    for i, (k, v) in enumerate(names):
        link(sparam(m, k, v, x=-1000, y=320 + 90 * i), "", c, k)
    a = node(m, unreal.MaterialExpressionMultiply, -400, 100)
    link(c, "", a, "A")
    link(sparam(m, "Alpha", 1.0, x=-650, y=650), "", a, "B")
    col = vparam(m, "Color", (1.0, 0.85, 0.5, 1), x=-650, y=400)
    glow = sparam(m, "Glow", 1.0, x=-650, y=550)
    cg = node(m, unreal.MaterialExpressionMultiply, -400, 450)
    link(col, "", cg, "A")
    link(glow, "", cg, "B")
    to_prop(cg, "", MP.MP_EMISSIVE_COLOR)
    to_prop(a, "", MP.MP_OPACITY)
    finish(m)


# ---------------------------------------------------------------- M_SoundBand, M_SoundGlint + the drum-wave meshes
# The drum waves, v4 (2026-12-16, the user: the 2D arcs were "not that good"; made the way the Free Spells pack makes
# its spells, with our own meshes and noise from Tools/fxart_sound.py, FxArt/). M_SoundBand draws a glowing band along
# a mesh's UVs (V across, U along): a white-hot core in a gold halo, both broken by two panning noises, and Erode eats
# it away through the noise as it dies; Gaps breaks it into arcs, Width thins it, Ink lays a dark amber edge under it.
# M_SoundBandTop is the same drawn over everything (the hit's rings). M_SoundGlint is a camera-facing hot point
# (Shape 0: a star, the hit's flash) or a streak (Shape 1: a spark), drawn over everything too. All unlit and two-sided,
# their strength in the colour (bright enough to bloom; the white core reads on the web, where there is no bloom); the
# bands translucent, the glint additive (light only).
FXART_DIR = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "FxArt"))
FX_DIR = ROOT + "/FX"
SOUND_MESHES = ["SoundFront", "SoundRing"]
# each mesh as fxart_sound.py makes it: its span round +X (cm; the front reaches 50 degrees on a 1 m sphere) and tris
SOUND_MESH_CHECK = {"SoundFront": (153.2, 1536), "SoundRing": (200.0, 192)}
SOUND_BAND_CODE = r"""
// UV: x along the band, y across. N: the noise texture (R billows, G creases).
float t = T0 * Flow + Seed * 7.31;
float n1 = Texture2DSample(N, NSampler, float2(UV.x * Tiles - t, UV.y * 0.6 + Seed)).r;
float n2 = Texture2DSample(N, NSampler, float2(UV.x * Tiles * 1.37 + t * 0.6 + 0.4, UV.y * 0.5 + t * 0.1 + Seed * 0.5)).g;
float n = saturate(n1 * 0.6 + n2 * 0.6 - 0.1);
// the glow in the middle 60% of the band times Width; the whole band carries a soft dark amber edge under it, so the
// glow reads on the pale moon-lit sky without bloom (the web; at 0.35 it did not show, v4.2 grill)
float w = 0.6 * max(Width, 0.05);
float v = saturate((UV.y - 0.5) / w + 0.5);
float across = saturate(4.0 * v * (1.0 - v));
float vi = saturate((UV.y - 0.5) / (1.5 * w) + 0.5);   // the dark edge 1.5 times the glow's width
float under = saturate(4.0 * vi * (1.0 - vi));
// Gaps > 0: arcs round the band, not a closed ring (closed rings read as a bullseye): 160, 110 and 50 degrees with
// 15 degree gaps (three equal ones read as a loading spinner head-on, v4.4 grill), their ends soft over 6 degrees
// (long tapers read as whirling blades, v4.3)
float a = frac(UV.x) * 360.0;
float arcs = Gaps > 0.5 ? saturate(smoothstep(0.0, 6.0, a) * (1.0 - smoothstep(154.0, 160.0, a))
    + smoothstep(175.0, 181.0, a) * (1.0 - smoothstep(279.0, 285.0, a))
    + smoothstep(300.0, 306.0, a) * (1.0 - smoothstep(344.0, 350.0, a))) : 1.0;
float keep = smoothstep(Erode, Erode + 0.2, n * 0.75 + across * across * 0.35) * arcs;
// a thin white-hot line in a gold glow that stays gold (a wide core and a strong glow both burned to white chalk)
float core = pow(across, 30.0) * (0.6 + 0.6 * n) * keep;
float halo = pow(across, 1.2) * (0.55 + 0.45 * n) * keep;
float lit = saturate(core + halo * 0.75);
float ink = pow(under, 0.8) * keep * Ink;
float op = saturate(max(lit, ink)) * Alpha * DepthFadeV;
float3 col = (Core * core * 4.0 + Edge * halo * 2.4) * Glow + InkColor * ink * (1.0 - lit);
return float4(col, op);
"""
SOUND_GLINT_UV = r"""
return float2(0.5 + L.x / 100.0, 0.5 - L.y / 100.0);
"""
SOUND_GLINT_CODE = r"""
// a 1 m plane, UV 0..1; Shape 0: a hot disc in a soft glare, no star rays (a rayed star read as the objective markers'
// icon, v4.2 grill); 1: a streak along U, hot at its head
float2 p = UV * 2.0 - 1.0;
float r = length(p);
// a small hot core in a broad saturated glare (a warm disc matched the serpent's glowing eyes, v4.4 grill)
float star = (1.0 - smoothstep(0.12, 0.2, r)) * 1.2 + exp(-r * r * 4.5) * 0.7
    // and Rays: a soft X glare out to 0.9 for the hit's first frames
    + (exp(-abs(p.x - p.y) * 14.0) + exp(-abs(p.x + p.y) * 14.0)) * pow(saturate(1.0 - r / 0.9), 1.5) * Rays * 0.7;
float along = saturate(p.x * 0.5 + 0.5);
float streak = exp(-p.y * p.y * 30.0) * smoothstep(0.0, 0.25, along) * smoothstep(1.0, 0.75, along) * (0.4 + 0.6 * along)
    + exp(-(dot(p - float2(0.6, 0.0), p - float2(0.6, 0.0))) * 120.0) * 0.8;
float m = lerp(star, streak, Shape) * (1.0 - smoothstep(0.85, 1.0, max(abs(p.x), abs(p.y))));
float hot = saturate(m - 0.6) / 0.4;
float3 col = lerp(Edge, Core, saturate(hot)) * m * Glow * Alpha * See;
return float4(col, 1.0);
"""


def import_fx_texture(name, wrap=True):
    t = unreal.AssetImportTask()
    t.set_editor_property("filename", os.path.join(FXART_DIR, name + ".png"))
    t.set_editor_property("destination_path", FX_DIR)
    t.set_editor_property("destination_name", "T_FX_" + name)
    t.set_editor_property("automated", True)
    t.set_editor_property("replace_existing", True)
    t.set_editor_property("save", False)
    tools.import_asset_tasks([t])
    tex = unreal.load_asset(FX_DIR + "/T_FX_" + name + ".T_FX_" + name)
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_EFFECTS)
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    tex.set_editor_property("srgb", False)
    tex.set_editor_property("never_stream", True)
    addr = unreal.TextureAddress.TA_WRAP if wrap else unreal.TextureAddress.TA_CLAMP
    tex.set_editor_property("address_x", addr)
    tex.set_editor_property("address_y", addr)
    eal.save_loaded_asset(tex)
    log("imported " + tex.get_path_name())
    return tex


def import_fx_mesh(name):
    """FxArt/<name>.obj -> SM_<name>: cm, its axis +X, no Nanite (checked: the step fails if the import changed it)."""
    path = FX_DIR + "/SM_" + name
    if eal.does_asset_exist(path):
        eal.delete_asset(path)
    t = unreal.AssetImportTask()
    t.set_editor_property("filename", os.path.join(FXART_DIR, name + ".obj"))
    t.set_editor_property("destination_path", FX_DIR)
    t.set_editor_property("destination_name", "SM_" + name)
    t.set_editor_property("automated", True)
    t.set_editor_property("replace_existing", True)
    t.set_editor_property("save", False)
    tools.import_asset_tasks([t])
    mesh = unreal.load_asset(path)
    if not mesh:
        # the importer may name it after the file
        for p in eal.list_assets(FX_DIR, recursive=False):
            if p.split("/")[-1].split(".")[0] in (name, "SM_" + name) and isinstance(unreal.load_asset(p), unreal.StaticMesh):
                eal.rename_asset(p, path)
                mesh = unreal.load_asset(path)
                break
    if not mesh:
        raise RuntimeError("soundfx: no mesh from " + name + ".obj")
    for p in eal.list_assets(FX_DIR, recursive=False):
        a = unreal.load_asset(p)
        if isinstance(a, unreal.MaterialInterface):   # the importer's stand-in material
            eal.delete_asset(p)
    # no Nanite: it cannot draw a translucent material, so the game drew its coarse fallback (16-sided rings)
    ns = mesh.get_editor_property("nanite_settings")
    ns.set_editor_property("enabled", False)
    mesh.set_editor_property("nanite_settings", ns)
    box = mesh.get_bounding_box()
    lo, hi = box.min, box.max
    got = "bounds x %.1f..%.1f y %.1f..%.1f z %.1f..%.1f cm, %d tris" % (
        lo.x, hi.x, lo.y, hi.y, lo.z, hi.z, mesh.get_num_triangles(0))
    log("soundfx: SM_%s %s" % (name, got))
    # round +X (fxart_sound.py): y and z span the same, as made, and every triangle is there
    span, tris = SOUND_MESH_CHECK[name]
    if abs((hi.y - lo.y) - span) > 2.0 or abs((hi.z - lo.z) - span) > 2.0 or mesh.get_num_triangles(0) != tris:
        raise RuntimeError("soundfx: SM_%s is not as made (%.0f cm round, %d tris): %s" % (name, span, tris, got))
    eal.save_loaded_asset(mesh)
    return mesh


SOUND_SEE_CODE = r"""
// drawn over everything, but dimmed to SeeThrough behind something well in front of it (the tail fin between it and
// the camera: through it the flash stuck on like a sticker, v4.2 grill); the head it sits on, up to 6 m in front, not
return lerp(1.0, SeeThrough, saturate((PD - SD - 600.0) / 400.0));
"""


def see_through(m, x, y):
    sd = node(m, unreal.MaterialExpressionSceneDepth, x - 250, y)
    pd = node(m, unreal.MaterialExpressionPixelDepth, x - 250, y + 100)
    see = custom(m, x, y, SOUND_SEE_CODE, ["SD", "PD", "SeeThrough"], unreal.CustomMaterialOutputType.CMOT_FLOAT1, "SeeThrough")
    link(sd, "", see, "SD")
    link(pd, "", see, "PD")
    link(sparam(m, "SeeThrough", 0.3, x=x - 250, y=y + 200), "", see, "SeeThrough")
    return see


def make_sound_band(name, noise, top):
    m = new_material(name)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("disable_depth_test", top)
    uv = node(m, unreal.MaterialExpressionTextureCoordinate, -1200, 0)
    tn = node(m, unreal.MaterialExpressionTextureObject, -1200, 120, texture=noise)
    tn.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    tm = node(m, unreal.MaterialExpressionTime, -1200, 240)
    if top:   # no depth fade either (behind the head it would fade the ring out): only dimmed behind the tail
        df = see_through(m, -1200, 340)
    else:
        df = node(m, unreal.MaterialExpressionDepthFade, -1200, 340)
        link(sparam(m, "FadeDist", 40.0, x=-1450, y=340), "", df, "FadeDistance")
    scal = [("Tiles", 3.0), ("Flow", 0.25), ("Seed", 0.0), ("Erode", 0.0), ("Gaps", 0.0), ("Width", 1.0),
            ("Ink", 0.65), ("Glow", 1.0), ("Alpha", 1.0)]
    vec = [("Edge", (1.0, 0.52, 0.1, 1)), ("Core", (1.0, 0.93, 0.75, 1)), ("InkColor", (0.25, 0.07, 0.01, 1))]
    band = custom(m, -650, 0, SOUND_BAND_CODE, ["UV", "N", "T0", "DepthFadeV"] + [k for k, _ in scal + vec],
                  unreal.CustomMaterialOutputType.CMOT_FLOAT4, "SoundBand")
    link(uv, "", band, "UV")
    link(tn, "", band, "N")
    link(tm, "", band, "T0")
    link(df, "", band, "DepthFadeV")
    for i, (k, v) in enumerate(scal):
        link(sparam(m, k, v, x=-1000, y=450 + 90 * i), "", band, k)
    for i, (k, v) in enumerate(vec):
        link(vparam(m, k, v, x=-1000, y=1300 + 150 * i), "", band, k)
    rgb = node(m, unreal.MaterialExpressionComponentMask, -300, 0, r=True, g=True, b=True, a=False)
    link(band, "", rgb, "")
    alpha = node(m, unreal.MaterialExpressionComponentMask, -300, 150, r=False, g=False, b=False, a=True)
    link(band, "", alpha, "")
    to_prop(rgb, "", MP.MP_EMISSIVE_COLOR)
    to_prop(alpha, "", MP.MP_OPACITY)
    finish(m)


def make_sound_fx():
    eal.make_directory(FX_DIR)
    noise = import_fx_texture("SoundNoise")
    for name in SOUND_MESHES:
        import_fx_mesh(name)
    # M_SoundBand, and M_SoundBandTop for the hit's rings: drawn over the head
    for name, top in (("M_SoundBand", False), ("M_SoundBandTop", True)):
        make_sound_band(name, noise, top)
    # M_SoundGlint
    m = new_material("M_SoundGlint")
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    # light only: translucent, its faint glow drew a dark disc on the bright moon sky (v4 shots); over the head (behind
    # its mesh the hit's flash never showed, v4 grill)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    m.set_editor_property("disable_depth_test", True)
    m.set_editor_property("two_sided", True)
    # its UVs from the local position (the plane's +X = a spark's head), not the engine plane's own UVs
    local = node(m, unreal.MaterialExpressionTransformPosition, -1400, 0,
                 transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD,
                 transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
    link(world_pos(m, -1600, 0), "", local, "")
    uv = custom(m, -1200, 0, SOUND_GLINT_UV, ["L"], unreal.CustomMaterialOutputType.CMOT_FLOAT2, "GlintUV")
    link(local, "", uv, "L")
    scal = [("Shape", 0.0), ("Rays", 0.0), ("Glow", 1.0), ("Alpha", 1.0)]
    vec = [("Edge", (1.0, 0.6, 0.18, 1)), ("Core", (1.0, 0.97, 0.9, 1))]
    g = custom(m, -650, 0, SOUND_GLINT_CODE, ["UV", "See"] + [k for k, _ in scal + vec],
               unreal.CustomMaterialOutputType.CMOT_FLOAT4, "SoundGlint")
    link(uv, "", g, "UV")
    link(see_through(m, -1200, 900), "", g, "See")
    for i, (k, v) in enumerate(scal):
        link(sparam(m, k, v, x=-1000, y=200 + 90 * i), "", g, k)
    for i, (k, v) in enumerate(vec):
        link(vparam(m, k, v, x=-1000, y=600 + 150 * i), "", g, k)
    rgb = node(m, unreal.MaterialExpressionComponentMask, -300, 0, r=True, g=True, b=True, a=False)
    link(g, "", rgb, "")
    to_prop(rgb, "", MP.MP_EMISSIVE_COLOR)
    finish(m)
    # the v3 sprites' leftovers
    for old in ("/Materials/M_SoundSprite", "/FX/SM_SoundSwirl", "/FX/T_FX_SoundArc", "/FX/T_FX_SoundTrail", "/FX/T_FX_SoundRing",
                "/FX/T_FX_SoundGlow"):
        if eal.does_asset_exist(ROOT + old):
            eal.delete_asset(ROOT + old)
            log("soundfx: removed " + ROOT + old)


# ---------------------------------------------------------------- M_Moon
MOON_CODE = r"""
// Port of moon.gdshader: the bite circle slides in from the viewer's right as Bite goes 0 -> 1.
// Rel = world offset from the moon's centre (cm); UE +Y = right, +Z = up as seen from the village.
float2 lp = float2(Rel.y, Rel.z);
float2 c = float2(lerp(2.05, 0.0, Bite), lerp(0.35, 0.0, Bite)) * Radius;
float inside = 1.0 - smoothstep(Radius * 0.99, Radius * 1.03, length(lp - c));
// the moon's dark spots, faded in by Spots when the chapter ends (0 = the plain moon of the match)
float2 q = lp / Radius;
float sp = 0.0;
sp += 1.0 - smoothstep(0.17, 0.25, length(q - float2(-0.32, 0.22)));
sp += 1.0 - smoothstep(0.12, 0.18, length(q - float2(0.22, 0.38)));
sp += 1.0 - smoothstep(0.20, 0.28, length(q - float2(0.12, -0.26)));
sp += 1.0 - smoothstep(0.08, 0.13, length(q - float2(-0.42, -0.28)));
sp += 1.0 - smoothstep(0.06, 0.10, length(q - float2(0.48, -0.02)));
float3 lit = Col * Strength * (1.0 - 0.38 * saturate(sp) * Spots);
return lerp(lit, Col * 0.07, inside * step(0.001, Bite));
"""


def make_moon():
    m = new_material("M_Moon")
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    wp = world_pos(m, -900, 0)
    op = node(m, unreal.MaterialExpressionObjectPositionWS, -900, 150)
    sub = node(m, unreal.MaterialExpressionSubtract, -700, 50)
    link(wp, "", sub, "A")
    link(op, "", sub, "B")
    col = vparam(m, "Col", (1.0, 0.96, 0.82, 1), y=250)
    bite = sparam(m, "Bite", 0.0, y=400)
    rad = sparam(m, "Radius", 1400.0, y=500)
    k = sparam(m, "Strength", 6.0, y=600)
    spots = sparam(m, "Spots", 0.0, y=700)
    c = custom(m, -350, 200, MOON_CODE, ["Rel", "Bite", "Radius", "Col", "Strength", "Spots"], desc="MoonBite")
    link(sub, "", c, "Rel")
    link(bite, "", c, "Bite")
    link(rad, "", c, "Radius")
    link(col, "", c, "Col")
    link(k, "", c, "Strength")
    link(spots, "", c, "Spots")
    to_prop(c, "", MP.MP_EMISSIVE_COLOR)
    finish(m)


# ---------------------------------------------------------------- M_Sea
SEA_H = r"""
// The swell rolls in toward the beach (2026-12-15 fix list: "the waves flow doesnt make sense" - the old sea.gdshader
// port ran its big waves along the shore and its ripples crossed into a grid of dots). s = metres out to sea (UE X),
// gx = metres along the shore (UE Y). Three swells a little off the shore's normal, deep-water speeds (w = sqrt(g k)),
// their crests moving shoreward as T grows.
float gx = WP.y / 100.0;
float s = WP.x / 100.0;
return sin(0.11 * (s * 0.97 + gx * 0.24) + T * 0.95)
     + 0.55 * sin(0.17 * (s * 0.94 - gx * 0.34) + T * 1.25)
     + 0.30 * sin(0.29 * (s * 0.99 + gx * 0.12) + T * 1.65 + 1.3);
"""
SEA_N = r"""
// World-space normal: the swells' analytic slope plus small ripples from the water normal map, two layers drifting
// shoreward at different scales and angles (no fixed-direction cosines: they interfered into a grid).
float gx = WP.y / 100.0;
float s = WP.x / 100.0;
float c1 = cos(0.11 * (s * 0.97 + gx * 0.24) + T * 0.95) * 0.11;
float c2 = cos(0.17 * (s * 0.94 - gx * 0.34) + T * 1.25) * 0.17 * 0.55;
float c3 = cos(0.29 * (s * 0.99 + gx * 0.12) + T * 1.65 + 1.3) * 0.29 * 0.30;
float dS = Amp * (c1 * 0.97 + c2 * 0.94 + c3 * 0.99);
float dG = Amp * (c1 * 0.24 - c2 * 0.34 + c3 * 0.12);
float2 uv1 = WP.xy / 540.0 + float2(-0.020, 0.005) * T;
float2 uv2 = float2(-0.6 * WP.x + 0.8 * WP.y, 0.8 * WP.x + 0.6 * WP.y) / 230.0 + float2(0.007, -0.031) * T;
float2 n1 = Texture2DSample(TWaterN, TWaterNSampler, uv1).rg * 2.0 - 1.0;
float2 n2 = Texture2DSample(TWaterN, TWaterNSampler, uv2).rg * 2.0 - 1.0;
n2 = float2(-0.6 * n2.x + 0.8 * n2.y, 0.8 * n2.x + 0.6 * n2.y);
float2 rip = (n1 + 0.7 * n2) * Ripple;
return normalize(float3(-dS + rip.x, -dG + rip.y, 1.0));
"""

SEA_FOAM = r"""
// Foam: s = metres from the land's straight edge out to sea. The sand bank hides the water on its side of the real
// waterline, so the visible foam hugs the waterline as the swell moves it up and down the bank.
float gx = WP.y / 100.0;
float s = WP.x / 100.0;
float side = 1.0 - smoothstep(195.0, 200.0, abs(gx));            // the land (and its bank) ends at x +-200
float lace = 0.5 + 0.5 * sin(gx * 3.1 + sin(s * 2.3 + T * 1.1) * 1.7) * sin(s * 4.7 - gx * 1.3 - T * 0.9);
// the edge: thick where the water laps the bank, thicker as a swell recedes
float edge = (1.0 - smoothstep(1.6, 3.2 + 0.35 * H, s + 0.25 * sin(gx * 0.8 + T * 0.7))) * lerp(0.1, 0.8, lace * lace);
// small waves rolling in: wobbly crest lines, broken into lengths, only near the shore
float p = s * 0.55 + T * 0.42 + 0.12 * sin(gx * 0.9 + T * 0.3) + 0.06 * sin(gx * 2.3);
float c = frac(p);
float crest = smoothstep(0.0, 0.06, c) * (1.0 - smoothstep(0.08, 0.32, c));
float gaps = smoothstep(-0.25, 0.35, sin(gx * 0.45 + floor(p) * 2.1) + 0.4 * sin(gx * 1.7 - floor(p)));
float near = smoothstep(7.5, 3.0, s) * smoothstep(1.0, 2.0, s);
float roll = crest * gaps * near * lerp(0.6, 1.0, lace);
return saturate(max(edge, roll * 0.85) * side * Foam);
"""


def make_sea():
    m = new_material("M_Sea")
    m.set_editor_property("tangent_space_normal", False)
    # Look pass 4: clear water (Single Layer Water): you see the seabed and pebbles in the shallows, the deep goes
    # blue-green from absorption. The foam is the "surface" layer on top (Opacity = foam).
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_SINGLE_LAYER_WATER)
    wp = world_pos(m, -1000, 0, exclude_offsets=True)
    t = node(m, unreal.MaterialExpressionTime, -1000, 150)
    amp = sparam(m, "Amp", 0.16, y=250)
    rip = sparam(m, "Ripple", 0.16, y=350)
    h = custom(m, -700, 0, SEA_H, ["WP", "T"], unreal.CustomMaterialOutputType.CMOT_FLOAT1, "SeaHeight")
    link(wp, "", h, "WP")
    link(t, "", h, "T")
    # WPO = (0, 0, h * Amp * 100)
    up = node(m, unreal.MaterialExpressionConstant3Vector, -700, 150,
              constant=unreal.LinearColor(0, 0, 100, 0))
    mul1 = node(m, unreal.MaterialExpressionMultiply, -500, 100)
    link(h, "", mul1, "A")
    link(amp, "", mul1, "B")
    mul2 = node(m, unreal.MaterialExpressionMultiply, -350, 100)
    link(mul1, "", mul2, "A")
    link(up, "", mul2, "B")
    to_prop(mul2, "", MP.MP_WORLD_POSITION_OFFSET)
    # colour: mix(Deep, Tint, clamp(h * 0.25 + 0.5))
    deep = vparam(m, "Deep", (0.02, 0.05, 0.10, 1), y=450)
    tint = vparam(m, "Tint", (0.05, 0.10, 0.18, 1), y=600)
    sat = custom(m, -500, 300, "return saturate(H * 0.25 + 0.5);", ["H"],
                 unreal.CustomMaterialOutputType.CMOT_FLOAT1, "SeaMix")
    link(h, "", sat, "H")
    lerp = node(m, unreal.MaterialExpressionLinearInterpolate, -300, 450)
    link(deep, "", lerp, "A")
    link(tint, "", lerp, "B")
    link(sat, "", lerp, "Alpha")
    # foam along the shore (SEA_FOAM): paler, rougher, not metallic
    foam = custom(m, -500, 1250, SEA_FOAM, ["WP", "T", "H", "Foam"], unreal.CustomMaterialOutputType.CMOT_FLOAT1, "SeaFoam")
    link(wp, "", foam, "WP")
    link(t, "", foam, "T")
    link(h, "", foam, "H")
    link(sparam(m, "Foam", 1.0, y=1250), "", foam, "Foam")
    fcol = vparam(m, "FoamColor", (0.62, 0.70, 0.76, 1), y=1350)
    lerp_f = node(m, unreal.MaterialExpressionLinearInterpolate, -150, 450)
    link(lerp, "", lerp_f, "A")
    link(fcol, "", lerp_f, "B")
    link(foam, "", lerp_f, "Alpha")
    to_prop(lerp_f, "", MP.MP_BASE_COLOR)
    to_prop(foam, "", MP.MP_OPACITY)
    # the water volume: scattering from the time-of-day tint (Deep..Tint by wave height), absorption mostly red.
    # Both are per centimetre (Unreal's unit): 0.0035 / cm = 0.35 / m.
    wout = node(m, unreal.MaterialExpressionSingleLayerWaterMaterialOutput, 200, 600)
    scat = node(m, unreal.MaterialExpressionMultiply, 0, 600)
    link(lerp, "", scat, "A")
    link(sparam(m, "ScatterK", 0.0025, y=1550), "", scat, "B")
    absorb = vparam(m, "Absorb", (0.0035, 0.0008, 0.0006, 1), y=1650)
    for pin_a, pin_b in (("ScatteringCoefficients", "Scattering Coefficients"),):
        try:
            link(scat, "", wout, pin_a)
        except RuntimeError:
            link(scat, "", wout, pin_b)
    try:
        link(absorb, "", wout, "AbsorptionCoefficients")
    except RuntimeError:
        link(absorb, "", wout, "Absorption Coefficients")
    try:
        link(sparam(m, "PhaseG", 0.1, y=1750), "", wout, "PhaseG")
    except RuntimeError:
        link(sparam(m, "PhaseG2", 0.1, y=1800), "", wout, "Phase G")
    # a faint glow so the foam reads under the moon, far from the torches
    glow = node(m, unreal.MaterialExpressionMultiply, -150, 1350)
    link(foam, "", glow, "A")
    link(sparam(m, "FoamGlow", 0.4, y=1450), "", glow, "B")
    glow_c = node(m, unreal.MaterialExpressionMultiply, 0, 1350)
    link(glow, "", glow_c, "A")
    link(fcol, "", glow_c, "B")
    to_prop(glow_c, "", MP.MP_EMISSIVE_COLOR)
    n = custom(m, -500, 700, SEA_N, ["WP", "T", "Amp", "Ripple", "TWaterN"], desc="SeaNormal")
    link(tex_objects(m, ["TWaterN"])["TWaterN"], "", n, "TWaterN")
    link(wp, "", n, "WP")
    link(t, "", n, "T")
    link(amp, "", n, "Amp")
    link(rip, "", n, "Ripple")
    to_prop(n, "", MP.MP_NORMAL)
    rough = node(m, unreal.MaterialExpressionLinearInterpolate, -150, 900)
    link(sparam(m, "Roughness", 0.1, y=900), "", rough, "A")
    link(sparam(m, "FoamRoughness", 0.75, y=950), "", rough, "B")
    link(foam, "", rough, "Alpha")
    to_prop(rough, "", MP.MP_ROUGHNESS)
    metal = node(m, unreal.MaterialExpressionLinearInterpolate, -150, 1000, const_b=0.0)
    link(sparam(m, "Metallic", 0.0, y=1000), "", metal, "A")
    link(foam, "", metal, "Alpha")
    to_prop(metal, "", MP.MP_METALLIC)
    to_prop(sparam(m, "Specular", 0.5, y=1100), "", MP.MP_SPECULAR)
    finish(m)


# ---------------------------------------------------------------- M_Sky
SKY_CODE = r"""
// Gradient dome: Top above, Horizon at eye level, Below under the horizon, plus a glow around GlowDir.
float e = Dir.z;
float3 c = lerp(Horizon, Top, pow(saturate(e), 0.55));
c = lerp(c, Below, saturate(-e * 6.0));
float gd = dot(Dir, normalize(GlowDir));
float g = saturate(gd);
// the wide glow uses a wrapped falloff (0 only straight opposite): pow(saturate(dot), < 1) drew a hard straight
// line across the dusk sky where the dot crossed 0
float gw = saturate(gd * 0.5 + 0.5);
c += Glow * (pow(g, GlowSize) * 1.2 + pow(gw, GlowSize * 0.12 + 1.0) * 0.35);
// faint horizon band (the eclipse light low in the sky)
c += Band * exp(-abs(e) * 14.0);
// the sun by day: a soft painted disc (SunCol is black at night; the moon is a mesh)
float s = saturate(dot(Dir, normalize(SunDir)));
c += SunCol * smoothstep(1.0 - SunSize * 1.6, 1.0 - SunSize, s);
// soft cumulus (look pass 4): smooth value-noise fbm on a plane above the dome, drifting slowly. Each cloud is lit
// by the sun: a second look-up a little toward the sun says how much cloud stands in front of the light (shaded
// undersides, bright sunny tops), and the thin edges glow when you look toward the sun (silver lining).
if (Clouds > 0.001 && e > -0.05)
{
    float2 uv = Dir.xy / (e + 0.2) * 0.42 + float2(Time * 0.006, Time * 0.0022);
    float2 toSun = normalize(SunDir.xy + float2(1e-4, 0)) * 0.09;
    float n = 0, ns = 0, amp = 0.55, sum = 0;
    float2 p = uv, q = uv + toSun;
    for (int o = 0; o < 5; o++)
    {
        float2 ip = floor(p), fp = frac(p), iq = floor(q), fq = frac(q);
        fp = fp * fp * (3.0 - 2.0 * fp);
        fq = fq * fq * (3.0 - 2.0 * fq);
        float a = frac(sin(dot(ip, float2(127.1, 311.7))) * 43758.55);
        float b = frac(sin(dot(ip + float2(1, 0), float2(127.1, 311.7))) * 43758.55);
        float cc0 = frac(sin(dot(ip + float2(0, 1), float2(127.1, 311.7))) * 43758.55);
        float d = frac(sin(dot(ip + float2(1, 1), float2(127.1, 311.7))) * 43758.55);
        n += amp * lerp(lerp(a, b, fp.x), lerp(cc0, d, fp.x), fp.y);
        a = frac(sin(dot(iq, float2(127.1, 311.7))) * 43758.55);
        b = frac(sin(dot(iq + float2(1, 0), float2(127.1, 311.7))) * 43758.55);
        cc0 = frac(sin(dot(iq + float2(0, 1), float2(127.1, 311.7))) * 43758.55);
        d = frac(sin(dot(iq + float2(1, 1), float2(127.1, 311.7))) * 43758.55);
        ns += amp * lerp(lerp(a, b, fq.x), lerp(cc0, d, fq.x), fq.y);
        sum += amp;
        amp *= 0.5;
        p = p * 2.03 + float2(17.3, 5.1);
        q = q * 2.03 + float2(17.3, 5.1);
    }
    n /= sum;
    ns /= sum;
    float edge = 1.0 - Clouds * 0.85;
    float cov = smoothstep(edge - 0.05, edge + 0.22, n) * smoothstep(-0.03, 0.18, e);
    float lit = saturate(0.62 + (n - ns) * 4.5);                             // sun side bright, far side in shade
    float sunny = dot(SunCol, float3(0.3, 0.5, 0.2)) > 0.001 ? 1.0 : 0.0;    // no sun at night: flat moonlit clouds
    lit = lerp(0.8, lit, sunny);
    float bright = 0.35 + 0.75 * dot(Horizon, float3(0.3, 0.5, 0.2));          // dimmer clouds in a dark sky
    float3 shadowCol = lerp(Top, Horizon, 0.5) * 1.1;
    float3 cloud = lerp(shadowCol, CloudCol * 1.05, lit) * bright;
    cloud += CloudCol * pow(s, 10.0) * (1.0 - cov) * 2.5 * sunny * bright;  // silver lining toward the sun
    c = lerp(c, cloud, cov * 0.95);
}
return c;
"""


def make_sky():
    m = new_material("M_Sky")
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("is_sky", True)
    wp = world_pos(m, -1000, 0)
    cam = node(m, unreal.MaterialExpressionCameraPositionWS, -1000, 150)
    sub = node(m, unreal.MaterialExpressionSubtract, -800, 50)
    link(wp, "", sub, "A")
    link(cam, "", sub, "B")
    nrm = node(m, unreal.MaterialExpressionNormalize, -650, 50)
    link(sub, "", nrm, "VectorInput")
    top = vparam(m, "Top", (0.006, 0.012, 0.045, 1), y=200)
    hor = vparam(m, "Horizon", (0.04, 0.06, 0.16, 1), y=350)
    below = vparam(m, "Below", (0.004, 0.006, 0.014, 1), y=500)
    glow = vparam(m, "Glow", (0.4, 0.45, 0.6, 1), y=650)
    gdir = vparam(m, "GlowDir", (-0.98, 0.0, 0.19, 0), y=800)
    gsize = sparam(m, "GlowSize", 60.0, y=950)
    band = vparam(m, "Band", (0.02, 0.02, 0.05, 1), y=1050)
    sdir = vparam(m, "SunDir", (-0.5, 0.5, 0.7, 0), y=1200)
    scol = vparam(m, "SunCol", (0, 0, 0, 1), y=1350)
    ssize = sparam(m, "SunSize", 0.0006, y=1500)
    clouds = sparam(m, "Clouds", 0.0, y=1600)
    ccol = vparam(m, "CloudCol", (1, 1, 1, 1), y=1700)
    time = node(m, unreal.MaterialExpressionTime, -650, 1850)
    tex = tex_objects(m, ["TNoise"], x=-650)
    c = custom(m, -350, 300, SKY_CODE, ["Dir", "Top", "Horizon", "Below", "Glow", "GlowDir", "GlowSize", "Band",
                                        "SunDir", "SunCol", "SunSize", "Clouds", "CloudCol", "Time", "TNoise"],
               desc="SkyGradient")
    for name, e in (("Dir", nrm), ("Top", top), ("Horizon", hor), ("Below", below), ("Glow", glow),
                    ("GlowDir", gdir), ("GlowSize", gsize), ("Band", band), ("SunDir", sdir), ("SunCol", scol),
                    ("SunSize", ssize), ("Clouds", clouds), ("CloudCol", ccol), ("Time", time),
                    ("TNoise", tex["TNoise"])):
        link(e, "", c, name)
    to_prop(c, "", MP.MP_EMISSIVE_COLOR)
    finish(m)


# ---------------------------------------------------------------- PP_Painterly
KUWAHARA = r"""
// Generalized 4-quadrant Kuwahara: flattens detail into painted strokes, keeps edges.
float2 uv = GetDefaultSceneTextureUV(Parameters, 14);
float2 px = 1.0 / ViewSize;
int R = (int)clamp(Radius, 1.0, 6.0);
float3 mean[4]; float3 sq[4];
for (int q = 0; q < 4; q++) { mean[q] = 0; sq[q] = 0; }
float n = 0;
for (int j = 0; j <= R; j++) {
  for (int i = 0; i <= R; i++) {
    float3 a = SceneTextureLookup(uv + float2(-i, -j) * px, 14, false).rgb;
    float3 b = SceneTextureLookup(uv + float2( i, -j) * px, 14, false).rgb;
    float3 c = SceneTextureLookup(uv + float2(-i,  j) * px, 14, false).rgb;
    float3 d = SceneTextureLookup(uv + float2( i,  j) * px, 14, false).rgb;
    mean[0] += a; sq[0] += a * a;
    mean[1] += b; sq[1] += b * b;
    mean[2] += c; sq[2] += c * c;
    mean[3] += d; sq[3] += d * d;
    n += 1;
  }
}
float best = 1e9; float3 col = 0;
for (int k = 0; k < 4; k++) {
  float3 mu = mean[k] / n;
  float3 v3 = abs(sq[k] / n - mu * mu);
  float v = v3.r + v3.g + v3.b;
  if (v < best) { best = v; col = mu; }
}
float3 src = SceneTextureLookup(uv, 14, false).rgb;
return lerp(src, col, Strength);
"""


def make_painterly():
    m = new_material("PP_Painterly")
    m.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
    m.set_editor_property("blendable_location", unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
    # A SceneTexture node makes SceneTextureLookup available to the custom code.
    st = node(m, unreal.MaterialExpressionSceneTexture, -900, 0,
              scene_texture_id=unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0)
    vs = node(m, unreal.MaterialExpressionViewSize, -900, 200)
    rad = sparam(m, "Radius", 3.0, y=300)
    k = sparam(m, "Strength", 0.8, y=400)
    c = custom(m, -400, 100, KUWAHARA, ["ViewSize", "Radius", "Strength", "Unused"], desc="Kuwahara")
    link(vs, "", c, "ViewSize")
    link(rad, "", c, "Radius")
    link(k, "", c, "Strength")
    link(st, "Color", c, "Unused")
    to_prop(c, "", MP.MP_EMISSIVE_COLOR)
    finish(m)


# ---------------------------------------------------------------- M_VillageGround / M_Planks (Fab pack textures)
# World-aligned painted ground: sand along the shore (the villagers' banging rows stand on it) and down the bank into the
# sea, grass everywhere inland (look pass 5: a green village, the user's reference), fitted paving stones on the street,
# the walk and the drum's plaza, trodden dirt on the lanes and door steps. WP = absolute world position (cm);
# Godot z = -WP.x / 100 is how far inland a point is, Godot |x| = |WP.y| / 100 how far from the village's centre line.
# Ground grill (2026-12-14, the user's circled edges): every edge is a band, not a line - a path's trodden middle, a
# margin of soil where its stones or dirt sit, the grass's shaded lip, the grass worn paler beside it - and every
# boundary follows the textures (blade tips, pebbles, stone tops stand up) at clump and tuft scale. The lanes' dirt is
# the paving's own pack (HandPainted Ground_1, pebbled), so stone and earth are painted alike. 11 textures: the web's
# mobile renderer has few samplers to spare, so soil, dry grass and the sand's normal reuse the others.
FAB_TEX = {
    "TSand": "/Game/Handpainted_Grass_and_Ground_Textures/Dirt/T_dirt_lighted",
    "TBank": "/Game/Handpainted_Grass_and_Ground_Textures/Rocks/T_dirt_lighted_rocks",
    "TDirt": "/Game/HandPaintedEnvironment/Assets/Landscape/Textures/Summer_textures/Ground_1_texture",
    "TDirtN": "/Game/HandPaintedEnvironment/Assets/Landscape/Textures/Summer_textures/Ground_1_normal",
    "TGrass": "/Game/Handpainted_Grass_and_Ground_Textures/Grass/T_Grass",
    "TGrassN": "/Game/HandPaintedEnvironment/Assets/Landscape/Textures/Summer_textures/Grass_1_normal",
    "TPave": "/Game/HandPaintedEnvironment/Assets/Landscape/Textures/Summer_textures/Ground_2_texture",
    "TPaveN": "/Game/HandPaintedEnvironment/Assets/Landscape/Textures/Summer_textures/Ground_2_normal",
    "TNoise": "/Game/StyleHex_Studio/Shared_Resources/Free_Packs/Shared_Textures/Nosies/T_Noise_1_Mask",
    "TMacro": "/Game/StyleHex_Studio/Shared_Resources/Free_Packs/Shared_Textures/Nosies/T_Macro_Variation",
    "TPlank": "/Game/Fantastic_Village_Pack/textures/T_wood_planks_02_BC",
    "TPlankN": "/Game/Fantastic_Village_Pack/textures/T_wood_planks_02_N",
    "TWaterN": "/Game/Fantastic_Village_Pack/textures/T_FX_water_N",   # the sea's ripples (M_Sea)
}

GROUND_MASKS = r"""
float d = -WP.x / 100.0;
float gx = WP.y / 100.0;
bool top = abs(VN.z) > 0.5;
float2 w = top ? WP.xy / 100.0 : float2(WP.x + WP.y, WP.z) / 100.0;
float n1 = Texture2DSample(TNoise, TNoiseSampler, w / 37.0).r;
float n2 = Texture2DSample(TNoise, TNoiseSampler, w / 11.0 + 0.37).r;
float n3 = Texture2DSample(TNoise, TNoiseSampler, w / 2.3 + 0.71).r;
float n4 = Texture2DSample(TNoise, TNoiseSampler, w / 0.61 + 0.19).r;
float2 uvS = w / 3.0, uvD = w / DirtTile, uvG = w / 3.0, uvP = w / PaveTile;
float3 cS = Texture2DSample(TSand, TSandSampler, uvS).rgb;
float3 cD = Texture2DSample(TDirt, TDirtSampler, uvD).rgb;
float3 cG = Texture2DSample(TGrass, TGrassSampler, uvG).rgb;
// the paving twice, at another scale and offset (no common period: the user saw the stones repeat), in patches a few
// metres across; where the patches meet the brighter stone tops win, so whole stones come from one copy (no ghosts)
float2 uvP2 = (w + float2(3.7, 1.9)) / (PaveTile * 0.83);
float3 cP1 = Texture2DSample(TPave, TPaveSampler, uvP).rgb;
float3 cP2 = Texture2DSample(TPave, TPaveSampler, uvP2).rgb;
float pv = Texture2DSample(TNoise, TNoiseSampler, w / 6.5 + 0.13).r;
float pk = saturate(((pv - 0.5) * 2.0 + (dot(cP2, 0.333) - dot(cP1, 0.333)) * 6.0) * 4.0 + 0.5);
float3 cP = lerp(cP1, cP2, pk);
float lS = dot(cS, 0.333), lD = dot(cD, 0.333), lG = dot(cG, 0.333), lP = dot(cP, 0.333);
// each texture's "height": its brightness as a z-score (measured means and spreads), so blade tips, pebbles and stone
// tops stand up and an edge between two layers follows them
float hG = clamp((lG - 0.080) / 0.009, -3.0, 3.0), hD = clamp((lD - 0.121) / 0.012, -3.0, 3.0);
float hS = clamp((lS - 0.442) / 0.015, -3.0, 3.0);
float rag = (n3 - 0.5) * 0.30 + (n4 - 0.5) * 0.14;   // metres: an edge wanders at clump and tuft scale
float ragW = (n3 - 0.5) * 0.45 + (n4 - 0.5) * 0.2;   // ...wider along the paths
// the beach: Ground::SandEdge (Source/Bakunawa/Ground.cpp), the same expression; the grass takes over at it, raggedly
float sandEdge = SandTo + 1.2 * sin(gx * 0.21 + 0.6) + 0.5 * sin(gx * 0.53 + 2.1) + 0.2 * sin(gx * 1.37 + 0.3) + (n1 - 0.5) * 0.6;
float ds = d - sandEdge;                               // metres inland of the sand's edge
float ts = smoothstep(-0.35, 0.35, ds + rag * 0.9);  // a band under a metre wide, wandering at clump scale
float sandK = 1.0 - smoothstep(0.3, 0.7, ts + hG * 0.12);   // ...in which the blades decide
// the footpaths (Source/Bakunawa/Paths.h) baked into TPath over the rectangle PathX0, PathZ0, PathW, PathH (metres; a
// vector parameter reaches a Custom node as float3, so four scalars): red = Paths::Dist, green = Paths::PavedDist,
// signed metres from the edge (negative on the path) stored as 0.5 + d / (2 * MaskRange)
float2 pm = Texture2DSample(TPath, TPathSampler, float2((gx - PathX0) / PathW, (d - PathZ0) / PathH)).rg;
float dA = (pm.r - 0.5) * 2.0 * MaskRange;
float dP = (pm.g - 0.5) * 2.0 * MaskRange;
// the grass begins GrassEdge beyond a path's edge (Paths::GRASS_EDGE: Dressing's edge clumps stand on that line) and
// thins out over a band either side of it: the bare earth shows between the blades first (a height blend on the
// painted strokes), so grass and path meet in patches, not along a line
// along the paving the strip of bare earth before the grass comes and goes (none at all, to half a metre)
float nearPave = 1.0 - smoothstep(0.05, 0.5, dP - dA);
float rim = GrassEdge * lerp(1.0, lerp(-0.8, 2.6, saturate(n3 * 1.8 - 0.4)), nearPave);
float e = dA - rim + ragW;
float tg = smoothstep(-GrassBand, GrassBand, e);
float grassIn = smoothstep(0.4, 0.6, tg + hG * 0.1);   // grass against the paths (the sand is laid over it after)
float grass = grassIn * (1.0 - sandK);                  // ...and as it shows
// bare ground: a lane's trodden dirt, a little darker toward its edges (no stripe: a gradient)
float soilK = smoothstep(-SoilIn, 0.3, dA + rag * 0.6 + hD * 0.02);
// the paving: at its edge the stones go one by one - the grout first, then the stones' rims, their bright tops last
float pin = -dP;                                         // metres inside the paving
float paved = saturate((pin + 0.05 + (n4 - 0.5) * 0.12) * 7.0 + (lP - PaveMid) * PaveEdge);
float n5 = Texture2DSample(TNoise, TNoiseSampler, w / 0.43 + 0.53).r;
paved *= 1.0 - (1.0 - smoothstep(0.15, 0.55, pin)) * smoothstep(0.6, 0.66, n5);   // a few outer stones gone
float stone = smoothstep(PaveMid - 0.025, PaveMid + 0.02, lP);
// where the paving meets the beach the sand drifts over its edge: the joints fill first, then the stones sink under it
// (the user circled a dark scalloped band there)
float bury = sandK * (1.0 - smoothstep(0.0, 0.75, pin + (n3 - 0.5) * 0.5));
paved *= 1.0 - bury * lerp(1.0, 0.55, stone);
// the bank: the beach's sand curving down into the sea (Shore.h), damp toward the water, lit by its own curve
float slope = saturate((0.97 - VN.z) * 8.0);
float wet = 1.0 - smoothstep(-1.15, -0.45, WP.z / 100.0 + (n2 - 0.5) * 0.2);
// under the sea (-1.2 m) the sand is not a shiny wet film any more: seen through the clear water (look pass 4) a glossy
// seabed mirrors the moon into a cyan glow, so it goes back to rough and only a little darker
float under = smoothstep(-1.15, -1.7, WP.z / 100.0);
wet *= 1.0 - under * 0.75;
// deeper down the sea floor turns to pebbly sand (look pass 4's clear water over stones), mapped along the coast
float bed = smoothstep(-1.3, -1.9, WP.z / 100.0 + (n1 - 0.5) * 0.15);
float2 wb = float2(WP.y, WP.x - WP.z) / 141.0;
"""

GROUND_COLOR = GROUND_MASKS + r"""
float mac = Texture2DSample(TMacro, TMacroSampler, w / 23.0).r;
float mac2 = Texture2DSample(TMacro, TMacroSampler, w / 17.0 + 0.43).r;
// grass: lusher and drier stretches (the same painting at another scale, sun-dried), worn paler beside the paths and
// drier toward the sand; warm and cool patches
float3 cGD = Texture2DSample(TGrass, TGrassSampler, w / 5.3 + 0.27).rgb;
cGD = dot(cGD, 0.333) * DryTint.rgb * 2.6;
float dry = saturate(smoothstep(0.4, 0.7, mac2 + (n1 - 0.5) * 0.5) * DryAmt
                     + (1.0 - smoothstep(0.0, WearW, e)) * WearAmt + (1.0 - smoothstep(0.0, 1.6, ds)) * 0.3);
cG = lerp(cG * GrassTint.rgb, cGD, dry) * lerp(0.88, 1.06, n1) * lerp(float3(1.04, 1.0, 0.92), float3(0.95, 1.0, 1.05), mac);
cG *= lerp(0.85, 1.12, Texture2DSample(TMacro, TMacroSampler, w / 31.0 + 0.71).r);   // lighter and darker stretches
cG *= 1.0 - RootDark * (1.0 - tg);   // the thinning blades' roots are in their own shade
// bare ground: the pebbled dirt, paler where it is trodden down the middle, darker soil toward its edges
cD = lerp(cD, dot(cD, 0.333) * DirtTint.rgb * 1.8, DirtGrey) * DirtTint.rgb * DirtBright * lerp(0.9, 1.06, n2);
cD *= lerp(1.0, WornBright, smoothstep(-0.15, -0.8, dA));
float3 cO = lerp(cD, dot(cD, 0.333).xxx, 0.25) * SoilTint.rgb;
float3 col = lerp(lerp(cD, cO, soilK), cG, grassIn);
// the sand: the painting's grain drawn out (it is faint), drifts of paler and darker sand, wind ripples parallel to the
// shore, duller where the grass's litter blows onto it, dimmer by moonlight
cS = lerp(cS, lS * SandTint.rgb * 1.02, SandPale);
cS *= (1.0 + hS * SandGrain) * lerp(0.92, 1.05, n2) * lerp(float3(1.02, 1.0, 0.96), float3(0.98, 1.0, 1.03), n1);
float rip = sin(d * 5.2 + gx * 0.35 + (n3 - 0.5) * 4.0 + (n1 - 0.5) * 6.0);
cS *= 1.0 - SandRipple * smoothstep(0.55, 1.0, rip) * smoothstep(0.3, 0.7, n2);
cS *= 1.0 - SandNightDim * SandNight;
float dirty = smoothstep(-1.4, -0.05, ds + rag) * smoothstep(0.2, 1.4, dP);   // clean sand along the paving
cS = lerp(cS, lerp(cS, cD, 0.35) * 0.82, dirty * DirtySand);
col = lerp(col, cS, sandK);
// the paving: softer grout, stone not gold; the outer stones sit lower in the soil, and their grout fills with what
// lies beside it (grass along the grass, dirt where a lane comes in, sand on the beach)
cP = lerp(PaveAvg.rgb, cP, PaveContrast);
cP = lerp(cP, dot(cP, 0.333).xxx, PaveGrey) * PaveTint.rgb;
cP *= lerp(0.94, 1.0, smoothstep(0.0, 0.45, pin)) * lerp(0.9, 1.08, n4) * lerp(float3(1.03, 1.0, 0.95), float3(0.96, 1.0, 1.04), n3);
float fillK = (1.0 - stone) * (1.0 - smoothstep(0.05, 0.6, pin + (n3 - 0.5) * 0.4));
float3 fill = lerp(lerp(cD, cO, 0.6), cG, smoothstep(-0.9, -0.2, dA));
cP = lerp(cP, lerp(fill, cS * 0.9, sandK), fillK);   // sand in the joints, a little in their shade
col = lerp(col, cP, paved);
// bare earth between grass patches lies in the blades' shade: holes in the turf read as dips (not on the sand)
col *= 1.0 - LipDark * smoothstep(0.15, 0.75, tg) * (1.0 - grassIn) * (1.0 - sandK) * (1.0 - paved * stone);
float3 cB = Texture2DSample(TBank, TBankSampler, wb / BankTile).rgb;
cB = lerp(cB, dot(cB, 0.333) * SandTint.rgb * 1.35, BankPale) * BankBright;
col = lerp(col, cB, bed);
col *= lerp(1.0, 1.0 - WetDark, wet);
col *= lerp(0.85, 1.08, mac) * Bright;
return float4(col, lerp(lerp(0.95, PaveRough, paved * stone), 0.42, wet));
"""

GROUND_NORMAL = GROUND_MASKS + r"""
if (!top || slope > 0.99) { return VN; }   // the bank is lit as the curve it is
float2 nD = Texture2DSample(TDirtN, TDirtNSampler, uvD).rg * 2.0 - 1.0;
float2 nS = Texture2DSample(TDirtN, TDirtNSampler, uvS * 1.7).rg * 2.0 - 1.0;   // sand: the dirt's ripples, faint
float2 nG = Texture2DSample(TGrassN, TGrassNSampler, uvG).rg * 2.0 - 1.0;
float2 nP = lerp(Texture2DSample(TPaveN, TPaveNSampler, uvP).rg, Texture2DSample(TPaveN, TPaveNSampler, uvP2).rg, pk) * 2.0 - 1.0;
float2 n = lerp(nD * DirtNormalK, nG * GrassNormalK, grass);
n = lerp(n, nS * SandNormalK, sandK);
n = lerp(n, nP * PaveNormalK * lerp(0.5, 1.0, stone), paved) * NormalK * (1.0 - wet * 0.7);
return normalize(lerp(normalize(float3(n.x, -n.y, 1.0)), VN, slope));
"""

PLANK_COLOR = r"""
bool top = abs(VN.z) > 0.5;
float2 w = top ? float2(WP.y, WP.x) / 100.0 : float2(WP.x + WP.y, WP.z) / 100.0;
float3 c = Texture2DSample(TPlank, TPlankSampler, w / 2.5).rgb;
float l = dot(c, 0.333);
return lerp(c, l * float3(1.0, 0.93, 0.85), Weather) * Bright;
"""

PLANK_NORMAL = r"""
if (abs(VN.z) <= 0.5) { return VN; }
float2 n = Texture2DSample(TPlankN, TPlankNSampler, float2(WP.y, WP.x) / 250.0).rg * 2.0 - 1.0;
return normalize(float3(n.y * NormalK, -n.x * NormalK, 1.0));
"""


# texture parameters the game sets at run time, with their placeholder (the ground's path mask: a transient sRGB
# texture baked from Paths::Field, ABakunawaGame::BakePathMask; black = no path)
PARAM_TEX = {"TPath": "/Engine/EngineResources/Black"}


def tex_objects(m, names, x=-1300):
    out = {}
    for i, n in enumerate(names):
        t = unreal.load_asset(PARAM_TEX.get(n) or FAB_TEX[n])
        if not t:
            raise RuntimeError("missing texture " + (PARAM_TEX.get(n) or FAB_TEX[n]))
        if n in PARAM_TEX:
            e = node(m, unreal.MaterialExpressionTextureObjectParameter, x, i * 120, texture=t)
            e.set_editor_property("parameter_name", n)
            out[n] = e
            continue
        e = node(m, unreal.MaterialExpressionTextureObject, x, i * 120, texture=t)
        if t.get_editor_property("compression_settings") == unreal.TextureCompressionSettings.TC_NORMALMAP:
            e.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        out[n] = e
    return out


def world_mapped(name, color_code, normal_code, textures, scalars, vectors):
    """A lit opaque material whose colour (+ roughness in .a) and world normal come from two Custom nodes."""
    m = new_material(name)
    m.set_editor_property("tangent_space_normal", False)
    wp = world_pos(m, -1300, -300)
    vn = node(m, unreal.MaterialExpressionVertexNormalWS, -1300, -150)
    tex = tex_objects(m, textures)
    params = {}
    for i, (k, v) in enumerate(scalars.items()):
        params[k] = sparam(m, k, v, -1100, 1300 + i * 100)
    for i, (k, v) in enumerate(vectors.items()):
        params[k] = vparam(m, k, v, -1100, 2000 + i * 150)
    color_inputs = [n for n in ["WP", "VN"] + list(tex) + list(params) if n in color_code]
    normal_inputs = [n for n in ["WP", "VN"] + list(tex) + list(params) if n in normal_code]
    src = dict(WP=wp, VN=vn, **tex, **params)
    is_ground = "return float4" in color_code
    cc = custom(m, -600, 0, color_code, color_inputs,
                unreal.CustomMaterialOutputType.CMOT_FLOAT4 if is_ground else unreal.CustomMaterialOutputType.CMOT_FLOAT3,
                name + "Color")
    for n in color_inputs:
        link(src[n], "", cc, n)
    nc = custom(m, -600, 600, normal_code, normal_inputs, desc=name + "Normal")
    for n in normal_inputs:
        link(src[n], "", nc, n)
    if is_ground:
        rgb = node(m, unreal.MaterialExpressionComponentMask, -300, 0, r=True, g=True, b=True, a=False)
        link(cc, "", rgb, "")
        alpha = node(m, unreal.MaterialExpressionComponentMask, -300, 150, r=False, g=False, b=False, a=True)
        link(cc, "", alpha, "")
        to_prop(rgb, "", MP.MP_BASE_COLOR)
        to_prop(alpha, "", MP.MP_ROUGHNESS)
    else:
        to_prop(cc, "", MP.MP_BASE_COLOR)
        to_prop(sparam(m, "Roughness", 0.9, -300, 200), "", MP.MP_ROUGHNESS)
    to_prop(nc, "", MP.MP_NORMAL)
    to_prop(sparam(m, "Specular", 0.2, -300, 300), "", MP.MP_SPECULAR)
    finish(m)


def make_ground():
    # M_VillageGround (was M_Ground until the ground blend pass, 2026-12-14: a stuck process held M_Ground's file)
    world_mapped("M_VillageGround", GROUND_COLOR, GROUND_NORMAL,
                 ["TSand", "TBank", "TDirt", "TDirtN", "TGrass", "TGrassN", "TPave", "TPaveN", "TNoise", "TMacro", "TPath"],
                 {"SandTo": 7.6,   # Ground::SAND_TO
                  "SandPale": 0.5, "Bright": 1.5, "NormalK": 0.8,
                  "DirtTile": 4.2, "DirtGrey": 0.3, "DirtBright": 1.1, "DirtySand": 0.9, "SandGrain": 0.05, "SandRipple": 0.07, "SandNightDim": 0.3, "SandNight": 0.0, "WornBright": 1.1, "SoilIn": 0.6, "GrassBand": 0.32,
                  "GrassEdge": 0.2,   # Paths::GRASS_EDGE
                  "DryAmt": 0.55, "WearW": 1.0, "WearAmt": 0.45, "RootDark": 0.15, "LipDark": 0.25,
                  "PaveTile": 2.0, "PaveMid": 0.14, "PaveEdge": 5.0, "PaveContrast": 0.7, "PaveGrey": 0.32, "PaveRough": 0.8, "PaveNormalK": 0.6,
                  "PathX0": -48.0, "PathZ0": 4.0, "PathW": 96.0, "PathH": 36.0, "MaskRange": 2.0,   # Paths::MASK_*; the game sets them too
                  "BankTile": 1.6, "BankPale": 0.2, "BankBright": 0.7, "WetDark": 0.4, "SandNormalK": 0.2,
                  "DirtNormalK": 0.5, "GrassNormalK": 0.3},
                 {"SandTint": (1.0, 0.85, 0.6, 1), "DirtTint": (1.0, 0.88, 0.7, 1), "SoilTint": (0.82, 0.76, 0.66, 1),
                  "GrassTint": (0.9, 1.0, 0.85, 1), "DryTint": (0.55, 0.62, 0.22, 1),
                  "PaveTint": (0.92, 0.85, 0.74, 1),
                  "PaveAvg": (0.29, 0.175, 0.06, 1)})   # Ground_2_texture's mean colour (linear)


def make_planks():
    world_mapped("M_Planks", PLANK_COLOR, PLANK_NORMAL, ["TPlank", "TPlankN"],
                 {"Weather": 0.35, "Bright": 0.9, "NormalK": 0.6}, {})


# ---------------------------------------------------------------- MI_Grass (look pass 5)
# The StyleHex grass instance takes its base colour from a runtime virtual texture its demo terrain writes ("Use RVT as
# Base Color?"). The game has no such terrain, so the RVT reads black: dark blades, and grass far off (where the top
# colour fades out) nearly black. MI_Grass is the same instance with that switch off; the game sets its Base Color /
# Top Color to the ground's green (ABakunawaGame::BuildDressing, Palette in Dressing.h).
GRASS_SRC = "/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Materials/Mat_Foliage/MI_Fol_Grass_Atlas"


def make_foliage():
    path = MAT_DIR + "/MI_Grass"
    if eal.does_asset_exist(path):
        eal.delete_asset(path)
    parent = unreal.load_asset(GRASS_SRC)
    if not parent:
        raise RuntimeError("missing " + GRASS_SRC)
    mi = tools.create_asset("MI_Grass", MAT_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mi.set_editor_property("parent", parent)
    mel.set_material_instance_static_switch_parameter_value(mi, "Use RVT as Base Color?", False)
    mel.update_material_instance(mi)
    if mel.get_material_instance_static_switch_parameter_value(mi, "Use RVT as Base Color?"):
        raise RuntimeError("MI_Grass: the RVT switch did not turn off")
    eal.save_loaded_asset(mi)
    log("saved " + mi.get_path_name())


# ---------------------------------------------------------------- map + sounds
def make_map():
    if eal.does_asset_exist(MAP_PATH):
        log("map exists: " + MAP_PATH)
        return
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if not les.new_level(MAP_PATH):
        raise RuntimeError("new_level failed")
    les.save_current_level()
    log("saved map " + MAP_PATH)


def import_sounds():
    tasks = []
    for f in sorted(os.listdir(SOUNDS)):
        if not f.endswith(".wav"):
            continue
        t = unreal.AssetImportTask()
        t.set_editor_property("filename", os.path.join(SOUNDS, f))
        t.set_editor_property("destination_path", AUDIO_DIR)
        t.set_editor_property("destination_name", "S_" + f[:-4].capitalize())
        t.set_editor_property("automated", True)
        t.set_editor_property("replace_existing", True)
        t.set_editor_property("save", True)
        tasks.append(t)
    tools.import_asset_tasks(tasks)
    for t in tasks:
        log("imported " + ", ".join(t.get_editor_property("imported_object_paths")))


def import_logo():
    """The user's Bakunawa logo (docs/brand) for the title menu: a UI texture, no mips, never streamed."""
    src = os.path.normpath(os.path.join(os.path.dirname(__file__), "..", "docs", "brand", "bakunawa-logo.png"))
    t = unreal.AssetImportTask()
    t.set_editor_property("filename", src)
    t.set_editor_property("destination_path", "/Game/Bakunawa/UI")
    t.set_editor_property("destination_name", "T_Logo")
    t.set_editor_property("automated", True)
    t.set_editor_property("replace_existing", True)
    t.set_editor_property("save", False)
    tools.import_asset_tasks([t])
    tex = unreal.load_asset("/Game/Bakunawa/UI/T_Logo.T_Logo")
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property("never_stream", True)
    tex.set_editor_property("srgb", True)
    eal.save_loaded_asset(tex)
    log("imported " + tex.get_path_name())


UIART_DIR = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "UIArt"))
UIKIT_CPP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Source", "Bakunawa", "UiKit.cpp"))
UI_TILED = {"BossEaten"}   # wrapped left-right; everything else is clamped (9-sliced or drawn whole)


def import_ui():
    """The UI art kit (UIArt/<Name>.png, made in ChatGPT and grilled, see UIArt/PROMPTS.md) -> /Game/Bakunawa/UI/Kit/
    T_UI_<Name>: uncompressed RGBA UI textures, no mips, never streamed, sRGB. The list and sizes come from UiKit.cpp
    (the game's table), and a picture whose size differs from its entry stops the step."""
    import re
    import struct
    with open(UIKIT_CPP, encoding="utf-8") as f:
        kit = [(n, int(w), int(h)) for n, w, h in re.findall(r'\{ TEXT\("(\w+)"\), (\d+), (\d+) \}', f.read())]
    if not kit:
        raise RuntimeError("no kit entries found in " + UIKIT_CPP)
    dest = "/Game/Bakunawa/UI/Kit"
    eal.make_directory(dest)
    for name, w, h in kit:
        src = os.path.join(UIART_DIR, name + ".png")
        with open(src, "rb") as f:
            head = f.read(26)     # PNG signature, IHDR: width, height, bit depth, colour type (6 = RGBA)
        pw, ph = struct.unpack(">II", head[16:24])
        if head[:8] != b"\x89PNG\r\n\x1a\n" or (pw, ph) != (w, h) or head[25] != 6:
            raise RuntimeError("%s is %dx%d colour type %d, the kit says %dx%d RGBA" % (src, pw, ph, head[25], w, h))
        t = unreal.AssetImportTask()
        t.set_editor_property("filename", src)
        t.set_editor_property("destination_path", dest)
        t.set_editor_property("destination_name", "T_UI_" + name)
        t.set_editor_property("automated", True)
        t.set_editor_property("replace_existing", True)
        t.set_editor_property("save", False)
        tools.import_asset_tasks([t])
        tex = unreal.load_asset(dest + "/T_UI_" + name + ".T_UI_" + name)
        tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
        tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        tex.set_editor_property("never_stream", True)
        tex.set_editor_property("srgb", True)
        addr = unreal.TextureAddress.TA_WRAP if name in UI_TILED else unreal.TextureAddress.TA_CLAMP
        tex.set_editor_property("address_x", addr)
        tex.set_editor_property("address_y", unreal.TextureAddress.TA_CLAMP)
        eal.save_loaded_asset(tex)
        log("imported " + tex.get_path_name())


FONTS_DIR = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Fonts"))
# The HUD's faces (SIL OFL, Fonts/OFL-*.txt): Cinzel Bold for titles and small caps, Nunito SemiBold for text, its
# italic for the second (English / Tagalog) lines. Nunito ships only as a variable font: the SemiBold files are static
# instances cut at wght=600 with fontTools (python -m fontTools.varLib.instancer "Nunito[wght].ttf" wght=600).
FONTS = {"F_Title": "Cinzel-Bold.ttf", "F_Body": "Nunito-SemiBold.ttf", "F_Italic": "Nunito-SemiBoldItalic.ttf"}


def import_fonts():
    """Each TTF -> a font face FF_<name>, then a runtime UFont F_<name> using it (/Game/Bakunawa/UI/Fonts).
    The typeface entry is set in C++ (unreal.BakunawaToolLib.set_font_face): Python cannot reach it."""
    dest = "/Game/Bakunawa/UI/Fonts"
    eal.make_directory(dest)
    for font_name, ttf in FONTS.items():
        face_name = "FF" + font_name[1:]
        t = unreal.AssetImportTask()
        t.set_editor_property("filename", os.path.join(FONTS_DIR, ttf))
        t.set_editor_property("destination_path", dest)
        t.set_editor_property("destination_name", face_name)
        t.set_editor_property("automated", True)
        t.set_editor_property("replace_existing", True)
        t.set_editor_property("save", False)
        tools.import_asset_tasks([t])
        face = unreal.load_asset(dest + "/" + face_name + "." + face_name)
        if not isinstance(face, unreal.FontFace):
            raise RuntimeError("font face not made from " + ttf + ": " + str(t.get_editor_property("imported_object_paths")))
        eal.save_loaded_asset(face)
        path = dest + "/" + font_name + "." + font_name
        font = unreal.load_asset(path) if eal.does_asset_exist(path) else None
        if font is None:
            font = tools.create_asset(font_name, dest, unreal.Font, unreal.FontFactory())
        # the game module's helper: this step must run in Bakunawa.uproject (Tools/run.ps1 -MakeAssets -Only fonts
        # -WithModule); BakunawaAssets.uproject has no code module
        cls = unreal.load_class(None, "/Script/Bakunawa.BakunawaToolLib")
        if cls is None:
            raise RuntimeError("fonts needs the game module: run Tools/run.ps1 -MakeAssets -Only fonts -WithModule")
        if not unreal.get_default_object(cls).call_method("SetFontFace", (font, face)):
            raise RuntimeError("set_font_face failed for " + font_name)
        eal.save_loaded_asset(font)
        log("imported " + face.get_path_name() + " -> " + font.get_path_name())


def import_storyart():
    """Chapter 0's story pictures (StoryArt/*.png, made for the jam): the scenes and Lola's 6 portraits as UI
    textures T_Story_<name> (no mips, never streamed); the scenes have no alpha, the portraits keep theirs.
    Bakunawa_Sheet.png is a design reference only and is not imported."""
    src_dir = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "StoryArt"))
    dest = "/Game/Bakunawa/UI/Story"
    eal.make_directory(dest)
    for name in sorted(os.listdir(src_dir)):
        stem, ext = os.path.splitext(name)
        if ext.lower() != ".png" or stem == "Bakunawa_Sheet":
            continue
        t = unreal.AssetImportTask()
        t.set_editor_property("filename", os.path.join(src_dir, name))
        t.set_editor_property("destination_path", dest)
        t.set_editor_property("destination_name", "T_Story_" + stem)
        t.set_editor_property("automated", True)
        t.set_editor_property("replace_existing", True)
        t.set_editor_property("save", False)
        tools.import_asset_tasks([t])
        path = dest + "/T_Story_" + stem + ".T_Story_" + stem
        tex = unreal.load_asset(path)
        tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
        tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        tex.set_editor_property("never_stream", True)
        tex.set_editor_property("srgb", True)
        eal.save_loaded_asset(tex)
        log("imported " + tex.get_path_name())


# The user's Tripo models (Tripo/*.fbx, generated in Tripo for the jam; docs/tripo-assets.md): file id -> asset name
TRIPO_DIR = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Tripo"))
MODELS_DIR = ROOT + "/Models"
TRIPO = {
    "0d43c436": "SM_BahayKubo_A", "34c7a690": "SM_BahayKubo_B", "696a9bbb": "SM_BahayKubo_C",
    "a5cf5694": "SM_BahayKubo_D", "18a36af2": "SM_Drum", "cdee4ab6": "SM_Bell", "50fa0cf0": "SM_BellFrame",
    "3a2daf3f": "SM_Bangka", "cd92c2a5": "SM_CoconutPalm_A", "dc9dab62": "SM_CoconutPalm_B",
    "415bcc0a": "SM_BananaPlant",
}


def mesh_points(mesh):
    """Every vertex position of LOD 0 (cm, mesh space)."""
    desc = mesh.get_static_mesh_description(0)
    pts = []
    for i in range(desc.get_vertex_count()):
        pts.append(desc.get_vertex_position(unreal.VertexID(i)))
    return pts


def ladder_foot(pts):
    """A bahay kubo's ladder foot: the side where the low vertices (bottom 12%) stick out past everything above half
    height; the foot is the centroid of the low vertices within 15 cm of that side's extreme."""
    zmin = min(p.z for p in pts)
    zmax = max(p.z for p in pts)
    low = [p for p in pts if p.z < zmin + 0.12 * (zmax - zmin)]
    high = [p for p in pts if p.z > zmin + 0.5 * (zmax - zmin)]
    best = None
    for axis, sign in (("x", 1), ("x", -1), ("y", 1), ("y", -1)):
        lo_ext = max(sign * getattr(p, axis) for p in low)
        hi_ext = max(sign * getattr(p, axis) for p in high)
        if best is None or lo_ext - hi_ext > best[0]:
            best = (lo_ext - hi_ext, axis, sign, lo_ext)
    margin, axis, sign, ext = best
    foot = [p for p in low if sign * getattr(p, axis) > ext - 15.0]
    cx = sum(p.x for p in foot) / len(foot)
    cy = sum(p.y for p in foot) / len(foot)
    return "ladder side %s%s (sticks out %.0f cm past the roof), foot at x %.1f y %.1f" % (
        "+" if sign > 0 else "-", axis, margin, cx, cy)


def expr_class(name):
    """A material expression class, also one Python does not expose by name; None if the engine has none."""
    cls = getattr(unreal, name, None)
    if not cls:
        try:
            cls = unreal.load_class(None, "/Script/Engine." + name)
        except Exception:   # noqa: BLE001 - not there: the caller does without
            cls = None
    return cls


DITHER_FN = "/Engine/Functions/Engine_MaterialFunctions02/Utility/DitherTemporalAA.DitherTemporalAA"


def link_any(a, a_out, b, names):
    """link() to the first of b's input names that takes it (an input's script name and display name can differ)."""
    for n in names:
        if mel.connect_material_expressions(a, a_out, b, n):
            return
    raise RuntimeError("link failed: %s.%s -> %s.%s" % (a.get_name(), a_out, b.get_name(), "/".join(names)))


def make_tripo_material(name="M_Tripo", fade=False):
    """M_Tripo: the Tripo models' one material - their baked colour texture, matte, instancing on (palms, bananas and
    bangkas are instanced), both sides drawn: the models are hollow shells whose faces point outward only, so one-sided
    a roof slope seen from below and the far wall seen through a window vanish (user report, 2026-12-15). The
    importer's own material instances sit on an engine plugin material we cannot flag.
    fade (M_TripoFoliage, the bananas): masked, the leaves dither out between FadeNear and FadeNear + FadeRange cm from
    the camera, so a plant taller than the follow camera may stand where it goes; its shadow stays whole."""
    m = new_material(name)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    m.set_editor_property("two_sided", True)
    tex = node(m, unreal.MaterialExpressionTextureSampleParameter2D, -600, 0, parameter_name="BaseColor")
    # the colour grade (2026-12-15 fix list: the houses, bell frame and drum were too saturated for the scene's light):
    # tint, then toward grey by 1 - Saturation, then Brightness
    grade = custom(m, -300, 100, TRIPO_GRADE_CODE, ["C", "Tint", "Saturation", "Brightness"], desc="TripoGrade")
    link(tex, "RGB", grade, "C")
    link(vparam(m, "Tint", (1, 1, 1, 1), y=250), "", grade, "Tint")
    link(sparam(m, "Saturation", 1.0, y=650), "", grade, "Saturation")
    link(sparam(m, "Brightness", 1.0, y=700), "", grade, "Brightness")
    to_prop(grade, "", MP.MP_BASE_COLOR)
    # the wind (fix list: "i want the tripo tree leaves to moving"): the crown sways, the leaves flutter; 0 for the
    # houses, bell and drum
    wind = custom(m, -300, 900, TRIPO_WIND_CODE, ["P", "WP", "T", "Rand", "WindAmp", "Flutter"], desc="TripoWind")
    link(node(m, unreal.MaterialExpressionPreSkinnedPosition, -650, 900), "", wind, "P")
    link(world_pos(m, -650, 980, exclude_offsets=True), "", wind, "WP")
    link(node(m, unreal.MaterialExpressionTime, -650, 1060), "", wind, "T")
    link(node(m, unreal.MaterialExpressionPerInstanceRandom, -650, 1140), "", wind, "Rand")
    link(sparam(m, "WindAmp", 0.0, x=-650, y=1220), "", wind, "WindAmp")
    link(sparam(m, "Flutter", 0.0, x=-650, y=1300), "", wind, "Flutter")
    to_prop(wind, "", MP.MP_WORLD_POSITION_OFFSET)
    to_prop(sparam(m, "Roughness", 0.8, y=350), "", MP.MP_ROUGHNESS)
    to_prop(sparam(m, "Specular", 0.35, y=450), "", MP.MP_SPECULAR)
    to_prop(sparam(m, "Metallic", 0.0, y=550), "", MP.MP_METALLIC)
    if fade:
        m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
        depth = node(m, unreal.MaterialExpressionPixelDepth, -1000, 700)
        sub = node(m, unreal.MaterialExpressionSubtract, -800, 700)
        link(depth, "", sub, "A")
        link(sparam(m, "FadeNear", 80.0, x=-1000, y=800), "", sub, "B")
        div = node(m, unreal.MaterialExpressionDivide, -650, 700)
        link(sub, "", div, "A")
        link(sparam(m, "FadeRange", 170.0, x=-800, y=850), "", div, "B")
        sat = node(m, unreal.MaterialExpressionSaturate, -500, 700)
        link(div, "", sat, "")
        # DitherTemporalAA is an engine material function in UE5, not an expression
        dither = node(m, unreal.MaterialExpressionMaterialFunctionCall, -350, 700)
        dither.set_editor_property("material_function", unreal.load_asset(DITHER_FN))
        link_any(sat, "", dither, ("Alpha Threshold", "AlphaThreshold", ""))
        sw_cls = expr_class("MaterialExpressionShadowReplace")   # the "Shadow Pass Switch" node
        if sw_cls:   # the shadow stays whole (without it the light's depth is far past FadeRange anyway)
            sw = node(m, sw_cls, -150, 750)
            link_any(dither, "", sw, ("Default",))
            link_any(node(m, unreal.MaterialExpressionConstant, -350, 850, r=1.0), "", sw, ("Shadow",))
            to_prop(sw, "", MP.MP_OPACITY_MASK)
        else:
            log("M_TripoFoliage: no Shadow Pass Switch, the dither drives the shadow pass too")
            to_prop(dither, "", MP.MP_OPACITY_MASK)
    finish(m)
    return m


TRIPO_GRADE_CODE = r"""
float3 c = C * Tint;
float l = dot(c, float3(0.3, 0.59, 0.11));
return lerp(l.xxx, c, Saturation) * Brightness;
"""

TRIPO_WIND_CODE = r"""
// P: the vertex in the mesh's own space (cm; every Tripo mesh is 100 cm at most, its base at the origin). The offset
// grows with height squared (the trunk's foot stays put), the leaves flutter more the further out they reach.
float h = saturate(P.z / 100.0);
float r = saturate(length(P.xy) / 50.0);
float ph = Rand * 6.2831853;
float gust = 0.65 + 0.35 * sin(T * 0.37 + ph * 0.5);
float sway = (0.7 * sin(T * 1.05 + ph) + 0.3 * sin(T * 1.83 + ph * 1.7)) * gust;
float3 dir = normalize(float3(-0.85, 0.5, 0.0));   // the sea breeze, blowing inland
float3 o = dir * sway * WindAmp * h * h;
float f = sin(T * 4.1 + dot(WP, float3(0.031, 0.023, 0.017)) + ph) + 0.5 * sin(T * 6.7 + dot(WP, float3(-0.019, 0.037, 0.011)));
o += float3(0.35, 0.45, 1.0) * f * Flutter * r * h;
return o;
"""

# models whose leaves fade near the camera (M_TripoFoliage; Dressing's bCameraFade kinds)
TRIPO_FADE = {"SM_BananaPlant"}

# per model: Metallic, Roughness (the bronze bell shines a little; the rest is wood, thatch, leaves, paint)
TRIPO_SURFACE = {"SM_Bell": (0.6, 0.45)}

# per model: Saturation, Brightness, Tint - the Tripo bakes are bright and saturated; graded to sit in the scene's light
TRIPO_KUBO = (0.62, 0.8, (1.0, 0.95, 0.88))
TRIPO_GRADE = {
    "SM_BahayKubo_A": TRIPO_KUBO, "SM_BahayKubo_B": TRIPO_KUBO, "SM_BahayKubo_C": TRIPO_KUBO, "SM_BahayKubo_D": TRIPO_KUBO,
    "SM_BellFrame": (0.5, 0.74, (0.95, 0.9, 0.86)),
    "SM_Drum": (0.55, 0.78, (0.97, 0.92, 0.88)),
    "SM_Bell": (0.85, 0.95, (1.0, 1.0, 1.0)),
    "SM_Bangka": (0.8, 0.9, (1.0, 1.0, 1.0)),
    "SM_CoconutPalm_A": (0.8, 0.86, (1.0, 1.0, 0.95)), "SM_CoconutPalm_B": (0.8, 0.86, (1.0, 1.0, 0.95)),
    "SM_BananaPlant": (0.8, 0.86, (1.0, 1.0, 0.95)),
}

# per model: WindAmp (cm the crown sways), Flutter (cm the leaf tips flutter)
TRIPO_WIND = {"SM_CoconutPalm_A": (22.0, 7.0), "SM_CoconutPalm_B": (22.0, 7.0), "SM_BananaPlant": (7.0, 6.0)}


def tripo_mi_params(mi, name):
    """Sets a Tripo model's material instance: its surface, its grade and its wind."""
    metal, rough = TRIPO_SURFACE.get(name, (0.0, 0.8))
    mel.set_material_instance_scalar_parameter_value(mi, "Metallic", metal)
    mel.set_material_instance_scalar_parameter_value(mi, "Roughness", rough)
    sat, bright, tint = TRIPO_GRADE.get(name, (1.0, 1.0, (1.0, 1.0, 1.0)))
    mel.set_material_instance_scalar_parameter_value(mi, "Saturation", sat)
    mel.set_material_instance_scalar_parameter_value(mi, "Brightness", bright)
    mel.set_material_instance_vector_parameter_value(mi, "Tint", unreal.LinearColor(tint[0], tint[1], tint[2], 1.0))
    amp, flutter = TRIPO_WIND.get(name, (0.0, 0.0))
    mel.set_material_instance_scalar_parameter_value(mi, "WindAmp", amp)
    mel.set_material_instance_scalar_parameter_value(mi, "Flutter", flutter)
    mel.update_material_instance(mi)


def tripo_look():
    """Remakes M_Tripo / M_TripoFoliage and re-points the imported models' instances at them with their grade and
    wind, without importing the FBX files again."""
    parent = make_tripo_material()
    parent_fade = make_tripo_material("M_TripoFoliage", fade=True)
    for name in sorted(set(TRIPO.values())):
        mi = unreal.load_asset(MODELS_DIR + "/MI_" + name[3:])
        if not mi:
            log("tripolook: no MI for " + name)
            continue
        mi.set_editor_property("parent", parent_fade if name in TRIPO_FADE else parent)
        tripo_mi_params(mi, name)
        eal.save_loaded_asset(mi)
        log("tripolook: " + name)


def import_tripo():
    eal.make_directory(MODELS_DIR)
    parent = make_tripo_material()
    parent_fade = make_tripo_material("M_TripoFoliage", fade=True)
    for f in sorted(os.listdir(TRIPO_DIR)):
        if not f.endswith(".fbx"):
            continue
        key = f[len("tripo_convert_"):][:8]
        name = TRIPO.get(key)
        if not name:
            log("tripo: unknown file " + f)
            continue
        short = name[3:]
        # a clean slate: the last import's mesh, material instance, texture and the importer's material
        for old in ("SM_", "MI_", "T_", "M_"):
            if eal.does_asset_exist(MODELS_DIR + "/" + old + short):
                eal.delete_asset(MODELS_DIR + "/" + old + short)
        opts = unreal.FbxImportUI()
        opts.set_editor_property("import_mesh", True)
        opts.set_editor_property("import_as_skeletal", False)
        opts.set_editor_property("import_materials", True)
        opts.set_editor_property("import_textures", True)
        opts.set_editor_property("import_animations", False)
        smd = opts.get_editor_property("static_mesh_import_data")
        smd.set_editor_property("combine_meshes", True)
        smd.set_editor_property("auto_generate_collision", False)
        t = unreal.AssetImportTask()
        t.set_editor_property("filename", os.path.join(TRIPO_DIR, f))
        t.set_editor_property("destination_path", MODELS_DIR)
        t.set_editor_property("destination_name", name)
        t.set_editor_property("automated", True)
        t.set_editor_property("replace_existing", True)
        t.set_editor_property("save", True)
        t.set_editor_property("options", opts)
        tools.import_asset_tasks([t])
        mesh = unreal.load_asset(MODELS_DIR + "/" + name)
        if not mesh:
            log("tripo: FAILED " + f)
            continue
        # the texture takes the model's name (the FBX calls it tripo_image_<id>); the importer's material goes, an
        # instance of M_Tripo with that texture takes its place
        tex_path = MODELS_DIR + "/T_" + short
        for path in eal.list_assets(MODELS_DIR, recursive=False):
            base = path.split("/")[-1].split(".")[0]
            if base.startswith("tripo_image_" + key):
                eal.rename_asset(path, tex_path)
        mi_name = "MI_" + short
        mi = tools.create_asset(mi_name, MODELS_DIR, unreal.MaterialInstanceConstant,
                                unreal.MaterialInstanceConstantFactoryNew())
        mi.set_editor_property("parent", parent_fade if name in TRIPO_FADE else parent)
        mel.set_material_instance_texture_parameter_value(mi, "BaseColor", unreal.load_asset(tex_path))
        tripo_mi_params(mi, name)
        eal.save_loaded_asset(mi)
        mesh.set_material(0, mi)
        eal.save_loaded_asset(mesh)
        for path in eal.list_assets(MODELS_DIR, recursive=False):
            base = path.split("/")[-1].split(".")[0]
            if base.startswith("tripo_mat_") or base == "M_" + short:
                eal.delete_asset(path)
        box = mesh.get_bounding_box()
        lo, hi = box.min, box.max
        msg = "imported %s <- %s: bounds x %.1f..%.1f y %.1f..%.1f z %.1f..%.1f cm, %d tris" % (
            name, key, lo.x, hi.x, lo.y, hi.y, lo.z, hi.z, mesh.get_num_triangles(0))
        if name.startswith("SM_BahayKubo"):
            try:
                msg += "; " + ladder_foot(mesh_points(mesh))
            except Exception as e:   # noqa: BLE001 - the measurement is a log line, not the import
                msg += "; ladder foot not measured: %s" % e
        log(msg)
    eal.save_directory(MODELS_DIR)


# The Bakunawa (docs/superpowers/specs/2026-12-16-bakunawa-model-design.md): the Tripo serpent re-rigged by
# Tools/serpent_rig.py (one mesh, 46 bones: root, spine_00..39, head, jaw, tongue_0..2), posed by the game itself
SERPENT_DIR = ROOT + "/Serpent"
# Tripo 6b7d3af7: Smart Mesh (quads) + Smart UV + 4K texture + PBR, rigged by Tools/serpent_rig.py
SERPENT_SRC = os.path.join(TRIPO_DIR, "bakunawa_6b7d3af7")
SERPENT_FBM = os.path.join(SERPENT_SRC, "tripo_convert_5dc26907-3e66-41ac-b0e5-d13b52dd9d4c.fbm")
SERPENT_TEX = {
    "basecolor": "tripo_rgb_32b2d4f4-5d4d-432c-924e-5cdc0da5afcb.jpg",
    "normal": "tripo_normal_78d006bb-c540-4a09-8300-ddff8c851402.jpg",
    "roughness": "sea_serpent_3d_model_roughness.jpg",
}

SERPENT_GLOW_CODE = r"""
// the eyes glow (vertex colour R = 1 on them, Tools/serpent_rig.py); the scales catch the eclipse light on their rims
return Eye * EyeColor * EyeGlow + Fres * RimColor * RimStrength;
"""


def serpent_texture(kind, name, srgb, normal=False):
    """One of Tripo's 4K bakes as a 2K texture (plenty for a body seen from the shore; the web build is the budget)."""
    t = unreal.AssetImportTask()
    t.set_editor_property("filename", os.path.join(SERPENT_FBM, SERPENT_TEX[kind]))
    t.set_editor_property("destination_path", SERPENT_DIR)
    t.set_editor_property("destination_name", name)
    t.set_editor_property("automated", True)
    t.set_editor_property("replace_existing", True)
    t.set_editor_property("save", False)
    tools.import_asset_tasks([t])
    tex = unreal.load_asset(SERPENT_DIR + "/" + name)
    if not tex:
        raise RuntimeError("serpent: texture import failed: " + kind)
    tex.set_editor_property("srgb", srgb)
    if normal:
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        tex.set_editor_property("flip_green_channel", True)   # Tripo bakes glTF (OpenGL, +Y) normals; UE reads -Y
    elif not srgb:
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    tex.set_editor_property("max_texture_size", 2048)
    eal.save_loaded_asset(tex)
    return tex


def make_serpent_material(base, nrm, rough):
    """M_Serpent: Tripo's colour (graded like M_Tripo), its normal map (the scale relief) and roughness map (the wet
    sheen), the eye glow and a rim; skeletal, two-sided (Tripo meshes are thin shells)."""
    m = new_material("M_Serpent")
    m.set_editor_property("used_with_skeletal_mesh", True)
    m.set_editor_property("two_sided", True)
    col = node(m, unreal.MaterialExpressionTextureSampleParameter2D, -900, 0, parameter_name="BaseColor", texture=base)
    grade = custom(m, -500, 100, TRIPO_GRADE_CODE, ["C", "Tint", "Saturation", "Brightness"], desc="SerpentGrade")
    link(col, "RGB", grade, "C")
    link(vparam(m, "Tint", (1, 1, 1, 1), y=250), "", grade, "Tint")
    link(sparam(m, "Saturation", 1.0, y=300), "", grade, "Saturation")
    link(sparam(m, "Brightness", 1.0, y=350), "", grade, "Brightness")
    to_prop(grade, "", MP.MP_BASE_COLOR)
    n = node(m, unreal.MaterialExpressionTextureSampleParameter2D, -900, 450, parameter_name="Normal", texture=nrm,
             sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    to_prop(n, "RGB", MP.MP_NORMAL)
    r = node(m, unreal.MaterialExpressionTextureSampleParameter2D, -900, 750, parameter_name="Roughness", texture=rough,
             sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    rmul = node(m, unreal.MaterialExpressionMultiply, -500, 750)
    link(r, "R", rmul, "A")
    link(sparam(m, "RoughnessScale", 1.0, x=-700, y=850), "", rmul, "B")
    to_prop(rmul, "", MP.MP_ROUGHNESS)
    to_prop(sparam(m, "Specular", 0.5, y=950), "", MP.MP_SPECULAR)
    glow = custom(m, -300, 1150, SERPENT_GLOW_CODE, ["Eye", "EyeColor", "EyeGlow", "Fres", "RimColor", "RimStrength"],
                  desc="SerpentGlow")
    link(node(m, unreal.MaterialExpressionVertexColor, -650, 1100), "R", glow, "Eye")
    link(vparam(m, "EyeColor", (1.0, 0.62, 0.15, 1), x=-650, y=1200), "", glow, "EyeColor")
    link(sparam(m, "EyeGlow", 12.0, x=-650, y=1300), "", glow, "EyeGlow")
    link(node(m, unreal.MaterialExpressionFresnel, -650, 1380, exponent=4.0), "", glow, "Fres")
    link(vparam(m, "RimColor", (0.55, 0.6, 0.75, 1), x=-650, y=1460), "", glow, "RimColor")
    link(sparam(m, "RimStrength", 0.25, x=-650, y=1540), "", glow, "RimStrength")
    to_prop(glow, "", MP.MP_EMISSIVE_COLOR)
    finish(m)
    return m


def import_serpent():
    eal.make_directory(SERPENT_DIR)
    for old in ("SKM_Bakunawa", "SKM_Bakunawa_Skeleton", "SKM_Bakunawa_PhysicsAsset", "MI_Bakunawa",
                "T_Bakunawa_BaseColor", "T_Bakunawa_Normal", "T_Bakunawa_Roughness"):
        if eal.does_asset_exist(SERPENT_DIR + "/" + old):
            eal.delete_asset(SERPENT_DIR + "/" + old)
    base = serpent_texture("basecolor", "T_Bakunawa_BaseColor", True)
    nrm = serpent_texture("normal", "T_Bakunawa_Normal", False, normal=True)
    rough = serpent_texture("roughness", "T_Bakunawa_Roughness", False)
    parent = make_serpent_material(base, nrm, rough)

    opts = unreal.FbxImportUI()
    opts.set_editor_property("import_mesh", True)
    opts.set_editor_property("import_as_skeletal", True)
    opts.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    opts.set_editor_property("import_materials", False)
    opts.set_editor_property("import_textures", False)
    opts.set_editor_property("import_animations", False)
    opts.set_editor_property("create_physics_asset", False)
    skd = opts.get_editor_property("skeletal_mesh_import_data")
    skd.set_editor_property("vertex_color_import_option", unreal.VertexColorImportOption.REPLACE)
    skd.set_editor_property("import_morph_targets", False)
    t = unreal.AssetImportTask()
    t.set_editor_property("filename", os.path.join(SERPENT_SRC, "SKM_Bakunawa.fbx"))
    t.set_editor_property("destination_path", SERPENT_DIR)
    t.set_editor_property("destination_name", "SKM_Bakunawa")
    t.set_editor_property("automated", True)
    t.set_editor_property("replace_existing", True)
    t.set_editor_property("save", True)
    t.set_editor_property("options", opts)
    tools.import_asset_tasks([t])
    mesh = unreal.load_asset(SERPENT_DIR + "/SKM_Bakunawa")
    if not mesh:
        raise RuntimeError("serpent: FBX import failed")

    mi = tools.create_asset("MI_Bakunawa", SERPENT_DIR, unreal.MaterialInstanceConstant,
                            unreal.MaterialInstanceConstantFactoryNew())
    mi.set_editor_property("parent", parent)
    mel.set_material_instance_texture_parameter_value(mi, "BaseColor", base)
    mel.set_material_instance_texture_parameter_value(mi, "Normal", nrm)
    mel.set_material_instance_texture_parameter_value(mi, "Roughness", rough)
    mel.update_material_instance(mi)
    eal.save_loaded_asset(mi)
    serpent_slot()
    # anything else the importer made (a material from the FBX, a physics asset)
    for path in eal.list_assets(SERPENT_DIR, recursive=False):
        base_name = path.split("/")[-1].split(".")[0]
        if base_name not in ("SKM_Bakunawa", "SKM_Bakunawa_Skeleton", "MI_Bakunawa", "T_Bakunawa_BaseColor",
                             "T_Bakunawa_Normal", "T_Bakunawa_Roughness"):
            log("serpent: removing importer extra " + base_name)
            eal.delete_asset(path)
    skel = mesh.get_editor_property("skeleton")
    log("imported SKM_Bakunawa: skeleton %s" % (skel.get_name() if skel else "none"))
    eal.save_directory(SERPENT_DIR)


def serpent_slot():
    """Points SKM_Bakunawa's material slot at MI_Bakunawa. Its own step too ("serpentslot"): the FBX import can
    finish after the "serpent" step sets it, leaving the engine's grid material (the game sets the material itself
    either way, Serpent.cpp)."""
    mesh = unreal.load_asset(SERPENT_DIR + "/SKM_Bakunawa")
    mi = unreal.load_asset(SERPENT_DIR + "/MI_Bakunawa")
    # new entries: editing the copies get_editor_property returns doesn't stick
    new = []
    for sm in mesh.get_editor_property("materials"):
        n = unreal.SkeletalMaterial()
        n.set_editor_property("material_interface", mi)
        n.set_editor_property("material_slot_name", sm.get_editor_property("material_slot_name"))
        new.append(n)
    mesh.modify()
    mesh.set_editor_property("materials", new)
    eal.save_loaded_asset(mesh, False)
    log("serpentslot: %s" % [sm.get_editor_property("material_interface").get_name() for sm in mesh.get_editor_property("materials")])


STEPS = [("lit", lambda: make_lit()), ("translucent", lambda: make_translucent()), ("unlit", lambda: make_unlit()),
         ("groundring", lambda: make_ground_ring()),
         ("soundring", lambda: make_sound_ring()),
         ("soundfx", lambda: make_sound_fx()),
         ("moon", lambda: make_moon()), ("sea", lambda: make_sea()), ("sky", lambda: make_sky()),
         ("painterly", lambda: make_painterly()), ("ground", lambda: make_ground()), ("planks", lambda: make_planks()),
         ("foliage", lambda: make_foliage()), ("sounds", lambda: import_sounds()), ("logo", lambda: import_logo()), ("fonts", lambda: import_fonts()), ("ui", lambda: import_ui()),
         ("storyart", lambda: import_storyart()),
         ("tripo", lambda: import_tripo()), ("tripolook", lambda: tripo_look()), ("serpent", lambda: import_serpent()),
         ("serpentslot", lambda: serpent_slot()),
         ("map", lambda: make_map())]


def main():
    # BAKUNAWA_MAKE_ONLY=ground,foliage remakes just those steps (Tools/run.ps1 -MakeAssets -Only ground,foliage)
    only = [s for s in os.environ.get("BAKUNAWA_MAKE_ONLY", "").split(",") if s]
    for d in (MAT_DIR, ROOT + "/Maps", AUDIO_DIR):
        eal.make_directory(d)
    for name, step in STEPS:
        if not only or name in only:
            step()
    log("ALL DONE")


main()
