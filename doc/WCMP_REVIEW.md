# WCMP 自审记录（2026-12-07）

> 范围：①' 适配层 + ② `hm_manifest_wcmp` 的**全部未提交改动**（47 个文件，见 `git status`）。方法：逐文件重读，每个函数 / 变量问三件事——数据从哪来、谁拥有谁释放、注释是否还是真的；再用 grep 交叉验证「谁创建 / 谁调用」（例如全引擎只有两处创建 keelobj）。
> 结果（A16 含闪烁修复后门禁：`build.cmd Debug ARM64` ok、`HMSkinRegression` 108/0、`HMSkinRegressionWcmp` 24/0 + 按钮页 25/0。button 实现后门禁：`build.cmd Debug ARM64` ok、`HMSkinRegression` 108/0、`HMSkinRegressionWcmp` 24/0 + 按钮页 22/0）。直接修了 15 处（A），**14 个问题需要你拍板（B）**，其余核对无误（C）。门禁在 A 全部落地、B1 实现后重跑：`build.cmd Debug ARM64` ok、`HMSkinRegression` 108/0、`HMSkinRegressionWcmp` 24/0。
> 进度：**B1-B14 全部拍板（2026-12-08 清零）**——已实现：B1 B2 B3 B10；关闭 / 接受现状：B4 B5 B7 B13；排进后面：B6（DirectWrite，③ 之后）、B8/B9（样式隔离，③ 之后）、B12（查询 API，随 ③）、B11 / B14（④）。button 实现后门禁：108/0 + 24/0 + 22/0（按钮页 6 条）。
> 2026-12-07 用户新定总原则：**行为向原生微信小程序靠齐，核心不变**。据此 B8（样式隔离）、B14（rpx 随视口）从「暂缓」变为「要做」（排在 ③ 之后 / ④），B10 / B11 以微信行为为规格。

## A. 已直接修复（不需要确认）

| # | 文件 | 问题 | 严重度 | 修法 |
|---|---|---|---|---|
| A1 | `hm_css_layout.cpp` `Measure` | 改用 `MeasureCharacterRanges` 时把「宽度封顶在可用宽度」丢了（假度量有封顶，GDI 兜底也有）——真实字体下文字盒可能超出可用宽度 | **高** | 补回 `dblMaxW` 封顶 |
| A2 | `hm_css_layout.cpp` `Measure` | GDI 兜底（`GetTextExtentPoint32`）从未在门禁里走到，而之前实测它量窄、会截掉末字 | 中 | 兜底改为假度量的确定性估算公式（ASCII 0.5em / 其余 1em），删掉未实证的 GDI 路径 |
| A3 | `hm_loader_wmp.cpp` / `hm_loader_rawpic.cpp` | `background: url(..)`（不带颜色）**永远不渲染**：条件多要求了 `m_bBackground`，而 wxss 解析里 url 分支不置这个标志 | **高**（功能缺失） | 只看 `m_strBackgroundImage` 是否非空 |
| A4 | `hm_wxml.cpp` `hm_wxml_load_page` | 公开 API 没校验 `.wxml` 后缀就 `size() - 5` | 低 | 后缀守卫 |
| A5 | `hm_wxml.cpp` `_LoadComponents` | `usingComponents` 的值若不是字符串，jsoncpp `asString()` 抛异常，加载链无 try/catch = 崩 | 中 | `isString()` 守卫 |
| A6 | `hm_wxml.cpp` `_ParseChildren` | 正文里的裸 `<`（本应 `&lt;`）被解析成一个空标签元素 | 低 | 空标签名 → 当作文本 |
| A7 | `hm_wxml.cpp` `_ParseChildren` | `wx:elif` / `wx:else` 不处理：无数据时 if 分支与 else 分支**同时渲染**；`hidden` 不处理 | 中 | 按兄弟链实现（前分支已取则跳过；无数据的表达式视为已取）、`hidden`（裸属性 / 字面量 true 隐藏）；回归加 1 条；28 文件冒烟元素数 846 → 622（被正确丢弃的分支） |
| A8 | `hm_layout_decoders.cpp` `_CssApplyTree` | `%` padding 的数值（如 5）被当成 5px 累加进子元素原点 | 低（parking 页没有） | 仅 px 单位才累加 |
| A9 | `hm_manifest_wcmp.h` | 残留无用 include（`<map>`、`hm_css_layout.h`） | 低 | 删除 |
| A10 | `hm_manifest_wcmp.cpp` `_prepare` | `hm_wxml_parse` 返回值被忽略：页面标记不配平时无任何痕迹 | 低 | 留 `OutputDebugString` 面包屑，继续用已解析部分 |
| A11 | `hm_loader_keelobj.cpp` | `HM_WCMP_KEELOBJID_BASE` 定义在 .cpp，违背「id 约定只在 `hm_wcmp_ids.h` 一处」 | 低 | 挪到 `hm_wcmp_ids.h` |
| A12 | `HMSkinRegression/regression_main.cpp` | spike 删除后残留 5 个无用 include | 低 | 删除 |
| A13 | `hm_css_layout.h` / `WCMP.md` | 注释与文档过期：度量实现描述、「借用指针」（现为解码器拥有）、「需公开 setId」、「失败退 GDI」、「进行中」 | 低 | 全部同步 |
| A14 | `wcmp_regression_main.cpp` | filter-item 容差 12px 是为旧度量留的 | 低 | 收紧到 8px |
| A16 | `hm_wmp_button.cpp` 鼠标处理 | 三处直接画鼠标移入 / 移出的即时反馈写死了「悬停」「正常」态，绕过了 `_getCurState()` 的优先级：禁用按钮移上去闪悬停外观、移出后变回**正常外观**（直到下次重绘）。原有行为，以前禁用标志从不置位所以没人碰到；用户 2026-12-08 问「禁用按钮鼠标滑上去是不是应该没效果」时核实发现 | **高** | 先改成按优先级画；用户实测发现禁用按钮移入 / 移出**闪烁**（即时反馈是直接往屏幕画，和离屏合成的字抗锯齿不同；会变色的按钮看不出来，「什么都不该变」的禁用按钮就露馅）→ 最终：**禁用按钮在鼠标消息里根本不画**（吃掉点击、不置状态、不重绘；运行期禁用时清掉进行中的按下 / 悬停标志）；回归加移入 / 移出。遗留的打磨项：按钮的即时反馈仍是直接画（引擎原有），Enabled 按钮悬停时文字抗锯齿会瞬间不同——可改为 InvalidateRect 走合成重绘，需在 demo 的 GUI 测试里验证 |
| A15 | `hm_css_layout.cpp` `_Layout` | flex 收缩是单遍的：某项碰到最小尺寸被钳住后，剩余赤字没有再分给其他项，容器溢出「被钳项给不出的量」（宿主节点做 flex 项时 +2.7px）——① 遗留 | **高** | 按 CSS 规范改成「冻结-重分配」循环 |

## B. 需要你确认（回来逐个过）

每条：现象 → 风险 → 选项 → 我的建议。

**B1.（已拍板并实现：方案 b）自定义组件的宿主节点。** 2026-12-07 用户选 (b)：使用处标签 = 宿主节点，组件根挂其下，`:host` 选择器支持；顺带暴露并修复了 flex 收缩单遍算法的溢出（A15）。它带来的好处留到 ③ 做组件事件时用具体例子讲给用户。原文： 微信里 `<navigation-bar class="x">` 本身是一个节点（使用处的 class / style 在它上面），组件 wxml 的根是它的子节点。我现在把 class / style 直接合并到组件根、不建包裹元素。风险：当组件根带 flex 属性（`.weui-navigation-bar { flex: none }`）而宿主节点才是 flex 项时，布局会差一层。选项：(a) 保持合并；(b) 建一个宿主节点（display 需实证：微信文档说自定义组件宿主默认 `display: inline`）。建议：先在微信开发者工具里看 parking 页的节点树，再定。

**B2.（已拍板并实现：加短路）`applyRect` 矩形不变时跳过通知。** 每次重排对全树 `applyRect`，每个 keelobj 都 POSCHANGED → 桥接 KEELOBJ_POSCHANGED → 订阅的 WMP 失效重绘。加 `EqualRect` 短路可避免无谓重绘；风险是某观察者依赖「至少通知一次」（首次矩形从 0 变化时仍会通知，我认为安全）。建议：加。

**B3.（已拍板并实现：两个分支都加预检）重号是崩不是加载失败。** 工厂 `createObj` 重号直接 `throw`，加载链无 try/catch。今天不会重（keelobj 只在 wcmp loader 一处创建），但 JSON 分支同样暴露（原有行为）。建议：wcmp keelobj loader 创建前 `getObj` 预检 → `HM_LOADER_FAIL`；JSON 分支是否同样处理由你定。

**B4.（已关闭：事件不靠 id）keelobj id = 1000 + 文档序号，对宿主不稳定。** 调研微信：`bindtap` 的属性值是方法名、监听器挂在节点上、身份靠 `data-*` → `e.currentTarget.dataset`，`id` 只用于选择器查询（lllclient 211 个绑定只有 9 个写了 id，parking 页 0 个）。→ ③ 的事件模型照此：节点记「事件类型 → 处理函数名 + data-*」，点击时把「名字 + 求值后的 dataset」报给宿主；keelobj id 保持内部。原文： 页面插一个元素，后面 id 全移位。今天 id 是内部事（宿主用 `hm_wcmp_query_rect` 按 class），但 ③ 做 `bindtap → keelobj id 事件` 时必须有稳定标识。建议：③ 时从 wxml 的 `id` 属性推导，现在不改。

**B5.（已拍板：接受哈希，记录风险）字体 / 图片 id 是 24 位哈希。** 碰撞概率极低（十来个字体 ~1e-6）但非零，且碰撞是静默共用（两张图显示成同一张）。备选是登记顺序 id——又回到「谁来登记」。建议：接受哈希，文档记录风险。

**B6.（已拍板：选 (b) DirectWrite，排在更要紧的事（③ 数据绑定等）之后做）文字宽度残差。** `MeasureCharacterRanges` 仍恒定多约 3px/串（「全部」31 vs 应 28），文字盒比真机宽约 10%。选项：(a) 接受；(b) 上 DirectWrite 取精确步进（工作量中等，D2D 后端已有 DirectWrite 依赖）；(c) 按串减常数（不推荐）。建议：先 (a)，视觉打磨时如果嫌宽再 (b)。

**B7.（已拍板：保持现状）页面皮肤的 DrawTool 固定 GDI+。** JSON 清单按 WMP 配 `DrawTool`，页面没有这个概念。宿主可用 `hm_set_drawtool_all` 整体覆盖。是否需要在 `hm_startup_param` 里给个默认后端？建议：暂不。

**B8.（已拍板：要做，排在 ③ 的数据与事件之后、视觉打磨之前；B9 随之解决）组件样式不隔离。** 所有 wxss（app / 各组件 / 页面）合进一张表，按先后覆盖；微信默认组件样式隔离，同名类互不影响。风险：两个组件各有 `.title` 时后者覆盖前者。选项：解析时按文件归属加作用域前缀（中等工作量）。建议：③ 之后再评估（parking 页没冲突）。

**B9. 组件 wxss 层叠顺序 = `usingComponents` 键的字母序**（jsoncpp `getMemberNames()` 排序），不是声明序。影响极小，且只有 B8 做了才有意义。建议：随 B8。

**B10.（已拍板：input 暂不做；button → `hm_wmp_button`，2026-12-08 已实现并通过门禁）`<input>` 的 placeholder 被当正文渲染**（同色、参与对齐），`button` / `input` 降级为 static。已知，③/④：编辑框 WMP、hover 态。

**B11.（已拍板：排进 ④）页面配置与 tab 栏未读。** 页面 json 的 `navigationBarTitleText` / `backgroundColor` / `enablePullDownRefresh`、app.json 的 `tabBar` / `custom-tab-bar` 都没处理——所以导航栏没标题、底部 tab 栏缺失（页面为它留了 50px 的 padding）。④。

**B12.（已拍板：③ 做事件时一起定）`hm_wcmp_query_rect` 的名字与查询方式。** 现在按 class + 文档序号。是否要按 wxml `id` 属性 / tag 查？名字保持 `hm_wcmp_*` 还是 `hm_page_*`？建议：③ 做事件时一起定（和 B4 相关）。

**B13.（已拍板：以后再拆）预览宿主寄居在回归 exe 里**（`HMSkinRegressionWcmp.exe --show`）。是否拆成独立宿主工程（将来 demo 的按钮拉起它）？建议：等功能稳定再拆。

**B14.（已拍板：要做，排进 ④——按微信行为 rpx = 视口宽度 / 750，窗口变宽时随视口重算）designWidth 固定 375、vh 固定 667。** 窗口变宽时 rpx 不随视口重算（`hm_wxss_compute` 只在建树时跑一次）。已知，④。

## C. 核对过、认为没问题的要点

- `hm_layout_obj::applyRect`：写矩形 + POSCHANGED；css 子节点没有解码器，`calcPosition` 的滚动偏移不参与（③ 做滚动时要一起设计）
- `hm_layoutdecoder_css`：拥有 css 树与度量（析构释放；manifest 对象在 load 返回后即被删，所以不能借用）；视口来源（有参照用参照，页面皮肤直接用客户区）；逐边取整；根走 `setOutObjRect`、子节点走 `applyRect`
- `hm_manifest_wcmp`：`isAvailable`（后缀 + 存在）、`visit` 只 prepare 一次、`resolvePath`（`/` 相对工程根）、`detachCssRoot`、前序索引（父在子前）；析构兜底释放未接管的树
- `hm_wcmp_ids`：各 id 段互不相交且分属不同工厂；工厂的自动分配基准（`s_objIdBase`）不会被页面 id 干扰，且全引擎没有自动分配 id 的调用；keelobj id 在其唯一需要唯一的范围（本会话的工厂）内严格唯一
- loaders：font / color / rawpic 遇到新的才创建、已存在跳过；wmp 的层序（背景图 → 背景色 → 图片 → 文字）、类名随内容；keelobj 的父子映射、trigger 必需 / 表面可选
- WMP 家族：类型化入口 `_createWMP → _setId → _fillWMP`，失败返回 NULL；display 的 district 0 对 static / bkgnd 都成立
- `hm_startup_param` 新字段带默认值 258，现有宿主源码兼容；`hm_uicfg` 同步
- `hm_wcmp_query_rect`：空指针 / 负索引 / 未知类 / 无页面 → false
- jsoncpp 用于小程序的 json 配置（你已澄清）；WXML 不用 XML 库（expat 实测 27/28 不合法）
- 测试：`wmain` 入口、`--show N` 自动关闭、可见性断言只在交互运行判定、PNG 落盘；回归源码纯 ASCII
- 字体：`font-family` 进文档、`hm_css_resolve_font_family` 取第一个已安装、默认字体全引擎唯一常量；度量缓存键含 face
