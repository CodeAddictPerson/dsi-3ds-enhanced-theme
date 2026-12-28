# dsi-3ds-enhanced-theme

[![Latest Release](https://img.shields.io/github/v/release/CodeAddictPerson/dsi-3ds-enhanced-theme?style=flat-square&label=Release&color=34C759)](https://github.com/CodeAddictPerson/dsi-3ds-enhanced-theme/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/CodeAddictPerson/dsi-3ds-enhanced-theme/total?style=flat-square&label=Downloads&color=007AFF)](https://github.com/CodeAddictPerson/dsi-3ds-enhanced-theme/releases)
![Platform](https://img.shields.io/badge/Platform-Nintendo%20DSi%20%2F%20DSi%20XL-E60012?style=flat-square)
[![TWiLight Menu++](https://img.shields.io/badge/Based%20on-TWiLight%20Menu%2B%2B-5856D6?style=flat-square)](https://github.com/DS-Homebrew/TWiLightMenu)
[![License GPL v3](https://img.shields.io/badge/License-GPLv3-blue?style=flat-square)](LICENSE)

**Turn your Nintendo DSi / DSi XL menu into a real Nintendo 3DS HOME Menu!**  
An unofficial **TWiLight Menu++** mod adding a standalone **`3DS Enhanced`** theme — featuring a sculpted 5×3 grid with smooth edge-peek scrolling, authentic 3DS-style dialogs, and a custom 20-slot sound system — while keeping the stock **`Nintendo 3DS`** theme untouched.

> **Disclaimer:** This is an unofficial community modification of [DS-Homebrew/TWiLightMenu](https://github.com/DS-Homebrew/TWiLightMenu), licensed under **GNU GPL v3.0** (`LICENSE`). No copyrighted Nintendo firmware, ROMs, box art, or audio files are included in this repository or its releases.

## Before vs After (on Nintendo DSi)

| Before — Stock DSi Menu (1×1) | After — `3DS Enhanced` Theme (5×3) |
| :---: | :---: |
| ![Stock DSi Theme](docs/screenshots/before_stock_dsi.png) | ![3DS Enhanced Theme on DSi](docs/screenshots/after_3ds_enhanced_game.png) |

*Both run **TWiLight Menu++ on Nintendo DSi / DSi XL** (not a 3DS console) — transforming the boring 1×1 DSi strip into an authentic Nintendo 3DS HOME Menu experience.*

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
- **Custom 20-Slot Audio System:** Loads optional user-supplied `sfx.bin` from the SD card and falls back cleanly to stock TWiLight Menu++ DSi SFX if missing.

## Installation (No Coding Required)

> **Tip:** Back up your existing `.srldr` files before replacing them so you can easily revert anytime.

1. Make sure you already have a recent version of **TWiLight Menu++** installed on your SD card (DSi) or flashcard microSD.
2. Download the latest **`dsi-3ds-enhanced-theme-*.zip`** from the **[Latest Release](https://github.com/CodeAddictPerson/dsi-3ds-enhanced-theme/releases/latest)**.
3. **Extract the ZIP directly to the root of your SD card** and choose **Replace** when prompted (it contains the exact `_nds/TWiLightMenu/` folder structure with all 6 `.srldr` files: `dsimenu.srldr`, `settings.srldr`, `main.srldr`, `mainmenu.srldr`, `manual.srldr`, and `imageview.srldr`).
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
