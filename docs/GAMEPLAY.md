# FunkShot Gameplay Guide

**FunkShot** is a retro first-person shooter built on the **SORTED** engine.

## Modes: Campaign vs Single Level

- **Campaign Mode** (`funkshot` in window mode with no `--level`, or `--campaign`): Progress sequentially through `bunker` → `foundry` → `crossfire` → `catacombs` → `citadel`. Clearing all waves on a stage opens the **Stage Clear** intermission (`Enter` to advance). Your **health** (raised to at least 50 between stages), **armor**, **owned weapons**, **ammo reserves**, and **score** carry forward.
- **Single Level** (`--level NAME` or `--level path/to/file.txt`): Plays that specific level through to Victory.

## Arsenal (`1`–`4` or Mouse Wheel)

| Slot | Weapon | Damage / Behavior | Magazine / Reserve |
| --- | --- | --- | --- |
| `1` | **Pistol** | Accurate hitscan, 34 damage | 12 / Unlimited |
| `2` | **Shotgun** | 8 pellets, up to 112 close-range damage (fades at 9+ cells) | 6 / 12 start (max 36) |
| `3` | **Chaingun** | Rapid ~12 rounds/sec, slight spread, 14 damage/round | 40 / 80 start (max 240) |
| `4` | **Rocket Launcher** | Visible rocket, 110 blast damage (2.2-cell LOS-blocked splash; 50% self-damage at close range) | 1 / 5 start (max 15) |

## Enemies

| Enemy | Map Char | HP | Behavior | Points / Drop |
| --- | --- | --- | --- | --- |
| **Grunt** | `E` | 60 | Chases via BFS pathing, melee bite (10 dmg) | 150 / Health every 3rd kill |
| **Gunner** | `G` | 50 | Keeps 3.5–8.5 cells distance, sidesteps, fires lead-aimed bolts (12 dmg) | 220 / Ammo |
| **Brute** | `B` | 170 | Heavy bruiser, slow, heavy melee bite (28 dmg) | 400 / Health |
| **Skitter** | `F` | 24 | Very fast rusher, light bite (5 dmg) | 90 / — |
| **Overlord (Boss)** | `Z` | 650 | Glowing cyber-boss; fires 3-bolt spread volleys (14 dmg each) + close-range slam (35 dmg) | 1500 / Overcharge |

## Pickups, Doors & Secrets

- **Health (`H`)**: +25 HP (up to 100; left on the floor at full HP).
- **Armor (`U`)**: +50 Armor (up to 100). Absorbs 50% of incoming damage before health.
- **Overcharge (`Q`)**: 12-second buff granting **2x weapon damage**, **1.5x fire/reload speed**, and a glowing aura.
- **Ammo (`A`) & Keys (`K`)**: Ammo tops up all owned weapons; Keys unlock steel doors (`L`).
- **Sliding Doors (`D` / `L`) & Secret Walls (`=`)**: Press `E` facing a door or push-wall to slide it open smoothly. Discovering a secret wall awards **+200 bonus points** and updates the HUD secret counter (`SECRETS X/Y`).
