"""Add (or update) the street life actors in /Game/Maps/City_Phase1.

Two actors: the NPC population spawner (people on the pavements, recycled around the player) and
the traffic manager (cars driving the planned road spans near the player).

Idempotent: existing actors are moved/reconfigured, never duplicated.

Usage:
    scripts/run_py.sh Content/Python/add_city_population.py

Prints one greppable line: CITY_POPULATION_RESULT=created|updated|failed
"""

import unreal

MAP_PATH = "/Game/Maps/City_Phase1"

# The bazaar spawn point; the population fills the pavements around it.
SPAWNER_LOCATION = (-130000.0, 25000.0, 0.0)
POPULATION_COUNT = 56
SPAWN_RADIUS_M = 500.0
MAX_VENDORS = 14
SEED = 7717

TRAFFIC_LABEL = "Traffic"
TRAFFIC_CARS = 36
TRAFFIC_SEED = 4242


def _find_actor(actor_subsystem, actor_class):
    for actor in actor_subsystem.get_all_level_actors():
        if isinstance(actor, actor_class):
            return actor
    return None


def _ensure_actor(actor_subsystem, actor_class, label):
    """Return (actor, created) for one actor of a class, creating it if the map has none."""
    existing = _find_actor(actor_subsystem, actor_class)
    if existing is not None:
        existing.set_actor_label(label)
        existing.set_actor_location(unreal.Vector(*SPAWNER_LOCATION), False, False)
        return existing, False

    actor = actor_subsystem.spawn_actor_from_class(
        actor_class, unreal.Vector(*SPAWNER_LOCATION), unreal.Rotator(0.0, 0.0, 0.0)
    )
    if actor is not None:
        actor.set_actor_label(label)
    return actor, True


def _configure_traffic(manager):
    manager.set_editor_property("car_count", TRAFFIC_CARS)
    manager.set_editor_property("seed", TRAFFIC_SEED)


def _configure(spawner):
    spawner.set_actor_label("NpcPopulation")
    spawner.set_actor_location(unreal.Vector(*SPAWNER_LOCATION), False, False)
    spawner.set_editor_property("population_count", POPULATION_COUNT)
    spawner.set_editor_property("spawn_radius_m", SPAWN_RADIUS_M)
    spawner.set_editor_property("max_vendor_count", MAX_VENDORS)
    spawner.set_editor_property("seed", SEED)
    # bSpawnOnBeginPlay is already true by default; UE Python names leading-b bools differently
    # between versions, so it is left alone instead of risking a failed property lookup.


def main():
    if not unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
        unreal.log_error("[npc] {} does not exist; run make_city_map.py first".format(MAP_PATH))
        unreal.log("CITY_POPULATION_RESULT=failed")
        return

    level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if level_editor is None or actor_subsystem is None:
        unreal.log_error("[npc] editor subsystems unavailable")
        unreal.log("CITY_POPULATION_RESULT=failed")
        return

    if not level_editor.load_level(MAP_PATH):
        unreal.log_error("[npc] could not load {}".format(MAP_PATH))
        unreal.log("CITY_POPULATION_RESULT=failed")
        return

    spawner, created = _ensure_actor(actor_subsystem, unreal.GTAIndiaNpcSpawner, "NpcPopulation")
    if spawner is None:
        unreal.log_error("[npc] could not spawn the population spawner")
        unreal.log("CITY_POPULATION_RESULT=failed")
        return
    _configure(spawner)

    traffic, traffic_created = _ensure_actor(actor_subsystem, unreal.GTAIndiaTrafficManager, TRAFFIC_LABEL)
    if traffic is None:
        unreal.log_error("[npc] could not spawn the traffic manager")
        unreal.log("CITY_POPULATION_RESULT=failed")
        return
    _configure_traffic(traffic)

    if not level_editor.save_current_level():
        unreal.log_error("[npc] save_current_level() failed")
        unreal.log("CITY_POPULATION_RESULT=failed")
        return

    unreal.log("CITY_POPULATION_RESULT={}".format("created" if (created or traffic_created) else "updated"))
    unreal.log("[npc] map actors now: {}".format(len(actor_subsystem.get_all_level_actors())))


main()
