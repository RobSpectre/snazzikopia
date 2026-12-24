"""Executed by the Unreal 5.5 PythonScript commandlet, never by system Python."""
import json
import os
from pathlib import Path
import re

import unreal as ue

ASSETS = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
MAT = ue.MaterialEditingLibrary
DEST = "/Game/Generated"
CONTENT = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_content_dir()))


def require(result, operation):
    if not result:
        raise RuntimeError(f"Snazzikopia could not {operation}")


def build_material():
    path = DEST + "/M_Snaz"
    if ASSETS.does_asset_exist(path):
        material = ASSETS.load_asset(path)
        require(isinstance(material, ue.Material), f"open {path} as a material")
        MAT.delete_all_material_expressions(material)
    else:
        material = TOOLS.create_asset("M_Snaz", DEST, ue.Material, ue.MaterialFactoryNew())
    require(material, f"create {path}")
    material.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_DEFAULT_LIT)

    def node(kind, x, y, **props):
        item = MAT.create_material_expression(material, kind, x, y)
        require(item, f"add {kind} to {path}")
        for key, value in props.items():
            item.set_editor_property(key, value)
        return item

    def wire(src, dst, pin):
        require(MAT.connect_material_expressions(src, "", dst, pin), f"wire {dst} pin {pin}")

    def output(src, prop):
        require(MAT.connect_material_property(src, "", prop), f"wire material channel {prop}")

    # FColor contains the voxel palette. UV0.x carries emission per box so even
    # tiny bulbs can share one material with brickwork in a single mesh batch.
    color = node(ue.MaterialExpressionVertexColor, -880, -180)
    linear = node(ue.MaterialExpressionMultiply, -565, -180)
    wire(color, linear, "A")
    wire(color, linear, "B")
    output(linear, ue.MaterialProperty.MP_BASE_COLOR)
    uv = node(ue.MaterialExpressionTextureCoordinate, -880, 225, coordinate_index=0)
    power = node(ue.MaterialExpressionComponentMask, -565, 225, r=True, g=False, b=False, a=False)
    wire(uv, power, "")
    emit = node(ue.MaterialExpressionMultiply, -270, 250)
    wire(linear, emit, "A")
    wire(power, emit, "B")
    output(emit, ue.MaterialProperty.MP_EMISSIVE_COLOR)
    output(node(ue.MaterialExpressionConstant, -270, 55, r=.8), ue.MaterialProperty.MP_ROUGHNESS)
    output(node(ue.MaterialExpressionConstant, -270, -80, r=0.), ue.MaterialProperty.MP_METALLIC)
    MAT.recompile_material(material)
    require(ASSETS.save_loaded_asset(material, False), f"save {path}")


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
            require(name.lower() not in waves and name.lower() != "m_snaz", f"resolve duplicate {name}")
            waves[name.lower()] = (source, name)
    for name in city["audio"]:
        require(name.lower() in waves and waves[name.lower()][1]==name, f"find the WAV source for {name}")
    require(len(waves) == len(set(city["audio"])), "match the WAV list to the baked manifest. Check the audio folders")
    expected = {"M_Snaz", *city["audio"]}
    # This directory is always cooked, so surface old assets before packaging.
    for asset in (CONTENT / "Generated").rglob("*.uasset"):
        relative = asset.relative_to(CONTENT / "Generated").with_suffix("").as_posix()
        require(relative in expected, f"recognize the extra asset {relative}. Move it outside Content/Generated")
    if not ASSETS.does_directory_exist(DEST):
        require(ASSETS.make_directory(DEST), f"create {DEST}")
    build_material()
    for name in city["audio"]:
        import_wave(waves[name.lower()][0], name)
    saved = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir()))
    saved.mkdir(parents=True, exist_ok=True)
    receipt = {"token": os.getenv("SNAZ_PREPARE_TOKEN"), "waves": sorted(waves)}
    (saved / "SnazPrepared.json").write_text(json.dumps(receipt), encoding="utf8")
    ue.log(f"Snazzikopia prepared M_Snaz and {len(waves)} recordings.")


prepare()
