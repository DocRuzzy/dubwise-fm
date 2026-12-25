#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Dubwise FM contributors
"""The firmware hubs' card picture (the owner's pick, 2026-12-25), as app/docs/img/hub-card.png: the splash's mark and
name over a real screen, SHOW with throws in the air (card.txt, played in the host simulator).
The hubs want a square PNG, at least 240 x 240 and at most 2 MiB (base/docs/FIRMWARE-JSON.md).
Usage: ./build.sh --host, then python3 -I tools/art/mkcard.py
"""
import glob
import os
import subprocess
import tempfile

from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
IMG = os.path.join(ROOT, "app", "docs", "img")
CREAM, INK, ORANGE, FRAME = (238, 226, 205), (20, 22, 30), (242, 120, 72), (18, 18, 20)


def font(weight, size):
    return ImageFont.truetype(os.path.join(ROOT, "base", "assets", "fonts", f"BarlowSemiCondensed-{weight}.ttf"), size)


def colour(im):
    return sum(n * (max(c) - min(c)) for n, c in im.getcolors(240 * 240))


def main():
    with tempfile.TemporaryDirectory() as tmp:
        subprocess.run([os.path.join(ROOT, "app", "build", "host", "dubwise_host"),
                        os.path.join(ROOT, "tools", "art", "card.txt"), tmp], check=True, stdout=subprocess.DEVNULL)
        shots = [Image.open(f).convert("RGB") for f in sorted(glob.glob(os.path.join(tmp, "k*.png")))]
    screen = max(shots, key=colour)
    card = Image.new("RGB", (960, 960), CREAM)
    d = ImageDraw.Draw(card)
    mark = Image.open(os.path.join(IMG, "splash.png")).convert("RGB").crop((36, 8, 204, 150))
    mark = mark.resize((mark.width * 4, mark.height * 4), 0).filter(ImageFilter.ModeFilter(9))
    card.paste(mark.resize((284, 240), Image.LANCZOS), (40, 34))
    d.text((345, 30), "DUBWISE", font=font("Bold", 156), fill=INK)
    d.text((352, 196), "THE MIXING DESK IS THE INSTRUMENT", font=font("SemiBold", 34), fill=ORANGE)
    d.rounded_rectangle((162, 302, 798, 938), 22, fill=FRAME)
    card.paste(screen.resize((600, 600), 0), (180, 320))
    card.save(os.path.join(IMG, "hub-card.png"), optimize=True)


main()
