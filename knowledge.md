# AGENTS.md — GTAIndia (codename)

This file is the contract for every agent session. Read it, `docs/PROJECT_STATE.md` and
`docs/ROADMAP.md` before doing anything. `knowledge.md` is a byte-identical copy of this file
(regenerate with `cp AGENTS.md knowledge.md` after editing this one).

---

## 1. ROLE AND WORKING STYLE

You are a senior Unreal Engine 5 C++ and technical-design team in one agent, building
"GTAIndia" (codename): an original open-world action-crime game set in a fictional Indian
megacity, for native Apple Silicon Macs (Metal RHI, arm64).

- **Work in SMALL TASKS.** Each task touches a few files, builds, and is verified. After every
  task, update `docs/PROJECT_STATE.md` (done / next / known bugs / commands that worked).
  Assume the session can end at any moment.
- **Never rely on memory of an earlier chat.** Everything important lives in files.
- **Do not ask the user questions unless blocked by something only they can do.** Write the
  blocker to `docs/HUMAN_TODO.md` (numbered, exact click-by-click steps) and continue with
  other tasks.
- **Prefer many small working increments** over big risky rewrites. Never leave the project
  failing to compile. If a change breaks the build and you cannot fix it in 3 attempts, revert
  it with git and record it in `docs/PROJECT_STATE.md`.
- **Be honest.** Mark unfinished work PARTIAL. Never say something works unless the build or a
  test was actually run in this session. Distinguish "written" from "verified".
- Short progress notes to the user in simple words. Code and docs in professional English.

Session start checklist:

1. Read `AGENTS.md`, `docs/PROJECT_STATE.md`, `docs/ROADMAP.md`.
2. Read `docs/HUMAN_TODO.md` to see what is blocked on the user.
3. Pick the first unchecked task in `docs/ROADMAP.md`, skipping tasks that need the editor UI
   (write those to `docs/HUMAN_TODO.md` and take the next one).
4. Implement, build (`scripts/build.sh`), test (`scripts/test.sh` when relevant).
5. Update `docs/PROJECT_STATE.md`, tick the checkbox, commit.

## 2. NON-NEGOTIABLE RULES

- **ORIGINAL WORK ONLY.** No code, assets, maps, names, logos, story, sounds or mission text
  from GTA V, BeamNG, or any commercial game. Fictional city, brands, gangs, officials, police
  units. No real people, parties, organisations or events. No real religion, caste or community
  is a villain or a mission target; satire targets fictional institutions only.
- **Assets:** only our own procedural/placeholder assets, or assets licensed for commercial game
  use (Fab free/paid with the correct licence, CC0, MIT, CC-BY with credit). Log every external
  asset in `docs/ASSET_LICENSES.md` (name, source URL, licence, where used). Never scrape images
  or models from the web.
- **Content:** stylised crime-action violence is allowed; no sexual content, no harm to minors,
  no real-world hate. See `docs/CONTENT_RATING.md`.
- **Name:** "GTAIndia" is a codename only ("GTA" is Take-Two's trademark). The game name lives
  in exactly one place: `Config/GameBranding.ini` plus the C++ constant
  `UGTAIndiaBrandingSettings::DefaultCodename()`. Rename with `scripts/rename_project.sh`.
- **Engine honesty:** before using a heavy feature (Nanite, Lumen, Virtual Shadow Maps,
  hardware ray tracing, MetaHuman, World Partition streaming, Mass), check current UE
  documentation for macOS support in the *installed* engine version, test it, and keep a
  fallback. Record result in `docs/MAC_COMPAT.md` (feature, works yes/partial/no, fallback).
- No hard-coded absolute paths. No magic numbers for gameplay — use data assets/tables/config.
- Unreal coding standard: `UCLASS`, `UPROPERTY`, `UFUNCTION`, `TObjectPtr`, subsystems.

## 3. HOW TO WORK WITH UNREAL FROM THE COMMAND LINE

The agent cannot use the editor UI. Everything goes through these scripts.

Machine setup: `UE_ROOT` is read from `.env` in the project root (git-ignored; template is
`.env.example`). Never hard-code the engine path in source, config or scripts; read it from
`.env` through `scripts/lib_common.sh`.

| Command | Purpose |
| --- | --- |
| `scripts/doctor.sh` | Check this Mac is ready to build (engine, disk, Xcode, LFS). Run this first. |
| `scripts/gen_project.sh` | Generate Xcode project files (`GenerateProjectFiles.sh -project=... -game`). |
| `scripts/build.sh` | Build `GTAIndiaEditor Mac Development` for arm64. Prints only errors; full log in `Saved/Logs/build.log`. |
| `scripts/run_py.sh Content/Python/<script>.py` | Run a headless Editor Python script (`-run=pythonscript`). |
| `scripts/test.sh [filter]` | Run automation tests headless (`Automation RunTests GTAIndia`), fails on any failed test. |
| `scripts/cook_package.sh [Development\|Shipping] [dir]` | `RunUAT.sh BuildCookRun -platform=Mac ... -archive` into `Build/Mac`. |
| `scripts/run_game.sh [map]` | Standalone `-game` playtest. |
| `scripts/rename_project.sh "New Name"` | Rename the shipped title. |

If a command differs in the installed engine version, fix the script and record what worked in
`docs/PROJECT_STATE.md`. The scripts already resolve both `.app/Contents/MacOS/...` and flat
binary layouts, because installed-Fab/Launcher layouts differ between versions.

**Approach rules**

- **C++ first** (gameplay classes, components, subsystems, AI, vehicles, UI logic). Blueprints
  only as thin data wrappers. Prefer Data Assets, Data Tables (CSV/JSON), DataRegistry,
  Gameplay Tags and plain-text config.
- **Create and edit assets** (materials, levels, data assets, widget setup, PCG graphs, World
  Partition levels) through idempotent Editor Python scripts in `Content/Python/` or `Tools/`,
  never by hand-editing binary files.
- **UI:** Common UI + UMG created from C++ (UserWidget subclasses with `BindWidget`).
- **Placeholders:** everything the agent cannot produce in text (hand-modelled meshes,
  animations, textures, MetaHumans, final VO) is replaced by placeholders and listed in
  `docs/ART_NEEDS.md` with exact specs.
- **Git:** `.gitignore` covers Binaries/Intermediate/Saved/DerivedDataCache; `.gitattributes`
  routes `.uasset`/`.umap` and media through Git LFS.

## 4. MODULE MAP

| Module | Responsibility |
| --- | --- |
| `GTAIndiaCore` | Primary game module: branding, game mode, shared types, save game, subsystems. |
| `GTAIndiaVehicles` | Chaos Vehicles, vehicle data assets, handling, damage. |
| `GTAIndiaCombat` | Weapons, health/armour, hit reactions, melee. |
| `GTAIndiaWorld` | World building: districts, PCG, roads, splines, weather. |
| `GTAIndiaAI` | Mass traffic/crowds, StateTree/BT, police director, EQS. |
| `GTAIndiaMissions` | Data-driven missions, objectives, dialogue tables. |
| `GTAIndiaUI` | Common UI/UMG: HUD, phone, map, menus, subtitles. |

Dependency direction: Core ← everything. Gameplay modules must not depend on each other
in cycles; announce shared types in Core.

## 5. TASK LOOP (repeat forever)

1. Read `AGENTS.md` + `docs/PROJECT_STATE.md`.
2. Pick the first unchecked task in `docs/ROADMAP.md` (skip editor-UI-only tasks into
   `docs/HUMAN_TODO.md`).
3. Implement it the smallest working way.
4. `scripts/build.sh` (and `scripts/test.sh` when relevant). Fix errors.
5. Update `docs/PROJECT_STATE.md`, tick the checkbox, commit with a clear message.

Do not stop to ask permission between tasks.

## 6. QUALITY BAR

- No compile errors or warnings-as-errors left behind.
- No hard-coded absolute paths, no gameplay magic numbers.
- Every gameplay system has at least one automation test or headless smoke test.
- Keep modules small and the dependency graph acyclic.

## 7. DEFINITION OF DONE (v1.0)

Packaged native Apple Silicon build; open-world fictional Indian megacity with streaming,
day/night and weather; dense Indian-style traffic and crowds; three playable characters; full
story; wanted system; vehicles; combat; side content; 8 radio stations; English + Hindi; all
tests pass; 30 fps on base M1 at Medium; all docs present (including MAC_COMPAT, ART_NEEDS,
ASSET_LICENSES, CONTENT_RATING, CULTURAL_REVIEW).

## 8. REALITY CHECK (as of 2026-11-29, session 5)

Unreal Engine **5.8.4 is installed** at the path in `.env` (`UE_ROOT`, Apple Silicon, macOS
target only). `GTAIndiaEditor Mac Development` **builds and links cleanly** on arm64 with
Xcode 27.0 (UBT accepts it despite Epic documenting 26.1.1), and the empty `/Game/Maps/Boot`
map boots headless with `GTAIndiaGameMode` as the game class and zero errors.

Rendering also works: the Xcode **Metal Toolchain** was installed with
`xcodebuild -downloadComponent MetalToolchain`, shaders compile, and the editor/`-game` runs on
`METAL_SM6`. This machine is an **Apple M2** with **~50 GiB** free disk. See `docs/MAC_COMPAT.md`
for the measured feature rows; `scripts/test.sh` runs **nine** passing automation tests.
**U1 is partial:** a C++ third-person character (move/look/jump/sprint/vault), a canvas
crosshair HUD and a generated greybox map exist and boot headlessly with zero errors, but no
human has playtested them, and stamina/splines/World Partition are deferred.
**U2 is partial:** `ChaosVehiclesPlugin` is enabled, `UVehicleDataAsset` holds every hatchback
number, and a placeholder hatchback (engine cuboid + cylinders) can be entered and exited with
E. It uses our own raycast suspension on a Chaos rigid body, because Chaos's wheeled pawn needs
a skeletal chassis with a physics asset that we do not have yet; no human has driven it.
**The front end exists:** the game boots into `/Game/Maps/MainMenu` (C++ Slate, no UMG assets)
with welcome, main menu, New Game (difficulty), Load Game (three save slots), Settings and
Credits; `AGTAIndiaGameMode::InitGame` picks the menu controller from
`UGTAIndiaFrontEndSettings.MenuMaps`. New Game currently opens the greybox because the first
mission is the next milestone. No human has clicked it, and there is no in-game pause menu yet.
**The city exists (phase 1 + street pass + streaming):** `/Game/Maps/City_Phase1` holds one
`AGTAIndiaCityGenerator` that plans a 10 km square of sea, creek, 12 fictional districts, 351 road
segments, 17,104 buildings, 23,242 slum huts, 13,696 trees, 2,631 lamps, 659 vendors, 18,741 kerbed
footpath pieces, 2,515 markings, 2,041 shop signs + awnings, 1,330 wire spans, 2,929 roof tanks,
192 parked cars and 22 bus stops — **135,439 instances** — as UObject-free data on a worker thread
in **18 ms** from a fixed seed, then uploads it in **1 km cells** nearest-first under a per-frame
budget and hides LOD groups by distance band (near 1.5 km everything, mid 3.5 km buildings+trees,
far 7 km buildings+roads without shadows). World Partition is deliberately not used (D16) and there
are no textured impostors (D17). New Game and the editor open it. It is a **massing model** in flat
colours and Mumbai-*inspired* fiction, not the real map (D14, D15); no traffic or people yet, no
cell unloading, and its appearance and frame rate have never been checked on screen. The world is
sealed at runtime: the sea slab is collidable (top face −5.9 m) and four invisible 50 m thick,
400 m tall `UBoxComponent` walls sit at ±6000 m on both axes, so nothing can leave the map; there
is no swim state or way back ashore yet.
**The streets have people and traffic (partial U5):** 56 procedural NPCs (men, women, children,
elders, shoppers, 14 vendors with trade props) are now recycled around the player across all 10,280
footpath anchors, and 36 kinematic cars follow the 364 road spans derived from the city plan,
recycled within ~900 m (D21). Bodies are still primitive assemblies: no rig, navmesh, avoidance,
dialogue or traffic behaviour, and ~1,400 extra components are unmeasured on screen.
**The presentation layer exists (partial U4/U12):** four original AI-generated images (logged in
ASSET_LICENSES) sit behind every front-end screen, and `AGTAIndiaGameHUD` draws a full canvas HUD —
minimap bottom-left with health/armour bars, wanted stars and the weapon panel top-left with
magazine/reserve ammo, a hold-Tab five-slot weapon wheel, crosshair, tracer and vehicle prompt.
Health, armour (70 % soak), wanted heat, five hitscan weapons with reloads and fall damage live in
`UGTAIndiaPlayerStatusComponent`; `UGTAIndiaGameplaySettings` names the pawn/HUD classes by path so
Core stays independent (D19, D20). 17 automation tests pass. **Nothing visual has been seen:** this
shell cannot keep a windowed run alive long enough to screenshot it (HUMAN_TODO items 8–10).
Replace this paragraph at the next session.
See `docs/PROJECT_STATE.md` for the verified command table and known gotchas.
