# Testing

Run: `ctest --test-dir build --output-on-failure`. A dependency-free harness lives in `tests/support` (`TEST`, `CHECK`, `CHECK_EQ`, `CHECK_NEAR`); each executable runs all its tests and exits non-zero on any failure. No display is required anywhere.

| CTest entry | Tests | Covers |
| --- | --- | --- |
| unit_core | 11 | config validation/CLI parsing (`--quality`), `settings.ini` quality parsing, frame timer clamping, fixed stepper, logger, monotonic clock |
| unit_renderer | 17 | framebuffer, ray distances in all directions, camera, wall rendering, orientation, quality presets (`Low`–`Ultra`), `PostProcess` bloom/ACES determinism, `TacticalScanner`, sprite floor reflections, tiny/empty targets |
| unit_arsenal | 28 | weapon and enemy tables, reserve and reload, shotgun/chaingun/launcher mechanics & alt-fire modes, procedural shaded humanoid poses + corpses, animated multi-part weapon views, Commando (`M`) + TacticalScanner + Home Screen menu navigation, kill rewards, maze pathing |
| unit_content | 18 | level format (`M` Commando, `Z` boss, `U` armor, `Q` overcharge, `O` lights, `=` secrets, extra walls, themes), every shipped level loads and is reachable, sliding doors, dynamic `PointLight` rendering, textures, sprites, particles, sounds |
| unit_editor | 19 | level serialization (every shipped level round-trips; unchanged files reproduce byte for byte), atomic save and refused/blocked saves, editor insert/remove/move/change/rotate across all 34 palette items, refusals that change nothing, repeated removal, never walling in the player, edited level equals the reloaded file, failed reload keeps edits, crosshair picking, selection highlight |
| unit_texture | 9 | procedural wall/floor/ceiling textures, surface bump normals (`bump_at`), `floor_reflectivity`/`horizon_color`, pixel-identical textured + `Ultra` pipeline rendering across Scalar/SSE2/AVX2 kernels |
| unit_world | 8 | grid map, level parser errors, built-in level, AABB collision, sliding, no tunnelling |
| unit_world_gameplay | 17 | enemy spawning/chasing/biting, sliding doors & locked keys, secret push-walls (+200), armor 50% absorption, overcharge 2x damage, Overlord boss 3-bolt spread, multi-stage campaign intermission, sound triggers |
| unit_player | 8 | forward/strafe/turn, diagonal normalisation, wall blocking, randomised never-inside-wall check |
| platform_headless | 6 | scripted input, headless platform, PPM writer, ASCII writer, press/delta carry-over helpers |
| assembly_equivalence | 17 | `opt::` vs `scalar::` for add/multiply, pixel routines, and `fog_blend` (all counts 0-70, unaligned starts, guard-word overrun checks, caller-state preservation) |
| assembly_span_kernels | 10 | `floor_span`, `wall_span`, `sprite_span`, `tint`, and `bloom_add` bit-exact equivalence across Scalar, SSE2, and AVX2 (lengths 0-70, unaligned offsets, guard words, callee-saved preservation) |
| integration_engine | 10 | init/shutdown, invalid config, app init failure, exact deterministic loop counts, quit, realtime loop, deterministic demo run, a press arriving on a frame without a fixed step is still delivered once |
| benchmark_smoke | - | runs `ge-bench` briefly; asserts nothing about timing |
| studio_smoke | - | runs `sorted-studio --inspect-level hall --benchmark-presets --frames 2` |

Total: 21 CTest entries (without SDL; 22 with SDL enabled, adding `platform_sdl`) plus standalone `ge-bench` and `sorted-studio`. Verified on Linux (GCC 13.3 + NASM 2.16 on prior baseline) and Windows x64 (MinGW-w64 GCC 16.2 + NASM 3.02 in Release, Debug, and `-DGE_ASM=OFF` with `-DGE_WARNINGS_AS_ERRORS=ON`).
