# Runs when the project opens in the editor. Creates the game's materials the first time.
import unreal

FOLDER = "/Game/QML"
LIB = unreal.MaterialEditingLibrary
PROP = unreal.MaterialProperty


def prop(name):
    """A material input by name, however this Unreal version spells it."""
    plain = name.replace("_", "").lower()
    for known in dir(PROP):
        if known.replace("_", "").lower() == plain:
            return getattr(PROP, known)
    return None


def node(mat, kind, **props):
    n = LIB.create_material_expression(mat, getattr(unreal, "MaterialExpression" + kind), -400, 0)
    for key, value in props.items():
        n.set_editor_property(key, value)
    return n


def link(a, out, b, into):
    if not LIB.connect_material_expressions(a, out, b, into):
        unreal.log_warning("Quarter Mile Ladder: could not connect " + a.get_name() + " to " + b.get_name())


def number(mat, into, value):
    if into is not None:
        LIB.connect_material_property(node(mat, "Constant", r=value), "", into)


def colour(mat):
    """The vertex colour, turned from screen colour into light."""
    vertex = node(mat, "VertexColor")
    power = node(mat, "Power", const_exponent=2.2)
    link(vertex, "", power, "Base")
    return vertex, power


def solid(mat, rough, metal):
    LIB.connect_material_property(colour(mat)[1], "", PROP.MP_BASE_COLOR)
    number(mat, PROP.MP_ROUGHNESS, rough)
    number(mat, PROP.MP_METALLIC, metal)


def coated(mat, rough, metal):
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_CLEAR_COAT)
    solid(mat, rough, metal)
    number(mat, prop("MP_CUSTOM_DATA0"), 1.0)
    number(mat, prop("MP_CUSTOM_DATA1"), 0.03)


def glow(mat):
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    vertex, power = colour(mat)
    strength = node(mat, "Multiply", const_b=10.0)
    link(vertex, "A", strength, "A")
    out = node(mat, "Multiply")
    link(power, "", out, "A")
    link(strength, "", out, "B")
    LIB.connect_material_property(out, "", PROP.MP_EMISSIVE_COLOR)


def road(mat):
    """Dry asphalt: rough all over, speckled with stone, hardly any shine."""
    speck = node(mat, "Noise", scale=0.12, levels=2, output_min=0.82, output_max=1.16)
    out = node(mat, "Multiply")
    link(colour(mat)[1], "", out, "A")
    link(speck, "", out, "B")
    LIB.connect_material_property(out, "", PROP.MP_BASE_COLOR)
    number(mat, PROP.MP_ROUGHNESS, 0.93)
    number(mat, PROP.MP_SPECULAR, 0.15)


def smoke(mat):
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    LIB.connect_material_property(colour(mat)[1], "", PROP.MP_BASE_COLOR)
    edge = node(mat, "Fresnel", exponent=1.2, base_reflect_fraction=0.0)
    inside = node(mat, "OneMinus")
    soft = node(mat, "Power", const_exponent=2.0)
    thin = node(mat, "Multiply", const_b=0.3)
    link(edge, "", inside, "")
    link(inside, "", soft, "Base")
    link(soft, "", thin, "A")
    LIB.connect_material_property(thin, "", PROP.MP_OPACITY)


def car_paint(mat):
    """Metallic paint under a clear lacquer: deeper colour face on, brighter towards the edges."""
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_CLEAR_COAT)
    _, power = colour(mat)
    edge = node(mat, "Fresnel", exponent=2.5, base_reflect_fraction=0.0)
    shade = node(mat, "LinearInterpolate", const_a=0.8, const_b=1.25)
    link(edge, "", shade, "Alpha")
    out = node(mat, "Multiply")
    link(power, "", out, "A")
    link(shade, "", out, "B")
    LIB.connect_material_property(out, "", PROP.MP_BASE_COLOR)
    number(mat, PROP.MP_ROUGHNESS, 0.36)
    number(mat, PROP.MP_METALLIC, 0.4)
    number(mat, prop("MP_CUSTOM_DATA0"), 1.0)
    number(mat, prop("MP_CUSTOM_DATA1"), 0.02)


def edge_paint(mat, face, edge, rough, metal, shift=0.0):
    """Lacquered paint whose colour changes towards the edges: darker, paler, or another colour altogether."""
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_CLEAR_COAT)
    vertex, power = colour(mat)
    view = node(mat, "Fresnel", exponent=1.4 if shift else 2.5, base_reflect_fraction=0.0)
    front = node(mat, "Multiply", const_b=face)
    link(power, "", front, "A")
    side = front
    if shift:
        # the same colour with its channels moved round, so red turns blue and blue turns green
        pair = node(mat, "AppendVector")
        link(vertex, "G", pair, "A")
        link(vertex, "B", pair, "B")
        turned = node(mat, "AppendVector")
        link(pair, "", turned, "A")
        link(vertex, "R", turned, "B")
        side = node(mat, "Power", const_exponent=1.6)
        link(turned, "", side, "Base")
    else:
        pale = node(mat, "Constant", r=max(0.0, edge))
        side = node(mat, "Add")
        dim = node(mat, "Multiply", const_b=1.0 if edge > 0 else 0.35)
        link(power, "", dim, "A")
        link(dim, "", side, "A")
        link(pale, "", side, "B")
    mix = node(mat, "LinearInterpolate")
    link(front, "", mix, "A")
    link(side, "", mix, "B")
    link(view, "", mix, "Alpha")
    LIB.connect_material_property(mix, "", PROP.MP_BASE_COLOR)
    number(mat, PROP.MP_ROUGHNESS, rough)
    number(mat, PROP.MP_METALLIC, metal)
    number(mat, prop("MP_CUSTOM_DATA0"), 1.0)
    number(mat, prop("MP_CUSTOM_DATA1"), 0.02)


def clear_glass(mat):
    """Tinted windows: see-through face on, reflective at an angle."""
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("two_sided", True)
    try:
        mat.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    except Exception:
        pass
    number(mat, PROP.MP_ROUGHNESS, 0.05)
    number(mat, PROP.MP_SPECULAR, 1.0)
    edge = node(mat, "Fresnel", exponent=3.0, base_reflect_fraction=0.0)
    # how dark the film is comes with the glass, in the vertex alpha
    film, light = colour(mat)
    LIB.connect_material_property(light, "", PROP.MP_BASE_COLOR)
    most = node(mat, "Max", const_b=0.85)
    link(film, "A", most, "A")
    tint = node(mat, "LinearInterpolate")
    link(film, "A", tint, "A")
    link(most, "", tint, "B")
    link(edge, "", tint, "Alpha")
    LIB.connect_material_property(tint, "", PROP.MP_OPACITY)



TOOLS = """
struct Tools
{
    float Roll(float2 c, float wrap) { c = c - wrap * floor(c / wrap); return frac(sin(dot(c, float2(12.9898, 78.233))) * 43758.5453); }
    float Soft(float2 p, float wrap) { float2 c = floor(p); float2 t = p - c; t = t * t * (3.0 - 2.0 * t); return lerp(lerp(Roll(c, wrap), Roll(c + float2(1.0, 0.0), wrap), t.x), lerp(Roll(c + float2(0.0, 1.0), wrap), Roll(c + float2(1.0, 1.0), wrap), t.x), t.y); }
};
Tools f;
"""


def code(mat, body, output, **inputs):
    """A node that runs the given shader code. Each input is (node, output name)."""
    made = node(mat, "Custom", code=TOOLS + body, output_type=output)
    pins = []
    for name in inputs:
        one = unreal.CustomInput()
        one.set_editor_property("input_name", name)
        pins.append(one)
    made.set_editor_property("inputs", pins)
    for name, (source, out) in inputs.items():
        link(source, out, made, name)
    return made


ONE = unreal.CustomMaterialOutputType.CMOT_FLOAT1
FOUR = unreal.CustomMaterialOutputType.CMOT_FLOAT4


def moving(mat):
    """Tells the upscaler that this surface bends, so it doesn't smear it over the last few frames."""
    for name in ("has_pixel_animation", "b_has_pixel_animation"):
        try:
            mat.set_editor_property(name, True)
            return
        except Exception:
            pass


def grain(mat, scale, low, high):
    """Fine noise fixed to the figure, so it doesn't swim when they move. It fades out with distance."""
    body = "float2 q = Spot * %f; float v = f.Soft(q, 4096.0) * 0.65 + f.Soft(q * 2.1 + 7.3, 4096.0) * 0.35; return lerp(%f, lerp(%f, %f, v), 1.0 / (1.0 + Depth * 0.004));" % (scale, (low + high) * 0.5, low, high)
    return code(mat, body, ONE, Spot=(node(mat, "TextureCoordinate"), ""), Depth=(node(mat, "PixelDepth"), ""))


def tinted(mat, shade):
    _, power = colour(mat)
    out = node(mat, "Multiply")
    link(power, "", out, "A")
    link(shade, "", out, "B")
    LIB.connect_material_property(out, "", PROP.MP_BASE_COLOR)
    return out


def skin(mat):
    """Light sinks in a little and comes back red, and the shine is uneven."""
    moving(mat)
    out = tinted(mat, grain(mat, 160.0, 0.93, 1.05))
    LIB.connect_material_property(grain(mat, 420.0, 0.4, 0.62), "", PROP.MP_ROUGHNESS)
    number(mat, PROP.MP_SPECULAR, 0.42)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_PREINTEGRATED_SKIN)
    red = node(mat, "Constant3Vector", constant=unreal.LinearColor(0.75, 0.24, 0.13, 1.0))
    under = node(mat, "Multiply")
    link(out, "", under, "A")
    link(red, "", under, "B")
    LIB.connect_material_property(under, "", PROP.MP_SUBSURFACE_COLOR)
    number(mat, PROP.MP_OPACITY, 0.75)


def fabric(mat):
    moving(mat)
    mat.set_editor_property("two_sided", True)
    tinted(mat, grain(mat, 520.0, 0.8, 1.12))
    number(mat, PROP.MP_ROUGHNESS, 0.88)
    number(mat, PROP.MP_SPECULAR, 0.25)


def leather(mat):
    moving(mat)
    mat.set_editor_property("two_sided", True)
    tinted(mat, grain(mat, 240.0, 0.82, 1.1))
    LIB.connect_material_property(grain(mat, 300.0, 0.34, 0.55), "", PROP.MP_ROUGHNESS)


def hair(mat):
    moving(mat)
    mat.set_editor_property("two_sided", True)
    solid(mat, 0.42, 0.0)
    number(mat, PROP.MP_SPECULAR, 0.6)


WAVES = """
float2 slope = 0;
float far_away = 1.0 / (1.0 + Depth * 0.00006);
const float4 wave[7] = { float4(0.8, 0.6, 9.0, 0.030), float4(-0.5, 0.86, 6.1, 0.034), float4(0.95, -0.3, 3.7, 0.040), float4(0.2, 0.98, 2.3, 0.045), float4(-0.9, -0.42, 1.4, 0.05), float4(0.6, -0.8, 0.83, 0.05), float4(-0.1, -0.99, 0.55, 0.045) };
for (int i = 0; i < 7; i++)
{
    float k = 6.2831853 / wave[i].z;
    float bend = 0.6 * sin(dot(Spot, wave[i].yx) * k * 0.23 + Clock * 0.4);
    float at = dot(Spot, wave[i].xy) * k + bend + Clock * sqrt(9.8 * k) * 0.7;
    slope += wave[i].xy * cos(at) * wave[i].w * 1.6 * lerp(far_away, 1.0, wave[i].z / 18.0);
}
return normalize(float3(-slope.x, -slope.y, 1.0));
"""


def water(mat):
    """The sea: small waves that keep moving, shiny but not a mirror."""
    solid(mat, 0.16, 0.0)
    number(mat, PROP.MP_SPECULAR, 0.4)
    mat.set_editor_property("tangent_space_normal", False)
    waves = node(mat, "Custom", code=WAVES, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    inputs = []
    for name in ("Spot", "Clock", "Depth"):
        one = unreal.CustomInput()
        one.set_editor_property("input_name", name)
        inputs.append(one)
    waves.set_editor_property("inputs", inputs)
    link(node(mat, "TextureCoordinate"), "", waves, "Spot")
    link(node(mat, "Time"), "", waves, "Clock")
    link(node(mat, "PixelDepth"), "", waves, "Depth")
    LIB.connect_material_property(waves, "", PROP.MP_NORMAL)


def eye(mat):
    moving(mat)
    solid(mat, 0.06, 0.0)


STREET = """
float2 p = Near.xy;
float fade = 1.0 / (1.0 + Depth * 0.0005);
float big = f.Soft(Spot * 0.07, 1024.0) * 0.6 + f.Soft(Spot * 0.23, 1024.0) * 0.4;
float stone = f.Soft(p * 32.0, 512.0);
float grit = f.Soft(p * 96.0, 1536.0);
float line_ = abs(f.Soft(p * 0.5, 8.0) * 0.65 + f.Soft(p * 2.0, 32.0) * 0.25 + f.Soft(p * 8.0, 128.0) * 0.1 - 0.5);
float crack = (1.0 - smoothstep(0.0, 0.007, line_)) * smoothstep(0.5, 0.62, f.Soft(Spot * 0.11 + 31.0, 1024.0));
float stain = smoothstep(0.66, 0.86, f.Soft(Spot * 0.45 + 9.0, 1024.0));
float3 c = Tint * (0.74 + 0.5 * big) * (1.0 + fade * ((stone - 0.5) * 0.35 + (grit - 0.5) * 0.5)) * (1.0 - 0.6 * crack) * (1.0 - 0.3 * stain);
return float4(c, 0.94 - 0.12 * stain);
"""

SLABS = """
float2 p = Near.xy;
float fade = 1.0 / (1.0 + Depth * 0.0004);
float2 q = p / 1.6;
float2 cell = floor(q);
float2 e = abs(q - cell - 0.5);
float gap = smoothstep(0.484, 0.496, max(e.x, e.y));
float tone = 0.88 + 0.22 * f.Roll(cell + 3.0, 10.0);
float big = f.Soft(Spot * 0.18, 1024.0) * 0.6 + f.Soft(Spot * 0.7, 1024.0) * 0.4;
float grit = f.Soft(p * 64.0, 1024.0);
float spots = smoothstep(0.8, 0.84, f.Soft(p * 5.0, 80.0));
float3 c = Tint * tone * (0.78 + 0.4 * big) * (1.0 + fade * (grit - 0.5) * 0.4) * (1.0 - 0.55 * gap) * (1.0 - 0.2 * spots * fade);
return float4(c, 0.88);
"""

LAWN = """
float2 p = Near.xy;
float fade = 1.0 / (1.0 + Depth * 0.0006);
float big = f.Soft(Spot * 0.05, 1024.0) * 0.5 + f.Soft(Spot * 0.21, 1024.0) * 0.3 + f.Soft(Spot * 0.9, 1024.0) * 0.2;
float tuft = f.Soft(p * 10.0, 160.0);
float blade = f.Soft(p * float2(70.0, 44.0), 1120.0) * 0.5 + f.Soft(p.yx * float2(66.0, 42.0), 1056.0) * 0.5;
float dry = smoothstep(0.56, 0.8, f.Soft(Spot * 0.13 + 50.0, 1024.0));
float3 c = lerp(Tint * (0.62 + 0.75 * big), float3(0.22, 0.19, 0.075), dry * 0.45);
c = c * (1.0 + fade * ((tuft - 0.5) * 0.5 + (blade - 0.5) * 1.1));
return float4(c, 0.96);
"""

SAND = """
float2 p = Near.xy;
float fade = 1.0 / (1.0 + Depth * 0.0006);
float big = f.Soft(Spot * 0.06, 1024.0) * 0.6 + f.Soft(Spot * 0.3, 1024.0) * 0.4;
float wind = sin((p.x + p.y * 0.5) * 6.2831853 * 2.0 + 5.0 * f.Soft(p * 0.75, 12.0));
float grit = f.Soft(p * 80.0, 1280.0);
float3 c = Tint * (0.82 + 0.32 * big) * (1.0 + fade * (0.05 * wind + (grit - 0.5) * 0.35));
return float4(c, 0.95);
"""

WALL = """
float fade = 1.0 / (1.0 + Depth * 0.0005);
float2 p = abs(Face.x) > 0.5 ? Near.yz : Near.xz;
float3 c = Tint;
float rough = 0.85;
if (abs(Face.z) > 0.5)
{
    float grit = f.Soft(Near.xy * 40.0, 640.0);
    c = Tint * 0.7 * (0.8 + 0.4 * f.Soft(Near.xy * 1.0, 16.0)) * (1.0 + fade * (grit - 0.5) * 0.5);
    rough = 0.95;
}
else if (Kind < 0.2)
{
    float row = floor(p.y * 12.5);
    float2 q = float2(p.x * 4.0 + 0.5 * (row - 2.0 * floor(row * 0.5)), p.y * 12.5);
    float2 cell = floor(q);
    float2 e = abs(q - cell - 0.5);
    float joint = max(smoothstep(0.455, 0.485, e.x), smoothstep(0.37, 0.45, e.y));
    float tone = 0.72 + 0.56 * f.Roll(cell, 1600.0);
    float3 brick = Tint * tone * (0.9 + 0.2 * f.Soft(p * 50.0, 800.0));
    float3 mortar = lerp(Tint, float3(0.36, 0.34, 0.31), 0.6);
    c = lerp(Tint * 1.02, lerp(brick, mortar, joint), 0.25 + 0.75 * fade);
    c = c * (0.86 + 0.28 * f.Soft(p * float2(1.0, 0.5), 16.0));
}
else if (Kind < 0.55)
{
    float streak = f.Soft(float2(p.x * 5.0, p.y * 0.25), 80.0);
    float blot = f.Soft(p * 0.5, 8.0) * 0.6 + f.Soft(p * 2.0, 32.0) * 0.4;
    c = Tint * (0.82 + 0.26 * blot + 0.07 * streak) * (1.0 + fade * (f.Soft(p * 60.0, 960.0) - 0.5) * 0.25);
}
else
{
    float2 q = p / 3.2;
    float2 cell = floor(q);
    float2 e = abs(q - cell - 0.5);
    float gap = smoothstep(0.488, 0.496, max(e.x, e.y));
    float streak = f.Soft(float2(p.x * 3.0, p.y * 0.25), 48.0);
    c = Tint * (0.92 + 0.14 * f.Roll(cell, 5.0)) * (0.86 + 0.24 * streak) * (1.0 - 0.45 * gap) * (1.0 + fade * (f.Soft(p * 30.0, 480.0) - 0.5) * 0.2);
    rough = 0.7;
}
return float4(c, rough);
"""

SKY = """
float phase = floor((Kind * 255.0 - 24.0) / 5.0 + 0.01);
float3 way = float3(cos(Spot.y) * cos(Spot.x), cos(Spot.y) * sin(Spot.x), sin(Spot.y));
float3 sunAt = phase < 0.5 ? float3(0.262, 0.720, 0.643) : phase < 1.5 ? float3(0.737, 0.643, 0.208) : float3(-0.544, -0.289, 0.788);
float3 glow = phase < 0.5 ? float3(1.0, 0.93, 0.78) : phase < 1.5 ? float3(1.0, 0.5, 0.2) : float3(0.62, 0.7, 1.0);
float3 bright = phase < 0.5 ? float3(1.0, 1.0, 1.0) : phase < 1.5 ? float3(1.0, 0.52, 0.36) : float3(0.055, 0.06, 0.13);
float3 shade = phase < 0.5 ? float3(0.55, 0.64, 0.76) : phase < 1.5 ? float3(0.26, 0.12, 0.22) : float3(0.012, 0.014, 0.04);
float toSun = saturate(dot(way, sunAt));
float3 c = Tint + glow * (0.28 * pow(toSun, 24.0) + 0.1 * pow(toSun, 5.0)) * (phase < 1.5 ? 1.0 : 0.15);
float up = max(way.z, 0.0);
float2 p = way.xy / (up + 0.16) * 1.15 + float2(Clock * 0.0032, Clock * 0.0014);
float2 bend = float2(f.Soft(p * 1.3 + 4.0, 4096.0), f.Soft(p * 1.3 + 19.0, 4096.0)) - 0.5;
float n = 0.0;
float thick = 0.0;
float a = 0.5;
float2 q = p * 1.4 + bend * 0.9;
float2 lit = q + sunAt.xy * 0.16;
for (int i = 0; i < 6; i++)
{
    n += a * f.Soft(q, 4096.0);
    thick += a * f.Soft(lit, 4096.0);
    q = q * 2.03 + 11.7;
    lit = lit * 2.03 + 11.7;
    a *= 0.5;
}
float cover = smoothstep(0.5, 0.68, n) * smoothstep(0.015, 0.16, up);
float light = saturate(0.62 + (n - thick) * 3.2 - 0.5 * smoothstep(0.62, 0.86, n));
float3 cloud = lerp(shade, bright, light) + glow * 0.35 * pow(toSun, 10.0) * (phase < 1.5 ? 1.0 : 0.1);
c = lerp(c, cloud, cover * 0.93);
if (phase > 1.5)
{
    float2 s = float2(Spot.x * 60.0, Spot.y * 60.0);
    float star = f.Roll(floor(s), 4096.0);
    float2 e = s - floor(s) - 0.5;
    c += (1.0 - cover) * step(0.985, star) * smoothstep(0.012, 0.0, dot(e, e)) * smoothstep(0.05, 0.3, up) * 0.9;
}
c += glow * smoothstep(phase < 1.5 ? 0.9993 : 0.9996, phase < 1.5 ? 0.9996 : 0.9998, toSun) * (1.0 - cover * 0.85) * (phase < 1.5 ? 9.0 : 1.6);
return float4(c, 1.0);
"""


def near(mat):
    """Where a point is in the world, in metres, starting again every 16 so the numbers stay small and exact."""
    shrink = node(mat, "Divide", const_b=1600.0)
    link(node(mat, "WorldPosition"), "", shrink, "A")
    part = node(mat, "Frac")
    link(shrink, "", part, "")
    out = node(mat, "Multiply", const_b=16.0)
    link(part, "", out, "A")
    return out


def pick(mat, source, **channels):
    out = node(mat, "ComponentMask", r=False, g=False, b=False, a=False)
    for name in channels:
        out.set_editor_property(name, True)
    link(source, "", out, "")
    return out


def ground(body, face=False):
    """A surface drawn by shader code that gives its colour and how rough it is."""
    def recipe(mat):
        vertex, power = colour(mat)
        pins = dict(Near=(near(mat), ""), Spot=(node(mat, "TextureCoordinate"), ""), Depth=(node(mat, "PixelDepth"), ""), Tint=(power, ""))
        if face:
            pins["Face"] = (node(mat, "VertexNormalWS"), "")
            pins["Kind"] = (vertex, "A")
        out = code(mat, body, FOUR, **pins)
        LIB.connect_material_property(pick(mat, out, r=1, g=1, b=1), "", PROP.MP_BASE_COLOR)
        LIB.connect_material_property(pick(mat, out, a=1), "", PROP.MP_ROUGHNESS)
        number(mat, PROP.MP_SPECULAR, 0.2)
    return recipe


def sky(mat):
    """Blue by day, with a sun and clouds that drift; red at dusk; stars and a moon at night."""
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    vertex, power = colour(mat)
    out = code(mat, SKY, FOUR, Spot=(node(mat, "TextureCoordinate"), ""), Clock=(node(mat, "Time"), ""), Tint=(power, ""), Kind=(vertex, "A"))
    LIB.connect_material_property(pick(mat, out, r=1, g=1, b=1), "", PROP.MP_EMISSIVE_COLOR)


BILLOW = """
float2 p = Spot * 2.0 - 1.0;
float r = length(p);
float2 q = p * (1.45 - 0.35 * Age) + float2(Seed * 37.0, Seed * 91.0 - Age * 0.8);
q = q + (float2(f.Soft(q * 1.2 + 5.0, 4096.0), f.Soft(q * 1.2 + 17.0, 4096.0)) - 0.5) * 0.9;
float low = f.Soft(q * 1.3, 4096.0) * 0.55 + f.Soft(q * 2.7 + 11.7, 4096.0) * 0.27;
float lit = f.Soft((q + float2(0.05, 0.2)) * 1.3, 4096.0) * 0.55 + f.Soft((q + float2(0.05, 0.2)) * 2.7 + 11.7, 4096.0) * 0.27;
float n = low + f.Soft(q * 5.5 + 3.1, 4096.0) * 0.12 + f.Soft(q * 11.3 + 7.9, 4096.0) * 0.06;
float body = (1.0 - smoothstep(0.1, 0.95, r + (0.5 - n) * 0.8)) * (1.0 - smoothstep(0.78, 1.0, r));
float worn = saturate((n - Age * 0.62 + 0.12) * 3.2);
float thick = body * worn * smoothstep(0.0, 0.07, Age) * pow(max(1.0 - Age, 0.0), 0.9);
float shade = lerp(0.52, 1.08, saturate(0.5 + (low - lit) * 2.4 + 0.16 * p.y));
return float4(Tint * shade, saturate(thick * Dense) * saturate(Depth * 0.006 - 0.25));
"""


def billow(mat):
    """A card that always faces you, drawn as a rolling puff of smoke or dust that thins out as it ages."""
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("two_sided", True)
    pins = {}
    for name, value in (("Age", 0.5), ("Dense", 0.6), ("Seed", 0.3)):
        pins[name] = (node(mat, "ScalarParameter", parameter_name=name, default_value=value), "")
    tint = node(mat, "VectorParameter", parameter_name="Tint", default_value=unreal.LinearColor(0.6, 0.62, 0.66, 1.0))
    out = code(mat, BILLOW, FOUR, Spot=(node(mat, "TextureCoordinate"), ""), Depth=(node(mat, "PixelDepth"), ""), Tint=(tint, ""), **pins)
    LIB.connect_material_property(pick(mat, out, r=1, g=1, b=1), "", PROP.MP_BASE_COLOR)
    number(mat, PROP.MP_ROUGHNESS, 1.0)
    number(mat, PROP.MP_SPECULAR, 0.0)
    seen = pick(mat, out, a=1)
    try:
        # no hard line where the smoke meets the road or a car
        meet = node(mat, "DepthFade", opacity_default=1.0, fade_distance_default=45.0)
        soft = node(mat, "Multiply")
        link(seen, "", soft, "A")
        link(meet, "", soft, "B")
        seen = soft
    except Exception as error:
        unreal.log_warning("Quarter Mile Ladder: smoke without soft edges: " + str(error))
    LIB.connect_material_property(seen, "", PROP.MP_OPACITY)


MATERIALS = {
    "M_Billow": billow,
    "M_Water": water,
    "M_Street": ground(STREET),
    "M_Slabs": ground(SLABS),
    "M_Lawn": ground(LAWN),
    "M_Sand": ground(SAND),
    "M_Wall": ground(WALL, True),
    "M_Sky": sky,
    "M_Skin2": skin,
    "M_Fabric2": fabric,
    "M_Leather2": leather,
    "M_Hair2": hair,
    "M_Eye2": eye,
    "M_ClearGlass2": clear_glass,
    "M_CarPaint2": car_paint,
    "M_SatinPaint": lambda m: solid(m, 0.42, 0.35),
    "M_CandyPaint2": lambda m: edge_paint(m, 1.0, -1.0, 0.25, 0.85),
    "M_PearlPaint2": lambda m: edge_paint(m, 1.0, 0.45, 0.3, 0.3),
    "M_ShiftPaint2": lambda m: edge_paint(m, 1.0, 0.0, 0.25, 0.7, shift=1.0),
    "M_ChromePaint": lambda m: solid(m, 0.03, 1.0),
    "M_Paint": lambda m: coated(m, 0.28, 0.1),
    "M_Matte": lambda m: solid(m, 0.75, 0.0),
    "M_Metal": lambda m: solid(m, 0.25, 0.9),
    "M_Glass": lambda m: solid(m, 0.04, 0.0),
    "M_Glow": glow,
    "M_Tarmac": road,
    "M_Smoke": smoke,
}


def build():
    made = 0
    for name, recipe in MATERIALS.items():
        path = FOLDER + "/" + name
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            continue
        try:
            mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
            try:
                recipe(mat)
            except Exception as error:
                unreal.log_warning("Quarter Mile Ladder: part of " + name + " was skipped: " + str(error))
            LIB.recompile_material(mat)
            unreal.EditorAssetLibrary.save_asset(path)
            made += 1
        except Exception as error:
            unreal.log_error("Quarter Mile Ladder: material " + name + " failed: " + str(error))
    if made:
        unreal.log("Quarter Mile Ladder: " + str(made) + " materials created. Press Play.")


def first_tick(_seconds):
    unreal.unregister_slate_post_tick_callback(handle)
    build()


# wait for the editor to finish starting before making assets
try:
    handle = unreal.register_slate_post_tick_callback(first_tick)
except Exception:
    handle = None  # Unreal is running without its window, and whoever started it calls build() itself
