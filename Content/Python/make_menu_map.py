"""Create the front-end map /Game/Maps/MainMenu.

The menu itself is C++ Slate drawn over an empty level, so the map only needs to exist and be
reachable. Idempotent: an existing map is left alone.

Usage:
    scripts/run_py.sh Content/Python/make_menu_map.py

Prints one greppable line: MENU_MAP_RESULT=created|exists|failed
"""

import unreal

MAP_PATH = "/Game/Maps/MainMenu"


def main():
    if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
        unreal.log("[menu] {} already exists, leaving it alone".format(MAP_PATH))
        unreal.log("MENU_MAP_RESULT=exists")
        return

    level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if level_editor is None:
        unreal.log_error("[menu] LevelEditorSubsystem unavailable")
        unreal.log("MENU_MAP_RESULT=failed")
        return

    level_editor.new_level(MAP_PATH)

    if not level_editor.save_current_level():
        unreal.log_error("[menu] save_current_level() failed")
        unreal.log("MENU_MAP_RESULT=failed")
        return

    unreal.log("[menu] created {}".format(MAP_PATH))
    unreal.log("MENU_MAP_RESULT=created")


main()
