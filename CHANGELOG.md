# Changelog

## 0.1.0 - 2026-12-29

First packaged release: the engine as a prebuilt DLL, two runnable demos, and
the SDK next to them.

- **`hmskin.dll`** ( Win32 / x64 / ARM64 ) - the skinning engine. It hooks an
  existing window, replaces its native controls with a self-drawn tree, and
  reads skins from a JSON manifest or a WXML/WXSS mini-program project.
- **`demo.exe`** - the gallery: four chapters of control specimens, an event
  log and a token table. `image\` is its skin; every picture is a plain PNG.
- **`demo_wcmp.exe`** - a mini-program page set ( parking / market / mine, the
  three "my" lists ) running as a desktop skin.
- **`sdk\`** - `hmskin.lib`, `inc\` and the integration guide, for hooking the
  engine into an existing Win32 app.

The API is not frozen yet; treat 0.x as "try it and tell us what broke".
