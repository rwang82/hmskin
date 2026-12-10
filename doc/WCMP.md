# WCMP — 微信小程序作为皮肤源（引擎内置 WXML/WXSS 渲染器）

> 目标（用户拍板 2026-12）：皮肤直接用**真实的微信小程序工程**书写，hmskin 运行时原生读懂 WXML/WXSS；微信开发者工具就是预览器。范围限基础组件子集（view / text / image / input / button / scroll-view + 自定义组件展开），数据接口后续参考小程序 `setData`/数据绑定机制再定。
> 北极星页面：`/Users/rom/work/cr/lllclient` 的 `pages/parking/parking`（车位列表：flex 流式布局 + 列表 + 搜索 + 自定义导航栏），手机满屏。

## 分步与状态

| 步 | 内容 | 状态 |
|---|---|---|
| ① | **WXSS 解析 + CSS 布局引擎**（纯计算，无头数值回归） | **完成**（`wcmp/hm_wxss.*`、`wcmp/hm_css_layout.*`，`csslayoutcase` 32 条，门禁 108/0） |
| ①' | **适配层 spike**：`hm_layoutdecoder_css` 把 flex 结果写进 keelobj 的 layout obj，证明能接进现有绘制链 | **完成**（`hm_layout_obj::applyRect`、`hm_css_node::m_pUser`、`hm_layoutdecoder_css`；spike 回归 `cssspikecase` 在 ② 改走 loader 链后已删除，见 §3） |
| ② | `hm_manifest_wcmp`：WXML 解析 → css 树 → keelobj/WMP 构建（取代 `hm_manifest_xml` 空壳） | **代码完成、门禁绿、未提交**（等用户 code review，见 §4） |
| ③ | 模板与列表：wx:for / wx:if + 数据上下文（setData），事件（处理函数名 + dataset，微信模型；查询 API 的命名随事件模型一起定，B12），列表控件（msgout 泛化），scroll-view 运行时；**其后：组件样式隔离（styleIsolation，B8/B9）**；`<button>` 的四态外观已提前完成（2026-12-08），剩下 `loading` / `open-type` / hover 时间参数随数据绑定一起 | 未开始 |
| ④ | 导航栏胶囊 / 安全区 / 设备度量、**rpx 随视口宽度**（微信：rpx = 视口宽 / 750，窗口变宽时重算，B14）、页面 json / tabBar（B11）；**视觉打磨：文字宽度上 DirectWrite（B6）**；预览宿主届时从回归 exe 拆成独立工程（B13） | 未开始 |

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
- 单位：**一律逻辑 px**——`rpx = value × designWidth / 750`，px 原值，`%` 相对父级，`vh` 相对视口高；引擎缩放 `hm_layout_scale()` 只在边界施加（适配层写矩形时乘）

### hm_css_layout（flex 单行子集）
- `hm_css_node`：tag / classes / inline style / text / src / m_bScrollY / children；计算样式；结果矩形 `m_dX/Y/W/H`（相对父级**内容盒**，逻辑 px）与 `m_dContentW/H`（滚动容器 = 已排内容高度）
- `hm_css_text_metrics_i::Measure(text, fontPx, weight, maxW, face)`：`hm_css_metrics_fake`（ASCII 0.5em、其余 1.0em——确定性，回归与字体无关）；`hm_css_metrics_gdiplus`（内存 DC 上的 GDI+ `MeasureCharacterRanges`，按 (face, px, weight) 缓存字体；宽度封顶在 maxW；GDI+ 失败时退假度量的估算公式）。`hm_css_resolve_font_family(stack)`：css 字体栈 → 第一个本机已安装的字体；`hm_css_default_font_family()`：唯一的默认字体常量
- `hm_css_layout(root, viewportW, viewportH, ctx)`；算法：
  1. 内在尺寸：文字 → 测量；定宽高 → 直接；容器 → Σ 子项（主轴）/ max（侧轴）；**自动尺寸 = 内容尺寸**，可用空间只用于限制文字
  2. flex 基准：basis → width/height → 内容；`flex:1` = grow 1 basis 0%，`none` = 0 0 auto
  3. 剩余空间：grow 按比例；不足按 `shrink × 基准` 加权收缩，下限 = 自动最小尺寸（裁剪的元素可缩到 0，否则取内容尺寸）/ min-width(height)；**碰到下限/上限的项被冻结在钳位值，剩余赤字在未冻结的项上重分配（循环到不再有违例）**——2026-12-07 宿主节点进来后暴露：单遍算法会让容器溢出被钳项「给不出」的量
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
- 改窗口尺寸（MoveWindow 450×900）再 WM_SIZE：页面/滚动区随视口重排，rpx 几何不变

### 调试中确认的事实
- **PropId 258 的窗口挂着 demo 皮肤的 NCA 边框**（K6 → `hm_wmp_bkgnd_nca::_OnNCCalcSize` 按 Thick 内缩客户区）：窗口创建时不触发 WM_NCCALCSIZE，客户区 = 窗口尺寸；`MoveWindow` 改尺寸后客户区比窗口小（450×900 → 420×765）。回归里视口一律**读回** `GetClientRect`，不要假设
- `hm_wndmsgprocessor_i::_setId` 也是 protected（friend `hm_wmp_loader_base`）——spike 时代曾为此公开 `setId`，改走 loader 后撤回
- 生命周期：css 树 / 度量接口必须活到 **shutdown 之后**（解码器随 layout obj 在 shutdown 销毁；提前删树会在 disconnect 触发 COORDSYS_CHANGE 重排时悬垂）
- designWidth 在 `hm_wxss_compute` 时固定，重排不重算 rpx → 「窗口与 rpx 的关系」仍是 §5 的待定项

## 4. 第二步 `hm_manifest_wcmp`（已实现、门禁绿，等 code review；自审记录见 doc/WCMP_REVIEW.md）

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
- 属性 → 节点：`class` → `m_containerCls`，`style` → `m_strStyle`（剥掉绑定后无值的声明丢弃），`src` → `m_strSrc`，`scroll-y` → `m_bScrollY`，`placeholder` → input 的占位文字
- 自定义组件（用户定 2026-12-07，按微信默认行为）：**使用处的标签本身是一个节点——组件的宿主节点**（`hm_css_node::m_bHost`，tag = 组件名），使用处的 class / style / hidden / slot 等属性都在它身上；组件 wxml 的根节点挂在它下面；`<slot>` → 使用处的子元素（按 `slot` 属性匹配，缺省 = 无 slot 属性的子元素）。wxss 支持 `:host` 选择器（命中宿主节点）。相当于微信不开 `virtualHost` 的行为；`virtualHost` 写在组件 JS 里，引擎暂不读（lllclient 没用到）
- `{{...}}`：属性值与文本里的绑定一律剥掉（③ 再求值）；`wx:if` 可判定三种情况——字面量 `true` / `false`、组件使用处的字面量 props（`back="{{false}}"`）、**裸数据字段**（`{{loading}}` 未 setData = false，与真机一致）；其余表达式按 true。**`wx:elif` / `wx:else` 按兄弟链处理**（前面的分支已取则跳过；无数据的表达式视为已取），`hidden`（裸属性或字面量 true）隐藏、数据绑定未定则显示；`wx:for` 渲染一次（③）
- **返回 false = 标记不配平**（闭合标签不匹配 / 文件在元素内结束），已解析的节点仍在 pRoot 下

**标签 → WMP 映射（资源按计算样式合成）**
| 标签 | WMP | 合成 |
|---|---|---|
| `text` / 带文字的 `view` | `hm_wmp_static` | 文字 showobj：raw font（`FONTUNIT_PIXEL`，px = round(fontSize × scale)，≥600 为 BOLD，默认微软雅黑 UI）+ raw color（`m_clrText`）；对齐 left/center/right → 0/1/2 |
| 有背景的元素 | 同上；无文字则 `hm_wmp_bkgnd` | 背景 showobj：`m_bBackground` → color；`m_strBackgroundImage` → pic（RawPic 登记，路径相对页面目录） |
| `image` | `hm_wmp_bkgnd` | pic showobj（`src` 是绑定则跳过）；`mode` 暂不支持 |
| `button` | **`hm_wmp_button`**（2026-12-08 完成） | 四个状态区：正常 = 计算样式；**按下 / 悬停 = `hover-class` 的样式**（默认 `button-hover`；作者没给它写规则 → 微信基础库的默认加深：背景压 10% 黑、文字再压 60% 黑；`hover-class="none"` = 无按下效果）；**禁用 = 引擎的内置类 `.hm-button-disabled`**（默认灰，按微信 `button[disabled]` 的记忆写、待实证）；`disabled` 属性（裸属性或 `{{true}}`）→ 初始即禁用且不发点击 |
| `input` | 暂不做（用户定 2026-12-08：没有对应的 WMP） | 之前只画 placeholder；真输入需要宿主提供键盘——留到以后和宿主能力一起做 |
| `scroll-view` | keelobj `setClipChildren(TRUE)` | 运行时滚动 ③ |

**查询 API**：`hm_wcmp_query_rect(root, szClass, nIndex, RECT*)` —— 前序第 nIndex 个带该 class 的节点的 keelobj 矩形（回归与宿主定位节点用）

**回归**：新工程 `HMSkinRegressionWcmp`（一次会话一进程，不能和主回归同 exe）：`hm_lib_startup` 传 parking.wxml → 窗口 562×1000（= 375×667 @1.5x）→ connect 258 → WM_SIZE → 定尺节点断言（真实字体，只断言与文字无关的矩形）→ 自己渲染到 DIB 存 `wcmp_parking.png`（供 Mac 侧直接看效果）。`--page <path>` 换页面：门禁另跑一进程加载 **`pages/btntest`**（测试页，资产里）：`<button>` 的矩形、三种外观的**像素**（渲染进 DIB 读回：正常 = 作者背景、按下 = 默认加深、禁用 = 内置灰）、真实鼠标消息驱动状态机（按下 → 抬起发一次 `HMSKIN_EVENT_BTN_CLICK`，禁用的不发）。资产：`assets/parking/` 拷贝 app.json/app.wxss、parking 三件、navigation-bar 三件，post-build 到 `$(OutDir)wcmp\`。`run_regression.cmd` 追加该工程。

**② 实现状态（2026-12-07 重构后，未提交，等用户 code review）**——按上面的 loader 链架构重写完毕，`hm_manifest_wcmp` 里不再有任何 `createObj`：
- 新文件：`wcmp/hm_wxml.h/.cpp`、`loader/hm_manifest_wcmp.h/.cpp`、`HMSkinRegressionWcmp/`（vcxproj + `wcmp_regression_main.cpp` + `assets/wcmp/`（parking 页三件 + navigation-bar 三件 + app.json/app.wxss）+ `assets/wxml/`（lllclient 全部 28 个 wxml，冒烟用））
- 改动：9 个 section loader 的 `load(hm_manifest_xml*)` 槽位换成 `load(hm_manifest_wcmp*)`（wndstyle / popupskin 为空实现）；`hm_wmp_loader_base::createWMP(const hm_wcmp_wmp&)` 类型化入口 + display 的类型化 `_fillWMP` + static / bkgnd / layouttrigger / drawtrigger 的类型化 `_createWMP`；depot 增加按类名查找；`hm_manifest_xml.h/.cpp` **删除**；spike 公开的 `setId` **撤回**、主回归的 `cssspikecase` 删除；`hm_layoutdecoder_css` 改为**拥有** css 树与度量（manifest 对象在 load 返回后即被删）；`CreateManifestData` 加 `CHECK_MANIFEST_FORMAT( hm_manifest_wcmp )`；`hmskin.h/.cpp` 加 `hm_wcmp_query_rect`；`run_regression.cmd` 追加第二个 exe（退出码 = 两个 exe 失败数之和，构建失败 = 100）；`hmskin.vcxproj(.filters)` 登记 4 个新文件（两个回归工程都不在 sln 里，由脚本直接 msbuild）
- 回归 `HMSkinRegressionWcmp`：`wxmlparse`（内联标记的解析器契约 6 条）→ `wxmlsmoke`（28 个真实文件配平）→ `wcmpcase`（`hm_lib_startup` 传 parking.wxml → 窗口 564×1000 → connect 258 → WM_SIZE → 定尺断言 → 改尺寸 → 渲染存 `ARM64/Release/wcmp_parking.png`）
- **门禁（2026-12-07 重构后）**：`build.cmd Debug ARM64` ok；`HMSkinRegression` 108/0（spike 的 13 条已随 `cssspikecase` 删除）；`HMSkinRegressionWcmp` 23/0（28 文件 / 846 元素冒烟）；`REGRESS ALL GREEN`。渲染结果 `ARM64/Release/wcmp_parking.png`：无数据态的 parking 页——导航栏 44px（无标题/返回）、筛选栏 + 搜索框 + 绿色搜索钮、一张空卡片（图片占位）、空状态文案、「没有更多了」；📍 emoji 显示为缺字方框

**② 调试中确认的事实（文字度量，`hm_css_metrics_gdiplus::Measure`）**
- **NULL-DC（屏幕）Graphics 在无桌面的会话里量不了字**：ssh 会话跑门禁，探针实测 `Graphics((HDC)NULL).MeasureString` 返回 status=2（InvalidParameter）宽度 0，内存 DC 上 status=0 → 改为在 `CreateCompatibleDC(NULL)` 上测量；GDI+ 再失败时退假度量的估算公式（GDI `GetTextExtentPoint32` 实测量窄、会截掉末字，已不用）。之前没暴露：主回归的 GDI+ sanity 只断言 `> 0`（padding 就能满足），其余用假度量；wcmp 门禁加了「引擎文字度量返回宽度 > 10」和探针
- **待办（B6，用户定 2026-12-07：选 DirectWrite 取精确步进，排在 ③ 数据绑定等更要紧的事之后做；做之前先在回归探针里加 GenericTypographic 的量宽数据作对照）：GDI+ 度量残差**——2 字中文标签 @14px 量出 34 逻辑 px（实际 28，+20%），排版标志（NoFitBlackBox/NoClip/NoWrap）压不下来；换成 GDI `GetTextExtentPoint32` 又量窄（盒子装不下，DrawString 截掉末字，PNG 实测）→ **暂保留 GDI+ 度量，真实字体下文字盒子偏宽**；精确步进的取法（MeasureCharacterRanges / DirectWrite）待定，回归里文字相关的盒子给 12px 容差。**已改用 `MeasureCharacterRanges`**（探针实测，14px：「全部」MeasureString 33.5 → CharacterRanges 31.0，应 28；6 字 91.2 → 87.0，应 84）——比原来少 2.5~4px，仍恒定多约 3px
- **Unicode 工程里 `main( int, TCHAR** )` 收到的是窄字符串**——MSVC 只认名字叫 `wmain` 的宽入口；命令行参数要宽字符必须写 `wmain`（`--show` 一度因此不生效）
- 工厂 `createObj<T>( 1 )` 传 int 字面量会推导成 `init_param_type` 重载（`new T(1)`）→ id 必须是 unsigned 变量
- 回归工程用 GDI+ 存 PNG 要显式链 `gdiplus.lib`；`_T()` 不能嵌套拼接（每段各自 `_T("...")` 相邻即可）

**怎么在桌面上看页面（2026-12-07）**：一个进程只能有一次皮肤会话，所以页面有自己的宿主——`HMSkinRegressionWcmp.exe --show [秒]`（真实窗口 562×1000 px = 375×667 @1.5x，消息循环，秒数 > 0 自动关闭）；双击 **`tools\show_wcmp.cmd`** 即可（在 VM 桌面上双击，远程会话没有 window station）。门禁里用 `--show 2` 无头跑一遍这条路径（失败退出码 +100；退出码 2 = 窗口不可见——第一版宿主忘了 `ShowWindow`，无头检查只验证到「能建、能关」，所以现在显式问 `IsWindowVisible`）。demo.exe 里「点按钮打开 parking 页」只能做成拉起这个宿主进程（要改 demo 清单 + demo.cpp），待定。`--show [秒] [页面]`：参数是数字 = 自动关闭的秒数，否则是页面（路径，或 `wcmp\pages` 下的页面名）；双击 **`tools\show_wcmp_button.cmd`** = 按钮测试页（按住蓝按钮变深、灰按钮禁用且点击无效，事件回显在控制台）。**2026-12-07 用户在 VM 桌面上亲眼确认页面已显示**（评价：「细节很多不太好，但总算出来了」）——② 的功能目标达成，进入 code review；视觉细节待用户列清单后逐项修。目前看到的是无数据态：卡片无文字/图片、不能滚动、点击无响应（③）；文字盒子偏宽（见下）。

**未定项**：designWidth 常量 375；button/input 降级为 static。

## 5. 待用户确认

- 数据接口（③）：参考小程序 `setData` / 数据绑定的形态
- 窗口与 rpx 的关系：固定逻辑尺寸拉伸 vs 随窗口重排（①' 之后决定）
- `hm_layoutdecoder_css` 现放在 `hm_layout_decoders.*`（frame 头引用了 wcmp 类型）；若在意分层可移到 `wcmp/`

## 6. 不在本阶段
数据绑定求值 / 列表 / 事件（③）；编辑框 WMP、button 的 hover/按下态；`image` 的 `mode`；圆角与阴影渲染（样式值已保留）；多行文字换行与省略渲染；wrap 多行 flex；grid / table；动画、过渡
