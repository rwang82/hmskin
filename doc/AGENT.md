# hmskin's agent surface: a UI tree an agent can read, and click

An AI agent told to operate a Windows program written in 2009 is usually
reduced to screenshots and guesswork. This is the surface hmskin gives it
instead: the running control tree as JSON, a screenshot on demand, and a click
that lands where the tree says it will.

## Why screenshots are a poor interface

A screenshot is what the *user* sees, which is not what the *program* knows.
An agent working from pixels has to guess where "the second tab" is: a vision
model in the loop, coordinates that shift with DPI, theme or a resized window,
and no way to name the same button twice.

UI Automation is the other answer, and it only sees what a control exposes. A
custom-drawn Win32 client - the kind hmskin exists for - exposes almost
nothing: one HWND for the whole window, no children, no names.

## The engine already knows the tree

hmskin replaces the host's native controls with its own tree ( "keelobj" ).
That replacement is the point: every node has an id, a parent, a rect and a
visibility flag at all times, because the engine is the thing drawing them.
`hm_keelobj_dump_tree( pRoot, hWnd, path )` writes it out:

```json
{
  "hwnd": 8324246,
  "hmskin_tree": [
    { "id": 1,  "parentId": -1, "visible": true, "rect": { "l": 0,   "t": 0,   "r": 1280, "b": 660 } },
    { "id": 4,  "parentId": 1,  "visible": true, "rect": { "l": 8,   "t": 6,   "r": 1272, "b": 40  } },
    { "id": 12, "parentId": 1,  "visible": true, "rect": { "l": 16,  "t": 48,  "r": 826,  "b": 610 } },
    { "id": 13, "parentId": 1,  "visible": true, "rect": { "l": 846, "t": 48,  "r": 1264, "b": 610 } }
  ]
}
```

That is the real demo: 66 nodes, dumped live while it runs. A node that is
not laid out yet reports `rect: null` and `rectRaw` instead of pretending.

## What an agent does with it

The tree is geometry; the skin manifest is semantics. Join them and every
node has a class:

```python
wmp_cls   = { w["idWMP"]: w["WMPClsName"] for w in manifest["WndMsgProcessor"] }
keelobjs  = [ { "id": k["idKeelObj"], "parent": k.get( "ParentKeelObjId", -1 ),
                "wmps": [ { "id": w["id"], "class": wmp_cls.get( w["id"], "?" ) }
                          for w in k.get( "WMP", [] ) ] }
              for k in manifest["KeelObj"] ]
```

Now "the checkbox under the second tab" is an id, not a pixel:

```
live_tree  ->  node 14, rect ( 862, 64 ) - ( 1222, 84 ), visible
click 14   ->  a real down/up pair at the centre of that rect
shot       ->  PrintWindow, to see what happened
```

Targeting is deterministic. There is no vision model in the loop, the
coordinates come from the engine rather than from a guess, and it still works
with the window behind another one - `PrintWindow` reads the window, not the
desktop.

## The wire

The engine has no networking. The host application owns the endpoint: the
demo serves `127.0.0.1:9321`, one JSON line in, one JSON line out.

| op | what it does |
|---|---|
| `ping` | liveness |
| `live` | dump the current tree to `hmskin_tree.live.json` |
| `dump <path>` | a deep dump on demand |
| `shot` | `PrintWindow` into `_mcp_shot.png` |
| `shotscreen` | the whole desktop |
| `click x,y` / `rclick` / `ncclick` | synthetic down/up, the same path real input takes |
| `drag` / `realdrag` / `wheel` / `resize` | the rest of the input surface |
| `quit` | close |

`tools/hmskin_mcp.py` turns that into six MCP tools ( `load_manifest`,
`dump_tree`, `live_tree`, `screenshot`, `click_keelobj`, `stop_demo` ) and
reaches a demo on another machine through an `ssh -L` tunnel: no port opened,
no firewall touched, and the window-station wall that kills remote GUI
launches is simply not there, because the demo is already running in its own
desktop session.

## Limits, plainly

- **localhost only, no authentication.** This is a debug surface. Do not
  expose it to a network; if you ship it, gate it behind a build flag.
- **the tree has geometry, not text.** Captions live in the skin's resources;
  the manifest gives classes and layout, not labels.
- **hover can stick.** A synthetic mouse move does not raise `WM_MOUSELEAVE`,
  so a hover state may survive a scripted click.
- **you have to build it in.** This is not an injector that hands any exe an
  agent API. The host app serves the endpoint - by design, so the surface is
  opt-in and auditable.

## What it is good for

- regression on a UI that has no test hooks: click ids, read the tree, assert
- scripted demos and screenshots that survive a redesign ( ids, not coordinates )
- an agent operating a legacy client end to end, against a tree it can reason
  about instead of a picture it has to interpret
