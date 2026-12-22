# Testing

Run: `ctest --test-dir build --output-on-failure`. A dependency-free harness lives in `tests/support` (`TEST`, `CHECK`, `CHECK_EQ`, `CHECK_NEAR`); each executable runs all its tests and exits non-zero on any failure. No display is required anywhere.

| CTest entry | Tests | Covers |
| --- | --- | --- |
| unit_core | 10 | config validation/CLI parsing, frame timer clamping, fixed stepper, logger, monotonic clock |
| unit_renderer | 14 | framebuffer, ray distances in all directions, camera, wall rendering, orientation (not mirrored), determinism |
| unit_arsenal | 24 | weapon and enemy tables, reserve and reload, shotgun spread and falloff, chaingun rate, rockets and blast falloff, bolts (no tunnelling), gunner behaviour (shoots, kites, chases, needs line of sight), pickups, ammo, switching, kill rewards and drops, new run reset, enemies navigating the real catacomb maze, weapon views, determinism, new sounds |
| unit_content | 18 | level format (`Z` boss, `U` armor, `Q` overcharge, `O` lights, `=` secrets, extra walls, themes), every shipped level loads and is reachable, sliding doors, dynamic `PointLight` rendering, textures, sprites, particles, sounds |
| unit_editor | 19 | level serialization (every shipped level round-trips; unchanged files reproduce byte for byte), atomic save and refused/blocked saves, editor insert/remove/move/change/rotate across all 33 palette items, refusals that change nothing, repeated removal, never walling in the player, edited level equals the reloaded file, failed reload keeps edits, crosshair picking, selection highlight |
| unit_world | 8 | grid map, level parser errors, built-in level, AABB collision, sliding, no tunnelling |
| unit_world_gameplay | 17 | enemy spawning/chasing/biting, sliding doors & locked keys, secret push-walls (+200), armor 50% absorption, overcharge 2x damage, Overlord boss 3-bolt spread, multi-stage campaign intermission, sound triggers |
| unit_player | 8 | forward/strafe/turn, diagonal normalisation, wall blocking, randomised never-inside-wall check |
| platform_headless | 6 | scripted input, headless platform, PPM writer, ASCII writer, press/delta carry-over helpers |
| assembly_equivalence | 11 | `opt::` vs `scalar::` for add/multiply, pixel routines, and `fog_blend` (all counts 0-70, unaligned starts, guard-word overrun checks, caller-state preservation) |
| assembly_span_kernels | 8 | `floor_span`, `wall_span`, `sprite_span`, and `tint` bit-exact equivalence across Scalar, SSE2, and AVX2 (lengths 0-70, unaligned offsets, guard words, callee-saved preservation) |
| integration_engine | 10 | init/shutdown, invalid config, app init failure, exact deterministic loop counts, quit, realtime loop, deterministic demo run, a press arriving on a frame without a fixed step is still delivered once |
| benchmark_smoke | - | runs `ge-bench` briefly; asserts nothing about timing |

Total: 20 CTest entries (without SDL; 21 with SDL enabled, adding `platform_sdl`) plus standalone `ge-bench`. Verified on Linux (GCC 13.3 + NASM 2.16) and Windows x64 (MinGW-w64 GCC 16.2 + NASM 3.02 in Release, Debug, and `-DGE_ASM=OFF` with `-DGE_WARNINGS_AS_ERRORS=ON`).
