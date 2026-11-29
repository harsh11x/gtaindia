"""Create the first vehicle data asset and park a hatchback in the greybox map.

Idempotent: an existing asset or an already-placed hatchback is left alone, so hand tuning in
the editor survives re-runs.

Usage:
    scripts/run_py.sh Content/Python/make_vehicle_assets.py

Prints greppable lines: VEHICLE_ASSET_RESULT=created|exists|failed and
VEHICLE_PLACEMENT_RESULT=placed|exists|failed
"""

import unreal

DATA_DIR = "/Game/Data/Vehicles"
ASSET_NAME = "DA_Hatchback"
ASSET_PATH = "{}/{}".format(DATA_DIR, ASSET_NAME)
MAP_PATH = "/Game/Maps/ProvingBlock"

# Parked in the middle of the greybox street, a few metres north of the PlayerStart.
SPAWN_LOCATION = (0.0, -3800.0, 170.0)
SPAWN_ROTATION = (0.0, 0.0, 0.0)


def ensure_data_asset():
    if unreal.EditorAssetLibrary.does_asset_exist(ASSET_PATH):
        unreal.log("[vehicle] {} already exists".format(ASSET_PATH))
        unreal.log("VEHICLE_ASSET_RESULT=exists")
        return unreal.load_asset(ASSET_PATH)

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    asset = asset_tools.create_asset(
        ASSET_NAME, DATA_DIR, unreal.VehicleDataAsset, unreal.DataAssetFactory()
    )
    if asset is None:
        unreal.log_error("[vehicle] create_asset returned None")
        unreal.log("VEHICLE_ASSET_RESULT=failed")
        return None

    # The C++ class defaults are the hatchback numbers (mass, gears, suspension, camera), so the
    # asset starts complete and a designer tunes it in the editor afterwards.
    unreal.EditorAssetLibrary.save_loaded_asset(asset)
    unreal.log("[vehicle] created {}".format(ASSET_PATH))
    unreal.log("VEHICLE_ASSET_RESULT=created")
    return asset


def ensure_hatchback_in_map():
    level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if level_editor is None or actor_subsystem is None:
        unreal.log_error("[vehicle] editor subsystems unavailable")
        unreal.log("VEHICLE_PLACEMENT_RESULT=failed")
        return

    if not unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
        unreal.log_error("[vehicle] {} missing; run make_greybox_map.py first".format(MAP_PATH))
        unreal.log("VEHICLE_PLACEMENT_RESULT=failed")
        return

    if not level_editor.load_level(MAP_PATH):
        unreal.log_error("[vehicle] could not load {}".format(MAP_PATH))
        unreal.log("VEHICLE_PLACEMENT_RESULT=failed")
        return

    vehicle_class = unreal.GTAIndiaWheeledVehicle
    for actor in actor_subsystem.get_all_level_actors():
        if actor.get_class() == vehicle_class or actor.__class__ == vehicle_class:
            unreal.log("[vehicle] hatchback already placed: {}".format(actor.get_actor_label()))
            unreal.log("VEHICLE_PLACEMENT_RESULT=exists")
            return

    vehicle = actor_subsystem.spawn_actor_from_class(
        vehicle_class, unreal.Vector(*SPAWN_LOCATION), unreal.Rotator(*SPAWN_ROTATION)
    )
    if vehicle is None:
        unreal.log_error("[vehicle] failed to spawn the hatchback")
        unreal.log("VEHICLE_PLACEMENT_RESULT=failed")
        return

    vehicle.set_actor_label("Hatchback_Street")

    if not level_editor.save_current_level():
        unreal.log_error("[vehicle] save_current_level() failed")
        unreal.log("VEHICLE_PLACEMENT_RESULT=failed")
        return

    unreal.log("[vehicle] parked hatchback at {}".format(SPAWN_LOCATION))
    unreal.log("VEHICLE_PLACEMENT_RESULT=placed")


def main():
    ensure_data_asset()
    ensure_hatchback_in_map()


main()
