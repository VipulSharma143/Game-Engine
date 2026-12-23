# SORTED Level Format & Editor Guide

Levels are UTF-8/ASCII plain text files (`.txt`) stored in `assets/levels/` or loaded via `--level FILE`.

## Header Keys

Optional `;` comment lines at the top are preserved verbatim when saving in `sorted-viewer`.

```text
; Optional description line
name: Iron Citadel
angle: 0
waves: 4
theme: foundry
map:
```

- `name`: Display name (single line).
- `angle`: Player starting yaw in degrees (`0` = facing east `+x`, `90` = south `+y`).
- `waves`: Integer in `[1, 99]`.
- `theme`: `default`, `foundry`, `cavern`, or `lab` (controls procedural floor/ceiling textures).

## Map Grid Characters

Every row under `map:` must have equal width (`3x3` to `128x128`), and the outer border must be solid.

| Char | Meaning |
| --- | --- |
| `.` or space | Empty floor |
| `#` or `1`–`9` | Solid wall (`#` = wall ID `1`) |
| `a`–`f` | Extra textured walls (`12` circuit, `13` hazard, `14` moss, `15` rust, `16` lava, `17` glass) |
| `D` / `L` | Sliding door (`10`) / Key-locked sliding door (`11`) |
| `=` | Secret sliding push-wall (`18`) — opens with `E` |
| `P` | Player start (exactly one per level) |
| `T` | Preferred target spawn |
| `E` / `G` / `B` / `F` / `M` / `Z` | Grunt / Gunner / Brute / Skitter / Commando / Overlord Boss |
| `H` / `A` / `K` | Health (+25) / Ammo / Key |
| `S` / `C` / `R` | Shotgun / Chaingun / Rocket Launcher |
| `U` / `Q` | Armor (+50) / Overcharge (12s 2x damage) |
| `O` | Flickering dynamic point light |

## In-Viewer Level Editing (`sorted-viewer`)

Press `F2` inside `sorted-viewer` to toggle edit mode:

- **Left click**: Select cell/object under crosshair. **Backspace**: Deselect.
- **Mouse wheel** or `[` / `]`: Cycle insert palette. **Right click**: Insert at white cursor.
- **`X` / `Delete`**: Remove selected object. **`M`**: Move selected object. **`C`**: Replace in place with palette choice.
- **`,` / `.`**: Rotate `PlayerStart` by 15 degrees.
- **`F5`**: Atomic save (`path.tmp` + round-trip parse check + rename). **`F9`**: Reload from disk.
