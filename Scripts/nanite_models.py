"""Enables Nanite on the imported Meshy meshes and prints their bounds."""
import unreal

EAL = unreal.EditorAssetLibrary
for name in ["Lighthouse", "Ship", "Creature", "Reef"]:
    path = f"/Game/Beacon/Models/SM_{name}"
    mesh = EAL.load_asset(path)
    if not mesh:
        unreal.log_warning(f"BEACON_NANITE missing {name}")
        continue
    ns = mesh.get_editor_property("nanite_settings")
    ns.set_editor_property("enabled", True)
    mesh.set_editor_property("nanite_settings", ns)
    try:
        mesh.build_from_static_mesh_descriptions  # noqa: B018 (exists check only)
    except Exception:  # noqa: BLE001
        pass
    mesh.post_edit_change() if hasattr(mesh, "post_edit_change") else None
    EAL.save_asset(path)
    box = mesh.get_bounding_box()
    unreal.log_warning(f"BEACON_NANITE {name} enabled={mesh.get_editor_property('nanite_settings').enabled} "
                       f"min=({box.min.x:.0f},{box.min.y:.0f},{box.min.z:.0f}) max=({box.max.x:.0f},{box.max.y:.0f},{box.max.z:.0f}) "
                       f"tris={mesh.get_num_triangles(0)}")
