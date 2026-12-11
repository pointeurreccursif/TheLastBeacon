"""Imports the Meshy models (Design/Meshy/<Name>.glb|fbx) into /Game/Beacon/Models/SM_<Name>.
Run headless: UnrealEditor-Cmd.exe TheLastBeacon.uproject -run=pythonscript -script=Scripts/import_models.py
"""
import os
import unreal

PROJECT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
SRC = os.path.join(PROJECT, "Design", "Meshy")
NAMES = ["Lighthouse", "Ship", "Creature", "Reef"]
EAL = unreal.EditorAssetLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()

for name in NAMES:
    src = None
    for ext in (".glb", ".fbx", ".gltf", ".obj"):
        p = os.path.join(SRC, name + ext)
        if os.path.exists(p):
            src = p
            break
    if not src:
        unreal.log_warning(f"BEACON_IMPORT missing {name}")
        continue

    dest = f"/Game/Beacon/Models/{name}"
    if EAL.does_directory_exist(dest):
        EAL.delete_directory(dest)
    final = f"/Game/Beacon/Models/SM_{name}"
    if EAL.does_asset_exist(final):
        EAL.delete_asset(final)

    task = unreal.AssetImportTask()
    task.set_editor_property("filename", src)
    task.set_editor_property("destination_path", dest)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    AT.import_asset_tasks([task])

    meshes = [a for a in EAL.list_assets(dest, recursive=True, include_folder=False)
              if isinstance(EAL.load_asset(a), unreal.StaticMesh)]
    if not meshes:
        unreal.log_error(f"BEACON_IMPORT no static mesh for {name}: {EAL.list_assets(dest, True, False)}")
        continue
    # keep the biggest mesh if several were produced
    best = max(meshes, key=lambda a: EAL.load_asset(a).get_bounding_box().max.z - EAL.load_asset(a).get_bounding_box().min.z)
    EAL.rename_asset(best, final)
    mesh = EAL.load_asset(final)
    # Meshy meshes are ~1M triangles: render them through Nanite
    try:
        sub = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
        ns = mesh.get_editor_property("nanite_settings")
        ns.set_editor_property("enabled", True)
        sub.set_nanite_settings(mesh, ns, True)
    except Exception as exc:  # noqa: BLE001
        unreal.log_warning(f"BEACON_IMPORT nanite not enabled for {name}: {exc}")
    box = mesh.get_bounding_box()
    unreal.log(f"BEACON_IMPORT {name} -> {final} bounds min={box.min} max={box.max}")
    EAL.save_asset(final)

unreal.log("BEACON_IMPORT_DONE")
