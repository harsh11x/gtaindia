# DECISIONS (ADR-lite)

Newest last. Each entry: what, why, and what would make us revisit it.

## D1 — Unreal Engine 5.8, launcher build, native arm64
Engine 5.8 is installed via Epic Games Launcher, not source. Builds target Mac arm64 only
(`-platform=Mac`); no Intel slice. Rationale: 5.8 is the last planned UE5 major release; source
builds cost hours we do not have.
Revisit if: a source-only fix is needed, or UE 5.8's macOS support blocks a required feature.

## D2 — C++ first, data-driven, Python-authored assets
Gameplay in C++; Blueprints only as thin wrappers. Assets (maps, data assets, materials, widget
setup) created by idempotent Editor Python scripts because the agent has no editor UI.
Revisit if: a system needs editor-only tooling that Python cannot reach.

## D3 — Seven modules
`GTAIndiaCore` (primary) + Vehicles, Combat, World, AI, Missions, UI. Each stub is a valid empty
module now, so build breakage is localised and compile times stay parallel.
Revisit if: module count hurts iteration speed (cold builds) more than it helps.

## D4 — Branding in one place
`Config/GameBranding.ini` + `UGTAIndiaBrandingSettings::DefaultCodename()`. `scripts/rename_project.sh`
edits the ini and the `.uproject` filename. C++ identifiers keep the codename `GTAIndia`; renaming
identifiers is deferred to packaging to avoid a repo-wide risky rename.
Revisit before any public build: run the rename script and confirm no codename leaks in UI text.

## D5 — Left-hand traffic and right-hand drive are constants, not a toggle
The setting is a project constant in Core; no code path assumes right-hand traffic. Cheap now,
expensive to retrofit.
Revisit only if we ever ship a right-hand-traffic region (we will not).

## D6 — Plugin enabling is incremental and evidence-based
Only `EnhancedInput`, `PythonScriptPlugin`, `EditorScriptingUtilities` were enabled in v1 of the
`.uproject`. Chaos Vehicles, Mass, PCG, Pose Search, StateTree are enabled in the milestone that
first uses them, after verifying the exact plugin name and macOS support in 5.8.
Rationale: guessing plugin names without an engine to test against risks a project that will not
open. Revisit: harmless, may be reordered.

**Update (U2):** `ChaosVehiclesPlugin` is now enabled — the verified 5.8.4 name and location are
in `docs/MAC_COMPAT.md`. The plugin's wheel simulation is not used yet, see D10.

## D7 — Build settings use `Latest`, not a pinned enum
`BuildSettingsVersion.Latest` / `EngineIncludeOrderVersion.Latest` avoid guessing enum values for
5.8. Trade-off: builds can change behaviour across engine upgrades.
Revisit at U16: pin both to concrete values for the shipping build.

## D8 — Git LFS for binary assets from day one
`.gitattributes` routes `.uasset`, `.umap`, media, fonts to LFS (git-lfs 3.8.1 present). Avoids a
painful history rewrite later.
Revisit if: LFS bandwidth becomes a problem; then move large art to a separate depot.

## D9 — Placeholders over purchased art until systems are proven
Free placeholder meshes/primitives now; art specs in `docs/ART_NEEDS.md`. Prevents licence mess
and wasted download time while gameplay is in flux.
Revisit at U8 (district 1), where real modular kits matter for look.

## D10 — The placeholder hatchback uses our own raycast model, not Chaos wheels (yet)
`UChaosWheeledVehicleMovementComponent` simulates a `USkeletalMeshComponent` body taken from a
physics asset; a static-mesh chassis cannot feed it. Rather than block walk-and-drive on a skeletal
car mesh we do not have, `UGTAIndiaWheeledMovementComponent` applies raycast spring/damper forces,
torque-curve engine force, brakes and lateral grip to a Chaos rigid body. It is a placeholder:
no per-wheel tyre model, no proper differential.
Revisit when the real chassis arrives (docs/ART_NEEDS.md): swap in the Chaos component, re-tune the
data asset and re-measure — no gameplay code outside the pawn should need to change.

## D11 — Physics values are authored in Newtons and converted once
Designers write mass in kg and forces in N. Unreal's solver uses kg·cm/s², so one newton is 100
units; the movement component multiplies every `AddForce*` by 100 in one place. Keep that single
conversion point instead of scattering `* 100` through the maths.
Revisit never; document if another physics system is added.

## D12 — The front end is C++ Slate on a normal map, not a UMG menu level
The welcome screen, main menu, New Game, Load Game, Settings and Credits are `SCompoundWidget`s
built in code inside `GTAIndiaCore`. No WidgetBlueprint assets, so layout, copy and colours are
reviewable in git and there is nothing to re-save when code changes. The menu is a regular level
(`/Game/Maps/MainMenu`) whose game mode swaps in `AGTAIndiaMenuPlayerController` based on
`UGTAIndiaFrontEndSettings.MenuMaps`; the same game mode still runs gameplay maps, so there is no
second project to maintain. Save slots live in `UGTAIndiaSaveSubsystem` (three fixed names) and
player settings in `UGTAIndiaGameUserSettings`.
Trade-off: Slate is more verbose than UMG and restyling later means editing C++.
Revisit at U12: if the UI grows (phone, map, subtitles), move these screens to Common UI widgets
and keep the same settings/save APIs.

## D13 — Vehicles damage is faked (dents/morphs/parts), not soft-body
Soft-body on Mac at 30 fps with dense traffic is not realistic. We use impact-point deformation,
detachable parts, glass swap and smoke. Limits documented in PROJECT_STATE when implemented.
Revisit if: an affordable, performant soft-body plugin exists on Metal.

## D14 — The city is a generated massing model of a fictional Mumbai, not imported map data
`AGTAIndiaCityGenerator` builds the whole 10 km square at BeginPlay from a district table in C++:
rectangles with a type, height band and block spacing, plus eight hand-placed arterials, a creek
and a bridge. No OpenStreetMap, Google or other map data is imported, and no real street, district
or landmark name is used.
Why: (a) the project's originality rule forbids reproducing a real city's protected layout and
names, and map-data licences (ODbL attribution, Google ToS) would bind a commercial game; (b) a
rectangle table plus a seed is reviewable in git, rebuilds in ~1.5 s and needs no editor work;
(c) it keeps every number tunable in one place while the game is still finding its shape.
Consequences: the result reads as *Mumbai-inspired* (sea face, creek, bazaar, slums, towers), not
as a replica. It is also flat-shaded primitives with no facades, textures or interiors.
Revisit at U8: if we want a specific real neighbourhood's feel, rebuild that 1 km² by hand from
our own reference photography and modular kits — never by importing a map dataset.

## D15 — City geometry is instanced meshes in 2 km chunks, not actors
One actor per building would mean ~42,000 actors, a huge level file and slow editor work.
Instead every box, tree, lamp and stall is an instance in an `UInstancedStaticMeshComponent`
keyed by (mesh, material, 2 km chunk, collision, shadow), giving 213 components for the whole city
and letting the renderer reject whole neighbourhoods. Only buildings and huts have collision.
Revisit when streaming lands: chunk size, LOD and HLOD policy are the knobs, not the architecture.

## D16 — Runtime streaming cells instead of World Partition / sublevels
The city is generated from a seed at BeginPlay, so there are no saved actors for World Partition to
stream: every building, tree and sign is one instance inside a component owned by a single actor.
Enabling WP would either put all of it in one cell (no benefit) or require a bake pipeline that
writes the generated city into partitioned actor cells at editor time — a large, unverifiable change
that also breaks the "change a district rectangle, rebuild in one second" workflow.
Instead the plan is split into `CellSizeM` (1 km) runtime cells: nearest cells within
`ApplyRadiusM` are uploaded under a per-frame budget, and every applied cell is assigned a distance
band that controls which LOD groups are visible and whether it casts shadows. That is the same
runtime behaviour WP would give us (cell-in, cell-out, distance culling) without a bake.
Consequence: the map remains one unpartitioned level; there is no HLOD generation and no
editor-side streaming preview.
Revisit if: the city ever becomes hand-authored/baked content that must ship as saved actor cells,
or if a 10 km view needs HLOD meshes we cannot generate ourselves. The migration is to bake the
plan into per-cell ISM actors and enable WP on a new map, keeping the plan builder as the source.

## D17 — Distance LOD is banded instance groups, not textured impostors
Every mesh in the city is a 100 cm engine primitive with a flat colour, so there is nothing to bake
into an impostor atlas and a flat-colour billboard would not reduce draw calls (the cost is
components/instances, not triangles). The LOD that actually pays here is dropping whole categories
with distance: street props, markings, footpaths and tree trunks at 1.5 km; tree canopies at 3.5 km;
roof/second volumes and building shadows at 7 km; then hiding the cell. Trees therefore LOD from
trunk+canopy to canopy-only to nothing, and buildings from full massing with shadows to silhouettes
without.
Revisit at U10/U8: with real facades and textures, a camera-facing impostor material plus a baked
atlas becomes worth it, and this band table is where it plugs in.

## D19 — Front-end art is AI-generated, project-owned, and imported by script
No art pipeline or artist exists, and scraped imagery is forbidden. So the four menu backgrounds are
AI-generated for this project, stored in `ArtSource/UI/` (outside `Content`, so the editor never imports
them by accident), imported to `/Game/UI/Art` by `Content/Python/import_ui_art.py`, and logged in
`docs/ASSET_LICENSES.md` as project-owned. Slate loads them by path and falls back to the flat backdrop
with a warning if one is missing, so a broken import cannot make the menu unreadable.
Revisit when a real art pass happens: the layout already treats the image as a per-screen backdrop, so
replacing the four files and re-running the script is the whole change.

## D20 — The gameplay HUD is one canvas pass, and player state lives in one component
The HUD (`AGTAIndiaGameHUD`, UI module) draws everything with `FCanvasTileItem`/line/triangle/text:
no WidgetBlueprints, no UMG data binding, no per-widget tick. Health, armour, wanted heat, five weapons,
ammo, reload and wheel state all live in one `UGTAIndiaPlayerStatusComponent` on the player so the HUD
reads a single object per frame. Core cannot depend on gameplay modules, so the game mode loads the pawn
and HUD classes by path from `UGTAIndiaGameplaySettings` and falls back to the base character and canvas
HUD if a module is missing.
Cost: fixed pixel layout (no 4K scaling yet), no animation, and one component doing three jobs.
Revisit at U12: split weapons out when enemies/pickups arrive, and migrate to Common UI when the HUD needs
animation or localisation.

## D21 — Traffic is kinematic road-span followers; the crowd is streamed around the player
A 10 km city cannot hold hundreds of Chaos vehicles or Mass crowds on this machine, and there is no
navmesh. Instead the city plan exposes its 364 straight road spans; `AGTAIndiaTrafficManager` keeps 36
primitive cars alive near the player, each following a span and asking for the next one that carries on
in the same direction, and NPCSpawner teleports its 56 people to new footpath anchors when they fall
behind. Both recycle by distance, so cost is bounded by what the player can see rather than by city size.
Cost: cars are boxes that do not avoid anything, and recycled people can pop into view at the edge of the
despawn ring. Revisit with Mass/ZoneGraph (U5) once traffic needs signals, lanes and reactions, and
instance the bodies before raising the counts.

## D18 — NPCs are procedural primitive assemblies placed from footpath anchors, not rigged actors
The project has no skeletal mesh, rig or animation asset (docs/ART_NEEDS.md), and buying or generating
one cannot be verified visually here. So `AGTAIndiaNpcCharacter` builds each person from 100 cm engine
primitives with hip/shoulder pivots and a procedural swing, and `AGTAIndiaNpcSpawner` places them on
`BuildPedestrianAnchors()` — deterministic footpath points from the same district table the city uses.
That gives correct-looking placement (pavements, not roads or sea) with no navmesh, no baked crowd
data and no third-party assets, and every look is a seeded set of colours from 23 flat materials.
Cost: ~20 components per person (each a draw call), no real animation, no avoidance, no schedules;
people walk a straight 24 m and reverse.
Revisit at U5/U8 when real characters exist: keep the spawner and anchors, replace the body with a
skeletal mesh + AnimBP, and move the crowd to Mass/ISM when the count grows past a few dozen.
