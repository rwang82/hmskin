#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
hmskin e2e interaction regression suite.

Drives the RESIDENT demo through its embedded agent service
( TCP 127.0.0.1:9321, see demo.cpp ) and asserts three layers:

  structure   live_tree keelobj visibility per chapter
  appearance  per-chapter golden images ( tools/golden/e2e_ch*.png )
  behavior    EVT log lines via the "evtlog" agent op

Run ON THE VM in an interactive session, demo started by hand:

  python tools\\e2e_test.py --gold    capture the 4 chapter baselines
  python tools\\e2e_test.py           full suite

Exit code 0 = pass ( CI friendly ). v2 backlog: keyboard drives ( no
key op yet ) and wheel drives ( synthetic posts proved unreliable ).

Note: chapter goldens tolerate the small toggle/radio state residue a
previous run leaves behind ( pill/dot pixels are ~0.1% of the window,
tolerance is 3% ) - no state reset needed between runs.
"""
import argparse
import json
import os
import re
import shutil
import socket
import sys
import time

REPO   = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUTDIR = os.path.join(REPO, "demo", "ARM64", "Debug")   # the demo builds under its own directory
GOLDEN = os.path.join(REPO, "tools", "golden")
SHOT   = os.path.join(OUTDIR, "_mcp_shot.png")
SHOT2  = os.path.join(OUTDIR, "_mcp_shot2.png")
LIVE   = os.path.join(OUTDIR, "hmskin_tree.live.json")
PORT   = 9321

DEMO_NOT_RUNNING = ("demo is not running - start it by double-clicking demo.exe "
                    "( demo\\ARM64\\Debug ) on the desktop, then retry")

# main tab strip = keelobj K4, client (8,6)-(1072,40), four equal tabs
TABS = [(141, 23), (407, 23), (673, 23), (939, 23)]

# per-chapter representative keelobj sets ( from arrChapterGroups in demo.cpp )
CH_SETS = {
    1: ( {3, 10, 11, 29, 48, 49},   {21, 22, 27, 2, 38, 47} ),
    2: ( {21, 22, 52},              {3, 27, 2, 38} ),
    3: ( {27, 63, 70},              {3, 21, 2, 38} ),
    4: ( {2, 28, 38, 47},           {3, 21, 27} ),
}

# menu bar item 1 in CLIENT coords: the bar sits directly above the client
# origin ( window y 54..80, per the rootmenu handler's own window mapping ),
# items are 60px wide from the left border. click at client (20,-13).
MENU_ITEM1 = (20, -13)
# a real-input click here ( empty client area ) closes the modal popup
MENU_DISMISS = (300, 300)


def agent(op, timeout=10):
    """one request/response line to the demo's agent service."""
    with socket.create_connection(("127.0.0.1", PORT), timeout=3) as sock:
        sock.sendall((op + "\n").encode("utf-8"))
        buf = b""
        while b"\n" not in buf:
            chunk = sock.recv(4096)
            if not chunk:
                break
            buf += chunk
    line = buf.decode("utf-8", errors="replace").strip()
    res = json.loads(line)
    if not res.get("ok"):
        raise RuntimeError("agent %s: %s" % (op, res.get("data")))
    return res.get("data", "")


def _wait_mtime(path, before, timeout=10):
    deadline = time.time() + timeout
    while time.time() < deadline:
        if os.path.exists(path) and os.path.getmtime(path) != before:
            time.sleep(0.2)   # let the write finish
            return True
        time.sleep(0.15)
    return False


def screenshot():
    before = os.path.getmtime(SHOT) if os.path.exists(SHOT) else 0
    agent("shot")
    if not _wait_mtime(SHOT, before):
        raise RuntimeError("screenshot file did not refresh")
    return SHOT


_cap_seq = 0

def screenshot_screen():
    """desktop capture for interaction pixel diffs, returns a UNIQUE path:
    the demo overwrites one fixed png, comparing it against itself is
    always zero. requires the demo on top ( the "raise" preamble op )."""
    global _cap_seq
    before = os.path.getmtime(SHOT2) if os.path.exists(SHOT2) else 0
    agent("shotscreen")
    if not _wait_mtime(SHOT2, before):
        raise RuntimeError("screen capture file did not refresh")
    _cap_seq += 1
    dst = os.path.join(OUTDIR, "_e2e_cap%d.png" % _cap_seq)
    shutil.copy(SHOT2, dst)
    return dst


def live_tree():
    before = os.path.getmtime(LIVE) if os.path.exists(LIVE) else 0
    agent("live")
    if not _wait_mtime(LIVE, before):
        raise RuntimeError("live tree file did not refresh")
    return json.load(open(LIVE, encoding="utf-8-sig"))["hmskin_tree"]


def click(x, y):
    agent("click %d,%d" % (x, y))
    time.sleep(0.4)


def ncclick(x, y):
    agent("ncclick %d,%d" % (x, y))
    time.sleep(0.6)


def rclick(x, y):
    agent("rclick %d,%d" % (x, y))
    time.sleep(0.6)


def node_center(nodes, kid):
    n = next((n for n in nodes if n["id"] == kid), None)
    if not n or not n.get("rect"):
        raise RuntimeError("keelobj %s has no mapped rect in live tree" % kid)
    r = n["rect"]
    return (r["l"] + r["r"]) // 2, (r["t"] + r["b"]) // 2


def pixel_diff(path_a, path_b):
    """( changed-pixel count, bbox ) between two images."""
    from PIL import Image, ImageChops
    a = Image.open(path_a).convert("RGB")
    b = Image.open(path_b).convert("RGB")
    if a.size != b.size:
        raise RuntimeError("screenshot size changed: %s vs %s" % (a.size, b.size))
    diff = ImageChops.difference(a, b)
    bbox = diff.getbbox()
    if not bbox:
        return 0, None
    px = diff.load()
    n = sum(1 for y in range(bbox[1], bbox[3]) for x in range(bbox[0], bbox[2])
            if sum(px[x, y]) > 12)
    return n, bbox


def golden_compare(ch, path=None):
    from PIL import Image
    gold = os.path.join(GOLDEN, "e2e_ch%d.png" % ch)
    if not os.path.exists(gold):
        return False, "[ch%d] golden missing ( run --gold first )" % ch
    a = Image.open(gold).convert("RGB")
    b = Image.open(path or SHOT).convert("RGB")
    if a.size != b.size:
        return False, "[ch%d] size mismatch %s vs %s" % (ch, a.size, b.size)
    n, _ = pixel_diff(gold, path or SHOT)
    frac = n / float(a.size[0] * a.size[1])
    if frac > 0.03:
        return False, "[ch%d] golden MISMATCH: %.2f%% ( tolerance 3%% )" % (ch, frac * 100)
    return True, "[ch%d] golden ok (%.2f%% diff)" % (ch, frac * 100)


def golden_strip_compare(ch, rows=95, gate=0.06):
    """top-strip ( title + menu bar + NC buttons ) chrome oracle, PrintWindow
    based: self-capture is occlusion-immune ( an owned win2 always sits above
    main and would fake a desktop diff ), and stale PrintWindow frames still
    carry chrome - only content goes stale."""
    from PIL import Image, ImageChops
    gold = os.path.join(GOLDEN, "e2e_ch%d.png" % ch)
    if not os.path.exists(gold):
        return False, "[ch%d] golden missing ( run --gold first )" % ch
    a = Image.open(gold).convert("RGB")
    b = Image.open(SHOT).convert("RGB")
    if a.size != b.size:
        return False, "[ch%d] size mismatch %s vs %s" % (ch, a.size, b.size)
    diff = ImageChops.difference(a.crop((0, 0, a.size[0], rows)),
                                 b.crop((0, 0, b.size[0], rows)))
    px = diff.load()
    n = sum(1 for y in range(rows) for x in range(a.size[0]) if sum(px[x, y]) > 12)
    frac = n / float(a.size[0] * rows)
    if frac > gate:
        return False, "[ch%d] top-strip MISMATCH: %.2f%% ( gate %.0f%% )" % (ch, frac * 100, gate * 100)
    return True, "[ch%d] top-strip ok (%.2f%%)" % (ch, frac * 100)


def new_evt_lines(before_text, after_text):
    """lines present in after but not in before ( by content )."""
    a = [ln.strip() for ln in after_text.splitlines() if ln.strip()]
    b = set(ln.strip() for ln in before_text.splitlines() if ln.strip())
    return [ln for ln in a if ln not in b]


def step_chapter(results, ch):
    click(*TABS[ch - 1])
    nodes = live_tree()
    vis, hid = CH_SETS[ch]
    byid = {n["id"]: n for n in nodes}
    bad = [k for k in vis if k in byid and not byid[k]["visible"]]
    bad += [k for k in hid if k in byid and byid[k]["visible"]]
    if bad:
        results.append((False, "[ch%d] visibility wrong for %s" % (ch, sorted(bad))))
        return
    # desktop capture, not PrintWindow: the redirection surface can serve a
    # stale frame ( documented lie mode ), the composed screen cannot
    scr = screenshot_screen()
    results.append(golden_compare(ch, scr))

    if ch == 4:
        # empty range: the bar draws no thumb and a click on the empty track
        # must not start a drag ( the 2026-12-28 "cannot drag" report - the
        # bar used to paint a 48px thumb over a 0..0 range ).
        agent("msgoutclear")
        time.sleep(0.6)
        bar = next((n for n in nodes if n["id"] == 47), None)
        if bar and bar.get("rect"):
            r = bar["rect"]
            bx = (r["l"] + r["r"]) // 2
            by = r["t"] + 44   # arrow 20 + half of the 48px thumb, DPI 96
            before = agent("evtlog")
            click(bx, by)
            got = new_evt_lines(before, agent("evtlog"))
            ok = not any("SCB-03" in ln for ln in got)
            results.append((ok, "[scbar-empty] empty track click emits no SCB event"))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--gold", action="store_true", help="capture chapter baselines and exit")
    args = ap.parse_args()

    try:
        agent("ping", timeout=4)
    except Exception:
        print("FAIL:", DEMO_NOT_RUNNING)
        return 1

    if args.gold:
        os.makedirs(GOLDEN, exist_ok=True)
        for ch in (1, 2, 3, 4):
            click(*TABS[ch - 1])
            time.sleep(0.5)
            screenshot()
            dst = os.path.join(GOLDEN, "e2e_ch%d.png" % ch)
            from PIL import Image
            Image.open(SHOT).save(dst)
            print("  saved", dst)
        print("GOLD CAPTURED - review the 4 images, then commit")
        return 0

    return run_suite()


def run_suite():
    """the full assertion suite against an ALREADY-RUNNING demo ( raises
    the window first, sinks it back at the end ). returns fail count."""
    # lift the window above anything covering it ( the console running
    # this very script ): desktop captures and menu clicks need a clear view
    agent("raise")
    time.sleep(0.3)

    results = []

    # ---- second skin window ( WP2 multi-window specimen ) ----
    agent("win2 open")
    time.sleep(0.5)
    nodes = live_tree()
    byid = {n["id"]: n for n in nodes}
    bad = [k for k in (59, 60, 61) if k not in byid or not byid[k]["visible"]]
    results.append((not bad, "[win2-open] K59/60/61 present+visible %s"
                    % ("ok" if not bad else "BAD %s" % bad)))
    # chrome regression guard ( 2026-11-01 ): while win2 is open the MAIN
    # window must keep its top strip. PrintWindow self-capture: occlusion-
    # immune ( win2 is OWNED by main, always above it, would fake a desktop
    # diff ), and stale frames still carry chrome.
    screenshot()
    ok, msg = golden_strip_compare(1)
    results.append((ok, msg.replace("[ch1]", "[win2-open]", 1)))

    # win2 popup specimen: right-click on win2 opens the ENGINE popup owned
    # by win2 ( Wnd2Proc WM_RBUTTONDOWN ); selecting its single item must
    # deliver WM_COMMAND 209 back to win2 -> "WIN2-MENU 209" in the EVT log.
    n61 = byid.get(61)
    if n61 and n61.get("rect"):
        r = n61["rect"]
        px, py = r["l"] + 10, r["b"] + 40      # empty win2 area below the label
        before = agent("evtlog")
        rclick(px, py)
        time.sleep(0.6)
        ncclick(px + 80, py + 15)             # the single popup item row
        time.sleep(0.6)
        got = new_evt_lines(before, agent("evtlog"))
        ok = any("WIN2-MENU 209" in ln for ln in got)
        results.append((ok, "[win2-menu] EVT %s" % (got[:1],)))
    agent("win2 close")
    time.sleep(0.3)
    agent("raise")   # win2 interlude shuffled the Z-order - reclaim it
    time.sleep(0.3)
    try:
        agent("ping", timeout=4)
        results.append((True, "[win2-close] demo alive"))
    except Exception as e:
        results.append((False, "[win2-close] demo died: %s" % e))

    # ---- chapters: structure + appearance ----
    for ch in (1, 2, 3, 4):
        step_chapter(results, ch)

    # ---- interactions on sec.1 ( behavior + targeted pixel diff ) ----
    click(*TABS[0])
    nodes = live_tree()

    # button K3: EVT only - the press state is transient ( down=press,
    # up=normal ), a post-click screenshot is already back to NOR
    x, y = node_center(nodes, 3)
    before = agent("evtlog")
    click(x, y)
    got = new_evt_lines(before, agent("evtlog"))
    ok = any("BTN-03 CLICK" in ln for ln in got)
    results.append((ok, "[btn] EVT %s" % (got[:1],)))

    # toggle K48 / radio K50: EVT line + persistent visual change via the
    # desktop capture ( the preamble raised the window, so nothing covers it )
    x, y = node_center(nodes, 48)
    before = agent("evtlog")
    shot_a = screenshot_screen(); click(x, y); shot_b = screenshot_screen()
    n, _ = pixel_diff(shot_a, shot_b)
    got = new_evt_lines(before, agent("evtlog"))
    ok = any("TGL-10 ->" in ln for ln in got) and n > 30
    results.append((ok, "[tgl] EVT %s, diff %d px" % (got[:1], n)))

    nodes = live_tree()
    x, y = node_center(nodes, 50)
    before = agent("evtlog")
    shot_a = screenshot_screen(); click(x, y); shot_b = screenshot_screen()
    n, _ = pixel_diff(shot_a, shot_b)
    got = new_evt_lines(before, agent("evtlog"))
    # band-vs-bbox check dropped: the desktop capture is in WINDOW space,
    # live-tree rects in CLIENT space ( constant-ish but untracked offset )
    ok = any("RAD-11 -> GDI+" in ln for ln in got) and n > 30
    results.append((ok, "[rad] EVT %s, diff %d px" % (got[:1], n)))

    # menu: real-input NC click opens the engine popup ( MODAL - the event
    # listener blocks inside its tracking loop ), a real-input click on
    # empty area closes it; only THEN the MENU-BAR line lands in the log.
    # the popup is a separate hwnd, invisible to the main-window screenshot,
    # so behavior is asserted via the EVT line alone.
    before = agent("evtlog")
    ncclick(*MENU_ITEM1)
    time.sleep(0.5)
    ncclick(*MENU_DISMISS)
    time.sleep(0.5)
    got = new_evt_lines(before, agent("evtlog"))
    ok = any("MENU-BAR -> #1" in ln for ln in got)
    results.append((ok, "[menu] EVT %s" % (got[:1],)))

    # ---- EVT sequence integrity: newest line first ( prepend log ), so the
    # leading "%03d" numbers must strictly DECREASE down the text ----
    text = agent("evtlog")
    nums = [int(m.group(1)) for m in
            (re.match(r"^(\d{3})\s", ln) for ln in text.splitlines()) if m]
    ok = len(nums) >= 2 and all(nums[i] > nums[i + 1] for i in range(len(nums) - 1))
    results.append((ok, "[evt-seq] %d lines, numbering %s..%s ( newest first )"
                    % (len(nums), nums[0] if nums else "-", nums[-1] if nums else "-")))

    # give the borrowed Z-order slot back ( sink below the covering windows )
    try:
        agent("lower")
    except Exception:
        pass

    fail = 0
    for good, msg in results:
        if not good:
            fail += 1
        print(("  PASS  " if good else "  FAIL  ") + msg)
    print("E2E " + ("PASS" if fail == 0 else "FAIL (%d)" % fail))
    return fail


if __name__ == "__main__":
    sys.exit(main())
