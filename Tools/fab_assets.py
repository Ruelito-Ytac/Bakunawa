"""Ships the Fab pack assets the game loads by path (run inside Unreal, headless):

    Tools/run.ps1 -FabAssets

Reads every TEXT("/Game/...") path in Source/Bakunawa/Look.h and
  1. makes /Game/Bakunawa/PAL_Fab, a PrimaryAssetLabel listing them with cook rule AlwaysCook
     (Config/DefaultGame.ini lets labels under /Game/Bakunawa pull their assets into the cook),
  2. sets the usage flags their materials need (cooked builds draw the default material where a flag is
     missing): instanced static meshes for every listed static mesh.
Re-running updates the label.
"""
import os
import re
import unreal

ROOT = "/Game/Bakunawa"
LABEL = ROOT + "/PAL_Fab"
LOOK_H = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Source", "Bakunawa", "Look.h")

eal = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log_warning("[fab_assets] " + msg)


def look_paths():
    text = open(LOOK_H, encoding="utf-8").read()
    return sorted(set(re.findall(r'TEXT\("(/Game/[^"]+)"\)', text)))


def base_materials(asset):
    mats = []
    if isinstance(asset, unreal.StaticMesh):
        for sm in asset.get_editor_property("static_materials"):
            mi = sm.get_editor_property("material_interface")
            if mi:
                mats.append(mi.get_base_material())
    return mats


def set_flags(assets):
    done = set()
    for a in assets:
        if not isinstance(a, unreal.StaticMesh):
            continue
        for m in base_materials(a):
            key = m.get_path_name()
            if key in done:
                continue
            done.add(key)
            if not m.get_editor_property("used_with_instanced_static_meshes"):
                m.set_editor_property("used_with_instanced_static_meshes", True)
                unreal.MaterialEditingLibrary.recompile_material(m)
                eal.save_loaded_asset(m)
                log("usage ISM on " + key)


def make_label(assets):
    # update in place (deleting a label the asset registry knows can fail unattended)
    label = unreal.load_asset(LABEL) if eal.does_asset_exist(LABEL) else \
        tools.create_asset("PAL_Fab", ROOT, unreal.PrimaryAssetLabel, unreal.DataAssetFactory())
    label.set_editor_property("explicit_assets", assets)
    rules = label.get_editor_property("rules")
    rules.set_editor_property("cook_rule", unreal.PrimaryAssetCookRule.ALWAYS_COOK)
    label.set_editor_property("rules", rules)
    eal.save_loaded_asset(label)
    log("label %s: %d assets" % (LABEL, len(assets)))


def main():
    assets = []
    for p in look_paths():
        a = unreal.load_asset(p)
        if not a:
            raise RuntimeError("missing " + p)
        assets.append(a)
    set_flags(assets)
    make_label(assets)
    log("ALL DONE")


main()
