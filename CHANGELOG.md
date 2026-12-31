# Changelog

All notable changes to **dsi-3ds-enhanced-theme** are documented in this file.

## [v1.0.9] — 2026-12-31

Hotfix eliminating the remaining `2×` D-pad double-move bug when pressing a direction mid-box-art decode in the **3DS Enhanced** theme (`THEME = 7`).

### Fixed
- **Stale `keysrepeat` double-move after IRQ D-pad latch (`fileBrowse.cpp`):**
  - `libnds` `scanKeys()` populates `keysrepeat` on a fresh press and only `keysDownRepeat()` / `keysSetRepeat()` clears it. After replaying a latched press from `boxArtPendingKeys3DS`, the stale `keysrepeat` fired again on the next frame and moved the cursor twice.
  - Explicitly called `keysSetRepeat(15, 5)`, `(void)keysDown()`, and `(void)keysDownRepeat()` (plus `pressed = 0`) right after `scanKeys()` so 1 tap always moves exactly 1 slot while preserving normal hold-to-repeat after 15 frames.

## [v1.0.8] — 2026-12-31

Visual accuracy & pixel-symmetry polish release for the **3DS Enhanced** theme (`THEME = 7`), fixing cropped icon borders, asymmetric edge scaling, and tile keycap centering across all zoom levels.

### Fixed
- **Clipped right/bottom icon borders when scaling (`iconTitle.cpp`):**
  - Replaced `libnds` `glSpriteScale()` (`u2 = width - 1`, which dropped texels 30–31 on downscale and texel 31 on upscale) with `drawIconQuadScaled3DS()` using exact 12.4 fixed-point UV bounds while keeping `gCurrentTexture` in sync.
  - Added symmetric UV bounds so all 4 icon borders keep identical pixel thickness at every zoom level (`20 px`: 1 px edges, `38 px`: 1 px edges, `56 px`: 2 px edges).
- **Exact keycap centering across `1–4` rows (`graphics.cpp`):**
  - Replaced `glSpriteScale()` inside `drawTileBox()` with `glSprite()` under a scale matrix (`u2 = 64`, no `64/63` stretch) anchored to `box_full.grf` / `box_empty.grf` / `folder.grf`'s real inner flat-face center `(22, 22)`.
  - Tuned icon sizes to fit cleanly inside each sculpted keycap's `34×32` inner recess with balanced margins and zero bevel overlap: `3×1` (`56 px`, `iconOff = 8`), `4×2` (`38 px`, `iconOff = 6`), `5×3` (`32 px`, `iconOff = 4` exact 1:1), `7×4` (`20 px`, `iconOff = 4`).

## [v1.0.7] — 2026-12-31

Responsiveness & box-art loading release eliminating swallowed/doubled D-pad taps during SD cover decoding and speeding up top-screen cover appearance.

### Fixed
- **Swallowed / doubled D-pad taps during box-art load (`graphics.h/.cpp`, `ThemeTextures.cpp`, `fileBrowse.cpp`):**
  - Added a lightweight hardware-IRQ D-pad latch (`boxArtPendingKeys3DS`) inside `vBlankHandler()` so presses made mid-`lodepng::decode()` / `fread()` are never lost.
  - Aborted cover conversion/copy immediately when input arrives and flushed stale `keysDown()` edges via `scanKeys()` before replaying latched input so 1 tap always equals 1 exact move.
- **Faster box-art appearance (`fileBrowse.cpp`, `ThemeTextures.cpp`):**
  - Tuned `boxArtDelay3DS` to the ergonomic sweet spot of **`10` frames (`~167 ms`)** (down from `15` / `~250 ms`).
  - Reordered SD cover lookups to check **`TID.png` → `filename.png` → `TID.bmp` → `filename.bmp`** first to skip wasted lookups for `.png` covers.
  - Replaced `1,024` single-byte `fread()` calls for 8-bit BMP palettes with a single `1024`-byte `fread()`.

## [v1.0.6] — 2026-12-31

Bugfix & polish release fixing wrong preview-card icons for slots `15–59` on `1–3`-row views, adding clean preview-card titles, non-blocking browsing, zoom persistence, audio polish, and stylus touch support inside per-game settings.

### Fixed
- **Wrong top-screen preview icon for slots `15–59` on `1–3`-row views (`iconTitle.cpp`):** `getIconPixelsForPreview()` now reads all 60 permanent icon banks across every zoom level (`1–4` rows) instead of falling back to `pos % 15` on `1–3` rows.
- **Raw filename on top-screen preview card (`iconTitle.h/.cpp`, `fileBrowse.cpp`):** added `getPreviewTitleUtf8()` so fallback preview cards display the clean banner title instead of raw ROM filenames like `1164 - MegaMan ZX (E)(XenoP)`.
- **Non-blocking box art & ROM checks (`fileBrowse.cpp`):**
  - Main input loop now breaks immediately on any navigation/action press before running `updateBoxArt()` or `infoCheckTimer`.
  - Deferred SD box-art lookups for `KEY_TOUCH`, `KEY_L`, and `KEY_R` as well as D-pad, and added live `keysCurrent()` abort checks before each `access()` call (never swallowing `keysDown()` edge taps).
- **Oversized custom `sfx.bin` safety fix (`sound.cpp`):** strictly clamped `fread()` to `min(sfxDataSize, 0x7D000)` (500 KB maxmod limit).
- **Control & UI polish (`fileBrowse.cpp`, `graphics.cpp`, `ThemeTextures.h/.cpp`, `iconHandler.h/.cpp`):**
  - Reclaimed **`+2.0 KB` Bank A VRAM** by removing unused `folder_back.grf` (**`~88.0 / 128.0 KB`**, **`~40 KB`** headroom) and cleaned up dead `setIconZoomMode()` / 5-step swap code.
  - Dynamic drag-and-drop centering offset (`L.tileSize / 2 + tilePad`) across all `1–4` zoom levels.
  - `SELECT menu` now skips disabled pills on initial focus and D-pad wrap-around; guarded `resumeRotatingCubesVideo()` when no cubes video is loaded.
  - Pressing `B` at filesystem root safely plays `playWrong()` instead of calling `chdir("..")`.
  - Kept `CURPOS` inside the visible viewport while stylus-swiping so the bottom `Manual | Open` bar always matches a visible tile; stopped cancelling `zoomAnimActive` on cursor move.

### Added
- **Persistent zoom level (`fileBrowse.cpp`):** saves and restores `[3DS_THEME] GRID_ROWS` (`1–4`) in `settings.ini`.
- **Touch support in `perGameSettings()` & `remapButtons()` (`perGameSettings.cpp`):** tap pill rows to focus/adjust values (left = decrement, right = increment), tap scrollbar, tap Cheats footer area (`X`), or tap footer / outside card to close (`B`).
- **Audio & tactile polish (`streamingaudio.c`, `sound.h/.cpp`, `fileBrowse.cpp`, `perGameSettings.cpp`):**
  - Distinct **Zoom In** (higher pitch, `rate 1160`) vs **Zoom Out** (softer lower pitch, `rate 880`) clicks via `playZoom()`.
  - Gentle **BGM ducking** (~37% volume fade) while `SELECT menu` or `perGameSettings` is open.
  - Stereo `playUiBtn()` hooks on side scroll arrow tabs (`70` / `185`) plus dialog open/close and `playValueChange()` cues in `remapButtons()`.

## [v1.0.5] — 2026-12-26

Performance & smoothness release giving **all 4 zoom levels (`1–4` rows)** true locked 60 FPS stylus scrolling across all 60 games on a page, with zero swaps, zero clamps, and zero border glitches.

### Changed
- **60 permanent `32×32` icon banks at startup (`iconHandler.cpp`, `iconTitle.h/.cpp`, `graphics.cpp`, `fileBrowse.cpp`):**
  - Replaced dynamic bank swapping / `3 ↔ 4` VRAM reallocation with 60 permanent static `32×32` banks (`15` main + `6` peek + `39` zoom = `30.0 KB`) plus 1 dedicated `32×256` animated bank (`ICON_MOVING_BANK`, `4.0 KB`), keeping Bank A VRAM at **`~90.0 / 128.0 KB`** (**`~38 KB`** headroom).
  - Unselected grid icons display crisp static frame-0 icons (authentic to the real 3DS HOME Menu), while the **currently selected DSi-enhanced game** still plays its full 8-frame animation smoothly via `ICON_MOVING_BANK` when idle.
- **Instant zoom transitions (`1 ↔ 2 ↔ 3 ↔ 4`):** removed `setIconZoomMode()` VRAM teardown/reload when switching between 3 and 4 rows.
- **True 1:1 60 FPS stylus scrolling:** removed the drag clamp wall and 5-step swap overhead from `gesture == 1` — swiping across all 60 page items now tracks the stylus directly with zero lag or flicker.

## [v1.0.4] — 2026-12-26

Bugfix release eliminating the 1–3 frame border-icon swap glitch on real DSi XL hardware during stylus swiping and horizontal scrolling.

### Fixed
- **5-step GPU-fenced park-in-peek column swap (`graphics.h/.cpp`, `fileBrowse.cpp`):**
  - Replaced the single-step `MAIN` bank overwrite with a 5-step park-in-peek state machine (`depart → peek`, 2-vblank `swapGpuFence3DS` after `GFX_FLUSH = 0`, `arrive → MAIN`, commit + 2-vblank fence, prefetch outer peek).
  - Guarantees no `MAIN` or `PEEK` bank is ever overwritten while an active or latched DS 3D command list still references it, and no `PEEK` slot is overwritten while visible on screen (`18 px` exit offset in 3-row mode, `15 px` in 1–2-row modes).
- **Off-screen palette guard (`iconTitle.cpp`, `graphics.cpp`):**
  - Scoped `loadDeferredIconPalettes()` to the currently visible scroll window during `1–3`-row views and skipped off-screen/mid-swap palette writes so neighboring games never overwrite an active bank's palette.

## [v1.0.3] — 2026-12-26

Bugfix release smoothing out stylus drag/swipe icon loading at column borders.

### Fixed
- **Stylus swipe border-icon glitch (`fileBrowse.cpp`):**
  - Prefetched incoming columns at the half-column midpoint (`(sp + L.pitchX / 2) / L.pitchX`, matching the finger-release snap target) so VRAM finishes uploading before icons reach the screen edge.
  - Clamped `grid3DSScrollPx` to the currently loaded peek window (`[(committed - 1) * L.pitchX + 1, (committed + 1) * L.pitchX - 1]`) while an atomic VRAM swap (`pendingScrollCol3DS >= 0`) is pending, preventing fast swipes from dragging past loaded peek columns.

## [v1.0.2] — 2026-12-26

Feature & polish release bringing authentic 3DS HOME Menu zooming, smooth box-art fade-ins, 60 games per page, and cleaner modal/grid rendering.

### Added
- **Zoomable 1–4 row grid** via the top-right **Zoom In / Zoom Out** pill (`3×1` with `64×64` 2× icons, `4×2`, default `5×3`, and `7×4`) with a **60 FPS ease-out morph transition** (tiles, icons, sculpted mint cursor, and tray endcaps glide smoothly together).
- **Dynamic VRAM pool switching** for 4-row mode (`setIconZoomMode`): shrinks the 15 main banks from `32×256` to `32×32` static, freeing `52.5 KB` of Bank A VRAM so all **60** page items stay resident permanently (`~90 / 128 KB`, `~38 KB` headroom). Restores full 8-frame animated DSi icons when returning to 1–3 rows.
- **`60` games per page** in `3DS Enhanced` (divisible by 1, 2, 3, and 4 for clean full grids at every zoom level; stock themes remain at `40`/page). RAM `boxArtCache` stays capped to slots `0..39` so `40..59` never overlap the video buffer.
- **Smooth top-screen box-art & preview card fade-in** (`8`-frame ease-out, `~133 ms`) running strictly after `boxArtDelay3DS = 15` (no impact on D-pad responsiveness).
- **Removed `↩` (`..`) back tile from slot 0** in `3DS Enhanced` for a cleaner, authentic 3DS folder grid (`B` button still navigates up normally with `playFolderClose()`).

### Fixed
- **Column-border peek icon glitch:** staged main + peek icon uploads atomically (`iconStagingBusy` / `pendingScrollCol3DS`) and committed the new scroll column only once all destination banks are uploaded to VRAM.
- **Mid-fade frozen preview card:** cleared `rocketVideo_topVisible = false` in `drawGamePreviewCard()` and guarded `clearBoxArt()` so leaving a fading card immediately clears it with zero lag.
- **4-row flicker & bottom-bar flash:** spread `reloadIconPalettes()` safely across vblanks (`<= 10`/vblank with per-bank `vramSafeToUnmap()`), removed the opaque white zoom-pill dim overlay, and replaced `displayGameIcons = false` during `3 ↔ 4` swaps with `zoomModeSwapping` so the bottom `Open` bar stays steady.
- **Scaled cursor alignment & z-order:** replaced flat rectangles on 1/2/4-row views with the sculpted rounded `startbrdImage` sprite, fixed vertical centering (`offY` matched to `cursor.grf`/`box_empty.grf`), and drew side arrow tabs above the mint cursor.
- **Uniform `SELECT menu` dimming & divider leak:** restored `glColor` after tray `glBoxFilled` calls and kept the dimmed full-width `Open` bar drawn behind modals.
- **Top-screen folder preview card:** matched colors & stepped vertical gradient directly to `grf/folder.grf` with a slimmer card bottom bevel.
- **Broken `manual.srldr` in release package:** omitted the empty source-built `manual.srldr` (`515 KB`) from `v1.0.2` so installing this release never overwrites your official `20.4 MB` TWiLight Menu++ manual.

### Known Issues & Planned
- Top-bar **Community** icon is still a placeholder (not functional yet).
- Page indicator (`● ○ ○ ○ ○` / `1/3`) is planned for a future update.
- Grid zoom level is not yet persisted across reboots (resets to default `5×3`).
- `manual.srldr` is not bundled in this release — keep the official `manual.srldr` from TWiLight Menu++ so **Open Manual** works properly.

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
