# Changelog

All notable changes to FunkShot (the game) and SORTED (the engine it is built on) are recorded here, newest first. Only the
two newest releases are kept in this file; older releases are in [ARCHIVE_CHANGELOG.md](ARCHIVE_CHANGELOG.md).
`tools/changelog.py` keeps both files in sync, and `./release.sh` fills in the release date. See [AGENTS.md](AGENTS.md) for the rules.

## [0.6.0] - 2026-12-23

### Features

- **Modern Lighting, Reflections & Graphics Presets**: Floors now reflect walls, doors, and enemies; walls have crisp surface depth and subtle floor shadows; skies fade smoothly into the horizon; and bright lights cast a soft glow on Ultra quality. Choose **Low**, **Medium**, **High**, or **Ultra** graphics anytime from the Home Screen, Pause menu, or by pressing `F6`.
- **New Animated Home Screen**: Launching the game now opens on a sleek, see-through menu floating over a live orbiting 3D tour of the level, with quick access to **Play Campaign**, **Quality Preset**, and the **Controls & Arsenal** guide.
- **Realistic Animated Weapons & Alt-Fire (`Right Click` or `F`)**: All four guns now feature shaded metallic artwork, smooth walking sway, kickback recoil, moving slides and pumps, spinning Chaingun barrels, and full reload animations. Every weapon also has a secondary attack: Pistol 3-round tactical burst, Shotgun 14-pellet double-barrel blast, Chaingun high-speed overdrive, and Rocket Launcher three-rocket micro volley.
- **Detailed Humanoid Enemies & New Commando Trooper**: Replaced blocky enemy sprites with taller, shaded humanoid characters that animate through walking, attacking, hurt, and fallen-body poses. Added the new **Commando** trooper, an armored soldier who fires dual bursts and can drop armor when defeated.
- **Tactical Scanner (`V`) & Atmospheric Effects**: Press `V` to send out a sweeping sonar wave that highlights nearby walls, hidden doors, supplies, and enemies, alongside subtle drifting embers, spores, and dust particles matched to each level's setting.
- **SORTED Viewer & Studio Updates**: Press `F4` in SORTED Viewer to open the live render-pass overlay, `F6` to switch graphics presets on the fly, or `V` to trigger the tactical scanner. Added `SORTED Studio` to inspect custom levels and benchmark quality presets.

### Improvements

- Smoother frame pacing and faster visual post-processing across all quality presets, while keeping classic crisp pixel visuals on **Low** quality.
- Updated **Iron Citadel** with the new Commando enemy encounters and balanced pickups.

## [0.5.0] - 2026-12-22

### Features

- **In-Viewer Level Editor (`F2`)**: Edit levels directly inside SORTED Viewer—select walls or items with left click, choose items with the mouse wheel or `[`/`]`, place with right click, move (`M`), replace (`C`), remove (`X`/`Delete`), rotate where the player starts (`,`/`.`), save (`F5`), and reload (`F9`).
- **Dynamic Flickering Lights & Sliding Doors**: Torches, blasts, pickups, and gunfire illuminate nearby walls, floors, and ceilings in real time, and standard, locked, and secret push-walls slide open smoothly.
- **Expanded Arsenal, Enemies & Armor**: Added the **Shotgun**, **Chaingun**, and **Rocket Launcher**, four new enemies (**Gunner**, **Brute**, **Skitter**, and the **Overlord** boss), **Armor** (+50, absorbs half of incoming damage), and the temporary **Overcharge** damage boost.
- **Multi-Stage Campaign & New Levels**: Play straight through five connected missions (**Bunker**, **Foundry**, **Crossfire**, **Catacombs**, and **Citadel**) with health, armor, weapons, and score carrying across Stage Clear screens, plus four visual themes and matching sound effects.

### Improvements

- Faster floor, wall, and sprite rendering so levels run smoothly at higher resolutions, while preserving level descriptions when saving edits.

### Bug Fixes

- Fixed occasional missed key presses and mouse clicks on high-refresh-rate displays.
