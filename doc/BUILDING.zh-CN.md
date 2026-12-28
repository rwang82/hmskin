# hmskin 构建指南

**中文** | [English](BUILDING.md)

## 前置（一次性）

VS Installer 确认已装：
- **Desktop development with C++** 工作负载
- **C++ ATL for v143 build tools**（6 个文件 include AtlConv.h，缺了编译失败；组件名跟着工具集走，
   只有 VS 2026 的机器上读作 "v145"）
- 最新 Win10/11 SDK

**VS 2022 和 2026 都能编**：`Directory.Build.props` 统一给五个工程定工具集（各工程不自带）——
**v143**，因为多数 C++ 开发者装的是 VS 2022。VS 2026 把它当可选组件
"MSVC v143 - VS 2022 C++ x64/x86 build tools" 提供；只有新工具集的机器也能编，先：

```
set HMSKIN_TOOLSET=v145
```

（msbuild 命令行上 `/p:PlatformToolset=v145` 同效。）

## 命令行构建（推荐给 CI / 远程协作）

打开 **Developer Command Prompt for VS**，cd 到仓库根：

```
build.cmd                rem Debug ARM64（日常默认）
build.cmd all            rem 全 6 配置（Win32/x64/ARM64 × Debug/Release）
build.cmd Release        rem Release ARM64（只给配置词时平台保持 ARM64）
```

- 全量输出重定向到 **build.log**（仓库根，已 .gitignore）——Mac/协作者直接读文件
- 任一配置失败 exit code 非零（CI 可判）
- msbuild 不在 PATH 时自动用 vswhere 探测

## Visual Studio 构建

打开 `hmskin.sln`，Configuration Manager 选配置，常规 F7。

## 产物位置

每个工程输出到自己的目录，互不混杂：

```
hmskin\{Platform}\{Configuration}\            hmskin.dll + hmskin.lib（引擎），obj\ 在旁边
demo\{Platform}\{Configuration}\              demo.exe + demo.hm.manifest + image\        （JSON 皮肤 demo）
demo_wcmp\{Platform}\{Configuration}\         demo_wcmp.exe + wcmp\                        （小程序 demo）
HMSkinRegression\{Platform}\{Configuration}\  HMSkinRegression.exe + manifest + image\     （JSON 皮肤门禁）
HMSkinRegressionWcmp\{Platform}\{Configuration}\  HMSkinRegressionWcmp.exe + wcmp\ + wxml\ （页面皮肤门禁 + 预览宿主；
                                                                                wxml\ 是它自己的夹具）
```

（{Platform} = Win32 | x64 | ARM64。）别的工程要用引擎，就从 `hmskin\{Platform}\{Configuration}\` 取
`hmskin.dll` + `hmskin.lib`（Debug 再带 `.pdb`）——和 demo、门禁链接 / 拷贝的是同一份文件；此外不再另发副本。demo 运行需 `demo.exe + hmskin.dll + demo.hm.manifest + image\`
同目录（PostBuild 自动复制，命令行/VS 构建均生效）。

## 常见失败

| 症状 | 原因 |
|---|---|
| AtlConv.h 找不到 | 缺 ATL 组件（见前置） |
| build tools for v143 cannot be found | 机器上只有更新的工具集：装 v143 组件，或 `set HMSKIN_TOOLSET=v145` |
| .pch 找不到 | PCH 条件需逐平台写在 stdafx.cpp 条目（历史踩坑），Rebuild 一次 |
| ARM64 平台不存在 | 旧 sln；确认拉了最新 master |

## 无头回归门禁

`run_regression.cmd`（仓库根）是第二道、不依赖会话的检查：先跑 HTML 皮肤往返自测
（`tools/htmlskin.py`，demo 皮肤必须转换字节一致），再只构建 hmskin +
HMSkinRegression 控制台项目并运行无头引擎断言（生命周期/DPI 数学/契约/滚动/消息列表）。
退出码 = 失败用例数；输出落 `regression.log`。与 `tools/smoke_test.py` /
`e2e_test.py`（驱动 GUI demo、必须交互桌面会话）不同，这道门禁随处可跑——
ssh 直连也行。它建的是 Release：断言被编掉，「释放后碰巧没崩」也能过。
`tools\run_regression_debug.cmd` 是同一道门禁的 Debug 版——两个回归 exe 都建成 Debug、
每条路径都跑（JSON 门禁 + 页面皮肤十六条）：改了生命周期相关的代码（释放 / 销毁、
观察者、投递消息）之后跑它。输出落 `regression_debug.log`；退出码同上。
