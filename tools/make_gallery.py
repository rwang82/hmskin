#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Compose the README gallery from the four chapter goldens.

The goldens in tools/golden/e2e_ch1..4.png are captured by
``python tools\\e2e_test.py --gold`` against a running demo ( desktop
session ). This script tiles them 2x2 into doc/img/demo_gallery_all.png
and refreshes the per-chapter copies used by the READMEs.

Run on the VM ( PIL is already there for the e2e suite ):

    python tools\\make_gallery.py
"""
import os
from PIL import Image

BASE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GOLDEN = os.path.join(BASE, "tools", "golden")
IMG = os.path.join(BASE, "doc", "img")


def main():
    imgs = [Image.open(os.path.join(GOLDEN, "e2e_ch%d.png" % i)).convert("RGB")
            for i in (1, 2, 3, 4)]
    w, h = imgs[0].size
    gap = 14
    out = Image.new("RGB", (w * 2 + gap, h * 2 + gap), (11, 14, 18))
    out.paste(imgs[0], (0, 0))
    out.paste(imgs[1], (w + gap, 0))
    out.paste(imgs[2], (0, h + gap))
    out.paste(imgs[3], (w + gap, h + gap))
    out.save(os.path.join(IMG, "demo_gallery_all.png"), optimize=True)
    imgs[0].save(os.path.join(IMG, "demo_gallery.png"), optimize=True)
    imgs[2].save(os.path.join(IMG, "demo_gallery_menus.png"), optimize=True)
    imgs[3].save(os.path.join(IMG, "demo_gallery_scrolling.png"), optimize=True)
    print("gallery written to", IMG, out.size)


if __name__ == "__main__":
    main()
