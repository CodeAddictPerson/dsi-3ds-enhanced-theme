#!/usr/bin/env python3
"""Build a custom 20-slot soundbank (sfx.bin) for TWiLight Menu++ 3DS Enhanced.

DMCA-safe workflow:
  No copyrighted audio is bundled in the repository or release binaries.
  Place your own 16-bit PCM .wav files into a folder (either friendly names
  listed in SAMPLES below, or original SE_CTR_*.wav names) and run this script
  inside WSL/devkitPro:

    python3 tools/build_sfx.py --src /path/to/your/wavs --out /path/to/sfx.bin

  Then copy the generated sfx.bin to your SD card:
    sd:/_nds/TWiLightMenu/extras/3ds_enhanced/sfx.bin
"""

import argparse
import os
import subprocess
import tempfile
import wave
from array import array

MMUTIL = "/opt/devkitpro/tools/bin/mmutil"
TARGET_RATE = 16000
BANK_LIMIT = 0x7D000  # 512,000 bytes (matches SoundControl::readSfxBank)

# (index, friendly_filename, ctr_alt_filename, max_seconds)
SAMPLES = [
    (0,  "startup.wav",      "SE_CTR_HOME_START.wav",          2.2),
    (1,  "wrong.wav",        "SE_CTR_COMMON_ERROR.wav",        0.9),
    (2,  "launch.wav",       "SE_CTR_HOME_START_EFFECT.wav",   1.4),
    (3,  "stop.wav",         "SE_CTR_COMMON_CANCEL.wav",       0.8),
    (4,  "switch.wav",       "SE_CTR_HOME_HOMEBUTTON.wav",     1.0),
    (5,  "select.wav",       "SE_CTR_HOME_ICON_SELECT.wav",    0.3),
    (6,  "back.wav",         "SE_CTR_COMMON_RETURN.wav",       0.6),
    (7,  "lid_close.wav",    "SE_CTR_HOME_POPUP_POWER.wav",    0.5),
    (8,  "lid_open.wav",     "SE_CTR_HOME_SD_INSERT.wav",      0.4),
    (9,  "folder_open.wav",  "SE_CTR_HOME_OPEN_FOLDER.wav",    0.8),
    (10, "folder_close.wav", "SE_CTR_HOME_CLOSE_FOLDER.wav",   0.6),
    (11, "icon_grab.wav",    "SE_CTR_HOME_ICON_GRAB.wav",      0.35),
    (12, "icon_drop.wav",    "SE_CTR_HOME_ICON_RELEASE.wav",   0.25),
    (13, "scroll.wav",       "SE_CTR_COMMON_SCROLL.wav",       0.15),
    (14, "edge.wav",         "SE_CTR_COMMON_NOMOVE.wav",       0.15),
    # Extended slots (15..19) added in 3DS Enhanced:
    (15, "dialog_open.wav",  "SE_CTR_MYMENU_IN.wav",           0.45),
    (16, "dialog_close.wav", "SE_CTR_MYMENU_OUT.wav",          0.45),
    (17, "ui_btn.wav",       "SE_CTR_HOME_SUB_MENU_BTN.wav",   0.3),
    (18, "page_switch.wav",  "SE_CTR_HOME_EX_ICON_SCROLL.wav", 0.5),
    (19, "value_change.wav", "SE_CTR_COMMON_SCROLL_LIST.wav",  0.15),
]


def read_mono(path):
    with wave.open(path, "rb") as w:
        ch = w.getnchannels()
        sw = w.getsampwidth()
        rate = w.getframerate()
        raw = w.readframes(w.getnframes())
    if sw != 2:
        raise ValueError(f"{path}: expected 16-bit PCM WAV, got {sw * 8}-bit")
    data = array("h")
    data.frombytes(raw)
    if ch == 2:
        mono = array("h", [0]) * (len(data) // 2)
        for i in range(len(mono)):
            mono[i] = (data[2 * i] + data[2 * i + 1]) // 2
        return mono, rate
    return data, rate


def trim_silence(data, rate):
    thr = 220
    s = 0
    while s < len(data) and abs(data[s]) < thr:
        s += 1
    e = len(data)
    while e > s and abs(data[e - 1]) < thr:
        e -= 1
    if s >= e:
        return data
    pre = int(0.008 * rate)
    post = int(0.025 * rate)
    return data[max(0, s - pre):min(len(data), e + post)]


def resample(data, src_rate, dst_rate):
    if src_rate == dst_rate:
        return data
    ratio = dst_rate / src_rate
    out_len = max(1, int(len(data) * ratio))
    out = array("h", [0]) * out_len
    last = len(data) - 1
    for i in range(out_len):
        pos = i / ratio
        i0 = int(pos)
        if i0 >= last:
            out[i] = data[last]
            continue
        frac = pos - i0
        v = data[i0] * (1.0 - frac) + data[i0 + 1] * frac
        out[i] = max(-32768, min(32767, int(v)))
    return out


def normalize_and_fade(data, rate):
    peak = max((abs(v) for v in data), default=0)
    if peak > 0:
        gain = (0.85 * 32767.0) / peak
        for i in range(len(data)):
            data[i] = max(-32768, min(32767, int(data[i] * gain)))
    fade_in = min(len(data) // 4, int(0.003 * rate))
    fade_out = min(len(data) // 3, int(0.015 * rate))
    for i in range(fade_in):
        data[i] = int(data[i] * (i / max(1, fade_in)))
    for i in range(fade_out):
        idx = len(data) - 1 - i
        data[idx] = int(data[idx] * (i / max(1, fade_out)))
    return data


def write_wav(path, data, rate):
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(rate)
        w.writeframes(data.tobytes())


def resolve_src(src_dir, friendly, alt):
    for name in (friendly, alt):
        p = os.path.join(src_dir, name)
        if os.path.isfile(p):
            return p
    raise FileNotFoundError(f"Missing sound file: expected {friendly} (or {alt}) in {src_dir}")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--src", required=True, help="Folder containing your 16-bit PCM .wav files")
    ap.add_argument("--out", required=True, help="Output sfx.bin path")
    ap.add_argument("--rate", type=int, default=TARGET_RATE, help="Target sample rate (default: 16000)")
    args = ap.parse_args()

    os.makedirs(os.path.dirname(os.path.abspath(args.out)), exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="sfx3ds_") as td:
        wavs = []
        for idx, friendly, alt, max_sec in SAMPLES:
            src_path = resolve_src(args.src, friendly, alt)
            data, rate = read_mono(src_path)
            data = trim_silence(data, rate)
            data = resample(data, rate, args.rate)
            max_frames = int(max_sec * args.rate)
            if len(data) > max_frames:
                data = data[:max_frames]
            data = normalize_and_fade(data, args.rate)
            out_wav = os.path.join(td, f"{idx:02d}_{friendly}")
            write_wav(out_wav, data, args.rate)
            wavs.append(out_wav)
            print(f"[{idx:02d}] {os.path.basename(src_path):34s} -> {len(data):5d} samples ({len(data)/args.rate:.2f}s)")

        cmd = [MMUTIL, "-d"] + wavs + [f"-o{args.out}"]
        subprocess.run(cmd, check=True)

    sz = os.path.getsize(args.out)
    print(f"\nBuilt {args.out}: {sz} B ({sz/1024:.1f} KB) / {BANK_LIMIT/1024:.0f} KB limit")
    if sz > BANK_LIMIT:
        raise RuntimeError(f"sfx.bin exceeds {BANK_LIMIT} byte limit! Lower --rate (e.g. 12000).")


if __name__ == "__main__":
    main()
