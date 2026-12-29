# Changelog

## 版本策略

- **0.x**：API 可能有不兼容的变更。每次发布都会在这里写明破坏了什么、怎么迁移。
- **1.0 起**：严格语义化版本——`MAJOR` 破坏兼容、`MINOR` 新增能力、`PATCH` 修复问题。
  同一个 `MAJOR` 内保持 ABI 兼容。
- 预编译包的文件名带版本号（ `hmskin-demo-<版本>-x64.zip` ），并附 `SHA256SUMS`。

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
