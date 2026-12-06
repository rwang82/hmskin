# WCMP — 微信小程序作为皮肤源（引擎内置 WXML/WXSS 渲染器）

> 目标（用户拍板 2026-12）：皮肤直接用**真实的微信小程序工程**书写，hmskin 运行时原生读懂 WXML/WXSS；微信开发者工具就是预览器。范围限基础组件子集（view / text / image / input / button / scroll-view + 自定义组件展开），数据接口后续参考小程序 `setData`/数据绑定机制再定。
> 北极星页面：`/Users/rom/work/cr/lllclient` 的 `pages/parking/parking`（车位列表：flex 流式布局 + 列表 + 搜索 + 自定义导航栏），手机满屏。

## 分步与状态

| 步 | 内容 | 状态 |
|---|---|---|
| ① | **WXSS 解析 + CSS 布局引擎**（纯计算，无头数值回归） | **完成**（`wcmp/hm_wxss.*`、`wcmp/hm_css_layout.*`，`csslayoutcase` 32 条，门禁 108/0） |
| ①' | **适配层 spike**：`hm_layoutdecoder_css` 把 flex 结果写进 keelobj 的 layout obj，证明能接进现有绘制链 | **设计定稿，未写**（见 §3） |
| ② | `hm_manifest_wcmp`：WXML 解析 → css 树 → keelobj/WMP 构建（取代 `hm_manifest_xml` 空壳） | 未开始 |
| ③ | 模板与列表：wx:for / wx:if + 数据上下文，列表控件（msgout 泛化），scroll-view 运行时 | 未开始 |
| ④ | 导航栏胶囊 / 安全区 / 设备度量（rpx 与屏宽） | 未开始 |

执行约定（用户要求）：**先证实接口能按现有框架落地，再铺功能细节**——所以 ①' spike 优先于扩展布局功能。

## 1. 已落地的第一步

### 文件
- `hmskin/inc/win/wcmp/hm_wxss.h` + `src/win/wcmp/hm_wxss.cpp`：WXSS 子集解析 + 层叠
- `hmskin/inc/win/wcmp/hm_css_layout.h` + `src/win/wcmp/hm_css_layout.cpp`：flex 布局引擎 + 文字度量接口
- 回归：`HMSkinRegression/regression_main.cpp` 的 `csslayoutcase`；资产 `HMSkinRegression/assets/wxss/{parking,navigation-bar,app}.wxss`（从 lllclient 拷贝，post-build xcopy 到输出目录）
- 工程登记：`hmskin.vcxproj(.filters)` 新 filter `wcmp\inc` / `wcmp\src`

### hm_wxss（解析与层叠）
- `hm_wxss_parse(text, hm_wxss_sheet&)`：规则列表；选择器 `tag` / `.class` / `.a.b` / `.a .b`；注释、`@keyframes`（收集，布局忽略）、`--custom` 属性、`var()`、`calc()`、`env()`（桌面 = 0）、`!important`（忽略，按顺序覆盖）；不支持的特性 → `m_containerDiagnostics` 记录并跳过，不失败
- `hm_wxss_compute(sheet, root, designWidth, viewportH)`：特异性 tag 1 / class 10，同特异性后写覆盖，内联 style 最高；继承 font-size / weight / color / line-height / text-align；自定义属性沿树继承；组件默认值（image 320×240）
- `hm_css_style`：display / flex-direction / justify / align / position / box-sizing / overflow / white-space / text-align；长度 `hm_css_len{value, unit: px|%|auto}`；margin / padding 四边；flex grow/shrink/basis；字体、行高、颜色、圆角、opacity、box-shadow（字符串）；背景 url
- 单位：**一律逻辑 px**——`rpx = value × designWidth / 750`，px 原值，`%` 相对父级，`vh` 相对视口高；引擎缩放 `hm_layout_scale()` 只在边界施加（适配层写矩形时乘）

### hm_css_layout（flex 单行子集）
- `hm_css_node`：tag / classes / inline style / text / src / m_bScrollY / children；计算样式；结果矩形 `m_dX/Y/W/H`（相对父级**内容盒**，逻辑 px）与 `m_dContentW/H`（滚动容器 = 已排内容高度）
- `hm_css_text_metrics_i::Measure(text, fontPx, weight, maxW)`：`hm_css_metrics_fake`（ASCII 0.5em、其余 1.0em——确定性，回归与字体无关）；`hm_css_metrics_gdiplus`（NULL-DC MeasureString，按 (px, weight) 缓存字体）
- `hm_css_layout(root, viewportW, viewportH, ctx)`；算法：
  1. 内在尺寸：文字 → 测量；定宽高 → 直接；容器 → Σ 子项（主轴）/ max（侧轴）；**自动尺寸 = 内容尺寸**，可用空间只用于限制文字
  2. flex 基准：basis → width/height → 内容；`flex:1` = grow 1 basis 0%，`none` = 0 0 auto
  3. 剩余空间：grow 按比例；不足按 `shrink × 基准` 加权收缩，下限 = 自动最小尺寸（裁剪的元素可缩到 0，否则取内容尺寸）/ min-width(height)
  4. `justify-content` start/end/center/space-between/space-around；row-reverse / column-reverse 镜像
  5. 单行侧轴：行高 = max(容器确定侧轴, 子项外侧尺寸)；`align-items` stretch / start / center / end / baseline（按文字基线近似）
  6. margin / padding / box-sizing（默认 content-box）；`position: relative` 的 left/top 后处理；absolute 子元素按锚点独立摆放
  - `display:block` 容器 = 纵向堆叠 + stretch；scroll-view（`m_bScrollY`）主轴不限高，返回内容 extent
- 已验证的 CSS 事实：父级有 padding 时末子元素的 margin 计入自动高度

### 回归 `csslayoutcase`
- 解析三份**真实** wxss；全部选择器受支持
- 手写 parking.wxml 的静态形态（导航头 + 筛选栏 + 搜索 + 滚动区两张卡 + 加载更多 + 安全区），四种视口：iPhone 375×667 / 390×844、安卓 360×780、Pixel 412×915
- 断言全部用 rpx/px 公式表达（例：筛选栏高 88rpx、搜索框宽 `W − 532rpx`、卡片高 202rpx、价格基线对齐…），以及级叠检查（复合选择器 `.filter-item.active`、`--height` 自定义属性、文字继承、`flex:1` 解析）、GDI+ 真实字体 sanity

## 2. 已核实的框架事实（设计依据）

- 布局链：`hm_layout_obj::calcPosition()` → `decoderLayout()` → `setOutObjRect()` → `Notify(LAYOUT_POSCHANGED)` → keelobj 桥接 `KEELOBJ_POSCHANGED`（hm_layout_obj.cpp:50-62；hm_keel_obj.cpp:88-108）；解码器无工厂，JSON loader 是 if/else 链（hm_loader_keelobj.cpp:212-226）
- 程序化建树 API：`m_pKeelObjFactory->createObj<hm_keel_obj>(id)` + `_setId`（**private，friend hm_loader_keelobj**——wcmp 构建器需加 friend 或公开 setId）、`switchWndMsgSource(publisher)`、`setParent`、`setClipChildren`、`setLayoutObj`、`pushbackWMP` + `Register(pWMP, evt)`；WMP：`m_pWMPFactory->createObj<T, hmskin_event_listener_base*>(id, listener)`，`pushShowObj(district, new hm_showobj(uires, posdecoder))`（public），`new hm_rs_uires_text(textData)`，`setDrawTool(hm_ps_drawtool_gdiplus::getInstance())`；三张 rawres 表 `createObj<T, Param>(id, param)`（重复 id 抛异常）；坐标系 `m_pCoordSysFactory->getObj(CSId)`
- DPI：`m_dblLayoutScale = dpi/96`，JSON loader 在解析期 `_ScalePx`；文字测量 `hm_ps_drawtool_i::calcRect(NULL, …)` GDI+/D2D 允许 NULL DC
- 绘制：`doDrawAll` 从根 keelobj 递归（不在树里的 keelobj 不画）；`hm_lib_warm_render(root, hWnd)` 可无头渲染整棵树（内存 DC）——spike 用它验证接入

## 3. 适配层设计（下一步 spike，优先级最高）

目的：证实 flex 结果能通过现有框架的 keelobj / layout obj / DRAWSELF 链渲染，而不是只在回归里算数。

1. `hm_layout_obj::applyRect(const RECT&)`（新增）：写 `m_rect` 并 `Notify(HM_EVENT_LAYOUT_POSCHANGED)`——让级联（keelobj 桥接 → WMP）照常发生
2. `hm_layoutdecoder_css`（加进 `hm_layout_decoders.h/.cpp`）：持有 css 树根 + 度量接口；`decoderLayout()`：取坐标系客户区（缩放 px）→ 除以 `hm_layout_scale()` 得逻辑视口 → `hm_css_layout` → 遍历 css 树，把每个节点的绝对矩形 × scale 写进其映射的 layout obj（根用 `setOutObjRect`，子节点用 `applyRect`）。css 节点 → layout obj 的映射放在 `hm_css_node::m_pUser`（新增 `void*`）
3. 子 keelobj 的 layout obj **不挂解码器**（矩形由根解码器统一写入）；根 keelobj 的 layout 挂 `hm_layoutdecoder_css`，WM_SIZE → layouttrigger → 根 `calcPosition()` 触发重排
4. spike 回归：程序化建 3 层 keelobj（复用 demo 皮肤的 MsgSink 10 / CS 1，挂到 K1 下），文字节点挂 `hm_wmp_static`（字体 0 / 颜色 1 来自已加载的 manifest）；WM_SIZE 后 `hm_keelobj_get_layout_rect` 断言与 css 矩形一致；`hm_lib_warm_render` 不崩

## 4. 第二步 `hm_manifest_wcmp` 设计要点（待 spike 后展开）

- 取代 `hm_manifest_xml`（空壳）：实现 `hm_manifest_base`（`isAvailable` / `visit`），`visit` 不走 section loader，自己构建：读页面 `.wxml` + `.wxss`（+ app.wxss / 组件 wxss）→ `hm_css_node` 树（WXML 元素 → css 节点；`class` / `style` / 文本 / `scroll-y`）→ `hm_wxss_compute` → keelobj/WMP 构建（§2 的 API）→ 根 keelobj 挂 `hm_layoutdecoder_css`
- 组件映射：view → keelobj + `hm_wmp_bkgnd`/`hm_wmp_static`（有文字）；text → `hm_wmp_static`；image → pic showobj（RawPic 表自动登记）；input / button / scroll-view → 对应 WMP；`bindtap` → keelobj id 事件（宿主按 id 接）
- `rpx`：designWidth = 页面逻辑宽度（满屏手机），与窗口尺寸的关系待定（④）

## 5. 待用户确认

- 数据接口（③）：参考小程序 `setData` / 数据绑定的形态
- 窗口与 rpx 的关系：固定逻辑尺寸拉伸 vs 随窗口重排（①' 之后决定）

## 6. 不在本阶段
WXML 解析 / 渲染 / 事件（②）；wx:for / wx:if / scroll-view 运行时（③）；多行文字换行与省略渲染；wrap 多行 flex；grid / table；动画、过渡、阴影**渲染**（样式值已保留）
