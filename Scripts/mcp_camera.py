import unreal
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
loc, rot = ues.get_level_viewport_camera_info()
print(f"BEFORE loc={loc} rot={rot}")
ues.set_level_viewport_camera_info(unreal.Vector(-2600, 0, 700), unreal.Rotator(0, -12, 0))
loc, rot = ues.get_level_viewport_camera_info()
print(f"AFTER loc={loc} rot={rot}")
unreal.AutomationLibrary.take_high_res_screenshot(1920, 1080, "mcp_vitrine_py.png")
