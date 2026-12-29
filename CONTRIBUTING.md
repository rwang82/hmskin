# Contributing to hmskin

Thanks for your interest. hmskin is a Win32 DirectUI skinning engine: it hooks
an existing window, replaces its native controls with a self-drawn tree, and
reads skins from a JSON manifest or a WXML/WXSS mini-program project. The bar
for a change is: **the headless gate stays green, the demo still looks right,
and the docs still tell the truth.**

## Prerequisites

- Visual Studio 2022 or 2026 with the **"Desktop development with C++"** workload
- Windows 10/11 SDK
- No ATL, no MFC: the engine is plain Win32 + GDI+
- Python 3 with **Pillow** for the GUI suites ( `pip install pillow` ); the
  headless regression gate needs no Python packages

The toolset is **v143** by default ( `Directory.Build.props` names it for all
five projects ). A VS 2026 that did not install the optional v143 component
sets `HMSKIN_TOOLSET=v145` before building.

## Build

```bat
build.cmd                  :: Debug ARM64 ( the daily default )
build.cmd Release          :: Release ARM64
build.cmd all              :: all six configs ( Win32 / x64 / ARM64 x Debug / Release )
```

`build.cmd` finds MSBuild through `vswhere`, so it works from any `cmd`. Each
project writes to its own directory: `demo\ARM64\Debug\`, `demo_wcmp\ARM64\Release\`,
`HMSkinRegression\ARM64\Release\`, and so on. The full log is `build.log` in the
repository root.

## Run

- `demo\ARM64\Debug\demo.exe` — the Gallery: four chapters of controls, menus,
  the type scale and a self-scrolling message list, all engine-drawn.
- `demo_wcmp\ARM64\Debug\demo_wcmp.exe` — a mini-program project used as a skin
  ( the pages under `demo_wcmp\assets\wcmp` ).

## Test

```bat
run_regression.cmd                 :: headless engine gate, default ARM64 Release
run_regression.cmd x64 Release     :: x64 ( use x64 on a GH Actions runner )
python tools\smoke_test.py --no-e2e :: manifest validation + dispatcher trace
python tools\smoke_test.py          :: + the e2e suite ( needs a desktop session )
python tools\e2e_test.py            :: the e2e suite against an already-running demo
```

`run_regression.cmd` exits with the number of failed cases ( `0` = green ) and
needs no interactive session. `smoke_test.py` / `e2e_test.py` drive the GUI demo
through its embedded agent service ( TCP 127.0.0.1:9321 ), so they need a real
desktop session — start the demo by hand on the VM desktop first, then run
`python tools\e2e_test.py`.

### If you changed the demo's appearance

The four chapter goldens in `tools/golden/` are the pixel guard. Refresh them
from a running demo, review the four images, then rebuild the README gallery:

```bat
python tools\e2e_test.py --gold
python tools\make_gallery.py
```

Commit the goldens and `doc/img/*` together with the change that moved them.

## Code style

- **Tabs**, Allman braces, `PascalCase` types, `m_` members — match the file
  you are in. Comments are English; UI strings may stay Chinese where the
  product is Chinese.
- **No MFC**, no exceptions across the public API, no new runtime dependencies.
  The engine links against Windows, gdiplus and the bundled jsoncpp only.
- The public surface is `hmskin/inc/hmskin.h`. Adding a function is fine;
  changing an existing signature needs a very good reason and a migration note.
- Engine changes should come with a regression case in `HMSkinRegression/`
  ( JSON skins ) or `HMSkinRegressionWcmp/` ( page skins ). The case is the
  contract; the comment above it says what it pins.
- Keep the demo and `DESIGN.md` in sync: the Gallery is the project's face.

## Pull requests

1. Fork and create a topic branch.
2. Make the change; run the build matrix that covers it and the regression gate.
3. Fill in the PR template ( what / how verified / screenshots for visual
   changes ).
4. CI must be green: the headless gate on x64 Release and the three-platform
   Release build.

## Reporting issues

Use the bug report template and include: the commit, the Windows version, the
display scaling, the rendering backend ( GDI / GDI+ / Direct2D+DirectWrite ),
the platform ( Win32 / x64 / ARM64 ), and the smallest repro. `hmskin_trace.log`
and `demo.log` from the demo's output directory are usually enough.

## Trademarks

*WeChat* is a trademark of Tencent Holdings Ltd. This project is independent
and is not affiliated with or endorsed by Tencent. *WXML* and *WXSS* are used
as format names only.
