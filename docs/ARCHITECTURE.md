# Architecture

**SORTED** is a C++20 / NASM x86-64 raycasting engine (`engine/`, `include/engine/`, `asm/`, `viewer/`). **FunkShot** (`game/`, `assets/`) is the game built on top of it. Dependencies point strictly downward: `game/` and `viewer/` depend only on public `include/engine/` headers, and `engine/` never includes OS headers outside `engine/platform/` and `engine/audio/SDLAudioDevice.cpp`.

## Frame Flow

`Engine::run(Application&)` drives a fixed-timestep loop:

1. Measure raw frame delta (or fixed `dt` when `deterministic = true`), clamped via `FrameTimer::advance` (rejects NaN, negatives, and stalls above `max_frame_time`).
2. `IPlatform::poll_input(input)` collects keyboard, mouse, wheel, and edge-triggered actions, merging any edge inputs carried from a previous zero-step frame (`carried.add_edges(...)`).
3. `FixedStepper::consume(dt)` runs `Application::fixed_update(input, step)` up to `max_catchup_steps` (default `5`), clearing edges after the first step.
4. `Application::render(framebuffer)` renders into the engine-owned `0xAARRGGBB` `Framebuffer`.
5. `IPlatform::set_mouse_capture(app.wants_mouse_capture())` and `IPlatform::present(framebuffer, frame)` display the frame.
6. On exit, `IPlatform::finalize(framebuffer)` writes any `--ppm` output and `Application::shutdown()` runs.

## Engine Modules (`ge` namespace)

| Module | Contents |
| --- | --- |
| `core` | `Engine`, `Application`, `EngineConfig` / CLI parser, `Settings` (`settings.ini`), `FrameTimer`, `FixedStepper`, `EventBus`, `Logger`, `Status`, `Math` |
| `renderer` | `Framebuffer`, `Camera`, `cast_ray` (DDA + recessed sliding doors), `crosshair_target`, `Renderer` (flat + textured with `camera_x_` offsets, planar floor reflections, wall-floor contact AO, height/bump shading, atmospheric horizon haze, `RenderTimings`), `QualityPreset` / `RenderSettings`, `PostProcess` (separable bright-pass bloom + ACES filmic tonemap + vignette), `TacticalScanner`, `Lighting` (`PointLight` radial + flicker lighting), `TextureSet` (4 themes, 19 wall IDs + bump maps + floor reflectivity), `SpriteImage`, `SpriteRenderer` (`SpriteRenderOptions` reflections), `ParticleSystem`, `TextRenderer` |
| `world` | `GridMap` (wall IDs + fractional `door_open` state), `DoorSystem` (smooth sliding animation for doors, locked doors, and secret push-walls), `Level`, `parse_level_text`, `serialize_level_text`, `save_level_file` (atomic write + round-trip check), `LevelEditor` (34-item palette), `EntityWorld` / `ComponentStorage`, `MotionBatch` |
| `physics` | `collides_aabb`, `move_with_collision` (axis-separated sliding) |
| `platform` | `IPlatform`, `InputState` (`alt_fire`, `scan`, `menu_move_x/y`, `inspector_toggle`, `quality_cycle`), `SDLPlatform` (SDL3 window, relative mouse, wheel, configurable key bindings + fixed editor/viewer keys), `HeadlessPlatform`, `ScriptedInput`, `FrameDump` (PPM / ASCII), `PlatformFactory` |
| `audio` | `AudioMixer` (16-voice stereo constant-power panner), `SoundBank` (`Synth` procedural synthesis), `Wav` (16-bit PCM writer), `SDLAudioDevice` |
| `resources` | `AssetPath` (`GE_ASSETS`, CWD, `<exe>/../share/<stem>/assets`), `ResourceManager` |
| `optimized` | `CpuFeatures` (CPUID + XGETBV), `scalar::` bit-exact C++ references, `opt::` runtime dispatch to NASM kernels (`fill_u32`, `fill_column_u32`, `fnv1a64_u32`, `vec2_madd`, `fog_blend`, `floor_span`, `wall_span`, `sprite_span`, `tint`, `bloom_add`) |

## Coordinate & Format Conventions

- **Map space**: `y`-down grid (`0` = empty floor, non-zero = solid wall; out of bounds = solid). Angle `0` faces `+x`; positive turn is clockwise; camera right vector is `(-dir.y, dir.x)`.
- **Sliding doors**: `GridMap::door_open(x, y)` tracks opening progress in `[0, 1]`. Doors remain solid to movement until `0.85`, while `cast_ray` intersects the recessed midline panel at `u >= door_open` and passes rays through the open gap.
- **Game layer (`game` namespace)**: `GameApplication` manages multi-stage campaign progression (`Intermission` between levels), `Player` (health, armor, overcharge buff, keys), `WeaponSystem` & `Definitions` tables, `Enemy` AI (`DistanceField` 8-connected BFS + `lead_aim` + Overlord boss spread volleys), `Projectiles` (rockets with LOS-blocked blast damage & self-damage, enemy bolts), `Hud`, and `GameAudio` (`EventBus` subscriber).
- **Viewer (`viewer/main.cpp`)**: Standalone interactive level explorer and in-place `F2` level editor built strictly on `include/engine/`.

## Planned / Reserved

Empty placeholder directories (`assets/manifests`, `assets/prefabs`, `tools/asset-validator`, `tools/level-editor`) and starter `.cpp` stubs from initial scaffolding remain reserved for future JSON/prefab tooling and are not compiled into `libsorted`.
