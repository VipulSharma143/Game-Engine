# Content Pipeline

All shipping content is procedural or plain-text driven so the engine and game run without external image, audio, or binary asset decoders.

## What Is Implemented

- **Levels (`assets/levels/*.txt`)**: Eight text levels (`hall`, `arena`, `maze`, `bunker`, `foundry`, `crossfire`, `catacombs`, `citadel`) loaded by `ge::ResourceManager` and parsed by `ge::parse_level_text`. See [LEVEL_FORMAT.md](LEVEL_FORMAT.md) for the complete specification.
- **In-Viewer Level Editor (`F2`) & SORTED Studio**: `ge::LevelEditor` + `ge::serialize_level_text` + `ge::save_level_file` allow inserting, removing, moving, changing, rotating (`PlayerStart`), and atomically saving levels inside `sorted-viewer`. `sorted-studio` provides CLI level audits (`--inspect-level`), preset profiling (`--benchmark-presets`), and diagnostic render-pass dumps (`--render-passes`).
- **Procedural Textures (`TextureSet::make_procedural`)**: Generates deterministic 64x64 `0xAARRGGBB` textures from integer hashes (`texture_hash`) for wall IDs `1–18` (including doors `10–11`, extra walls `12–17`, and secret wall `18`), height-derived bump normals (`bump_at`), plus themed floors, horizon colors, and reflectivity (`default`, `foundry`, `cavern`, `lab`).
- **Procedural Humanoid & Pickup Sprites (`HumanoidArt.cpp`, `SpriteArt.inc`)**: Generates shaded `32x48` / `40x56` / `32x36` humanoid enemy rigs (4 poses: `WalkA`, `WalkB`, `Attack`, `Hurt` + collapsed corpses) across all 6 enemy kinds (`Grunt`, `Gunner`, `Brute`, `Skitter`, `Commando`, `Boss`) plus ASCII pickup icons (`Shotgun`, `Chaingun`, `Launcher`, `Armor`, `Powerup`).
- **Procedural Audio (`SoundBank::make`)**: `engine/audio/Synth.cpp` synthesizes all 19 sound effects deterministically at startup using additive tones, frequency sweeps, and LCG noise bursts.

## Planned (Not Implemented)

- JSON level/prefab definitions (`assets/manifests/`, `assets/prefabs/`).
- External PNG/WAV asset loading and standalone `tools/asset-validator` / `tools/level-editor` binaries (level validation lives inside `LevelLoader`, `sorted-studio --inspect-level`, and `unit_content` / `unit_systems` tests; editing lives in `sorted-viewer`).
