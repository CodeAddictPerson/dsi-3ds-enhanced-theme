# dsi-3ds-enhanced-theme

[![Latest Release](https://img.shields.io/github/v/release/CodeAddictPerson/dsi-3ds-enhanced-theme?style=flat-square&label=Release&color=34C759)](https://github.com/CodeAddictPerson/dsi-3ds-enhanced-theme/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/CodeAddictPerson/dsi-3ds-enhanced-theme/total?style=flat-square&label=Downloads&color=007AFF)](https://github.com/CodeAddictPerson/dsi-3ds-enhanced-theme/releases)
![Platform](https://img.shields.io/badge/Platform-Nintendo%20DSi%20%2F%20DSi%20XL-E60012?style=flat-square)
[![TWiLight Menu++](https://img.shields.io/badge/Based%20on-TWiLight%20Menu%2B%2B-5856D6?style=flat-square)](https://github.com/DS-Homebrew/TWiLightMenu)
[![License GPL v3](https://img.shields.io/badge/License-GPLv3-blue?style=flat-square)](LICENSE)

**Turn your Nintendo DSi / DSi XL menu into a real Nintendo 3DS HOME Menu!**  
An unofficial **TWiLight Menu++** mod adding a standalone **`3DS Enhanced`** theme — featuring a **zoomable 1–4 row grid**, **60 games per page**, locked 60 FPS stylus scrolling, authentic 3DS-style dialogs, and a custom 20-slot sound system — while keeping the stock **`Nintendo 3DS`** theme untouched.

> **Disclaimer:** This is an unofficial community modification of [DS-Homebrew/TWiLightMenu](https://github.com/DS-Homebrew/TWiLightMenu), licensed under **GNU GPL v3.0** (`LICENSE`). No copyrighted Nintendo firmware, ROMs, box art, or audio files are included in this repository or its releases.

## Before vs After (on Nintendo DSi)

| Before — Stock DSi Menu (1×1) | After — `3DS Enhanced` Theme (1–4 Rows) |
| :---: | :---: |
| ![Stock DSi Theme](docs/screenshots/before_stock_dsi.png) | ![3DS Enhanced Theme on DSi](docs/screenshots/after_3ds_enhanced_game.png) |

*Both run **TWiLight Menu++ on Nintendo DSi / DSi XL** (not a 3DS console) — transforming the boring 1×1 DSi strip into an authentic Nintendo 3DS HOME Menu experience.*

## Features
- **Zoomable 1–4 Row Sculpted Grid + 60 Games/Page:**
  - Switch live between **`3×1`** (`56 px`), **`4×2`** (`38 px`), default **`5×3`** (`32 px` 1×), and **`7×4`** (`20 px`) via the top-right **Zoom In / Zoom Out** pill with a smooth **10-frame ease-out morph** transition and symmetric pixel borders.
  - Raised 3DS-style plastic keycaps (`box_full`, `box_empty`, `folder`), scaled seafoam-mint pulsing cursor, side scroll arrow tabs, and dynamic rounded tray endcaps (no `↩` back tile clutter — press **`B`** to go up a folder).
  - **60 permanent `32×32` icon banks** + 1 animated `32×256` bank for the selected DSi-enhanced game (`~88 / 128 KB` Bank A VRAM, `~40 KB` headroom) — giving **locked 60 FPS 1:1 stylus swipe scrolling** across all 60 page items with zero border glitches, and remembers your preferred zoom level (`GRID_ROWS`).
- **3DS 9.0+ Seamless Top Bar:** Soft satin corner pills (`Home + Wrench` → `SELECT menu`; top-right `Zoom In / Zoom Out` with distinct pitch clicks) and clean pastel shortcut icons.
- **Context-Aware Bottom Bar:**
  - Valid game → **`Manual | Open`** (`Manual` opens per-game settings, same as `Y`).
  - Folder / no-Manual / empty slot → seamless full-width **`Open`** bar (0-VRAM glyph mask).
- **Redesigned `SELECT menu` & Per-Game Settings:** Clean `drawDbox()`-backed modal cards with seafoam focus pills, custom pixel icons, slim scrollbar, gentle BGM ducking, and full **D-pad + touch support** (including `remapButtons()`).
- **Smooth Box-Art Fade-In & Non-Blocking Browsing:** Defers `updateBoxArt()` and ROM checks during D-pad/stylus/`L`/`R` navigation (`10` frames / `~167 ms` after release) with IRQ D-pad latching and live abort, prioritizes `.png`/`TID` cover lookups, then fades in box art or a rounded top-screen preview card (with matching icon & clean banner title) over 8 ease-out frames.
- **Custom 20-Slot Audio System:** Loads optional user-supplied `sfx.bin` from the SD card and falls back cleanly to stock TWiLight Menu++ DSi SFX if missing.

## Installation (No Coding Required)

> **Tip:** Back up your existing `.srldr` files before replacing them so you can easily revert anytime.

1. Make sure you already have the **latest official version of TWiLight Menu++** installed on your SD card (DSi) or flashcard microSD.
2. Download the latest **`dsi-3ds-enhanced-theme-*.zip`** from the **[Latest Release](https://github.com/CodeAddictPerson/dsi-3ds-enhanced-theme/releases/latest)**.
3. **Extract the ZIP directly to the root of your SD card** and choose **Replace** when prompted (it contains the exact `_nds/TWiLightMenu/` folder structure with all 5 `.srldr` files: `dsimenu.srldr`, `settings.srldr`, `main.srldr`, `mainmenu.srldr`, and `imageview.srldr`).
4. Put the SD card back into your DSi / DSi XL, boot **TWiLight Menu++**, and switch the theme:
   - **Settings** → **GUI settings** → **User Interface** → **`3DS Enhanced`**
   - *(Alternative: set `THEME = 7` inside `SD:/_nds/TWiLightMenu/settings.ini`)*
5. *(Optional — Virtual Console users)* If you see a *Virtual Console add-on out of date* message, update the `extras/config.*.ini` files from the matching TWiLight Menu++ `Virtual Console (DSi or Flashcard)` add-on folder so GB/GBC/NES/SNES/etc. ROMs keep showing up.

## Custom Sound Effects (Optional)
To avoid distributing copyrighted Nintendo audio, **no proprietary sound bank is included** in public builds of `3DS Enhanced`.  
If you do not provide a custom `sfx.bin`, TWiLight Menu++ automatically falls back to its built-in DSi sound effects.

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

## Changelog & Known Issues
See [`CHANGELOG.md`](CHANGELOG.md) for version history, known issues, and planned improvements.

## Credits & License
- Base project: [DS-Homebrew/TWiLightMenu](https://github.com/DS-Homebrew/TWiLightMenu) and all TWiLight Menu++ contributors (based on commit `f40a056`).
- AI assistance: Built with **Google Antigravity** (model: **Gemini Helium High**).
- License: **GNU General Public License v3.0** — see [`LICENSE`](LICENSE).
