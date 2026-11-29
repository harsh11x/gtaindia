# ROADMAP

Every checkbox is one small task sized to finish in a short session: code + build + docs +
commit. Tasks marked **(BLOCKED: …)** cannot start until `docs/HUMAN_TODO.md` is resolved.
Tasks marked **(EDITOR UI)** belong in `docs/HUMAN_TODO.md` for the user.

Legend: `[x]` done · `[ ]` todo · `[~]` partial

---

## U0 — Project health

- [x] Create repo, `.gitignore` (UE/macOS), `.gitattributes` (LFS binary patterns)
- [x] `.env.example` + `.env` (UE_ROOT), `.env` handling in `scripts/lib_common.sh`
- [x] `scripts/gen_project.sh`
- [x] `scripts/build.sh` (prints errors only)
- [x] `scripts/run_py.sh` (headless pythonscript)
- [x] `scripts/test.sh` (Automation RunTests GTAIndia, fails on failures)
- [x] `scripts/cook_package.sh` (BuildCookRun Mac archive)
- [x] `scripts/run_game.sh` (standalone playtest)
- [x] `scripts/rename_project.sh` + single-source branding (`Config/GameBranding.ini`, C++ constant)
- [x] `scripts/doctor.sh` — READY / NOT READY environment check (engine, disk, Xcode, LFS)
- [x] `GTAIndia.uproject` + Game/Editor targets + 7 module skeletons
- [x] `AGENTS.md` + `knowledge.md`
- [x] Docs set: PROJECT_STATE, ROADMAP, DECISIONS, HUMAN_TODO, ART_NEEDS, MAC_COMPAT,
      ASSET_LICENSES, CONTENT_RATING, INDIA_BIBLE, CULTURAL_REVIEW, BENCHMARKS, PROGRESS
- [x] Initial git commit
- [x] First successful `scripts/gen_project.sh` (wrote `GTAIndia (Mac).xcworkspace`)
- [x] First successful `scripts/build.sh` on arm64 (`BUILD OK, 0 warnings`)
- [x] Resolve first-build compile errors (one: `DefaultCodename` called unqualified in
      `GTAIndiaBranding.cpp`; fixed, rebuild clean)
- [x] Confirm Xcode toolchain accepted by UBT (27.0 works; no override needed)
- [x] `Content/Python/make_boot_map.py` — idempotent empty `Boot` map, map entries enabled in
      `DefaultEngine.ini`
- [x] `/Game/Maps/Boot` boots with `GTAIndiaGameMode` and zero errors (headless `-game -nullrhi`)
- [x] Fill first real rows in `MAC_COMPAT.md` (Metal RHI **yes**, SM6 **yes**; Metal Toolchain
      had to be installed first)
- [x] `Tools/validate_docs.py` — cheap offline checks (no absolute paths, every doc link exists)

## U1 — Greybox "Proving Block"  (PARTIAL — session 2)

- [~] `Content/Python/make_greybox_map.py`: 120 m ground slab with lip, 12 m street, 8 building
      blocks, 15° ramp, vault ledge, PlayerStart, all with `BlockAll` collision. **No splines and
      no World Partition yet** — deferred to U8, which is where streaming actually matters.
- [x] `AGTAIndiaCharacterBase` (C++) third-person: spring arm + camera, camera-relative move,
      look, jump, sprint, `IsVaultable()`/`TryVault()` ledge vault (no animation yet)
- [x] Enhanced Input wired in C++ subobjects (`UInputAction` ×4, `UInputMappingContext` with 11
      key mappings incl. gamepad) instead of Python-created assets; `Config/DefaultInput.ini`
      selects `UEnhancedPlayerInput`/`UEnhancedInputComponent`
- [~] Sprint + jump + vault done. **Stamina placeholder not written** (moved to U4 with health).
- [~] `GTAIndiaHUD` minimal crosshair + status line, but drawn with `AHUD::DrawHUD` on the canvas,
      not a C++ `UUserWidget` (no UMG assets needed yet; U12 replaces it)
- [x] Automation tests: `GTAIndia.Character.VaultHeightProfile` and
      `GTAIndia.Character.MovementTuning` — both `Result={Success}`
- [x] Smoke test: greybox map boots headless, character spawns at the PlayerStart, 11 input
      mappings applied, zero errors (20 s run)
- [ ] Interactive playtest on screen (needs a human or a `-game` window) — not done
- [ ] Vault/landing animation, vault-height tuning pass against the real ledge

## U-FE — Front end and menus  (pulled forward from U12, session 4)

- [x] C++ Slate front end (no UMG assets): brand panel, welcome, main menu, new game, load game,
      settings, credits, fiction notice
- [x] Welcome screen advances on any key; ESC backs out of every page
- [x] `/Game/Maps/MainMenu` (Python, idempotent) + `AGTAIndiaGameMode::InitGame` picks the menu
      controller from `UGTAIndiaFrontEndSettings.MenuMaps`
- [x] Three save slots (`UGTAIndiaSaveSubsystem`): write on New Game, list, load, delete, Continue
      = most recent slot
- [x] Settings that really apply: window mode, VSync, render scale, look sensitivity, invert Y,
      crosshair; persisted through `UGTAIndiaGameUserSettings`
- [x] Automation tests: `GTAIndia.FrontEnd.MenuMaps`, `…UserSettings`, `…SaveSlots`
- [ ] Human click-through of every page (docs/HUMAN_TODO.md item 7)
- [ ] In-game pause menu (ESC) sharing the same screens — front end only runs inside menu maps
- [ ] Audio settings and key rebinding pages
- [ ] Character select on New Game (waiting on story design)

## U2 — First vehicle (FIRST PLAYABLE: walk + drive)  (PARTIAL — session 3)

- [x] Enable Chaos Vehicles plugin (`ChaosVehiclesPlugin`); documented in MAC_COMPAT
- [x] `UVehicleDataAsset` (C++): mass, body size, wheel setup, torque curve, gearbox, steering,
      brakes, suspension, RHD seat offset, chase camera
- [~] `AGTAIndiaWheeledVehicle` C++ pawn: cuboid + 4-cylinder hatchback from engine primitives and
      a **custom raycast simulation on a Chaos rigid body** (`UGTAIndiaWheeledMovementComponent`),
      not `UChaosWheeledVehicleMovementComponent`, which needs an imported skeletal chassis with a
      physics asset (blocked on art). Swap it in when the chassis exists.
- [~] Enter/exit interaction: forward line trace + `IGTAIndiaVehicleEntryInterface`, controller
      handover, driver pawn hidden/parked and restored beside the car. **No camera blend** yet —
      control switches instantly.
- [~] Right-hand drive: driver-seat offset drives the camera / cockpit construction; no interior
      placeholder geometry yet.
- [~] Handbrake done (rear-axle brake + reduced lateral grip). Engine MetaSound and horn not started.
- [ ] Left-hand-traffic constants in `GTAIndiaWorldSettings` data asset (`ELaneSide::Left`)
- [x] Automation tests: `GTAIndia.Vehicles.DataAssetValidation`, `…Gearbox`, `…EntryContract`
- [ ] `docs/BENCHMARKS.md` first numbers (M1, drive loop) — no fps measurement yet
- [ ] Human playtest of enter → drive → exit (see `docs/HUMAN_TODO.md` item 6)

## U-CITY — City phase 1, 10 km × 10 km  (PARTIAL — session 5)

- [x] `AGTAIndiaCityGenerator` (C++, `GTAIndiaWorld`): seed-driven, deterministic, builds at BeginPlay
- [x] District table: 12 fictional districts with type, rectangle, height band, block spacing,
      road width and empty-lot chance, editable in the Details panel
- [x] Sea, land slabs, creek gap, creek bridge with piers
- [x] Eight arterial roads + per-district local street grid (351 road segments)
- [x] Buildings: lot subdivision, height sampling, rooftop volumes, 18,126 placed
- [x] Slums: 23,533 tin huts across Sewri Flats and Creek Colony
- [x] Vegetation: 13,706 trees (trunk + canopy), dense in Aarey Grove
- [x] Street lamps (2,638) and vendor stalls (752) along arterials and bazaar block edges
- [x] Instanced per material and per 2 km chunk: 213 components, `BlockAll` on buildings only
- [x] `RebuildCity()` / `ClearCity()` callable from the editor Details panel
- [x] 16 flat-colour materials generated by `Content/Python/make_city_materials.py`
- [x] `/Game/Maps/City_Phase1` with sun, sky light, sky atmosphere, haze, fixed exposure and a
      `PlayerStart` on the bazaar spine road (`Content/Python/make_city_map.py`)
- [x] New Game and the editor now open the city (`FirstMissionMap`, `EditorStartupMap`)
- [x] Automation test `GTAIndia.City.Layout` (layout validity, district lookup, water lookup)
- [x] Headless boot: 1.48 s generation, zero errors
- [ ] Human look at the city — appearance and frame rate completely unverified (HUMAN_TODO 8)
- [x] Kerbs and footpaths: 3 m block rings with 0.35 m kerb lines, 3.2 m arterial footpaths that
      stop at junctions (18,741 pieces)
- [x] Road markings: dashed centre lines on all arterials (2,515 dashes)
- [x] Shop signage and awnings on street-facing rows (2,041 of each)
- [x] Overhead wires between lamp posts, two spans per gap (1,330)
- [x] Rooftop water tanks on a concrete stand (2,929)
- [x] Parked cars at the kerb, alternating sides (192)
- [x] Bus stops with shelter, panel, bench and flag (22)
- [x] Fix: buildings no longer generated on arterial corridors (building count 18,126 → 17,104)
- [x] Fix: tree canopy scale (was 100× too small, so trees were bare trunks)
- [ ] Footpath-level detail: dropped kerbs/ramps at junctions, zebra crossings, street-name signs,
      bins, drains, hoardings, more vendor variety
- [x] Distance strategy: plan grouped into 1 km cells, uploaded nearest-first under a 4 ms/2 cell
      budget, hidden beyond the apply radius (63 cells, 1,129 components)
- [x] Distance LOD bands: near 1.5 km everything, mid 3.5 km buildings+trees only, far 7 km
      buildings+roads with shadows off, beyond hidden
- [x] Async generation: UObject-free plan built on a worker thread in 18 ms (was a 1.46 s
      game-thread stall); apply is time-budgeted on the game thread
- [x] `GTAIndia.City.Plan` test: plan builds, deterministic per seed, different for another seed
- [ ] World Partition / sublevels — deliberately not used for a runtime-generated city (D16)
- [ ] Textured impostors for buildings/trees — needs a camera-facing material and baked atlas (D17)
- [x] Sea surface collision (water instance is `BlockAll`; top face at −5.9 m)
- [x] Four invisible `UBoxComponent` edge walls at ±6000 m, 50 m thick, 400 m tall, no mesh
- [x] Plan test asserts 1 collidable water instance and 12 collidable land slabs
- [ ] Swim/water state and a way back ashore — the player can now land in the sea and be stranded
- [ ] Cell unloading beyond the apply radius (today applied cells stay resident)
- [ ] Measure `stat unit` and draw calls on screen; 1,129 components may need merging
- [ ] Real Mumbai geography — deliberately **not** used; the layout is original fiction (D14)
- [ ] Traffic and pedestrians so the streets are not empty (U5)

## U3 — Auto-rickshaw, motorbike, vehicle catalogue

- [ ] Three-wheeler Chaos setup (3 wheels) + tilt tuning
- [ ] Motorbike: rigid body + custom stabilising controller (mark PARTIAL until tuned)
- [ ] `vehicles.csv` + Python importer → DataTable/DataAssets
- [ ] Inventory of 150 fictional vehicle models as CSV rows (data only, placeholders)

## U4 — Combat v1

- [ ] `UWeaponDataAsset`, hitscan weapon component, recoil curves
- [ ] Health/armour component, damage types, death states
- [ ] Ragdoll on death (physics asset), hit reactions (additive placeholder)
- [ ] Melee (cricket bat / lathi) with hit volumes
- [ ] AI dummy targets + automation test `GTAIndia.Combat.DamageFlow`

## U4 — Combat and wanted level (PARTIAL — session 10)

- [x] Player status: health, armour (70 % soak), wanted heat with five thresholds and decay
- [x] Five weapons with magazines, reserve ammo, reload timers, hitscan spread/pellets/range/RPM
- [x] Fall damage, hit impulses, last-shot tracer data for the HUD
- [x] Input: fire, reload, hold-to-open weapon wheel, cycle weapon (mouse and gamepad)
- [x] Automation tests: `GTAIndia.Combat.WeaponWheel`, `WantedLevel`, `Ammo`, `ArmourSoak`, `ArsenalDefaults`
- [ ] Enemies, hit reactions, weapon pickups
- [ ] Police response to the wanted level (stars currently only rise and fade)
- [ ] Death/respawn flow

## U12 — HUD and front-end presentation (PARTIAL — session 10)

- [x] Original key art on every front-end screen (welcome, main menu, new game, load, settings, credits)
- [x] Game HUD: minimap, health/armour bars, wanted stars, weapon + ammo panel, reload bar
- [x] Hold-Tab weapon wheel with five slots and release-to-equip
- [x] Crosshair, shot tracer, vehicle prompt, control hints, down state
- [ ] Nothing has been seen on screen yet (HUMAN_TODO items 8–10)
- [ ] HUD scaling for 4K/ultrawide, animation, pause menu, localisation
- [ ] Common UI migration when widget assets become worthwhile

## U5 — Pedestrians and traffic (Mass)  (PARTIAL — session 9)

- [x] Procedural street NPCs: men, women, children, elders, shoppers (`AGTAIndiaNpcCharacter`)
- [x] Vendor trades with props: dhobi, milkman, newspaper man, chaiwala, sabziwala
- [x] Deterministic seeded looks (skin, kurta/saree, hair, cap, moustache, dupatta) from 23 materials
- [x] Footpath placement from `BuildPedestrianAnchors()` (10,280 anchors, no navmesh) and
      `AGTAIndiaNpcSpawner` (48 people, 14 vendors, same seed → same population)
- [x] Procedural walk cycle (hip/shoulder swing + bob); standing vendors sway
- [x] Tests `GTAIndia.AI.NpcLooks` and `GTAIndia.City.PedestrianAnchors`
- [ ] Crowd performance: each NPC is ~20 components; instance or merge before scaling up
- [ ] Real navigation and reactions (straight 24 m walk + reverse today); schedules, dialogue
- [x] Population beyond the bazaar radius: 56 people recycled around the player across 10,280 anchors
- [x] Moving cars: 36 kinematic cars following the 364 planned road spans, recycled within 900 m
- [ ] Traffic behaviour: signals, avoidance, reactions, damage to the player
- [ ] Instancing/merging the crowd and traffic before scaling counts (≈1,400 extra components today)
- [ ] Enable MassEntity/MassAI/ZoneGraph; verify on macOS (MAC_COMPAT row)
- [ ] ZoneGraph lanes from road splines; sidewalk lanes
- [ ] Traffic agents (mixed types), honking, cows as obstacles
- [ ] Pedestrian crowd + panic reaction
- [ ] Chaos slider conftest (`scalability` cvar), ISM distant agents

## U6 — Police and wanted system

- [ ] `UWantedSubsystem` (levels 0–5, search/escape, timers) in Core or AI
- [ ] Police patrol + chase StateTree, vehicle pursuit stub
- [ ] Automation test `GTAIndia.AI.WantedLevels`

## U7 — Damage v1

- [ ] Dent via morph/skeletal params + impact-point material parameter
- [ ] Detachable parts actors (door/bumper/mirror)
- [ ] Glass shatter material swap + Niagara
- [ ] Smoke/fire by health thresholds; crash sounds
- [ ] Record limits in PROJECT_STATE

## U8 — World building tooling + district 1 "Purani Basti"

- [ ] `road_spline_tool.py`, `building_kit_generator.py` (modular facades + signage)
- [ ] PCG graph: wires, posters, stalls, parked bikes, trees
- [ ] District 1 layout at 1 km², World Partition + HLOD
- [ ] District authenticity checklist filled in `CULTURAL_REVIEW.md`

## U9 — Missions, dialogue, cutscenes

- [ ] `UMissionDataAsset` + objective/trigger/fail/checkpoint runtime
- [ ] Dialogue DataTable + localisation keys; subtitle widget
- [x] Opening prologue on New Game: Rambo thrown from a police Bolero in Navi Mumbai, the inspector's signature line, the bucket wash, then control (`AGTAIndiaOpeningSequence`; tests `GTAIndia.Story.OpeningSchedule`, `GTAIndia.Story.PoliceBolero`) — PARTIAL, never seen on screen
- [ ] Level Sequencer template generated by Python (the prologue is clock-driven C++, not a sequence asset)
- [ ] 5 story missions in district 1; automation test `GTAIndia.Missions.Flow`

## U10 — Day/night, weather, lighting within Mac limits

- [ ] Sky atmosphere, sun/moon cycle, volumetric clouds (fallback documented)
- [ ] Monsoon rain Niagara + wetness material parameter collection + flooding volumes
- [ ] Heat haze/smog presets; scalability Low/Medium/High/Epic

## U11 — Audio pass

- [x] Opening prologue sound: original synthesised siren and engine beds, doors, scuffle, body fall, spit, footsteps and bucket splash (`Content/Python/make_story_audio.py`, `FGTAIndiaOpeningSound` cue sheet; test `GTAIndia.Story.OpeningAudio`) — PARTIAL, never heard on this machine
- [ ] Ambience per district, crowd/vendor loops
- [ ] 8 fictional radio stations as data assets (licensed/original music only)
- [ ] Ducking (Sound Classes/Submixes), reverb zones, MetaSounds for engines

## U12 — UI/UX pass

- [ ] Full menus, phone, map with fog of war, settings, accessibility
- [ ] Hindi localisation + Noto fonts; complex-script shaping test widget
- [ ] Automation test: localisation key coverage

## U13 — More districts (one per milestone slice)

- [ ] Film-studio district · [ ] Tech park · [ ] Harbour/port · [ ] Railway yard + metro
- [ ] Wealthy hill colony · [ ] Outskirts/highway · [ ] Desert fort town · [ ] Hill station
- [ ] Each: architecture kit, vehicle mix, signage language, authenticity checklist

## U14 — Side content and economy

- [ ] Properties/businesses · [ ] Races · [ ] Taxi/auto gigs · [ ] Delivery minigame
- [ ] Cricket/carrom minigames · [ ] Collectibles · [ ] Shops/ATMs
- [ ] Garage + truck-art decoration system

## U15 — Full story

- [ ] Three protagonists + character switching
- [ ] Heists · [ ] Remaining missions · [ ] Ending

## U16 — Optimisation and v1.0

- [ ] M1 memory/streaming/hitch pass → BENCHMARKS numbers
- [ ] Packaging: signed `.app` + `.dmg` scripts with placeholder Developer ID
- [ ] Manual, modding notes, cultural review pass, v1.0 tag
