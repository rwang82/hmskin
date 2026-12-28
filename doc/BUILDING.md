# hmskin Build Guide

[中文](BUILDING.zh-CN.md) | **English**

## Prerequisites ( one-time )

Confirm in the VS Installer:
- the **Desktop development with C++** workload
- **C++ ATL for v143 build tools** ( 6 files include AtlConv.h; missing it
  breaks the build; the component is named after the toolset, so it reads
  "v145" on a VS 2026-only machine )
- the latest Win10/11 SDK

Visual Studio **2022 or 2026** both build the tree. `Directory.Build.props`
names the toolset for all five projects ( none names one itself ): **v143**,
because that is what most C++ developers have installed. VS 2026 offers it as
the optional component "MSVC v143 - VS 2022 C++ x64/x86 build tools"; a
machine with only the toolset it shipped with builds anyway:

```
set HMSKIN_TOOLSET=v145
```

( `/p:PlatformToolset=v145` on an msbuild command line does the same. )

## Command-line build ( recommended for CI / remote collaboration )

Open a **Developer Command Prompt for VS**, cd to the repo root:

```
build.cmd                rem Debug ARM64 ( daily default )
build.cmd all            rem all 6 configs ( Win32/x64/ARM64 x Debug/Release )
build.cmd Release        rem Release ARM64 ( config word overrides, platform stays ARM64 )
```

- All output is redirected to **build.log** ( repo root, gitignored ) -
  Mac-side / collaborators just read the file
- Any failing config yields a non-zero exit code ( CI-friendly )
- msbuild is auto-detected via vswhere when not on PATH

## Building in Visual Studio

Open `hmskin.sln`, pick a configuration in the Configuration Manager, F7 as
usual.

## Artifact locations

Every project builds under its own directory - nothing is mixed together:

```
hmskin\{Platform}\{Configuration}\            hmskin.dll + hmskin.lib ( the engine ), obj\ beside it
demo\{Platform}\{Configuration}\              demo.exe + demo.hm.manifest + image\        ( the JSON skin demo )
demo_wcmp\{Platform}\{Configuration}\         demo_wcmp.exe + wcmp\                        ( the mini-program demo )
HMSkinRegression\{Platform}\{Configuration}\  HMSkinRegression.exe + manifest + image\     ( the JSON skin gate )
HMSkinRegressionWcmp\{Platform}\{Configuration}\  HMSkinRegressionWcmp.exe + wcmp\ + wxml\ ( the page skin gate and
                                                                                  its preview host; wxml\ = its fixtures )
```

( {Platform} = Win32 | x64 | ARM64. ) Another project takes the engine from
`hmskin\{Platform}\{Configuration}\` - `hmskin.dll` + `hmskin.lib` ( + the debug `.pdb` ) - the very
files the demos and the gates link and copy; nothing else is published. Running the demo needs
`demo.exe + hmskin.dll + demo.hm.manifest + image\` in one directory
( PostBuild copies automatically; works for command-line and VS builds alike ).

## Common failures

| Symptom | Cause |
|---|---|
| AtlConv.h not found | missing the ATL component ( see prerequisites ) |
| build tools for v143 cannot be found | the machine has only the newer toolset: install the v143 component, or set `HMSKIN_TOOLSET=v145` |
| .pch not found | the PCH conditions must be written per-platform on the stdafx.cpp entry ( historical pitfall ); Rebuild once |
| ARM64 platform missing | an old sln; make sure you pulled the latest master |

## Headless regression gate

`run_regression.cmd` ( repo root ) is a second, session-independent check:
it first runs the HTML-skin round-trip selftest ( `tools/htmlskin.py`, the
demo skin must convert byte-identically ), then builds only hmskin + the
HMSkinRegression console project and runs the headless engine-logic
assertions ( lifecycle, DPI math, contracts, scroll, msgout ). Exit
code = number of failed cases; output lands in `regression.log`. Unlike
`tools/smoke_test.py` / `e2e_test.py` ( which drive the GUI demo and need
an interactive desktop session ), this gate runs anywhere - even over ssh.
It builds Release: asserts are compiled out and a release that only
"happened not to crash" passes. `tools\run_regression_debug.cmd` is the
same gate with both regression exes built in Debug and every path run
( the JSON gate + the sixteen page-skin paths ): run it after changes to
lifetimes - releases / destroys, observers, posted messages. Output lands
in `regression_debug.log`; exit code as above.
