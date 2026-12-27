# WCMP — 小程序工程作为皮肤源（引擎内置 WXML/WXSS 渲染器）

> 目标（用户拍板 2026-12）：皮肤直接用**真实的微信小程序工程**书写，hmskin 运行时原生读懂 WXML/WXSS；微信开发者工具就是预览器。范围限基础组件子集（view / text / image / input / button / scroll-view + 自定义组件展开），数据接口后续参考小程序 `setData`/数据绑定机制再定。
> 北极星页面：`/Users/rom/work/cr/lllclient` 的 `pages/parking/parking`（车位列表：flex 流式布局 + 列表 + 搜索 + 自定义导航栏），手机满屏。

> **商标说明**：微信是腾讯公司的商标。本文中的“微信”仅用于描述所兼容的平台行为，
> hmskin 是独立项目，与腾讯无关联，未获其背书。

## 分步与状态

| 步 | 内容 | 状态 |
|---|---|---|
| ① | **WXSS 解析 + CSS 布局引擎**（纯计算，无头数值回归） | **完成**（`wcmp/hm_wxss.*`、`wcmp/hm_css_layout.*`，`csslayoutcase` 32 条，门禁 108/0） |
| ①' | **适配层 spike**：`hm_layoutdecoder_css` 把 flex 结果写进 keelobj 的 layout obj，证明能接进现有绘制链 | **完成**（`hm_layout_obj::applyRect`、`hm_css_node::m_pUser`、`hm_layoutdecoder_css`；spike 回归 `cssspikecase` 在 ② 改走 loader 链后已删除，见 §3） |
| ② | `hm_manifest_wcmp`：WXML 解析 → css 树 → keelobj/WMP 构建（取代 `hm_manifest_xml` 空壳） | **完成，已提交 8b4bdf3**（见 §4；数据绑定部分自 ③ 起由 §7 取代） |
| ③ | 模板与列表：wx:for / wx:if + 数据上下文（setData），事件（处理函数名 + dataset，微信模型；查询 API 的命名随事件模型一起定，B12），列表控件（msgout 泛化），scroll-view 运行时；**其后：组件样式隔离（styleIsolation，B8/B9）**；`<button>` 的四态外观已提前完成（2026-12-08），剩下 `loading` / `open-type` / hover 时间参数随数据绑定一起 | **完成，已提交 9bab6f4**：③-1 静态绑定 → ③-2 `wx:for` → ③-3 事件 → ③-4 滚动 + 输入 → ③-5 样式隔离 + 文字按步进（各步的依据、落地与门禁见 §7.1 ~ §7.6；事件 / 隔离 / 文字的语义以**开发者工具实测**为准）→ **③-5b 字体回退与 emoji**（2026-12-20：车位卡片的 📍 是方框；先 spike 再定，按字形切成字体不同的几截，见 §7.7）→ **③-5c 彩色 emoji**（2026-12-20：DC render target + 彩色字体标志把 Segoe UI Emoji 的字形光栅成透明图片，经 GDI+ 画在文字的基线上，见 §7.8）；列表控件（msgout 泛化）、`loading` / `open-type` / hover 时间参数仍未做 |
| ④ | 导航栏胶囊 / 安全区 / 设备度量、**rpx 随视口宽度**（微信：rpx = 视口宽 / 750，窗口变宽时重算，B14）、页面 json / tabBar（B11）；预览宿主届时从回归 exe 拆成独立工程（B13） | **进行中**：④-1 设备档案 + 导航栏走对分支 + `env()` 完成（2026-12-13；胶囊**不画**，只留它的位置；语义照**开发者工具实测**；门禁 108 + 106 + 82 + 68 + 101 + 101，见 §8.1）→ **圆角 `border-radius`**（插在中间的一步：④-1 验收时用户提出；完成 2026-12-13，语义照**开发者工具实测**；门禁 108 + 107 + 83 + 69 + 73 + 102 + 102，见 §8.2）→ **④-2a 视口单位 + 拉伸重渲染**（完成 2026-12-13；`position: fixed` 按用户决定拆到下一步；门禁 108 + 117 + 87 + 73 + 77 + 112 + 112，见 §8.3；④-1 + 圆角 + ④-2a 一个提交 dd8bd1c）→ **④-2b `position: fixed`**（完成 2026-12-13；依据是**开发者工具实测**；门禁 108 + 118 + 88 + 74 + 78 + 73 + 113 + 113，见 §8.4；已提交 1be6f5d）→ **④-2c rpx 取整**（完成 2026-12-13；依据是**开发者工具实测**；门禁 108 + 122 + 92 + 78 + 82 + 77 + 117 + 117，见 §8.5；已提交 fc5de7b）→ **SVG 背景图**（插在 ④-3 之前的一步：2026-12-18 复核代码发现 tab-bar 的图标全是内联 SVG、引擎一个都画不了；完成 2026-12-19，依据是**开发者工具实测**；门禁 108 + 131 + 101 + 87 + 91 + 86 + 96 + 126 + 126，见 §8.6）→ **④-3 custom-tab-bar**（完成 2026-12-19，已提交 `b893526`；依据是**开发者工具实测**；门禁 108 + 132 + 102 + 87 + 91 + 86 + 96 + 90 + 92 + 127 + 127，见 §8.7）→ **transform: translate + 三个开关**（完成 2026-12-19，已提交 `03f222c`；弹窗居中；依据是**开发者工具实测**；门禁 108 + 138 + 107 + 92 + 96 + 91 + 101 + 95 + 97 + 93 + 133 + 133，见 §8.8；同日补输入框文字居中，见 §7.5）→ **拖动滚动 + 惯性**（2026-12-19，已提交 `f9edcf7`；见 §7.5） |

**当前状态（2026-12-27）**：① ~ ④-4 + 拖动滚动 / 惯性 + 字体回退（§7.7）+ 彩色 emoji（§7.8）+ §10 程序多页 + demo_wcmp + 路线图 ①~⑤ 全部推送（远端 `31cdf9c`）；**路线图 ⑥（§9.6：z-index 的层叠 + 页面自身滚动 + 叶子 opacity + 虚线边框，接 about / settings / complete-profile / edit-profile / index / verify）做完、经用户桌面验收（四轮：锯齿 / demo 窗口 / × 与勾的居中 / 勾选框的宿主回应），两个提交 `57ab69b` `eff659d` 已推送**；下一步 ⑦ 多行文字 + `-webkit-line-clamp` → agreement / feedback，`<textarea>` → 发布表单（letter-spacing 在 ⑦）。scale / rotate / 半透明 / 动画记延后（用户 2026-12-19 定）。④ 的各步各有依据 / 落地 / 门禁 / 没做四段，见 §8.1 ~ §8.8。

执行约定（用户要求）：**先证实接口能按现有框架落地，再铺功能细节**——所以 ①' spike 优先于扩展布局功能。spike 已证实：flex 结果可以原样走现有 keelobj / layout obj / DRAWSELF 链，框架只加了 3 个小接口（下节）。

行为约定（用户定 2026-12-07）：**行为向原生微信小程序靠齐**——微信是主流；在保持 hmskin 核心（keelobj / WMP / 绘制链 / loader 链 / 一次会话）不变的前提下，行为尽可能和原生一致，看能做到什么程度。遇到分歧以微信实际行为为准（需实证，不凭记忆）。不属于皮肤引擎的能力（键盘输入、页面栈、网络、open-type）= 引擎做外观 + 事件，宿主提供数据和能力。已据此定的：事件按「处理函数名 + `data-*` dataset」寻址，不靠 keelobj id（B4）；自定义组件有宿主节点（B1）；样式隔离、rpx 随视口宽度等列入后续步骤的范围。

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
- 单位：**一律逻辑 px**——`rpx = value × designWidth / 750`（④-2c 起向下取整，见 §8.5），px 原值，`%` 相对父级，`vh` 相对视口高；引擎缩放 `hm_layout_scale()` 只在边界施加（适配层写矩形时乘）

### hm_css_layout（flex 单行子集）
- `hm_css_node`：tag / classes / inline style / text / src / m_bScrollY / children；计算样式；结果矩形 `m_dX/Y/W/H`（相对父级**内容盒**，逻辑 px）与 `m_dContentW/H`（滚动容器 = 已排内容高度）
- `hm_css_text_metrics_i::Measure(text, fontPx, weight, maxW, face)`：`hm_css_metrics_fake`（ASCII 0.5em、其余 1.0em——确定性，回归与字体无关）；`hm_css_metrics_gdiplus`（内存 DC 上的 GDI+ `MeasureCharacterRanges`，按 (face, px, weight) 缓存字体；宽度封顶在 maxW；GDI+ 失败时退假度量的估算公式）。`hm_css_resolve_font_family(stack)`：css 字体栈 → 第一个本机已安装的字体；`hm_css_default_font_family()`：唯一的默认字体常量
- `hm_css_layout(root, viewportW, viewportH, ctx)`；算法：
  1. 内在尺寸：文字 → 测量；定宽高 → 直接；容器 → Σ 子项（主轴）/ max（侧轴）；**自动尺寸 = 内容尺寸**，可用空间只用于限制文字
  2. flex 基准：basis → width/height → 内容；`flex:1` = grow 1 basis 0%，`none` = 0 0 auto
  3. 剩余空间：grow 按比例；不足按 `shrink × 基准` 加权收缩，下限 = 自动最小尺寸（裁剪的元素可缩到 0；有确定尺寸的取 min( 尺寸, 内容 )——2026-12-12 按规范修正，并在开发者工具里拿真实 parking 页量过：列表变长时 `page-container`（`height:100%`）保持 760 不被内容顶开；其余取内容尺寸）/ min-width(height)；**碰到下限/上限的项被冻结在钳位值，剩余赤字在未冻结的项上重分配（循环到不再有违例）**——2026-12-07 宿主节点进来后暴露：单遍算法会让容器溢出被钳项「给不出」的量
  4. `justify-content` start/end/center/space-between/space-around；row-reverse / column-reverse 镜像
  5. 单行侧轴：行高 = max(容器确定侧轴, 子项外侧尺寸)；`align-items` stretch / start / center / end / baseline（按文字基线近似）
  6. margin / padding / box-sizing（默认 content-box）；`position: relative` 的 left/top 后处理；absolute 子元素按锚点独立摆放
  - `display:block` 容器 = 纵向堆叠 + stretch；scroll-view（`m_bScrollY`）主轴不限高，返回内容 extent（`m_dContentH`）并记下内容盒高（`m_dViewportH`，可视高度）；子树整体按 `m_dScrollTop` 上移（§7.5）
- 已验证的 CSS 事实：父级有 padding 时末子元素的 margin 计入自动高度

### 回归 `csslayoutcase`
- 解析三份**真实** wxss；全部选择器受支持
- 手写 parking.wxml 的静态形态（导航头 + 筛选栏 + 搜索 + 滚动区两张卡 + 加载更多 + 安全区），四种视口：iPhone 375×667 / 390×844、安卓 360×780、Pixel 412×915
- 断言全部用 rpx/px 公式表达（例：筛选栏高 88rpx、搜索框宽 `W − 532rpx`、卡片高 202rpx、价格基线对齐…），以及级叠检查（复合选择器 `.filter-item.active`、`--height` 自定义属性、文字继承、`flex:1` 解析）、GDI+ 真实字体 sanity

## 2. 已核实的框架事实（设计依据）

- 布局链：`hm_layout_obj::calcPosition()` → `decoderLayout()` → `setOutObjRect()` → `Notify(LAYOUT_POSCHANGED)` → keelobj 桥接 `KEELOBJ_POSCHANGED`（hm_layout_obj.cpp:50-62；hm_keel_obj.cpp:88-108）；解码器无工厂，JSON loader 是 if/else 链（hm_loader_keelobj.cpp:212-226）
- 程序化建树 API：`m_pKeelObjFactory->createObj<hm_keel_obj>(id)` + `_setId`（**private，friend hm_loader_keelobj**——页面皮肤正是由这个 loader 构建，走 friend）、`switchWndMsgSource(publisher)`、`setParent`、`setClipChildren`、`setLayoutObj`、`pushbackWMP` + `Register(pWMP, evt)`；WMP：`m_pWMPFactory->createObj<T, hmskin_event_listener_base*>(id, listener)`，`pushShowObj(district, new hm_showobj(uires, posdecoder))`（public），`new hm_rs_uires_text(textData)`，`setDrawTool(hm_ps_drawtool_gdiplus::getInstance())`；三张 rawres 表 `createObj<T, Param>(id, param)`（重复 id 抛异常）；坐标系 `m_pCoordSysFactory->getObj(CSId)`
- DPI：`m_dblLayoutScale = dpi/96`，JSON loader 在解析期 `_ScalePx`；文字测量 `hm_ps_drawtool_i::calcRect(NULL, …)` GDI+/D2D 允许 NULL DC
- 绘制：`doDrawAll` 从根 keelobj 递归（不在树里的 keelobj 不画）；`hm_lib_warm_render(root, hWnd)` 可无头渲染整棵树（内存 DC）——spike 用它验证接入

## 3. 适配层（已落地：spike 证实 flex 结果能走现有绘制链）

对框架的全部改动（3 个小接口 + 1 个解码器）：

1. `hm_layout_obj::applyRect(const RECT&)`（hm_layout_obj.h/.cpp）：写 `m_rect` 并 `Notify(HM_EVENT_LAYOUT_POSCHANGED)`——解码器之外算出的矩形也走原有级联（keelobj 桥接 → WMP、引用它的 layout）；**矩形没变则不通知**（B2，2026-12-07 用户定）：整树重排时只有真正移动的节点触发级联和重绘
2. `hm_css_node::m_pUser`（`void*`）：节点对应的 `hm_layout_obj*`；NULL = 该节点没有 layout obj（根节点不需要——根就是解码器的 out obj）
3. `hm_layoutdecoder_css`（hm_layout_decoders.h/.cpp）：`m_pCssRoot` / `m_pMetrics` 由解码器**拥有**（析构时释放；manifest 对象在 load 返回后即被删，所以不能借用）；`decoderLayout()`：
   - 视口 = 参照 layout 的矩形（`setLayoutRefObj`），无参照则取坐标系 `GetClientRect`（页面皮肤就是这种：根 keelobj 直接对着宿主窗口的客户区）→ 除以 `hm_layout_scale()` 得逻辑视口 → `hm_css_layout`
   - 每节点绝对矩形 = 父**内容盒**原点 + `m_dX/Y`（原点沿树累加 padding），逐边 `(int)(v × scale + 0.5)`；根 `setOutObjRect`，子节点 `applyRect`；子 layout **不挂解码器**
   - padding 读的是已解析的 px 值（`%` padding 由布局引擎内部解析，适配层暂不支持——parking 页没有）
4. spike 曾为程序化建树公开 `setId`；② 按用户要求改走 loader 链后**已撤回**（`_setId` 仍 private/protected + friend loader，构建只在 loader 里）

级联路径（spike 时以「根引用 K1」证实；页面皮肤里根 keelobj 自己挂 layouttrigger）：WM_SIZE → 根 keelobj 的 layouttrigger → 根 `calcPosition()` → css 解码器重排整棵树 → 各子节点 `applyRect` → 各自 keelobj 桥接 `KEELOBJ_POSCHANGED`。首次 WM_SIZE 之前所有矩形都是空的（建树不触发布局）。

### 回归 `cssspikecase`（已删除——它验证的链路现在由 ② 的页面门禁 `HMSkinRegressionWcmp` 覆盖）
- 程序化建树：`_build_parking_page()` 的 49 个 css 节点 → 每节点一个 keelobj（CS 1 / MsgSink 10，挂 K1 下，id 从 1000 起），文字叶子挂 `hm_wmp_static`（`hm_rs_uires_text` 字体 0 / 颜色 1，GDI+）并 `Register(HM_EVENT_DRAWSELF)`；度量用 `hm_css_metrics_fake`（断言与字体无关）
- 窗口 564×1002 px（= 376×668 逻辑，门禁 1.5x）；designWidth = 逻辑视口宽；WM_SIZE 后 `hm_keelobj_get_layout_rect` 与 csslayoutcase 同一套公式（逐边缩放，±1px）
- `hm_wmp_get_text` 按（keelobj id, wmp id）取到文字 → WMP 挂接正确；`hm_lib_warm_render` 走通 K1 → 子树 → 文字 WMP 的 DRAWSELF 链
- 改窗口尺寸（MoveWindow 450×900）再 WM_SIZE：页面/滚动区随视口重排，rpx 几何不变（当时如此；自 ④-2a 起 rpx 跟着窗口重新换算，见 §8.3）

### 调试中确认的事实
- **PropId 258 的窗口挂着 demo 皮肤的 NCA 边框**（K6 → `hm_wmp_bkgnd_nca::_OnNCCalcSize` 按 Thick 内缩客户区）：窗口创建时不触发 WM_NCCALCSIZE，客户区 = 窗口尺寸；`MoveWindow` 改尺寸后客户区比窗口小（450×900 → 420×765）。回归里视口一律**读回** `GetClientRect`，不要假设
- `hm_wndmsgprocessor_i::_setId` 也是 protected（friend `hm_wmp_loader_base`）——spike 时代曾为此公开 `setId`，改走 loader 后撤回
- 生命周期：css 树 / 度量接口必须活到 **shutdown 之后**（解码器随 layout obj 在 shutdown 销毁；提前删树会在 disconnect 触发 COORDSYS_CHANGE 重排时悬垂）
- designWidth 在 `hm_wxss_compute` 时固定，重排不重算 rpx → 「窗口与 rpx 的关系」仍是 §5 的待定项（已定：④-2a 起文档带视口、窗口变了就重新 bind，见 §8.3）

## 4. 第二步 `hm_manifest_wcmp`（已实现、门禁绿；2026-12-07 的自审记录已随收口删除，在 git 历史里）

**入口**：`CreateManifestData` 依次尝试 `hm_manifest_json`、`hm_manifest_wcmp`（**`hm_manifest_xml` 删除**）。宿主用法不变：`hm_lib_startup(&param, ".../pages/parking/parking.wxml", &pRoot)` + `hm_wndpropid_connect(hWnd, 258)`。

**架构（用户定 2026-12-07，必须遵守）：wcmp 和 JSON 清单走同一条 loader 链——每个 section loader 增加 `load(hm_manifest_wcmp*, hm_uiroot*)`（取代原 `load(hm_manifest_xml*)` 那个空槽），`hm_manifest_wcmp::visit` 就是 `return pLoader->load(this, pUIRoot)`。构建知识只在 loader 里（createObj、districts、配置），wcmp 清单只负责「解析 wxml/wxss → 数据」。不允许在 manifest 里手搭控件、不允许经 JSON 中转。**

**分工（2026-12-07 终版：清单 = 纯文档，对齐 `hm_manifest_json`）**
- `hm_manifest_wcmp`（`hm_manifest_json` 的对应物，95 行 vs 44 行）：**只有文档**——`isAvailable`（.wxml 存在）；首次被访问时 `_prepare()`：`hm_wxml_load_page()`（wcmp 层读页面：wxml、各 wxss 文本、组件）→ 内置默认样式 + 各 wxss 依次 `hm_wxss_parse` → `hm_wxml_parse` → `hm_wxss_compute(375, 667)` → 节点前序索引。对外：`getNodeCount()` / `getNode(i)`（父在子前）、`resolvePath(src)`、`detachCssRoot()`（根节点的解码器接管 css 树——manifest 对象在 load 返回后即被删）。**它不认识字体 / 颜色 / 图片 / WMP，没有任何登记簿，也不含文件布局 / Json 代码**（用户三次纠正：「把具体解析交给 loader」「不应该认识 hm_wcmp_font / pic / color」「怎么会有 _LoadComponents」）
- **控件的其它外观由 css 层在文档里算好**：`hm_wxss_compute_states()`（`hm_wxss.cpp`，`_prepare()` 在层叠之后调用）给每个 `<button>` 算出按下 / 禁用两种样式存进 `hm_css_node::m_stateStyles`（用的就是微信规则：`hover-class`、默认加深、内置禁用类）；单个节点「加一个 class 再算一遍」是 `hm_wxss_compute_with()`（继承自父节点，子树临时摘掉，树不留痕）。节点还保存全部属性原文 `m_mapAttrs`（`data-*` / `bind*` / `id` / `hover-class`… 给 ③ 用）
- **`hm_wmp_button` 加了 `setDisabled()`**：禁用时画禁用区、不发点击（原先禁用标志只能由内部置位，JSON 皮肤从不设置，行为不变）
- **页面文件布局在 wcmp 层 `hm_wxml_load_page()`**（`wcmp/hm_wxml.*`，对应 JSON 清单的「解析器」角色）：页面三件、`app.json` 定位工程根、页面/组件 `.json` 的 `usingComponents` 递归（**用 jsoncpp 解析——用户澄清：小程序的 json 配置可以用 jsoncpp**）、样式层叠顺序 app → 组件 → 页面（读成文本，缺失的可选文件跳过）
- **id 约定 `loader/hm_wcmp_ids.h`**：页面文件没有 id（和 JSON 唯一的本质差别）→ id 由被命名的东西**推导**，所有 loader 算出同一个值、用到时按需创建、无人登记：坐标系 1、MsgSink 1；keelobj = 1000 + 文档序号；WMP：trigger 2000/2001、元素表面 = 2010 + 文档序号；raw font = `0x03000000 | 「字体|px|粗」24 位哈希`（px = css 字号 × scale）；raw color = `0x01000000 | COLORREF`；raw pic = `0x02000000 | 路径哈希`（文件不存在 = 0）。**已知并接受的风险（B5，2026-12-07 用户定）**：字体 / 图片的 24 位哈希碰撞概率极低（十来个字体约 1e-6）但非零，碰撞是静默共用——顺序编号需要有人登记，与「清单不登记」冲突，故接受哈希
- **窗口编号属于宿主，不属于清单**（用户质疑「固定 258 会不会有问题」）：JSON 皮肤在文档里声明 PropId，页面文件声明不了 → 由宿主在启动时给：`hm_startup_param::m_uPageWndPropId`（默认 258 = demo 主窗口约定）→ `hm_uicfg::m_uPageWndPropId`；清单里没有任何窗口 id
- **字体来自文档**（用户质疑「为什么写死 Microsoft YaHei UI」）：wxss 层解析 `font-family`（`hm_css_style::m_strFontFamily`，整串字体栈，可继承）；`hm_css_resolve_font_family()` 取栈里第一个**本机已安装**的字体（跳过 sans-serif / system-ui 等关键字，GDI+ FontFamily 探测，按栈缓存），都没有才用 `hm_css_default_font_family()`（唯一的默认字体常量）；字体 loader 和文字度量（`Measure` 多了 face 参数，缓存键含 face）走同一个解析
- 各 loader 的 `load(hm_manifest_wcmp*, …)` 自己遍历树取自己那一段：
  - coordinatesystem / msgsink：坐标系 CS 1 / MsgSink 1 绑到**宿主的窗口** `pHMUIRoot->m_cfg.m_uPageWndPropId`（见下「窗口编号」）
  - rawpic / font / color：遍历树，遇到新的图片 / 字体 / 颜色就按约定 id 创建（已存在则跳过）；**节点的其它外观**（按钮的按下 / 禁用样式 `m_stateStyles`）里的颜色和字体一并登记
  - wmp：`_DescribeWMP`——把一个节点的每种外观（背景图 / 背景色 / `<image>` src / 文字）填进 `hm_wcmp_wmp` 的若干个**区**（`hm_wcmp_district`，一个按钮状态一个区）；类名随内容：有文字 = `hm_wmp_static`，纯表面 = `hm_wmp_bkgnd`，`<button>` = `hm_wmp_button`（四个区：正常 / 按下 / 按下 / 禁用 + 禁用标志）；id = 2010 + 序号 → 按类名查 depot → `createWMP(const hm_wcmp_wmp&)`；页面根另建 layouttrigger(2000) + drawtrigger(2001)。**wmp loader 不含 css 逻辑：每种外观都从文档读**。以后加 scroll-view 等只改这里
  - keelobj：按前序建 keelobj（`_setId`——它是 friend）、父子（节点 → keelobj 映射）、layout obj + 坐标系、ClipChildren；挂 WMP：根挂 2000/2001（必需，缺失报 SKIPPED），每个元素挂 2010+序号（可选，纯容器没有）；根挂 `hm_layoutdecoder_css`（接管 css 树，度量 `new hm_css_metrics_gdiplus()`）
  - wndstyle / popupskin：wcmp 页面没有对应概念 → `return true`
- `hm_wcmp_showobj` / `hm_wcmp_wmp`（WMP 的描述）定义在 `hm_wmp_loader_base.h`——它是 WMP loader 家族的输入类型

**`hm_wxml_parse`（wcmp/hm_wxml.*，WXML 子集 → css 节点）**
- **不用 XML 库（用户决定 2026-12-06）**：lllclient 的 28 个 wxml 里 27 个不是合法 XML（expat 实测）——页面是无单一根的片段、`scroll-y` / `wx:else` 无值属性、`{{a && b < 3}}` 里的裸 `&` `<`；`wx:` 前缀还会让 MSXML / XmlLite 报未声明前缀。任何 XML 库都得先配一个懂 WXML 属性语法的预词法器，不如手写。冒烟：回归把 28 个真实文件全部过一遍 `hm_wxml_parse`
- 支持：注释、`<tag a="b" c='d' e=f g>`、自闭合、文本（折叠空白，纯空白的文本丢弃）、`<block>` / `<page-meta>`（透明，子元素挂到父级）
- 属性 → 节点：属性原文全部留在 `m_mapAttrs`；`class` / `style` / `src` / `placeholder` / `disabled` / `hidden` 的**求值结果**由 ③ 的 `hm_wcmp_doc::bind()` 写回节点（§7）——解析器只管结构
- 自定义组件（用户定 2026-12-07，按微信默认行为）：**使用处的标签本身是一个节点——组件的宿主节点**（`hm_css_node::m_bHost`，tag = 组件名），使用处的 class / style / hidden / slot 等属性都在它身上；组件 wxml 的根节点挂在它下面；`<slot>` → 使用处的子元素（按 `slot` 属性匹配，缺省 = 无 slot 属性的子元素）。wxss 支持 `:host` 选择器（命中宿主节点）。相当于微信不开 `virtualHost` 的行为；`virtualHost` 写在组件 JS 里，引擎暂不读（lllclient 没用到）
- `{{...}}`、`wx:if/elif/else`、`hidden`：**② 时在解析里按「无数据」近似处理，③ 起解析器不再决定**——每个元素都进树，`bind()` 按数据和兄弟链求值（§7）；`<block>` / `<page-meta>` 是透明节点 `m_bTransparent`（自己不占盒子，布局把子元素并进父级的流）
- **返回 false = 标记不配平**（闭合标签不匹配 / 文件在元素内结束），已解析的节点仍在 pRoot 下

**标签 → WMP 映射（资源按计算样式合成）**
| 标签 | WMP | 合成 |
|---|---|---|
| `text` / 带文字的 `view` | `hm_wmp_static` | 文字 showobj：raw font（`FONTUNIT_PIXEL`，px = round(fontSize × scale)，≥600 为 BOLD，默认微软雅黑 UI）+ raw color（`m_clrText`）；对齐 left/center/right → 0/1/2 |
| 有背景的元素 | 同上；无文字则 `hm_wmp_bkgnd` | 背景 showobj：`m_bBackground` → color；`m_strBackgroundImage` → pic（RawPic 登记，路径相对页面目录） |
| `image` | `hm_wmp_bkgnd` | pic showobj（`src` 是绑定则跳过）；`mode` 暂不支持 |
| `button` | **`hm_wmp_button`**（2026-12-08 完成） | 四个状态区：正常 = 计算样式；**按下 / 悬停 = `hover-class` 的样式**（默认 `button-hover`；作者没给它写规则 → 微信基础库的默认加深：背景压 10% 黑、文字再压 60% 黑；`hover-class="none"` = 无按下效果）；**禁用 = 引擎的内置类 `.hm-button-disabled`**（默认灰，按微信 `button[disabled]` 的记忆写、待实证）；`disabled` 属性（裸属性或 `{{true}}`）→ 初始即禁用且不发点击 |
| `input` | 暂不做（用户定 2026-12-08：没有对应的 WMP） | 之前只画 placeholder；真输入需要宿主提供键盘——留到以后和宿主能力一起做 |
| `scroll-view` | keelobj `setClipChildren(TRUE)`（每次对账按 `scroll-y` 设）| 滚轮滚动 + 事件 ✅ ③-4（§7.5）；下拉刷新 / 滚动条 / scroll-top 延后 |

**查询 API**：`hm_wcmp_query_rect(root, szClass, nIndex, RECT*)` —— 前序第 nIndex 个带该 class 的节点的 keelobj 矩形（回归与宿主定位节点用）

**回归**：新工程 `HMSkinRegressionWcmp`（一次会话一进程，不能和主回归同 exe）：`hm_lib_startup` 传 parking.wxml → 窗口 562×1000（= 375×667 @1.5x）→ connect 258 → WM_SIZE → 定尺节点断言（真实字体，只断言与文字无关的矩形）→ 自己渲染到 DIB 存 `wcmp_parking.png`（供 Mac 侧直接看效果）。`--page <path>` 换页面：门禁另跑一进程加载 **`pages/btntest`**（测试页，资产里）：`<button>` 的矩形、三种外观的**像素**（渲染进 DIB 读回：正常 = 作者背景、按下 = 默认加深、禁用 = 内置灰）、真实鼠标消息驱动状态机（按下 → 抬起发一次 `HMSKIN_EVENT_BTN_CLICK`，禁用的不发）。资产：`assets/parking/` 拷贝 app.json/app.wxss、parking 三件、navigation-bar 三件，post-build 到 `$(OutDir)wcmp\`。`run_regression.cmd` 追加该工程。

**② 实现状态（2026-12-07 重构后，未提交，等用户 code review）**——按上面的 loader 链架构重写完毕，`hm_manifest_wcmp` 里不再有任何 `createObj`：
- 新文件：`wcmp/hm_wxml.h/.cpp`、`loader/hm_manifest_wcmp.h/.cpp`、`HMSkinRegressionWcmp/`（vcxproj + `wcmp_regression_main.cpp` + `assets/wcmp/`（parking 页三件 + navigation-bar 三件 + app.json/app.wxss）+ `assets/wxml/`（lllclient 全部 28 个 wxml，冒烟用））
- 改动：9 个 section loader 的 `load(hm_manifest_xml*)` 槽位换成 `load(hm_manifest_wcmp*)`（wndstyle / popupskin 为空实现）；`hm_wmp_loader_base::createWMP(const hm_wcmp_wmp&)` 类型化入口 + display 的类型化 `_fillWMP` + static / bkgnd / layouttrigger / drawtrigger 的类型化 `_createWMP`；depot 增加按类名查找；`hm_manifest_xml.h/.cpp` **删除**；spike 公开的 `setId` **撤回**、主回归的 `cssspikecase` 删除；`hm_layoutdecoder_css` 改为**拥有** css 树与度量（manifest 对象在 load 返回后即被删）；`CreateManifestData` 加 `CHECK_MANIFEST_FORMAT( hm_manifest_wcmp )`；`hmskin.h/.cpp` 加 `hm_wcmp_query_rect`；`run_regression.cmd` 追加第二个 exe（退出码 = 两个 exe 失败数之和，构建失败 = 100）；`hmskin.vcxproj(.filters)` 登记 4 个新文件（两个回归工程都不在 sln 里，由脚本直接 msbuild）
- 回归 `HMSkinRegressionWcmp`：`wxmlparse`（内联标记的解析器契约 6 条）→ `wxmlsmoke`（28 个真实文件配平）→ `wcmpcase`（`hm_lib_startup` 传 parking.wxml → 窗口 564×1000 → connect 258 → WM_SIZE → 定尺断言 → 改尺寸 → 渲染存 `ARM64/Release/wcmp_parking.png`）
- **门禁（2026-12-07 重构后）**：`build.cmd Debug ARM64` ok；`HMSkinRegression` 108/0（spike 的 13 条已随 `cssspikecase` 删除）；`HMSkinRegressionWcmp` 23/0（28 文件 / 846 元素冒烟）；`REGRESS ALL GREEN`。渲染结果 `ARM64/Release/wcmp_parking.png`：无数据态的 parking 页——导航栏 44px（无标题/返回）、筛选栏 + 搜索框 + 绿色搜索钮、一张空卡片（图片占位）、空状态文案、「没有更多了」；📍 emoji 显示为缺字方框

**② 调试中确认的事实（文字度量，`hm_css_metrics_gdiplus::Measure`）**
- **NULL-DC（屏幕）Graphics 在无桌面的会话里量不了字**：ssh 会话跑门禁，探针实测 `Graphics((HDC)NULL).MeasureString` 返回 status=2（InvalidParameter）宽度 0，内存 DC 上 status=0 → 改为在 `CreateCompatibleDC(NULL)` 上测量；GDI+ 再失败时退假度量的估算公式（GDI `GetTextExtentPoint32` 实测量窄、会截掉末字，已不用）。之前没暴露：主回归的 GDI+ sanity 只断言 `> 0`（padding 就能满足），其余用假度量；wcmp 门禁加了「引擎文字度量返回宽度 > 10」和探针
- **待办（B6，用户定 2026-12-07：选 DirectWrite 取精确步进，排在 ③ 数据绑定等更要紧的事之后做；做之前先在回归探针里加 GenericTypographic 的量宽数据作对照）：GDI+ 度量残差**——2 字中文标签 @14px 量出 34 逻辑 px（实际 28，+20%），排版标志（NoFitBlackBox/NoClip/NoWrap）压不下来；换成 GDI `GetTextExtentPoint32` 又量窄（盒子装不下，DrawString 截掉末字，PNG 实测）→ **暂保留 GDI+ 度量，真实字体下文字盒子偏宽**；精确步进的取法（MeasureCharacterRanges / DirectWrite）待定，回归里文字相关的盒子给 12px 容差。**已改用 `MeasureCharacterRanges`**（探针实测，14px：「全部」MeasureString 33.5 → CharacterRanges 31.0，应 28；6 字 91.2 → 87.0，应 84）——比原来少 2.5~4px，仍恒定多约 3px。**2026-12-11 修正（③-2 的 PNG 暴露）**：CharacterRanges 的步进宽度当盒子**会把最后一个字整字吃掉**（「全部」只剩「全」、「300」只剩「30」：DrawString 单行布局在盒子放不下全部码位时直接丢掉末字）——现在盒子 = 从步进宽度起加宽、直到 `MeasureString` 报「全部码位单行放下」的最小宽度（+1 设备 px 余量），并且**用引擎真正绘制的那个设备像素字体来量**（结果再换算回逻辑 px）。代价：盒子重新带上 GDI+ 的排版余量（中文约 +20%，即回到「偏宽」），换 DirectWrite 时一并解决；回归的探针会打印每个文字盒子的 len / 字号 / 盒子尺寸。**2026-12-13 解决（③-5，见 §7.6）**：量宽换 DirectWrite（盒子 = 步进宽），绘制把 GDI+ 的内边距挪出布局矩形——不再加宽，也不丢末字
- **Unicode 工程里 `main( int, TCHAR** )` 收到的是窄字符串**——MSVC 只认名字叫 `wmain` 的宽入口；命令行参数要宽字符必须写 `wmain`（`--show` 一度因此不生效）
- 工厂 `createObj<T>( 1 )` 传 int 字面量会推导成 `init_param_type` 重载（`new T(1)`）→ id 必须是 unsigned 变量
- 回归工程用 GDI+ 存 PNG 要显式链 `gdiplus.lib`；`_T()` 不能嵌套拼接（每段各自 `_T("...")` 相邻即可）

**怎么在桌面上看页面（2026-12-07）**：一个进程只能有一次皮肤会话，所以页面有自己的宿主——`HMSkinRegressionWcmp.exe --show [秒]`（真实窗口 562×1000 px = 375×667 @1.5x，消息循环，秒数 > 0 自动关闭）；双击 **`tools\show_wcmp.cmd`** 即可（在 VM 桌面上双击，远程会话没有 window station）。门禁里用 `--show 2` 无头跑一遍这条路径（失败退出码 +100；退出码 2 = 窗口不可见——第一版宿主忘了 `ShowWindow`，无头检查只验证到「能建、能关」，所以现在显式问 `IsWindowVisible`）。demo.exe 里「点按钮打开 parking 页」只能做成拉起这个宿主进程（要改 demo 清单 + demo.cpp），待定。`--show [秒] [页面]`：参数是数字 = 自动关闭的秒数，否则是页面（路径，或 `wcmp\pages` 下的页面名）；双击 **`tools\show_wcmp_button.cmd`** = 按钮测试页（按住蓝按钮变深、灰按钮禁用且点击无效，事件回显在控制台）。**2026-12-07 用户在 VM 桌面上亲眼确认页面已显示**（评价：「细节很多不太好，但总算出来了」）——② 的功能目标达成，进入 code review；视觉细节待用户列清单后逐项修。目前看到的是无数据态：卡片无文字/图片、不能滚动、点击无响应（③）；文字盒子偏宽（见下）。**2026-12-11 起宿主会读页面旁边的 `<页面>.sample.json`**（`wcmp\pages\parking\parking.sample.json`：标题 + 4 张卡）喂给 `hm_page_set_data`——所以双击 `show_wcmp.cmd` 看到的是有内容的列表；没有这个文件的页面只喂一个标题。

**未定项**：designWidth 常量 375（已定：④-2a 起是文档的视口，见 §8.3）；button/input 降级为 static。

## 5. 待用户确认

- ~~数据接口（③）~~ 已定（2026-12-10）：`hm_page_set_data( root, JSON 文本 )`，键可为数据路径；事件走现有监听 + `hm_page_event`（§7）
- 窗口与 rpx 的关系：固定逻辑尺寸拉伸 vs 随窗口重排（①' 之后决定）
- `hm_layoutdecoder_css` 现放在 `hm_layout_decoders.*`（frame 头引用了 wcmp 类型）；若在意分层可移到 `wcmp/`

## 6. 不在本阶段
数据绑定求值 / 列表 / 事件（③）；编辑框 WMP、button 的 hover/按下态；`image` 的 `mode`；阴影渲染（DESIGN.md：引擎不做阴影）；多行文字换行与省略渲染；wrap 多行 flex；grid / table；动画、过渡

## 7. 第三步 ③：数据与事件（已完成，提交 9bab6f4；设计获用户批准 2026-12-10）

**宿主接口（用户定）**
```c
HMLIB_API bool hm_page_set_data( hm_uiroot* pRoot, const TCHAR* szJson );   // setData 语义：JSON 对象，键可为数据路径 "a.b[0].c"
#define HMSKIN_EVENT_PAGE_EVENT ( 0x000B )      // lParam1 = hm_page_event*（仅调用期间有效），lParam2 = NULL
#define HMSKIN_EVENT_PAGE_INPUT ( 0x000C )      // lParam1 = hm_page_input*（仅调用期间有效）：<input> 得到 / 失去键盘焦点（§7.5）
HMLIB_API bool hm_page_input_text( hm_uiroot* pRoot, const TCHAR* szValue );     // 显示宿主收到的文字 + 触发 bindinput
HMLIB_API bool hm_page_input_confirm( hm_uiroot* pRoot, const TCHAR* szValue );  // 触发 bindconfirm
struct hm_page_event { const TCHAR* m_szType /*tap/input/confirm/scrolltolower*/; const TCHAR* m_szHandler /*bindtap 的名字*/;
                       const TCHAR* m_szDataset /* JSON：求值后的 data-* */; const TCHAR* m_szDetail /* JSON；tap {x,y}、input/blur {value,cursor}、confirm {value}、focus {value,height}、scroll {…}、scrolltolower {direction} */; };
```
事件走引擎唯一的监听 `onHKSkinEvent`，按「处理函数名 + dataset」分发（微信模型，不用 id）。

**求值范围（lllclient 28 个 wxml / 702 处绑定实测）**：路径、`[下标]`、`.length`、`=== == !== < > <= >=`、`! && ||`、三元（≤4 层）、单引号字符串 / 数字、`+`（拼接与数值）、`-`、括号、`[x]`、`arr.indexOf(x)`；JS 真值；缺路径渲染为空串。文字 68% 单绑定、32% 混字面量。wxs 工具函数（5 处）暂不支持。

**架构**
1. `wcmp/hm_wxss_expr.*`（新，纯计算）：`hm_js_value`（undefined/null/bool/number/string/array/object）、`hm_wxss_scope`（作用域栈：页面数据 → 组件 props → 循环 item/index）、`hm_wxss_expr_eval`（递归下降，不建 AST）、`hm_wxss_interp`、`hm_js_parse_json`、`hm_js_path_set`。jsoncpp 只在 .cpp 里（把 setData 的 JSON 转成 TCHAR 树）
2. `wcmp/hm_wcmp_doc.*`（新）：css 树 + 样式表 + 页面数据 + `bind()`；**由 `hm_layoutdecoder_css` 持有**（随根 keelobj 最先销毁；清单对象照旧加载后即删）
3. 解析器只管结构：每个元素都进树，`wx:if/elif/else/hidden` 由 `bind()` 按兄弟链求值；文字留模板 `m_strTextTpl`；带运行期属性的 `<block>` 是透明节点 `m_bTransparent`（布局把子元素并进父级流）
4. `loader/hm_wcmp_runtime.*`（新）：各 loader 的 wcmp 分支抽成同步函数，加载与重渲染共用。重渲染 = bind → 层叠 + 状态外观 → 隐藏（display none、向下传播、`setVisible(FALSE)`）→ 资源 → 释放消失的实例 → WMP **原地替换**（`hm_wmp_display::replaceDistrict`）→ 新节点建 keelobj → 根 `calcPosition()` → 整窗失效
5. `wmp/hm_wmp_page.*`（新，根上，id 2002）：`hm_page_set_data` 只合并数据置脏；重渲染只从投递的 `HMWM_PAGE_RENDER` 跑（处理函数里同步 setData 安全）；鼠标按下 / 抬起集中命中测试（根最先收到、不截断）→ 投递事件
6. 先修：`~hm_keel_obj` 不从父节点 DRAWSUBOBJS 注销（原有 bug，运行期销毁一来就会炸）。**落地方式（2026-12-10）**：不用「析构里发通知」（观察者只订阅了 DRAWSUBOBJS，别的事件收不到）——改用一直存在却没人维护的子节点表 `m_containerKeelObjs`：`setParent` 同步登记 / 注销，析构时先把子节点的 `m_pParentObj` 置空（关机时工厂按 id 升序先销毁父节点）再从父节点注销
7. 编号：静态 = `BASE + 解析时冻结的文档序号`；循环实例 = `0x40000000 | 模板序号<<16 | 循环下标`

**步骤**：③-1 静态绑定（求值器 → 文档/bind → 解析器 → 解码器持有 → 同步 + 页面控制器 → API + 门禁）→ ③-2 `wx:for` + 路径键 → ③-3 事件 → ③-4 input/confirm + scroll-view 滚动 → ③-5 样式隔离 + DirectWrite。每步门禁全绿 + 桌面预览；不自动提交。

**进度（2026-12-10）**：**③-1 静态绑定完成**——S1 求值器 → S2 `hm_wcmp_doc` + `bind()` → S3 解析器只管结构 → S4 解码器持有文档 → S5 同步函数 + `replaceDistrict` + keelobj 析构修复 + `hm_wmp_page` → S6 `hm_page_set_data` + 查询 API + 门禁。门禁全绿：主回归 108/0，parking 46/0，按钮页 40/0，预览宿主路径 ok；Debug 构建（断言开）三条路径也都干净退出。未提交，等 code review。

**进度（2026-12-11）**：**③-2 `wx:for` 完成**（见 §7.2）。门禁全绿：主回归 108/0，parking 58/0，按钮页 46/0，预览宿主 ok；Debug 构建（断言开）三条路径干净退出（运行期销毁路径：50 次列表增减）。未提交，等 code review。下一步 ③-3 事件。

**进度（2026-12-12）**：**③-3 事件完成**（见 §7.3）。先按官方文档 + glass-easel 源码实现，再用**开发者工具实测**（3.1.5 与 3.16.1）纠正了三处与文档不一致的语义（同元素同事件只有一个监听器、禁用控件吞 tap 但捕获照常、处理函数名不修剪），顺带补齐 `wx:for` 展开数值 / 对象。门禁全绿：主回归 108/0，parking 63/0，按钮页 63/0，预览宿主 ok；Debug 构建（断言开）三条路径干净退出。未提交，等 code review。

**进度（2026-12-12，③-4）**：**滚动与输入完成**（见 §7.5）。先在开发者工具里实测（S0），再做；实测还顺带校正了一条布局规则。门禁全绿：主回归 108/0，parking 80/0，按钮页 65/0，Debug 三条路径干净。未提交，等 code review。下一步 ③-5。

### 7.1 ③-1 落地的样子

**文件**
- `wcmp/hm_wxss_expr.*`（新，纯计算）：`hm_js_value` / `hm_wxss_scope` / `hm_wxss_expr_eval` / `hm_wxss_interp` / `hm_js_parse_json` / `hm_js_path_set` / `hm_js_to_json`
- `wcmp/hm_wcmp_doc.*`（新）：`hm_wcmp_doc`（`load` / `setData` / `bind` / `reindex` / `getNode(i)` / `resolvePath`）+ 任意树的 `hm_wcmp_bind_tree()` + `hm_wcmp_node_shown()`
- `loader/hm_manifest_wcmp.*`：只剩文档——`getDocument()` / `detachDocument()`（约 50 行）
- `loader/hm_wcmp_runtime.*`（新）：`hm_wcmp_sync_pics / fonts / colors / wmps`、`hm_wcmp_attach_surface`、`hm_wcmp_page_decoder`、`hm_wcmp_render`。各 loader 的 wcmp 分支只是一句调用；重渲染 = `hm_manifest_loader::load( manifest, uiroot )` 用同一张登记表把文档再访问一遍（keelobj 的建 / 释放在 `hm_loader_keelobj::load( hm_manifest_wcmp* )` 里，见 §7.2）
- `wmp/hm_wmp_page.*`（新，页面根上，id 2002）+ `hm_wmp_display::replaceDistrict()` + `hm_wmp_loader_base::refillWMP()`
- `hm_layoutdecoder_css::m_pDoc`（取代 `m_pCssRoot`，解码器拥有文档）；`hm_wndmsg_defs.h` 的 `HMWM_PAGE_RENDER`
- 公开 API：`hm_page_set_data`、`hm_wcmp_query_node`（矩形 / disabled / 绑定后的文字）、`hm_wcmp_query_rect` 的 class 参数可写多个（`"filter-item active"`）且隐藏节点算「不存在」

**bind() 写回节点的东西**：`class`（模板插值后按空白拆分）、`style`（求值后无值的声明丢弃）、`src`、`placeholder`、文字（`m_strText`，两端修剪；`<input>` 显示 value 否则 placeholder）、`m_bHidden`（兄弟链 wx:if/elif/else + hidden）、`m_bDisabled`、`m_bScrollY`、组件宿主的 props（使用处属性在页面作用域求值成类型化的帧 `m_pFrame`，组件子树压栈；slot 内容留在页面作用域 `m_bFromSlot`）；然后层叠 + 控件状态外观重算（`m_stateStyles` 每次清空重建）。

**重渲染**（只从投递的 `HMWM_PAGE_RENDER` 跑；`hm_page_set_data` 只合并数据 + 投递一次）：`bind()` → 资源（按约定 id，已有跳过）→ keelobj 可见性（隐藏 = 整棵子树零矩形 + `setVisible(FALSE)`）→ 表面 WMP 原地替换 → 根 `calcPosition()` → 整窗 `InvalidateRect`。每个非透明节点加载时就有一个表面 WMP（可为空 district），之后不再增删：类由**标记**决定——写了文字的元素永远是 `hm_wmp_static`（数据为空时只画背景），其余 `hm_wmp_bkgnd`。

**这次实证到的事实**
- navigation-bar 的 `ios` / `safeAreaTop` / `innerPaddingRight` / `leftWidth` 是组件在 `attached()` 里 `setData` 的（设备信息），不是带默认值的 property——我们不跑脚本，所以它们是 undefined：`{{ios ? 'ios' : 'android'}}` 走 android 分支，导航栏 48px（iOS 分支 44px）。微信 Windows 端 `ios` 为 true。**列入 ④ 设备度量**：宿主提供设备信息（或引擎默认 platform），门禁的导航栏高度届时回到 44。不凭空给默认值（文档没给、宿主没给的东西不写死）。
- jsoncpp 的对象成员按名字排序交出（`std::map`）：`hm_js_parse_json` 之后的顺序不是文档顺序；对数据查找和 dataset JSON 无影响。
- Debug 构建暴露的两个问题（已修）：① `hm_manifest_json` 构造里对「不是 JSON」`assert(FALSE)`——`CreateManifestData` 是先问 json 再问 wcmp 的探测流程，页面皮肤在 Debug 下从来没跑起来过；② 第一版析构修复（在 `~hm_keel_obj` 里 Notify 一个新事件）发给的是没订阅该事件的观察者 = 无效，Release 下靠已释放内存「碰巧没炸」，Debug 下关机 AV——见上文第 6 条的正确做法。

**门禁（`HMSkinRegressionWcmp`）**：`exprcase` / `interpcase` / `pathcase` / `jsoncase` / `bindcase`（纯计算）；页面：`activeType` 未设三项全白 → `{"activeType":1}` 第 2 项变绿（像素）且能按 `"filter-item active"` 寻址；`navTitle` 出现（标题区出现深色像素）；`parkingList` 非空 → 列表出现、空状态消失（卡片只有一张，③-2 才展开）→ 清空后空状态回来；同一状态连续 20 次重渲染像素校验和不变；`setData` 后、消息泵之前像素不变（证明渲染确实延迟到投递消息）；按钮页：点击处理函数里同步 `hm_page_set_data` 不出事、随后文字更新。预览宿主 `--show` 现在会喂一个 `navTitle`。

### 7.2 ③-2 落地的样子：wx:for

**模型（按微信）**：带 `wx:for` 的元素是**模板**（`m_bLoopTpl`）——永远留在树里、永不渲染、没有引擎对象；每一条数据是模板子树的一个**克隆**（`hm_css_node::Clone()`），插在模板前面（`m_containerInstances` 记住它们）。`wx:for-item` / `wx:for-index` 改循环变量名（默认 `item` / `index`）；克隆的根（`m_bLoopIns`）带一个循环帧 `m_pLoopFrame`，它**自己的属性**就看到 item / index（`class="{{item.id}}"`、`wx:if="{{item.show}}"`——wx:for 与 wx:if 同在一个元素上时由数据决定，微信规则）；嵌套循环各带各的帧（内层最后压栈，先查到）；`wx:for` 的值是字符串时按字符循环（微信文档），其它非数组 → 0 条；`wx:key` 暂不做 diff。

**不做 diff，但也不折腾**：条数不变时克隆**原地保留**、只是重新绑定（引擎对象不增不减）；条数变多在尾部加克隆，变少尾部的克隆删掉——第 i 条数据永远是第 i 个实例。所以连续重渲染不会抖动对象，50 次增减后 keelobj / WMP 数量回到基线。

**元素编号（取代「文档下标」）**：每个有盒子的元素带 `hm_css_node::m_uId`——静态元素在加载时按文档序编一次（`BASE + 序号`，之后不再变），循环实例的元素在克隆时从一个计数器领号（`HM_WCMP_ID_LOOP_BASE` 起，不复用）。keelobj 用这个号，表面 WMP 用 `hm_wcmp_surface_id( 号 )`（= 号 + 1010，同一个数在两个工厂里）。模板和 `<block>` 没有号。

**引擎对象跟着树走**（`hm_loader_keelobj::load( hm_manifest_wcmp* )` / `hm_wcmp_sync_wmps`）：绑定后文档交出「离开树的元素号」（`takeGoneIds`）→ 先销毁它们的 keelobj、再销毁表面 WMP；树里缺 keelobj 的元素补建；全部按绑定结果设可见性；表面 WMP 缺的建、有的原地替换，keelobj 建好时挂上它的表面。外加一道保险：扫描 keelobj 工厂，页面的号却在树里找不到的 → 释放。销毁只发生在投递消息的重渲染里（`hm_cmn_subject::Notify` 遍历观察者时不能有人注销——这是框架既有的约束）。

**重渲染走的是同一条 loader 链**（2026-12-12 用户 review 后改）：`hm_manifest_wcmp` 向页面根的解码器**借用**文档，`hm_manifest_loader::load( manifest, uiroot )` 用 `init()` 那张登记表再访问一遍——每个 `load( hm_manifest_wcmp* )` 都写成「对账」（已有的跳过、缺的补建、离开的释放），顺序只存在一处。keelobj 的建法是 `hm_loader_keelobj` 的私有 `_CreatePageKeelObj` / `_CreateLayoutObj`（wcmp 重载）/ `_CreateLayoutDecoderCSS`，与 JSON 分支的 `_CreateXxx` 家族同形；`_setId` 仍是私有的。此前它是 loader 类上的一个公开静态 `createPageKeelObj`，运行期代码绕过 `load()` 直接调，和以前的写法不一致。

**门禁（`loopcase` + 页面 `pagedata`）**：纯计算——3 条 → 模板前 3 个克隆、文字 / class 来自数据、嵌套循环、`wx:for-item`、每条的 wx:if；条数变少尾部删除、其余是**同一个节点**重新绑定；空数组只剩模板；字符串按字符循环。页面——3 条数据 → 3 张卡（矩形按公式：第 i 张 y = dAreaY + 20r + i × 222r，高 202r）、标题 / 价格 / 类型 class / 新车位高亮 class 来自数据、三张图各自的颜色像素；`parkingList[1].parking_no` 路径键 setData 改到第 2 张卡；缩到 1 条；50 次 3↔0 增减：keelobj 49 → 49、WMP 52 → 52，空状态回来；之后列表照常。测试图在 `assets/wcmp/image/`（200×150 纯色 + 深色下三分之一，16×16 的小图被放大 9 倍时边缘会有一圈插值羽化，不能拿来断言像素）。

### 7.3 ③-3 落地的样子：事件

**依据（三层，由弱到强）**
1. **官方文档**（用户 2026-12-11 指路 https://developers.weixin.qq.com/miniprogram/dev/framework/ ，页面地址加 `.md` 即该页的 markdown）：事件、事件绑定、事件对象、触摸与点击事件、数据绑定 / 条件 / 列表渲染、表达式、WXSS、view / text / button / input / scroll-view。
2. **基础库源码**（本机开发者工具自带的 `WeappVendor\<版本>.wxvpkg`，wxapkg 格式，可解包）：`WAWebview.js` = 视图层（tap 手势识别、内置组件实现、v2 WeUI 样式），`WAServiceMainContext.js` = 组件属性表等。
3. **开发者工具实测**（2026-12-12）：模拟器，**WebView 渲染 + exparser 框架**（lllclient 两套开关都没开，跑的就是这一套）；基础库 3.1.5（lllclient 的调试版本）与 3.16.1 各跑一遍，**逐条相同**。做法：`/tmp` 下一次性工程 + 自动化接口（`cli auto --auto-port` + `miniprogram-automator`；`element.tap()` 与 `touchstart / touchend` 两种手势互相对照），每条处理函数把调用顺序记进日志再读回。

**和官方文档 / glass-easel 不一致、以实测为准的三条**
- **一个元素上，同一事件在同一阶段只有一个监听器。** 多个绑定按**属性名的字母序**依次生效：后者覆盖处理函数名，**种类（catch / mut-bind）取最先生效的那个**。所以 `bind:tap="a" mut-bind:tap="b"` 只调 `b`，并且按 bind 继续冒泡（`bindtap` 与 `bind:tap` 并存时 `bindtap` 胜出——`bind:tap` 的属性名排在前面）。捕获阶段另算：`capture-bind` 与 `capture-catch` 并存 → 调 `capture-catch` 的名字，但不拦截。
- **禁用的控件。** `<button disabled>` 把 tap 吞掉：自己的 `bind:tap`、祖先的 `bind:tap` 都不触发；但**捕获阶段照常**（祖先的、以及按钮自己写的 `capture-bind:tap` 都先触发）。按钮里面由页面写的子元素（`<button disabled><view bind:tap="…">`）自己的处理函数照常触发，到按钮这里才断。而且不是所有带 `disabled` 的组件都一样：**吞掉的是 button / checkbox / radio / switch；input / textarea / picker / slider / movable-view 禁用后 tap 照常。**
- **处理函数名不修剪。** `bind:tap="  x  "` 找不到方法，什么都不触发；纯空白的名字同样不触发处理函数，但 catch 的拦截仍然生效。

**其它实测确认的**（与实现一致）
- `catchtap=""`、`catch:tap="{{ '' }}"` 不拦截，冒泡照常；`bindtap="{{名字}}"` 空串不触发，`setData` 给出名字后触发。
- 一次事件只触发一个 mut-bind（内层触发后外层的跳过）。
- 捕获阶段先于冒泡（外 → 内）；`capture-catch` 之后什么都不触发，连本元素的 `bind` 也不。
- dataset：`data-a-b="123"` → `aB: "123"`（静态 = 字符串）；`data-c="{{123}}"` → 数字；`data-e-type` → `eType`，`data-eType` → `etype`；`{{ none }}`（undefined）→ **dataset 里没有这个键**。（官方「事件对象」页的例子写 `=== 1`，与实测不符。）
- tap 的 `detail` = `{"x":…,"y":…}`，数字，相对视口。（3.1.5 里按钮内部元素的 x / y 相对按钮，3.16.1 是相对视口。）
- `<text>`、`<image>`、`<view>` 都能挂 `bind:tap` 并向上冒泡（target 是最深的元素，currentTarget 是各自）。
- 处理函数里 `setData`：`this.data` 立刻更新，同一次点击里后面的处理函数马上读得到。
- `<view disabled bind:tap>` 照常触发（`disabled` 不是 view 的属性）。
- `wx:for`：字符串按字符；**数值 = 循环次数，item 就是下标**；**对象按 key-value，index 是 key、item 是 value**；`wx:for` 与 `wx:if` 同在一个元素上时，被隐藏的项不占位、下标保持原值。
- 文字里的空白：`{{ 'a' }}  {{ 'b' }}` → `a b`；前后的换行缩进被去掉，中间的单个空格保留——与我们两端修剪一致。

**落地**
- `hm_css_handler` + `hm_css_node::m_containerHandlers`（`hm_wxss.h`）：每个（事件，阶段）一条——名字取最后生效的绑定，种类取最先的；名字按绑定结果原样保存。`hm_wcmp_doc` 的 `_BindHandlers()` 每次 bind 按**属性名序**处理（`std::map` 的顺序正是字母序），`_ParseEventAttr` 解析前缀（`bind` / `catch` / `mut-bind` / `capture-bind` / `capture-catch`，`:` 可省略）。
- `hm_css_node::m_bNoTap` = `_DisabledKind( tag ) == 2 && disabled`；`m_bDisabled` 只在带这个属性的组件上成立（`_DisabledKind != 0`：button / checkbox / input / movable-view / picker / radio / slider / switch / textarea）。
- `hm_wmp_page::_Dispatch`：冒泡阶段遇到 `m_bNoTap` 直接终止，捕获阶段照常；名字含空白 = 没有方法可调，但 catch / mut 照算。`_FireTap` 走两段式路径，`_PostTap` 投递一条 `hm_page_event_data`（`HMWM_PAGE_EVENT` → `HMSKIN_EVENT_PAGE_EVENT`：处理函数名 + 所在元素的 dataset + `{"x","y"}`）。③-4 的 input / confirm / scrolltolower 复用同一个 `_Dispatch`。
- 页面皮肤的 WMP **不单独通知宿主**：`hm_wndmsgprocessor_i::getManifest()`（`HM_WMP_MANIFEST_JSON` / `HM_WMP_MANIFEST_WCMP`，由 wcmp 的 WMP loader 入口统一设置，一处）。按钮在「上报点击」处判断——JSON 才发 `HMSKIN_EVENT_BTN_CLICK` 和 `WM_COMMAND / BN_CLICKED`，页面皮肤只走页面事件。以后别的控件接进页面皮肤，在各自的通知点做同样的判断（checkbox 是同样两步，scrollbar / tab / 菜单只报监听事件）。（2026-12-12 用户 review：此前是按钮上的一个 `setReportClick` 开关——「这不是 button 特有的东西，它区分的是两种 manifest 的事件通知处理」。）

**门禁**：`bindcase`（纯计算）——同事件同阶段只有一个监听器（名字取后者、种类取前者）、名字来自数据、空名不注册、二次 bind 名字跟着数据变、`disabled` 按组件、dataset 里没有 undefined 的键。`loopcase`——数值 / 对象的展开。按钮页——逐条对应上面的实测：`catchtap=""` 不拦截、数据选的名字、mut-bind 互斥、同元素 bind + mut-bind（调 mut 的名字、按 bind 冒泡）、捕获先于冒泡、`capture-catch` 终结、禁用按钮（捕获的照常，然后什么都不冒泡）、`<text>` / `<image>` 自己的 tap。Release 108/0 + 63/0 + 63/0；Debug（断言开）三条路径干净。

**没做 / 没测**
- `longpress`（基础库源码：按住 350ms 触发 longtap 与 longpress，之后不再触发 tap；移动超过 10px 取消）、`touchstart / move / end / cancel`、PC 的 pointer 事件、`mark:`、glass-easel 的 `data:` 写法、WXS 响应事件、`hover-start-time` / `hover-stay-time`。
- Skyline 渲染 / glass-easel 框架下的行为没测。
- 一个没模拟的实现细节：`catch:tap=""` 与 `bind:tap="x"` 写在同元素上时，微信里那个监听器的种类仍是 catch（先注册的决定），我们的模型里空名不注册、所以它是 bind。

### 7.4 后面步骤要用的事实（文档 + 基础库源码 + 实测，未实现）

- **渲染引擎有两套**（WebView / Skyline），行为有差异。lllclient 实测跑的是 **WebView + exparser**，默认对齐这一套。
- `input`：`bind:input`（键盘输入或内容改变时触发，`event.detail = { value, cursor?, keyCode? }`；2.1.0 起处理函数可以直接 return 一个字符串替换输入框内容）、`bind:confirm`（点键盘的完成，`{ value }`）、`bind:focus` / `bind:blur`（`{ value, height }`，height = 键盘高度）；`maxlength` 默认 140（-1 不限）；`placeholder-class` 默认 `input-placeholder`；`confirm-type` 默认 `done`。原生组件，字体是系统字体。**禁用后 tap 照常**（实测）。
- `scroll-view`：`scroll-x` / `scroll-y` 默认 false；`lower-threshold` / `upper-threshold` 默认 50；`bindscrolltolower` / `bindscrolltoupper` / `bindscroll`；`scroll-top` / `scroll-left` / `scroll-into-view`（后者优先于 `scroll-top`）；WebView 下默认不是 flex 容器，要 `enable-flex`。
- `view`：`hover-class` 默认 `none`、`hover-start-time` 50、`hover-stay-time` 400、`hover-stop-propagation`。**`button` 的点击态参数是 20 / 70**（基础库源码；组件文档页没列），默认类 `button-hover`。
- **内置组件的默认样式**在基础库 `WAWebview.js` 里（`"style": "v2"` 的那份 WeUI：`wx-button{border-radius:4px;font-size:17px;font-weight:700;line-height:1.41176471;padding:8px 24px}`、`wx-button:not([size=mini]){margin-left:auto;margin-right:auto;width:184px}` 等）——视觉对齐时的权威来源。
- tap 手势（基础库源码）：移动超过 10px 取消；按住 350ms 触发 longtap / longpress。
- `text`：内联文字只能用 `text`；`selectable` 已废弃，用 `user-select`（默认 false）。
- `wx:key` 只在列表头 / 中间增删时才有意义——与 ③-2「不做 diff」一致。条件渲染「创建 / 销毁节点比 `display` 切换慢，高频切换建议用 WXSS `display`」。
- 表达式（`reference/wxml/expression`）：官方运算符表 = 成员访问 / 下标 / 调用、一元 `! ~ + -`、`* / %`、`+ -`、移位、大小比较、`== != === !==`、按位、`&& ||`、三元；字面量 = 字符串 / 数值 / 数组 / 对象（可展开）；`.` 自动视为 `?.`；`??` / `typeof` / `instanceof` 仅 glass-easel。**求值器现状**（按 lllclient 实际用法）：路径 / 下标 / `.length` / `=== == !== < > <= >=` / `! && ||` / 三元 / 字符串与数字字面量 / `+ -` / 括号 / 数组字面量 / `indexOf`——缺 `!=`、`* / %`、`~`、一元 `+`、移位、按位、对象字面量与展开，用到时再补。

### 7.5 ③-4 落地的样子：滚动与输入

**用户定的（2026-12-12）**：输入的文字由宿主提供（引擎管焦点和事件，键盘是宿主的能力）；滚轮一格 100 逻辑 px；下拉刷新 refresher、滚动条、`scroll-top` / `scroll-into-view`、页面自身滚动**先不做**，记在延后清单里，用到时提示。

**依据（开发者工具实测，基础库 3.1.5 与 3.16.1）**
- `scroll` 的 detail = `{scrollLeft, scrollTop, scrollHeight, scrollWidth, deltaX, deltaY}`（delta = 上次的 − 这次的，向下滚为负）。`scrolltolower` = `{"direction":"bottom"}`：只在**向下滚**且距底 ≤ `lower-threshold`（默认 50）时触发；位置没变不触发；列表变长后再滚到底会再触发。基础库源码：同一容器 200ms 内不重复。`scrolltoupper` 对称（`{"direction":"top"}`）。
- 点 `<input>`：`focus` 的 detail = `{value, height: 0}`（桌面没有键盘，高度为 0）；tap 与 focus 在同一毫秒内，先后顺序不稳定（3.1.5 tap 先，3.16.1 focus 先），不依赖它。`input` 的 detail 带 `cursor`（光标位置）。自动化的 `input()` 会绕过 `maxlength`，所以截断规则没法那样实测（原生的 `<input maxlength>` 会截）。
- **parking 页的真实盒子**（把真实页面的 wxml / wxss / navigation-bar 拷进测试工程量的）：窗口 390×844、安全区顶 47 → 导航栏 91。3 张卡：`page-container` 高 669（= 窗口 − 导航栏 − 底部 padding 84），滚动区 624。8 张卡：`page-container` 高 **760**（= 它的 `height:100%`，不再收缩），滚动区 715，整体溢出到页面底部 padding 区 91px。

**滚动**
- 状态在节点上：`hm_css_node::m_dScrollTop`（逻辑 px，运行期状态，重渲染保留）、`m_dViewportH`（内容盒高）、`lower-threshold` / `upper-threshold` 的绑定值；`MaxScrollTop()`。
- 位移在 `_CssApplyTree`：进入滚动容器的子树时先把滚动量钳到 `[0, 最大滚动量]`，再把子元素的原点 y 减去它——绘制、命中、查询读到的矩形天然一致。
- 滚轮：`hm_wmp_page` 绑 `WM_MOUSEWHEEL`；lParam 是屏幕坐标 → `ScreenToClient`；位移 = `delta / WHEEL_DELTA × 100`（高分辨率滚轮按比例，正 = 向上）；取指针下最近的、在这个方向上还能滚的 `scroll-y` 祖先（内层到底了交给外层，和浏览器一致）。
- **一格不重排**：`hm_layoutdecoder_css::applyScroll()` 只按已有的布局结果重写矩形（`applyRect` 只通知变化了的）。第一版每格都 `calcPosition()` 重跑布局，无头环境里一格要 **563ms**（GDI+ 量文字慢，每个文字还不止量一次），改后 0ms。
- 事件按基础库的规则；都是组件事件——只发给该元素自己的冒泡阶段监听器（`_FireSelf`），不走捕获、不冒泡。节流时间戳在页面控制器里（按节点号，重渲染时清掉离开树的）。
- 命中：`hm_wcmp_hit_test( root, pt, ppUnclipped )` 按滚动视口裁剪；目标被滚动容器遮住时页面控制器置 `EATMSGFLAG_DISABLE_OTHER_MSGOBSRV`，后面的控件收不到这条消息（否则 `hm_wmp_button` 会把按下态直接画到筛选栏上）。keelobj loader 每次对账都按 `m_bScrollY` 设 `setClipChildren`（以前只在建对象时设一次，绑定出来的 `scroll-y` 不生效）。

**输入（宿主提供文字）**
- 焦点在页面控制器里（按节点号，不存指针）。tap 分发之后：目标是 `<input>`（或它的子孙）且未禁用 → 聚焦，否则失焦。重渲染之后焦点节点没了 / 隐藏 / 禁用 → 失焦。
- 宿主事件 `HMSKIN_EVENT_PAGE_INPUT`（**投递**，和页面事件同一套载体 `hm_page_event_data`）：`hm_page_input { m_szType（"focus" / "blur"）, m_rc（输入框矩形，页面窗口客户区 px）, m_szValue, m_szPlaceholder, m_szDataset, m_nMaxLength（默认 140，-1 不限）, m_szInputType（默认 text）, m_szConfirmType（默认 done）, m_dFontSize（输入框的字号，逻辑 px）, m_clrBack（输入框底下页面的颜色：自己的 background-color，否则最近祖先的）}`——后两个 2026-12-19 补：宿主自己的编辑控件照它们定字号和底色，才像在页面的胶囊里打字。**输入框的文字垂直居中**（2026-12-19，用户在预览里发现「真正能打字的区域不在灰色胶囊正中间」后补）：浏览器 / 微信的 `<input>` 把那行文字放在盒子高度的中间（开发者工具实测：占位文字的墨迹在 33 高的胶囊里上留 10.8、下留 9.4），引擎原来用 GDI+ 从盒子顶部起笔。落地 = `hm_wcmp_showobj::m_bVCenter`（`<input>` 的文字层置位）→ `hm_uires_text_data::TEXTFLAG_VCENTER` → GDI+ `SetLineAlignment( Center )`（水平的 left / center / right 不变）。预览宿主的 EDIT 同步：`ES_MULTILINE` 只为 `EM_SETRECT`（那行放在窗口高度的中间）、字体按 `m_dFontSize × 比例` 创建、`WM_CTLCOLOREDIT` 用 `m_clrBack` 当底色（编辑框不再是一块白）。门禁：parking 路径多两条（占位文字的墨迹上下两半各占一半；focus 事件带字号 14 = 28rpx 和 `#f5f5f5`）。
- 宿主 API：`hm_page_input_text( root, 文本 )` 显示并触发 `bindinput`（detail `{"value":…,"cursor":…}`）；`hm_page_input_confirm( root, 文本 )` 触发 `bindconfirm`（`{"value":…}`）。都按 `maxlength` 截断；页面事件 `focus` / `blur` 照微信发给输入框自己的监听器。没有输入框聚焦时返回 false。
- 文字的归属（微信语义）：节点记「用户输入的文字」（`m_strTypedValue`、`m_bTyped`）和「上一次绑定的 value」。`bind()` 时绑定的 value 变了 → 丢掉用户输入；没变 → 用户输入优先；有效值为空 → 显示 placeholder。所以宿主不回写数据，打过的字也在。
- 输入框永远有文字层（类 `hm_wmp_static`；以前没有 value 和 placeholder 时它是 `hm_wmp_bkgnd`，`hm_wmp_set_text` 找不到文字）。显示 placeholder 时文字是灰色 `#808080`（基础库 `.input-placeholder{color:gray}`）。打字时原地改文字层（`setText` + `setColorId`），不重渲染、不重排（盒子尺寸由样式定）。
- 预览宿主 `--show` 里放了一个宿主示范（`preview_listener`）：聚焦时把一个无边框 EDIT 挪到输入框矩形上，字符变化 → `hm_page_input_text`，回车 → `hm_page_input_confirm`，失焦隐藏。引擎不画光标 / 选区 / 输入法。

**顺带修的布局 bug（规范 + 微信实测）**：flex 项的自动最小尺寸原来一律取内容尺寸，于是 `page-container`（`height:100%`）被长列表顶开、滚动区跟着长到内容那么高，根本不需要滚。规范是 `min( 指定尺寸, 内容尺寸 )`；微信里量出来也是这样（8 张卡时容器 760 而不是被顶开）。`cssmincase` 钉住。

**门禁**：`cssmincase`（纯计算）。parking 页——滚轮一格 = 100 逻辑 px、向上一格回到顶、滚轮在筛选栏上不动、滚到底触发一次 `scrolltolower`（`onLoadMore`、`{"direction":"bottom"}`）、到底后继续滚不触发、列表变长后再到底触发一次且 200ms 内的第二下不触发、滚到筛选栏底下的卡片点不到（不是 `goToDetail`）、不再溢出时滚动量回到 0；搜索框——点它宿主收到 `focus`（矩形 / placeholder / maxlength / type / confirm-type），输入框没有 tap 处理函数所以没有页面事件；`hm_page_input_text` 不等重渲染就显示，并报 `input`（`{"value":"abc","cursor":3}`）；无关的重渲染之后文字还在；maxlength 7 把 10 个字符截成 7 个；新的绑定值替换输入；清空后 placeholder 回来；confirm（`onSearch`）；点别处 blur（tap 照常是 `goToDetail`）；没有焦点时返回 false。截图 `wcmp_parking.png` 与 `wcmp_parking_scrolled.png`（第 2 张卡被滚动区上沿裁掉，筛选栏上什么都没画）。Release 108/0 + 80/0 + 65/0；Debug（断言开）三条路径干净。

**没做 / 没测**：下拉刷新、滚动条、`scroll-top` / `scroll-into-view` / 横向滚动、页面自身滚动（延后清单）；`<textarea>`（多行文字）；`placeholder-style` / `placeholder-class`；引擎画光标 / 选区 / 输入法（宿主的事）；`confirm` 之后焦点是否保留（自动化没有原生回车，测不了——现在保留）；点别处是否 blur 在微信里只用合成事件看过（3.1.5 不触发、3.16.1 触发，待真机）；滚轮步长没法在开发者工具里自动化实测（桌面预览按手感再调）。

**拖动与惯性（2026-12-19，用户在车位列表上要「点击按住上下拖动，类似手机上手指滑动」，范围选了「跟手 + 惯性滑动」）**：语义取手机触摸滚动的通则——内容 1:1 跟着指针走、松手按最后一段的速度继续滑行并减速、拖过起手距离就不算点击。**没有 S0 数字**：开发者工具的自动化做不了真实拖动（合成触摸不驱动原生滚动），起手距离用 ③-3 实测过的微信 tap 取消距离 10px，滑行的减速率是手感参数。全在 `hm_wmp_page`：按下时记命中节点最近的能滚的 `scroll-y` 祖先（和滚轮同一条查找）；移动超过 10 逻辑 px → 开始拖动（`SetCapture`，拖出窗口也跟着），之后每次移动 `scrollTop += ( 上一点.y − 当前.y ) / 比例`，走**滚轮同一个 `_ScrollTo`**（钳位、`applyScroll`、失效、`scroll` / `scrolltolower` 事件全是现成的），拖动中跳过命中测试；松开 → `ReleaseCapture`，**不发 tap**，由拖动最后 100ms 的样本算速度（首尾两点的 `Δtop / Δt`，封顶 3 逻辑 px/ms；松手前停住超过 100ms = 速度 0 不起滑行；已经在边上的也不起）→ `SetTimer( 页面窗口, 0x4C46, 16ms )`，每拍 `top += v × dt`（dt 封顶 64ms，消息循环卡住时不跳）、`v *= e^(−dt / 400ms)`，到边或 `|v| < 0.02` 停（总行程 = v₀ × 400ms）。按下、滚轮、视图离开树（重渲染的 purge）都停滑行；`WM_CAPTURECHANGED`（拖动中捕获被别的控件抢走）结束拖动、不起滑行、不算点击。**顺带把点击取消改成微信的**：同一个节点上按下、移动超过 10px 再松开 → 不算点击（以前只看是不是同一个节点）。`_ClientPoint` 改成有符号（捕获下的拖动会给出窗口外的负坐标）。预览宿主 `_host_wnd_proc` 的 `WM_TIMER → 关窗` 只认自己的 id 1（以前任何定时器都会关窗）。门禁（parking 页）：拖 200 设备 px 内容走 200、不发任何事件；拖过顶停在 0、拖过底（拖出窗口、在外面松开）停在底并报 `scrolltolower`、不点中卡片；起手距离 15 逻辑 px 不是点击、5px 是；一甩（8 步 × 40px、每步隔 15ms）松手时内容在指针留下的位置、120ms 后自己继续走、最终停在底且之后不再动（滑行一拍一条定时器消息，测试要循环泵直到位置稳定）；滑行中按一下就停在原地。手感参数（τ = 400ms、封顶 3px/ms、起手 10px）没和微信 PC 版对照——自动化够不着。

### 7.6 ③-5 落地的样子：组件样式隔离 + 文字按步进

**用户定的（2026-12-12）**：绘制这头页面皮肤固定 GDI+（B7）不变，文字改成「按步进定位」的 GDI+ 画法（用 `DrawDriverString` 还是去掉内边距的 `DrawString`，由探针定）；隔离做完整的 `styleIsolation`；`externalClasses` / `virtualHost` / `~class` / `^class` 记延后清单，用到时提示。

**A. 样式隔离**

依据（开发者工具实测，基础库 3.1.5 与 3.16.1 逐条相同；文档 `framework/component-framework/style`）：
- 组件默认 `isolated`，页面默认 `shared`；`apply-shared` = 页面样式进组件、组件的不出去；`shared` = 双向。
- 层叠顺序 **app.wxss < 页面 < 各组件**（组件之间按 tag 字母序）：同特异性时组件自己的规则赢页面的，`shared` 组件的规则在页面节点上赢页面自己的。
- **带作用域的规则不多算特异性**（页面的 `.wrap .t2` 0,2,0 盖不过组件自己的 `.t2` 0,1,0）——「自己的规则赢」全靠顺序。
- 标签名选择器不受隔离限制（双向都生效）；继承属性（color / font-size / 自定义属性）沿树穿过边界。
- `:host` 只染自己的宿主；页面 wxss 里的 `:host` = 页面根。slot 内容按使用者的样式（isolated 组件的类进不去）。
- `page-isolated` / `page-apply-shared` / `page-shared` 都禁用 app.wxss；`page-isolated` 下页面自己的类规则对页面节点和 slot 内容都不生效，但仍进 apply-shared / shared 组件；`page-apply-shared` 除禁 app.wxss 外与默认相同。

落地：
- 节点三个输入字段：`m_uScope`（样式归属；组件的作用域号按路径去重，0 = 页面）、`m_bAcceptShared`、`m_uHostOf`（宿主节点承载的组件作用域）。作用域顺着 `_ParseChildren` 传、节点创建时就带上——嵌套组件是在外层组件的解析**过程中**生成的，事后遍历会把内层覆盖掉。`Clone()` 复制这三个字段。
- 每个**选择器**（不是每条规则——`.a, view { }` 是一条规则两个选择器）带（作用域，适用方式）：`ALWAYS`（只含标签名 / `:host` 的选择器，以及内置样式表的全部规则——否则 isolated 组件里的禁用按钮会丢外观）/ `SCOPED`（isolated 作用域里带 class 的规则：只命中本作用域的节点）/ `SHARED`（页面与 shared 组件发出：只命中接受 shared 的节点）。**不能**简化成「本作用域 或 接受 shared」——页面的节点都接受 shared，那样 isolated 组件的样式会漏到页面上。
- `:host` 命中「宿主节点且 `m_uHostOf == 选择器作用域」；作用域 0 的 `:host` 命中没有父节点的根（不给页面根置 `m_bHost`：那会让 bind 给整页多压一个空 props 帧）。
- 来源在加载时定：`_LoadComponents` 先读组件 json 的 `styleIsolation` 再看 `usingComponents`；`hm_wxml_page::m_styles` 的每份样式带（作用域，是否发出 shared），解析顺序 app.wxss → 页面 → 各组件；`page-*` 时 app.wxss 根本不解析。`hm_wxss_parse` 加带默认值的来源参数，旧调用 = 作用域 0、shared，行为不变。

**B. 文字按步进**

- **量**：`hm_css_metrics_dwrite`（DirectWrite；按（字体名、设备 px、粗细）缓存 `IDWriteTextFormat`，量的就是引擎要画的那个字体；盒子取 `width`——不含行尾空白，与 CSS `white-space: normal` 一致）。页面根的解码器用它；没有 DirectWrite 时退 GDI+ 度量，再退假度量。
- **画**（探针定的）：**去掉内边距的 `DrawString`**，`hm_ps_drawtool_gdiplus::draw` 见到 `TEXTFLAG_EXACT_ADVANCE` 走这条路。探针结论（`Microsoft YaHei UI` 8~72px，另对照 YaHei / SimSun / Segoe UI / Arial）：
  - `DrawString` 的笔位在布局矩形左边 **( px + 2 ) / 6**（整除）处——逐像素对照得到：把 `DrawDriverString` 平移这么多，两者像素逐一相同；并且**布局盒放不下的末字会被整字丢掉**（盒子刚好等于步进宽时「全部」只剩「全」）。`MeasureString` 的宽度里带着这份内边距和末字超出步进的部分——以前盒子偏宽 10~20% 就是它。
  - `DrawDriverString`（cmap + realized advance）笔位正好在原点、步进相同、垂直位置也相同，但**没有字体回退**（`⚠ ✔ ❌` 这类字体里没有的字画成豆腐块），拉丁字的基线还低半个像素——弃用。
  - 所以布局矩形 = district 把内边距挪到近侧、远侧留足余量（每字 2 em，否则又丢末字），`NoWrap | NoClip`：左对齐的笔位落在 district 左边，右对齐 / 居中相对同一个盒子。右对齐的矩形右缘外加 1/4 px：GDI+ 把笔位截断到整像素，浮点差一丝就会整段偏左一像素（扫过 176 个矩形宽度实证）。
  - 只按 CSS 裁剪：元素 `overflow: hidden`（`<input>` 的内置样式）才设裁剪区 = district，左右各留 1px（抗锯齿边缘可能超出步进）。其余元素的文字溢出盒子照画（CSS 的默认行为）。
- 文字层带 `hm_posdecoder_offset`，内缩元素的内边距（px 值）：**文字排在内容盒里**（以前带 padding 的元素文字压在左内边距上；`.parking-type` 的「出租」现在从内容边起笔）。
- JSON 皮肤的文字不带这个标志，走原路，外观不变（主回归 108 条钉着）。

**已知差（延后清单）**：GDI+ 按整像素步进画，数字 / 拉丁串每字比量出的（分数步进）宽约 0.2~0.3 设备 px——纯中文逐字相同，短串 ≤ 1px，11 位数字的电话号宽 3px（浏览器是分数步进，要完全一致得改用 DirectWrite 画）。字体回退 2026-12-20 起由引擎按字形切截（§7.7：Segoe UI Emoji 单色画）；彩色 emoji 仍不支持。

**门禁**：`stylecase`（纯计算：三种隔离、嵌套组件、slot 内容、`:host`、标签选择器、内置样式不被门控、循环克隆、`page-isolated`）；`isotest` 页（三个组件经 loader 链真实加载，逐块颜色断言）；`textcase`（引擎自己的绘制工具画进 DIB：量出的宽度就是画出来的宽度——笔位在盒子左边、右对齐 / 居中相对同一个盒子、刚好等宽的盒子不丢字且同行、`overflow: hidden` 的元素在边上裁、不带标志的 JSON 文字仍带 GDI+ 内边距；量：中文一字一 em、行尾空格不加宽）；parking 页收紧——`filter-item` 容差 16 → 1（两个中文字 + 内边距 = 104rpx，搜索框紧随其后）、类型标签的两字落在内边距之间、`price-unit` 一字 = 字体的设备 px。Release 108/0 + 97/0 + 78/0 + 65/0；Debug（断言开）三条路径 + 预览宿主干净。

**没做 / 没测**：`externalClasses`、`virtualHost`、`~class` / `^class`、ID 选择器、`>` 子元素选择器；行高 `normal` 与微信对齐（模拟器 PingFang 1.4em，YaHei UI 1.27em）；`hover-class` 写在 isolated 组件内部的 `<view>` 上（我们本就只处理 `<button>` 的状态）；emoji / 缺字形的回退——2026-12-20 起做了，见 §7.7。


### 7.7 字体回退与 emoji（2026-12-20；③-5 的补充，用户同意「先 spike 再定」）

**起因**：车位卡片地点前的 📍（U+1F4CD，`<text class="location-icon">📍</text>`）在预览里是方框——引擎只用一种字体（雅黑 UI）走 GDI+ `DrawString`，雅黑没有这个字形、GDI+ 不做字体回退。微信是 Chromium，缺字形回退到系统 emoji 字体。lllclient 的文字里这类字符共 17 个：📍 ×2、✅ ❌、✓ ×3、❤ 🙏，community 页的 🌼 🏀 🏦 👑 📚 📦 🧹；另有 ▲ ▼ ●（雅黑有）。

**S0 spike（VM 实测，`tools/spike_fontfallback.cpp`，用完已删）**：
- 三个族都装着：Microsoft YaHei UI、Segoe UI Emoji、Segoe UI Symbol。`IDWriteFont::HasCharacter` 表：雅黑只有 ▲ ▼ ●（和拉丁字母），那 14 个 emoji / 符号一个都没有；**Segoe UI Emoji 全有**（含 ✓ ❤ 和 VS16）；Segoe UI Symbol 除 🧹（U+1F9F9）和 VS16 外都有。→ 回退表 `{ Segoe UI Emoji, Segoe UI Symbol }` 够覆盖全部。
- GDI+ 画 📍（21px）：雅黑 = 方框（107 px，bbox 13×16）；**Segoe UI Emoji = 单色空心图钉**（112 px，14×22，清楚可认）；Segoe UI Symbol = 单色实心图钉（137 px，20×19）。
- DirectWrite（D2D 后端的 `DCRenderTarget` + `DrawTextLayout`）画 📍：和 GDI+ Emoji 一样的单色图钉（117 px），**0 个彩色像素**——DCRenderTarget 不出彩色彩色字体；用雅黑请求时 DirectWrite 自己的系统回退也落到同一张图钉。**决定：全部走 GDI+ 单色（Emoji 族优先），D2D 路径不碰**；彩色要 D3D / WIC 设备上下文那条路，记延后。
- 垂直：同一顶边起笔，GDI+ 雅黑的 "A" 墨迹 y 6..21，图钉（GDI+ Emoji）y 4..25——图钉比大写字母高、中心低约 1px；GDI+ 量的行高 29.3（雅黑）vs 30.6（Emoji），DirectWrite 两者都 27.9。行盒居中公式 `( 主行高 − 截行高 ) / 2` 的修正 < 1px，**不做垂直偏移**，目测验收。
- 笔位：GDI+ Emoji 的墨迹 x 11..24，DirectWrite 7..20——差 4 ≈ `( 21 + 2 ) / 6 = 3.8`，即 ③-5 的内缩公式对 Emoji 族同样成立，`EXACT_ADVANCE` 的修正照搬。
- 坑：`InstalledFontCollection` 的 `FontFamily` 对象必须死在 `GdiplusShutdown` 之前（作用域块），否则退出时 AV；GDI+ 默认 ClearType 的彩色边会被「彩色像素」统计误判，spike 要设 `TextRenderingHintAntiAlias`。

**落地**：
- **问字形**：`hm_css_text_metrics_i::HasGlyph( px, weight, codePoint, face )`——DirectWrite 实现：系统字体集合 → 族 → `GetFirstMatchingFont( weight )` → `IDWriteFont::HasCharacter`，`IDWriteFont` 按（族，粗细）缓存；接口默认实现返回 true（没有 DirectWrite 就不切，照旧）。bind 的手头没有解码器的 metrics，所以加了共享实例 `hm_css_shared_metrics()`（`new` 出来不释放）。
- **切截**：`_DeriveTextRuns`（`hm_wcmp_doc.cpp`，级联之后、`_DeriveVisuals` 旁边，每次 bind 一趟）：对文字叶子和 `<input>` 按 UTF-16 码点走一遍（代理对合成一个码点）——主字体有 → 主；没有 → 回退表里第一个有它的族（2026-12-27 起先后按 Unicode 的 Emoji_Presentation 定：默认 emoji 的码点先 Emoji、其它符号先 Symbol，§9.6）；都没有 → 主（照旧方框）。连续同字体的码点合成一截 `hm_css_textrun { m_nFrom, m_nLen, m_strFace, m_dX, m_dW }`：`m_dW` = `Measure( 截文本, 截字体 )`（DirectWrite 步进），`m_dX` = 前面各截之和；节点 `m_dTextW` = 全部之和（≈ `Measure( 整段, 主字体 )`——DirectWrite 的系统回退让整段的量宽本来就对，以前只是画不出）。主字体覆盖全部 → 不留截（老路）。**整段文字 = 全部截**（第一版只留回退截、绘制路径画了截就不画别的 → "A📍B" 只剩 📍）。
- **登记 / 带进绘制**：`hm_wcmp_sync_fonts` 给每截的字体 `_CreateFont`（同一套登记 / 修剪）；`_PushSurface` 把截带进 `hm_wcmp_showobj::m_runs`（`hm_wcmp_font_id( 截字体, px, bold )`）→ `hm_uires_text_data::m_runs`（JSON 皮肤为空）。
- **画**：`hm_ps_drawtool_gdiplus::draw( text )` 见到截：按对齐算整段的起点（左 = 盒左；中 = 盒左 + ( 盒宽 − 文字宽 ) / 2；右 = 盒右 − 文字宽，文字宽 = `m_dTextW × 比例`），逐截以**自己的字体**、`EXACT_ADVANCE` 的内缩、左对齐画在 `起点 + m_dX × 比例`（递归调用自己；截的矩形从它的笔位到文字末尾，`CLIP_BOX` 照裁；居中的整段保留行在高度居中）。没有截 = 老路原样。

**门禁**：`fontcase`（纯计算：雅黑没有 📍、Emoji 有、雅黑有 A；"📍 Somewhere" 切成 Emoji 截 [0,2) + 雅黑截 [2,12)，后者的 `m_dX` = 前者的 `m_dW`；"AB" 不留截；截宽之和 ≈ 整段的量宽）；`fonttest` 页（`wcmp\pages\fonttest`：单独的 📍——盒宽 = 量宽、墨迹高度 ≥ 0.9 字号（豆腐块矮四分之一）；"A📍B" 左 / 中 / 右——盒宽 = 量宽、墨迹从盒左起、居中 / 右对齐落在对齐处（图钉的墨迹比步进窄几 px，只断言落在文字盒内）；community 页的 emoji 行）→ `wcmp_fonttest.png`；`tools\show_wcmp_font.cmd` 预览。Release 门禁 108 + 144 + 108 + 93 + 97 + 92 + 102 + 96 + 98 + 94 + 90 + 139 + 139 + `--show` 全绿；Debug 变体十四条路径干净。顺带把 parking 页的 flick 用例改成「拖到底前 30 设备 px 再甩」——刚构建完的 exe 第一跑很慢（Defender 扫描，`Sleep(15)` 实际 ~50ms）、速度低到滑行到不了底，现在任何速度的滑行都够到，到位断言 ±1px（拖动按逻辑 px 累加、矩形逐边取整会差 1）

**没做 / 延后**：~~彩色 emoji~~（同日做了，见 §7.8）；非 Windows 宿主的 emoji 字体（Mac 的 Apple Color Emoji 等——回退表按平台定，现在只列 Windows 的）；`font-family` 栈里点名但没安装的族的逐个回退（现在只取第一个已安装的）；`FE0F` 变体选择符的精细处理（当普通码点问字形，没有就丢；和前面的码点同一截，DirectWrite 认）；~~行内 emoji 与文字的基线精确对齐~~（§7.8 按 ascent 差算了）；三个字体都没有的字符（照旧方框）。

**顺带修的一个隐患（提交前，Plan 子代理审彩色那步时抓到）**：`hm_rs_uires_text::setText`（输入框打字路径）换文字不清截——占位文字带 📍 时一打字，旧截的 `[ m_nFrom, m_nLen )` 超出新文字，`substr` 抛 `std::out_of_range`（WM_PAINT 里无人接）。现在 `setText` 清 `m_runs` / `m_dTextW`，GDI+ 的截循环对越界的截跳过；`fonttest` 页有一条「占位带图钉的输入框打字后画的是打进去的字」钉着。

### 7.8 彩色 emoji（2026-12-20；③-5c，用户验收单色版时问「能不能拷彩色图片来画」→ 选了「引擎自己光栅系统彩色字体」）

**起因与选择**：单色版的 emoji 是黑色轮廓。两条路：A 引擎把系统彩色字体（Segoe UI Emoji，COLR 格式，颜色在字体文件里）光栅成透明图片、经 GDI+ 画；B 拷一套 PNG（Twemoji / Noto）按码点查表。用户选 A：样子 = Windows 原生 = 微信在 Windows 上的样子，没有外部资源和署名问题（微软的 emoji 图片不能拷，但运行时用装着的字体渲染和任何程序一样正当）；B 记成宿主可选项（延后清单）。

**S0 spike（VM 实测，无头 ssh 会话，`tools/spike_coloremoji.cpp`，用完已删）**：
- **决定性：`ID2D1DCRenderTarget` + `D2D1_DRAW_TEXT_OPTIONS_ENABLE_COLOR_FONT` 就出彩色彩色 emoji**——§7.7 的 spike 说「DCRenderTarget 不出彩色」是没带这个标志。图钉 131 个彩色像素、❤ 297、✅ 395、🌼 222、🧹 100、🙏 251；✓ 和 A 是单色字形（0 彩色，符合预期）；不带标志全部 0。
- 画到**透明 DIB** 上 alpha 被写出来（alpha 字节数 = 墨迹像素数）→ 光栅结果就是一张透明图片，经 GDI+ `Bitmap( w, h, stride, 32bppARGB, bits )` + `DrawImage` 叠到白底上颜色完好；DIB 的字节序（B G R A，D2D 写预乘）正好是 GDI+ 32bppARGB 的，只需原地去预乘。
- DirectWrite 自己的系统回退 + 标志：`"A📍B"` 以雅黑请求，图钉照样彩色。
- **耗时**：DC render target 往返（BindDC + DrawTextLayout + EndDraw）首次 3.3ms、之后 ~1.1ms，与格子大小无关 → **必须按（文字、字体、设备 px、颜色）缓存成图片**；缓存后 GDI+ 合成 0.008ms/张；`CreateTextFormat` + `CreateTextLayout` 0.005ms。
- DPI 显式 96 → 1 DIP = 1 设备 px（引擎坐标已是设备 px，和 D2D 后端一致）。WARP 的 D3D11 + D2D device context 无头能建（17ms）但像素回读两条路都失败——**用不着它**，也没有 D3D 依赖。
- **基线（第二个 spike，`tools/spike_baseline.cpp`）**：同一字体 GDI+ 和 DirectWrite 的基线**完全一致**（雅黑 "A" 10~64px 各档墨迹底边逐一相同）；差在 emoji 族的 ascent（Segoe UI Emoji 2210/2048 vs 雅黑 2080/2048）→ 彩色图钉的基线比旁边文字低 `( 2210 − 2080 ) / 2048 × px`：21px 时 1.3px、64px 时 4px；实测 −1/−1/−1/−1/−1/−2/−2/−2/−2/−2/−2/−3/−3/−4 与公式吻合 → **按 ascent 差算 dy，不写死 1px**。
- 坑：`CPU_READ` 的 `ID2D1Bitmap1` 不能 `CreateBitmap( size, NULL, 0, … )`；`small` 是 rpcndr.h 的宏；`IDWriteFontFace2` 要 `<dwrite_2.h>`；spike 的 exe 用 `> file` 重定向才看得到输出。

**落地**：
- **模块 `wcmp/hm_emoji_raster.*`**（引擎里唯一知道 D2D 在后面的地方）：`hm_emoji_face_is_color( face )`（`IDWriteFontFace2::IsColorFont`，按族缓存：Emoji true，Symbol / 雅黑 false）、`hm_emoji_baseline_dy( 主字体, emoji 字体, 设备 px )`（两族 ascent 之差）、`hm_emoji_rasterize( 文字, 字体, 设备 px, 颜色, → 直通 alpha 的 BGRA, w, h )`。内部一个首次用 `new`、永不销毁的静态对象（同 `hm_css_shared_metrics` 的约定：COM 不能在静态析构里释放）：自己一份单线程 `ID2D1Factory` + `IDWriteFactory` + 一个 DC render target（BGRA 预乘、dpi 96，画刷随它重建）+ 一块复用的 32bpp DIB（变大时先 `SelectObject` 换出旧位图）。每次：memset 0 → `BindDC` 整块 → `BeginDraw` / `Clear( 透明 )` / `DrawTextLayout( (0,0), layout, brush, ENABLE_COLOR_FONT )` / `EndDraw` → 拷字节 → 原地去预乘；`D2DERR_RECREATE_TARGET` 重建一次；没有 D2D / 任何失败 → false。**不碰 D2D 后端**（页面皮肤固定 GDI+，两份工厂互不影响）。
- **资源 `hm_rs_rawres_emoji : public hm_rs_rawres_pic`**（照 `hm_rs_rawres_svg`）：参数（文字、族、设备 px、颜色）；构造 `_addRefCount( REFRES_IMAGE_GP )` 让位图活过每次 draw 的 get / free；`prepare( w, h )` 按尺寸光栅一份（字节 + GDI+ Bitmap 同生同死，换尺寸先建新的再删旧的）；析构自己 `_DropRaster()`（基类析构里的 `doFinalRelase` 虚不到子类）。**emoji id 永远不做成 PIC showobj**（`getGPImage` 对 NULL 抛异常、`hm_rs_uires_pic` 缓存裸指针）：它只在文字层的截循环里按 id 取、`prepare` 后画。
- **id 与登记**：`hm_wcmp_emoji_id( text, face, devicePx, clr )` = `0x05000000 | hash24( face|px|clr|text )`；`_PushSurface` 对族是彩色字体的截算 id → 工厂里没有就建并**立刻** `prepare( 自然尺寸 = 截的 advance × 行高 )`（光栅在渲染 / 加载期做，不留给第一帧）→ 截带 `m_uPicId` + `m_dH`（截自己字体的行高，`_DeriveTextRuns` 顺手量）→ `hm_wcmp_textrun` → `hm_uires_text_run`。`s_setEmojiUsed` 在 `hm_wcmp_sync_pics`（链序里 wmp loader 之前）清、`_PruneEmojis()` 在 `hm_wcmp_render` 末尾和 `_PruneFonts()` 并排（窗口变宽后旧字号的图片释放；首次加载不剪——同字体）。
- **画**（`hm_ps_drawtool_gdiplus.cpp` 的截循环 `_drawRunPic`）：截带 pic id → `getObj` → `prepare( round( m_dW × 比例 ), round( m_dH × 比例 ) )` → 用 drawtool 自己的 `draw( hDC, rc, pPic, rcPart )` 画在 ( `dblX0 + m_dX × 比例`, `top + dy` )（VCENTER / 居中时 y 先居中再加 dy；`CLIP_BOX` 用 GDI 区域裁剪，同文字路）；失败 → 照旧画文字（单色，昨天的样子）。彩色字体里的**单色字形**（✓）走同一张光栅，画刷色 = CSS `color`——所以缓存键带颜色。
- JSON 皮肤的文字没有截，外观不变。

**门禁**：`emojicase`（纯计算：Emoji 是彩色字体、Symbol / 雅黑不是；图钉光栅出彩色像素、同字体的 ✓ 取画刷色（绿）；id 同参相等、px / 颜色不同则不同、基址 `0x05000000`）；`fonttest` 页：图钉偏红像素 ≥ 30（单独） / ≥ 20（"A📍B" 里）；emoji 行饱和像素 ≥ 100；新增 `✓ done`（`color: #07c160`）偏绿 ≥ 10、偏红 0；占位带图钉的输入框打字后画的是打进去的字。Release 门禁 108 + 145 + 109 + 94 + 98 + 93 + 103 + 97 + 99 + 95 + 95 + 140 + 140 + `--show` 全绿；Debug 变体十四条路径干净。

**没做 / 延后**：主字体本身是彩色字体（`font-family` 直接写 Segoe UI Emoji → 没有截，走单字体路，不出彩）；打进输入框的 emoji 到下一次 bind 才切截（微信的 input 事件后宿主 setData 会重渲染）；非 Windows 宿主的彩色字体（Apple Color Emoji 是 sbix 位图、Noto 是 CBDT——`IsColorFont` 同样能问，光栅器同一套）；宿主自带的表情图集（路 B：按码点查表画 PNG，给非 Windows 宿主或「换一套表情」用）；彩色字形与文字基线在 VCENTER 下的半像素差（dy 只按 ascent 差算，行盒居中各算各的，≤ 1px）。


## 8. 第四步 ④：设备、视口、页面配置（进行中，设计获用户批准 2026-12-13）

**用户定的（2026-12-13）**：设备信息由**宿主用 JSON 交**（`hm_page_set_device`，字段名同微信的 `wx.getWindowInfo` / `getDeviceInfo` / `getMenuButtonBoundingClientRect`），不传时用桌面默认档；**胶囊不画**——第一版引擎画了它（独立预览也像），用户看过之后说「是不是不需要哦」，定成「删掉，只留位置」：胶囊是微信客户端自己的窗口按钮（菜单 / 关闭小程序），宿主有自己的；引擎只留它对布局的影响（导航栏右边给不让位）；④ 拆三步——**④-1** 设备档案 + 导航栏 + 胶囊 + `env()`、**④-2** rpx / vh / vw 随视口 + 窗口变化重渲染 + `position: fixed`、**④-3** custom-tab-bar；rpx 随窗口宽度（B14）。

### 8.1 ④-1 落地的样子：设备档案、导航栏、胶囊、env()

**依据（开发者工具实测，模拟器 iPhone 12/13 (Pro)，基础库 3.1.5，exparser）**
- `wx.getWindowInfo()`：pixelRatio 3、screen = window = 390×844、statusBarHeight 47、safeArea `{left 0, top 47, right 390, bottom 810}`、screenTop 0。`wx.getDeviceInfo()`：brand `devtools`、model `iPhone 12/13 (Pro)`、**platform `devtools`**。
- `wx.getMenuButtonBoundingClientRect()`：`{width 87, height 32, left 296, top 51, right 383, bottom 83}` → 胶囊上沿 = 状态栏 + **4**，到窗口右缘 7。
- lllclient 里**设备信息的唯一布局消费者**是 `components/navigation-bar`（WeUI）：它的 `attached()` `setData` 四个值——`ios = platform !== 'android'`、`innerPaddingRight` / `leftWidth` = `windowWidth − rect.left`（胶囊右贴边时恒等于 7 + 87 = 94，是设备常量）、`safeAreaTop`（devtools / android 时 `height: calc(var(--height) + safeArea.top px); padding-top: safeArea.top px`，否则空）。栏高纯 CSS：ios 44px / android 48px，再加 `env(safe-area-inset-top)`。实测计算值：inner 390×91、左槽 94×44、中槽 202×44。
- `env()`：**top = 0**（模拟器里没有！导航栏的 47 全靠内联的 `safeAreaTop`）、bottom 34、左右 0；`calc(16rpx + env(bottom))` = 42px。
- rpx（窗口宽 390）：1→1、7→3、16→8、28→14、33→17、100→52、750→390——**向下取整、最小 1px**（④-2c 已落地；有两处是实测改掉的，见 §8.5）。`100vh` = 窗口高；`position: fixed; bottom: 0` 贴窗口底。
- **胶囊外观**量过（截图逐像素：87×32、圆角 16、分隔线、三个点、圆环；白图标 / 黑图标两种样式的底色与描边）——第一版照这个画过，用户定不画之后引擎里已经没有这段；数字留在记忆 `reference_wechat_docs.md` 备查。
- `navigationStyle: default` 下胶囊照样在（系统导航栏右侧，另有首页按钮）——所以不按 navigationStyle 门控。

**落地**
- **设备档案** `hm_wcmp_device`（新 `wcmp/hm_wcmp_device.h/.cpp`，逻辑 px、窗口坐标）：`platform` / `m_bAndroid` / `m_bDevtools`、`statusBarHeight`、`safeArea.top`（`m_dSafeTop`）、`env()` 的四边、胶囊（设备有没有 `m_bMenu`、宽、到窗口右缘的距离——只用来算导航栏让多少位）。`hm_wcmp_device_parse()` 读 JSON（`platform`、`screenWidth` / `screenHeight`、`statusBarHeight`、`safeArea`、`menuButton`、可选的 `safeAreaInsets`），**整体替换**，缺的字段取默认；`safeAreaInsets` 不给时从 safeArea 和 screen 推（top = safeArea.top，bottom = screenHeight − safeArea.bottom）；胶囊：手机平台（ios / android / devtools / ohos）有、默认 87 宽 + 右边距 7，桌面没有（除非 JSON 给了 `menuButton`）。桌面默认档：`windows`、状态栏 0、四边 0、**无胶囊**。存在 `hm_wcmp_doc::m_device`。
- **宿主 API**：`hm_page_set_device( root, json )`（与 `hm_page_set_data` 同形；NULL / 空串 = 回到默认档；页面从投递的消息重渲染；**connect 之前调会同步渲染**，warm render 就是对的，connect 之后调晚一帧）。**首帧顺序**写进了 `hmskin.h` 的注释并设了门禁（`--device-first`）。
- **脚本替身（script stand-in）**：我们不跑组件脚本，但按同一规则替它算。`hm_css_node::m_uStandIn`（`HM_WCMP_STANDIN_WEUI_NAVBAR`）在 `_SpawnComponent` 里判定——**组件标记里读到 `innerPaddingRight` / `leftWidth` / `safeAreaTop` 三个有辨识度的名字才算**（单独出现 `ios` 不算；按标记判定、不按路径，改名、拷进 `miniprogram_npm` 都还认得），`Clone()` 复制。每次 `bind()` 按设备档案重建一份帧：`ios`、`innerPaddingRight` / `leftWidth`（= 右边距 + 胶囊宽；**设备没有胶囊时右边让位 = 左槽自己的 16px 内边距，标题居中**）、`safeAreaTop`（android / devtools 时用 `safeArea.top`，否则空）。`_BindNode` 里宿主的 props 帧先压、替身帧后压——**微信里这四个是脚本 setData 的 data，同名属性赢不了它**。
- **`env()`**：`hm_wxss_ctx` 加四边，`hm_wxss_compute` / `_with` / `_states` 各加一个带 ctx 的重载（旧签名是包装）；`_ParseCalc` 把 `env( 名字 )` 先换成带单位的 px 文本再拆项（名字里有连字符），`hm_wxss_parse_len` 按名字取四边，未知名字 = 0。
- **胶囊不画**（用户 2026-12-13 定）：引擎里没有它的节点、控件和事件。它只以「让位」存在：微信里标题居左偏是因为右边有胶囊；预览 `--device ios` 时位置和微信一致，只是右上角是空的（宿主在那里放自己的东西，或者什么都不放）。
- **顺带修的两个布局 bug**：`_CssScalePx` 对负坐标取整差 1px（滚到视口上方的元素：`(int)(v + 0.5)` 把 −2.5 截断成 −2）→ `floor`；**盒子不会比自己的内边距窄**（CSS：内容宽不能为负——`width: 0` + `padding: 0 16px` 是 16px，以前算成 0），主轴、侧轴都改了，`csspadcase` 钉住。
- **预览**：`tools\show_wcmp.cmd --device ios|android|windows`（`ios` / `devtools` = 模拟器那一档，`android` = 典型机型、没实测，其余 = 桌面默认）。预览宿主替页面「演」了筛选条的处理函数（页面的脚本本来是宿主的事），照 `parking.ts` 的 `onTypeChange`：点的是已选中的那一项就什么都不做，否则 `hm_page_set_data( activeType + 该类型的车位列表 )`——选中的绿色项跟着切，下面的列表换成那一类（列表取自 `<页面>.sample.json`，0 = 全部；引擎这一侧只是「报页面事件 + 按数据重渲染」，换什么内容是宿主决定的）。`filtercase` 钉住这份示范给出的数据（用户 2026-12-13 在桌面上点过三个筛选项，切换正常）。

**门禁**（`HMSkinRegressionWcmp`）：`envcase` / `devicecase` / `csspadcase`（纯计算：四边按名字取值、`calc` 里也能用、未知名字 = 0；档案的字段、派生值、手机有胶囊 / 桌面没有、坏 JSON 不改原值；盒子不窄于内边距）。parking 页默认档——导航栏 44px、左槽 16×44、中槽从 16 起（标题居中）、滚动区到 `50px + env(bottom)` 为止；`pagedevice`——切 ios（91px、左槽 94、`env(bottom)` 把滚动区垫高 34）、窄窗口（让位不变）、android（72px）、devtools（91px，走内联样式）、桌面给了 `menuButton`（44px 但让位 94）、NULL（回默认档：标题居中）；`--device-first ios|android` 两条**整页**路径（connect 之前设设备 → 第一帧就对，之后全部断言按该设备的公式跑）；btntest 页 `wx:for` 里的 `<navigation-bar>`（每个克隆 44px、标题居中）。Release 108 + 106 + 82 + 68 + 101 + 101，主回归 108 不变；Debug（断言开）五条路径 + 预览宿主干净。

**没做 / 没测**：PC 微信上的真实数值（`platform` 取值、胶囊矩形、`safeArea`、`env()`——桌面默认档是假设，标「待 PC 实测」）；Android 与其它机型（自动化切不了模拟器机型，`android` 预置档是典型值）；真机上的 `env(top)`；胶囊的按下态、跟随深色模式；`navigationStyle: default` 时微信画的系统导航栏；其余 window 配置（lllclient 没用到）。

### 8.2 圆角 `border-radius`（2026-12-13，插在 ④-1 和 ④-2 之间；设计获用户批准）

**为什么插在这里**：④-1 验收时用户指出「圆角功能好像还没有实现吧」，定「下一步就做」。此前 `border-radius` 只解析单值存起来、没有任何地方读——背景 `FillRectangle`、图片 `DrawImage`，整页方角。lllclient 里 217 处 `border-radius`（`50%` 30 处、`999px` 6 处、rpx / px 单值为主；多值 5 处：`24rpx 24rpx 0 0`、`8px 8px 0 0`、`12px 12px 0 0`、`0 0 12rpx 12rpx`、`0 0 0 16rpx`；没有 `/` 椭圆写法、没有单角属性），其中 11 处和 `overflow: hidden` 同在一条规则里（卡片 + 头图、头像环、弹窗）。

**依据（开发者工具实测，同 §8.1 的环境）**
- 1 个值 = 四角；2 个 = 左上 / 右下、右上 / 左下；3 个 = 左上、右上 / 左下、右下；4 个 = 左上 右上 右下 左下（顺时针）。百分比：水平半径 = 宽的 %、垂直半径 = 高的 %（`50%` 在长方形上是椭圆）。
- **相邻两角的半径之和超过边长时，所有半径按同一个比例缩小**（四条边各算一个「边长 / 该边两端的半径之和」，取最小的乘回去）——筛选条的胶囊（`32rpx` = 16 逻辑 px，盒子才 29.6 高）全靠它。
- 子元素默认**不**被圆角裁，只有 `overflow: hidden` 才裁；`<image>` 自己的内容被自己的圆角裁（基础库给 `wx-image` 的默认样式带 `overflow: hidden`）。
- 内置 `<button>` 的默认圆角 4px（基础库 v2 的 `wx-button{border-radius:4px;…}`，§7.4）——引擎的内置样式表补上了。
- GDI+ 的约束：`FillPath` + 抗锯齿的圆角边缘是抗锯齿的；**裁剪区（`SetClip` / GDI 区域）没有抗锯齿**；抗锯齿的圆角图片只能「纹理画刷填充路径」。

**落地**
- **样式**（`hm_wxss`）：`hm_css_style::m_radius[4]`（左上、右上、右下、左下；px / rpx 解析成逻辑 px，`%` 保留成百分比）+ `HasRadius()`。解析按空白拆 1~4 个值照 CSS 铺到四角；`a / b` 椭圆写法不支持 → 整条声明进现有的 `skipped` 诊断（四角为 0）。圆角不继承。
- **类型 `hm_box_radius`**（`paint_system/hm_ps_drawtool_i.h`——绘制接口头，uires 和 keelobj 都包含）：四个半径（逻辑 px + 是否百分比）+ `IsRound()`。它**在画的时候由矩形解析**（新的 `paint_system/hm_ps_roundrect.*`）：px × `hm_layout_scale()`、% × 宽 / 高、再做相邻半径的缩小；`hm_ps_round_rect_path()` 出 GDI+ 路径（四段 90° 弧，半径为 0 的角是一个点），`hm_ps_round_rect_rgn()` 出 GDI 区域。
- **画**：`hm_rs_uires_color` / `hm_rs_uires_pic` 各加 `setRadius()`；`hm_ps_drawtool_i` 加两个**带默认实现**的虚函数（带半径的颜色 / 图片 draw，默认转给不带半径的——GDI 后端照旧画矩形）。GDI+ 后端：颜色 = 路径 + `FillPath`（抗锯齿 + `PixelOffsetModeHalf`；半径全 0 时仍是 `FillRectangle`——JSON 皮肤一个像素不变）；图片 = 整图拉伸时 `TextureBrush`（源矩形、变换缩放到目标矩形）`FillPath( 圆角路径 )`，双三次插值同 `DrawImage`。九宫格（`m_ufix*` 非 0，只有 JSON 皮肤用）带圆角的情况不存在：`hm_rs_uires_pic::show()` 里带圆角的整图一次画完、不拆九宫格。D2D 后端两个重载转发给 GDI+。
- **数据流**：`hm_wcmp_showobj::m_radius`（颜色层 / 图片层都带）← `hm_wcmp_runtime` 的 `_PushSurface`（取**当前外观**的样式——按钮四个状态各用自己的样式，按下态的圆角也对）；`_fillWMP` 建颜色 / 图片 uires 时 `setRadius()`。顺带改正：同一层里颜色画在背景图**下面**（CSS：背景色垫在背景图下，以前反了）。
- **裁剪子元素**：核心只加一个接口 `hm_keel_obj::setClipRadius()`（和 `setClipChildren` 同级）。`doDrawAll` 在 `IntersectClipRect` 之后，带圆角 → `ExtSelectClipRgn( RGN_AND )` 一个圆角区域；**区域按当前矩形生成并缓存**，矩形或半径变了才重建（窗口缩放、滚动都只改矩形、不经过 loader，不能在对账时算死）。`hm_loader_keelobj::load( hm_manifest_wcmp* )` 的对账：`overflow-x` / `overflow-y` 为 `hidden` 或滚动容器 → `setClipChildren( TRUE )` + `setClipRadius( 该元素的圆角 )`，其余都关——即**普通 `overflow: hidden` 也开始裁子元素**（以前只有滚动容器裁）。命中测试同步（`_ClipsKids`）：被 `overflow: hidden` 裁掉的部分点不到。
- 缓冲策略不碰：页面皮肤的 WMP 都是 `BUF_NONE`，圆角外不画、露出父元素的背景（正合 CSS）。带缓冲（`BUF_ALLOC` / `BUF_CACHE_SIZE`）的控件若将来要圆角，缓冲位图的四角是未定义像素——记进延后清单。

**门禁**（`HMSkinRegressionWcmp`）：`radiuscase`（纯计算：1~4 个值的铺法、rpx / `%`、`a / b` 进诊断）。新资产页 `rdtest`（深色容器 `#202020` 上摆试样，像素读回；`run_regression.cmd` 多一条路径）：胶囊 200×40 `32px`（半径超过半边高）、圆 80×80 `50%`、椭圆 160×80 `50%`、`16px 16px 0 0` 四角各自对不对、药丸 `999px`、`<image>` 50%（红图变圆）、`background: url()` + `50%`（蓝图变圆、垫在下面的黄不漏）、卡片 `16px` + `overflow: hidden`（里面满幅的蓝色头图在四角被裁掉）、带样式的 `<button>`（普通 + 按下态的角）和没有 class 的 `<button>`（内置 4px）。parking 页：选中的筛选项 `.filter-item.active` 的角像素 = 筛选条底色（方角时是绿），芯片上的文字扫描避开圆角。Release：主回归 108 + parking 107 + 按钮页 83 + 隔离页 69 + 试样页 73 + `--device-first ios` 102 + `android` 102，主回归 108 条不变（JSON 皮肤：颜色仍是矩形填充、9-patch 不变）；Debug 门禁变体（断言开）七条 wcmp 路径干净（keelobj 多了一份要释放的区域：新增运行期资源）。另：主回归 `HMSkinRegression` 的 **Debug** 版跑不到底——渲染器切到 GDI 的用例（`hm_set_drawtool_all( GDI )`）撞上 `hm_ps_drawtool_gdi::loadRes( pic )` 里一直没实现的桩（`assert( false )`），Release 里断言被编掉所以是绿的；早已存在，与这一步无关，待定怎么处理。`rdtest.png` / `wcmp_parking.png` 供目视。

**没做 / 没测**：`a / b` 椭圆半径；单角属性（`border-top-left-radius` 等）；圆角处的命中形状（点在被切掉的角上仍算这个元素，微信的实际命中形状没测）；带缓冲策略的控件配圆角；`border` 边框本身随圆角弯（边框还没做）；抗锯齿的子元素裁剪（GDI 区域做不到，圆角裁剪的边缘有细微锯齿）；`box-shadow`（引擎不做）。

### 8.3 ④-2a 落地的样子：单位跟着视口、拉伸后重新渲染（2026-12-13，设计获用户批准）

**起因**：用户拉伸预览窗口发现「里面没刷新、画面糊了」。两层叠在一起。① **只有新露出的部分被重画**——预览宿主的窗口类没带 `CS_HREDRAW | CS_VREDRAW`（demo 带了），旧区域留旧画面、新区域按新布局画。已改成**引擎负责**：两个 drawtrigger 的 `_OnSize` 扩完内存画布就 `InvalidateRect( NULL, FALSE )`，宿主不必知道这件事。② **WM_SIZE 只重排、不重新 bind**，rpx / vw / vh 是按写死的 375×667 换算的 → 拉宽后「字不放大、盒子拉宽」。② 就是这一步；`position: fixed` 按用户决定拆到 ④-2b。

**依据**
- **基础库源码**（WAWebview.js 3.1.5 与开发者工具 `app.asar` 里编译后的 `setCssToHead`，两处同构）：rpx 在生成样式表时逐个换算 = `数值 × 窗口宽 / 750`；每张样式表登记一个重算函数，**窗口尺寸一变，`wx.onWindowResize` 用新的 `windowWidth` 把它们全部重跑**（样式表文字原地重写，不重载），再逼浏览器重算 media query；`onViewDidResize` → `setTimeout(16)` / `requestAnimationFrame` 谁先到谁触发——**拖动中实时重算，一帧最多一次**。mac / windows 平台的基准是活的视口宽（`documentElement.clientWidth`）。取整规则（floor、最小 1px、iOS 0.5px）留到 ④-2c。
- **官方「响应显示区域变化」**：PC 要 app.json 写 `resizable: true` 窗口才能自由拉伸；`Page.onResize` / `pageLifetimes.resize` / `@media` 做响应式。lllclient：没写 `resizable`、没用 `onResize` / `@media`；`vh` 22 个文件（`height: 100vh` 为主）、`position: fixed` 15 个、rpx 30 个。`resizable` 用户定先不管：窗口能不能拉由宿主定。

**落地**
- **文档带视口**：`hm_wcmp_doc::m_dViewportW/H`（取代写死的 design 宽高，初始 375×667）+ `setViewport( w, h, bFromWindow )`；`bind()` 把它交给样式计算——宽管 rpx 和 vw，高管 vh。声明原文每次 bind 都重新解析，所以重新 bind 就够了。
- **设备档案的窗口尺寸**：`hm_wcmp_device::m_dWindowW/H`——JSON 给了 `windowWidth` / `windowHeight` 用它，否则手机平台取屏幕尺寸，否则 375×667（桌面默认档的 `screenWidth` 是显示器的，不能用）。`setDevice()` 在窗口还没说过话时把视口设成它：connect 之前设 ios 档，首帧就按 390 宽排。
- **窗口说话**：`hm_wcmp_sync_viewport( uiroot )`（runtime 的自由函数）读页面窗口的客户区 ÷ `hm_layout_scale()`（最小化、没有 HWND、宽高为 0 都不算数）；`hm_wcmp_render()` 开头先调它——不管谁要的重渲染，都按当前窗口排。
- **触发**：`hm_wmp_page` 绑 `WM_SIZE` 和 `WM_WINDOWPOSCHANGED`（和 layouttrigger 同一对），视口变了才 `requestRender()`。**照旧只从投递的消息重渲染**：WM_SIZE 不是顶层消息（嵌在 SetWindowPos / ShowWindow 里），而重渲染会销毁 keelobj 和 WMP。`requestRender()` 记下投给哪个窗口，窗口换了就不再算「挂着一个」（投出去的消息随旧窗口消失时不会卡死）。不加节流：一次 WM_SIZE 最多一次渲染。
- **字体不再无限涨**：宽度一变 rpx 字号就变；原始字体的 id 是 `face|设备px|粗细` 的散列，以前从不释放。现在 `_CreateFont` 登记页面建的每一个，`hm_wcmp_render()` 末尾（loader 链已经原地换过文字层之后）把没人用的 `destroyObj`。DirectWrite 的 TextFormat 缓存到 64 个整个清掉（下次量宽时重建）。
- **预览宿主**：窗口按设备的窗口尺寸 × 缩放开（ios 390×844 → 585×1266 px，超出工作区夹到工作区）；`ShowWindow` 和 `UpdateWindow` 之间先泵一次消息（强制的同步绘制之前让投递的渲染跑掉）。

**门禁**：`unitcase`（纯计算：rpx / vw / vh 跟着给的视口）、`docviewport`（设备档案定首帧视口；窗口说过话之后 setDevice 不再改它）、`pageviewport`（WM_SIZE 之后先不泵：只重排、rpx 盒子还是旧的；泵之后筛选条、筛选项、搜索框按新宽度，导航栏仍是 44px，页面根 = 客户区（奇数尺寸再钉一次），字体数增加；窗口说过话之后 set_device 只动导航栏；拉回原尺寸后页面复原、字体数回到基线）。`--device-first ios|android`：首帧按设备窗口排，connect 之后全部断言照旧按 W 的公式跑。主回归 108 不变；Debug 门禁变体七条路径（运行期销毁字体）。门禁数字见分步表。

**验收（用户，2026-12-13）**：桌面上拖 `tools\show_wcmp.cmd` 的窗口，内容不糊、实时重排；微信里拖动窗口时界面实时重算（「拖动中实时重算」从只有源码依据变成实证）。

**没做 / 没测**：rpx 的取整（④-2c）；`@media` / `match-media` / `MediaQueryObserver`；`Page.onResize` / `pageLifetimes.resize` / `wx.onWindowResize`（lllclient 没用）；拖动节流（无头量到：没有列表数据的 parking 页拉到 500×800、投递的那次重渲染 Release 1.3 ms / Debug 4 ms，门禁会打印；实测拖动卡再做）；宿主在客户区里放自己的界面（基准是客户区宽）。

### 8.4 ④-2b 落地的样子：`position: fixed`（2026-12-13，设计获用户批准）

**起因**：`fixed` 原来在解析时并进 `absolute`——参照系是最近的带盒子的祖先，跟着滚动内容走，会被 scroll-view / `overflow: hidden` 的祖先裁掉。lllclient 有 18 个 fixed 类：底部栏（`bottom: 0; left: 0; right: 0` + `padding-bottom: env(...)`，含 custom-tab-bar）、全屏遮罩（四边 0 或 `width / height: 100%`，带 `z-index`）、居中弹窗（`left: 50%; top: 50%` + `transform`）；没有写在 scroll-view 里的。

**依据（开发者工具实测：模拟器 iPhone 12/13、基础库 3.1.5，脚本 `/tmp/wxauto/s0fixed.js` + 截图量像素）**
- scroll-view 里的 fixed 底部栏（`left / right / bottom: 0; height: 50px`）：`(0, 794) 390×50`；`scrollTo(0, 500)` 之后卡片上移 500，栏一个像素不动——**两边都写、宽自适应 = 视口宽（拉伸），位置对着视口的边**。
- 300 高的 scroll-view 里的 fixed `height: 100%` = **844**（视口高，不是 scroll-view 的高）；`right: 10px; bottom: 70px` 的 40×40 → `(340, 734)`。
- 叠放：fixed 盖在比它早声明的内容之上，也盖在**更晚声明的非定位内容**之上（截图里重叠处是 fixed 的颜色）。截图顶上那一大块黑是模拟器的刘海，不是页面里的东西。

**落地**（核心一行没动，全在 wcmp 层和 loader 里）
- **解析**：`HM_CSS_POSITION_FIXED`；`_InFlow` 对它也为假（不进流，也不进滚动容器的内容高度）。
- **布局**：`hm_css_layout` 把视口尺寸放进 ctx 的一份拷贝；`_Layout` 里 absolute 和 fixed 共用 `_LayoutPositioned()`，只是包含块不同（父内容盒 / 视口）：`_Intrinsic` 对着包含块算尺寸；两边都写了且尺寸自适应 → 拉伸；`x = left`，没有 left 用 `包含块宽 − w − right`，都没有 = 0（y 同理）。**fixed 的 `m_dX / m_dY` 就是视口坐标**。视口未知（ctx 里是 −1）→ 按 absolute 的老规矩。
- **写矩形**：`_CssApplyTree` 多两个参数（视口原点，有参照矩形时不是 0）；fixed 节点的原点 = 视口原点，子树从它自己的内容原点接着算——祖先的偏移和滚动位移都到不了它。
- **引擎树**：`hm_loader_keelobj::load( hm_manifest_wcmp* )` 每次对账都算「想要的父节点」（`_WantedKeelObjParent`：fixed → 页面根，否则文档里最近的带盒子的祖先），和 `getParent()` 不同才 `setParent`；这一趟有东西新挂到页面根下（fixed 的，或任何直接挂在根下的新孩子）就把 fixed 的按文档序摘下再挂回根的末尾——`setParent` 不会把已经在底下的孩子挪到末尾。于是 fixed **画在所有非定位内容之上**，也不在 scroll-view / `overflow: hidden` 祖先的裁剪里（2026-12-27 起每个 keelobj 的子列表按 css 绘制序对账，`_StackKeelObjs`，§9.6）。可见性照旧按文档树算（`hm_wcmp_node_shown`）；窗口消息不沿 keelobj 树走，关机按 id 升序，所以这样挂是安全的。
- **命中**（2026-12-27 起统一走 `hm_wcmp_stacked_kids` 的逆序，fixed 在页根的列表里，§9.6）：`hm_wcmp_hit_test` 先按节点表逆序找显示着的 fixed 节点，各自不带裁剪地测它的子树（`ppUnclipped` 用局部的，没命中就丢掉——否则底下的目标会被当成「滚出去了」而截断）；没命中再走原来的遍历（跳过 fixed 的孩子）。画在上面的先被点到。

**门禁**：`fixedcase`（纯计算：解析；scroll-view 里的底部栏 `(0, 617, 375, 50)`、两种写法的全屏遮罩、`right / bottom`、`left / top: 50%`、偏移全不写、`height: 100%` = 视口高、absolute 照旧；内容高度只算卡片；带着滚动位置重排结果不变）。`fixedtest` 页（`run_regression.cmd` 多一条路径）：栏和角标写在 scroll-view **里面**、scroll-view 的底边在它们上面——矩形对着视口，像素在 scroll-view 的盒子外面也画得出来；滚轮滚卡片它们不动；点栏报 `onBar`、不报压在它底下的 `onUnder`；更晚声明的 `absolute` 兄弟盖不住它；窗口拉窄栏跟着变宽。Debug 门禁变体全路径（重挂父节点会碰 `Register` / `_pushbackSubObj` 的断言）。`wcmp_fixedtest.png` 供目视；桌面上双击 `tools\show_wcmp_fixed.cmd` 看这一页（滚卡片、点蓝栏、拖宽窗口）——用户 2026-12-13 在桌面上验过，三项都照描述。

**和浏览器差着的两处（记延后）**：更晚声明的 `absolute` 兄弟在浏览器里会盖住 fixed，这里 fixed 恒在上（~~`z-index` 延后~~ **2026-12-27 做了，§9.6**：根上的后声明 absolute 盖住 fixed 了；容器里的 absolute 仍留在容器内，记延后）；从 fixed 改回 static 的节点会落在它文档父节点的末尾（仍记延后）。

**没做 / 没测**：`z-index`；`transform`——lllclient 的居中弹窗靠 `translate(-50%, -50%)`，现在 `left: 50%` 的弹窗左上角钉在屏幕中心，是下一个最明显的缺口；偏移全 auto 时的「静态位置」（现在 = 视口左上）；`position: sticky`；滚轮落在 scroll-view 里的 fixed 栏上时该滚谁（现在照旧滚那个 scroll-view，浏览器按包含块来，没测）；`hm_keelobj_dump_tree` 里 fixed 节点的 `parentId` 是页面根（画树的形状，不是文档树的）。


### 8.5 ④-2c 落地的样子：rpx 取整（2026-12-13，设计获用户批准）

**起因**：rpx 换算一直是 `数值 × 视口宽 / 750` 不取整，微信是整像素向下取整。差别只在 `1rpx` 细线上看得见（lllclient 17 处）：以前是 0.5 逻辑 px，画成 0.75 个设备像素、发虚。

**依据（基础库源码 + 开发者工具实测：模拟器 iPhone 12/13、基础库 3.1.5，脚本 `/tmp/wxauto/s0rpx.js`）**
- 规则：`t = floor( 数值 × 窗口宽 / 750 + 1e-4 )`；负数先取绝对值、再还原符号。
- **逐项取整**：`calc(7rpx + 7rpx)` = 6px（3 + 3），不是 7；`calc(0rpx + 16rpx)` = 8px。
- **`0rpx` 就是 0**（`height`、`padding`、`border-width` 都量过）。从源码读出来像「默认也当 1px，开了 `fixZeroRpx` 才是 0」——实测不是，以实测为准。
- **不足 1px 的非零值**：模拟器里 `1rpx` = **1px**（`2rpx`、`3rpx` 也是 1px）。基础库源码里 0.5px 那一支只认 `platform === "ios"`，而开发者工具里 platform 是 `devtools` → 真机 iPhone 上是 0.5px（**只有源码依据，没在真机上量**），其余都是 1px。
- 其余和 floor 对得上：7rpx→3、28→14、33→17、100→52、750→390；`margin-top: -2rpx` = −1px。

**落地**
- `hm_wxss_ctx::Rpx( v )`：`floor( |v| × 视口宽 / 750 + 1e-4 )`；算出来是 0 而 v 不是 0 → `m_dRpxMin`；符号还原。`hm_wxss_parse_len` 的 rpx 分支调它；`calc()` 本来就逐项解析，自然逐项取整。`vw` / `vh` / `%` / `env()` 不取整（微信不取）。
- `hm_wcmp_device::m_dPixelRatio`（JSON 的 `pixelRatio`；桌面默认 1，手机平台没给按 2）+ `RpxMin()`：`platform == "ios"` 且像素比不是 1 → 0.5，否则 1。`hm_wcmp_doc` 建样式 ctx 时填进去；纯计算入口（`hm_wxss_compute( sheet, root, W, H )`）保持 1。
- 计划里原想按机型名判「像 iPhone」，S0 否掉了：只按平台判。

**门禁**：`rpxcase`（纯计算：375 宽下 33rpx = 16、7rpx = 3、2rpx / 3rpx = 1、750rpx = 375、0rpx = 0、−33rpx = −16、`calc(7rpx + 7rpx)` = 6、`calc(0rpx + 16rpx)` = 8、`50vw` / `100vh` / `50%` 不取整；390 宽下是开发者工具里量的那组数；最小值给 0.5 时 `1rpx` = 0.5 而 `0rpx` 仍是 0）；`docviewport` 补一条（ios 档 0.5，devtools / android / 桌面 1）。既有的断言只改了三处期望值（390 宽下 `28rpx`、`7rpx`、`160rpx` 的取整），以及 500 宽那一组公式改成「盒子 = 各个取整后的部分之和」——**取整之后，「整块 rpx 取整」和「各部分分别取整再相加」会差 1px，门禁公式要按盒子真正的组成写**。主回归的 `csslayoutcase`（四个视口的布局公式）同样全部重写成「各个取整后的部分之和」，108 条不变；重写时补上了一种以前不会出现的情况——取整之后图片（150rpx）可能比信息栏高，卡片随之变高、信息栏被拉伸、三行按 `space-between` 摊开（引擎本来就是这么算的）。门禁数字见分步表。

**没做 / 没测**：真机 iPhone 的 0.5px（只有源码依据）；组件属性里的 rpx（`<progress radius>`、`<icon size>`，现在就不换算）；`convertRpxToVw`；半像素细线画出来像不像微信（现在 GDI+ 抗锯齿画 0.75 个设备像素，目视对比后再说）。

### 8.6 SVG 背景图（2026-12-19，插在 ④-3 之前；设计获用户批准）

**起因**：lllclient 的图标全是 WXSS 里的内联 SVG——`background-image: url("data:image/svg+xml,%3Csvg ... %3E")`，34 处 / 8 个 wxss（tab-bar 9、community 10、mine 7、navigation-bar 3、index 2、parking / complete-profile / about 各 1）。引擎的背景图只认磁盘文件（`hm_wcmp_pic_id` 对不存在的路径返回 0），一个都画不出来；Windows 也没有内置的 SVG 光栅器。「目标宽高」从哪来：这些图标全靠 `background-size: contain | 60% | 100%` + `background-position: center` + `no-repeat` 定位，而解析器把这三个属性「静默接受」。顺带发现 `url()` 的引号从来没剥（带引号的**文件**路径也画不出来）。

**依据（开发者工具实测：模拟器 iPhone 12/13、基础库 3.1.5，脚本 `/tmp/wxauto/s0svg.js` + `s0svgpx.py`，试样页 `/tmp/wxtap/pages/s0svg`）**
- **只有 viewBox、没有 width/height 的 SVG，`background-size: auto`（默认）放进 100×100 → 铺满 100×100**（Chromium：无固有尺寸、有比例 → 按 `contain`）；放进 60×40 + center → 40×40 在 (10,0)。带 `width='24' height='24'` 的同一 SVG → 24×24 在 (0,0)。
- `60%` + center 放 60×40 → 36×36 在 (12,2)；contain + center 放 60×24 → 24×24 在 (18,0)；cover → 铺满。
- `repeat`、`background-size: 20px 20px`、`background-position: -10px -5px` 放 70×50：瓦片原点 x = −10, 10, 30, 50；y = −5, 15, 35——负位置不做相位对齐，`x0 + k × tw` 成立。
- **`<image src="data:image/svg+xml,...">` 微信根本不画**（默认 mode / aspectFit / scaleToFill 三种都空白、不报 error）；同一 `<image>` 换 base64 的 PNG data URI 就画了（默认拉伸）。
- 截图的坐标：页面用默认导航栏时 y = ( 页面 y + 91 ) × 1.641（91 = screenHeight − windowHeight，`offset()` 从导航栏下方算起）。

**落地**
- **第三方**：`hmskin/dependence/nanosvg/`（memononen/nanosvg `239e102`，zlib，未改动；`README.hmskin.txt` 记来源）。引擎只经 `wcmp/hm_svg_raster.*` 用它（唯一含 nanosvg 的 TU）：`hm_svg_parse`（不透明句柄）/ `hm_svg_free` / `hm_svg_intrinsic_size`（宽高 + 「width/height 是否显式写了」）/ `hm_svg_rasterize`（句柄 + 目标宽高 → 直通 alpha 的 RGBA，等比居中）。换库只改这个文件。
- **资源**：`hm_rs_rawres_svg : public hm_rs_rawres_pic`（语义不同 → 独立类；继承是为了整条按基类指针写的绘制链一行不改）。基类加三处：不预加载的 protected 构造、`fetchSize` 改 virtual、`prepare( w, h )`（基类恒 false）/ `hasIntrinsicSize()`（基类恒 true）。svg 类：构造持一份引用（和基类的 `getGPImage()` 对称，析构才能走到 `doFinalRelase`）、懒解析、按 (w,h) 缓存位图（上限 4 张，超出先清空；`_Raster` 同时拥有 RGBA 缓冲和包着它的 `Gdiplus::Bitmap`，一起删；**字节序 R G B A → B G R A**，第一版画出来是蓝的）、`doFinalRelase` 丢位图（每次重填 unload / load，缓存只活一代，拉伸不累积，不需要 `_PrunePics`）。工厂 `createObj<hm_rs_rawres_svg, const std::string&>`。
- **链路**：`hm_wcmp_ids.*` 加 `HM_WCMP_RAWID_SVG_BASE (0x04000000)`、`hm_wcmp_data_uri( url, &utf8 )`（NONE / SVG / UNSUPPORTED：base64 或别的 mime；`%XX`、`;charset=`、尾部 `%0A`、引号、`+` 字面）、`hm_wcmp_svg_id`（文本的 24 位 FNV-1a）。`hm_wcmp_runtime.cpp`：`_PicIdOf` 一个 helper（data URI → 解码 + svg id；否则 `resolvePath` + `hm_wcmp_pic_id`），`_CreatePic` 按类型建 svg / 文件资源，`_PushSurface` 的背景图和 `<image>` 都走它（`<image>` 不认 svg → id 0 = 不画，照微信）；`hm_wcmp_bgfit_of( style )` → showobj 的 `m_bgfit` → `hm_rs_uires_pic::setBgFit`。
- **样式**：`hm_css_style` 加 `m_eBgSize / m_bgSize[2] / m_bgPos[2] / m_eBgRepeat`；`hm_wxss_apply_declaration` 三条分支（关键字折成百分比、1~2 值、`round` / 4 值 position 进诊断）；`background` 简写按 CSS 重置这三项和图片（以前 `background: url(x) no-repeat` 会把 `x) no-repeat` 当路径；`background: 颜色` 也不清图片）。`_UrlPayload` 剥 `url(` / `)` 和配对引号：**带引号的 url 里允许空格**（SVG data URL 的 `viewBox='0 0 24 24'` 有），不带引号的不许（简写里 url 后面还跟着东西）。
- **绘制**：`hm_bg_fit`（挨着 `hm_box_radius`：STRETCH / AUTO / CONTAIN / COVER / LENGTHS、百分比或逻辑 px、TILE / NO / X / Y）+ `hm_rs_uires_pic::_showBackground`：固有尺寸 × 比例 → `auto`（只有 viewBox 的 svg 按 contain）→ 长度 / 百分比、另一轴 auto 按比例 → contain 取 min、cover 取 max → 瓦片取整到整设备像素 → 位置 = `round(( 画布 − 瓦片 ) × p% )` 或 `round( px × 比例 )` → 平铺循环（每块 `IntersectRect`，源矩形 = 裁掉的量；svg 的位图 == 瓦片 → **1:1**，PNG 由 drawtool 缩放）→ 圆角：单块盖满画布走圆角重载（抗锯齿边），否则 `SaveDC` + 圆角区域裁剪（1 位边缘，和 §8.2 同口径）。**默认变了**：wcmp 背景图从「拉伸铺满」变成 CSS 的 `auto` + `repeat`（PNG 的像素当 CSS px）；JSON 皮肤和 `<image>` 仍是拉伸。

**门禁**：`svgcase`（纯计算：data URL 解码、svg id、光栅像素——10×10 红方块 → 20×20 中心 255,0,0,255、`white`、2px 描边 ×2 → 4 设备 px、圆角 alpha 0、坏输入 / 0 尺寸——三个属性的解析与诊断、`hm_wcmp_bgfit_of` 的映射）每条路径 +9；`svgtest` 页（`pages/svgtest/`：27px contain / center、60×24 居中、60%、100%、auto（只有 viewBox → contain）、rpx 盒、带引号的文件 url、PNG auto 裁切、PNG 20px 平铺相位、PNG contain、`background-size: 0`、`<image src=svg>` 不画、圆角盒、**lllclient 真实的 tab-bar 图标**（灰 / 绿两种描边各画各的颜色）、窄窗口后 rpx 盒重光栅；`wcmp_svgtest.png`）。Release 108 + 131 + 101 + 87 + 91 + 86 + 96 + 126 + 126 + `--show 2`，Debug 变体九条路径干净。双击 `tools\show_wcmp_svg.cmd` 看这一页；`tools\show_wcmp_parking_empty.cmd` 开空列表的车位页（`--sample <file>` 让预览用另一份数据）——空状态的 `.empty-logo` 第一次画出来，只是没有 svg 里要的投影。

**没做 / 没测**（延后清单「SVG 背景图」）：`mask` / `-webkit-mask`（navigation-bar 的返回箭头，2 处）；SVG 的 `<filter>` / feDropShadow（3 个 logo 没有投影）；base64 的 data URI；远程 `https://` 背景图（4 处雪碧图）；`background-position-x/y`、4 值 position、`background` 简写带 `center/contain`；`round` / `space` 平铺；`background-clip` / `origin`；多层背景；元素自身的 `opacity`（`.loc-icon` 的 0.4，归 transform + opacity 那步）；`<image>` 带内边距时的内容盒；letterbox 瓦片的抗锯齿圆角裁剪；分数尺寸与微信逐像素对比（按整设备像素取整，偏差 ≤ 0.5px）。

### 8.7 ④-3 落地的样子：custom-tab-bar（2026-12-19；设计获用户批准，宿主 API 的形状由用户选）

**起因**：lllclient 的 `app.json` 写了 `"tabBar": {"custom": true, "list": [parking, market, community, mine]}`，四个 tab 页底部那条栏是开发者写的组件 `custom-tab-bar/index`（wxml 5 项写死：车位 / 集市 / 发布 / 浮生 / 我的；wxss 做成 `position: fixed` 的 50px 底栏 + `padding-bottom: env(safe-area-inset-bottom)`）。微信的规则（官方文档 + 基础库 3.1.5 源码）：**每个 tab 页各有一个实例**，由框架按 app.json 自动实例化（不经页面的 usingComponents；基础库里的实例标签叫 `tab-bar`，是独立上下文）；页面的 `onShow` 通过 `this.getTabBar().setData({ selected })` 交选中态——parking→0、market→1、community→**3**、mine→**4**（发布钮占第 2 位，是视觉位次，引擎推不出来）；非 tab 页 `getTabBar()` 返回 null。

**用户的三条决定**：① **不做 `hm_wmp_custom_tab_bar`**——它是开发者书写的普通自定义组件、渲染在页面里，引擎没有要自己画 / 自己响应的部分；自定义组件 = 模板展开不是 WMP 类（③-5 的规则，navigation-bar 也是脚本替身）。做类只有空壳别名 / 引擎画死样子 / 只为宿主拿对象三种形态，都不划算（若将来要宿主接口和微信同形——`getTabBar()` 返回实例再 `setData`——做一个通用的「组件实例类」才说得通）。② 宿主 API 用 **`hm_page_set_tab_bar_data( root, json )`**（和 `getTabBar().setData( json )` 同义：JSON 对象按 setData 的方式合并；connect 之前调进首帧；不调 → `selected` 未定义、没有选中项）。③ 切页本身（`wx.switchTab` / `navigateTo` / `showActionSheet`）是宿主的事，引擎只报页面事件。

**依据（开发者工具实测：iPhone 12/13、基础库 3.1.5，脚本 `/tmp/wxauto/s0tabq.js`）**
- **自动化够不着 tab bar**：`page.$('.tab-bar')` / `page.$('tab-bar')` 都是 null（独立上下文）；量它要走 `getCurrentPages()[0].getTabBar().createSelectorQuery()`。
- 页面坐标（页面视口 753 高）：`.tab-bar` = `(0, 668) 390×85` = `border-top` 1 + `height` 50 + `env(safe-area-inset-bottom)` 34（引擎不画边框 → 84 高，记录）；5 项各 78 宽（390 / 5）、50 高。
- **flex 把图标和发布钮压扁了**（项的内容盒 40 高 = 50 − padding 5×2）：`.tabbar_icon` 27×**21.5**（写了 27×27；27 + 2 + 文字 16.5 = 45.5 > 40，空 view 的 `min-height: auto` = 0 → 收缩）；`.special-btn` 48×**34.5**（写了 48×48，`margin-top: -15px`），比栏的上沿高 9（溢出可见，截图里是个椭圆顶出上沿）；`.tabbar_text` 24×16.5。
- dataset（`e.currentTarget.dataset`）：项 0 `{index:0, path:"/pages/parking/parking"}`、项 1 / 3 / 4 同形，发布项 `{}`。
- 没量：点栏的空白是否无事件——自动化没有元素句柄，按构造记（栏的根 view 没有监听；tab bar 是独立上下文，页面在它底下的部分收不到）。

**落地**
- **读 app.json**：`hm_wxml_load_page` 找到工程根后 `_ReadTabBar`（照 `_ReadIsolation` 的写法：`_ReadFile` + `Json::Reader`）：`tabBar.custom == true` 且 `list[]` 里有 `pagePath` 等于这页 → `hm_wxml_page::m_bTabBar`。路径两边规范化（`\`→`/`、ASCII 小写、去掉开头的 `/`），页面文件路径以 `<pagePath>.wxml` 结尾且前面是 `/` 或开头——门禁里的 `wcmp\pages\parking\parking.wxml` 也对。app.json 别的都不读，list 不存（B11 仍开着）。
- **注册**：`_LoadComponents` 每条目的那段抽成 `_RegisterComponent( tag, basePath, … )`；tab 页用它把 `<root>/custom-tab-bar/index` 按合成标签 **`"tab-bar"`** 注册（和 usingComponents 的组件同一条路：作用域、隔离、wxml 进 ctx、wxss 进 cascade、嵌套 usingComponents）；wxml 缺 → `OutputDebugString` + 不算 tab 页。
- **实例化**：新导出 `hm_wxml_spawn( tag, parent, ctx, scope, shared )`——查 ctx、调 `_SpawnComponent`（空属性 / 空 slot、自闭合），宿主成为 parent 的最后一个子节点；不用第二次 `hm_wxml_parse`（它会对整棵树再跑一遍无数据的 bind）。`hm_wcmp_doc::load` 解析完页面后：tab 页 → `hm_wxml_spawn( "tab-bar", m_pRoot, … )`，宿主标 `HM_WCMP_STANDIN_TAB_BAR`；之后 `_AssignStaticIds` 给栏的节点编号、`bind()` 绑它。宿主 = 流末尾一个 0 高的 static 盒子（`.tab-bar` 是 fixed，走 ④-2b 的路挂到页面根末尾、画在最上、命中先测）。
- **数据**：`hm_wcmp_doc::m_tabBarData`（对象）+ `setTabBarData`（`_MergeData`，从 `setData` 抽出：`hm_js_path_set` 逐键合并）；`_BindCtx::m_pTabBar` + `_StandInFrame( standIn, ctx )`——`_BindNode` 把替身帧压在 props 之上（navigation-bar 的来自设备，tab bar 的来自宿主，同一个位置）；`hm_wcmp_bind_tree` 留 NULL。空对象帧惰性 → 宿主不交就没有选中项。
- **宿主 API**：`hm_page_set_tab_bar_data( root, json )`，照 `hm_page_set_device`：`setTabBarData` → `requestRender()`（没连窗口立刻渲染进首帧；连了投递 `HMWM_PAGE_RENDER`）。
- **顺带改正两处 flex**（实测 50px 的栏装着内容更高的项才暴露；`cssmincase` 等旧断言照旧）：① 容器的交叉轴尺寸确定时（`height: 50px`），行就是它，不再被子项的内容撑大——css 的自动最小尺寸只管主轴；② flex 容器里子项的自动最小尺寸按 css 取「忽略自己主轴尺寸的内容尺寸」（`_Intrinsic( …, bIgnoreMain )`：空 view = 0，只有内边距；容器 = 子项的），收缩循环算外尺寸（含 margin，和第一笔 sum 一致）——27px 的图标压成 21.2（微信 21.5，差的 0.3 是行高 normal 的已知差）、48px 的发布钮压成 34.2（微信 34.5）。块容器里的子项照旧不收缩（指定尺寸即最小值），`<image>` / `<input>` / `<textarea>` 保留自己的尺寸。

**门禁**：`tabtest` 页（必须是 tab 页：加进资产 app.json 的 `pages` 和 `tabBar.list`）两条路径（桌面 + `--device-first ios`）：宿主是页面根的最后一个子节点且标了替身、根是 fixed；栏 = `(0, H−50) W×50`，ios `+34`；页面内容止于栏之上；5 项各 W/5；图标 27 宽、压到 21.5、居中、项顶下 5px；发布钮 48 宽、压到 34.5、顶出 10px、绿；connect 之前交的 `selected: 1` 进首帧（图标[1] 绿、其余灰）；连上之后 `{"selected":3}` 投递（泵之前像素不变、之后变）、坏载荷 `[1]` 拒绝且不变；点项报 `switchTab` + `{"index":3,"path":"/pages/community/community"}`（`m_mapAttrs` 是 std::map → 按属性名序）、发布钮 `goToPublish` + `{}`、点项里的文字冒泡到项的 `switchTab`；ios 的安全区内衬点了没有事件；`wcmp_tabtest.png`。btntest 页断言「非 tab 页没有栏」；parking 页（现在是 tab 页）多一条栏的矩形（桌面 / ios / android 各按 env），`pagedevice` 的 ios 多一条；**parking 的「空白处无事件」那一击挪到导航栏标题**（原来在底边上方 20px，现在是栏的第 0 项）。预览宿主：开页时交 `selected: 0`，收到 `switchTab` 就把点的项交回去（演示 API；切页是宿主的事）。Release 108 + 132 + 102 + 87 + 91 + 86 + 96 + 90 + 92 + 127 + 127 + `--show 2`；Debug 变体十一条路径干净。双击 `tools\show_wcmp_tab.cmd` 看这一页。

**没做 / 没测**（延后清单「custom-tab-bar」）：原生 tabBar（`custom: false`，客户端画的、样子来自 app.json——真要做就是一个引擎自己的 `hm_wmp_tab_bar` 类）；`wx.switchTab` / `navigateTo` / `showActionSheet` / `showToast`（页面栈与能力层是宿主的）；`border-top`（边框没做，栏矮 1px）和 `box-shadow`；`app.globalData` / `attached()` 给的初值（引擎不跑脚本：宿主不交就没有选中项）；`getTabBar()` 同形的组件实例类；把 `tabBar.list` 交给宿主（B11）；`wx.setTabBarItem / Style / Badge`；Skyline 的 `pointer-events` 说明；栏的空白处点击无事件只有构造依据。

### 8.8 transform: translate + 不画 / 不命中的三个开关（2026-12-19；范围由用户定）

**起因**：lllclient 六页的弹窗（settings / edit-profile / complete-profile / market-publish / parking-publish / index）是 `position: fixed; left: 50%; top: 50%; transform: translate(-50%, -50%)` 居中的，开关靠 `wx:if`（引擎已经能藏）。`transform` 被「静默接受」但不算 → 弹窗的左上角钉在屏幕中心。`.show` 态是 `translate(-50%, -50%) scale(1)`；`scale(0.9)` / `opacity: 0` 只在 base 态（永不渲染）和 `@keyframes` 里——所以**静态上缺的只有 translate**。更正一条 2026-12-13 的旧说法：那时说「`opacity: 0` 藏弹窗 25 处、弹窗恒可见」，数错了（把 keyframes 里的也算进去了），弹窗其实是 `wx:if` 开关的。

**用户定的范围**：只做静态 `translate( x [, y] )` / `translateX` / `translateY` + 三个开关——`opacity: 0`（不画、布局照留、**仍可点**，css 如此）、`visibility: hidden`（不画、不命中）、`pointer-events: none`（不命中、照画）。`scale` / `rotate` / `skew`、`0 < opacity < 1`（都要子树离屏合成——引擎现在一处 alpha 混合都没有）、动画、`transform-origin`（translate 用不着）留到后面。**不是加布局类**：transform 不参与布局；引擎里布局→像素只有一个咽喉 `_CssApplyTree`，偏移在那里折进去，画 / 命中 / 查询 / 输入焦点矩形全部自动跟上。

**依据（开发者工具实测：iPhone 12/13、基础库 3.1.5，试样页 `/tmp/wxtap/pages/s0xform`，脚本 `/tmp/wxauto/s0xform.js`）**
- fixed 200×100 `left/top: 50%` + `translate(-50%, -50%)` → `(95, 326.5)`（390×753 视口居中）；加 `padding: 20px; box-sizing: content-box` → 240×140 在 `(75, 306.5)` → **% 的基准是边框盒**。
- 流内 `translate(10px, 20px)`：盒子挪了，**下一个兄弟不挪**（容器高不变）；嵌套 `translateX(10px)` > `translateY(5px)` → 子元素 (+10, +5) = 累加。
- `opacity: 0`：矩形照样报，像素是底下的颜色；`.on { opacity: 1 }` 经 `setData` 后像素变色。`visibility: hidden`：矩形照样报，不画。`pointer-events: none` 的遮罩照画。
- **合成 tap 不经命中测试**（automator 直接派发给元素）：对 opacity 0 / hidden / 遮罩调 `el.tap()` 都触发了各自的 bindtap——不是命中语义的证据。命中按 css（WebView = Chromium）：`opacity: 0` 可点、`visibility: hidden` 不可、`pointer-events: none` 穿透。记「按 css，未实测」。

**落地**
- **解析**：`hm_css_transform`（`hm_css_len m_x, m_y`，auto = 没写，`%` 是自己边框盒的；`m_bUnsupported`）+ `HM_CSS_VISIBILITY` + `m_bNoPointerEvents` 进 `hm_css_style`。`_ParseTransform` 扫顶层 `name( ... )` 函数：translate 的分量走 `hm_wxss_parse_len`（缺的 y = 0；`translateX` / `translateY` 只收一个）；**translate 之后的函数**（`scale(1)`）→ 忽略，诊断里记一行；**之前的**（rotate / skew / matrix 会转转向量）、第二个 translate、坏参数 → `m_bUnsupported`，整条不生效（skipped）。`calc()` 里没有 % → `translate(calc(50% - 10px))` 进 skipped。`visibility: visible | hidden`、`pointer-events: none | auto`（其余 skipped）。
- **矩形**：`_CssApplyTree` 加 `dblShiftX / dblShiftY`（默认 0）：本节点的 translate 在这里解析（% × `m_dW/m_dH`），四个边和子孙的都加——累加传下去；`<block>` 透传；fixed 节点原点换成视口、shift 保留（祖先的 translate 让作者看到的东西整体挪）；`decoderLayout()` 和 `applyScroll()` 都从根开始 → 不用存状态；页面根自己的 translate 进 `rcRoot`。
- **不画 / 不命中**：`hm_css_node::m_bNoPaint` / `m_bNoHit`（`m_bHidden` 只管 wx:if / hidden 属性——布局会塌，不能复用）。`_DeriveVisuals` 在 `_RunBind` 的级联之后走一遍：`NoPaint = 祖先的 || visibility hidden || opacity 0`；`NoHit = 祖先的 || visibility hidden || pointer-events none`（opacity 0 仍可点）。loader：`setVisible( shown && !NoPaint )`——keelobj 不可见则子树一起不画；`_HitTest` 自测处跳过 NoHit（子树照样走进去，底下的元素拿到点击）；fixed 那一趟跳过 NoHit 的。查询只看 `m_bHidden` → 不可见 / 不命中的节点照样查得到，矩形含 translate；输入焦点矩形、滚动失效自然跟上。

**门禁**：`xformcase`（纯计算：translate 的五种写法 + rpx + none；`scale(1)` 在后 → translate 保留 + 一条诊断；rotate 在前 / 两个 translate / 坏值 → 不生效 + skipped；`visibility` / `pointer-events` 的值；默认；继承——hidden 的子树 NoPaint + NoHit、`pointer-events: none` 的子树只 NoHit、`opacity: 0` 的子树只 NoPaint）每条路径 +5；`xformtest` 页（居中弹窗 + 按钮、流内 translate + 对照、嵌套、opacity 0 可点 → `.on` 后画出、hidden 不画不点、`pointer-events: none` 遮罩把点击让给底下的、窄窗口后弹窗仍居中；`wcmp_xformtest.png`）。Release 108 + 138 + 107 + 92 + 96 + 91 + 101 + 95 + 97 + 93 + 133 + 133 + `--show 2`（含同日补的输入框居中两条）；Debug 变体十三条路径干净。双击 `tools\show_wcmp_xform.cmd` 看这一页。

**没做 / 没测**（延后清单「transform」）：`scale` / `rotate` / `skew` / `matrix`；`0 < opacity < 1`；`transition` / `@keyframes`；`transform-origin`；hidden 祖先下的 `visibility: visible`、none 祖先下的 `pointer-events: auto`（引擎按子树算）；被转换祖先里的 fixed（css：祖先成为包含块，`left: 50%` 仍按视口算）；`translate(calc(50% - 10px))`；hidden 祖先里输入框的焦点；`z-index`；真实命中（opacity 0 可点等）只有 css 依据。

## 9. 路线图（2026-12-20 与用户商定：页面驱动、能力穿插）

**立场（用户定）**：`box-shadow` 维持不做（DESIGN.md）；`<picker-view>` 由宿主弹系统选择器，引擎只画外观 + 报事件；`<wxs>`（lllclient 只有 `joinLocation` / `formatDate` 两个格式化函数）由宿主预格式化数据；动画 / scale-rotate / mask / iconfont 继续后置，用到时再议。

**普查（lllclient 19 页 / 33 个 wxss，2026-12-20）——引擎不会的，按用到它的文件数排**：`<image mode>`（aspectFill 15 / aspectFit 5 / widthFix 3）、`border`（24）、`::before/::after`（18，多为 iconfont；iconfont 本身只 12 处）、`gap`（16）/ `flex-wrap`（5）、`z-index`（13）、`-webkit-line-clamp`（10，依赖多行文字）、`rgba()` 的 alpha 被丢掉（多数页：遮罩画成纯黑——正确性 bug）、`:nth-child`（9）/ 属性选择器（8）/ `>`（1）、`linear-gradient`（6）、斜体 / letter-spacing / text-decoration / vertical-align（2~5）、`display: grid` / `sticky` / `writing-mode`（各 1）；**多行文字换行**（agreement / feedback / community / about 的硬前提）；`<textarea>`（3）、`<swiper>`（2）、`<switch>`（1）、下拉刷新（4）、`<canvas>`（1）。按页的缺口密度：agreement / privacy ≈ 0 → logs → mine → my-parking / my-favorite / my-market → market → settings / feedback / verify / about → complete-profile / edit-profile / index → 两个详情页 → community → 两个发布表单。

**顺序（每步照固定流程：plan mode → S0 开发者工具实测 → 实现 → 门禁 → 用户验收 → 提交）**：
1. **rgba 的 alpha**（正确性）：颜色管线带 alpha（COLORREF → ARGB），GDI+ 直接画半透明色；子树 `opacity` 另立（大件）。
2. **`<image mode>`**：复用背景图的 `hm_bg_fit`（aspectFill = cover、aspectFit = contain、widthFix = 高按宽比）。
3. **接 mine 页**：带出 `border`（描边 + 配圆角的抗锯齿环）、`linear-gradient`、`:nth-child`。
4. ~~**`gap` + `flex-wrap`**、属性选择器 / `>` 子选择器、斜体~~（**2026-12-26 做了，§9.4**；letter-spacing 推到 ⑦、text-decoration 记延后）。
5. **接三个列表页**（my-parking / my-favorite / my-market，复用停车卡片）→ **接 market**（第二个 tab 页；wxs 由宿主预格式化，line-clamp 处先单行省略）。
6. ~~**z-index**（定位元素的层叠：弹窗 / 遮罩）→ 接 about / settings / verify / complete-profile / edit-profile / index~~（**2026-12-27 做了，§9.6**；页面栈 / `hm_page_close` 用户定不做）。
7. **多行文字**（行盒、中英文断行、逐行对齐）+ `-webkit-line-clamp` → 接 agreement / feedback；`<textarea>`（宿主多行编辑）→ 两个发布表单（`<switch>` 引擎做）。
8. **`<swiper>`** → 两个详情页。
9. **community**（最大的一页）：下拉刷新、sticky、canvas（宿主）。
10. **穿插的工程 / 宿主侧**：~~预览宿主拆成独立工程~~（**2026-12-20 做了教学工程 `demo_wcmp/`**，见 §10）、~~页面栈约定~~（**tab 页常驻 + `hm_page_show` 做了，见 §10**；非 tab 页的 navigateTo / back 栈仍待做）、`tabBar.list` 查询、PC 微信实测、Android 机型、默认导航栏、分数步进、行高 normal。

### 9.1 ① 颜色带 alpha（2026-12-20；路线图第一步）

**起因**：`_ParseColor` 接受 `rgba()` 却丢掉 alpha，`transparent` 落进命名色表成了不透明黑——`rgba(0,0,0,.5)` 的弹窗遮罩画成纯黑（lllclient 用了 15 次）、`rgba(0,0,0,.05)` 的卡片底画成纯黑（14 次）。颜色从解析到原资源都是 `COLORREF`（没有 alpha）。

**S0（开发者工具 3.1.5 实测，试样页 `/tmp/wxtap/pages/s0alpha`，重启后 /tmp 会丢；透明度用通道比值算）**：
- 叠色 = sRGB 逐通道 SourceOver：`rgba(0,0,0,.5)` 在白底 → 127、在红底 → 各通道 × 0.498；`#00000080` 结果相同（微信支持 8 位 hex）；文字 `rgba(255,0,0,.5)` 逐像素混；`color: transparent` 0 墨迹。
- **按钮默认按下态**：默认按钮在红页上按下 → 底色 248 → 222（10% 黑叠在按钮自己的样子上，**不是** `rgba(0,0,0,.1)` 替换后红底透过来）；文字黑 → 89（`rgba(0,0,0,.6)` 叠在按下后的底色上）。
- **作者写了样式的按钮按下态 0 个像素变化**（同一轮里默认按钮变了作对照）：基础库的 `.button-hover` 规则与作者的类规则同特异性、页面样式表在后 → 作者的赢。引擎以前「作者没写 hover-class 就一律压暗」是偏差（车位页的绿色搜索钮按下会变暗，微信不会）。

**落地**：
- `hm_css_color { COLORREF m_clr; unsigned char m_a; }`（hm_wxss.h）：隐式转 `COLORREF`，不透明的世界照旧；比较是自由函数（成员版会让 `== RGB(..)` 二义）。`m_clrText / m_clrBackground` 换成它。
- `hm_wxss_parse_color( str, clr, pAlpha = NULL )`：rgba 第 4 项（0..1 或 `%`）、`#RRGGBBAA` / `#RGBA`、`transparent` → alpha；**坑**：`)` 不是第 4 个数的一部分（第一版 `0.5)` 解析失败退回 255）。
- id：不透明色照旧 `0x01000000 | clr`；带 alpha 的 = `0x06000000 | hash24( rgb, a )`；`hm_wcmp_color_id` 改成导出函数 + `hm_css_color` 重载（否则隐式转换进 `COLORREF` 版会把 alpha 静默丢掉——Plan 子代理指出）。`hm_rs_rawres_color::setAlpha()` 只改 GDI+ 色（`getCOLORREF()` / GDI 画刷不变，JSON 皮肤不受影响）。GDI+ 的 `SolidBrush( ARGB )` 本来就 SourceOver。
- 按钮状态（`_ComputeStates`）：`hm_wxss_rule::m_bBuiltin`（解析时来自内置样式表）+ `hm_css_style::m_bTextColorSet / m_bBgColorSet`（非内置规则声明了才置）→ 默认按下态只套在作者没声明的属性上：底色 10% 黑压扁在自己的样子上、文字 `rgba(0,0,0,.6)`（真透明，叠在按下后的底色上）；作者写了的保持不变。
- 其余：D2D 后端的文字画刷按 ARGB 做键（以前写死 alpha 1）；emoji 的画刷色带 alpha；`_PostInput` 找「输入框底下的颜色」时跳过半透明的底（宿主的编辑控件做不了 alpha）；`hm_page_input::m_clrBack` 仍是 COLORREF。
- 不在这一步：子树 `opacity`；`border-color` / `box-shadow` 的 rgba；抗锯齿圆角（`FillPath`）半透明时相邻边缘的背景渗色（延后清单）。

**门禁**：`colorcase`（纯计算：rgba / 8 位 hex / transparent / 百分比解析；层叠保留 alpha、继承带着 alpha；作者声明被记住；默认按下态 vs 作者写样式的按钮；id 基址）；`rdtest` 页加一组试样（rgba 盒子在白底 / 红底、`#00000080`、圆角 rgba、rgba 文字偏粉、transparent 文字无墨迹；默认按钮按下 223、写样式的按钮按下不变）→ `wcmp_rdtest.png`；`tools\show_wcmp_rd.cmd`（这个试样页一直没双击启动器，补上）。Release 门禁 108 + 148 + 112 + 97 + 105 + 96 + 106 + 100 + 102 + 98 + 98 + 143 + 143 + `--show` 全绿；Debug 变体十四条路径干净。btntest 的两条旧断言（写样式的按钮按下变暗）按实测改成「不变」，悬停的默认按下态改在一个无样式的 `.pbtn` 上量（#f8f8f8 → 223）。

**顺带修的（用户验收时看出：rdtest 的蓝色圆球左上边缘有锯齿、露下面的黄色）**：圆角背景图「一块瓦片盖满盒子 → 走抗锯齿的圆角重载」的判断写成了 `!bRepX && !bRepY`，而比盒子大的图（200×150 放进 60×60，`repeat` 默认）被判成多块平铺 → GDI 区域裁剪（不抗锯齿）→ 图片硬边、底色圆的抗锯齿边从外面露出来。spike 量过：GDI+ 的 `TextureBrush` + `FillPath` / 矩阵缩放本身就是抗锯齿的（291 个过渡像素，和 `SolidBrush` 相同），问题只在引擎选了区域裁剪那条路。现在按「可见部分是不是一块瓦片」判断（`nX1 <= left && …`），多块平铺被圆角切边仍是延后项（区域裁剪不抗锯齿，要离屏 + alpha 掩码）。门禁：`.bgimg` 的边缘 ≥ 20 个过渡蓝像素。

**没做 / 延后**：见上「不在这一步」。

### 9.2 ② `<image mode>`（2026-12-20）

**起因**：引擎画 `<image>` 一律拉伸（= 默认的 `scaleToFill`），`mode` 被忽略——lllclient 的 15 处 `aspectFill`（车位卡片照片、轮播、预览图）全是变形的，5 处 `aspectFit`、3 处 `widthFix` 也不对。微信的定义（`component/image.md`）：`aspectFit` 长边完全显示、`aspectFill` 短边完全显示长边截取、`widthFix` 宽度不变高度按原图比例、`heightFix` 反之、九个裁剪模式不缩放只显示那一块。

**S0（开发者工具 3.1.5，试样页 `/tmp/wxtap/pages/s0img`，图片纯 zlib 生成）**：`aspectFit` = contain 居中（300×60 盒子 → 80×60 两边露白）；`aspectFill` = cover 居中（300×225 裁中间 60），`mode="{{m}}"` 绑定同样生效；九个裁剪 = 图片**像素当逻辑 px、不缩放**，位置按模式（`top` 顶中、`left` 左中、`bottom right` 右下块）；`widthFix`：`width: 100` → 100×50、没写宽 → 320×160（默认 320 宽）、**在 `align-items: stretch` 的 flex 行里仍 50 高（不被拉伸）**；`heightFix`：`height: 40` → 80×40；图加载失败：`widthFix` → 100×**240**（比例算不出，高度留在默认 240），什么都不画。自动化坑：`page.$('.cls')` 对 `<image>` 返回 null，用 `page.$$('image')` 按 `attribute('class')` 对；`currentPage()` 是 app.json 的第一页；叠放的试样污染像素采样。

**落地**：
- `HM_CSS_IMG_MODE`（hm_wxss.h，14 个值）+ `hm_css_node::m_eImgMode`、`m_dImgW / m_dImgH`（图片固有尺寸，px；0 = 没有 / 不在磁盘上）。`hm_css_img_mode_of()` 是名字表；绑定在 `_BindNode` 里（`_AttrText`，绑定可求值，不认识的名字 = 默认）。
- **尺寸**：`hm_wcmp_sync_pics` 给 `<image>` 建图后 `fetchSize`（第一次 GDI+ 读，缓存在原资源里）写进节点——rawpic loader 在 WMP / keelobj 之前，初始加载和重渲染都是，布局时已就位。`_ApplyDefaults` 对 `widthFix` 不套 240 的高、`heightFix` 不套 320 的宽；`_Intrinsic` 的 `_IsLeaf` 分支：开着的那个边 = 另一边 × 比例，比例未知 → 组件默认（240 / 320）；`_CrossDefinite` 把「比例算出来的边」当确定值（flex 行里不被拉伸）。
- **画**：`hm_wcmp_imgfit_of( mode )` → showobj 的 `m_bgfit`（和背景图同一条绘制链，不改绘制代码）：`aspectFit` → contain、`aspectFill` → cover，都居中、不平铺；九个裁剪 → auto 尺寸 + 0/50/100% 位置；其余 → 拉伸（盒子已经是图片的比例）。**坑**：`hm_bg_fit` 的位置默认是 (0%, 0%)（css 背景的默认），`<image>` 的模式除了裁剪都要先置 50% 居中。圆角照旧。

**门禁**：`imgcase`（纯计算 ×2：名字表 / 绑定 / 未知名字；widthFix 100×50、320×160、stretch 行里仍 50、heightFix 80×40、没图 → 240）；`imgtest` 页（新路径）：三种缩放的象限颜色、三个裁剪、widthFix / heightFix 的盒子与像素、圆角 aspectFill 头像 → `wcmp_imgtest.png`；`tools\show_wcmp_img.cmd`。Release 门禁 108 + 150 + 114 + 99 + 107 + 98 + 108 + 102 + 104 + 100 + 100 + 99 + 145 + 145 + `--show` 全绿（15 条路径）；Debug 变体十五条路径干净。

**没做 / 延后**：`lazy-load`（本地文件即时加载）、`binderror`（没有加载失败的概念——文件不在就是空）、`show-menu-by-longpress`、webp 动图；`<image>` 的 svg 仍不画（微信实测）。

### 9.3 ③ 接 mine 页：`border`、`linear-gradient`、结构伪类（2026-12-20）

**起因**：lllclient 的 mine 页（tab 页，79 行 wxml）用到的三个基础缺口，全工程也都在用：`border`（24 个 wxss：`.user-card` 的 1rpx 淡绿描边 + 24rpx 圆角、`.menu-item` 的 1px 底线、`border: none`）、`linear-gradient`（8 处，头像环 `135deg` 三停）、`:last-child`（12 处，最后一项去底线）。引擎以前把 `border*` 当「知道但不支持」跳过，伪类让整条规则跳过。

**S0（开发者工具 3.1.5，mine 页原样拷进 `/tmp/wxtap/pages/mine`；390 宽，1rpx = 0.52）**——**两个坑先记**：① 测试工程的 `app.wxss` 曾被换成别的工程的 reset（`text, button… { box-sizing: border-box; padding: 0 }`），量出来的按钮 / 环全错；换回 lllclient 的 `app.wxss`（只有 `.container` + `picker-view-column`）后重量；② lllclient 的 app.json 写了 `"style": "v2"`，测试工程也要写上，否则按钮是老样子。
- 盒子：`.user-card` (16,147) 358×102 = 内边距 16×2 + 环 **68** + 边框 1×2；`.avatar-gradient-ring` 120rpx = 62 + padding 6rpx×2 = **68**（`content-box`！）；`.avatar-ring-inner` 62（= 环的内容盒）；`.user-detail` x 113（33 + 68 + 12）。
- 菜单：`.menu-item` 58 / 58 / 57 = 内边距 16×2 + **箭头那行 25**（`<text class="arrow-icon">` 36rpx = 18px，行高 normal = 1.39 × 18；图标 22 在这行里居中 → y = 项顶 + 17.5）+ 底线 1；最后一项 **57**（`:last-child` 去掉了底线）。`.menu-title` 15px → 行 21。`.section-title` 13px → 行 18.5 + 内边距 16 = 35。
- 按钮（v2）：`.btn-logout` **(103, 712) 184×45**——计算样式 `font-size 15px; line-height 21.18px; padding 8px 24px; font-weight 700; border-radius 8px; width 184px`：基础库的 `wx-button:not([size=mini]) { margin: auto; width: 184px }` 特异性 (0,1,1) **压过作者的 `.btn-logout { width: 100% }`**（基础库源码 + 计算样式都是 184）；文字墨迹 y 723.9..738.6 → 离按钮顶 **12..26.6**（行盒 21.2 在 29 高的内容盒顶上，不居中；内边距 8 + 半行距 0.1 + 字形空隙 ~4）。
- 像素：卡片边框 (244,251,246)（截图有色彩描述文件偏移；理论值 rgba(7,193,96,.06) 叠白 = (240,251,245)）；渐变环（可见带 r 31..34）TR (cx+22.6, cy−22.6) = 221、TL = 198、top = 205、left 205 / right 206 / bottom 205——和 CSS 公式（过中心、长 |W sin| + |H cos|、从左上到右下、三停 0/50/100）一致；菜单底线 249、最后一项下面 255。
- **box-sizing（纠正 2026-12-20 早些时候的「微信默认 border-box」）**：试样 `.t1` `<view>` 100 宽 + 内边距 10 → **120**、`<text>` 120、`<image>` 120、`<button>` 184（基础库自己的 `box-sizing: border-box`）；计算样式 view / text / image 都是 `content-box`。**引擎的默认值保持 content-box**（早上按错的测量改成了 border-box，已改回）。

**落地**：
- **border**：`hm_css_border { hm_css_len m_widths[4]; hm_css_color m_colors[4]; HM_CSS_BORDER_STYLE m_styles[4]; }` + `hm_css_style::m_border`。解析：`border: <w> <style> <color>` 任意顺序、可省略（默认 medium 3px / none / currentColor——只写颜色不算有边框）、`border-width / -style / -color` 1~4 值铺法、`border-top/right/bottom/left` 及其 longhand、thin / medium / thick、`var()`。**布局只改 `_Padding`**：边框宽折进四边的内边距 → 内容盒 / `_DefW` / `_DefH` / `_Intrinsic` / `_ChildCrossHyp` / 百分比全部自动对（content-box：边框在指定尺寸之外；border-box：之内）。文字层的内缩加边框宽。画：新 uires **`hm_rs_uires_border`**（独立类，语义是描边）→ drawtool `draw( hDC, rc, nWidths[4], hm_rs_rawres_color*, radius )`（默认空实现，GDI 后端不实现）：无圆角 = 四条实心矩形（不抗锯齿）；有圆角且四边等宽同色 = `hm_ps_round_rect_path`（新参数 dInset = w/2）+ `Pen( 色, w )` + `DrawPath`（抗锯齿环）；有圆角但边不等宽（`border-bottom` + radius）先按矩形画。顺序：背景色 → 渐变 → 背景图 → `<image>` → 边框 → 文字。showobj `m_border` + `m_nBorder[4]`（设备 px；不足 1 设备 px 的非零宽取 1）。
- **gradient**：`hm_css_gradient { double m_dAngle; std::vector< { hm_css_color m_clr; double m_dPos; } > m_stops; }`（位置 %，-1 = 未写）+ `m_bGradient`；`background` / `background-image: linear-gradient( Ndeg | to top/right/…, 色 [%], … )`（`to` 关键字按 css 换算：to right = 90、to bottom left = 225），未写位置的停均分、首 0 尾 100；`background` 简写里渐变 + url 同写不支持（报诊断）。showobj GRADIENT 层 → 新 uires **`hm_rs_uires_gradient`**（颜色经 `hm_wcmp_color_id` 登记，alpha 照 ① 走）→ drawtool `draw( hDC, rc, const hm_ps_gradient&, radius )`：GDI+ `LinearGradientBrush( p1, p2, … )` + `SetInterpolationColors`，两端点按 CSS 公式（过盒子中心、方向 θ、长度 |W sin θ| + |H cos θ|），无圆角 `FillRectangle`、有圆角 `FillPath`。
- **结构伪类**：`hm_wxss_compound` 加 `m_bNth / m_bNthLast / m_nNthA / m_nNthB`；`_ParseCompound` 认 `:first-child`（nth 1）/ `:last-child` / `:nth-child( an+b )`（odd / even / 整数 / n）/ `:nth-last-child`，特异性 +10；`_ParseSelector` 允许 `(`…`)` 里的 `+`。序号 = 父元素**渲染中的**子元素里的位置（`_DomKids` / `_DomPosition`）：跳过 wx:for 模板和 `wx:if` 隐藏的，`<block>` 透明（其子元素算祖先的），`display: none` 算。
- **v2 按钮**：`hm_wxml_load_page` 读 app.json 的 `"style": "v2"` → `hm_wxml_page::m_bStyleV2`；`hm_wcmp_doc::load` 在内置样式表之后再解析 `button { border-radius: 4px; font-size: 17px; font-weight: 700; line-height: 1.41176471; padding: 8px 24px; width: 184px; }`（同 origin，后者赢）。**184 宽对 `.btn-logout` 不生效**：作者写了 `width: 100%`，类规则压过标签规则——微信里是基础库的 `:not([size=mini])` 赢；引擎要等 ④ 的属性选择器 + `:not()` 才能同形（记延后）。
- **半行距**：`_PushSurface` 的文字层——`line-height` 显式时 `dHalf = ( 行高 − Measure("Wg").m_dH ) / 2`，上下各加进内缩（`<input>` 的 VCENTER 不加；⑥ 起 `display: flex; align-items: center` 的盒子对自己的文字也是，§9.6）。以前文字贴着行盒顶画，`line-height` 大的字（标题、按钮）整体偏高 1~4px。

**门禁**：纯计算 `bordercase` ×2（解析各形态 + 折进 `_Padding` 后的盒子：100 宽 + 10 内边距 + 1 边框 = 122，border-box 仍 100，底边框 1px 高）、`gradientcase`（角度 / `to` / 停 / 位置 / alpha）、`nthcase` ×3（克隆 / 隐藏 / 模板 / block 透明 / display:none 的计数、`:nth-last-child`、特异性）；rdtest 页加 `.lhbox`（12px 字在 60px 行里：墨迹离顶 26、离底 22——半行距）；**mine 页**（新路径，回归块开头自己读 sample 喂数据——无头路径不读 `<页>.sample.json`）：卡片 (16,56) 344×100、环 (33,73) 66×66、内 60、detail x 111、项 58/57、图标 (16, +17.6) 22、标题 x 48、按钮 344×44、tab (0,618)；像素：边框 (240,251,245)±12、环 TR 221 / TL 199 / top 205、底线 245、末项 255、头像四角红蓝、图标 / tab 文字绿色像素；滚一格后按钮露出来、墨迹离顶 14 逻辑 px（微信 12；雅黑字形比模拟器的苹方低）；未登录：提示 226×18 绿色、默认头像 60 的 svg 绿色、无退出钮。Release 门禁 108 + 156 + 120 + 105 + 114 + 104 + 114 + 108 + 110 + 106 + 106 + 105 + 106 + 151 + 151 + `--show` 全绿（16 条路径）；Debug 变体十五条路径干净。btntest 等旧路径的数字没动（v2 的字号 / 内边距只影响没写样式的按钮；btntest 的按钮都写了自己的尺寸）。

**顺带修的（用户验收时看出：鼠标移到 tab bar 中间靠下，底下的「退出登录」突然冒出来）**：两层原因叠在一起。① 窗口消息是广播给所有 keelobj 的，每个控件只按自己的矩形 `PtInRect` 判断——tab bar 的元素是普通 static / bkgnd，不处理鼠标消息也不 eat，被盖住的按钮只看矩形就认为自己被悬停；② `hm_wmp_button` 的悬停 / 按下 / 抬起是 `GetDC` **直接画到窗口上**的，绕过绘制顺序，于是盖在 tab bar 上面。修法：`hm_wmp_page` 在 LBUTTONDOWN / MOUSEMOVE 做完命中测试（fixed 优先、按滚动视口裁剪）之后，目标不在任何 `<button>` 里（或被 scroll-view 裁掉）就置 `EATMSGFLAG_DISABLE_OTHER_MSGOBSRV`（`_CutIfNoControl`，和原来的 `_CutIfScrolledOut` 同一机制；LBUTTONUP 不切——按下中的按钮必须收到抬起）；`hm_wmp_button::_drawSkin( hWnd, rc, state )`：页面皮肤的按钮改为失效自己的矩形、经绘制树重画（z 序正确），JSON 皮肤照旧直接画；悬停态（桌面反馈，btntest 钉着）保留。门禁：tabtest 加「40 高、下 20 在栏下」的无样式按钮——鼠标在栏上不亮（可见部分 248）、点下去报的是栏自己的 `switchTab`、按在露出的部分 223 / 抬起 248 / 报自己的 tap、移到自己可见部分悬停 223；把 ① 去掉该用例失败（223）。**坑**：无头窗口永远不在光标下，悬停起的 `TrackMouseEvent` 会立刻投一条 `WM_MOUSELEAVE`——悬停的像素要在 `_pump` 之前探。

**没做 / 延后**：`dashed` / `dotted`（按 solid 画，3 处）；单边边框在圆角处的弧；`::before / ::after`（iconfont，`.btn-logout::after { border: none }` 本就不画）；`radial-gradient`、渐变 + 图片同写、`border-image`；v2 按钮的 184 宽（等属性选择器 + `:not()`）；行高 normal 按字体（引擎固定 1.4；微信里拉丁字形用主字体自己的行高——模拟器 ~1.14，CJK 苹方 1.4）；`box-shadow`（立场）。

### 9.4 ④ 多行 flex、属性选择器 / `>` / `:not()`、v2 按钮的 184、斜体（2026-12-26）

**起因**：引擎的 flex 是**单行子集**，`gap` / `flex-wrap` / `align-content` 当不认识跳过——lllclient 有 ~40 处 `gap`（多数是单行行里的项间距，没 gap 时项贴在一起）、5 处 `flex-wrap: wrap`（200rpx 的照片网格、内容宽度的标签云、`calc(50% - 4px)` 的两列网格）。选择器只认 tag / `.class` / `:host` / 结构伪类：`[disabled]`（lllclient 唯一的属性选择器，全是 `disabled="{{...}}"` 数据绑定）让整条规则跳过，`>`、`:not()` 同样。内置的 v2 按钮样式少了基础库的 `wx-button:not([size=mini]) { margin-left: auto; margin-right: auto; width: 184px }`——mine 页的退出钮在引擎里全宽、微信里 184 居中（§9.3 实测过，当时记延后）。斜体（3 处）没有。**用户定（2026-12-26）**：letter-spacing 推到 ⑦（接到用它的页面时再做，那时有真实试样）；text-decoration 不做、记延后；`wrap-reverse` 顺手做（多行之后只是镜像）。

**S0（开发者工具 3.1.5，试样页 `/tmp/wxtap/pages/s0wrap`，390 宽，lllclient 的 app.wxss，`"style": "v2"`；项 100×50、`flex-shrink: 0`）**：
- 行容器 250 宽、`gap: 10px`、`flex-wrap: wrap` → 项 (0,0) (110,0) (0,60)，容器高 **110**：**装得下就放**（100 + 10 + 100 = 210 ≤ 250；再加 10 + 100 超），第三项落到第二行，行距 = row-gap；自动高 = 两行 + 行距。
- `gap: 16px 20px`：行容器 → (0,0) (120,0) (0,66)：**column-gap 20 在项之间、row-gap 16 在行之间**（css 的名字是物理的行列，和 flex-direction 无关）；列容器 230×120 → (0,0) (0,66) (125,0)：列里 row-gap 16 是主轴上的项距、column-gap 20 是行距，第三项 x = 100 + 20 + **5**（默认 align-content 把剩的 10 平分给两行）。
- align-content（230×300，两行 50、gap 10）：默认 normal = **stretch**——每行长 95、第二行 y 155，**没写高的项跟着行撑到 145**；flex-start 第二行 60、auto 高的项 0 高；center 95 / 155；space-between 0 / 250；space-around 47.5 / 202.5。
- `wrap-reverse`（230×120，`align-items: flex-start`）→ (0,70) (110,70) (0,5)：**行从交叉轴末尾排起（第一行在最下），且行内的 flex-start 当 flex-end**。
- `[disabled]`：`disabled="{{false}}"` → DOM 里**没有这个属性**（不匹配）；`{{true}}` → `disabled=""`（匹配）。按**求值后**的布尔，不是按写没写。
- `button:not([size=mini])` 对 `.btn200 { width: 200px }` → **184**（计算样式 "184px"；特异性 (0,1,1) > (0,1,0)），x 103 居中（390 宽）；`size="mini"` → **inline-block**：宽 58.39（文字 + `padding: 0 12px`）、高 32（`line-height: 2` × 16px）、`font-size: 16px`、margin 0、font-weight 700、圆角 4；`style="width:200px"` 的按钮在 300 宽的块级 view 里 → x 50 居中（auto 边距的块级居中）。
- 斜体：`font-style: italic` 在 PingFang SC 20px 上盒子 56×28 和正体一样（墨迹倾斜，行高不变）。

**落地**：
- **布局**（`hm_css_layout.cpp`）：`struct _Line { first, count, cross, pos, bAutoMain }` + `_BreakLines`——按项的假想主尺寸（base 钳过 min/max）顺序装行，`Σ + gap + 下一个 > 主尺寸 + 1e-6` 才断、第一项永不断，主尺寸不定（滚动容器）→ 一行；`_ResolveFlexibleLengths` **按行**做 grow / shrink（冻结循环改成「自由项集合」，第一版集合判断写反了——被钳的项让第二轮算出垃圾：停车页的滚动区高了导航栏、tab bar 的图标不再收缩）；交叉轴：**单行规则原样**（定高 → 行 = 容器的交叉尺寸，否则最高项），多行 → 每行 = 最高项，`align-content` 分剩余（normal 每行 `+free/n`、start 0、center `free/2`、end `free`、between `free/(n−1)`、around `free/n` + 游标 `free/2n`）；`wrap-reverse`：`pos = 交叉可用 − pos − 行高`，且 `( align == END ) != bReverse` 走末尾分支；justify-content 按行（剩余 = 主尺寸 − Σ − gap×(n−1)）；**auto 边距**：行主轴的剩余先给 auto 边距（之后 justify 没有剩余；负剩余 → 0），交叉轴上**定尺寸**项的 auto 边距拿行的剩余（块级 view 里的 184 按钮就是这样居中的）；`_Intrinsic`：换行容器的主 = 最长行、交叉 = Σ行 + 行距（自动高的来源，也是自动最小尺寸的输入）。**只在 `display: flex` 上生效**：块级 view（引擎里 = 列）不分行、不吃 gap。百分比 gap 沿高度只对**确定高度**解（`_Intrinsic` / `_Layout` 同一规则，自动高时为 0）。
- **样式**：`HM_CSS_FLEX_WRAP`、`HM_CSS_ALIGN_CONTENT`、`m_rowGap / m_columnGap`（auto = normal = 0）；解析 `flex-wrap`、`align-content`、`gap` / `row-gap` / `column-gap`（1 值 = 两轴；px / rpx / em / % / calc）。**em**：`hm_wxss_ctx::m_dFontPx / m_dFontPxParent`——`_ComputeNode` 先扫本规则集里最后出现的 `font-size`（它自己的 em 按继承值），`hm_wxss_parse_len` 把 em 换成 px（gap / margin / padding 都受益，和声明顺序无关）。**calc 带百分比**：`hm_css_len::m_dPx`——`calc(50% - 4px)` 是「50% + 偏移 −4」，`_Resolve` 和 transform 的解码加偏移；背景尺寸 / 位置 / 圆角三处把长度拷进引擎自己的百分比记录，拒绝带偏移的。
- **选择器**：`hm_wxss_attr_sel { name, value, op }`（`[a]`、`=`、`~=`、`|=`、`^=`、`$=`、`*=`），`hm_wxss_compound` 加 `m_containerAttrs` / `m_containerNot` / `m_bChild`；`_ParseCompound` 认 `[...]`（引号里的 `]` 不算）和 `:not( a, b )`（递归解析，特异性 = 最具体的参数）；`_ParseSelector` 认 `>`（方括号深度另数：`[a*=v]` 里的 `*` / `~` / `#` 不算组合器；`+` / `~` 兄弟和 id 仍拒绝、报诊断）；`_MatchSelector`：带 `m_bChild` 的 part 只走一步父元素（跳过 `<block>`，它不是元素）。**求值后的属性**：`hm_css_node::m_mapBoundAttrs`——`_BindNode` 对每个属性求值（`wx:*` 和事件绑定除外，`data-*` 算），false / null / undefined → 不存在，其余 `ToString()`（布尔 → `"true"`）；`[disabled]` 和 `m_bDisabled` 无关（view 上的 disabled 属性照样匹配，微信的 DOM 也如此）。
- **v2 内置规则**（`hm_wcmp_doc.cpp`，基础库的三条各司其职）：外观是**标签规则** `button { border-radius: 4px; font-size: 17px; font-weight: 700; line-height: 1.41176471; padding: 8px 24px }`（作者的类压得过它——mine 的 `.btn-logout` 保住自己的 30rpx 字号，§9.3 量的计算样式 15px；第一版把字号 / 行高 / 内边距并进了 `:not()` 规则，作者的字号输掉、退出钮的字变成 17px，用户验收时看出「字体太大」）；居中是 `button:not([size=mini]) { width: 184px; margin-left: auto; margin-right: auto }`（单个作者类输给它，实测）；`button[size=mini] { display: inline-block; font-size: 16px; line-height: 2; padding: 0 12px; margin: 0 }`。**inline-block**：`m_bInlineBlock`——布局里当交叉尺寸确定（内容宽，不拉伸、不被 auto 边距居中）。
- **斜体**：`hm_css_style::m_bItalic`（`italic / oblique`，继承）；`hm_wcmp_font_id( face, px, bold, bItalic = false )` **只在斜体时往键里加 `|i`**——现有 id 一个不变（导出，门禁钉住正体 id 的常量）；`_CreateFont` 置 `FONTSTYLE_ITALIC`；度量接口 `Measure( …, bItalic )`：DirectWrite 的键 + `DWRITE_FONT_STYLE_ITALIC`，GDI+ 的键同轴；`_DeriveTextRuns` / `_MeasureText` 传斜体。**顺带修** `FontStyle2Weight`：它 switch 精确值，`BOLD | ITALIC` 落到 default → FW_NORMAL；改成 `& FONTSTYLE_BOLD`。

**门禁**：纯计算 `wrapcase` ×11（S0 的全部试样：分行 / 自动高 / 两值 gap 行列 / align-content 六种 / auto 高的项 / wrap-reverse）、`gapcase` ×9（块级不吃 gap / wrap、`space-between` + gap、% gap 不定轴 → 0、em、先扣 gap 再收缩、`calc(50% − 4px)` 恰好一行、块级 auto 边距居中、行里 auto 主边距吃掉剩余、无剩余 → 0）、`selcase` ×6、`textstylecase` ×2；试样页 **`wraptest`**（新路径 + `tools\show_wcmp_wrap.cmd`）：照片网格 / calc 两列 / 标签云 / wrap-reverse / space-between / 184 按钮 / mini 按钮 / 斜体文字 → `wcmp_wraptest.png`。**重钉的旧断言**（微信里本就如此）：btntest 的 `.btn` 200 → **184 居中**；mine 的 `.btn-logout` 344 → **184 居中**（§9.3 量的 x 103..287）；tabtest 的 `.tabtest-under` 60 → 184（栏下那颗按钮变宽，点栏落在第二项上）；xformtest 的 `.dlgbtn` 100 → 184 居中；rdtest 不动。Release 门禁 108 + 186 + 150 + 135 + 144 + 134 + 144 + 140 + 140 + 136 + 136 + 135 + 137 + 136 + 199 + 181 + 181 + `--show` 全绿（18 条路径）；Debug 门禁同。主回归的 `csslayoutcase` 四个视口逐数字不变——单行没动的证明。

**顺带修的（用户验收时看出：wraptest 的「按钮」鼠标移上去、移出、按下「怪怪的」）**：`hm_wmp_page::_CutIfNoControl` 把「目标不是 `<button>`」的 WM_MOUSEMOVE 切给其他观察者（被盖住的按钮不能自认为被悬停），可指针从按钮移到非按钮的地方时，按钮自己也听不到那一条——它的悬停态（桌面反馈 = 按下的样子 223）就此**留在那里**，直到指针再碰到别的按钮或离开窗口（TME_LEAVE 只报离开整个窗口）。btntest 之前只量「移到自己可见部分 → 223」，没量移走。修法：控制器记 `m_uHoverButton`（命中目标链上的按钮），变了就对离开的那个 `hm_wmp_button::leaveHover( hWnd, rc )`（按下中的不动的：按下的样子跟到抬起），然后照旧切。顺带：按住拖出按钮再松开，`_OnLButtonUp` 的「外面松开」分支只画 NORMAL 没清悬停标志，重画又回到 223——现在一起清。门禁：wraptest 的 184 按钮七步（悬停 223 → 移到旁边 248 → 再进来 223 → 移到上面的灰盒 248 → 移到 mini 248 / mini 223 → 按下 223 → 拖出仍 223 → 外面松开 248）。

**第二轮验收（btntest 的「OK」悬停 / 按下「没反应」）**：这是钉着的微信行为——作者写了底色和文字色的按钮，默认按下态让位（§9.1），`hover-class="btn-hover"` 指向一个没人写的类；是启动器的提示写错了（说它会变灰）。提示改正，并给页面加了一颗真有 hover-class 规则的试样 `.hbtn`（`hover-class="hbtn-hover"`，`#00aa00` → 按下 / 悬停 `#008800`，`margin: 0`，184 宽在 left 160）；门禁：空闲绿 → 悬停深绿 → 按下深绿 → 移到 PLAIN 回绿。**顺带发现并修的**：这颗试样落在了 (180, 630) 而不是 (160, 610)——`position: absolute` 的 `left / top` 一直是从父元素的**内容盒**量的，css 的包含块是**内边距盒**：现在 `left / top` 从内边距边起、`right / bottom` 锚到远端的内边距边、百分比按内边距盒的尺寸（`_Layout` 的 absolute 分支把内边距盒交给 `_LayoutPositioned`，再把矩形折回内容原点；没写锚点的保持静态位置）。以前接的页没踩到（absolute 都在不带内边距的容器里）；`gapcase` 钉住（300 宽 + 内边距 20 的相对容器：`left: 10` → 内容原点 −10，`width: 50%` → 170，`right: 10` → 210）。

**预览窗口的大小（用户验收时提出「太大了」）**：`show_wcmp.cmd` 系列（预览宿主 `--show`）加 `--scale <n>`（布局比例：1 = 375×667 的窗口），启动器默认 `--scale 1`（之前是 1.5 的手机像素比，562×1000），要旧尺寸传 `--scale 1.5`。三个启动器开头各写了几行「看什么」。

**没做 / 延后**：letter-spacing（⑦）、text-decoration、`+` / `~` 兄弟选择器、id 选择器、`:nth-of-type` 族、grid；块级容器的**相邻外边距不折叠**（引擎的块级 = 列 flex，一直如此：`view` 上下各写 `margin: 16px` 时微信里两项之间是 16、引擎是 32；已接的页没踩到，记延后清单）；百分比 gap 对「拉伸得到的」高度算 0；`inline-block` 只做「内容宽、不拉伸」，不排进行盒（一行里几个 inline-block 在引擎里是竖着堆的块级项）。

### 9.5 ⑤ 接 market + 三个「我的」列表页：单行省略、mask 图标、宿主格式化函数、盒子伪元素 + rotate 90°（2026-12-26 ~ 27）

**起因**：lllclient 的 `pages/market`（第二个 tab 页：搜索栏 + 集市卡片）和 `pages/my-parking` / `my-favorite` / `my-market`（非 tab 页，从 mine 的菜单进，导航栏带返回箭头）要接进来。普查出的缺口：① `text-overflow: ellipsis` 解析进 `m_bTextEllipsis` 却从未被读，`-webkit-line-clamp` 不认——四个页面的标题 / 地点全靠它；② weui 导航栏的返回箭头是 `-webkit-mask: url(svg)` 套在纯色上，mask 被静默接受不画（一块实心矩形）；③ 地点 / 日期是 wxs 算的（`{{utils.joinLocation(...)}}`、`{{utils.formatDate(...)}}`），求值器对「不在数据里的模块.函数(…)」回 undefined；④ my-market 悬浮「+」的竖线是 `.float-plus::after { content: ''; ...; transform: rotate(90deg) }`。**用户定**：wxs 不跑、**宿主注册格式化函数**（页面 wxml 与 lllclient 字节一致）；**做盒子伪元素**（不带 content 文字）；`-webkit-line-clamp: 2` 先按单行省略；`box-shadow` 不做。可以忽略的：`refresher-*` / `enablePullDownRefresh`、`lazy-load` / `binderror`、`page-meta page-style`、`animation` / `@keyframes`、fixed 悬浮钮上的 `z-index`、`display: inline`、`word-break`。

**S0（开发者工具 3.1.5，390 宽，lllclient 的 app.wxss，style v2；页面脚本换成空壳，数据用 automator 的 `page.setData` 注入；截图 640×1386 = 1.641 px / css px）**：
- 带返回的导航栏：`.weui-navigation-bar__left` 在手机上是 94（= windowWidth − 胶囊 left），wrapper 的 padding 16/11/18 + 负 margin −16/−18/−11；箭头 `.btn_goback` **12×24 在 (16, 57)**（状态栏 47 下方 10），笔画 2 css px，**48 灰**（`fill-opacity .9` × `rgba(0,0,0,.9)` 叠白），四角透明；标题槽 (94, 47) 202×44 居中。
- market：筛选栏 (0, 91) 390×45（64rpx 盒 + 12rpx 内边距）；「全部」芯片 (12, 98.5) 52×30；搜索盒 (72, 97) 238×33；搜索钮 (318, 97) 60×33；列表 (0, 136) 390×624；卡片 (12, 144) 366×**103 / 102**（两行标题的卡片比一行的高 1）；图 104×78；信息列 226×79，`space-between`；标题 176×**42（两行）/ 21**；价格「300元」42×21 右对齐、面议 30；中间行 +31 / +42；地点 114×17；日期 70×17。
- my-parking：滚动区 (0, 91) 390×753；卡片 366×102；标题行 21；标题 176×21（`flex:1`，`font-weight 500`）；徽章 (324, 114.5) 42×18（`padding 4rpx 12rpx`，10px）；社区行 +25.75；meta 行 25；价格 36rpx 粗 + 10px 单位；下架卡片的「重新发布」钮把价格推到 179；悬浮钮 (318, 738) **52×52**（`calc(env + 40rpx)`），「+」是文字。
- my-favorite：两种卡片按 `item._type` 切换，各自 64×21 的「取消收藏」钮；集市卡的时间是**原样**的 `publish_time`（这页没调 formatDate）。
- my-market：徽章 52×21 在标题下；「重新发布」66×23；悬浮钮 (318, 730) 52×52；`.float-plus` **16×2**（32rpx × 4rpx），`::after` 旋转 90° 成 2×16 竖线，都在钮中心（截图量）。
- **省略**：`.parking-title` 写了 nowrap + ellipsis + `flex:1`，但长标题在微信里**把卡片撑破**（`.parking-info` 这个 flex 项的 `min-width: auto` 含 nowrap 文字的最小内容——经典坑；开发者工具里文字溢出卡片右缘）；`-webkit-line-clamp: 2` 在 `<text>` 上正常（两行 + 省略号）、`clamp: 1` + `max-width: 60%` 也省略。引擎按 `min-width: 0` 的效果省略——作者的意思。
- **`page` 是 flex 列**（即使页面没写 `page {}`）：`<page-meta>` 是一个真盒子（含导航栏，91 高），`.page-container { height: 100vh }` 作为 flex 项**收缩**到 753（my-parking）；my-favorite 的 `min-height: 100vh` 不收缩→滚动区 844 高、溢出 91（作者的小 bug，引擎照做）；my-market 的 `.list-scroll { height: 100vh }` 同样溢出。

**落地（五个提交）**：
- **① 单行省略**（`e961445`）：截断在**绘制时**做——`hm_wcmp_render_at` 的顺序是 bind → loaders（WMP 同步）→ `calcPosition()`，WMP 同步时矩形还是上一帧的，拉宽窗口只重排不重填 WMP，只有绘制时的 district 矩形知道盒宽。`hm_css_text_ellipsis_cut`（hm_css_layout）按 UTF-16 码点边界二分「最长前缀 + …」，GDI+ drawtool 在 `TEXTFLAG_ELLIPSIS`（早已存在、没人用）下套用，按可用宽缓存；bind 给省略节点填 `m_dTextW`（无回退截时它原来是 0）；盒是整设备像素、文字可能多出不到一个像素——给一个设备 px 的余量（第一版把刚好装满的地点行截成了「1203…」，看图抓到）。`-webkit-line-clamp: n` 读作省略、`display: -webkit-box` 读作 block、`-webkit-box-orient` / `word-break` 静默；截掉的标题里的回退截不再切截。门禁 `ellipsiscase` + rdtest 两个试样。
- **② mask 图标**（`39387c8`）：`-webkit-mask` / `mask` 简写（url、repeat、位置、`/` 和尺寸任意顺序）与 longhand，像背景图一样放置（`hm_wcmp_maskfit_of` 与 `hm_wcmp_bgfit_of` 共用 `_FitOf`）；新资源类 **`hm_rs_rawres_mask`**（svg 按尺寸光栅，每像素换成元素底色、保留栅格 alpha，预乘给 GDI+；独立类，不做 `hm_rs_rawres_svg` 的别名），id 段 `0x07000000` 按 svg + 颜色透明度；`_PushSurface` 用 mask 图代替颜色层。只认 svg data url 套在纯色上；文件 mask 留颜色盒，带文字 / 子节点的 mask 不套（记）。门禁 `maskcase` + svgtest 三个箭头。
- **③ 宿主格式化函数**（`f5cbeed`，正门第 33 个）：`hm_page_set_formatter( root, name, fn, pUser )`——程序级一张表（`hm_wcmp_program`），每个文档 load 时拿到，交给每个绑定的 scope；求值器 `_Postfix` 的方法调用分支在「值是 undefined 且表里有这个名字」时调宿主函数（`indexOf`、数据里有的模块、没人登记的名字照旧；返回 false = undefined）。demo 和门禁的预览宿主按 market.wxs 写了 `joinLocation` / `formatDate`。门禁 `formattercase`；INTEGRATION 的映射行 + 正门清单。
- **④ 盒子伪元素 + rotate**（`30f6faf`）：compound 末尾的 `::before / ::after`（单冒号写法也认）：规则的主语是伪盒、其余描述它挂的元素（祖先链从该元素的**上一层**起走——第一版从元素本身起走，`.lst > view::before` 永远不匹配）；普通规则不匹配伪盒、`:nth-child` 不数它、循环克隆不带模板的。bind 在自己与级联之间挂盒（有规则命中就建、不再命中就摘；级叠后 `content` 是 none / normal / 没写的再**摘掉**——第一版只是隐藏，mine 的退出钮因为多了一个隐藏子节点不再是文字叶、文字消失）；编号来自循环计数器；`content` 字符串 / url 成盒（文字 / 图片不画）。`transform: rotate(整四分之一圈)` 记成圈数，`hm_css_rotatable_leaf`（无文字 / 子节点 / 边框 / 图 / mask）的叶子由布局解码器把矩形绕中心交换宽高。门禁 `pseudocase` / `rotatecase` + xformtest 的十字、随类开关的伪盒、无 content 的规则。
- **⑤ 四个页面**（本提交）：资产字节一致（含 `market.wxs`）+ 样本 `.sample.json`（宿主数据：地点 / 日期字段**不**预格式化，绑定照原样调 `utils.*`）；demo 的 app.json 列出三个「我的」页，宿主答 `onMenuTap`（dataset `item.path` → `hm_page_show`）和栏的 `back`（回 mine）。门禁四条 `--page` 路径 + 程序路径（market 真页重钉：搜索盒 / 卡片 / 自己的栏；mine 菜单第 2 项 → `onMenuTap` → 从派发中 `hm_page_show` my-parking → 栏的返回箭头 → `back` → 回 mine；树里四根）。**桌面档的导航栏**：有返回钮时左右各留 wrapper 的 46（css：没有胶囊让位时左槽只有 16 的内边距，居中的标题槽盖住按钮、点不到——第一版 back 事件发不出来）；无返回钮的页（parking / mine / market）不变。门禁的数字是引擎在 376 宽的（S0 在 390 + 状态栏 47：结构一致，rpx 逐项取整后差 1~4px）。启动器四个。

**没做 / 延后**：多行文字 + 真正的 `-webkit-line-clamp`（⑦；引擎一行，两行标题的卡片矮 1px）、带文字的 `content`（iconfont）、任意角度 rotate / scale、`z-index`、下拉刷新、非 tab 页的页面栈（`navigateTo` / `navigateBack` / `hm_page_close`：这里 back 是宿主 `hm_page_show` 回 mine）、`display: inline`、`box-shadow`（立场）。

### 9.6 ⑥ z-index + 接 about / settings / complete-profile / edit-profile / index / verify：层叠、页面自身滚动、叶子 opacity、虚线边框（2026-12-27）

**起因**：引擎不认识 `z-index`（落到被丢弃的 skipped 诊断），「fixed 恒在上」靠三处耦合——`_WantedKeelObjParent` 把 fixed 的 keelobj 挂到页根、`bReorderFixed` 摘下再挂（= 文档序挪到根的末尾）、命中测试把 fixed 平铺先测一趟。lllclient 的 13 个 wxss 用 z-index（全是 fixed 上的 100 / 101 / 1000，遮罩和弹窗是页面根下的兄弟）；**edit-profile 的 `.submit-bar` 声明在弹窗之后**——没有 z-index 它会盖住打开的弹窗（complete-profile 声明在前，碰巧对）。六页还命中三件延后项：about 没有 scroll-view、footer 在屏幕外（页面自身滚动）、about / verify 的文字叶 `opacity` .7 ~ .9、verify 的 `2rpx dashed` 圆角上传框。**用户定（2026-12-27）**：页面栈 / `hm_page_close` 不做（照 ⑤：宿主 `hm_page_show` 切页、页面常驻）；三件顺手做；verify 接（lllclient 的 app.json 没注册它、json 是 `"component": true`，引擎不认这个标志，当页面加载）。

**S0（开发者工具 3.1.5，试样页 `/tmp/wxtap/pages/s0z`，390 宽，lllclient 的 app.wxss + style v2；脚本 `/tmp/wxauto/runs0z.sh` + `s0z.js` + `s0zpx.py` + `s0pages6.js`）**：
- 九对重叠试样**全部照 CSS Appendix E**：z 101 先声明在上；z 100 赢 z-auto（无论顺序）；根上的 absolute auto 后声明盖 fixed auto；**负 z 在流内之下、page 底色之上**；同 z 文档序（遮罩 z 100 后声明 → 盖住先声明的 z 100 盒）；static 的 z 999 忽略；z 1 盒子里的 z 1000 输给同级的 z 2（层叠上下文）；**`position: relative` + z-auto 先声明压住后声明的流内兄弟（第 6 层）→ relative 算定位**。遮罩 z 100 先声明、fixed z-auto 白条后声明：条子 255 → 127。
- **页面坐标**：带 `<page-meta>` 的页 `offset()` 的 y 从导航栏顶算（栏 91 = 状态栏 47 + 44），截图 y = 页 y × 1.641。
- **settings**：`.page-container` (0,91) 390×753（`height: 100vh` 在 flex 列里收缩）；`.info-card` (16,151) 358×137；`.danger-zone` (16,749) 358×79；`.btn-danger` (103,749) 184×45（v2）。弹窗态：遮罩 (0,0) 390×844；弹窗 (49.5,322) **291×200**（560rpx）；`.modal-actions` 291×50，两钮 146 / 145 × 49；像素：遮罩压页面 122、压注销钮 127、弹窗白。
- **complete-profile / edit-profile**：`.scrollarea` (0,91) 390×753；`.avatar-btn` (103,111) 184×108；`.submit-bar` (0,749) 390×95；`.skip-btn` (16,757) 99×45、`.submit-btn` (127.3,757) 247×45。弹窗 (39,267.25) **312×310**（600rpx）；两行输入 280×49、发码钮 83×29；跳过 105×45、确定 163×45。像素：**提交条在遮罩下**（绿钮 65,188,106 → 32,94,53），edit-profile（声明在后）与 complete-profile（声明在前）相同。
- **about**：`.page-container` (0,91) 390×**844**（`min-height: 100vh`）→ `.footer` (12,859.5) 366×76 **在屏幕之外 → 页面自己要滚 91**；logo (153.5,155) 83×83；`.copy-hint` opacity .7、`.developer-desc` / `.contact-label` .85（文字叶）。弹窗：遮罩 1000 + rgba .6 叠 245 → **98**；容器 (29.5,263.75) 331×317（content 291 + 内边距 20×2）；二维码是远程 https 图（引擎不下载）。
- **index**：`page` 底 = `linear-gradient(#f8f9fa → #fff)`；登录钮 (103,350.5) 184×49 绿；协议行 (139,423.5) 112×20；弹窗同 edit-profile。
- **verify**：`.intro-section` 143 高（渐变 135deg #07c160 → #06ad56）；`.image-item` (16,315) 104×104、`.delete-btn` (106,309) 20×20（`top / right: -12rpx`）；`.add-image-btn` (128,315) **106×106**（104 + 1px 虚线边框 ×2）+ `border-radius: 12rpx`；**dashed 节距：3 css px 画 / 2 css px 空**（×1.641 下 5~6 / 3 像素）。

**落地**：
- **解析**：`hm_css_style::m_nZIndex / m_bZAuto`——`auto`、整数（可负）；`inherit`、小数、带单位的在级联时跳过（规则里别的声明照旧）。static 元素上的 z 读进样式、排序不读（flex 项的 z-index 不在范围）。
- **层序的唯一真相 `hm_wcmp_stacked_kids( pParent, kids )`**（hm_wcmp_doc，`hm_wcmp_node_shown` 旁）：一个 keelobj 下挂的盒子按 css 绘制序**追加**进 `kids`——负 z 先（流内之下）、流内按文档序、定位的按 z 升序同值文档序（`std::stable_sort`）；`<block>` 透传子元素；隐藏子树 / 循环模板不在；**fixed 无论写在哪都归页面根的列表**（根那一趟另走全树收集 fixed，其它父的列表不含 fixed）。按需求算、不缓存。
- **loader**：`bReorderFixed` → `_StackKeelObjs`（私有成员）：对每个有 keelobj 的节点算期望子序，和 `m_containerKeelObjs`（`friend hm_loader_keelobj`）比对，**不同才**摘下重挂；不在列表里的 keelobj（元素已消失、wx:if 没成立的盒子）留在原位——稳态零次重挂。核心零改动。
- **命中**：`_HitTest` 逆序走同一个列表（每层记自己的起点、递归回来截断），fixed 不再单独一趟、根上无裁剪；遮罩盖住的东西对鼠标也盖住（edit-profile 保存条上的点击到达遮罩）。
- **页面自身滚动**：`hm_wcmp_doc::bind` 把页根标成 `m_bScrollY`（`page { overflow: hidden }` 除外——settings 锁住）；布局里页根的主尺寸仍按窗口高（`bDocScroll`：子元素照常 flex），`m_dContentH` = 子元素的范围 → 滚轮 / 拖动 / 惯性 / `_CssApplyTree` 的偏移 / keelobj 裁剪 / 命中裁剪全部复用滚动容器那套；about 的 footer 在屏幕外 44，滚 44 到底。
- **叶子 opacity**：`_LeafOpacity( doc, pNode, style )`（无子节点、无背景图 / `<image>` / mask、`0 < opacity < 1`）→ `_Faded` 把底色 / 边框色 / 文字色 / 渐变停色的 alpha 乘上 opacity（文字叶、纯色盒精确）；`hm_wcmp_sync_colors` 把淡化后的颜色也登记。
- **虚线**：`hm_rs_uires_border` 带四边样式（drawtool 的 `HM_PS_BORDER_STYLE`，`double` / `groove` 等画实线），`hm_ps_drawtool_i` 新重载 `draw( …, nWidths, nStyles, colour, radius )`（默认实现调旧重载，GDI 后端不变），GDI+：无圆角时虚线边是 `Pen` 线（实线边仍是条）、圆角等宽在 inset 路径上 `DrawPath`（lllclient 三处虚线全是圆角上传框）；`SetDashPattern` 以**笔宽为单位**、要先 `SetDashStyle( DashStyleCustom )`；dashed = 3 css px 画 / 2 空，dotted = `DashStyleDot` + 圆帽。
- **负锚点**：`_LayoutPositioned` 与 relative 分支原来用 `_Resolve >= 0` 判「写没写」，`right: -12rpx`（verify 的删除角标）被当成没写；改 `IsDefinite()`，基准不定的百分比仍当没写。
- **接页**：六页资产字节一致 + 样本（弹窗态单独一份 `<页>.modal.sample.json`）+ `image/default_avatar.png`；demo 的 app.json 加五页（verify 是孤儿，不进 demo），宿主答 `onEditProfile`（头像卡 → edit-profile），菜单 / 返回照 ⑤。

**门禁**：`zcase`（纯计算 ×4：解析与级联、根列表的完整顺序 `zg zh zk zl zp deep inblock zd ze zf zo fixeddeep zauto zin2 zfrac zpx zm zn zi zj za zc zb`、fixed 不归自己的父、无盒 false）+ 试样页 **`ztest`**（九对试样的矩形 + 10 个重叠探针像素 + 11 个点击——含 `zin` 的 tap 冒泡到 `zm`——与像素同序 + z 100 遮罩压后声明的 fixed 条：条子 127、点击报遮罩、遮罩关掉恢复）+ 六页各一条 `--page` 路径（settings：锁住的列、弹窗 280 宽居中、遮罩压页面 122 / 压钮 127、取消 / 遮罩两次 `onCancelDelete`、禁用的确定无事件、关掉后按钮应答；edit-profile / complete-profile：提交条 127、绿钮 306003、保存 / 跳过位置的点击都是 `onClosePhoneModal`、确定的点击是自己的；index：渐变在遮罩下 (4,50) 7d7c7c / (4,600) 7f7f7f、遮罩的点击 `preventClose`、登录钮位置是弹窗的输入框、关掉后登录钮应答；about：模态 98 / 卡片白 / 点模态 `hideQrcode`、淡化——名字纯白 255、描述 .85 → 227、提示 .7 → 203、页滚 44 到底；verify：虚线上沿中段 46 个虚线像素 / 26 个空、角标 (102,261) 20×20、提交钮）+ 程序路径（mine 的菜单 → settings（槽 4）/ about（槽 5）、头像卡 → edit-profile（槽 6），各自在自己的根下、`back` 回 mine，树七根；缺页断言换成 feedback）。Release 门禁 28 条路径（含 `--show`）、Debug 变体同；btntest 等「absolute 先于流内兄弟」的页照旧（探针都在空白处）。启动器 `show_wcmp_z` / `_z_mask` / 六页 + 五个 `_modal`。

**坑**：① 根那趟收集 fixed 的递归第一版把**所有**后代都推进根的列表——滚动区的裁剪链断掉、卡片滚出去也命中（parking / btntest 的旧断言抓到）；② 负 z 第一版排在流内**之上**（ztest 的像素抓到）；③ 淡化的颜色没进 `hm_wcmp_sync_colors` → 文字层拿到空资源、about / verify 渲染时崩（Debug 版也没有断言文本，靠关掉新路径 bisect 定位）；④ GDI+ 虚线两处（没 `DashStyleCustom` = 实线；单位是笔宽）；⑤ 纯计算树里 `hm_wxml_parse` 的根是容器、页元素是它的子——试样要直接放根下才和引擎的文档根同构；⑥ `_click_pt` 的目标要避开按钮圆角（边缘 4px 内是底色）和文字墨迹。

**验收修的（用户 2026-12-27 桌面验收三条）**：
- **圆角边缘的锯齿**（获取验证码的绿圈、登录钮的圆角）：keelobj 的圆角裁剪区域（`overflow: hidden` + `border-radius`——`<button>` 内置 overflow hidden）一直套在画自己表面**之前**，GDI 区域不抗锯齿，把 GDI+ 填充 / 描边的抗锯齿边切掉了（比例 1.5 下不明显，启动器的 1 下一眼看出）；`hm_keel_obj::doDrawAll` 改成画完自己的表面再套圆角区域——矩形裁剪不变、子元素照旧被圆角裁、JSON 皮肤不变。无头探针：门禁新加 `--dpi <n>`（`--page <页> --dpi 96` 按桌面比例渲染出 PNG 看边缘）。
- **demo_wcmp 窗口太大**（562×1000 = dpi 144）：命令行给比例、默认 1（375×667，和启动器一样）；字体和盒子都是逻辑 px 自动跟随；`demo_wcmp.cmd 1.5` 是旧尺寸。
- **about 弹窗的 × 不在圆圈正中**：`.qrcode-close` 是带文字的 `display: flex; align-items: center; justify-content: center` 盒子——css 里盒子的 own text 是它自己的匿名 flex 项，被这两个属性居中；引擎以前一律从内容盒左上起笔（只有 `<input>` 垂直居中、`text-align` 管水平）。文字层：`justify-content: center / flex-end` 当 `text-align`，`align-items: center` 当 `<input>` 的垂直居中。门禁：about 弹窗态多一张 PNG + × 墨迹盒的中心偏移 ≤ 2px。
- **index 的协议勾选框点了没反应**：框是两个普通 view（勾是 `wx:if` 的文字），引擎只报页面事件 `toggleAgreement`，翻 `agreedToTerms` 是页面脚本 / 宿主的事——预览宿主和 demo 以前没演这一步。现在两个宿主都照页面脚本的样子答：`toggleAgreement` 翻布尔、`showQrcode / hideQrcode`、`onDeleteAccount / onCancelDelete`、`onPhoneTap / onClosePhoneModal`、`onWechatLogin / onSkipPhoneVerify / onConfirmPhoneVerify` 开关对应的标志（setData），启动器的提示改成「点哪里会怎样」。门禁：index 的勾选框点击报 `toggleAgreement`。
- **勾不在正方形正中**（偏左上 2~3px）：两件事叠在一起。① 回退字体的顺序：`✓` 这类「文本默认」的符号以前先问 Segoe UI Emoji（它的 ✓ 墨迹偏在步进左边、方步进 12），浏览器（DirectWrite 系统回退）先问 Segoe UI Symbol——现在按 Unicode 的 Emoji_Presentation 定先后：默认 emoji 的码点（BMP 里的 ⏰⏳❗✅❌❤✨… 一张小表 + 整个 emoji 平面）先问 Emoji，其它符号先问 Symbol。② **带回退截的文字，布局用截的宽度**：整段用主字体量时 DirectWrite 自己挑的回退字体不一定和截写的那一个一样（✓ 整段量 12、截 9），盒子比画出来的宽、字就偏左——`_MeasureText` 有截时取 `m_dTextW`（单行装得下时）。开发者工具里量过：微信（苹方）的 ✓ 墨迹居中、盒 9×17。门禁：勾的墨迹中心偏移 ≤ 2px。

**没做 / 延后**：动画 / `.show` 的 scale（引擎忽略 scale 恰好对：wx:if 和 `.show` 是同一标志）、`backdrop-filter: blur`（about）、**回退字体的 Emoji_Presentation 小表是手写的**（BMP 的 2300–2BFF；VS16 变体选择符仍不认）、z-auto 的定位盒不建层叠上下文（css 里子级的 z 会升到父上下文，引擎留在容器内）、非根非定位容器里的 absolute 在 css 属根上下文（能盖容器的后继兄弟、仍被裁；引擎留在容器内）、z-indexed 容器里的 fixed 仍挂根、`transform` / `opacity` 不建上下文、flex 项的 z-index、带子节点 / 图片 / 渐变的 opacity、`inherit` 字面量、页面栈 / `hm_page_close`（用户定）、`:focus` 伪类（整条规则跳过）、`<button open-type>` / `type="nickname"`（宿主侧）、页面的 `onPageScroll` / `onReachBottom` 不报（页根的滚动发的是组件式 scroll 事件，没有处理函数）。

## 10. 程序 + 多页常驻：`app.json` 是清单、页面是运行期实例（2026-12-20，用户定方向）

**起因**：教学 demo 的提议引出的问题——`hm_lib_startup( …, "parking.wxml" )` 把「皮肤 = 一页」带进了程序初始化。用户的话：**hm_lib_startup 是一个程序的初始化，不是一个页面的初始化**。按微信的模型：程序 = `app.json`（pages / tabBar / window / style），页面 = 运行期实例，tab 页常驻（切回时滚动位置、数据都在），`wx.switchTab` 只换显示。用户同时定了目标：**hmskin 接小程序皮肤最终是给一个完整的多页界面用**，所以这一步值得做。

**定位（用户同意）**：hmskin 仍是「清单驱动的换皮库」——`app.json` 对应 JSON 皮肤的 manifest（描述一个程序的全部皮肤集合），页面对应窗口；**机制在引擎**（页面按需建、建了常驻、显示 / 隐藏、每页自己的数据 / 事件 / 状态、资源跨页共享），**策略在宿主**（`switchTab` 只是页面事件，宿主收到后调 `hm_page_show`；页面栈 / 生命周期 / 路由都是宿主的事）。JSON 皮肤不改：它的「程序」本来就是 manifest（多窗口常驻 + 章节 `setVisible`），以后可选对称地借用「按需建」做懒建。

**立场边界**：不做 `navigateTo` / `navigateBack` 栈规则、`onShow / onHide` 钩子、`getApp()`、`app.js`——那些是运行时，不是换皮库。

**落地**：
- **清单**（`hm_manifest_creator.cpp` / `hm_manifest_wcmp.*`）：`CreateManifestData` **先探 wcmp**——`.wxml` = 单页程序；`.json` 且根对象有非空 `pages` 数组 = 程序清单（JSON 清单探测会把任何合法 JSON 认下来，所以顺序必须反过来）。`hm_manifest_wcmp( path, pageIndex )`：程序清单的 `_prepare` 读 app.json、把入口页 `pages[0]` 建成页 0；运行期加页用带页号的构造。
- **程序对象**（`loader/hm_wcmp_program.*`）：每 uiroot 一个（static 表，`hm_lib_startup` 释放旧的、`hm_lib_shutdown` 释放）；持根目录、`pages`、`tabBar.custom`、常驻页表 `{ "pages/mine/mine"（规范化）, 页号, 解码器 }`、`m_uCurrent`。`normalize` 去 `/`、`\`、`.wxml`；`pageFile` = 根 + 路径 + `.wxml`。
- **id 按页分段**（`hm_wcmp_ids.h` / `hm_wcmp_doc`）：页槽 `1<<24`，最多 16 页。节点号 `1000 + (p<<24) + n`（页 0 不变，回归里的字面 1000 仍对）；循环实例 `0x40000000 + (p<<24) + 本文档的计数器`（原来是进程级 static——两页会撞，而且 `isNodeId` 对任何循环号都答 true，一页的孤儿扫描会放掉另一页的循环实例 keelobj；现在 `isNodeId` 只认本页的两个段）；页级三件 WMP：p = 0 仍 2000 / 2001 / 2002，p ≥ 1 = `0x0F000000 + 16(p−1) + kind`。`hm_wcmp_doc::load( path, p )`、`rootId()`、`pageIndex()`；`_BindCtx` 带循环计数器（草稿树用局部的）。
- **多根 keelobj 树**：每页的根是树根（`_WantedKeelObjParent` 对 `pDoc->getRoot()` 答 NULL，fixed 元素挂自己页的根 `rootId()`），各带自己的 layouttrigger / drawtrigger / 控制器。隐藏的根整棵不画（`doDrawAll` 对不可见直接返回）、不收消息（`hm_keel_obj::update` 跳过不可见链）。**根的可见性来自程序对象**（loader 不再按节点算根的）——否则隐藏页一次 `set_data_at` 就把自己显示出来。
- **控制器按页**（`hm_wmp_page( uiroot, listener, pageIndex )`）：`_Node / _ScrollTo / _OnPageRender` 走 `hm_wcmp_*_at( uiroot, p )`；`HMWM_PAGE_RENDER` 的 `wParam` 带页号，`_OnPageRender` 只应答自己的（否则隐藏页一次 setData 会让前台页重渲染、它自己的 pending 卡住）；`deactivate()`：停滑行、清按下 / 拖动、`ReleaseCapture`、**同步**投递 blur（`_Deliver` 的 `m_bSyncDeliver`——posted 的会落到已隐藏的根上丢失并泄漏事件数据）、清 pending。
- **运行期**（`hm_wcmp_runtime.cpp`）：`hm_wcmp_page_decoder` / `hm_wcmp_render` / `hm_wcmp_hit_test` = 前台页，`*_at` 带页号；`hm_wcmp_sync_viewport` 对所有常驻页设视口、答前台页是否变了；字体 / emoji 的 used 集合按页分桶（`std::map< 页号, set >`），`_PruneFonts / _PruneEmojis` = 不在任何页桶里的 booked 才释放（原来渲染 A 会放掉 B 的字体）；图片 / 颜色照旧不回收。
- **drawtrigger**：`_OnPaint` 先把画布适配到客户区（原来只在 `_OnSize` 做；隐藏页跨过一次 resize 后画布是旧尺寸）。
- **公共 API**（`hmskin.h`，现共 32 个）：`hm_page_show( root, path )`（未知页：下一空槽 → 首建链 `hm_manifest_wcmp( file, p )` + `hm_manifest_loader( NULL ).load()`，失败回滚 `_ReleasePage`（释放该页槽内全部 keelobj / 表面 / 三件 WMP）并 `removeLast`；成功：旧页 `deactivate` + 旧根隐藏、新根显示、`setCurrent`、`sync_viewport` + `render_at`（无条件——睡过的页 rpx / vw 是旧的）、清新页的 pending）；`hm_page_set_data_at( root, path, json )`（后台页；在前的照旧 posted）。`hm_page_set_data / set_tab_bar_data / 查询 / 输入` = 前台页，`hm_page_set_device` = 全部页。

**门禁**：纯计算 `pagecase` ×2（两页的号段：页 0 根 1000、页 3 根 = 1000 + 3 槽；循环实例在本页的循环段；`isNodeId` 只认本页；第 17 页被拒）；新路径 `--program`（`run_regression.cmd` 多一条；Debug 变体十六条；共 14 条 CHECK）：以 `wcmp\app.json` 启动 → 入口页 parking 的全部原有断言照跑 → 喂满 8 辆车、滚一格记位置 → `hm_page_show( "/pages/mine/mine" )`：页 1 的根可见、页 0 的根不可见且子树 **0 个像素**；mine 的矩形 / 边框像素同 mine 块；点在 parking 筛选条原位置 0 个 `onTypeChange`、点 mine 卡片 `onEditProfile` 1 次；mine 的栏第 5 项绿、第 1 项灰；mine 滚一格、重渲染两次 keelobj 数不变 → 切回 parking：卡片位置与切走时相同、筛选条 `onTypeChange` 1 次、parking 的栏第 1 项绿第 5 项灰 → 再切 mine：列表仍滚着；两页的字体互相不回收；`hm_page_set_data_at( parking, 空 )` 不动前台、切过去是空态；`hm_page_show( "pages/index/index" )`（磁盘上没有）false 且什么都不变；`dump_tree` 节点数 = keelobj 数、恰两个根。**用户验收 demo 时抓到的（点第二个 tab 报断言）**：`hm_page_show` 从页面事件的处理函数里调（demo 在 `switchTab` 里直接切页，这正是宿主该有的写法）→ 新页的 keelobj 在消息派发**中途**注册成窗口观察者 → `hm_wndmsg_publisher::notifyWndMsg` 缓存的 `std::deque` 迭代器在 push_back 后失效 → Debug 断言 / Release 未定义。修法：派发改为按下标走「进入时的观察者数」（新来者不收这条消息，像浏览器里新建的元素收不到正在派发的事件；派发中**移除**观察者仍禁止——教训 #18）。门禁加一条：`--program` 块里点 tab bar 第 2 项（集市的占位页）由监听器在 `switchTab` 处理函数里 `hm_page_show`——去掉修复 Debug 退出码 0xC0000420，装回去绿。回归资产从此带 `pages/market`（占位页，和 demo 同一份）。
**坑**：parking 块结束时留下的是筛选后的 3 辆车（滚不动）——程序块开头要自己喂满 sample；`_count_hues` 的绿判据在灰字上偶有 1 个边缘像素（阈值 ≤ 2）；无头会话里 PowerShell 的 `FindWindow( class, $null )` 会把 null 变成空标题找不到窗口，要用 `[NullString]::Value`。

**没做 / 延后**：非 tab 页的栈（`navigateTo` / `navigateBack`、深 10）与 `hm_page_close`、页面关闭后的图片回收、JSON 清单的懒建、`hm_page_current` 查询、生命周期钩子（策略在宿主）。
