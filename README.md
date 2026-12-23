# FunkShot and SORTED

This repository contains two products that ship together:

| Name | What it is | You get |
| --- | --- | --- |
| **FunkShot** | The game: a retro first-person shooter | `FunkShot-Setup.exe` (Windows), `funkshot_<version>_amd64.deb` (Linux) |
| **SORTED** | The engine FunkShot is built on: a small C++20/NASM raycasting engine. Installs **SORTED Viewer**, a program you open and play with, plus the files to build your own game | `SORTED-Setup.exe` (Windows), `sorted_<version>_amd64.deb` (Linux) |

Play FunkShot if you want the game. Use SORTED if you want to make your own game: see [docs/USING_SORTED.md](docs/USING_SORTED.md).
(Code layout: `engine/`, `include/engine/`, `asm/` and `viewer/` are SORTED; `game/` and `assets/` are FunkShot. The repository is still
named Game-Engine on GitHub.)

**Status: a playable first-person game.** See [CHANGELOG.md](CHANGELOG.md) for what the release contains and
[PROJECT_STATUS.md](PROJECT_STATUS.md) for the verified state of every component.

## Install FunkShot

Download from the [Releases page](https://github.com/VipulSharma143/Game-Engine/releases). No compiler, CMake, NASM or Git
is needed to play.

| System | File | Install | Run |
| --- | --- | --- | --- |
| Windows 10/11 x64 | `FunkShot-Setup.exe` | Double-click it (installs for the current user; the dialog offers all users). The C++ runtime and SDL3 are built in. | Start Menu -> FunkShot. Uninstall from Settings -> Apps. |
| Linux x86-64 | `funkshot_<version>_amd64.deb` | `sudo apt install ./funkshot_<version>_amd64.deb` | `funkshot` |

Linux requirements: a distribution with glibc 2.38 or newer and libstdc++ from GCC 13 or newer (Ubuntu 24.04, Linux Mint 22
and later), and an X11 or Wayland desktop. `apt` also installs the recommended window-system and ALSA libraries. The
package was verified on Ubuntu 24.04 only. The game finds its levels in `/usr/share/funkshot/assets`, wherever you run it from.

Check a download: `sha256sum -c SHA256SUMS.txt --ignore-missing` (Linux) or `certutil -hashfile FunkShot-Setup.exe SHA256` (Windows).

## Install SORTED, the engine

Download `SORTED-Setup.exe` (Windows 10/11 x64) or `sorted_<version>_amd64.deb` (Linux) from the Releases page and install it
the same way as FunkShot (`sudo apt install ./sorted_<version>_amd64.deb` on Linux).

**Open SORTED Viewer** (Start Menu -> SORTED Viewer, your applications menu on Linux, or `sorted-viewer` in a terminal). It
shows a textured level you can walk around:

| Key | Action |
| --- | --- |
| W A S D / arrow keys, mouse | move, turn, look |
| click or Space | shoot an orb (blue and red targets flash when hit; orbs stick to walls) |
| 1-4, mouse wheel | (FunkShot) choose a weapon; the wheel cycles the ones you own |
| E | next level |
| R | textures on/off |
| F3 | statistics: frame rate, position, which fog routine runs (NASM AVX2/SSE2 or C++) |
| F4 | **Engine Inspector**: per-pass render timings overlay (`floor`, `walls`, `refl`, `postfx`) |
| F6 | cycle graphics quality preset (`LOW`, `MEDIUM`, `HIGH`, `ULTRA`) |
| V | **Tactical Scanner** wave revealing walls, doors, secrets, pickups, and enemies |
| Esc, then Q | pause and help, then quit |
| F2 | **edit mode** on/off (see below) |

**Edit the level you are standing in.** Press `F2`. Aim the crosshair (it turns yellow) and change the real level; the 3D view
and the minimap update at once. Shooting is off while editing. What you can edit is what the level file holds: walls (ids 1-9),
doors, locked doors, targets, enemy spawns, health/ammo/key pickups, and the player start.

| Input (edit mode) | Action |
| --- | --- |
| left click | select the object or wall under the crosshair (it is tinted or pulses) |
| Backspace | deselect |
| mouse wheel, `]` / `[` | choose what to insert (shown as `INSERT:` on screen) |
| right click | insert the chosen item at the white diamond (up to 3 tiles ahead, or in front of a nearer wall) |
| X or Delete | remove the selected object (not the player start, not the border wall) |
| M | move the selected object to the white diamond (the player start can be moved too) |
| C | change the selected object into the chosen item, in place (for example wall 1 into wall 4, or a health pack into ammo) |
| `.` / `,` | rotate the selected **player start** by 15 degrees (the only object with a direction) |
| F5 | save to the level's file (atomic; a refused or failed save keeps the old file) |
| F9 | reload from the file, discarding unsaved edits (if the file no longer loads, your edits are kept and the error is shown) |

One object per cell; the border stays wall; you cannot wall yourself in. `E` (next level) is refused while there are unsaved edits.
Scaling is not offered: the level format stores no size for any object. Saving rewrites the level file in the same text format
(wall id 1 is written as `1`, not `#`; the `;` description lines, name, start angle and wave count are kept). There is no undo:
`F9` reverts to the last save, and a level under version control can be restored with git.

Options: `sorted-viewer --level maze`, `--list-levels`, `--help`. Everything the Viewer does uses only the engine, no FunkShot code.

## Make your own game with SORTED

The same installer includes everything needed to build on the engine: headers, the compiled engine, SDL3 and a CMake package
(an all-users install, or the `.deb`, needs no extra setup; a per-user Windows install sets `SORTED_ROOT` for you):

```cmake
find_package(SORTED CONFIG REQUIRED)
target_link_libraries(mygame PRIVATE sorted::engine)
```

A complete first program is installed as `share/sorted/examples/hello-sorted/`. Full guide: [docs/USING_SORTED.md](docs/USING_SORTED.md).

## What works

- SDL3 window with keyboard/mouse input, translucent live-3D Home Screen (`Quality` switcher + Controls), intermission, and pause; textured raycaster with quality presets (`Low`, `Medium`, `High`, `Ultra`), planar floor reflections, wall-floor contact AO, bump-normal shading, atmospheric horizon haze, ACES tone curve + vignette, separable SIMD bloom (`bloom_add`), dynamic `PointLight` illumination, `TacticalScanner` (`V`), and recessed sliding doors; six enemy kinds with multi-pose shaded humanoid rigs (`Grunt`, `Gunner`, `Brute`, `Skitter`, `Commando`, `Overlord`), four animated weapons with alt-fire modes, projectiles with blast damage, particle effects + theme weather, pickups (health, ammo, keys, weapons, armor, overcharge), secret push-walls, waves, and campaign progression; eight text-file levels; synthesised sound; headless mode with scripted input (PPM, ASCII, WAV output).
- Standalone `sorted-studio` diagnostics CLI (`--inspect-level`, `--render-passes`, `--benchmark-presets`) plus `F4` in-Viewer Engine Inspector.
- NASM x86-64 routines for System V and Windows x64 with bit-identical C++ fallbacks (`fog_blend`, `floor_span`, `wall_span`, `sprite_span`, `tint`, `bloom_add` in SSE2/AVX2). See [docs/PERFORMANCE.md](docs/PERFORMANCE.md).
- 21 CTest entries without SDL (22 with SDL enabled: unit, platform, assembly equivalence, studio smoke, integration), plus `ge-bench`.

## Not implemented

JSON levels and prefabs, a standalone level editor (the Viewer edits in place, see above), image/audio asset files (textures and sounds are generated in code), multithreading.
The Windows/MSVC build and the installer are exercised by CI only; Clang has not been verified.

## Root scripts

| Script | Purpose |
| --- | --- |
| `./build.sh` | Detects OS, compiler, CMake, NASM and SDL3, then configures, builds and tests. Options: `--debug/--release`, `--asm auto|on|off`, `--no-tests`, `--package` (.deb on Linux, Setup.exe on Windows), `--diagnose`, `--werror`, `--sanitize`, `-v`. Exit codes: 0 ok, 1 usage/missing tool, 2 configure, 3 build, 4 tests, 5 package. On a build failure it prints the failing target, source file and stage. Output goes to `build/<config>/`. |
| `./release.sh X.Y.Z` | Validates, updates version and changelogs, confirms, commits, tags and pushes a release (see Releases and CI). |
| `./start-all.sh` | Builds (or with `--no-build` verifies existing binaries), checks prerequisites, refuses a second instance (`--allow-multiple` overrides), launches `funkshot` and shuts it down cleanly on Ctrl+C. Demo arguments follow `--`. |
| `./clean.sh` | Removes only known generated paths (`build/`, `out/`, `*.ppm`). `--deep` also removes stray CMake files and root-level packages; `--dry-run` previews. Safe to repeat. |

The scripts run on Linux and in Git Bash/MSYS2 on Windows. `build.sh` and the installer step were run on Linux here; the Windows path is exercised by CI.

## Playing the demo

`./start-all.sh --sdl fetch` builds SDL3 from source on the first run and opens a window.
If SDL3 is installed (`libsdl3-dev` or a prefix on `CMAKE_PREFIX_PATH`), plain `./start-all.sh` finds it.
Without a display or without SDL3 it falls back to the scripted headless demo.

On Debian/Ubuntu/Mint, building SDL3 from source needs the window-system headers first:
`sudo apt install libx11-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev libxfixes-dev libxss-dev libxkbcommon-dev libwayland-dev libasound2-dev libgl1-mesa-dev`

| Key | Action |
| --- | --- |
| W A S D / arrows up-down | move / strafe |
| mouse, or arrows left-right | look |
| left click or Space | primary fire |
| right click or F | **alt-fire** (Pistol 3-round burst, Shotgun double-barrel, Chaingun overdrive, Launcher tri-micro volley) |
| V | trigger **Tactical Scanner** wave |
| F6 | cycle graphics quality preset (`LOW` / `MEDIUM` / `HIGH` / `ULTRA`) |
| R | reload |
| E | open the door in front of you (a locked door uses up a key) |
| F3 | debug overlay (FPS, quality preset, entities, NASM or C++ backend) |
| Tab | release / recapture the mouse |
| Esc or P | pause (Esc again or Enter resumes, Q quits) |
| Enter / click | confirm in menus |

Destroy every target to clear a wave (+250 bonus); each wave adds targets and speed.
Rendering is textured by default (procedural brick, stone, panel and plank walls, tiled floor, lit ceiling panels, distance fog); `--flat` switches to the original flat-shaded walls.
Fog shading runs on a NASM AVX2 or SSE2 kernel when the CPU supports it (F3 shows which; `--fog-kernel scalar|sse2|avx2` forces one). All kernels give identical pixels; see `docs/PERFORMANCE.md` for the measured, modest speed-up.
Headless options: `--headless --ppm out.ppm` saves the final frame; `--window --frames N` runs N frames.

## Gameplay

**Enemies** are pixel-art creatures that stand still until they see you, hear you fire, or get shot, then chase you around
walls (they find routes through mazes and wait behind closed doors). Four kinds:

| Enemy | Health | Behaviour | Worth | Drops |
| --- | --- | --- | --- | --- | --- |
| Grunt (`E`) | 60 | runs at you and bites for 10 | 150 | every third kill drops health |
| Gunner (`G`) | 50 | keeps 3.5-8.5 cells away, sidesteps, shoots a slow bolt for 12 that you can dodge, backs off if you close in | 220 | ammo |
| Commando (`M`) | 95 | tactical trooper firing 2-bolt spread volleys (13 dmg each), keeps mid-range cover | 300 | armor if low |
| Brute (`B`) | 170 | slow, huge, bites for 28 | 400 | health |
| Skitter (`F`) | 24 | very fast, bites for 5, one pistol shot | 90 | |
| Overlord (`Z`) | 650 | boss: glowing aura, 3-bolt spread volley (14 each) + 35-dmg slam | 1500 | overcharge |

**Weapons** (keys `1`-`4`, or the mouse wheel to cycle the ones you own; you start with the pistol):

| Slot | Weapon | How it behaves |
| --- | --- | --- |
| 1 | Pistol | accurate, 34 damage, 12 rounds, never runs out of spare ammo |
| 2 | Shotgun | 8 pellets in a spread, up to 112 damage up close, fading to a third at 9+ cells; 6 shells, 12 spare (max 36), slow pump |
| 3 | Chaingun | about 12 rounds a second with a little spread; 40-round belt, 80 spare (max 240) |
| 4 | Rocket launcher | a rocket you can see fly, explodes on contact or a wall with a 2.2-cell blast that fades with distance and is blocked by walls; 1 loaded + 5 spare, max 15 spare |

Walk over a weapon item (`S` shotgun, `C` chaingun, `R` launcher) to take it and switch to it; picking up one you own adds
ammo. Yellow ammo packs top up every weapon you own. Armor (`U`, +50 up to 100) absorbs 50% of incoming damage, and
Overcharge (`Q`) grants 12 seconds of 2x weapon damage and 1.5x fire/reload speed. Press `E` facing doors (`D`, `L`) or
secret push-walls (`=`, +200 bonus) to slide them open smoothly. See [docs/GAMEPLAY.md](docs/GAMEPLAY.md).

`./start-all.sh` in window mode launches the multi-stage **Campaign** (`bunker` → `foundry` → `crossfire` → `catacombs` → `citadel`),
carrying health, armor, weapons, ammo, and score across **Stage Clear** intermissions (`--campaign` enables it explicitly; `--level NAME` plays a single level). `--list-levels` lists all eight levels.

## Levels, settings and key bindings

- **Levels** are plain text files in `assets/levels/` (`hall`, `arena`, `maze`, `bunker`, `foundry`, `crossfire`, `catacombs`, and `citadel` ship with the repo). See [docs/LEVEL_FORMAT.md](docs/LEVEL_FORMAT.md) for the full specification.
  `./start-all.sh -- --level arena` plays one, `--list-levels` lists them, and `--level path/to/file.txt` loads any file.
  Format: optional `;` comment lines, `name:`, `angle:` (degrees), `waves:`, `theme:` (`default`, `foundry`, `cavern` or `lab`: the floor and
  ceiling) lines, then `map:` followed by rows. `1`-`9` and `a`-`f` are wall textures (`a` circuit board, `b` hazard stripes,
  `c` mossy stone, `d` rusty plates, `e` lava rock, `f` glass tiles), `.` is floor, `P` is the single player start, `T` a preferred
  target spawn, `E`/`G`/`B`/`F` a grunt/gunner/brute/skitter, `H`/`A`/`K` health/ammo/key, `S`/`C`/`R` shotgun/chaingun/rocket
  launcher, `D`/`L` doors. The border must be solid.
  Mistakes are reported with the file and line (`row 12 has a different length`).
- **Settings:** copy `assets/settings.ini` next to where you run the demo as `settings.ini` (or pass `--settings FILE`)
  to change resolution, FOV, mouse sensitivity, textures and every key binding (SDL key names, several per action
  separated by commas). Typos are errors with the line number. Precedence: defaults < settings file < command line.
- **Assets** are found automatically near the executable; set `GE_ASSETS=/path` or pass `--assets DIR` to override.

## Sound

Sound effects (shot, hit, kill, reload, wave start/clear, win, menu blips) are synthesised in code at startup, so
there are no audio files. They are mixed by a small software mixer (16 voices, stereo panning from where the target is
relative to you) and played through SDL3 in window mode. `--volume 0..1`, `--no-audio`, or `audio`/`volume` in `settings.ini`
control it. If no audio device can be opened the game continues silently and says so.

Headless runs can render the audio to a file instead of a speaker: `./start-all.sh --no-build -- --headless --wav demo.wav`
writes the demo's sound track (16-bit stereo, 44.1 kHz), so you can hear what the scripted run triggers.

## Releases and CI

One workflow, `.github/workflows/ci.yml`, builds and tests Linux and Windows in parallel on every push and pull request to
`main`. Pushing a tag `vX.Y.Z` — or pushing to `main` with a bumped `CMakeLists.txt` version and matching dated
`CHANGELOG.md` entry — publishes a GitHub Release containing `FunkShot-Setup.exe`, `funkshot_X.Y.Z_amd64.deb`,
`SORTED-Setup.exe`, `sorted_X.Y.Z_amd64.deb` and `SHA256SUMS.txt`, only if both builds passed.

To make a release, commit your work to `main`, add a `## [X.Y.Z] - Unreleased` section to `CHANGELOG.md`, then run:

```bash
./release.sh X.Y.Z --dry-run   # optional: run every check, change nothing
./release.sh X.Y.Z             # validates, updates version + changelogs, asks you to confirm, commits, tags, pushes
```

The version lives in one place, `project(SORTED VERSION ...)` in `CMakeLists.txt`; `release.sh` updates it. Details,
changelog rules and recovery from a failed release: [docs/CI_CD.md](docs/CI_CD.md).

## Building the packages locally

`./build.sh --release --sdl fetch --package` builds, tests and then writes both products to `build/release/`:

- FunkShot: `funkshot_<version>_amd64.deb` on Linux (needs `dpkg-dev`) or `FunkShot-Setup.exe` on Windows (needs
  [Inno Setup 6](https://jrsoftware.org/isinfo.php), `choco install innosetup`).
- SORTED (Viewer + developer files): `sorted_<version>_amd64.deb` on Linux or `SORTED-Setup.exe` on Windows.
  After installing it, `bash tools/sdk-smoke-test.sh` builds the example that ships with it against it.

With `--sdl fetch` SDL3 is linked in statically. The packages depend on the C library of the machine they were built on, so
build on the oldest distribution you want to support.

## Prerequisites (building from source)

- A C++20 compiler (verified: GCC 13.3 on Ubuntu 24.04; MSVC x64 on Windows is built by CI)
- CMake 3.21 or newer (verified: 3.28.3 and 4.4.4)
- Optional: NASM 2.16+ for the assembly routines (verified: 2.16.01), Ninja
- Optional: SDL3 for the window. `--sdl fetch` downloads and builds it during configure (needs network and, on Linux, the
  X11/Wayland/ALSA headers listed above); without SDL3 only the headless demo is built.

## Build

```bash
./build.sh --release --sdl fetch      # configure, build and test in build/release/
# or by hand:
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DGE_SDL=FETCH
cmake --build build --parallel
```

Presets are provided: `cmake --preset release && cmake --build --preset release` (also `debug`, `ninja-debug`, `ninja-release`, `windows-release`, `no-asm`, `asan`). Preset builds go to `build/<preset>/`.

See [docs/BUILDING.md](docs/BUILDING.md).

### Options

| Option | Default | Meaning |
| --- | --- | --- |
| `GE_ASM` | `AUTO` | `AUTO` uses NASM if found, `ON` requires it, `OFF` uses the C++ fallback only |
| `GE_BUILD_TESTS` | `ON` | Build the test executables and register them with CTest |
| `GE_BUILD_TOOLS` | `ON` | Build `ge-bench` and `sorted-studio` |
| `GE_WARNINGS_AS_ERRORS` | `OFF` | Treat compiler warnings as errors (used for GCC in CI) |
| `GE_SANITIZE` | empty | e.g. `-DGE_SANITIZE="address;undefined"` (GCC/Clang) |

## Run the demo

```bash
./build/funkshot --ascii                          # 300 frames, prints the last frame as ASCII
./build/funkshot --width 640 --height 400 --ppm frame.ppm   # writes an image of the last frame
./build/funkshot --help
```

The demo walks a scripted tour through the built-in 16x16 level with a virtual clock, so results are repeatable. It prints a summary line such as
`frames=300 steps=300 simulated=5.000s player=(6.572, 5.787) angle=1.375 checksum=...` (the checksum depends on resolution).

## Test

```bash
ctest --test-dir build --output-on-failure
```

Tests need no display. Benchmarks are separate from correctness: `./build/tools/benchmark-runner/ge-bench`. See [docs/TESTING.md](docs/TESTING.md) and [docs/PERFORMANCE.md](docs/PERFORMANCE.md).

## Layout

```text
engine/ + include/engine/   core, renderer, world, physics, platform, optimized (C++ fallback + NASM dispatch)
viewer/                     SORTED Viewer: the engine's own interactive program (engine API only)
game/                       FunkShot: game library (player, application, demo tour) and the executable
asm/x86_64/                 NASM sources (common + linux: System V, windows: Windows x64)
tests/                      unit, platform, assembly, integration (+ tiny test harness in tests/support)
tools/benchmark-runner/     ge-bench
tools/sorted-studio/        sorted-studio diagnostics and preset profiler CLI
cmake/  docs/  assets/      build modules, documentation, levels and settings
packaging/                  Inno Setup scripts (FunkShot-Setup.exe, SORTED-Setup.exe) and Linux menu entries
examples/hello-sorted/      smallest program built on the installed engine
tools/                      benchmark runner, changelog.py (changelog sync + validation) and its tests
release.sh                  one-command release
```

## Limitations

Single-threaded; levels are small text grids; no sprite or texture files (everything, including the pixel-art enemies, is generated in code); on Windows the
demo opens a console window next to the game window (it logs there). The NASM routines are correct but only modestly
faster than the C++ fallbacks (see [docs/PERFORMANCE.md](docs/PERFORMANCE.md)).

## Contributing and license

See [docs/CONTRIBUTING.md](docs/CONTRIBUTING.md) and [AGENTS.md](AGENTS.md). The `LICENSE` file is currently a placeholder: the repository owner still needs to choose and add a license.
