# ART_NEEDS

Everything the agent cannot produce in text. Each entry: what it is, exact spec, where it goes,
and the placeholder in use today. Replace placeholders without touching gameplay code.

## Characters

| Asset | Spec | Placeholder now | Needed by |
| --- | --- | --- | --- |
| Player character mesh (3 protagonists) | Humanoid, 1.8 m, Mannequin-compatible skeleton, 4 LODs, modular clothing (kurta, shirt, saree-blouse, uniform) | Engine Mannequin | U15 (rig U1) |
| Pedestrian crowd set | 12 body types × 8 outfits, mix of skin tones/ages/regional looks, cloth sim on saree/dupatta | Mannequin + colour variants | U5 |
| Police officer set | Khaki uniform, cap, reflective vest variant, lathi, holster | Mannequin | U6 |

## Vehicles (all fictional brands)

| Asset | Spec | Placeholder now | Needed by |
| --- | --- | --- | --- |
| Hatchback (RHD) | ~4.1 m, 4 wheels, separate doors/bumpers/mirrors, damage morphs, interior with RHD dash. **Must be a skeletal mesh with a physics asset and one chassis body plus wheel bones** so `UChaosWheeledVehicleMovementComponent` can drive it | Cuboid body + 4 cylinders, our own raycast suspension (no skeletal chassis) | U2 |
| Auto-rickshaw (3-wheeler) | ~2.6 m, canopy, open sides, 3 wheels | Scaled box + wheels | U3 |
| Commuter motorbike | ~2.0 m, rider pose, 2 wheels | Box + 2 wheels | U3 |
| Truck with truck-art | ~9 m, painted panels, tassels, mirrors | Box | U7/U13 |
| Bus (city, double-decker, school) | 10–12 m, liveries | Box | U5/U13 |

## Environment kits

| Asset | Spec | Placeholder now | Needed by |
| --- | --- | --- | --- |
| Modular old-city facade kit | 4 m grid, jaali windows, balconies, shop fronts, signage planes | Grey boxes | U8 |
| Slum/chawl kit | Tin roofs, tarpaulin, shared corridors | Grey boxes | U8 |
| Street clutter | Handcart, fruit cart, chai stall, scooters, wire tangles, hoardings, shrines (generic) | Cubes/cylinders via PCG | U8 |
| Road furniture | Speed breakers (painted/unpainted), dividers, bus shelter, signal with countdown, foot-over-bridge, level crossing | Spline meshes from Python | U1/U8 |

## Animation

| Asset | Spec | Placeholder now | Needed by |
| --- | --- | --- | --- |
| Locomotion set | Idle/walk/jog/sprint, 8-way, Mannequin | Engine mannequin anims | U1 |
| Vault/climb | 3 heights, 2 speeds | Procedural root motion stub | U1 |
| Combat set | Pistol/rifle aim+fire, melee swing, hit reactions, deaths | Engine placeholder | U4 |
| Vehicle entry/exit | 2 door types, bike mount | Teleport stub | U2/U3 |
| Crowd idles | Bargaining, phone use, staring, head wobble | Mannequin idle | U5 |

## Audio

| Asset | Spec | Placeholder now | Needed by |
| --- | --- | --- | --- |
| Engine loops per vehicle class | RPM-driven MetaSound source loops, 4 classes | Synth tone | U2 |
| Horn library | 6 categories: single-tone, dual-tone, air horn, musical, auto, truck | Synth beep | U2 |
| Street ambience beds | Per district, 24 h variants, loops | Silence | U11 |
| Radio music | 8 stations, original or licensed, no film songs | Silence | U11 |
| Dialogue | Hindi + English + regional barks, thousands of lines | TTS placeholder | U9/U11 |

## UI

| Asset | Spec | Placeholder now | Needed by |
| --- | --- | --- | --- |
| Noto font family (OFL) | Devanagari, Tamil, Bengali, Gurmukhi, Gujarati, Telugu, Kannada, Malayalam + Latin | Engine Roboto | U12 |
| Fictional brand logos | Kirana, chai, telecom, ride-hailing, delivery app | Text-only | U8/U12 |

## Session 10 — front-end key art (temporary, project-owned)

Four 1392x752 images generated for this project, stored in `ArtSource/UI/`, imported by
`Content/Python/import_ui_art.py` to `/Game/UI/Art`:

| Asset | Used for | Wanted final art |
| --- | --- | --- |
| `T_MenuMain` | Welcome, main menu, credits | Rooftop view over the fictional city at dusk; warm sodium + neon, monsoon clouds. Same framing, higher resolution and a real title lockup. |
| `T_MenuNewGame` | New Game | Rain-soaked night street with a chai stall and a taxi; mood for chapter 1. |
| `T_MenuLoad` | Load Game | Aerial golden-hour view with the creek and the sea link. |
| `T_MenuSettings` | Settings | Night garage with the chapter-1 hatchback under one lamp. |

These are placeholders for a real art pass: the layout treats each as a full-screen backdrop with a
dark scrim, so replacing the four JPEGs and re-running the import script is the whole change.
