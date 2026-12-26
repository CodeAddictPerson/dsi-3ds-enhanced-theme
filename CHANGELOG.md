# Changelog

All notable changes to **dsi-3ds-enhanced-theme** are documented in this file.

## [v1.0.1] — 2026-12-26

Bugfix release addressing real DSi XL audio & D-pad feedback.

### Fixed
- **Silent custom `sfx.bin`:** added the missing `-d` (Nintendo DS format) flag to `mmutil` in `tools/build_sfx.py` (previously built a GBA-format bank that was silent on DSi).
- **D-pad hold speed & dropped rapid double-taps on real DSi XL:**
  - Tuned repeat speed in `3DS Enhanced` from `keysSetRepeat(10, 2)` to `keysSetRepeat(15, 5)` for smoother, more controlled scrolling.
  - Raised `boxArtDelay3DS` from `6` to `15` frames (`~250 ms`), reset it inside `move3DSCursor()`, and guaranteed `held |= (pressed & DPAD)` so rapid taps are never swallowed by SD box-art reads.

## [v1.0.0] — 2026-12-26

First public release of the **`3DS Enhanced`** theme (`THEME = 7`) for **TWiLight Menu++** on Nintendo DSi / DSi XL (based on `DS-Homebrew/TWiLightMenu` commit `f40a056`).

### Added
- Standalone **`3DS Enhanced`** theme option (`THEME = 7`) keeping stock **`Nintendo 3DS`** (`THEME = 1`) untouched.
- **5×3 sculpted 3D grid** with symmetric centering (`GRID3DS_ORIGIN_X = 20`), glowing seafoam-mint cursor, rounded `folder_back` (`↩`) icon, and dynamic rounded tray endcaps.
- **Smooth edge-peek scrolling** (`col = -1..5`, 16 px peek left/right, zero pop-in) using 6 static `32×32` peek icon banks (`+3.0 KB` Bank A VRAM → `113.5 / 128.0 KB`).
- **3DS 9.0+ seamless top bar** with satin corner pills and pastel sticker icons.
- **Context-aware bottom bar:** `Manual | Open` for valid games (`Manual` opens per-game settings / `Y`); seamless full-width `Open` for folders, `↩`, no-Manual items, and empty slots.
- **Redesigned `SELECT menu` & per-game settings (`Manual` / `Y`):** clean `drawDbox()`-backed 3DS modal cards with seafoam focus pills, custom pixel icons, slim scrollbar, and full D-pad + touch support.
- **Custom 20-slot audio system** (`sound.h` / `sound.cpp`): loads optional external `sd:/_nds/TWiLightMenu/extras/3ds_enhanced/sfx.bin` (with `tools/build_sfx.py` and `tools/SFX_README.md`) and falls back cleanly to built-in TWiLight Menu++ DSi SFX.
- Ready-to-extract SD card release ZIP (`dsi-3ds-enhanced-theme-v1.0.0.zip`).

### Fixed
- **D-pad hold stutter on real DSi XL hardware:** deferred `updateBoxArt()` SD `access()` + PNG decode while D-pad is held (`6` frames after release).
- **Empty-slot & folder bottom bar:** removed awkward vertical divider and hidden `Manual` ghost label.
- **Per-game settings clipping:** raised title `4 px`, removed redundant filename clutter, and expanded to 3 spacious pill rows with no footer overlap.

### Known Issues & Planned
- Page indicator (`● ○ ○ ○ ○` / `1/5`) and next-page arrow cue are not implemented yet.
- Top-bar **Community** and **Zoom** icons are currently placeholders (not functional yet).
- Tested on real **Nintendo DSi XL** hardware; running smoothly with no major issues reported so far.
