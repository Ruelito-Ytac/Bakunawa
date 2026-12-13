# One-off fixes (2026-12-13) to the script-made materials, without rebuilding everything with make_assets.py
# (which now sets these flags itself). Cooked builds use the default material where a usage flag is missing.
#   M_Lit:   used with skeletal meshes (the mannequins are painted with it)
#   M_Unlit: used with instanced static meshes (the star field)
# Run: UnrealEditor-Cmd.exe BakunawaAssets.uproject -run=pythonscript -script=Tools/mat_usage.py -AllowCommandletRendering -unattended
import unreal

FLAGS = {
    "/Game/Bakunawa/Materials/M_Lit": "used_with_skeletal_mesh",
    "/Game/Bakunawa/Materials/M_Unlit": "used_with_instanced_static_meshes",
}
for path, flag in FLAGS.items():
    m = unreal.EditorAssetLibrary.load_asset(path)
    m.set_editor_property(flag, True)
    unreal.MaterialEditingLibrary.recompile_material(m)
    unreal.EditorAssetLibrary.save_loaded_asset(m)
    unreal.log_warning("[mat_usage] %s %s=%s" % (path, flag, m.get_editor_property(flag)))
