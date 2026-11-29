"""Import the front-end key art from ArtSource/UI into /Game/UI/Art as UI textures.

The source art is AI-generated for this project (no third-party assets) and lives in ArtSource/,
outside Content, so the editor never imports it by accident. Idempotent: re-importing replaces the
existing textures. The Slate front end looks them up by path (see GTAIndiaFrontEndWidget.cpp).

Usage:
    scripts/run_py.sh Content/Python/import_ui_art.py

Prints one greppable line: UI_ART_RESULT=imported:N failed:N
"""

import os

import unreal

ART_DIR = "/Game/UI/Art"
SOURCE_DIR = os.path.join(unreal.Paths.project_dir(), "ArtSource", "UI")

# Source file (without extension) -> asset name the C++ front end loads.
TEXTURES = {
    "T_MenuMain": "T_MenuMain",
    "T_MenuNewGame": "T_MenuNewGame",
    "T_MenuLoad": "T_MenuLoad",
    "T_MenuSettings": "T_MenuSettings",
}


def import_texture(source_stem, asset_name):
    filename = os.path.join(SOURCE_DIR, source_stem + ".jpg")
    if not os.path.isfile(filename):
        unreal.log_error("[ui] missing source image {}".format(filename))
        return False

    task = unreal.AssetImportTask()
    task.set_editor_property("filename", filename)
    task.set_editor_property("destination_path", ART_DIR)
    task.set_editor_property("destination_name", asset_name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

    asset_path = "{}/{}".format(ART_DIR, asset_name)
    if not unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        unreal.log_error("[ui] import produced no asset at {}".format(asset_path))
        return False

    texture = unreal.EditorAssetLibrary.load_asset(asset_path)
    if texture:
        # Menu art is always on screen and must not be streamed or mip-popped.
        texture.set_editor_property("never_stream", True)
        texture.set_editor_property("srgb", True)
        unreal.EditorAssetLibrary.save_loaded_asset(texture)
    unreal.log("[ui] imported {}".format(asset_path))
    return True


def main():
    imported = 0
    failed = 0
    for source_stem, asset_name in TEXTURES.items():
        try:
            if import_texture(source_stem, asset_name):
                imported += 1
            else:
                failed += 1
        except Exception as exc:  # one bad image must not block the rest
            failed += 1
            unreal.log_error("[ui] {} failed: {}".format(source_stem, exc))

    unreal.log("UI_ART_RESULT=imported:{} failed:{}".format(imported, failed))


main()
