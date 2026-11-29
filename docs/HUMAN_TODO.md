# HUMAN_TODO

Things only the user can do, numbered, in priority order. The agent continues with other work
while any of these are open. Tick and date when done.

---

## 1. [DONE 2026-11-29 — now only a low-priority disk warning] Install Unreal Engine 5.8

> **Status:** engine **5.8.4 installed** and building. Kept for the record and for the
disk-space note at the end: 55 GiB free is enough for code builds today, but a full packaged
> cook has not been run. If cooking fails on disk space, free ~40 GB more.

**Why:** `/Users/Shared/Epic Games/UE_5.8` currently contains only Epic Launcher cache
(`.egstore/`, 21 GB) and no `Engine/` folder. `LauncherInstalled.dat` lists zero installations.
Nothing can compile, cook or run until this is fixed.

**Free disk space first — this is likely why the install stopped:** you have **15 GiB** free
(measured with `scripts/doctor.sh`). UE 5.8 with the Mac target plus project build output and
derived data needs roughly **80–100 GiB** free to work comfortably.

1. Open **Finder → Go → Home**, then delete/move large unneeded files, or attach an external SSD.
2. Re-check with Terminal: `./scripts/doctor.sh`. The "Disk space" line should read `[ OK ] free: 100 GiB` or more.
3. Open **Epic Games Launcher** (`/Applications/Epic Games Launcher.app`).
4. Sign in with the Epic account that owns Unreal Engine.
5. Left sidebar → **Unreal Engine** → **Library** tab.
6. Click the **+** next to **ENGINE VERSIONS** → choose **5.8.x** → **Install**.
7. In the install dialog set **Install Location** to `/Users/Shared/Epic Games/UE_5.8`.
8. Click **Options** and uncheck every target platform except **macOS** (keeps the install
   ~40 GB smaller). Keep **Starter Content** unchecked; we generate our own.
9. Click **Install** and wait (hours). It is normal for the folder to show only `.egstore`
   until the download finishes.
10. When it finishes, verify in Terminal:
    ```bash
    ls "/Users/Shared/Epic Games/UE_5.8/Engine/Binaries/Mac" | head
    ```
    You should see `UnrealEditor.app`. If you only see `.egstore`, the install did not complete.
11. Tell the agent "engine installed" — it will run `scripts/gen_project.sh` and
    `scripts/build.sh`.
12. If you installed to a different path, edit `.env` (project root) and set `UE_ROOT="…"`.

## 2. [RESOLVED 2026-11-29] Xcode version

> **Status:** Xcode 27.0 built the whole editor with zero warnings; Epic's documented 26.1.1 is
> not required here. One extra step was needed and the agent did it:
> `xcodebuild -downloadComponent MetalToolchain` (838.9 MB) — without it *nothing renders*
> (`cannot execute tool 'metal'`). If you ever reset Xcode, re-run that command.

**Why:** Epic's UE 5.8 macOS requirements list **Xcode 26.0 minimum, 26.1.1 recommended**, and
state that **Xcode 26.4 is not compatible**. This Mac has **Xcode 27.0** (`xcodebuild -version`),
which Epic has not validated.

1. First try building anyway (item 1 done, then `scripts/build.sh`). Many versions work despite
   the docs.
2. If UBT fails with an unsupported-SDK or toolchain error, install Xcode 26.1.1 from
   **developer.apple.com/download/all** (Apple ID required), then either:
   - `sudo xcode-select -s /Applications/Xcode_26.1.1.app` (asks for your password), or
   - keep 27.0 as the default and let the agent add `-BuildSettingsVersion` overrides.
3. Re-run `scripts/build.sh` and paste the first 30 lines of `Saved/Logs/build.log` if it fails.

## 6. [Now — U2] Playtest the car (5 minutes)

**Why:** the hatchback's handling, chase camera and enter/exit placement were never seen on a
screen; only a headless boot was checked. Your feedback sets the tuning numbers.

1. In Terminal, from the project folder: `scripts/run_game.sh` — a window opens on the greybox street.
2. Walk forward with **W** until the yellow `[E] Enter hatchback` prompt appears under the crosshair.
3. Press **E**. The camera should jump behind the car. Press **E** again to step out.
4. Get back in and drive: **W** to accelerate, **A/D** to steer, **Space** to brake, **LeftShift** for handbrake.
5. Note anything wrong — car too slow/too fast, steering twitchy, body rolling, camera too low or
   clipping, wheels floating or sunk, exiting inside a wall — and send it in one message.
6. If the game will not start, copy the last 30 lines of `Saved/Logs/game.log`.

## 7. [Now — front end] Click through the menus (5 minutes)

**Why:** the welcome screen, menu pages and their layout were only checked headlessly (the widget
builds and attaches). Nobody has seen them or pressed a button.

1. In Terminal, from the project folder: `scripts/run_game.sh` (no map argument).
2. A dark screen should say **Welcome to the city** with a wide amber button; press any key or click it.
3. The main menu should appear with the game title on the left. Open each page once:
   **New Game**, **Load Game**, **Settings**, **Credits**. Use **ESC** to go back.
4. In **Settings**, move the sensitivity and render-scale sliders, toggle VSync and the crosshair,
   press **Apply and save**, then quit and relaunch to check they were kept.
5. From **New Game**, pick a difficulty, press **Begin chapter** — the city should load.
   Quit, relaunch, and check **Continue** and **Load Game** list that slot.
6. Report anything wrong: text cut off, unreadable contrast, misaligned panels, a button that does
   nothing, mouse clicks not landing. A screenshot helps if you can take one.

## 8. [Now — city] Look at the city and report frame rate (10 minutes)

**Why:** the 10 km city was only built headlessly (`-nullrhi`), which proves the counts and that
nothing errors, but renders no frames. Nobody has seen it or measured its speed.

1. In Terminal, from the project folder: `scripts/run_game.sh /Game/Maps/City_Phase1`.
2. The city streams in over the first second or so; you should end up standing on a main road in the
   old bazaar, facing north, with buildings on both sides and trees and lamp posts along the street.
3. Walk and look around for a minute. Then press **`** (tilde) and type `stat fps`, Enter, to see
   the frame rate; also try `stat unit` and note frame time, game and draw-call numbers.
   The city plans in ~20 ms on a background thread and then streams in over about a second, so the
   first second is expected to pop in; a stall at that point would be a bug.
4. Look for: kerbs and footpaths, dashed centre lines, shop signs and awnings, wires between the
   lamp posts, black water tanks on roofs, parked cars, bus stops, the bridge over the creek, the
   slums (tin huts), the wooded district to the north-east, the sea to the west — and anything that
   floats, sinks or sits in the middle of a road.
5. Turn around at the spawn and look at the **people**: 48 of them should be on the pavements — men,
   women, children, elders, plus a dhobi with an ironing board, a milkman with hanging cans, a
   newspaper man, a chai stall and a vegetable cart. Check proportions (heads, height, feet on the
   ground), the walk cycle (legs scissoring oddly?) and whether anyone stands in a wall or the road.
6. Report in one message: frame rate, anything visually broken, and whether the scale feels like a
   real city (doors/storey heights too big or small, streets too wide or narrow).
7. Walk a few blocks away, then turn around and look back across the city: detail close to you
   should be full, distant blocks should lose signs, trees and shadows. Note whether that fade is
   visible as popping or looks acceptable.
8. If it will not start or is unplayably slow, copy the last 30 lines of `Saved/Logs/game.log`.

## 3. [Later — U16] Apple Developer ID for signing and notarisation
Needed only at packaging time. Have your Team ID ready and an app-specific password stored
outside the repo. Scripts will read `DEVELOPER_ID` and `NOTARY_PROFILE` from `.env`.

## 4. [Later — U11] Music licensing or original composition
8 fictional radio stations need music that is original or licensed for commercial use. Options:
commission original tracks, or CC0/CC-BY library music (logged in `ASSET_LICENSES.md` with
attribution). Do not add film songs.

## 5. [Later — U15] Voice acting
Final dialogue needs Indian voice actors with written consent and a contract. TTS placeholders
are used until then. Never clone a real person's voice.

## 9. Look at the new menus (session 10)

1. Run `bash scripts/run_game.sh /Game/Maps/MainMenu` (or launch the packaged game).
2. The welcome screen should show a dusk city skyline behind the title. Press any key.
3. Main Menu / New Game / Load Game / Settings should each show their own artwork (night street,
   aerial city, garage) dimmed behind the panels. Check the text is readable over the bright sky.
4. Tell me if any screen is too dark, too busy, or if the image is stretched oddly.

## 10. Look at the HUD and the weapon wheel (session 10)

1. Run `bash scripts/run_game.sh /Game/Maps/City_Phase1`.
2. Bottom left: minimap with roads and a district name, health and armour bars beside it.
   Top left: wanted stars, weapon name, magazine / reserve ammo. Bottom right: control hints.
3. Left-click to fire (wanted stars should appear), R to reload, mouse wheel to switch weapon.
4. **Hold Tab**: a five-slot wheel should open; move the mouse to pick a slot, release Tab to equip.
5. Type `stat unit` and send me the Frame/Game/Draw numbers - 56 people and 36 cars were added and
   the draw cost is not measured yet.
6. Walk a few hundred metres and check that people and cars keep appearing around you (they are
   recycled by distance, so a person or car may pop in at the edge of the ring).

## 11. Known visual issue to fix (materials)

The log repeats `Material ... missing usage flag InstancedStaticMeshes! Default Material will be
used in game.` for the city materials, which means instanced city pieces may render grey. Re-saving
the materials (open one in the editor, tick "Used with Instanced Static Meshes" in Usage Flags, save
all) fixes it; tell me if the city looks flat grey and I will script it instead.

## 12. Watch the New Game opening (sessions 11–12, 5 minutes)

1. Run `bash scripts/run_game.sh /Game/Maps/City_Phase1` (or launch the editor, open
   `/Game/Maps/City_Phase1` and press Play).
2. The camera starts high over the street: a police SUV with a red/blue roof beacon brakes in.
   Rambo should be lying on the road in front of it.
3. Rear doors open, two constables drag him out and throw him down, then climb back in.
4. The inspector leans in, spits, and says **"Gandi naali ka keeda saala."** — the car then drives off.
5. Rambo gets up, kneels at the tap and washes his face in the bucket; input arrives at about 38 s.
6. Tell me anything that reads wrong: is the car recognisable as a Bolero-class SUV, are the bodies
   the right size next to it, is the street readable, is the spit visible, does the camera ever clip
   into a wall or the car, and does the final shot leave you facing something sensible?
7. Session 12 put the occupants in the car: the glass is now a dark smoky tint and the four officers
   sit on seats with a seated pose. Check the arrival and departure shots specifically — can you see
   the driver, the inspector and both constables through the glass, do any heads or caps clip the
   roof, does anyone float above the seat or sink into it, and is the tint too dark to read them?

## 13. Listen to the New Game opening (session 13, 3 minutes, speakers on)

The scene now has sound, and I have never heard it: this shell has no audio output and windowed runs
die here. I only know each cue fired on its beat, from the log.

1. Turn the volume to a comfortable level, then run `bash scripts/run_game.sh /Game/Maps/City_Phase1`
   (or open the map in the editor and press Play).
2. **Arrival:** a siren should wind down as the SUV brakes, with a diesel idle underneath it. Ask
   yourself: is the siren too loud or too quiet next to the engine, and does it sound like a siren at
   all rather than a whistle or a hum?
3. **Doors and scuffle:** rear doors open, then a grab-and-shove, then the thud when Rambo lands.
   Is each one audible over the idle, and is the thud on the right beat (when he hits the road, not
   before)?
4. **The line:** the inspector spits — a short wet sound — then the door slams and the engine pulls
   away with the siren coming back up.
5. **Footsteps:** listen to the walk to the bucket and the walk back. Steps should land with the
   movement and change slightly each time; if they sound like a machine gun or are silent, say so.
6. **The wash:** one splash when he reaches into the bucket, not a continuous water loop.
7. Report in one message: what is too loud, too quiet, missing, mistimed or unconvincing. Balance
   numbers are in `GTAIndiaOpeningSequence.cpp` (`SirenVolume`, `EngineVolume`, per-cue `Volume`), so a
   note like "siren half as loud" is enough for me to fix it.
