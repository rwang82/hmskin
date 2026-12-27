#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Record a short interaction GIF of the Gallery demo for the README.

Drives the RESIDENT demo through its embedded agent service ( TCP
127.0.0.1:9321 ) - start demo.exe on the desktop first, then run this on
the VM:

    python tools\\make_demo_gif.py

Frames: chapter 1 ( toggle + radio ), chapter 2, chapter 3 ( live popup
open / closed ), chapter 4, then back to chapter 1. Saves
doc/img/demo.gif ( 1100x750, ~900 ms per frame ).
"""
import json
import os
import shutil
import socket
import time
from PIL import Image

BASE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUTDIR = os.path.join(BASE, "demo", "ARM64", "Debug")
SHOT = os.path.join(OUTDIR, "_mcp_shot.png")
SHOT2 = os.path.join(OUTDIR, "_mcp_shot2.png")
LIVE = os.path.join(OUTDIR, "hmskin_tree.live.json")
FRAMES = os.path.join(BASE, "doc", "img", "_gif_frames")
GIF = os.path.join(BASE, "doc", "img", "demo.gif")
PORT = 9321


def agent(op, timeout=10):
    with socket.create_connection(("127.0.0.1", PORT), timeout=3) as s:
        s.sendall((op + "\n").encode())
        buf = b""
        while b"\n" not in buf:
            c = s.recv(4096)
            if not c:
                break
            buf += c
    res = json.loads(buf.decode("utf-8", "replace").strip())
    if not res.get("ok"):
        raise RuntimeError("%s: %s" % (op, res.get("data")))
    return res.get("data", "")


def live_tree():
    before = os.path.getmtime(LIVE) if os.path.exists(LIVE) else 0
    agent("live")
    for _ in range(40):
        if os.path.exists(LIVE) and os.path.getmtime(LIVE) != before:
            time.sleep(0.2)
            return json.load(open(LIVE, encoding="utf-8-sig"))["hmskin_tree"]
        time.sleep(0.1)
    raise RuntimeError("live tree did not refresh")


def center(nodes, kid):
    n = next((n for n in nodes if n["id"] == kid), None)
    if not n or not n.get("rect"):
        raise RuntimeError("node %d not found" % kid)
    r = n["rect"]
    return (r["l"] + r["r"]) // 2, (r["t"] + r["b"]) // 2


def click(x, y, wait=0.7):
    agent("click %d,%d" % (x, y))
    time.sleep(wait)


def grab(seq, screen=False):
    before = os.path.getmtime(SHOT2 if screen else SHOT)
    agent("shotscreen" if screen else "shot")
    for _ in range(40):
        p = SHOT2 if screen else SHOT
        if os.path.getmtime(p) != before:
            time.sleep(0.15)
            dst = os.path.join(FRAMES, "f%02d.png" % seq)
            shutil.copy(p, dst)
            return dst
        time.sleep(0.1)
    raise RuntimeError("screenshot did not refresh")


def main():
    os.makedirs(FRAMES, exist_ok=True)
    for f in os.listdir(FRAMES):
        os.remove(os.path.join(FRAMES, f))
    seq = 0

    # chapter 1: toggle + radio
    click(141, 23, 0.8)
    nodes = live_tree()
    grab(seq); seq += 1
    click(*center(nodes, 48), wait=0.6); grab(seq); seq += 1
    click(*center(nodes, 50), wait=0.6); grab(seq); seq += 1

    # chapter 2
    click(407, 23, 0.9); grab(seq); seq += 1

    # chapter 3 + the live popup ( a separate hwnd -> desktop capture )
    click(673, 23, 0.9); grab(seq); seq += 1
    nodes = live_tree()
    click(*center(nodes, 70), wait=1.0); grab(seq, screen=True); seq += 1
    agent("click 600,600"); time.sleep(0.8); grab(seq, screen=True); seq += 1

    # chapter 4, then let one drip land
    click(939, 23, 0.9); grab(seq); seq += 1
    time.sleep(6.5); grab(seq); seq += 1

    # back to chapter 1 so the loop reads as a loop
    click(141, 23, 0.9); grab(seq); seq += 1

    frames = [Image.open(os.path.join(FRAMES, n)).convert("RGB")
              for n in sorted(os.listdir(FRAMES))]
    frames[0].save(GIF, save_all=True, append_images=frames[1:],
                   duration=900, loop=0, optimize=True)
    print("wrote", GIF, len(frames), "frames",
          os.path.getsize(GIF) // 1024, "KB")


if __name__ == "__main__":
    main()
