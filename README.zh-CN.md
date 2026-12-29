# hmskin

**中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
![Platform](https://img.shields.io/badge/platform-Win32%20%7C%20x64%20%7C%20ARM64-0078D6)
[![CI](https://github.com/rwang82/hmskin/actions/workflows/ci.yml/badge.svg)](https://github.com/rwang82/hmskin/actions/workflows/ci.yml)

![hmskin Gallery：Tab、开关、单选、弹出菜单、自滚动列表——全部引擎自绘](doc/img/demo.gif)

**把已有 Win32 应用的界面，整体替换为 DirectUI 自绘引擎**——不重写 UI 代码，
也不依赖原生控件渲染。

hmskin 结合了 Windows 界面史上两条互不相通的路线：

| | 传统换肤方案 | 主流 DirectUI 方案 | **hmskin** |
|---|---|---|---|
| 接管已有程序 | ✓ hook + 子类化，宿主零改造 | ✗ 必须用它的框架重写 UI | ✓ **hook 已有窗口，宿主零改造** |
| 控件渲染 | 皮肤位图模板，按标准控件类型逐一适配 | 完全自绘（无句柄逻辑控件） | ✓ **完全自绘**：keelobj 绘制树 + 控件状态机 |
| 皮肤形态 | 二进制皮肤文件，外观只读 | XML 布局 + 代码驱动 | ✓ **JSON manifest**，或**原样读取的小程序工程（WXML / WXSS）** |
| 控件行为 | 沿用系统控件逻辑 | 自绘控件类 | ✓ WMP 行为类 + 12 种事件回调 |
| Agent 内省 | ✗ 皮肤文件只读，无运行时视图 | 部分框架有调试检查器 | ✓ **内嵌 agent 服务**：实时控件树 / 截图 / 合成输入，封装为 MCP 工具 |

> 一句话：**换肤方案的接入成本，DirectUI 的渲染与行为自由度**——这是两类传统路线
> 都不具备的组合。宿主窗口的客户区被引擎变成一块 DirectUI 画布：原生控件被替换
> 为自绘控件树（按钮/复选框/开关/单选/Tab/滚动条/菜单/进度条…），连标题栏三钮、
> 根菜单栏与 `TrackPopupMenu` 弹出菜单一并接管；渲染后端三选一
> （GDI / GDI+ / Direct2D+DirectWrite）。

**宿主程序零配合**：你的代码照常调 `CreateWindow`、`TrackPopupMenu`、响应 `WM_COMMAND`，
hmskin 在引擎内部透明接管渲染与交互。

![hmskin Gallery — 四个章节，全部引擎自绘](doc/img/demo_gallery_all.png)

> 上图是 `demo/` 演示程序（零皮肤概念的原生代码写成），一个窗口四个章节：
> **基础交互**（按钮、8 态复选框、开关、单选）、**文本与数据**（字阶 + 进度条）、
> **菜单**（引擎画的弹出菜单标本 + 可现场打开的 `TrackPopupMenu` 接管）、
> **滚动与容器**（自持滚动的消息列表）。标题栏、菜单栏、弹出菜单、Tab、滚动条——全部由引擎自绘。

## 五分钟试一下

下载 [`hmskin-demo-x64.zip`](https://github.com/rwang82/hmskin/releases/latest)
（ARM64 机器取 `-ARM64` 那个），随便解压到哪儿，运行 `demo.exe`。不用编译、不用安装——
这个 zip 本身就是程序。

然后改点东西，看它变：

1. `image\` 就是皮肤，全是普通 PNG，名字写在 `demo.hm.manifest` 里
2. 重画 `image\btn_nor.png`，或者把 manifest 里的 `#FF5C1F` 改成别的颜色
3. 再运行 `demo.exe` —— 改动就在屏幕上

`demo.hm.manifest` 是 JSON：颜色、字体、布局和控件树全都可读。同一个 zip 里的 `sdk\`
带 `hmskin.lib`、头文件和接入指南（把引擎挂进你自己的程序）；`hmskin-wcmp-*.zip`
是小程序示例——同一套引擎直接读一个 WXML/WXSS 工程。

（如果 Windows 提示缺 `VCRUNTIME140.dll`，装一下
[VC++ 2015-2022 运行库](https://aka.ms/vs/17/release/vc_redist.x64.exe)——多数机器上已经有了。）

二进制没有签名（暂时没买证书），所以发布页上 zip 旁边放了 `SHA256SUMS`——
`shasum -a 256 -c SHA256SUMS` 能确认你拿到的就是发布的那份。

## 核心特色

### 透明接管（Transparent Takeover）

```cpp
// 宿主代码 —— 完全原生写法，零皮肤概念
case WM_RBUTTONDOWN:
    hMenu = ::CreatePopupMenu();
    ::InsertMenuItem( hMenu, IDM_ABOUT, FALSE, &mi );
    ::TrackPopupMenu( hMenu, TPM_LEFTALIGN, x, y, 0, hWnd, NULL );  // ← 被 hmskin 劫持
    break;

case WM_COMMAND:
    switch ( LOWORD(wParam) ) {
    case IDM_ABOUT:   // ← 选单按原生语义投递回来，现有 handler 无感工作
        ...
    }
```

调用 `hm_lib_enable_trackpopupmenu_hook(root, TRUE)` 后，原生 `TrackPopupMenu` 调用
被引擎接管并皮肤化，选单按 `PostMessage(WM_COMMAND, id)` 送回属主窗口。

### 声明式皮肤（JSON Manifest）

皮肤的全部定义——位图、布局、字体、色板、行为配置——在 JSON 里。
美术改皮肤不碰 C++、不改引擎重编译。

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

### 页面皮肤（用小程序工程当皮肤）

第二种皮肤源：引擎**原样读一个小程序工程**——`app.json`、`.wxml`、`.wxss`、`.json`
和组件，不生成任何代码。页面是一份活文档：flex 布局、`rpx` / `vh` / `env()`、
按 JSON 树求值的数据绑定与 `wx:for` / `wx:if`、`bindtap` 以处理函数名 + dataset 报给宿主、
scroll-view、输入框、带小程序样式隔离的自定义组件、自定义 tab bar，以及一个页面常驻的程序
（ `hm_page_show` ）。数据由宿主交（ `hm_page_set_data`，即 `setData` 的那一边 ），
点击意味着什么由宿主定——页面的脚本从不运行。

```cpp
// 程序的 app.json 就是清单；pages[0] 是入口页
hm_lib_startup( &param, L"wcmp\\app.json", &pRoot );
// ... 开窗、接管，和任何皮肤一样（ hm_wndpropid_connect ）...
hm_page_set_data( pRoot, L"{ \"parkingList\": [ ... ] }" );   // setData：页面自己重渲染
// 点 tab bar 到达为 HMSKIN_EVENT_PAGE_EVENT { "handler": "switchTab", dataset: { "path": ... } }
hm_page_show( pRoot, L"/pages/mine/mine" );                    // 宿主的回答：把这页切到前台
```

`demo_wcmp/` 是它的全部：约 400 行宿主代码（内有 ReadMe 逐步说明）；
设计日志——每一条实测的小程序行为、每一个决定和门禁——在 `doc/WCMP.md`
（实测用微信开发者工具，取法在 `doc/WECHAT_DEVTOOLS.md`）。
它的两个页面，由引擎从 lllclient 自己的 wxml / wxss 画出来（车位列表与「我的」页；
底部 tab bar 是开发者写的组件）：

| 车位 | 我的 |
| --- | --- |
| ![demo_wcmp - 车位页](doc/img/demo_wcmp_parking.png) | ![demo_wcmp - 我的页](doc/img/demo_wcmp_mine.png) |

### 组合式控件（一份状态机，多种控件）

checkbox 的八态状态机 + 位图族 + 继承钩子 = 复选框 / 开关(Toggle) / 单选(Radio) 三种控件。
换肤只需换位图，行为引擎不变。

### 面向 AI Agent 的内省与操控（Agent-Ready Introspection）

demo 内嵌一个极小的 agent 服务（TCP 127.0.0.1:9321，JSON 行协议），
暴露实时控件树、截图与合成输入。`tools/hmskin_mcp.py` 将其封装为
六个 MCP 工具——`load_manifest` / `dump_tree` / `live_tree` /
`screenshot` / `click_keelobj` / `stop_demo`——经 ssh 隧道可达，
任何 AI Agent 都能直查结构、直接操控 UI，无需从截图像素反推：

```
live_tree 节点 -> { "id": 3, "parentId": 1, "visible": true,
                    "rect": { "l": 46, "t": 160, "r": 256, "b": 202 } }
click_keelobj(3) -> WM_LBUTTONDOWN/UP 经消息 trace 实证
```

引擎本身零网络——只提供内省接口，由宿主程序自行决定服务方式
（见 `tools/hmskin_mcp.py --selftest`）。

结构为什么胜过像素、线上协议、以及这件事的边界：[`doc/AGENT.md`](doc/AGENT.md)（英文）。

## 支持的控件

| 控件 | WMP 类 | 要点 |
|---|---|---|
| 按钮 | `hm_wmp_button` | 三态位图（normal/hover/press）+ 禁用态 |
| 复选框 | `hm_wmp_checkbox` | `setCheck()` 状态 API；八态状态机 |
| 开关(Toggle) | `hm_wmp_checkbox` 换肤 | 药丸位图族即开关，零引擎改动 |
| 单选(Radio) | `hm_wmp_radio` | 继承 checkbox；已选中点击不翻转；组语义由应用层驱动 |
| Tab 标签条 | `hm_wmp_tabheader` | 雪碧图三态 + 选中态；键盘 ←/→ 循环切换 |
| 滚动条 | `hm_wmp_scrollbar` | 值域 API；拖动/端钮/滚轮三路输入；容器内自动步进 |
| 滚动视口 | `hm_wmp_scrollview` | 静态子树滚动：manifest 子树 + ClipChildren 视口；拖动/滚轮/钳位/失效全引擎化，宿主零粘合；纵向状态在共享的 `hm_scroll_core` |
| 聊天消息列表 | `hm_wmp_msgout` | MsgOutEditor v1b：自持滚动（同一个 `hm_scroll_core`，直接驱动滚动条）、条目可扩展（text / image 经 `hm_msgout_item_i`）、IM 风格气泡（对方/自己/系统）、贴底、免打扰、惯性滚轮、拖选 + Ctrl+A / Ctrl+C |
| 根菜单栏 | `hm_wmp_rootmenu` | 标签直接读 HMENU（`GetMenuItemInfo`） |
| 弹出菜单 | `hm_wmp_popupmenu` | 引擎自建弹窗、自适尺寸、自绘条目、边缘翻转、键盘导航、禁用项、发丝分隔线；字体/颜色可 manifest 配置；透明接管或主动调用 |
| 背景面 | `hm_wmp_bkgnd` | 纯面：纯色 / 九宫格位图 district |
| 静态文本 | `hm_wmp_static` | 带文字的静态面（Win32 STATIC 的角色），可带背景；文字走 `hm_wmp_set_text()`/`_at()` 实时刷新，像素缓存自动失效 |
| 非客户区 | `button_nca` / `bkgnd_nca` / `drawtrigger_nca` | 皮肤标题栏、边框、最小化/最大化/关闭三钮 |
| 进度条 | 纯 manifest 拼装 | 轨道 + 填充 dock 厚度即百分比，零引擎改动 |

## 可扩展架构

### 绘制引擎可插拔（DrawTool）

```
hm_ps_drawtool_i (抽象基类)
├── hm_ps_drawtool_gdi      ← GDI 后端
├── hm_ps_drawtool_gdiplus  ← GDI+ 后端（Release 默认）
└── hm_ps_drawtool_d2d      ← Direct2D + DirectWrite 后端（Debug 全启用）
```

manifest 里每个 WMP 声明 `"DrawTool": "D2D" / "Gdiplus" / "Gdi"`，换后端只改一个字符串；
宿主程序还可用 `demo.exe --drawtool D2D` 式参数在运行时整体覆盖（性能对比、环境适配）。

D2D 后端当前为混合形态（M1）：**文字绘制走 DirectWrite**（质量与 GDI+ 持平、
字形抗锯齿更现代），位图/纯色/文本测量转发 GDI+（布局度量零位移）。
位图路径的 D2D 原生化（M2）按 A/B 性能数据推进——实测 D2D 文字路径
每次绘制含 DC render target 往返（1394µs vs GDI+ 166µs），往返成本
是 M2 的头号设计约束，性能观测设施已常开（每次运行自动产出
`hmskin_perf.log`）。

### 皮肤加载器可插拔（Loader）

```
hm_wmp_loader_base (抽象基类)
├── hm_wmp_button_loader
├── hm_wmp_checkbox_loader
├── hm_wmp_radio_loader
├── hm_wmp_scrollbar_loader
├── hm_wmp_popupmenu_loader
├── ... ( 17 个控件加载器 )
└── hm_wmp_loader_depot     ← 按类名分发（"hm_wmp_button" → button_loader）
```

新增控件 = 新增一个 WMP 类 + 一个 loader + depot 注册一行。
`DECLARE_FACTORY` 宏自动生成工厂注册，manifest 按类名实例化。

### 布局系统（LayoutDecoder）

| 解码器 | 语义 | resize 时 |
|---|---|---|
| `corner` | 某角 + 定宽高 | 只跟角走，尺寸不变 |
| `dock` | 贴某边 + 定厚 | 厚度不变，其余贴满 |
| `offset` | 四边内缩 | 宽高随参考伸缩 |
| `clientarea` | = 宿主客户区 | 跟随（被接管的原生控件） |

写新解码器继承 `hm_layoutdecoder_i`，loader 注册即可。

### 绘制缓冲框架（hm_wmp_display 基类）

新控件继承 `hm_wmp_display`，只实现 `_render(hDC, rcCanvas)`（局部坐标系，
对"画到屏幕还是离屏"无感），交互处理器里一行 `drawSelf(pKeelObj, hwnd)`。
缓冲策略三档声明式：`BUF_NONE`（直画）/ `BUF_ALLOC`（点击级现建）/
`BUF_CACHE_SIZE`（真像素缓存：首绘一次、其后 blt；脏标记失效，有状态
控件状态感知）。失效全自动——控件状态变化与宿主文字更新
（`hm_wmp_set_text`）都经观察者链自动作废缓存，控件作者与宿主都不需要
碰 `InvalidateRect`。

### DPI 感知

`hm_startup_param` 第三参 `uDpi`（默认 96）——manifest 按 96dpi 基准编写，
loader 在咽喉点自动缩放到物理像素。GDI+ 点制字体由 Graphics 真实 DPI 自动换算。

## 工作原理

```
hm_lib_startup( manifest )          ← 解析清单（ JSON，或一个小程序 ）→ 装配 keelobj 树 + WMP + 资源
    ↓
hm_wndpropid_connect( hWnd, id )    ← 把皮肤绑到已有 HWND
    ↓
Hook 拦截窗口消息                    ← WH_CALLWNDPROC / WH_MOUSE / API hook
    ↓
消息分发给各 WMP                     ← 按消息类型路由到控件处理器
    ↓
WMP 自绘替代默认渲染                 ← GDI/GDI+ 位图 + 文字 + 九宫格拉伸
    ↓
交互回调宿主( onHKSkinEvent )        ← 观察者模式，12 种事件（含页面皮肤的两个）
```

## 快速集成

```cpp
#include "hmskin.h"
#include "hmskin_event_listener_base.h"

// ① 实现事件监听器
class my_listener : public hmskin_event_listener_base {
    virtual void onHKSkinEvent( unsigned int uEventId, void* lParam1, void* lParam2 ) {
        // 12 种事件：BTN/CHK/RADIO/TAB/MENU-POP/MENU-BAR/SCROLLBAR/TRACKPOPUP
        // + MSGOUT_COPY + PAGE_EVENT / PAGE_INPUT（页面皮肤）
    }
};

// ② 启动引擎
my_listener listener;
hm_startup_param param( hInstance, &listener, 120 );  // 120 = 系统 DPI
hm_lib_startup( &param, _T("myapp.hm.manifest"), &g_pHMRoot );

// ③ 连接窗口
CreateWindow( ... );
hm_wndpropid_connect( g_pHMRoot, hWnd, 258 );

// ④（可选）启用透明菜单接管
hm_lib_enable_trackpopupmenu_hook( g_pHMRoot, TRUE );

// ⑤ 退出
hm_lib_shutdown( g_pHMRoot );
```

详细指南见 **`doc/INTEGRATION.zh-CN.md`**（五步接入 / manifest 速查 / WMP 清单 / 事件表 / 页面皮肤 / 已知坑）。
页面皮肤的接法一样，只是清单换成 `wcmp\app.json`——`demo_wcmp/ReadMe.txt` 逐步讲了一遍。

## 构建

### 命令行（推荐 CI / 远程协作）

```
build.cmd                    ← 日常开发（默认 Debug ARM64）
build.cmd all                ← 全 6 配置
```

全量输出重定向到 `build.log`，任一失败 exit code 非零。详见 `doc/BUILDING.zh-CN.md`。

### Visual Studio

打开 `hmskin.sln`，配置矩阵 **{Win32, x64, ARM64} × {Debug, Release}**，直接生成。
每个工程输出到自己的目录（`demo\ARM64\Debug\`、`demo_wcmp\ARM64\Debug\`、`HMSkinRegressionWcmp\ARM64\Release\`……），
各自带着自己需要的素材。

### 前置

- Visual Studio 2022 或 2026，工作负载 "Desktop development with C++"
- 不需要 ATL / MFC——裸 Win32 + GDI+
- Windows 10/11 SDK

### 冒烟测试

```
python tools\smoke_test.py --no-screenshot    ← manifest 校验 + 事件链
python tools\smoke_test.py                    ← + 金图容差比对
python tools\smoke_test.py --perf D2D         ← 渲染后端性能 A/B（滚轮场景）
python tools\smoke_test.py --perf Gdiplus
python tools\smoke_test.py --tree           # 控件树转储 + 断言
python tools\e2e_test.py              # 交互 E2E（需 demo 已启动）
run_regression.cmd                 # 无头引擎门禁（无需桌面会话）
```

金图基线（`tools/golden/`）守护 Debug demo 当前的外观（D2D 默认停用后文字是 GDI+；
有意改了标题 / 章节 / 文字后端后：启动 demo，`python tools\e2e_test.py --gold`，再跑冒烟）；`--perf` 模式自动
切后端跑滚轮场景，优雅退出后打印 `hmskin_perf.log`（count/avg/p50/p95/直方图）。
E2E 套件经 demo 内嵌 agent 服务驱动运行中的 demo——章节金图 +
按钮/开关/单选/菜单交互，按事件日志与像素 diff 断言。

## 仓库结构

| 目录 | 说明 |
|---|---|
| `hmskin/` | 核心 DLL（hook × DirectUI 换肤引擎） |
| `demo/` | 集成示例（「基准台」Gallery：四章节控件标本 + 事件日志 + token 表） |
| `demo_wcmp/` | 页面皮肤示例：一个小程序（lllclient 的车位 / 我的两页 + 两个占位页）当皮肤，约 250 行宿主代码分五步，`ReadMe.txt` 逐步说明 |
| `HMSkinRegression/`、`HMSkinRegressionWcmp/` | 两个无头门禁（JSON 皮肤 / 页面皮肤，后者兼页面预览宿主） |
| `tools/` | `smoke_test.py` + `e2e_test.py` GUI 套件 + `hmskin_mcp.py` agent 桥 + `gen_skin.py` 位图生成器 + `show_wcmp*.cmd` / `demo_wcmp.cmd` 启动器 + `cap_wcmp_readme.ps1`（重拍上面两张 demo_wcmp 截图）+ `art/`（demo_wcmp 插画的 SVG 源）（`htmlskin.py` 已搁置，只为 selftest 留着） |
| `doc/` | `INTEGRATION.zh-CN.md` 宿主指南 + `BUILDING.zh-CN.md` 构建指南 + `Architecture.md` 引擎内部 + `AGENT.md` agent 接口（控件树 / 截图 / 点击，英文）+ `RISK.zh-CN.md` hook 换肤的风险与应对（改了什么 / 崩了怎么办 / 什么时候不该用）+ `WCMP.md` 页面皮肤设计日志 + `MsgOutEditor.md` 聊天列表规格（均有英文版，Architecture / WCMP / MsgOutEditor 为中文）+ `articles/` 对外的两篇（小程序当桌面 UI / 给老程序装 agent 接口）+ `img/` 截图 |
| `tools/golden/` | 金图回归基线（冒烟守护的渲染外观） |
| `DESIGN.zh-CN.md` | 设计系统（色板/字阶/布局/组件规范，[英文版](DESIGN.md)） |

## 平台与依赖

- **语言**：C++ (Win32 API + GDI/GDI+)，无 MFC 依赖
- **平台**：Win32 / x64 / **ARM64**（Windows 10/11 SDK）
- **工具集**：v143（Visual Studio 2022）；VS 2026 加 `HMSKIN_TOOLSET=v145` 也能编
- **依赖**：gdiplus + jsoncpp 1.9.6（源码已内置 `hmskin/dependence/json/`）

## 注意事项

- 源码注释已全英文；少数 UI 字符串与一处字体名匹配仍为中文（i18n 待办）
- `TreatWarningAsError` 关闭（历史告警 C4267/C4244/C4996 不影响功能）
- DPI Phase 1 已落（静态缩放）；Per-Monitor 动态换档属后续专项

## 项目历史

| 时间 | 事件 |
|---|---|
| 2016 | 初版：VS2008 起步，VS2013 v120_xp，仅 32 位，jsoncpp 0.5 预编译库 |
| 2026-10 | 现代化：VS2026 v145、三平台、jsoncpp 1.9.6 源码、UTF-8 manifest、指针宽度安全化、透明 TrackPopupMenu 接管、DPI Phase 1、脏区裁剪、绘制缓冲框架、冒烟测试基建、集成文档、**Direct2D/DirectWrite 文字后端（M1）+ 渲染性能 A/B 设施**、金图回归基线、装载时序根因修复、内嵌 agent 内省 + MCP 桥、真像素缓存（观察者自动失效）+ 宿主文字 API、E2E 交互回归套件 |

## 参与贡献

构建、测试与 PR 规则见 [CONTRIBUTING.md](CONTRIBUTING.md)。无头门禁
（`run_regression.cmd`）是每次引擎改动必须通过的契约；Gallery 是项目的脸面，
改了外观就同步刷新章节金图和 `doc/img/`。

## 商标

*微信* 是腾讯公司的商标。hmskin 是独立的开源项目，与腾讯无关联，未获其背书或赞助。
文中的 *WXML* / *WXSS* 仅指引擎所读取的标记与样式格式的名称，不构成任何背书声明。

## 许可

MIT——自由使用、修改、分发（含商业产品），仅需保留版权声明。
以 [LICENSE](LICENSE)（英文权威版本）为准，
[LICENSE.zh-CN.md](LICENSE.zh-CN.md) 为中文参考译文。

内置的 jsoncpp 组件按其自带许可（Public Domain / MIT）分发，不受上述限制。
