# PROJECT_STATE

Last updated: 2026-11-29 (session 13)
Current milestone: **New Game now opens with a 38-second cinematic prologue** (Rambo thrown out of a
police Bolero in Navi Mumbai) **that now has a full sound pass**. Next: a human look and listen, then
mission 1.

---

## 1. Honest status in one paragraph

New Game no longer drops straight into the greybox: `/Game/Maps/City_Phase1` contains one
`AGTAIndiaOpeningSequence` actor that plays a **38-second, fully scripted prologue** on a single
actor clock (no level-sequence asset, so every beat is a number in git). A replica police SUV — our
own Mahindra-Bolero-shaped body with **no badge, logo or lettering anywhere** — brakes into a Navi
Mumbai street with **four officers** (driver, inspector, two constables) sitting in plain view behind
clear glass. The constables drag
**Rambo**, a 23-year-old Indian man in torn clothes who is *the player pawn itself*, out of the rear
door, throw him face-down, and climb back in. The inspector walks up, **spits** and says
`"Gandi naali ka keeda saala."`, then the car pulls away. Rambo pushes himself up, kneels at a
municipal tap, **washes his face in a steel bucket**, and only then is input handed to the player.
Around it: 20 camera set-ups, a paused-traffic street, and a HUD/prompt hand-over. This session fixed
a **fatal crash that killed the game the instant the scene spawned** (`ConstructorHelpers::FObjectFinder`
used at runtime), so the whole 38 seconds now runs headless from stage to stage with **0 `Error:` lines**
and both story tests pass. The car is no longer empty: the cabin is a hollowed greenhouse (beltline
base, six pillars, four header rails, a dash) instead of a solid block, `M_BoleroGlass` was upgraded in
place to a translucent material (opacity 0.22), and the four officers ride in a new `Seated` pose
attached to the body, so driver, inspector and constables show through the glass on the way in and away.
**Session 13 gave the scene its sound** (U11, PARTIAL): nine original clips synthesised in Python
from scratch — a siren bed, an engine bed, door open/close, the scuffle, the body landing, the spit,
a bucket splash and one footstep — imported as looping/one-shot wave assets and fired from the same
beat table as the camera. The siren swells in with the arrival and washes out as the car pulls away;
the engine rides its speed; footsteps fire every 78 cm a man actually walks.
**Nothing in this scene has been seen on screen and nobody has heard the mix**: this shell cannot keep
a windowed run alive, so framing, lighting, body shapes, the spit and the bucket are unverified
visually, and the audio is verified only by the log lines that prove each cue fired on its beat.

## 2. Verified this session (commands actually run)

| Check | Command | Result |
| --- | --- | --- |
| Sound synthesis + import | `bash scripts/run_py.sh Content/Python/make_story_audio.py` | `STORY_AUDIO_RESULT=created:9 updated:0 failed:0`; all nine WAVs written to `ArtSource/Audio/Story/` with `S_Siren looping=True` and `S_Engine looping=True`, the other seven `looping=False`; log `Saved/Logs/audio_import.log` |
| Editor build | `bash scripts/build.sh` | `BUILD OK (warnings: 0)`, 27.5 s on a full recompile of the missions module, 11.1 s incremental |
| Story + audio automation | `bash scripts/test.sh GTAIndia.Story` | `All matched automation tests passed`; report lists `OpeningAudio`, `OpeningSchedule`, `PoliceBolero` all `Success`, 0 warnings, 0 errors |
| Headless prologue boot | `-game -nullrhi` on `/Game/Maps/City_Phase1`, 70 s | `opening audio: 9 of 9 sounds loaded`; `engine bed=1 siren bed=1`; cues at `6.50 DoorOpen`, `7.40 Scuffle`, `11.00 BodyFall`, `15.20 Spit`, `19.55 DoorClose`, `34.80 BucketSplash`; `6 cues and 56 footsteps fired of 9 sounds`; `finished after 38.0 s`; `0` `Error:` lines, no sound/audio warnings, 41 `LogAudio` lines |
| Windowed look/listen | not attempted this session | **unavailable** — macOS sends `Mac GracefulTerminationHandler` within seconds of a windowed `-game` run |

Not run this session: `make_story_materials.py` and `add_story_opening.py` (written and run in session
12; both idempotent, and the boot log shows their results still in place — the actor is in the map, the
car builds 50 parts, `20 camera set-ups`).

## 3. Done this session

**The sound pass (`Content/Python/make_story_audio.py`, `Source/GTAIndiaMissions`)**
- All nine clips are **synthesised from nothing** with the Python standard library (`wave`, `math`,
  `random`) at 32 kHz mono: no samples, no downloads, no library of any kind. The script is
  re-runnable and only rewrites a clip whose bytes would change (`created/updated/failed` counters).
- Clips: `S_Siren` (4 s, two-tone wobble, loop-seamless), `S_Engine` (3 s, diesel idle, loop-seamless),
  `S_DoorOpen`, `S_DoorClose`, `S_Scuffle`, `S_BodyFall`, `S_Spit`, `S_Footstep`, `S_WaterSplash` —
  sources in `ArtSource/Audio/Story/`, imported to `/Game/Audio/Story/`.
- `FGTAIndiaOpeningSound` is the cue sheet, held on the actor next to `Lines` and `CameraKeys`:
  `Cue`, `AssetPath`, `Time` (negative = fired by hand, not on the clock), `Anchor`, `Volume`, `bLoop`.
  `MakeDefaultSounds` fills it in the constructor; `ValidateSoundSchedule` guards it (unique cue names,
  `/Game/` paths, sane volumes, an anchor, in-order start times inside the scene, both beds present,
  footsteps present) and `BeginPlay` logs a warning if the table is broken.
- One-shots fire from `UpdateAudio`, gated on `Elapsed`, anchored in the world: doors and body on the
  car, the scuffle on the road between the door and where he lands, the spit at the inspector's head,
  the landing under Rambo, the splash on the bucket. Each one logs its beat, so a headless boot proves
  the timing without ears.
- The **siren and engine are true beds**: `SpawnSoundAttached` to the car's root, not auto-destroyed,
  gain and pitch driven per frame from `CarSpeedCmS` and the car-to-scene distance (the placeholder
  waves carry no attenuation asset, so the fall-off is computed in C++). The engine idles when the car
  stops and pulls hard when it leaves; the siren swells in over the arrival and again over the
  departure, and both are stopped and released when the car is hidden.
- **Footsteps are procedural**: the scene tracks the feet of the player and the three officers who
  walk, and plays a step every `StepLengthCm` (78 cm) they cover, with ±7 % pitch variation. Men
  attached to the car are skipped, hidden men are skipped, and a jump longer than `StepTeleportCm`
  (a cut or a placement) resets the carry instead of firing a burst of steps.
- Teardown stops both beds before the car is destroyed and logs
  `6 cues and 56 footsteps fired of 9 sounds`.
- `GTAIndia.Story.OpeningAudio`: the shipped table validates, all nine cues the brief asked for are
  present with `/Game/Audio/Story/` paths, exactly two beds, and a missing siren, a cue past the end
  and a duplicate all fail validation.
- **Nothing external**: every sound is generated by our own script. `docs/ASSET_LICENSES.md` now says
  so explicitly.

**The prologue (`Source/GTAIndiaMissions`)**
- `AGTAIndiaOpeningSequence` (`.h`/`.cpp`, ~1,080 lines) drives the whole scene from one clock:
  `ArrivalEnd 6.5`, `DoorsOpen 6.5`, `DragStart 7.6`, `DragHold 9.0`, `ThrowStart 10.0`,
  `DragEnd 12.6`, `InsultStart 12.6`, `InsultEnd 19.4`, `DepartureStart 20.6`, `RecoveryStart 26.0`,
  `WashStart 34.0`, `End 38.0`, `SequenceSeconds = 38`.
- Four dialogue lines with speaker and start time: `DRIVER` 7.15 s "Utha ke lao isko. Fatafat.",
  `INSPECTOR` 14.60 s `GetSignatureLine()` = `"Gandi naali ka keeda saala."`, inspector threat 16.60 s,
  `RAMBO` 35.10 s "Sab yaad hai mujhe.".
- 20 camera set-ups across the beats (arrival wide, low door shot, ground-level throw, inspector
  close-up for the spit and the line, tail-lights departure, bucket close) with eased blending.
- **Fourth officer (session 11)**: `TObjectPtr<AGTAIndiaStoryCharacter> Driver` spawned as
  `SpawnOfficer(EGTAIndiaDutyRole::Driver, 6001)` and seated in `GetSeatOffsetCm(0)` — the front-right
  seat, correct for right-hand drive. The cast log now reports `driver` and folds it into `patched`.
- `AGTAIndiaStoryCharacter::Configure(Role, Seed)` builds the body through
  `UGTAIndiaPrimitiveBodyComponent::ConfigureRole`, so the officers share the same primitive body
  system as NPCs and Rambo; `SetPose` moves them through Idle/Walk/Arrested/Lying/Kneel/Seated, and
  `PlaySpit()` launches the spit blob at 15.2 s.

**Occupants visible in the car (this session)**
- `EGTAIndiaBodyPose::Seated` + the `Seated` case in `UGTAIndiaPrimitiveBodyComponent::ApplyPose`: hips
  2 cm below standing height with a breathing bob, torso pitched back 5°, thighs swung forward
  (−62°/−55°), arms down onto the lap (−40°/−38°), head 1° down. Only chest and head rise above the
  139 cm window sill, so each officer reads as a man in a seat.
- `AGTAIndiaOpeningSequence::SeatOccupant` / `UnseatOccupant`: officers are `AttachToActor`'d with
  `KeepWorldTransform` and placed at `AGTAIndiaPoliceBolero::GetSeatOffsetCm(seat)` (driver 0 front
  right, inspector 1 front left, constables 2/3 rear), so they travel with the moving car. The
  constables leave the car for the drag (`UnseatOccupant`) and are reseated 0.4 s after `DragEnd`; the
  inspector steps out at `InsultStart` and climbs back in 0.4 s after `InsultEnd`. When the car
  departs every occupant is hidden along with it (`bCarDeparted`), since hidden state does not cascade
  to attached actors.
- `AGTAIndiaPoliceBolero::BuildShell`: the old solid `Cabin` box is gone, replaced by a beltline
  `CabinBase` (bottom half solid so the legs inside stay hidden), six pillars, four header rails and a
  `Dashboard`; pillar and rail faces sit a few mm proud of the glass planes so nothing z-fights. The
  windscreen and rear screen run edge to edge so no slit of daylight opens at the corners.
- `Content/Python/make_story_materials.py`: `M_BoleroGlass` is rebuilt in place (not deleted, so
  existing references survive) as a two-sided translucent material, opacity 0.22, slightly lightened
  base colour; the script only upgrades a material that is not already translucent, so it stays
  idempotent.
- `FinishSequence` destroys the four occupants **before** the car they are attached to, so no hidden
  officer is left orphaned in the street after the scene ends.

**The police vehicle (`Source/GTAIndiaWorld`)**
- `AGTAIndiaPoliceBolero`: 50 runtime parts — lower body, bonnet, hollow greenhouse (beltline base,
  six pillars, four header rails, dash), roof and rails, four glass panels, blue flank stripes and
  tailgate stripe, grille, headlamps, bumpers, chrome bull bar, side steps, mirrors, tail lamps, plate, four wheels with chrome hubs, opening door pivots and a red/blue
  roof beacon. Dimensions 4.16 × 1.72 × 1.96 m, `GetSeatOffsetCm` for four occupants, right-hand drive.
  Deliberately no manufacturer badge, no model lettering and no real police emblem.

**Props, poses and placement**
- A municipal tap on a concrete plinth, a steel bucket under it and a puddle at `BucketXM 2.6`,
  `BucketYM -13.2`, all built at runtime and grounded by `FindGroundZAt`.
- Rambo poses `Lying → PushingUp → Kneel → WashFace` on the player pawn, so the body the camera
  watches is the body the player keeps; input and HUD are restored at 38.0 s.
- `Content/Python/make_story_materials.py` creates the Bolero/officer materials; `add_story_opening.py`
  places the actor at the map's `PlayerStart` (idempotent, prints `STORY_OPENING_RESULT=...`).
- `Source/GTAIndiaMissions/Private/Tests/GTAIndiaStoryTests.cpp`: `GTAIndia.Story.OpeningSchedule`
  guards the signature line, the inspector as its speaker, Rambo's last line, the 38 s length, the
  camera count and schedule validity; `GTAIndia.Story.PoliceBolero` guards four seats and right-hand
  drive.

**Bug fixed in session 12 (kept here because it is why the scene runs at all)**
- `ConstructorHelpers::FObjectFinder` was being executed at runtime in `AGTAIndiaOpeningSequence::SpawnProps`
  and in `AGTAIndiaPoliceBolero::AddPart`/`BuildWheels`, which is a **fatal error** outside a
  constructor. All three now use `LoadObject<UStaticMesh>` and the game survives the spawn.

## 4. Next tasks (in order)

1. **Human look and listen** (`docs/HUMAN_TODO.md` items 12 and 13): watch the prologue and report
   framing, colours, and how the new mix sits — the siren and engine balance, whether any cue is too
   loud or too quiet, and whether the footsteps read as walking.
2. **Voices and subtitles**: the four lines are hard-coded text with timings, with no voice-over and no
   subtitle widget. The scene has sound effects now, but nobody speaks.
3. **Move the dialogue to data**: speaker + time + localisation key should live in a Data Table
   (`U9`), not in `GTAIndiaOpeningSequence.cpp`.
4. **Character select on New Game** is still open (roadmap U4) — Rambo is currently the only playable
   character, so the menu skips the choice.
5. Mission 1 (chapter title and map already configured in `DefaultGame.ini`).

## 5. Blockers and known gaps

- **Nothing visual has been seen**: no screenshots exist. Windowed runs die with
  `Mac GracefulTerminationHandler` in this shell, so the prologue's framing, the Bolero silhouette,
  the body proportions, the spit, the bucket and the HUD hand-over are **verified in code and in the
  log only**. The scene is PARTIAL until a human watches it.
- The occupants are **visible in code only**: the seated pose, the hollow cabin and the 0.22-opacity
glass are wired and the boot log confirms the car builds 50 parts with no missing materials, but no
one has watched the officers through the glass yet. Real glass would also want a reflection and a
slight tint change at the pillars; the flat translucent shader is a placeholder.
- The officers' legs stay inside the opaque lower body (the greenhouse is hollow, the beltline is
  solid), so a camera lower than the window sill would still see no knees. Fine for these shots, worth
  revisiting if a low-angle camera is added.
- Glass, spit and puddle are flat placeholder materials; the spit is a squashed sphere, not a
  particle. No decals, no dust, no rain.
- Rambo is a primitive body assembly (torn-cloth colours on cubes/cylinders), not a rigged
  character: no facial animation, no skeleton, no cloth.
- The city around the scene is the flat-colour massing model (D14/D15); this is a street set built
  from placeholders, not a hand-built Navi Mumbai block. Traffic is paused for the scene and resumes after.
- **Nobody has heard the mix.** The cues, the beds and the footsteps are proven to fire on their
  beats in the log, and the build is clean, but balance, timbre and whether a placeholder siren sounds
  like a siren are unverified by ear. Every clip is a few seconds of synthesised noise-shaped tone, not
  a recorded engine or a foley pass; the engine and siren are placeholders for MetaSounds (U11).
- There is no voice-over, no crowd or city ambience, no tyres, no reverb and no sound-class ducking:
  dialogue, ambience and submixes are still open roadmap items.
- HUD is prototype styling: fixed pixel sizes, no scaling for 4K/ultrawide, no animation, no localisation.
- No enemies, no police response, no death/respawn flow.
- Material warnings at runtime: city materials lack the `InstancedStaticMeshes` usage flag, so instanced
  draws fall back to the default material until the materials are resaved (pre-existing; see HUMAN_TODO).

## 6. Commands that worked

```bash
bash scripts/build.sh
bash scripts/test.sh GTAIndia.Story
bash scripts/run_py.sh Content/Python/make_story_materials.py   # asset creation, idempotent
bash scripts/run_py.sh Content/Python/add_story_opening.py      # places the sequence actor
bash scripts/run_py.sh Content/Python/make_story_audio.py       # nine WAVs, idempotent, ~90 s
source scripts/lib_common.sh && "$(editor_cmd_bin)" "$(project_file)" /Game/Maps/City_Phase1 \
  -game -nullrhi -nosplash -unattended -stdout \
  -abslog="$PWD/Saved/Logs/opening.log"   # then sleep 85, kill -TERM; the 38 s scene needs ~85 s
python3 Tools/validate_docs.py
```

## 7. Gotchas learned the hard way

- `GWhiteTexture` is **not exported** from the engine in 5.8: use `Canvas->DefaultTexture->GetResource()`.
- A `TActorIterator` loop whose body returns on the first hit trips `-Werror`; assign and let it finish.
- `FTimerHandle` is a **struct**; forward-declaring it as a class is a `-Wmismatched-tags` error.
- An actor with no root component loses its map transform on save (the NPC spawner sat at origin).
- Setting a lane offset on a car is not a distance bound — using it in the span-end test made every car
  advance (and be recycled) on its first tick.
- Cars must start at the end of their span **nearest the player**, or they spawn beyond the despawn
  radius and are destroyed before they are ever visible.
- UE Python names leading-`b` bool properties inconsistently; leave defaults alone.
- **`ConstructorHelpers::FObjectFinder` may only run in a constructor.** A `static` one inside a
  runtime function compiles fine and then fatals the first time the function runs
  (`FObjectFinders can't be used outside of constructors`): use `LoadObject` at runtime.
- A 38 s in-game scene needs ~85 s of wall clock headless, because engine init eats ~23 s of any
  sleep budget; a 60 s run gets killed mid-scene and looks like a hang.
- A windowed `-game` process started from this shell is killed by macOS (`Mac GracefulTerminationHandler`)
  within seconds; headless `-nullrhi` runs are the only reliable runtime check here.
- `TMap<FName, TObjectPtr<USoundBase>>::Find` returns `TObjectPtr<USoundBase>*`, not
  `USoundBase**` — binding it to the latter is a compile error, not a warning.
- The Editor Python importer is the only way to set `looping` on a `USoundWave` here; a wave left
  unlooped would silently stop mid-scene, so `StartCarAudio` re-cues a bed just before its duration
  ends when the asset is not flagged looping.
- Audio **does** initialise under `-nullrhi` (`LogAudio: Audio Device (ID: 1) registered`), so cue
  firing is provable headless — but nothing is audible, so never claim the mix was heard.
