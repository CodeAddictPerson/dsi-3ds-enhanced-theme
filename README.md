# dsi-3ds-enhanced-theme

An **unofficial** mod of **TWiLight Menu++** adding a standalone **`3DS Enhanced`** theme (`THEME = 7`) that brings an authentic **Nintendo 3DS HOME Menu** experience to Nintendo DSi / DSi XL hardware — while keeping the stock **`Nintendo 3DS`** theme (`THEME = 1`) completely untouched.

> **Disclaimer:** This is an unofficial community modification of [DS-Homebrew/TWiLightMenu](https://github.com/DS-Homebrew/TWiLightMenu), licensed under **GNU GPL v3.0** (`LICENSE`). No copyrighted Nintendo firmware, ROMs, box art, or audio files are included in this repository or its releases.

## Before vs After

| Stock `Nintendo 3DS` (`THEME = 1`) | `3DS Enhanced` (`THEME = 7`) |
| :---: | :---: |
| ![Stock 3DS Theme](docs/screenshots/before_stock_3ds.png) | ![3DS Enhanced Theme](docs/screenshots/after_3ds_enhanced_game.png) |

**Empty slot & full-width `Open` bar:**

![3DS Enhanced Empty Slot](docs/screenshots/after_3ds_enhanced_empty.png)

## Features
- **5×3 Sculpted 3D Grid + Smooth Edge Peek:**
  - Authentic 3DS-style raised plastic keycaps (`box_full`, `box_empty`, `folder`, `folder_back` `↩`) and seafoam-mint pulsing cursor.
  - Draws `col = -1..5` with symmetric `GRID3DS_ORIGIN_X = 20` (16 px left/right edge peek, zero pop-in) using 6 static `32×32` peek banks (`+3.0 KB` Bank A VRAM → `113.5 / 128.0 KB`).
  - Dynamic rounded tray endcaps that stay seamlessly open while scrolling.
- **3DS 9.0+ Seamless Top Bar:** Soft satin corner pills (`Home + Wrench` → `SELECT menu`; zoom pill placeholder) and clean pastel sticker icons.
- **Context-Aware Bottom Bar:**
  - Valid game → **`Manual | Open`** (`Manual` opens per-game settings, same as `Y`).
  - Folder / `↩` / no-Manual / empty slot → seamless full-width **`Open`** bar (0-VRAM glyph mask).
- **Redesigned `SELECT menu` & Per-Game Settings:** Clean `drawDbox()`-backed modal cards with seafoam focus pills, custom pixel icons, slim scrollbar, and full D-pad + touch support.
- **Smooth D-pad Hold on Real DSi Hardware:** Defers `updateBoxArt()` SD `access()` + PNG decode while D-pad is held (`6` frames after release) to eliminate real-hardware scroll stutter.
- **DMCA-Safe 20-Slot Audio System:** Loads optional user-supplied `sfx.bin` from the SD card and falls back cleanly to stock TWiLight Menu++ DSi SFX if missing.

## Installation (Prebuilt Release)
1. Install a recent base release of **TWiLight Menu++** on your DSi/flashcard SD card.
2. Download the 6 `.srldr` binaries from the [Releases](../../releases) page and replace them on your SD card:
   - `sd:/_nds/TWiLightMenu/dsimenu.srldr`
   - `sd:/_nds/TWiLightMenu/settings.srldr`
   - `sd:/_nds/TWiLightMenu/main.srldr`
   - `sd:/_nds/TWiLightMenu/mainmenu.srldr`
   - `sd:/_nds/TWiLightMenu/manual.srldr`
   - `sd:/_nds/TWiLightMenu/imageview.srldr`
3. Open **TWiLight Menu++ Settings** → **GUI settings** → **User Interface** → select **`3DS Enhanced`** (or set `THEME = 7` in `sd:/_nds/TWiLightMenu/settings.ini`).

## Custom Sound Effects (DMCA-Safe, Optional)
No copyrighted audio is shipped. Without a custom bank, `3DS Enhanced` automatically falls back to stock TWiLight Menu++ DSi sound effects.

To use your own 16-bit PCM `.wav` files (e.g., dumped from your own console):
```bash
python3 tools/build_sfx.py --src ./custom_sfx --out ./sfx.bin
```
Copy `sfx.bin` to:
```text
sd:/_nds/TWiLightMenu/extras/3ds_enhanced/sfx.bin
```
See [`tools/SFX_README.md`](tools/SFX_README.md) for the full 20-slot filename mapping.

## Building from Source
Requires **devkitPro** (`devkitARM`, `libnds`, `grit`, `mmutil`, `ndstool`):
- Build `romsel_dsimenutheme` (`dsimenu.srldr`) as usual via `make`.
- For subprojects (`settings`, `title`, `quickmenu`, `manual`, `imageview`), run `make bootloader bootstub` before `make -j$(nproc) dist` to avoid the `load_bin.h` race.
- See [`AGENTS.md`](AGENTS.md) for architecture notes and contributor guidelines, and [`README_UPSTREAM.md`](README_UPSTREAM.md) for the original TWiLight Menu++ README.

## Credits & License
- Base project: [DS-Homebrew/TWiLightMenu](https://github.com/DS-Homebrew/TWiLightMenu) and all TWiLight Menu++ contributors (based on commit `f40a056`).
- License: **GNU General Public License v3.0** — see [`LICENSE`](LICENSE).
