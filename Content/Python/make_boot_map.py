"""Create the empty /Game/Maps/Boot map.

Idempotent: safe to run any number of times. Used by U0 to prove the project boots
into a real map before any content exists.

Usage:
    scripts/run_py.sh Content/Python/make_boot_map.py

Exit behaviour: the editor process exit code is not controlled from here, so the
script prints a single BOOT_MAP_RESULT line that scripts and humans can grep.
"""

import unreal

MAP_DIR = "/Game/Maps"
MAP_NAME = "Boot"
MAP_PACKAGE = "{}/{}".format(MAP_DIR, MAP_NAME)


def _level_editor_subsystem():
    """Return the LevelEditorSubsystem, or None when the editor UI is unavailable."""
    try:
        return unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    except Exception:  # subsystem class missing in this engine build
        return None


def _map_exists():
    if unreal.EditorAssetLibrary.does_asset_exist(MAP_PACKAGE):
        return True
    # Belt and braces: some engine versions only know the map as a uasset on disk.
    return unreal.EditorAssetLibrary.does_directory_exist(MAP_DIR) and any(
        asset.endswith("{}.{}".format(MAP_NAME, MAP_NAME))
        for asset in unreal.EditorAssetLibrary.list_assets(MAP_DIR, recursive=False)
    )


def main():
    unreal.log("[boot_map] target package: {}".format(MAP_PACKAGE))

    if _map_exists():
        unreal.log("[boot_map] already exists, nothing to do")
        unreal.log("BOOT_MAP_RESULT=exists")
        return

    level_editor = _level_editor_subsystem()
    if level_editor is None:
        unreal.log_error(
            "[boot_map] LevelEditorSubsystem unavailable; "
            "run the editor (not a bare commandlet) or create the map via the editor UI"
        )
        unreal.log("BOOT_MAP_RESULT=failed")
        return

    if not unreal.EditorAssetLibrary.does_directory_exist(MAP_DIR):
        unreal.EditorAssetLibrary.make_directory(MAP_DIR)

    # An empty, non-partitioned level: U1 turns on World Partition for real maps.
    level_editor.new_level(MAP_PACKAGE)
    unreal.log("[boot_map] created empty level")

    if not level_editor.save_current_level():
        unreal.log_error("[boot_map] save_current_level() failed")
        unreal.log("BOOT_MAP_RESULT=failed")
        return

    if _map_exists():
        unreal.log("[boot_map] created and saved")
        unreal.log("BOOT_MAP_RESULT=created")
    else:
        unreal.log_error("[boot_map] map still missing after save")
        unreal.log("BOOT_MAP_RESULT=failed")


main()
