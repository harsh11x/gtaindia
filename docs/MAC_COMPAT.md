# MAC_COMPAT

Feature support on this Mac (Apple Silicon arm64, macOS 27.2.1, Xcode 27.0, 8–16 GB class
memory). Column **Works** must only be filled from a test we actually ran; "unverified" means
nobody has run it yet.

Engine: Unreal Engine **5.8.4** installed at `/Users/Shared/Epic Games/UE_5.8` (macOS target
only). Machine: **Apple M2**, macOS 27.2.1, Xcode 27.0, 838.9 MB Metal Toolchain installed
2026-11-29. Rows marked `unverified` mean no content-level test has been run yet (the feature
needs real assets, a level or a packaged build), not that the engine lacks support.

## Reference facts (from Epic documentation, not local tests)

| Fact | Source |
| --- | --- |
| UE 5.8 macOS: minimum Sonoma 14.5 to run the editor; M1/M2 minimum, M3 recommended; 16 GB min, 32 GB recommended | dev.epicgames.com UE 5.8 "macOS Development Requirements" |
| UE 5.8: Xcode 26.0 minimum, 26.1.1 recommended; **Xcode 26.4 is not compatible** | same page |
| UE 5.8 drops rendering support on Intel-based Macs (Apple Silicon only for rendering) | UE 5.8 release coverage |
| Metal RHI gained Shader Model 6 (SM6), which enables Nanite on M2 and newer; SM6 requires macOS 15+ | Epic tech blog, "Bringing UE on macOS up to feature parity", Jan 2025 |

## Feature matrix

| Feature | Works | Fallback used | Notes |
| --- | --- | --- | --- |
| Metal RHI, arm64 editor + game | **yes (2026-11-29)** | — | `-game` boot on `/Game/Maps/Boot`: window created, shaders compiled, log `shaderplatform=METAL_SM6`, exit 0, no errors. |
| Shader Model 6 | **yes (2026-11-29)** | SF_METAL_SM5 | `TargetedRHIs=SF_METAL_SM6` in `DefaultEngine.ini` is **accepted** on 5.8.4/M2; `rhifeaturelevel="SM6"` in the log. Was the previously-flagged unverified guess — now confirmed. |
| Nanite | unverified | Standard static meshes + LODs | U8 decision point (district 1). |
| Lumen (GI + reflections) | unverified | Baked/static lighting + SSAO/SSR | U10 decision point. M1 software-RT performance unknown. |
| Virtual Shadow Maps | unverified | Cascaded shadow maps | U10. |
| Hardware ray tracing | unverified | Software RT / off | Metal RT bug fixes appear in 5.8 notes, but M1 support must be measured. |
| World Partition streaming | unverified | Sublevels | U1 greybox uses it at small scale; U8 at 1 km². |
| HLOD | unverified | Distance-based culling | U8. |
| PCG framework | unverified | Python-placed ISM clutter | U8. |
| Mass / MassAI / ZoneGraph crowds | unverified | Instanced meshes + simple pawns | U5. Dense crowds are the biggest Mac risk. |
| C++ Slate UI in a game module (`SCompoundWidget` front end) | **yes (2026-11-29)** | — | `/Game/Maps/MainMenu` boots headless, the menu controller attaches the widget to the viewport and logs `front end ready` with zero errors. Font rendering uses the engine's default Roboto composite font. Not yet inspected on screen. |
| Chaos Vehicles plugin (`ChaosVehiclesPlugin`, runtime module `ChaosVehicles`) | **yes (2026-11-29)** | — | Plugin name confirmed in 5.8.4 at `Engine/Plugins/Experimental/ChaosVehiclesPlugin` (not `ChaosVehicles`); enabled in `GTAIndia.uproject`. The editor mounts it (`LogPluginManager: Mounting Engine plugin ChaosVehiclesPlugin`) and the project builds and boots with it enabled. Physics itself is stock Chaos, already proven by the falling/settling hatchback. |
| Chaos wheeled pawn (`AWheeledVehiclePawn` / `UChaosWheeledVehicleMovementComponent`) | unverified | Our own raycast vehicle: `UGTAIndiaWheeledMovementComponent` on a Chaos rigid body | Engine source shows the Chaos wheeled pawn's root is a `USkeletalMeshComponent` whose body instance and physics asset it simulates; it needs an imported skeletal chassis with wheel bones (see `docs/ART_NEEDS.md`). Not attempted: the placeholder hatchback uses a cuboid static chassis instead. |
| Instanced static meshes at city scale (135,439 planned instances in 1,129 ISM components), streamed at BeginPlay | **yes, headless (2026-11-29)** | raise `CellSizeM`, merge LOD groups, reduce detail | A 70 s `-game -nullrhi` run of `/Game/Maps/City_Phase1` planned 135,439 instances (17,104 buildings, 23,242 huts, 13,696 trees, 18,741 footpath pieces, 2,929 tanks, 2,515 markings, 2,041 signs + awnings, 1,330 wires, 192 cars, 22 bus stops) into 63 cells, applied all 63 cells in ~0.9 s, zero errors. `-nullrhi` builds no frames, so **render cost and frame rate are unverified**; 1,129 components is a real draw-call risk to measure with `stat unit` (HUMAN_TODO item 8). |
| Worker-thread city planning (`Async(EAsyncExecution::ThreadPool)`) | **yes, headless (2026-11-29)** | `bAsyncGeneration=false` builds on the game thread | The plan contains no UObjects and took **18 ms** on the worker versus 1.46 s synchronously; the log reports "on a worker thread". Not yet proven under a heavy editor load, and the result was only consumed on this machine. |
| Distance-band cell culling (per-cell LOD groups + shadow toggle) | **yes, headless (2026-11-29)** | hide far cells entirely | The stream log reported bands `near 8 / mid 27 / far 28 / off 0` at the spawn point with the camera at the bazaar; visibility logic ran without errors. **Visual result and GPU saving unverified** because no frames are drawn headless. |
| 10 km × 10 km procedural city (land, sea, roads, districts) | **yes, headless (2026-11-29)** | shrink `CitySizeM` / district table | Generation and instancing verified headlessly only. No streaming, LOD or HLOD yet, so this is not evidence of playable performance at distance. |
| 48 procedural NPC actors (~20 primitive mesh parts each) spawned at BeginPlay | **yes, headless (2026-11-29)** | fewer NPCs, or an instanced crowd per body part | Boot log reports `48 people (14 vendors)` from 212 footpath anchors with zero errors and all character materials resolved. That is roughly **1,000 extra draw calls** on top of the city's 1,129 components, so the render cost is a real risk and is **unverified** — `stat unit` on screen is HUMAN_TODO item 8. |
| Pose Search / Motion Matching | unverified | Animation Blueprint state machine | U1/U4. |
| MetaSounds | unverified | Sound Cues | U2/U11. |
| Common UI | unverified | Plain UMG | U1/U12. |
| Noto font complex-script shaping (Devanagari) | unverified | English-only UI temporarily | U12 test widget with Devanagari, Tamil, Bengali strings. |
| Niagara (rain, glass) | unverified | Cascade | U7/U10. |

## Toolchain risks

- Xcode 27.0 (build 27A266a) vs Epic's documented 26.1.1: **UBT accepted it**, compiled all
  modules and linked the editor with zero warnings (2026-11-29). No toolchain override needed.
- Metal Toolchain was **not** shipped with this Xcode (`cannot execute tool 'metal'`); fixed
  with `xcodebuild -downloadComponent MetalToolchain` (838.9 MB). Any fresh Mac needs this step
  before anything renders.
- Disk: 55 GiB free — fine for code builds and the DDC so far; a full cook/package pass has not
  been run yet, so this is still the open risk (HUMAN_TODO item 1).

## How to record a result

1. Run the test in the milestone that introduces the feature.
2. Fill `Works` with `yes` / `partial` / `no` and the date, e.g. `yes (2026-12-02)`.
3. Name the exact fallback that is wired in code/config, not a hypothetical one.
4. Log measured cost in `docs/BENCHMARKS.md`.

## Session 10 additions

| Feature | Works | Fallback | Notes |
| --- | --- | --- | --- |
| Windowed `-game` with Metal for automated screenshots from the agent shell | **no** | headless `-nullrhi` verification; human playtest | The process receives `Mac GracefulTerminationHandler` within ~4 s, before the 3 s `HighResShot` fires. This is an environment limitation, not a rendering verdict - the same build renders materials and fonts in the log. |
| Canvas HUD (`FCanvasTileItem` / lines / triangles / text) in the UI module | **yes, compiles and the class is instantiated** | Slate/UMG HUD | `AGTAIndiaGameHUD` loaded at InitGame; drawing itself is unverified (no frame captured). |
| Slate front end with imported texture brushes | **yes** | flat backdrop if the texture is missing | Menu run logged 0 "menu art not found" warnings for the four textures. |
| 36 kinematic traffic actors + 56 procedural NPC actors | **yes, headless** | fewer actors | Traffic reached 30/36 cars with a car observed moving 144 m; NPCs 56. Draw cost unmeasured. |
