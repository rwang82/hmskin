# hmskin

[中文](README.zh-CN.md) | **English**

[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
![Platform](https://img.shields.io/badge/platform-Win32%20%7C%20x64%20%7C%20ARM64-0078D6)
[![CI](https://github.com/rwang82/hmskin/actions/workflows/ci.yml/badge.svg)](https://github.com/rwang82/hmskin/actions/workflows/ci.yml)

![hmskin Gallery: tabs, toggle, radio, popup menu, self-scrolling list — all engine-drawn](doc/img/demo.gif)

**Replace the entire UI of an existing Win32 application with a DirectUI
self-drawing engine** — no UI code rewrite, no reliance on native control
rendering.

hmskin combines two traditionally separate branches of Windows UI history:

| | Classic skin libraries | Mainstream DirectUI frameworks | **hmskin** |
|---|---|---|---|
| Takes over existing apps | ✓ hook + subclassing, zero host changes | ✗ must rewrite UI on its framework | ✓ **hooks existing windows, zero host changes** |
| Control rendering | bitmap skin templates, adapted per standard control type | fully self-drawn (handle-less logical controls) | ✓ **fully self-drawn**: keelobj draw tree + control state machines |
| Skin format | binary skin files, appearance read-only | XML layout + code-driven | ✓ **JSON manifest**, or a **WXML/WXSS mini-program project** read as written |
| Control behavior | reuses system control logic | self-drawn control classes | ✓ WMP behavior classes + 12 event callbacks |
| Agent introspection | ✗ skin file read-only, no runtime view | partial ( debug inspectors in some frameworks ) | ✓ **built-in agent service**: live control tree / screenshots / synthetic input as MCP tools |

> In one sentence: **the integration cost of a skin library, the rendering
> and behavioral freedom of DirectUI** — a combination neither traditional
> approach offers. The engine turns the host window's client area into a
> DirectUI canvas: native controls are replaced by a self-drawn control tree
> (buttons / checkboxes / toggles / radios / tabs / scrollbars / menus /
> progress bars…), taking over the title-bar buttons, the root menu bar and
> even `TrackPopupMenu` popups; the rendering backend is a one-string choice
> (GDI / GDI+ / Direct2D+DirectWrite).

**Zero host cooperation**: your code keeps calling `CreateWindow`,
`TrackPopupMenu` and handling `WM_COMMAND` as usual — hmskin transparently
takes over rendering and interaction inside the engine.

![hmskin Gallery — four chapters, all engine-drawn](doc/img/demo_gallery_all.png)

> The screenshot is the `demo/` application (written as plain native code
> with zero skin concepts), four chapters in one window: **Basics** (buttons,
> the 8-state checkbox, toggle, radios), **Text & Data** (the type scale and a
> progress bar), **Menus** (an engine-drawn popup specimen plus a live
> `TrackPopupMenu` takeover), **Scrolling** (a self-scrolling message list).
> Title bar, menu bar, popup menus, tabs, scrollbars — all drawn by the engine.

## Try it in five minutes

Download [`hmskin-demo-x64.zip`](https://github.com/rwang82/hmskin/releases/latest)
( ARM64 machines take the `-ARM64` one ), unzip it anywhere and run
`demo.exe`. No build, no setup — the zip *is* the app.

Then change something and watch it move:

1. `image\` is the skin as plain PNGs, named in `demo.hm.manifest`.
2. Repaint `image\btn_nor.png`, or change `#FF5C1F` in the manifest to another
   colour.
3. Run `demo.exe` again — your change is on screen.

`demo.hm.manifest` is JSON: colours, fonts, layout and the control tree, all
of it readable. `sdk\` in the same zip carries `hmskin.lib`, the headers and
the integration guide for hooking the engine into your own app;
`hmskin-wcmp-*.zip` is the mini-program demo — the same engine reading a
WXML/WXSS project as written.

( If Windows asks for `VCRUNTIME140.dll`, install the
[VC++ 2015-2022 runtime](https://aka.ms/vs/17/release/vc_redist.x64.exe) — the
one most machines already have. )

The binaries are unsigned ( no certificate yet ), so `SHA256SUMS` sits next to
the zips on the release page — `shasum -a 256 -c SHA256SUMS` tells you what you
got is what was published.

## Highlights

### Transparent Takeover

```cpp
// host code — 100% native style, zero skin concepts
case WM_RBUTTONDOWN:
    hMenu = ::CreatePopupMenu();
    ::InsertMenuItem( hMenu, IDM_ABOUT, FALSE, &mi );
    ::TrackPopupMenu( hMenu, TPM_LEFTALIGN, x, y, 0, hWnd, NULL );  // ← intercepted by hmskin
    break;

case WM_COMMAND:
    switch ( LOWORD(wParam) ) {
    case IDM_ABOUT:   // ← selection delivered back with native semantics; existing handlers just work
        ...
    }
```

After `hm_lib_enable_trackpopupmenu_hook(root, TRUE)`, native `TrackPopupMenu`
calls are taken over and skinned by the engine; the selection is posted back
to the owner window via `PostMessage(WM_COMMAND, id)`.

### Declarative Skins (JSON Manifest)

Everything a skin defines — bitmaps, layout, fonts, palette, behavior config —
lives in JSON. Artists change skins without touching C++ or rebuilding the engine.

```json
"KeelObj": [
  {
    "idKeelObj": 3,
    "ParentKeelObjId": 12,
    "LayoutObj": {
      "LayoutDecoder": {
        "DecoderType": "hm_layoutdecoder_dock",
        "m_eDockType": "DOCK_TOP",
        "m_thickness": 34
      }
    },
    "WMP": [{ "id": 4, "RegEvts": [6] }]
  }
]
```

### Page Skins ( a mini-program project as the skin )

The second skin source: the engine reads a mini program **as it is written** -
`app.json`, `.wxml`, `.wxss`, `.json` and the components - no code generation.
A page becomes a living document: flex layout, `rpx` / `vh` / `env()`, data
binding and `wx:for` / `wx:if` against a JSON tree, `bindtap` handlers
reported to the host by name with their dataset, scroll views, inputs,
custom components with the platform's style isolation, the custom tab bar, and a
program whose pages stay alive once shown ( `hm_page_show` ). The host hands
the data over ( `hm_page_set_data`, what `setData` does ) and decides what a
tap means - the page's script is never run.

```cpp
// the program's app.json is the manifest; pages[0] is the entry page
hm_lib_startup( &param, L"wcmp\\app.json", &pRoot );
// ... the window, connected like any skin ( hm_wndpropid_connect ) ...
hm_page_set_data( pRoot, L"{ \"parkingList\": [ ... ] }" );   // setData: the page re-renders
// a tab bar tap arrives as HMSKIN_EVENT_PAGE_EVENT { "handler": "switchTab", dataset: { "path": ... } }
hm_page_show( pRoot, L"/pages/mine/mine" );                    // the host's answer: the page in front
```

`demo_wcmp/` is the whole thing in ~400 lines of host code ( ReadMe inside );
the design log - every measured mini-program behaviour, every decision and gate -
is `doc/WCMP.md` ( the measurements come from WeChat DevTools; `doc/WECHAT_DEVTOOLS.md`
is the recipe ). Two of its pages, drawn by the engine from lllclient's own
wxml / wxss ( the parking list and the "mine" page; the custom tab bar is
the developer's component ):

| parking | mine |
| --- | --- |
| ![demo_wcmp - the parking page](doc/img/demo_wcmp_parking.png) | ![demo_wcmp - the mine page](doc/img/demo_wcmp_mine.png) |

### Composable Controls (one state machine, several controls)

The checkbox's eight-state state machine + bitmap families + inheritance
hooks = three controls: checkbox, toggle, radio. Reskinning is just swapping
bitmaps; the behavioral engine stays untouched.

### Agent-Ready Introspection ( AI-agent infrastructure )

The demo embeds a tiny agent service ( TCP 127.0.0.1:9321, JSON line
protocol ) exposing the live control tree, screenshots and synthetic
input. `tools/hmskin_mcp.py` serves it as six MCP tools —
`load_manifest` / `dump_tree` / `live_tree` / `screenshot` /
`click_keelobj` / `stop_demo` — reachable over an ssh tunnel, so any
AI agent can query structures and drive the UI directly instead of
reverse-engineering pixels:

```
live_tree node -> { "id": 3, "parentId": 1, "visible": true,
                    "rect": { "l": 46, "t": 160, "r": 256, "b": 202 } }
click_keelobj(3) -> WM_LBUTTONDOWN/UP verified in the message trace
```

The engine itself stays network-free — it only provides the
introspection interfaces; the host application chooses how to serve
them ( see `tools/hmskin_mcp.py --selftest` ).

Why structure beats pixels, the wire protocol and the limits of the thing:
[`doc/AGENT.md`](doc/AGENT.md).

## Supported Controls

| Control | WMP class | Notes |
|---|---|---|
| Button | `hm_wmp_button` | tri-state bitmaps (normal/hover/press) + disabled state |
| Checkbox | `hm_wmp_checkbox` | `setCheck()` state API; eight-state machine |
| Toggle | `hm_wmp_checkbox` reskinned | pill bitmap family is a toggle, zero engine changes |
| Radio | `hm_wmp_radio` | inherits checkbox; stays checked on re-click; group semantics app-driven |
| Tab header | `hm_wmp_tabheader` | sprite tri-state + selected state; keyboard ←/→ cycling |
| Scrollbar | `hm_wmp_scrollbar` | value-range API; drag/arrow/wheel input paths; auto-step inside containers |
| Scroll view | `hm_wmp_scrollview` | static subtree scroller: manifest-declared subtree + ClipChildren viewport; drag/wheel/clamp/invalidation fully engine-side, zero host glue; vertical state in the shared `hm_scroll_core` |
| Chat message list | `hm_wmp_msgout` | MsgOutEditor v1b: self-owns its scrolling ( same `hm_scroll_core`, drives the scrollbar directly ), extensible items ( text / image through `hm_msgout_item_i` ), IM-style bubbles ( peer/self/system ), stick-to-bottom, do-not-disturb, inertial wheel, drag-select + Ctrl+A / Ctrl+C |
| Root menu bar | `hm_wmp_rootmenu` | labels read directly from HMENU (`GetMenuItemInfo`) |
| Popup menu | `hm_wmp_popupmenu` | engine-created window, auto-sized, self-drawn items, work-area edge flip, keyboard navigation, disabled items, hairline separators; label font/colors manifest-configurable; takeover or direct call |
| Background surface | `hm_wmp_bkgnd` | pure surface: solid color / 9-patch bitmap district |
| Static / text | `hm_wmp_static` | text-bearing static ( the Win32 STATIC role ) with optional background; text refreshes live via `hm_wmp_set_text()` / `hm_wmp_set_text_at()` — pixel cache invalidates itself |
| Non-client area | `button_nca` / `bkgnd_nca` / `drawtrigger_nca` | skins the title bar, borders, min/max/close buttons |
| Progress bar | pure manifest assembly | track + docked fill thickness = percentage, zero engine changes |

## Extensible Architecture

### Pluggable Renderers (DrawTool)

```
hm_ps_drawtool_i (abstract base)
├── hm_ps_drawtool_gdi      ← GDI backend
├── hm_ps_drawtool_gdiplus  ← GDI+ backend (Release default)
└── hm_ps_drawtool_d2d      ← Direct2D + DirectWrite backend (Debug default)
```

Each WMP declares `"DrawTool": "D2D" / "Gdiplus" / "Gdi"` in the manifest —
switching backends is a one-string edit; the host can also override globally
at runtime (`demo.exe --drawtool D2D`, useful for perf comparisons and
environment adaptation).

The D2D backend is currently a hybrid (M1): **text renders via DirectWrite**
(quality on par with GDI+, more modern glyph antialiasing) while bitmap/
solid/measurement calls forward to GDI+ (layout metrics unchanged). Migrating
the bitmap path to native D2D (M2) is driven by A/B perf data — measured,
each D2D text draw pays a DC render target round trip (1394µs vs 166µs for
GDI+), making round-trip cost the top M2 design constraint. Perf telemetry
is always on (every run automatically produces `hmskin_perf.log`).

### Pluggable Skin Loaders

```
hm_wmp_loader_base (abstract base)
├── hm_wmp_button_loader
├── hm_wmp_checkbox_loader
├── hm_wmp_radio_loader
├── hm_wmp_scrollbar_loader
├── hm_wmp_popupmenu_loader
├── ... ( 17 control loaders )
└── hm_wmp_loader_depot     ← dispatches by class name ("hm_wmp_button" → button_loader)
```

A new control = one WMP class + one loader + one depot registration line.
The `DECLARE_FACTORY` macro generates the factory registration; the manifest
instantiates by class name.

### Layout System (LayoutDecoder)

| Decoder | Semantics | On resize |
|---|---|---|
| `corner` | anchored to a corner, fixed size | follows the corner, size unchanged |
| `dock` | docked to an edge, fixed thickness | thickness unchanged, rest fills |
| `offset` | inset on four sides | width/height stretch with the reference |
| `clientarea` | = host client area | follows (for adopted native controls) |

New decoders inherit `hm_layoutdecoder_i` and register with the loader.

### Drawing Buffer Framework (hm_wmp_display base)

New controls inherit `hm_wmp_display` and implement only
`_render(hDC, rcCanvas)` (local coordinates, unaware of screen vs offscreen);
interaction handlers call `drawSelf(pKeelObj, hwnd)`. Buffering is a
three-level declarative choice: `BUF_NONE` (direct), `BUF_ALLOC`
(allocate per click-rate draw), `BUF_CACHE_SIZE` (true pixel cache:
render once, blit afterwards — dirty-flag invalidation, state-aware
for stateful controls). Invalidation is fully automatic: control state
changes and host text updates (`hm_wmp_set_text`) both propagate
through observer chains, so neither control authors nor hosts touch
`InvalidateRect`.

### DPI Awareness

The third `hm_startup_param` argument `uDpi` (default 96) — manifests are
authored on a 96dpi baseline and the loader scales to physical pixels at a
single choke point. GDI+ point-based fonts convert automatically through the
Graphics DPI.

## How It Works

```
hm_lib_startup( manifest )          ← parse the manifest ( JSON, or a mini program ) → assemble keelobj tree + WMPs + resources
    ↓
hm_wndpropid_connect( hWnd, id )    ← bind the skin to an existing HWND
    ↓
Hooks intercept window messages     ← WH_CALLWNDPROC / WH_MOUSE / API hooks
    ↓
Messages routed to WMPs             ← dispatched by message type to control handlers
    ↓
WMPs self-draw over default render  ← GDI/GDI+ bitmaps + text + 9-patch stretching
    ↓
Interaction callbacks ( onHKSkinEvent )  ← observer pattern, 12 event kinds
```

## Quick Integration

```cpp
#include "hmskin.h"
#include "hmskin_event_listener_base.h"

// ① implement an event listener
class my_listener : public hmskin_event_listener_base {
    virtual void onHKSkinEvent( unsigned int uEventId, void* lParam1, void* lParam2 ) {
        // 12 event kinds: BTN/CHK/RADIO/TAB/MENU-POP/MENU-BAR/SCROLLBAR/TRACKPOPUP
        // + MSGOUT_COPY + PAGE_EVENT / PAGE_INPUT ( page skins )
    }
};

// ② start the engine
my_listener listener;
hm_startup_param param( hInstance, &listener, 120 );  // 120 = system DPI
hm_lib_startup( &param, _T("myapp.hm.manifest"), &g_pHMRoot );

// ③ connect a window
CreateWindow( ... );
hm_wndpropid_connect( g_pHMRoot, hWnd, 258 );

// ④ (optional) enable transparent menu takeover
hm_lib_enable_trackpopupmenu_hook( g_pHMRoot, TRUE );

// ⑤ shutdown
hm_lib_shutdown( g_pHMRoot );
```

Full guide: **`doc/INTEGRATION.md`** (five-step integration / manifest
reference / WMP catalog / event table / page skins / known pitfalls).
A page skin hooks up the same way with `wcmp\\app.json` as the manifest -
`demo_wcmp/ReadMe.txt` walks through it.

## Building

### Command line (recommended for CI / remote collaboration)

```
build.cmd                    ← daily development ( defaults to Debug ARM64 )
build.cmd all                ← all 6 configurations
```

All output is redirected to `build.log`; any failure yields a non-zero exit
code. Every project builds under its own directory (`demo\ARM64\Debug\`,
`demo_wcmp\ARM64\Debug\`, `HMSkinRegressionWcmp\ARM64\Release\`, ...),
each with the assets it needs next to its exe. See `doc/BUILDING.md`.

### Visual Studio

Open `hmskin.sln`; the configuration matrix is
**{Win32, x64, ARM64} × {Debug, Release}** — just build.

### Prerequisites

- Visual Studio 2022 or 2026, workload "Desktop development with C++"
- No ATL, no MFC — plain Win32 + GDI+
- Windows 10/11 SDK

### Smoke Tests

```
python tools\smoke_test.py --no-screenshot    ← manifest validation + event chain
python tools\smoke_test.py                    ← + golden-image tolerance compare
python tools\smoke_test.py --perf D2D         ← renderer A/B perf (wheel scenario)
python tools\smoke_test.py --perf Gdiplus
python tools\smoke_test.py --tree           # keelobj tree dump + assertions
python tools\e2e_test.py              # interaction E2E ( demo must be running )
run_regression.cmd                 # headless engine gate ( no desktop needed )
```

The golden baseline (`tools/golden/`) guards the Debug demo's current look
( GDI+ text since the D2D default was set aside; after an intended change to
the captions, chapters or text backend: start the demo, `python
tools\\e2e_test.py --gold`, rerun the smoke test);
`--perf` runs the wheel scenario per backend and prints `hmskin_perf.log`
(count/avg/p50/p95/histogram) after a graceful exit. The E2E suite drives
the running demo through its agent service — chapter goldens plus
button/toggle/radio/menu interactions asserted by event log and pixel diff.

## Repository Layout

| Path | Description |
|---|---|
| `hmskin/` | core DLL (hook × DirectUI skinning engine) |
| `demo/` | integration sample (the "benchmark bench" gallery: four chapters of control specimens + event log + token table) |
| `demo_wcmp/` | the page-skin sample: a mini program ( lllclient's parking / market / mine, the three "my" list pages, about / settings / the profile pages, one placeholder ) as the skin, ~400 lines of host code in five steps, `ReadMe.txt` explains them |
| `HMSkinRegression/`, `HMSkinRegressionWcmp/` | the two headless gates ( JSON skins / page skins, the latter also the page preview host ) |
| `tools/` | `smoke_test.py` + `e2e_test.py` GUI suites + `hmskin_mcp.py` agent bridge + `gen_skin.py` bitmap generator + `show_wcmp*.cmd` / `demo_wcmp.cmd` launchers + `cap_wcmp_readme.ps1` ( re-shoots the two demo_wcmp pictures above ) + `art/` ( the SVG sources of demo_wcmp's pictures ) ( `htmlskin.py`, a route set aside, stays for its selftest ) |
| `doc/` | `INTEGRATION.md` host guide + `BUILDING.md` build guide + `Architecture.md` engine internals + `AGENT.md` the agent surface ( tree / shot / click ) + `WCMP.md` the page-skin design log + `MsgOutEditor.md` the chat list spec + `img/` screenshots |
| `tools/golden/` | golden-image regression baseline (the appearance the smoke test guards) |
| `DESIGN.md` | design system (palette / type scale / layout / component specs) |

## Platform & Dependencies

- **Language**: C++ (Win32 API + GDI/GDI+), no MFC
- **Platforms**: Win32 / x64 / **ARM64** (Windows 10/11 SDK)
- **Toolset**: v143 (Visual Studio 2022); VS 2026 builds too with `HMSKIN_TOOLSET=v145`
- **Dependencies**: gdiplus + jsoncpp 1.9.6 (source vendored in `hmskin/dependence/json/`) + nanosvg (`hmskin/dependence/nanosvg/`: the inline SVG icons of mini-program page skins)

## Notes

- Source comments are English throughout; a few UI strings and one
  font-name match are still Chinese ( i18n backlog )
- `TreatWarningAsError` is off (legacy warnings C4267/C4244/C4996 are harmless)
- DPI Phase 1 (static scaling) is done; per-monitor dynamic switching is a
  future milestone

## History

| When | What |
|---|---|
| 2016 | first version: VS2008 → VS2013 v120_xp, 32-bit only, jsoncpp 0.5 prebuilt |
| 2026-10 | modernization: VS2026 v145, three platforms, jsoncpp 1.9.6 source, UTF-8 manifests, pointer-width safety, transparent TrackPopupMenu takeover, DPI Phase 1, dirty-rect clipping, drawing-buffer framework, smoke-test infrastructure, integration docs, **Direct2D/DirectWrite text backend (M1) + renderer A/B perf harness**, golden-image baseline, loader-order root-cause fix, built-in agent introspection + MCP bridge, true pixel cache (observer-invalidated) + host text API, E2E interaction suite |

## Contributing

Build, test and PR rules are in [CONTRIBUTING.md](CONTRIBUTING.md). The
headless gate (`run_regression.cmd`) is the contract every engine change must
pass; the Gallery demo is the project's face, so a visual change refreshes the
chapter goldens and `doc/img/`.

## Trademarks

*WeChat* is a trademark of Tencent Holdings Ltd. hmskin is an independent
open-source project and is not affiliated with, endorsed by, or sponsored by
Tencent. *WXML* and *WXSS* are used here as the names of the markup and style
formats the engine reads, not as a claim of endorsement.

## License

MIT — use freely, including in commercial products; just keep the copyright
notice. See [LICENSE](LICENSE) (canonical English text;
[LICENSE.zh-CN.md](LICENSE.zh-CN.md) is a reference translation).

The vendored jsoncpp component is distributed under its own license
(Public Domain / MIT) and is not subject to the above; nanosvg
(`hmskin/dependence/nanosvg/`) under zlib — see its LICENSE.txt.
