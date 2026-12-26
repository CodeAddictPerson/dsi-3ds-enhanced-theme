# AGENTS.md — TWiLight Menu++ `3DS Enhanced` Theme

Compact contributor & AI-agent guide for the **`3DS Enhanced`** (`THEME = 7`) mod of TWiLight Menu++.

## Core Rules
- **Keep stock `THEME = 1` (`themes/3ds/light/`) untouched.** Gate all custom code and assets behind `ms().is3DSEnhanced()` (`THEME = 7`, `themes/3ds_enhanced/light/`).
- **Keep the repo and binaries DMCA-clean.** Never commit or embed copyrighted Nintendo audio (e.g., `sfx.bin`, `SE_CTR_*.wav`, `custom_sfx/`) into `nitrofiles/themes/3ds_enhanced/light/sound/`.
- **Build with devkitPro ARM9 (`build-dsimenu` / `make`).** In subprojects (`settings`, `title`, `quickmenu`, `manual`, `imageview`), run `make bootloader bootstub` before `make -j$(nproc) dist` to avoid the `load_bin.h` race.
- **Keep real-hardware headers intact.** `dsimenu.srldr` must stay `SRLA` / `maker='01'` / `unit=3` for real DSi hardware. Only patch a separate test copy (e.g., `####`, `maker='00'`, `unit=0`, updated header CRC16) when previewing in melonDS DS mode.
- **Never call `logPrint()` inside `vBlankHandler()` or IRQ paths** (causes FAT corruption and ARM9 freeze).
- **Use PowerShell-safe syntax on Windows** (avoid `&&`/`||` on PowerShell 5.1) and run Python helpers inside your devkitPro/WSL environment.

## Key Paths (Repo-Relative)
- Source: `TWiLightMenu/romsel_dsimenutheme/arm9/source/`
- Theme assets: `TWiLightMenu/romsel_dsimenutheme/nitrofiles/themes/3ds_enhanced/light/`
- Output binary (DSi): `TWiLightMenu/7zfile/_nds/TWiLightMenu/dsimenu.srldr`
- Audio tools & docs: `tools/build_sfx.py`, `tools/SFX_README.md`

## DMCA-Safe Audio System (20 Slots)
- **Files:** `sound.h`, `sound.cpp` (`MSL_NSAMPS_BASE=7`, `LID=9`, `FULL=15`, `EXT=20`).
- **Load priority (`ms().is3DSEnhanced()`):**
  1. External SD/flashcard: `sd:/_nds/TWiLightMenu/extras/3ds_enhanced/sfx.bin` (or `fat:/...`)
  2. Optional embedded: `TFN_SOUND_EFFECTBANK` *(omitted in clean public builds)*
  3. Fallback: `TFN_DEFAULT_SOUND_EFFECTBANK` (stock TWiLight Menu++ DSi SFX)
- **Safe fallbacks on older/DSi banks:** `playDialogOpen`→`playSelect`, `playDialogClose`→`playBack`, `playUiBtn`→`playSelect`, `playPageSwitch`→`playSwitch`, `playValueChange`→`playSelect` (`playFolder*`/`playGrab`/`playDrop`/`playScroll`/`playEdge` also fall back).
- **Slots 0–14:** `startup`, `wrong`, `launch`, `stop`, `switch`, `select`, `back`, `lid_close`, `lid_open`, `folder_open`, `folder_close`, `icon_grab`, `icon_drop`, `scroll`, `edge`.
- **Slots 15–19:** `dialog_open`, `dialog_close`, `ui_btn`, `page_switch`, `value_change`.
- **Hook sites:** `fileBrowse.cpp` (`selectMenu` open/close, `previousPage`/`nextPage` stereo panned `55`/`200`, top-bar icons `playUiBtn`) and `perGameSettings.cpp` (open/close, `←`/`→` `playValueChange`).
- **Build custom `sfx.bin` (500 KB maxmod limit):**
  ```bash
  python3 tools/build_sfx.py --src ./custom_sfx --out ./sfx.bin
  ```
  Copy `sfx.bin` to `sd:/_nds/TWiLightMenu/extras/3ds_enhanced/sfx.bin` (no recompile needed). See `tools/SFX_README.md` for filenames.

## Implemented UI & Performance (`3DS Enhanced`)
- **5×3 grid + edge peek (`iconHandler.h/.cpp`, `iconTitle.h/.cpp`, `graphics.cpp`, `fileBrowse.cpp`):**
  - Symmetric `GRID3DS_ORIGIN_X = 20`, pitch `44×44`, draws `col = -1..5` (16 px peek left/right, zero pop-in).
  - 6 static `32×32` peek banks (`+3.0 KB` Bank A VRAM → **`113.5 / 128.0 KB`**, `14.5 KB` headroom).
- **Bottom bar:** valid game = `Manual | Open` (`Manual` → `perGameSettings` / `KEY_Y`); folder/`↩`/no-Manual = full-width seamless `Open` (`x = 0..255`, 0-VRAM `kOpenLabel3DS` mask); empty slot = dimmed full-width `Open`.
- **Top-left Home+Wrench pill & `SELECT`:** opens `drawDbox()`-backed 3DS `SELECT menu` (4 pills: `DSi Menu`, `TWLMenu++ Settings`, `Slot-1 / SD`, `Open Manual`; no `Start GBA Mode`; disabled preview in DS mode).
- **`perGameSettings` (`Manual` / `Y`):** `drawDbox()`-backed 3-row pill layout (`y = 79, 102, 125`), title raised `4 px`, single muted `TID - SDK` line, slim scrollbar if > 3 ops.
- **D-pad hold fix (`fileBrowse.cpp`):** `updateBoxArt()` deferred while D-pad is held (`boxArtDelay3DS = 6` frames after release) to avoid SD `access()` + PNG decode stutter on real DSi hardware.

## Common Gotchas
- **melonDS `FolderSync = true`:** close melonDS completely before editing `settings.ini` inside the synced SD folder (Reset can overwrite it from the `.bin` image).
- **melonDS DSi Experimental mode:** hangs on `CMD3 on SD card: TODO` (emulator limit). Use DS mode (`ConsoleType = 0`) for UI preview.
- **Virtual Console add-on:** requires the 29 `extras/config.*.ini` files from `7zfile/Virtual Console (DSi or Flashcard)` alongside the emulators to avoid the outdated add-on notice.
- **Open backlog:** page indicator (`● ○ ○ ○ ○` / `1/5`) and next-page arrow cue.
