# 把小程序工程直接当桌面 UI：不生成代码，微信开发者工具就是预览器

一个 Win32 客户端的 UI 要换成小程序那一套，通常有两条路：嵌一个 WebView，或者把页面重写成
客户端框架的写法。前者要背一个浏览器运行时，后者等于把页面重做一遍。

hmskin 走的是第三条：**引擎自己读懂 WXML / WXSS**。小程序工程原样放进目录，不生成任何中间代码，
改一行 `wxss` 立刻能在桌面上看到。

## 它到底做了什么

```cpp
// 程序的 app.json 就是清单；pages[0] 是入口页
hm_lib_startup( &param, L"wcmp\\app.json", &pRoot );
// ... 开窗、接管，和任何皮肤一样（ hm_wndpropid_connect ）...
hm_page_set_data( pRoot, L"{ \"parkingList\": [ ... ] }" );   // setData：页面自己重渲染
// 点 tab bar 到达为 HMSKIN_EVENT_PAGE_EVENT { "handler": "switchTab", dataset: { "path": ... } }
hm_page_show( pRoot, L"/pages/mine/mine" );                    // 宿主的回答：把这页切到前台
```

一个程序（ `app.json` 里有哪几页、哪几页是 tab 页、自定义 tab bar 组件）、若干页面
（ `.wxml` / `.wxss` / `.json` + 自定义组件），加上宿主给的三个东西：

| 宿主给什么 | 对应小程序里的什么 |
|---|---|
| `hm_page_set_data` | `setData` 的那一侧——页面自己重渲染 |
| `HMSKIN_EVENT_PAGE_EVENT` | `bindtap`：处理函数名 + `dataset`，语义由宿主定 |
| `hm_page_set_formatter` | `<wxs>` 里的函数：引擎不跑 wxs，宿主按名字登记 |

**页面的脚本从不运行。** 这是刻意的：引擎只负责把页面画出来、把交互报上去，
「点击之后发生什么」永远由宿主决定。

## 支持到什么程度

- **布局**：flex（多行）、`rpx` / `vh` / `env()`、`position: fixed`、`border-radius`、
  `linear-gradient`、SVG 背景图、`transform: translate`、`z-index` 层叠
- **模板**：数据绑定、`wx:for` / `wx:if`、事件（处理函数名 + `data-*`）
- **组件**：`view` / `text` / `image`（含 `mode`）/ `input` / `button` / `scroll-view`，
  以及自定义组件——带小程序的样式隔离
- **程序**：页面栈、自定义 tab bar、设备档案与导航栏、`scroll-view` 的拖动 + 惯性
- **字体**：CSS 字体栈回退、单色 emoji 按字形切段、彩色 emoji 用系统彩色字体光栅成透明图片

## 为什么不是「嵌一个 WebView」

| | WebView / CEF | hmskin |
|---|---|---|
| 运行时 | 一个浏览器（几十到几百 MB） | 一个约 1 MB 的 DLL |
| 进程 | 独立进程，跨进程通信 | 同进程，同一个消息循环 |
| 渲染 | 浏览器合成器 | GDI+ / Direct2D 直接画，和宿主共用绘制链 |
| 和宿主窗口的关系 | 窗口嵌套（airspace 一类的问题） | 本来就画在宿主的客户区里 |

代价是明确的：这是一个**子集**，不是完整的小程序运行时——没有 `wxs` 执行、
没有云函数 / 支付 / 登录，能力是照着真实页面一条一条补出来的。

## 一个真实例子

`demo_wcmp/` 是一个能跑的程序：lllclient 的车位列表、集市、「我的」页，和从「我的」
进去的三个列表页、about / settings / 资料页——**这些页面就是它们自己的 wxml / wxss**，
引擎从文件画出来，宿主代码约 400 行，分五步（`ReadMe.txt` 逐步说明）。

![demo_wcmp - 车位页](../img/demo_wcmp_parking.png)

车位卡片上的三张插画是手绘的扁平 SVG（源文件在 `tools/art/`，一条命令重渲），
真实接入时这些图来自后端。

## 并排看一眼

![同一个车位页：左 hmskin 引擎，右微信开发者工具](../img/wcmp_vs_devtools.png)

左边是引擎画的（`demo_wcmp.exe`），右边是微信开发者工具的模拟器——**同一份
`parking.wxml` / `parking.wxss`**，谁都没改过。两边的数据不同（左边是宿主喂的样例，
右边连着真实后端），但布局、字号、颜色、tab 栏、卡片圆角是同一套规则算出来的。

## 怎么保证「和微信一样」

这件事没有捷径，只有一条纪律：**实测 > 基础库源码 > 官方文档**。

- 微信开发者工具的自动化接口（`cli auto` + `miniprogram-automator`）量真实像素和盒子尺寸
- 量到的数字写进 `doc/WCMP.md`，不写在脑子里
- 每条页面路径都有门禁：28 条路径、每条上百条断言；加上 JSON 皮肤那边的 108 条，
  CI 每次推送都跑

举一个具体的例子：列表变长时 `height: 100%` 的容器会不会被内容顶开？规范上不会，
但只有拿真实页面在开发者工具里量过，才敢照着写——`flex` 的收缩下限、`rpx` 的取整方向、
胶囊的位置，都是这么一条一条定下来的。

## 怎么试

[Releases](https://github.com/rwang82/hmskin/releases) 里的 `hmskin-wcmp-<版本>-x64.zip`
解压即可运行，不用编译。想改东西：`wcmp\` 目录里就是小程序工程，改 `.wxss` 再运行，
改动就在屏幕上。

> 微信是腾讯公司的商标。本文中的「微信」仅用于描述所兼容的平台行为，
> hmskin 是独立项目，与腾讯无关联，未获其背书。
