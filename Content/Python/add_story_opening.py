"""Place the opening cutscene actor in /Game/Maps/City_Phase1.

The sequence actor sits on the bazaar spine at the map's PlayerStart and runs the whole opening scene
from its own clock: the police SUV, three officers, Rambo, the camera and the subtitles are all
spawned at runtime, so the map only needs this one marker.

Idempotent: an existing actor is moved and relabelled, never duplicated.

Usage:
    scripts/run_py.sh Content/Python/add_story_opening.py

Prints one greppable line: STORY_OPENING_RESULT=created|updated|failed
"""

import unreal

MAP_PATH = "/Game/Maps/City_Phase1"
LABEL = "OpeningSequence"

# Used only when the map has no PlayerStart; the bazaar spawn from make_city_map.py.
FALLBACK_ANCHOR = (-130000.0, 25000.0, 0.0)


def _player_start_location(actor_subsystem):
    for actor in actor_subsystem.get_all_level_actors():
        if isinstance(actor, unreal.PlayerStart):
            location = actor.get_actor_location()
            # Z 0 puts the marker on the road surface; the sequence traces down for the real ground.
            return (location.x, location.y, 0.0)
    return FALLBACK_ANCHOR


def _find_sequence(actor_subsystem):
    for actor in actor_subsystem.get_all_level_actors():
        if isinstance(actor, unreal.GTAIndiaOpeningSequence):
            return actor
    return None


def main():
    if not unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
        unreal.log_error("[opening] {} does not exist; run make_city_map.py first".format(MAP_PATH))
        unreal.log("STORY_OPENING_RESULT=failed")
        return

    level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if level_editor is None or actor_subsystem is None:
        unreal.log_error("[opening] editor subsystems unavailable")
        unreal.log("STORY_OPENING_RESULT=failed")
        return

    if not level_editor.load_level(MAP_PATH):
        unreal.log_error("[opening] could not load {}".format(MAP_PATH))
        unreal.log("STORY_OPENING_RESULT=failed")
        return

    anchor = _player_start_location(actor_subsystem)
    sequence = _find_sequence(actor_subsystem)
    created = sequence is None

    if created:
        sequence = actor_subsystem.spawn_actor_from_class(
            unreal.GTAIndiaOpeningSequence, unreal.Vector(*anchor), unreal.Rotator(0.0, 0.0, 0.0)
        )
        if sequence is None:
            unreal.log_error("[opening] could not spawn the opening sequence")
            unreal.log("STORY_OPENING_RESULT=failed")
            return

    sequence.set_actor_label(LABEL)
    sequence.set_actor_location(unreal.Vector(*anchor), False, False)
    sequence.set_actor_rotation(unreal.Rotator(0.0, 0.0, 0.0), False)

    if not level_editor.save_current_level():
        unreal.log_error("[opening] save_current_level() failed")
        unreal.log("STORY_OPENING_RESULT=failed")
        return

    unreal.log("[opening] anchor {} (the street must run along +X)".format(anchor))
    unreal.log("[opening] map actors now: {}".format(len(actor_subsystem.get_all_level_actors())))
    unreal.log("STORY_OPENING_RESULT={}".format("created" if created else "updated"))


main()
