#!/usr/bin/env python3
"""Builds the ATRAC3+ decoder of FFmpeg as a small wasm module (platform/lab/at3/at3.c), with which the event editor plays the music of the game from the author's disc.

usage: at3_build.py OUT.wasm [--ffmpeg SOURCES]      needs clang and wasm-ld with wasm32, and git the first time
The sources of FFmpeg (LGPL 2.1 or later) are not in this repository: they are fetched at the tag below into build/ffmpeg/at3-src. build() gives None when a tool or the sources are missing.
"""
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HERE = ROOT / "platform/lab/at3"
TAG = "n7.1.1"
SOURCES = ROOT / "build/ffmpeg/at3-src"
PARTS = ["libavcodec/atrac3plus.c", "libavcodec/atrac3plusdec.c", "libavcodec/atrac3plusdsp.c", "libavcodec/atrac.c", "libavcodec/sinewin.c", "libavcodec/vlc.c", "libavutil/float_dsp.c",
         "libavutil/log2_tab.c", "libavutil/reverse.c", "libavutil/tx.c", "libavutil/tx_float.c"]


def tool(name):
    emsdk = os.environ.get("EMSDK")
    for folder in ([Path(emsdk) / "upstream/bin"] if emsdk else []):
        if (folder / name).exists():
            return str(folder / name)
    return shutil.which(name) or next((p for v in range(22, 13, -1) if (p := shutil.which(f"{name}-{v}"))), None)


def sources():
    """The folder with FFmpeg's sources, fetched when it is not there yet; None without them."""
    if (SOURCES / PARTS[0]).exists():
        return SOURCES
    shutil.rmtree(SOURCES, ignore_errors=True)
    SOURCES.parent.mkdir(parents=True, exist_ok=True)
    try:
        subprocess.run(["git", "clone", "-q", "--depth", "1", "--filter=blob:none", "--sparse", "--branch", TAG, "-c", "advice.detachedHead=false", "https://github.com/FFmpeg/FFmpeg.git", str(SOURCES)], check=True, timeout=300)
        subprocess.run(["git", "-C", str(SOURCES), "sparse-checkout", "set", "libavcodec", "libavutil", "compat"], check=True, timeout=300)
    except (OSError, subprocess.SubprocessError):
        return None
    return SOURCES if (SOURCES / PARTS[0]).exists() else None


def build(out, folder=None):
    clang, linker = tool("clang"), tool("wasm-ld")
    if clang is None or linker is None:
        return None
    folder = Path(folder) if folder else sources()
    if folder is None:
        return None
    flags = ["--target=wasm32", "-O2", "-ffreestanding", "-fno-math-errno", "-fvisibility=hidden", "-std=gnu11", "-w", "-DHAVE_AV_CONFIG_H", "-ffunction-sections", "-fdata-sections",
             "-I", str(HERE / "shim"), "-I", str(folder)]
    with tempfile.TemporaryDirectory() as tmp:
        objects = []
        for i, source in enumerate([HERE / "at3.c", *(folder / p for p in PARTS)]):
            objects.append(f"{tmp}/{i}.o")
            subprocess.run([clang, *flags, "-c", str(source), "-o", objects[-1]], check=True)
        subprocess.run([linker, "--no-entry", "--gc-sections", "--export-dynamic", "--export=__heap_base", "-z", "stack-size=262144", *objects, "-o", str(out)], check=True)
    return Path(out)


def main(argv):
    if len(argv) not in (2, 4):
        print(__doc__)
        return 2
    made = build(argv[1], argv[3] if len(argv) == 4 else None)
    print(f"built: {made}, {made.stat().st_size} bytes" if made else "NOT BUILT: clang, wasm-ld or the sources of FFmpeg are missing")
    return 0 if made else 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
