# Content Pipeline

All shipping content is procedural or plain-text driven so the engine and game run without external image, audio, or binary asset decoders.

## What Is Implemented

- **Levels (`assets/levels/*.txt`)**: Eight text levels (`hall`, `arena`, `maze`, `bunker`, `foundry`, `crossfire`, `catacombs`, `citadel`) loaded by `ge::ResourceManager` and parsed by `ge::parse_level_text`. See [LEVEL_FORMAT.md](LEVEL_FORMAT.md) for the complete specification.
- **In-Viewer Level Editor (`F2`)**: `ge::LevelEditor` + `ge::serialize_level_text` + `ge::save_level_file` allow inserting, removing, moving, changing, rotating (`PlayerStart`), and atomically saving levels directly inside `sorted-viewer`.
- **Procedural Textures (`TextureSet::make_procedural`)**: Generates deterministic 64x64 `0xAARRGGBB` textures from integer hashes (`texture_hash`) for wall IDs `1–18` (including doors `10–11`, extra walls `12–17`, and secret wall `18`) plus themed floors and ceilings (`default`, `foundry`, `cavern`, `lab`).
- **Pixel-Art Sprites (`SpriteImage::from_ascii`)**: `game/src/SpriteArt.inc` defines ASCII sprite matrices and palettes for all 5 enemy kinds (`Grunt`, `Gunner`, `Brute`, `Skitter`, `Boss`) and pickup icons (`Shotgun`, `Chaingun`, `Launcher`, `Armor`, `Powerup`), mirrored automatically for walking animation frames.
- **Procedural Audio (`SoundBank::make`)**: `engine/audio/Synth.cpp` synthesizes all 19 sound effects deterministically at startup using additive tones, frequency sweeps, and LCG noise bursts.

## Planned (Not Implemented)

- JSON level/prefab definitions (`assets/manifests/`, `assets/prefabs/`).
- External PNG/WAV asset loading and standalone `tools/asset-validator` / `tools/level-editor` binaries (level validation lives inside `LevelLoader` and `unit_content` / `unit_systems` tests; editing lives in `sorted-viewer`).
