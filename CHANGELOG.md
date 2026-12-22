# Changelog

All notable changes to FunkShot (the game) and SORTED (the engine it is built on) are recorded here, newest first. Only the
two newest releases are kept in this file; older releases are in [ARCHIVE_CHANGELOG.md](ARCHIVE_CHANGELOG.md).
`tools/changelog.py` keeps both files in sync, and `./release.sh` fills in the release date. See [AGENTS.md](AGENTS.md) for the rules.

## [0.5.0] - 2026-12-22

### Features

- **In-Viewer Level Editing (`F2`)**: Edit levels directly inside SORTED Viewer—select (`left click`), insert (`right click` / wheel or `[`/`]`), remove (`X`/`Delete`), move (`M`), replace (`C`), rotate player start (`,`/`.`), atomic save (`F5`), and reload (`F9`), backed by `ge::LevelEditor`, `ge::crosshair_target`, `ge::Renderer::set_highlight_cell`, and `serialize_level_text` / `save_level_file`.
- **Dynamic Lighting & Sliding Doors**: Added `ge::PointLight` / `ge::Renderer::set_lights` for radial flickering illumination across walls, floors, and ceilings (torches `O`, projectiles, muzzle flash, overcharge aura, Overlord boss glow), and `ge::DoorSystem` for smooth recessed sliding doors (`D`, `L`) and secret push-walls (`=`) inside `GridMap` and `cast_ray`.
- **FunkShot Arsenal & Enemies**: Added four weapons (`1`–`4` or mouse wheel: Pistol, 8-pellet Shotgun, rapid-fire Chaingun, Rocket Launcher with LOS-blocked blast damage and half-strength close self-damage) and five pixel-art enemy kinds (`Grunt`, `Gunner` with lead aiming and kiting, `Brute`, `Skitter`, and the `Overlord` boss `Z` firing 3-bolt spread volleys + melee slams), driven by `game/Definitions.hpp`, `ge::SpriteImage`, and `ge::ParticleSystem`.
- **Campaign, Armor, Powerups & Secrets**: Added multi-stage campaign progression (`bunker` → `foundry` → `crossfire` → `catacombs` → `citadel`) with `GameState::Intermission` stage-clear screens (`--campaign`), **Armor** (`U`, +50, absorbs 50% damage), **Overcharge** (`Q`, 12s of 2x damage and 1.5x fire/reload speed), and **Secret Walls** (`=`, +200 bonus).
- **Content & Themes**: Added four levels (`foundry`, `crossfire`, `catacombs`, `citadel`), six textured walls (`a`–`f`), secret brick (`=`), themed floors/ceilings (`default`, `foundry`, `cavern`, `lab`), and new procedural sound effects (`shotgun`, `chaingun`, `rocket`, `explosion`, `enemy_shot`, `switch_weapon`).

### Improvements

- **NASM SSE2/AVX2 Span & Tint Kernels**: Added `floor_span`, `wall_span` (plus precomputed `camera_x_` offsets in `Renderer`), `sprite_span`, and `tint` with bit-identical C++ fallbacks and `-ffp-contract=off` parity. On Linux (1 vCPU Xeon AVX2, GCC 13.3), 320x200 textured frames dropped from ~0.45 ms to ~0.22 ms and 640x400 from ~1.7–2.2 ms to ~0.8–0.9 ms; on Windows x64 (MinGW GCC 16.2, NASM 3.02), `wall_span` + `camera_x_` reduced 640x400 textured median from 1.660 ms to 1.430 ms (`wall_span` AVX2 1.94x over scalar).
- **Engine & Renderer Polish**: Hoisted sprite texel lookup tables with reusable `ge::SpriteScratch`, added `EngineConfig::window_title` (`FunkShot` / `SORTED Viewer`), added `const` `EntityWorld::get`, and preserved `;` header comments on level save.
- **Documentation**: Remade `docs/ARCHITECTURE.md`, `docs/CONTENT_PIPELINE.md`, `docs/PERFORMANCE.md`, `docs/ASSEMBLY_ABI.md`, `docs/TESTING.md`, `README.md`, `PROJECT_STATUS.md`, and `AGENTS.md`, and added `docs/GAMEPLAY.md` and `docs/LEVEL_FORMAT.md`.

### Bug Fixes

- Carried edge-triggered key presses and mouse clicks across zero-step frames in `Engine::run` so fast displays and frame-0 inputs are no longer dropped.

## [0.4.0] - 2026-10-27

### Features

- SORTED Viewer, a program you can open and use: it shows a textured level that you walk around with WASD and the mouse, shoot orbs at (targets flash when hit), switch levels with `E`, switch textures off and on with `R`, and inspect with `F3` (frame rate, position, which fog routine runs). It uses only the engine, no FunkShot code. `SORTED-Setup.exe` adds it to the Start Menu; the Linux package adds it to the applications menu and as `sorted-viewer`.
- FunkShot now appears in the Linux applications menu.

### Improvements

- The engine installers are renamed to match what they contain: `SORTED-Setup.exe` and `sorted_<version>_amd64.deb` (the Viewer program plus the developer files), replacing `SORTED-SDK-Setup.exe` and `sorted-sdk_<version>_amd64.deb`.
- Programs find their data in `share/<program name>/assets`, so FunkShot and SORTED Viewer each use their own levels when installed.

### Breaking Changes

- The Linux engine package is now called `sorted` instead of `sorted-sdk`: run `sudo apt remove sorted-sdk` before installing it. The Windows installer keeps its application identity and upgrades in place.
