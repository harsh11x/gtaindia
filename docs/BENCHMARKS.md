# BENCHMARKS

Performance evidence only. Numbers must come from a real run on the target machine — never
estimates. Method and capture command recorded with every row.

## Target machine (baseline)

| Item | Value |
| --- | --- |
| Chip | Apple M1 (base, 8 GB) — target baseline; this dev Mac's exact chip to be recorded on first measurement |
| OS | macOS 27.2.1 |
| Engine | UE 5.8 |
| Resolution / preset | 1920×1080 (or native), Medium scalability |
| Frame target | 30 fps sustained in district 1 |
| Memory budget | process working set ≤ 5.5 GB (leaves headroom on 8 GB) |

Record the real chip once with: `sysctl -n machdep.cpu.brand_string; system_profiler SPHardwareDataType | head -12`

## Measurements

| Date | Milestone | Scene | Preset | Avg fps | 1% low | Mem (GB) | Notes / command |
| --- | --- | --- | --- | --- | --- | --- | --- |
| — | — | — | — | — | — | — | No measurements yet (no engine installed) |

## How to capture

1. Run standalone: `scripts/run_game.sh /Game/Maps/<Map>`
2. In console (`~`): `stat unit`, `stat fps`, `stat memory`, `stat streaming`.
3. For a profile: launch with `-trace=cpu,gpu,frame,bookmark` and open the `.utrace` in Unreal
   Insights (`$UE_ROOT/Engine/Binaries/Mac/UnrealInsights.app`).
4. Record: scene, preset, average fps, 1% low, peak memory, and the exact command.
5. For headless comparisons also log `-benchmark -fpschart` output and attach the path.
