"""Executed by the Unreal 5.5 PythonScript commandlet, never by system Python."""
import json
import math
import os
from pathlib import Path
import random
import re
import struct
import sys

import unreal as ue

ASSETS = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
MAT = ue.MaterialEditingLibrary
DEST = "/Game/Generated"
CONTENT = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_content_dir()))
SAVED = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir()))
sys.dont_write_bytecode = True
sys.path.insert(0, str(CONTENT.parent / "tools"))
from shade_city import CITY  # noqa: E402
from shade_pieces import PIECES  # noqa: E402

LOOK = {"M_Snaz", "M_SnazSnow", "M_SnazPuff", "T_SnazNoise"}


def require(result, operation):
    if not result:
        raise RuntimeError(f"Snazzikopia could not {operation}")


def noise_image(path, size=256):
    """Tileable detail noise. Red is broad tone, green is felt grain, blue is fur strands."""
    rng = random.Random(1225)

    def lattice(across, down):
        grid = [[rng.random() for _ in range(across)] for _ in range(down)]

        def sample(u, v):
            x, y = u * across, v * down
            i, j = math.floor(x), math.floor(y)
            fx, fy = x - i, y - j
            fx, fy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)
            top, low = grid[j % down], grid[(j + 1) % down]
            i, k = i % across, (i + 1) % across
            return (top[i] * (1 - fx) + top[k] * fx) * (1 - fy) + (low[i] * (1 - fx) + low[k] * fx) * fy
        return sample

    broad = [lattice(5, 5), lattice(11, 11), lattice(23, 23)]
    grain = [lattice(64, 64), lattice(128, 128)]
    wave = lattice(6, 6)
    strands = [lattice(7, 40), lattice(14, 80), lattice(24, 128)]
    planes = []
    for layers, weights in ((broad, (.55, .3, .15)), (grain, (.45, .55)), (strands, (.45, .35, .2))):
        plane = []
        for y in range(size):
            for x in range(size):
                u, v = x / size, y / size
                if layers is strands:
                    v += .045 * wave(u, v)
                plane.append(sum(w * f(u, v) for f, w in zip(layers, weights)))
        mean = sum(plane) / len(plane)
        spread = math.sqrt(sum((p - mean) ** 2 for p in plane) / len(plane))
        planes.append([max(0, min(255, round(127.5 + 48 * (p - mean) / spread))) for p in plane])
    header = struct.pack("<BBBHHBHHHHBB", 0, 0, 2, 0, 0, 0, 0, 0, size, size, 24, 0x20)
    path.write_bytes(header + bytes(c for r, g, b in zip(*planes) for c in (b, g, r)))


def build_noise():
    path = DEST + "/T_SnazNoise"
    source = SAVED / "SnazNoise.tga"
    noise_image(source)
    task = ue.AssetImportTask()
    for key, val in {
        "factory": ue.TextureFactory(), "automated": True, "replace_existing": True,
        "filename": source.as_posix(), "destination_path": DEST, "destination_name": "T_SnazNoise",
    }.items():
        task.set_editor_property(key, val)
    TOOLS.import_asset_tasks([task])
    source.unlink()
    texture = next((obj for obj in task.get_objects() if isinstance(obj, ue.Texture2D)), None)
    require(texture and texture.get_path_name() == f"{path}.T_SnazNoise", f"import {path}")
    texture.set_editor_property("srgb", False)
    texture.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_MASKS)
    # The city's meshes are built at runtime and carry no texture density, so
    # the streamer would never load the two sharpest levels.
    texture.set_editor_property("never_stream", True)
    require(ASSETS.save_loaded_asset(texture, False), f"save {path}")
    return texture


class Graph:
    """The few node operations both materials need, with every wire checked."""

    def __init__(self, name):
        self.path = f"{DEST}/{name}"
        if ASSETS.does_asset_exist(self.path):
            self.material = ASSETS.load_asset(self.path)
            require(isinstance(self.material, ue.Material), f"open {self.path} as a material")
            MAT.delete_all_material_expressions(self.material)
        else:
            self.material = TOOLS.create_asset(name, DEST, ue.Material, ue.MaterialFactoryNew())
        require(self.material, f"create {self.path}")

    def node(self, kind, x, y, **props):
        item = MAT.create_material_expression(self.material, kind, x, y)
        require(item, f"add {kind} to {self.path}")
        for key, value in props.items():
            item.set_editor_property(key, value)
        return item

    def wire(self, src, dst, pin, out=""):
        require(MAT.connect_material_expressions(src, out, dst, pin), f"wire {dst} pin {pin}")

    def output(self, src, prop, out=""):
        require(MAT.connect_material_property(src, out, prop), f"wire material channel {prop}")

    def uv(self, index, y):
        return self.node(ue.MaterialExpressionTextureCoordinate, -900, y, coordinate_index=index)

    def custom(self, title, code, x, y, inputs, kind="FLOAT3", extra=()):
        def field(cls, **props):
            item = cls()
            for key, value in props.items():
                item.set_editor_property(key, value)
            return item

        def typed(suffix):
            return getattr(ue.CustomMaterialOutputType, "CMOT_" + suffix)

        item = self.node(ue.MaterialExpressionCustom, x, y, description=title, output_type=typed(kind),
                         inputs=[field(ue.CustomInput, input_name=name) for name in inputs],
                         additional_outputs=[field(ue.CustomOutput, output_name=name, output_type=typed(size))
                                             for name, size in extra],
                         code=code)
        for name, src in inputs.items():
            src, out = src if isinstance(src, tuple) else (src, "")
            self.wire(src, item, name, out)
        return item

    def save(self):
        MAT.recompile_material(self.material)
        require(ASSETS.save_loaded_asset(self.material, False), f"save {self.path}")


# Surface coordinates in centimetres along the tangent, across it and through
# the skin. They ride with a moving joint and need no unwrapped texture.
SURFACE = """
float3 N=Parameters.TangentToWorld[2], T=Parameters.TangentToWorld[0];
T-=N*dot(N,T);
if (dot(T,T)<.05) T=abs(N.z)<.9?cross(float3(0,0,1),N):float3(1,0,0);
T=normalize(T);
float3 P=WSDemote(GetWorldPosition(Parameters))-WSDemote(GetObjectWorldPosition(Parameters));
return float3(dot(P,T),dot(P,cross(N,T)),dot(P,N));
"""

# The building pieces go first. The city's turf takes every id above twelve.
FLAT = CITY.replace("""
    BRANCH
    if (Id<7.5)""", PIECES + """
    BRANCH
    if (Id<7.5)""", 1)
require(PIECES in FLAT, "find the first finish in tools/shade_city.py")

# Moonlight and lamps are real lights. Everything soft lives here instead: sky
# and street bounce, a violet fill, the wrapped terminator and the fuzz, so
# the renderer needs neither a sky light nor a second directional pass.
TOY = """
float3 N=normalize(Parameters.TangentToWorld[2]);
float3 T=Parameters.TangentToWorld[0];
T-=N*dot(N,T);
if (dot(T,T)<.05) T=abs(N.z)<.9?cross(float3(0,0,1),N):float3(1,0,0);
T=normalize(T);
float3 B=cross(N,T), V=Parameters.CameraVector;
float3 W=WSDemote(GetWorldPosition(Parameters));

// A painted piece trades its main colour for the dye and keeps its shading.
BRANCH
if (Dye>0.)
{
    float Bright=max(max(Paint.r,Paint.g),max(Paint.b,.004)), Main=max(max(KeyR,KeyG),max(KeyB,.004));
    float3 Off=abs(Paint/Bright-float3(KeyR,KeyG,KeyB)/Main);
    float Match=1.-smoothstep(.16,.24,max(Off.r,max(Off.g,Off.b)));
    Paint=lerp(Paint,saturate(float3(DyeR,DyeG,DyeB)*clamp(Bright/Main,.55,1.35)),saturate(Dye)*Match);
}
float3 Base=Paint*Paint;
float Gold=saturate((min(Base.r,Base.g)-Base.b)*3.5);
float Id=floor(Fur.y+.5), Fuzz=Fur.y>6.5?0.:saturate(Fur.x), Lamp=max(Power.x-.16,0.);
// Switched off, a bulb is only dark glass.
Lamp*=1.-saturate(Dim);
if (Power.x>.2) Base*=lerp(1.,.35,saturate(Dim));
Rough=Power.y>.004?Power.y:.8;
Spec=.16;
float2 Tilt=0;

// Fine marks fade out once they are smaller than a pixel.
float Foot=length(fwidth(Q.xy));
float2 Wide=fwidth(Face);
float Fine=saturate(1.9-Foot);
float3 Near=Texture2DSample(Noise,NoiseSampler,Q.xy/64.).rgb;
float3 Far=Texture2DSample(Noise,NoiseSampler,(W.xy+W.z*float2(.61,.43))/2300.).rgb;
Base*=lerp(.95,1.05,Near.r)*lerp(.90,1.09,Far.r);

// Round every box edge over a few centimetres and at least a pixel. A drawn or
// polished face one metre square is part of a wall or floor: its joints stay shut.
float Edge=0, Hearth=1;
if (min(Half.x,Half.y)>.01 && (Id<6.5 && abs(Id-4.)>.5 || abs(Half.x-50.)+abs(Half.y-50.)>.2))
{
    float Round=min(max(min(Half.x,Half.y)*.3,Foot),min(3.,min(Half.x,Half.y)*.6));
    float2 E=saturate((abs(Face)-Half+Round)/Round);
    Tilt+=sign(Face)*E*.9;
    Edge=max(E.x,E.y);
    Base*=1.+.16*Edge*Edge;
    // A window is brightest in the middle of the room behind it.
    float2 Pane=Face/Half;
    Hearth=1.12-.3*dot(Pane,Pane)*saturate(min(Half.x,Half.y)/12.-.6);
}

float Shine=0, Metal=0;
float2 Grain=Near.gb-.5;
Base*=1.+Grain.x*(.05+.2*Fuzz)*Fine;
Tilt+=float2(Grain.x,Near.r-.5)*.3*Fuzz*Fine;
BRANCH
if (Id>6.5)
{
""" + FLAT + """}
else if (Id>.5)
{
    if (Id<1.5)
    {
        Base*=1.+Grain.y*.75*Fine;
        Tilt+=float2(-.1,Grain.y*1.2)*Fine;
        Rough=.86;
    }
    else if (Id<2.5)
    {
        // Two leaning legs meet in the middle of every knitted stitch.
        float2 S=float2(Q.x/1.5,Q.y/2.);
        float Side=frac(S.y)-.5;
        float Leg=abs(frac(S.x-abs(Side)*1.1)-.5)*2.;
        float Gap=smoothstep(.0,.16,abs(Side))*smoothstep(.5,.36,abs(Side));
        Base*=lerp(1.,lerp(.55,1.12,Gap*smoothstep(1.,.35,Leg)),Fine);
        Tilt+=float2(frac(S.x-abs(Side)*1.1)-.5,sign(Side)*(abs(Side)-.25)*2.)*.9*Fine;
        Rough=.9;
    }
    else if (Id<3.5)
    {
        float Twill=abs(frac((Q.x+Q.y)/.9)-.5)*2.;
        Base*=1.+((Twill-.5)*.34+Grain.x*.5)*Fine;
        Rough=.88;
    }
    else if (Id<4.5)
    {
        Tilt+=Grain*float2(.32,.2)*Fine;
        Rough=.4+.16*Near.r;
        Spec=.45;
    }
    else if (Id<5.5)
    {
        Metal=1.;
        Rough=.3;
        Spec=.6;
        // A flat sheet is brushed, or it would be one plain grey.
        if (min(Half.x,Half.y)>20.)
        {
            float2 Sheet=abs(N.z)<.7?float2(dot(W,cross(N,float3(0,0,1))),W.z):W.yx;
            float Brush=Texture2DSample(Noise,NoiseSampler,Sheet/float2(420.,7.)).b-.5;
            Base*=(.78+Brush*.55*saturate(2.2-Foot*.8))*lerp(1.12,.80,saturate(Far.g));
            Tilt.y+=Brush*.35;
        }
    }
    else
    {
        Shine=1.;
        Rough=.16;
        Spec=.5;
        // Slabs of marble and rink ice are veined, right across their joints.
        if (min(Half.x,Half.y)>20.)
        {
            float2 Slab=float2(dot(W,T),dot(W,B));
            float3 Drift=Texture2DSampleLevel(Noise,NoiseSampler,Slab/420.,0.).rgb, Bent=Texture2DSampleLevel(Noise,NoiseSampler,Slab.yx/190.+Drift.r*.35,0.).rgb;
            float Vein=saturate(1.-abs(Drift.r-.5)*26./(1.+Foot*.4))*.7+saturate(1.-abs(Bent.r-.52)*20./(1.+Foot*.4))*.35;
            Base*=lerp(1.04,1.,Bent.r)*(1.-.34*Vein*saturate(2.2-Foot*.35));
            Base+=Vein*.012;
        }
    }
}
Nrm=normalize(N+T*Tilt.x+B*Tilt.y);

// Walls, posts and tyres sink softly into the street they stand on.
float Open=Occlusion*lerp(1.,saturate(.62+abs(W.z)/90.),saturate(1.-2.*abs(N.z)));
Base*=lerp(float3(.56,.38,.50),1.,Open);
float Facing=saturate(dot(Nrm,V));
float Snow=saturate((min(Paint.r,min(Paint.g,Paint.b))-.77)*9.)*saturate(Nrm.z*3.-1.6)
    *saturate((Paint.b-Paint.r+.01)*40.)*(Lamp>0.?0.:1.);
float Warm=saturate((Base.r-Base.b)*1.8)*(1.-Metal);

float3 Key=float3(-.509,-.370,.777), Side=float3(.799,.443,.407);
float Up=smoothstep(0.,1.,Nrm.z*.5+.5);
float3 Ambient=lerp(float3(.235,.125,.145),float3(.085,.150,.320),Up);
Ambient+=pow(saturate(dot(Nrm,Side)*.5+.5),2.)*float3(.17,.105,.26);
Ambient*=1.+Warm*float3(.24,.05,-.08);
// Rounded little characters get a touch more fill than the streets.
// In talks, battles and portraits the camera comes down to their level and a
// warm bounce from the viewer keeps a face readable with the moon behind it.
// The cast keeps some of it from any height, so no stop leaves a face grey.
if (Half.x<=.01) Ambient=Ambient*1.3+max(saturate((.55-V.z)*6.),.6*saturate(Star))*Facing*float3(.27,.205,.18);
float Lit=dot(Nrm,Key);
float Wrap=saturate((Lit+.5)/1.5)-saturate(Lit);
Ambient+=Wrap*lerp(float3(.13,.15,.30),float3(.62,.20,.13),max(Warm,Fuzz*.5));
Ambient+=Snow*float3(.01,.035,.10);
float3 Light=Base*Ambient*lerp(.42,1.,Open);
Light+=pow(1.-Facing,2.6)*Fuzz*(Base*1.2+.025)*(Ambient*1.7+saturate(Lit)*float3(.35,.38,.5))*Open;

BRANCH
if (Metal+Shine>.5)
{
    float3 R=reflect(-V,Nrm);
    float3 Across=normalize(cross(V,float3(0,0,1))+float3(0,0,.0001));
    float3 Window=normalize(V+float3(0,0,.75)+Across*.4);
    float Hit=saturate(dot(R,Window));
    float3 Sky=lerp(float3(.30,.12,.16),float3(.42,.50,.85),saturate(R.z*.5+.5))+pow(Hit,9.)*float3(1.5,1.3,1.1);
    Light+=Metal*Base*Sky*1.3+Shine*(smoothstep(.955,.985,Hit)*float3(1.5,1.45,1.4)+pow(1.-Facing,3.)*float3(.10,.12,.2));
    Base*=1.-.4*Metal;
}
BRANCH
if (Snow>.02)
{
    float2 Cell=W.xy/2.6;
    float Seed=frac(sin(dot(floor(Cell),float2(12.9898,78.233)))*43758.547);
    float Glint=step(.988,Seed)*saturate(1.-2.2*length(frac(Cell)-.5))*pow(.5+.5*sin(View.GameTime*1.7+Seed*52000.),5.);
    Light+=Snow*Glint*Fine*float3(1.5,1.8,2.3);
    Base=lerp(Base,Base*float3(.94,.99,1.05),Snow);
}
// Bulbs are hottest where they face you, like frosted glass. Lamplight is
// pushed towards gold so the film curve cannot bleach it. Neon keeps its hue.
Glow=Light+lerp(Base,sqrt(Base),.22*Facing)*lerp(1.,float3(1.08,.66,.29),Gold)*Lamp*Hearth*(.55+.55*Facing);
return saturate(Base);
"""

# One vertex buffer of flakes drifts through world space. Each flake wraps to
# the far side of a box around the player, so the CPU never touches it.
SNOWFALL = """
float3 Box=float3(3800,3800,1700);
float3 Centre=WSDemote(GetObjectWorldPosition(Parameters));
float3 P=Parameters.PreSkinnedPosition;
float S=Flake.y;
P+=float3(sin(Clock*.7+S*41.)*42.+Clock*24.,cos(Clock*.55+S*73.)*36.-Clock*10.,-Clock*(62.+80.*S));
float3 D=P-Centre;
D-=Box*round(D/Box);
float3 Rim=abs(D)/Box;
float Size=Flake.x*saturate((.5-max(Rim.x,max(Rim.y,Rim.z)))*9.);
float2 C=(Corner-.5)*2.*Size;
P=Centre+D+ResolvedView.ViewRight*C.x+ResolvedView.ViewUp*C.y;
return P-WSDemote(GetWorldPosition(Parameters));
"""


# Steam from grates and chimneys. Every puff faces the lens and starts at its
# grate. It swells, climbs, leans with the same wind as the snow and is gone.
PUFF = """
float3 From=Parameters.PreSkinnedPosition;
float T=frac(Clock*.21+Rest.y), S=frac(Rest.y*7.31);
float Size=Kind.x*lerp(.42,1.,sqrt(T))*saturate(T*9.)*smoothstep(0.,.5,1.-T);
if (Kind.y<.5) Size*=saturate((length(From.xy-float2(HerX,HerY))-Clear)/70.);
else if (frac(floor(Away/exp2(Kind.y-1.))*.5)>.25) Size=0;
float Gust=.7+.3*sin(Clock*.31+Rest.y*6.);
float3 Drift=float3(sin(Clock*.9+S*37.)*8.*T+52.*T*T*Gust,cos(Clock*.7+S*23.)*8.*T-22.*T*T*Gust,lerp(120.,150.,S)*T*(1.4-.4*T));
float3 Face=ResolvedView.ViewRight*Way.x+ResolvedView.ViewUp*Way.y-ResolvedView.ViewForward*Rest.x;
return From+Face*Size+Drift-WSDemote(GetWorldPosition(Parameters));
"""


def build_material(noise):
    g = Graph("M_Snaz")
    g.material.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_DEFAULT_LIT)
    g.material.set_editor_property("tangent_space_normal", False)
    # Without this flag a cooked build draws instanced props in default grey.
    g.material.set_editor_property("used_with_instanced_static_meshes", True)
    # FColor holds the authored palette and baked occlusion. The UV channels
    # carry emission and roughness, fuzz and detail id, then box face extents,
    # so tiny bulbs, brick and fur still share one material and mesh batch.
    color = g.node(ue.MaterialExpressionVertexColor, -900, -260)
    surface = g.custom("Surface centimetres", SURFACE, -900, 420, {})
    carried = g.node(ue.MaterialExpressionVertexInterpolator, -640, 420)
    g.wire(surface, carried, "")
    texture = g.node(ue.MaterialExpressionTextureObject, -900, 560, texture=noise,
                     sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_MASKS)
    # Each placed piece may be switched off or dyed. Unset data reads as zero,
    # so the rest of the city looks as it was painted.
    own = {name: g.node(ue.MaterialExpressionScalarParameter, -1200, 700 + 90 * i, parameter_name=name,
                        use_custom_primitive_data=True, primitive_data_index=i)
           for i, name in enumerate(("Dim", "DyeR", "DyeG", "DyeB", "Dye", "KeyR", "KeyG", "KeyB", "Star"))}
    toy = g.custom("Toy diorama", TOY, -260, 0, {
        **own,
        "Paint": color, "Occlusion": (color, "A"), "Power": g.uv(0, -60), "Fur": g.uv(1, 60), "Face": g.uv(2, 180),
        "Half": g.uv(3, 300), "Q": carried, "Noise": texture,
    }, extra=(("Glow", "FLOAT3"), ("Nrm", "FLOAT3"), ("Rough", "FLOAT1"), ("Spec", "FLOAT1")))
    g.output(toy, ue.MaterialProperty.MP_BASE_COLOR, "return")
    g.output(toy, ue.MaterialProperty.MP_EMISSIVE_COLOR, "Glow")
    g.output(toy, ue.MaterialProperty.MP_NORMAL, "Nrm")
    g.output(toy, ue.MaterialProperty.MP_ROUGHNESS, "Rough")
    g.output(toy, ue.MaterialProperty.MP_SPECULAR, "Spec")
    g.output(g.node(ue.MaterialExpressionConstant, -260, 420, r=0.), ue.MaterialProperty.MP_METALLIC)
    g.save()


def wire_offset(g):
    # Python cannot name the vertex offset channel in 5.5. The game module
    # wires it, and marks the material so a stale module is caught here.
    g.material.set_editor_property("always_evaluate_world_position_offset", False)
    ue.SystemLibrary.execute_console_command(None, f"Snaz.WireOffset {g.path}")
    require(g.material.get_editor_property("always_evaluate_world_position_offset"),
            "wire the snowfall. Rebuild the editor module first")


def build_snow():
    g = Graph("M_SnazSnow")
    g.material.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
    g.material.set_editor_property("two_sided", True)
    color = g.node(ue.MaterialExpressionVertexColor, -600, -160)
    g.output(color, ue.MaterialProperty.MP_EMISSIVE_COLOR)
    g.custom("Snowfall", SNOWFALL, -300, 160, {
        "Corner": g.uv(0, 60), "Flake": g.uv(1, 180), "Clock": g.node(ue.MaterialExpressionTime, -600, 320),
    })
    wire_offset(g)
    g.save()


def build_puff():
    g = Graph("M_SnazPuff")
    g.material.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
    color = g.node(ue.MaterialExpressionVertexColor, -600, -160)
    g.output(color, ue.MaterialProperty.MP_EMISSIVE_COLOR)
    told = {name: g.node(ue.MaterialExpressionScalarParameter, -600, 420 + 90 * i, parameter_name=name,
                         use_custom_primitive_data=True, primitive_data_index=i)
            for i, name in enumerate(("HerX", "HerY", "Clear", "Away"))}
    g.custom("Steam", PUFF, -300, 160, {
        **told, "Way": g.uv(0, 60), "Rest": g.uv(1, 180), "Kind": g.uv(2, 240),
        "Clock": g.node(ue.MaterialExpressionTime, -600, 320),
    })
    wire_offset(g)
    g.save()


def import_wave(source, name):
    path = f"{DEST}/{name}"
    factory = ue.SoundFactory()
    factory.set_editor_property("auto_create_cue", False)
    task = ue.AssetImportTask()
    for key, val in {
        "factory": factory, "automated": True, "replace_existing": True,
        "filename": source.as_posix(), "destination_path": DEST, "destination_name": name,
    }.items():
        task.set_editor_property(key, val)
    TOOLS.import_asset_tasks([task])
    wave = next((obj for obj in task.get_objects() if isinstance(obj, ue.SoundWave)), None)
    require(wave and wave.get_path_name() == f"{path}.{name}", f"import {source} as {path}")
    wave.set_editor_property("looping", name.startswith("music_") or name in ("lift", "coast"))
    if name.startswith("music_"):
        wave.set_editor_property("loading_behavior", ue.SoundWaveLoadingBehavior.PRIME_ON_LOAD)
    require(ASSETS.save_loaded_asset(wave, False), f"save {path}")


def prepare():
    city = json.loads((CONTENT / "Data/City.json").read_text(encoding="utf8"))
    require(city.get("schema") == 1, "recognize City.json")
    waves = {}
    for directory, prefix in (("Voice", "voice_"), ("Audio", "")):
        for source in sorted((CONTENT / directory).glob("*.wav")):
            name = prefix + source.stem
            require(re.fullmatch(r"[a-zA-Z0-9_]+", name), f"use the asset name {name}")
            require(name.lower() not in waves and name.lower() not in map(str.lower, LOOK), f"resolve duplicate {name}")
            waves[name.lower()] = (source, name)
    for name in city["audio"]:
        require(name.lower() in waves and waves[name.lower()][1]==name, f"find the WAV source for {name}")
    require(len(waves) == len(set(city["audio"])), "match the WAV list to the baked manifest. Check the audio folders")
    expected = {*LOOK, *city["audio"]}
    # This directory is always cooked, so surface old assets before packaging.
    for asset in (CONTENT / "Generated").rglob("*.uasset"):
        relative = asset.relative_to(CONTENT / "Generated").with_suffix("").as_posix()
        require(relative in expected, f"recognize the extra asset {relative}. Move it outside Content/Generated")
    if not ASSETS.does_directory_exist(DEST):
        require(ASSETS.make_directory(DEST), f"create {DEST}")
    SAVED.mkdir(parents=True, exist_ok=True)
    build_material(build_noise())
    build_snow()
    build_puff()
    # Look development only needs the pictures. No receipt, so the launcher
    # still imports every sound before a normal run.
    if os.getenv("SNAZ_ONLY_MATERIAL") == "1":
        ue.log("Snazzikopia prepared M_Snaz without sounds.")
        return
    for name in city["audio"]:
        import_wave(waves[name.lower()][0], name)
    receipt = {"token": os.getenv("SNAZ_PREPARE_TOKEN"), "waves": sorted(waves)}
    (SAVED / "SnazPrepared.json").write_text(json.dumps(receipt), encoding="utf8")
    ue.log(f"Snazzikopia prepared M_Snaz and {len(waves)} recordings.")


prepare()
