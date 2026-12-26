# Custom Sound Effects (`3DS Enhanced`)

To avoid distributing copyrighted Nintendo audio, **no proprietary sound bank is included** in public builds of `3DS Enhanced`.  
If you do not provide a custom `sfx.bin`, TWiLight Menu++ automatically falls back to its built-in DSi sound effects.

## SD Card Location
Place your compiled soundbank at:

```text
sd:/_nds/TWiLightMenu/extras/3ds_enhanced/sfx.bin
```

*(Flashcard users: `fat:/_nds/TWiLightMenu/extras/3ds_enhanced/sfx.bin`)*

No recompilation of `dsimenu.srldr` is required — just drop `sfx.bin` onto your SD card!

## Building `sfx.bin`
Put your own 16-bit PCM `.wav` files in a folder (for example `custom_sfx/`) using either the friendly names or the original `SE_CTR_*.wav` names below, then run (inside WSL / devkitPro with `mmutil` installed):

```bash
python3 tools/build_sfx.py --src ./custom_sfx --out ./sfx.bin
```

The script automatically converts to mono, trims silence, resamples to `16 kHz`, normalizes loudness, adds short fades, and packs all 20 slots under the `500 KB` maxmod soundbank limit.

## Required File Mapping (20 slots)
| Slot | Friendly Name | Alternative Name | Trigger |
| ---: | --- | --- | --- |
| 0 | `startup.wav` | `SE_CTR_HOME_START.wav` | Menu startup |
| 1 | `wrong.wav` | `SE_CTR_COMMON_ERROR.wav` | Error / disabled button |
| 2 | `launch.wav` | `SE_CTR_HOME_START_EFFECT.wav` | Launch game / app |
| 3 | `stop.wav` | `SE_CTR_COMMON_CANCEL.wav` | Stop / cancel |
| 4 | `switch.wav` | `SE_CTR_HOME_HOMEBUTTON.wav` | Mode / device switch |
| 5 | `select.wav` | `SE_CTR_HOME_ICON_SELECT.wav` | Move cursor |
| 6 | `back.wav` | `SE_CTR_COMMON_RETURN.wav` | Back / cancel |
| 7 | `lid_close.wav` | `SE_CTR_HOME_POPUP_POWER.wav` | Close lid |
| 8 | `lid_open.wav` | `SE_CTR_HOME_SD_INSERT.wav` | Open lid |
| 9 | `folder_open.wav` | `SE_CTR_HOME_OPEN_FOLDER.wav` | Open folder |
| 10 | `folder_close.wav` | `SE_CTR_HOME_CLOSE_FOLDER.wav` | Close folder |
| 11 | `icon_grab.wav` | `SE_CTR_HOME_ICON_GRAB.wav` | Pick up tile (drag mode) |
| 12 | `icon_drop.wav` | `SE_CTR_HOME_ICON_RELEASE.wav` | Drop tile (drag mode) |
| 13 | `scroll.wav` | `SE_CTR_COMMON_SCROLL.wav` | Scroll grid column |
| 14 | `edge.wav` | `SE_CTR_COMMON_NOMOVE.wav` | Hit grid boundary |
| 15 | `dialog_open.wav` | `SE_CTR_MYMENU_IN.wav` | Open `SELECT menu` / `Manual` |
| 16 | `dialog_close.wav` | `SE_CTR_MYMENU_OUT.wav` | Close `SELECT menu` / `Manual` |
| 17 | `ui_btn.wav` | `SE_CTR_HOME_SUB_MENU_BTN.wav` | Top-bar icon buttons |
| 18 | `page_switch.wav` | `SE_CTR_HOME_EX_ICON_SCROLL.wav` | Switch page (`L` / `R` / arrow) |
| 19 | `value_change.wav` | `SE_CTR_COMMON_SCROLL_LIST.wav` | Change setting value (`←` / `→`) |

> Add `custom_sfx/` and any generated `sfx.bin` to `.gitignore` before pushing to a public repository.
