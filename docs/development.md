# Development map

## Start here

Use this checkout as the source for the current release. `release/` contains
packaged binaries; the local delivery folder is `D:\MyGames\StarSwarm\release`.
Build folders, `visual-checks/`, and startup caches are generated output. Avoid
reading them during source discovery; use `rg` with a specific module or directory.

| Change | Owning files |
|---|---|
| Runtime startup, lifecycle, frame loop | `Code/main.cpp` |
| Screenshot fixtures, scripted input, timing reports | `Code/selftest.h`, `Code/selftest.cpp` |
| Shared state, constants, entity types, Game declarations | `Code/game.h` |
| Frame update and particle emission | `Code/game_update.cpp` |
| Weapon rules, collisions, chain paths, laser contact | `Code/game_weapons.cpp` |
| Projectile effects and impact coronas | `Code/weapon_fx.h`, called by `Code/game_draw.cpp` |
| Main draw order, world view, particles | `Code/game_draw.cpp` |
| Shared panels, shield mesh, nebula transform, presentation primitives | `Code/visual_fx.h` |
| Burst-light selection and desktop/GLES shader | `Code/burst_lighting.h` |
| Player, thrusters, muzzle effects, hyperspace | `Code/game_ship.cpp` |
| Enemy movement, explosions, player damage | `Code/game_enemies.cpp` |
| Capital ship attacks and runtime drawing | `Code/game_boss.cpp` |
| Procedural hull materials, player/boss sprites | `Code/sprites.h` |
| Creature generation and animation frames | `Code/monsters.h` |
| Meteor atlases and runtime meteor fields | `Code/meteor3d.h`, `Code/game_meteors.cpp` |
| HUD, menus, title | `Code/game_hud.cpp`, `Code/game_menus.cpp`, `Code/game_title.cpp` |
| Stages, saves, audio | `Code/game_stage.cpp`, `Code/game_save.cpp`, `Code/game_audio.cpp` |
| Build wiring and Android packaging | `Code/CMakeLists.txt`, `Code/android/build-apk.ps1` |
| Asset, collision-mask and lighting review | `Code/tools/fleet-preview.cpp` |

## Boundaries to preserve

The procedural art headers generate assets at startup. `main.cpp` owns cache
loading, worker threads and uploads; GPU work stays on the main thread. CMake
fingerprints generator sources into `contenthash.h`. Add new generator dependencies
to `CONTENT_SOURCES` when they affect cached art/audio. Runtime weapon effects do
not need cache invalidation.

`Game` owns simulation state. Presentation helpers in `visual_fx.h` and
`weapon_fx.h` currently expect `game.h` first; weapon helpers draw inside the
caller's additive pass. Restore blend/shader state after drawing. Burst lighting
supports GLSL 330 and GLES 300 and must preserve sprite alpha and HUD colors.
Visual helpers must not call gameplay RNG or change collision geometry.

`SelfTest` is inactive for normal launches and bot runs. Setup follows loading;
scripted input precedes update; timings end after draw and before screenshot
readback. Profiling rebuilds stars and title swarms after loading so variable
loading duration cannot shift the simulation RNG through star wrapping. Keep the
first 30 profiling frames excluded. Bot logic remains behind
`STARSWARM_BOT`; graphics fixtures belong in `selftest.cpp`.

## Build and check

General build commands and dependencies are in `Code/README.md`. On this Windows
machine the existing Ninja cache uses MSVC 14.50: enter the Visual Studio developer
environment with `VsDevCmd.bat -arch=x64 -host_arch=x64 -vcvars_ver=14.50`, then run
`cmake --build Code/build-ninja -j 4` from the checkout. A different compiler needs
a separate build directory. Do not erase a working cache to change toolchains.

From the checkout, after building:

```powershell
.\Code\tools\check-preview.ps1
.\Code\tools\check-preview.ps1 -Scene 1,boss,break -Weapon 4 -Level 3 -Frames 240
```

The script creates a unique run directory under `visual-checks/smoke`, isolates
saves, restores environment variables and checks exit codes, screenshots, logs
and profile CSVs. It uses a seeded 60 Hz simulation. Inspect the screenshots for
visual tasks. Use `-Exe` to check another build, such as a pre-change baseline.
Normal interactive play still needs manual review for controls and lifecycle.

Direct harness: `starswarm.exe --selftest <frames> <scene> [boss-hp-cap]`.
Scenes: stage number, `boss`, `title`, `medals`, `dialog`, `summary`, `victory`,
`gameover`, `break`, `lighting`. Output names are `selftest.png` and, with
`SS_PROFILE=1`, `frame-profile.csv`, in the process working directory.

| Environment variable | Purpose (selftest unless stated) |
|---|---|
| `SS_PROFILE` | Uncapped fixed-step run, seed 7, timing CSV |
| `SS_WEAPON`, `SS_LEVEL` | Initial weapon 0..4 and upgrade level 0..3 |
| `SS_NOFIRE`, `SS_GOD`, `SS_AIM_BOSS` | Disable fire, invulnerability, align with boss |
| `SS_LIGHT_STRESS`, `SS_NO_LIGHTS` | Repeated four-light fixture or disable surface lighting |
| `SS_ESC`, `SS_ESCSEL`, `SS_ESCDO` | Open pause at frame, choose menu index, activate at frame |
| `SS_SEQ` | Capture this many preceding frames as well as the final frame |
| `SS_WIDTH`, `SS_HEIGHT` | Review window dimensions |
| `STARSWARM_DATA_DIR` | Save location, also applies to normal play |
| `STARSWARM_CACHE_DIR`, `STARSWARM_NO_CACHE` | Cache location or force regeneration, also normal play |

For Android, run `Code/android/build-apk.ps1` (omit `-Debuggable` for delivery).
Compile both arm64-v8a and x86_64 when changing shared C++ or shaders. Verify the
APK signature and exercise the changed behavior on an emulator/device when
available. Emulator success does not establish physical-phone performance.

Package validated binaries with `Code/tools/package-release.ps1`, then repeat with
`-Destination D:\MyGames\StarSwarm\release` for local delivery. The stable filenames
are `StarSwarm.exe` and `StarSwarm.apk`; the script also creates a versioned Windows
ZIP and `SHA256SUMS.txt`. Update the Android manifest (including versionCode),
Windows version resource and `docs/releases/` notes together for each release.
Keep
screenshots/timing logs in `visual-checks/` and only selected documentation images
in `docs/`. No automatic commit or publishing is part of this workflow.

## Refactor verification

The harness extraction builds without game-code warnings on Windows and both
Android ABIs; the final APK passes signature verification. Two 120-frame runs
of wave 1, boss, lighting, shield break, title and stage dialog produce
byte-identical screenshots per scene on the Windows test PC. Each CSV contains
90 measured frames. An inherited `SS_NOFIRE` flag is removed for the checks and
restored afterward. The runner also validates logs and output files.

Profiling now rebuilds stars/title swarms after loading, so historical captures
may differ from these fixtures. Normal gameplay and non-profiling runs retain
their existing setup. Android runtime was not re-exercised for this refactor;
the prior emulator checks are recorded in `graphics-update.md`.
