"""Create /Game/Maps/City_Phase1: the 10 km city with sky, sun and a street spawn.

The city geometry itself is generated at runtime by AGTAIndiaCityGenerator (one actor), so this
map only holds the generator, the lighting and the PlayerStart. Idempotent: an existing map is
left untouched.

Usage:
    scripts/run_py.sh Content/Python/make_city_map.py

Prints one greppable line: CITY_MAP_RESULT=created|exists|failed
"""

import unreal

MAP_PATH = "/Game/Maps/City_Phase1"

# On the main north-south spine (Y = 250 m), in Chowk Bazaar, facing north.
PLAYER_START = (-130000.0, 25000.0, 200.0)
PLAYER_ROTATION = (0.0, 0.0, 0.0)


def _try(actor, component_class, property_name, value):
    """Set one component property, tolerating engine-version differences."""
    try:
        component = actor.get_component_by_class(component_class)
        if component is None:
            return False
        component.set_editor_property(property_name, value)
        return True
    except Exception as exc:
        unreal.log_warning("[city] could not set {}: {}".format(property_name, exc))
        return False


def _spawn_lighting(actor_subsystem):
    sun = actor_subsystem.spawn_actor_from_class(
        unreal.DirectionalLight, unreal.Vector(0.0, 0.0, 160000.0), unreal.Rotator(-48.0, 38.0, 0.0)
    )
    if sun:
        sun.set_actor_label("Sun")
        _try(sun, unreal.DirectionalLightComponent, "intensity", 6.0)
        _try(sun, unreal.DirectionalLightComponent, "atmosphere_sun_light", True)
        _try(sun, unreal.DirectionalLightComponent, "dynamic_shadow_distance", 60000.0)

    sky_light = actor_subsystem.spawn_actor_from_class(
        unreal.SkyLight, unreal.Vector(0.0, 0.0, 150000.0), unreal.Rotator(0.0, 0.0, 0.0)
    )
    if sky_light:
        sky_light.set_actor_label("SkyLight")
        _try(sky_light, unreal.SkyLightComponent, "real_time_capture", True)
        _try(sky_light, unreal.SkyLightComponent, "intensity", 1.0)

    atmosphere = actor_subsystem.spawn_actor_from_class(
        unreal.SkyAtmosphere, unreal.Vector(0.0, 0.0, 0.0), unreal.Rotator(0.0, 0.0, 0.0)
    )
    if atmosphere:
        atmosphere.set_actor_label("SkyAtmosphere")

    fog = actor_subsystem.spawn_actor_from_class(
        unreal.ExponentialHeightFog, unreal.Vector(0.0, 0.0, 0.0), unreal.Rotator(0.0, 0.0, 0.0)
    )
    if fog:
        fog.set_actor_label("Haze")
        _try(fog, unreal.ExponentialHeightFogComponent, "fog_density", 0.006)
        _try(fog, unreal.ExponentialHeightFogComponent, "fog_height_falloff", 0.2)
        _try(fog, unreal.ExponentialHeightFogComponent, "start_distance", 4000.0)

    # Fixed exposure: auto-exposure fights a scene this large.
    post_process = actor_subsystem.spawn_actor_from_class(
        unreal.PostProcessVolume, unreal.Vector(0.0, 0.0, 0.0), unreal.Rotator(0.0, 0.0, 0.0)
    )
    if post_process:
        post_process.set_actor_label("PostProcess")
        post_process.set_editor_property("unbound", True)
        try:
            settings = post_process.get_editor_property("settings")
            settings.set_editor_property("override_auto_exposure_min_brightness", True)
            settings.set_editor_property("auto_exposure_min_brightness", 1.0)
            settings.set_editor_property("override_auto_exposure_max_brightness", True)
            settings.set_editor_property("auto_exposure_max_brightness", 1.0)
            post_process.set_editor_property("settings", settings)
        except Exception as exc:
            unreal.log_warning("[city] post process exposure not set: {}".format(exc))


def main():
    if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
        unreal.log("[city] {} already exists, leaving it alone".format(MAP_PATH))
        unreal.log("CITY_MAP_RESULT=exists")
        return

    level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if level_editor is None or actor_subsystem is None:
        unreal.log_error("[city] editor subsystems unavailable")
        unreal.log("CITY_MAP_RESULT=failed")
        return

    level_editor.new_level(MAP_PATH)

    generator = actor_subsystem.spawn_actor_from_class(
        unreal.GTAIndiaCityGenerator, unreal.Vector(0.0, 0.0, 0.0), unreal.Rotator(0.0, 0.0, 0.0)
    )
    if generator is None:
        unreal.log_error("[city] could not spawn the city generator")
        unreal.log("CITY_MAP_RESULT=failed")
        return
    generator.set_actor_label("CityGenerator")

    _spawn_lighting(actor_subsystem)

    start = actor_subsystem.spawn_actor_from_class(
        unreal.PlayerStart, unreal.Vector(*PLAYER_START), unreal.Rotator(*PLAYER_ROTATION)
    )
    if start:
        start.set_actor_label("PlayerStart_Bazaar")

    actor_count = len(actor_subsystem.get_all_level_actors())
    unreal.log("[city] map actors: {}".format(actor_count))

    if not level_editor.save_current_level():
        unreal.log_error("[city] save_current_level() failed")
        unreal.log("CITY_MAP_RESULT=failed")
        return

    unreal.log("CITY_MAP_RESULT=created")


main()
