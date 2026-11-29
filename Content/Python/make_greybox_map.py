"""Build the U1 "Proving Block" greybox map from engine primitives.

Idempotent: if /Game/Maps/ProvingBlock already exists the script does nothing, so it
never destroys hand edits. Delete the .umap and re-run to regenerate from scratch.

Layout (all sizes in cm; the engine Cube is 100 cm centred on its origin):
  * 120 m x 120 m ground slab with a 20 cm lip so the player cannot fall off.
  * A 12 m wide north-south street running down the middle.
  * Eight building blocks of varied height on both sides, set back from the street.
  * One 15-degree ramp and one vault-height ledge to test slope/vault code later.

Usage:
    scripts/run_py.sh Content/Python/make_greybox_map.py

Prints one greppable line: GREYBOX_MAP_RESULT=created|exists|failed
"""

import unreal

MAP_PATH = "/Game/Maps/ProvingBlock"
CUBE_PATH = "/Engine/BasicShapes/Cube.Cube"

GROUND_SIZE_CM = 12000.0  # 120 m
STREET_HALF_WIDTH = 600.0  # 12 m wide street


def _spawn_box(actor_subsystem, cube, label, location, scale, rotation=(0.0, 0.0, 0.0)):
    actor = actor_subsystem.spawn_actor_from_class(
        unreal.StaticMeshActor, unreal.Vector(*location), unreal.Rotator(*rotation)
    )
    if actor is None:
        raise RuntimeError("failed to spawn {}".format(label))

    actor.set_actor_label(label)
    actor.set_actor_scale3d(unreal.Vector(*scale))

    component = actor.static_mesh_component
    component.set_static_mesh(cube)
    component.set_mobility(unreal.ComponentMobility.STATIC)
    component.set_collision_profile_name("BlockAll")
    return actor


def main():
    if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
        unreal.log("[greybox] {} already exists, leaving it alone".format(MAP_PATH))
        unreal.log("GREYBOX_MAP_RESULT=exists")
        return

    level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if level_editor is None or actor_subsystem is None:
        unreal.log_error("[greybox] editor subsystems unavailable")
        unreal.log("GREYBOX_MAP_RESULT=failed")
        return

    level_editor.new_level(MAP_PATH)
    unreal.log("[greybox] created empty level")

    cube = unreal.load_asset(CUBE_PATH)
    if cube is None:
        unreal.log_error("[greybox] could not load {}".format(CUBE_PATH))
        unreal.log("GREYBOX_MAP_RESULT=failed")
        return

    # Ground: 100 cm cube scaled to 120 m, sunk so its top face sits at z=0.
    _spawn_box(
        actor_subsystem,
        cube,
        "Ground",
        (0.0, 0.0, -50.0),
        (GROUND_SIZE_CM / 100.0, GROUND_SIZE_CM / 100.0, 1.0),
    )

    # Low perimeter lip: catches the player instead of letting them fall into the void.
    lip = GROUND_SIZE_CM / 100.0
    for label, location, scale in (
        ("Lip_North", (0.0, GROUND_SIZE_CM / 2.0, 40.0), (lip, 1.0, 1.0)),
        ("Lip_South", (0.0, -GROUND_SIZE_CM / 2.0, 40.0), (lip, 1.0, 1.0)),
        ("Lip_East", (GROUND_SIZE_CM / 2.0, 0.0, 40.0), (1.0, lip, 1.0)),
        ("Lip_West", (-GROUND_SIZE_CM / 2.0, 0.0, 40.0), (1.0, lip, 1.0)),
    ):
        _spawn_box(actor_subsystem, cube, label, location, scale)

    # Buildings: eight blocks flanking the street, 18-46 m tall, 24 m deep.
    blocks = [
        (-2400.0, 2600.0, 30.0),
        (-2400.0, 600.0, 22.0),
        (-2400.0, -1400.0, 38.0),
        (-2400.0, -3200.0, 26.0),
        (2400.0, 2600.0, 46.0),
        (2400.0, 600.0, 28.0),
        (2400.0, -1400.0, 20.0),
        (2400.0, -3200.0, 34.0),
    ]
    for index, (x, y, height_m) in enumerate(blocks):
        height_cm = height_m * 100.0
        scale = (14.0, 24.0, height_m)
        _spawn_box(
            actor_subsystem,
            cube,
            "Building_{:02d}".format(index + 1),
            (x, y, height_cm / 2.0),
            scale,
        )

    # Ramp: 16 m long, 8 m wide, tilted 15 degrees. Slope test for movement code.
    _spawn_box(
        actor_subsystem,
        cube,
        "Ramp",
        (0.0, -900.0, 215.0),
        (16.0, 8.0, 0.6),
        rotation=(0.0, 15.0, 0.0),
    )

    # Vault ledge: 110 cm tall so a U1 vault trace has something to clear.
    _spawn_box(
        actor_subsystem,
        cube,
        "VaultLedge",
        (-1800.0, 0.0, 55.0),
        (10.0, 6.0, 1.1),
    )

    start = actor_subsystem.spawn_actor_from_class(
        unreal.PlayerStart, unreal.Vector(0.0, -4500.0, 120.0), unreal.Rotator(0.0, 0.0, 0.0)
    )
    if start:
        start.set_actor_label("PlayerStart_Street")

    actor_count = len(actor_subsystem.get_all_level_actors())
    unreal.log("[greybox] spawned actors: {}".format(actor_count))

    if not level_editor.save_current_level():
        unreal.log_error("[greybox] save_current_level() failed")
        unreal.log("GREYBOX_MAP_RESULT=failed")
        return

    unreal.log("GREYBOX_MAP_RESULT=created")


main()
