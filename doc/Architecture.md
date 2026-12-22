# hmskin 核心框架架构

> Win32 换肤库：hook 已有窗口 + GDI/GDI+ 自绘 + JSON manifest 声明式皮肤。  
> 本文面向扩展开发者：各系统如何协作、每个核心基类的虚函数契约（派生类必须  
> 实现什么、参数语义）。签名照抄头文件，行号锚点可回溯源码。

## 1. 分层总览

```
┌──────────────────────────── 宿主进程 ────────────────────────────────────┐
│  hm_lib_startup( manifest 路径, DPI )            hmskin.cpp              │
│    └─ hm_uiroot（会话聚合根: 7 工厂/表 + hm_uicfg 会话配置               │
│       + 宿主事件出口 m_pEventListener,单会话守卫）    hm_uiroot.h        │
│        └─ hm_manifest_loader（10 个 section loader 链,顺序敏感）          │
│                                                                           │
│  ┌─ 窗口接管层 ──────────────────────────────────────────────────────┐   │
│  │ hm_rs_hwnddepository（PropId ↔ HWND 窗口登记簿）                  │   │
│  │ msg_sink_i / MsgDispatcher（消息汇 + 派发器,观察者序派发）         │   │
│  │ hm_wndctrl_popup: 引擎弹窗 HWND（hm_wndctrl_base 派生:注册类+创建）│   │
│  │ hm_hs_apihook: 通用 API 补丁工具（现用于 user32!TrackPopupMenu）   │   │
│  └────────────────────────────────────────────────────────────────────┘   │
│  ┌─ 绘制树层 ────────────────────────────────────────────────────────┐   │
│  │ hm_keel_obj（树节点: doDrawAll 递归/dirty 剔除/clipChildren）      │   │
│  └────────────────────────────────────────────────────────────────────┘   │
│  ┌─ 布局层 ──────────────────────────────────────────────────────────┐   │
│  │ hm_layout_obj（位置容器,subject+observer 双角色）                  │   │
│  │ hm_layoutdecoder_i + 5 派生（clientarea/wndarea/corner/dock/offset）│  │
│  │ coordinate_system_hwnd（client/window 双型坐标系）                 │   │
│  │ hm_pos_decoder_i + dock/slider/offset（WMP 内部微布局）            │   │
│  └────────────────────────────────────────────────────────────────────┘   │
│  ┌─ WMP 层（消息处理器 = 控件行为）───────────────────────────────────┐  │
│  │ hm_wndmsgprocessor_i（基类 + MSGBIND 宏族）                        │   │
│  │ hm_wmp_display（显示基类: district/showobj/三档缓冲/leave 跟踪）   │   │
│  │ 具体控件: bkgnd/static/button/checkbox/radio/scrollbar/            │   │
│  │           scrollview(编排)/msgout(自持滚动,内嵌 hm_scroll_core)/   │   │
│  │           tab/rootmenu/popupmenu/movewnd/drawtrigger/            │   │
│  │           layouttrigger/page( 页面控制器: 重渲染 )                │   │
│  │        wcmp: hm_wxss( WXSS 解析/层叠 ) → hm_css_layout( flex )     │   │
│  │              hm_wxml( 结构 ) + hm_wxss_expr( 绑定求值 )            │   │
│  │              → hm_wcmp_doc( 文档: 树 + 样式表 + 数据, bind )       │   │
│  └────────────────────────────────────────────────────────────────────┘   │
│  ┌─ 资源层 ──────────────────────────────────────────────────────────┐   │
│  │ hm_rs_uires_i（抽象资源,继承 subject,广播 CONTENTCHANGED）         │   │
│  │   └─ text / pic / color                                           │   │
│  │ hm_rs_rawres_pic/font/color（引用计数原资源,hm_cmn_refcnt）        │   │
│  └────────────────────────────────────────────────────────────────────┘   │
│  ┌─ 绘制后端层（Visitor）─────────────────────────────────────────────┐  │
│  │ hm_ps_drawtool_i → gdi / gdiplus / d2d(混合后端) 三实现            │   │
│  └────────────────────────────────────────────────────────────────────┘   │
│  ┌─ 事件层 ──────────────────────────────────────────────────────────┐   │
│  │ cmn::hm_cmn_subject / hm_cmn_observer_i（Register 非幂等!）        │   │
│  │ hm_event_defs.h（17 个事件,全部 observer 总线 id,p1/p2 逐条注释）                        │   │
│  │ hmskin_event_listener_base（宿主事件监听面）                       │   │
│  └────────────────────────────────────────────────────────────────────┘   │
│  公共 API: hmskin.h 32 函数正门（宿主只说 manifest id,不碰引擎内部）      │
└───────────────────────────────────────────────────────────────────────────┘
```

## 2. 启动装配线

```
宿主: hm_lib_startup( &param(实例/监听器/DPI), "demo.hm.manifest", &pRoot )
  （页面皮肤: 清单是一个 .wxml = 单页程序, 或小程序的 app.json = 程序, 入口页 pages[0];
   运行期 hm_page_show 按需建页、常驻——doc/WCMP.md §10）
  ├─ 单会话守卫（第二次 startup 拒绝）
  ├─ new hm_uiroot → 工厂/表 + hm_uicfg 就位（m_cfg.m_dblLayoutScale 按 DPI 定标；
  │   m_pEventListener 仅供 WMP 装载期注入,uiroot 自身不调用）  hm_uiroot.cpp:12
  └─ hm_manifest_loader::load → 10 个 loader 顺序执行（顺序敏感!）
       src/win/loader/hm_manifest_loader.cpp:45-52
       wndstyle → popupskin → coordinatesystem → rawpic → font → color
       → WMP（必须在 keelobj 之前）→ msgsink → keelobj
         ├─ WMP loader: WMPClsName 匹配 → 工厂 createObj → _fillWMP
         │   （DistrictObjs/DrawTool/BufStrategy 填充;showobj 经
         │     pushShowObj 代理入区 + 挂 CONTENTCHANGED 订阅）
         └─ KeelObj loader: 逐条目 createObj → WndMsgSource 绑定
             → ParentKeelObjId 挂树 → LayoutObj(CSId+decoder,DPI 咽喉点
             乘 scale) → WMP 数组挂载 + RegEvts
       页面皮肤( wcmp )的重渲染 = 同一个入口的另一个重载
       hm_manifest_loader::load( manifest*, uiroot ): 用 init() 那张登记表把文档
       再访问一遍, 每个 load( hm_manifest_wcmp* ) 写成「对账」( hm_wcmp_render )
  ├─ hm_wndpropid_connect( pRoot, hWnd, PropId )     窗口登记
  │    → depository 记 PropId↔HWND → 窗口级消息 sink 激活
  └─ hm_lib_enable_trackpopupmenu_hook 可选开弹窗接管

销毁: hm_lib_shutdown —— keelobj 工厂先死(析构解 WMP 订阅) → WMP 工厂后死
```

**装载契约**（hm_manifest_loader）：

- **顺序依赖**：rawpic/font/color → WMP——WMP 的 DistrictObjs 装载期即解析 RawPicId，
  `FontId`/颜色键要查字体/颜色表；WMP + MsgSink → keelobj——keelobj 装载按 id 从工厂
  `getObj` 取 WMP 并绑 WndMsgSource
- **section 必选语义**：除 `PopupSkin`（可选，缺失 = 引擎弹窗禁用）外全部必须声明；
  数组允许为空，节缺失即整装载失败
- **失败行为**：混合体制——资源节（rawpic/font/color 等）逐项 fail-fast；WMP 节逐项
  容错（坏条目跳过、装载继续）。所有失败点经 `HM_LOADER_FAIL`/`HM_LOADER_SKIP` 输出
  file:line 面包屑（Release 亦留痕，OutputDebugString）


## 3. 运行时核心流程

### 3.1 消息流

```
HWND 消息 → skin hook → MsgDispatcher（按 orderWndMsg 注册序遍历观察者）
  → hm_keel_obj::update(HM_EVENT_WND_MSG)              hm_keel_obj.cpp:51
     ├─ 可见链校验（父链上任意隐藏即整树忽略消息）
     ├─ notifyWndMsg → 本节点 WMP 链 doWndMsg（MSGBIND switch 分发）
     ├─ _doWndMsg: 逐 WMP doWndMsg( pKeelObj, CWPSTRUCT*, WNDPROCPARAM* )
     └─ pParamWndProc->m_flagEatMsg & DISABLE_OTHER_MSGOBSRV → *pbContinue=false
        截断后续观察者（如滚动条拖动吃掉鼠标消息）
  观察者按「进入派发时的数量」下标走: 派发中途可以有观察者加入（ hm_page_show 从页面
  事件的处理函数里建页, 新页的 keelobj 就地注册——它们不收这条消息）, 离开仍禁止（教训 #18）
```

`CWPSTRUCT*` = 原生消息五元组包；`WNDPROCPARAM*` = 处理回写通道  
（`m_flagEatMsg`/`m_lRes`）。派发栈内禁拆除（sink 迭代器悬垂——教训 #18）。

### 3.2 绘制流（WM_PAINT → 像素）

```
WM_PAINT → hm_wmp_drawtrigger（根 WMP,自绘接管）
  → 根 keelobj doDrawAll( hDC, hWnd, prcDirty )        hm_keel_obj.cpp:512
     递归每个节点:
       ├─ 不相交 prcDirty → 整子树剔除（性能: 工作量随损伤面积而非控件数）
       ├─ clipChildren 置位 → SaveDC + IntersectClipRect(自身 rect)
       │    + 圆角( setClipRadius ) → ExtSelectClipRgn( 圆角区域,按当前矩形缓存 )
       ├─ _doDrawSelf → Notify(HM_EVENT_DRAWSELF, HEDSPARAM*)
       │    └─ 挂在该 keelobj 的显示 WMP 收到 → _drawWithStrategy
       │         BUF_NONE     直画目标 DC
       │         BUF_ALLOC    交互绘制: 临时位图合成后单次 blit
       │         BUF_CACHE_SIZE 真像素缓存: 干净=单次 blt,脏=重渲
       │         hm_wmp_display.cpp _drawWithStrategy
       │    → _render( hDC, rcCanvas )（控件唯一必须实现的渲染方法）
       │    → district->show → showobj->show → uires->show
       │       → drawtool->draw( hDC, rc, 资源 )（Visitor 后端分发）
       └─ _doDrawChildKeelObjs → Notify(DRAWSUBOBJS) → 子节点递归
```

### 3.3 失效/缓存流（文字变更为例）

```
宿主 hm_wmp_set_text(root, keelobjId, wmpId, text)      hmskin.cpp
  → 定位 WMP 首个 text uires → setText
  → hm_rs_uires_text 广播 HM_EVENT_UIRES_CONTENTCHANGED（基类级契约）
  → hm_wmp_display::_uires_observer::update              hm_wmp_display.cpp:17
  → invalidateBuffer()（m_bBufDirty=TRUE）
  → 下一次绘制走重渲而非缓存 blt
订阅建立时机: pushShowObj 代理压 showobj 时（loader 路径全覆盖）
```

### 3.4 交互流（checkbox 点击为例）

```
WM_LBUTTONDOWN →（消息流 3.1）→ checkbox WMP MSGBIND → _OnLButtonDown
  → 翻 check 态 → Notify(HM_EVENT_WMP_STATECHANGED)
  → 宿主 keelobj 收 → InvalidateRect(自身 rect)     hm_keel_obj.cpp:109
  → paint 周期重绘
  → 同路径再 Notify(HMSKIN_EVENT_CHECKBOX_CLICK) → 宿主 event_listener
```

### 3.5 布局流

```
窗口尺寸变化（layouttrigger WMP 收 WM_SIZE）
  → 根 layout calcPosition()
  → decoderLayout()（本节点 decoder 求 rect）
  → Notify(LAYOUT_POSCHANGED) → 子 layout 收（观察 ref）→ 级联 calcPosition
  → 宿主 keelobj 桥接为 KEELOBJ_POSCHANGED，WMP 经 RegEvts 感知
drawtrigger 收同一条 WM_SIZE: 扩内存画布 + InvalidateRect( NULL )——整个客户区
  都随布局变了,不只新露出的部分( 宿主窗口类不必带 CS_HREDRAW / CS_VREDRAW )
坐标系: coordinate_system_hwnd CSH_CLIENT/CSH_WINDOW 双型
  mapPosition( 目标 HWND, 目标型, &rc ) 跨窗映射（MapWindowPoints NC 感知）
```

### 3.6 弹窗接管（可选）

```
宿主 TrackPopupMenu( ... ) → hm_hs_apihook（通用补丁工具）拦截
  → hm_lib_popupmenu_show
     ├─ hm_wndctrl_popup 建无框弹窗（wndctrl_base 派生:注册类+创建,
     │  hook 层只管 API 语义）
     ├─ HMWM_BINDMENU 绑 HMENU+属主 → popupmenu WMP 自适尺寸自绘条目
     │  （越出监视器工作区时锚点翻转为右/下对齐,原生行为）
     └─ 模态泵至弹窗关闭 → 选中项以原生 WM_COMMAND 回投宿主 → 宿主零弹窗代码
```

## 4. 核心基类虚函数契约（扩展点）

### 4.1 hm_wndmsgprocessor_i —— WMP 基类（inc/win/wmp/hm_wndmsgprocessor_i.h:16）

继承 subject+observer 双角色。两个纯虚（**必须实现**，但实务用宏生成）：

| 签名                                                                                                             | 参数语义                                                                                 | 派生类义务                                       |
| -------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------ | ------------------------------------------- |
| `virtual void doWndMsg( hm_keel_obj* pKeelObj, CWPSTRUCT* pWP, msg_sink_i::WNDPROCPARAM* pParamWndProc ) = 0;` | pKeelObj=宿主节点（WMP 挂在它身上,几何/可见性从它查）；pWP=原生消息；pParamWndProc=回写通道（置 `m_flagEatMsg` 吃消息） | 按 pWP->message 分发到处理函数                      |
| `virtual void getWndMsgs( msg_container_type& containerWndMsg ) = 0;`                                          | 出参=本 WMP 需要订阅的消息 id 列表                                                               | 声明关心的消息（keelobj::pushbackWMP 时据此向消息源 order） |

**宏族**（声明用 `DECLARE_MSGBIND()`，实现用 `MSGBIND_BEGIN(cls) MSGBIND(WM_X,_OnX) ... MSGBIND_END()` +  
`ORDERWNDMSG_BEGIN(cls) ORDERWNDMSG(WM_X) ... ORDERWNDMSG_END()`）。  
基类 `update()` 带默认空体：显示类控件覆写它收 DRAWSELF 等引擎事件。

**清单种类**（2026-12-12）：`getManifest()` = 哪种清单建出了这个 WMP——`HM_WMP_MANIFEST_JSON`（默认）/ `HM_WMP_MANIFEST_WCMP`，由建它的 loader 入口设置（`hm_wmp_loader_base::createWMP( const hm_wcmp_wmp&, … )` 把页面皮肤的每一个 WMP 统一设成 WCMP；`_setManifest` 是 protected，只有 loader 基类这个 friend 调）。WMP 在**自己要通知宿主的地方**据此决定：JSON = 被换肤窗口上的一个控件，照发 `HMSKIN_EVENT_*` 给宿主监听、照发原生控件消息（`WM_COMMAND` 等）给父窗口；WCMP = 页面皮肤，**WMP 不单独通知宿主（两类都不发），只有页面控制器上报**（`HMSKIN_EVENT_PAGE_EVENT`）。新控件接进页面皮肤时在各自的通知点做同样的判断，不要加控件自己的开关。

### 4.2 hm_wmp_display —— 显示控件基类（inc/win/wmp/hm_wmp_display.h:71）

继承 WMP 基类，加绘制缓冲框架。两个纯虚：

| 签名                                                                                         | 语义                                                                                                            |
| ------------------------------------------------------------------------------------------ | ------------------------------------------------------------------------------------------------------------- |
| `virtual void _createDistrictObjs() = 0;`（protected）                                       | 构造期建 district 分区（new hm_districtobj + \_setDistrictObj(id,...)）。district = 绘制分区（背景/三态区等），manifest 可再填 showobj |
| `virtual void _getAllDistrictId( district_id_container_type& containerIds ) = 0;`（private） | 报告全部 district id（资源 load/unload 遍历用）                                                                          |

可选覆写：

- `virtual void _render( HDC hDC, const RECT& rcCanvas ) {}` —— **自绘控件的唯一渲染方法**  
  （默认空； district/showobj 驱动的控件可不覆写）
- `virtual void update( ... )` —— 覆写收 `HM_EVENT_DRAWSELF`（HEDSPARAM* 带 DC/画布/layout），  
  漏斗进 `_drawWithStrategy`
- 架子方法：`drawSelf(pKeelObj,hWnd)`（交互重绘入口）、`setBufStrategy/invalidateBuffer`、  
  `armMouseLeaveTracking/onLeaveArrived`（悬停离开跟踪,派生 \_OnMouseLeave 首行必调 onLeaveArrived）、  
  `pushShowObj(idDistrict, pShowObj)`（框架 push = 存储+uires 事件订阅）

### 4.3 hm_keel_obj —— 绘制树节点（inc/win/frame/hm_keel_obj.h:13）

**全部虚函数带默认体（可选覆写）**——树机制由基类承担：

- `update()`：事件中枢（WND_MSG 路由/DRAWSUBOBJS 递归驱动/LAYOUTOBJ_CHANGED 重绑/  
  WMP_STATECHANGED 失效）
- `pushbackWndMsgNeed()`：消息需求收集（含子树+自有 WMP）
- 运行期属性（非虚）：`setVisible` / `setClipChildren` / `setClipRadius`（裁子元素的圆角，GDI 区域按当前矩形缓存、析构释放）
- 构造 protected + friend 工厂（只能经 KEELOBJ 工厂创建）

### 4.4 滚动:hm_scroll_core + hm_wmp_scrollview + hm_wmp_msgout

纵向滚动的状态机抽成纯类 **hm_scroll_core**(inc/win/wmp/hm_scroll_core.h):viewport/extent/top、
钳位、`isAtBottom`(+2px 容差)、`onExtentGrown(nExtentH)`(对**增长前**的 extent 判贴底 → setExtent →
贴底则 scrollTo(maxTop),否则保位 = 免打扰)、`scrollTo()->moved`、`syncBar(bar, barKeelObj)`
(范围 = 溢出像素、值 = top、滑块定长或视口/内容比例下限 MinThumb)。宿主 WMP 自己订阅输入并
转调 `scrollTo`;bar 的 TRACKTHUMB_MOVED 按值转发(HETMPARAM 堆分配即删,不得缓存)。

**hm_wmp_scrollview**——静态子树滚动(整棵 manifest 子树平移),非 keelobj 子类:

```
viewport keelobj  ( ClipChildren:true, 挂 hm_wmp_scrollview, RegEvts:[11]=KEELOBJ_POSCHANGED )
  ├─ content keelobj   ( LayoutScroll:true → 滚动 = layout 滚动偏移平移整棵子树 )
  └─ scrollbar keelobj ( hm_wmp_scrollbar 通常 dock 右;bar 条内滚轮走它自己的细步 )
```

- 接线全声明式: `ScrollViewCfg{ScrollBarWMPId, ContentKeelObjId, BarKeelObjId?,  
  ContentWMPId?, ContentExtent{W,H}?, ArrowLen, MinThumbLen, FixedThumbLen?,  
  LayoutScroll, WheelStep}`( loader 已 DPI 缩放;WMP 节先于 KeelObj 节解析 → id 懒解析)
- WMP 只做胶水:事件订阅/keelobj 解析/失效/平移,纵向状态全部委托内嵌 core
- 滚轮: 绑 WM_MOUSEWHEEL,命中用**消息 lParam 坐标**(真实/合成输入一致),bar 条内让位
- 关停契约: **被引用 WMP id( bar/内容 )必须小于自身 idWMP**——WMP 工厂按 id 升序销毁,  
  被引用者先死、其 ~subject::EraseAllRegister 自动清订阅;本类析构不回触任何指针  
  ( loader assert 双保险 )
- 已知时序坑(已修): 装载期 layout calcPosition 的 POSCHANGED 早于同条目 WMP 的 RegEvts  
  注册 → 编排器可能错过首次布局 → 懒接线成功后自补一次 `_recalcFromViewport`  
  ( m_bRangeBound ),宿主零依赖

**hm_wmp_msgout**——聊天消息列表(doc/MsgOutEditor.md),**自持滚动**(组合 core,绕开菱形继承
与 MSGBIND 单链):一个 WMP 挂在视口 keelobj 上,**没有内容 keelobj、没有事件总线往返**。

```
viewport keelobj  ( ClipChildren:true, 挂 hm_wmp_msgout, RegEvts:[6,11] )
  └─ scrollbar keelobj ( hm_wmp_scrollbar;由 msgout 直接驱动 )
```

- **RegEvts 必须含 6(DRAWSELF)**——漏了列表永远空白(Debug 接线时 assert 自检);11 取视口尺寸
- 接线: `MsgOutCfg{BarWMPId(必填,< 自身 id), BarKeelObjId?, FontId, TextColor, 自/对方气泡色,  
  系统色, 自/对方头像色, AvatarLen, MaxBubblePct, MsgGap, PadH, PadV, CornerLen,  
  ArrowLen, MinThumbLen, FixedThumbLen?, WheelStep}`;ctor 默认值即 96 基准数,loader 统一缩放
- 条目模型: `hm_msgout_item_i{ measure(rowW)->H, render(hdc, rcContent, drawtool),  
  getBubbleSize }(0,0=填满行)`;列表负责头像/气泡/行定位,条目只画内容。内置 text(走  
  drawtool 三后端)与 image(GDI+,路径或借用的 HBITMAP,≤240 等比缩不放大);宿主经  
  `hm_msgout_append_item` 接入新类型。文字选择能力是可选接口 `hm_msgout_textsel_i`
- 滚动: KEELOBJ_POSCHANGED 取视口高/内容宽(视口宽 − bar 实宽)并重测;追加 → `onExtentGrown`  
  → `syncBar` → 失效视口;自收 WM_MOUSEWHEEL(命中「视口扣 bar 条」,lParam 屏幕坐标)与  
  HMWM_MOUSEWHEEL(惯性距离直接 scrollTo,归零自泊车);bar 的 TRACKTHUMB_MOVED/端钮/条内  
  滚轮经同一 `scrollTo` 汇点
- 渲染: DRAWSELF 里条目按 `row.top − top` 平移绘制,ClipChildren 裁剪;系统行居中细字
- 选取: LButtonDown 定锚(客户区坐标!共享命中测试说屏幕坐标,先 ClientToScreen——混用会吃掉  
  bar 上的点击)→ 拖拽扩选 → LButtonUp 收;WM_KEYDOWN + GetKeyState(VK_CONTROL) 判 'A'/'C'  
  (WM_CHAR 会把 Ctrl+A 变 0x01);复制 CF_UNICODETEXT,消息间 `\r\n`,Notify HMSKIN_EVENT_MSGOUT_COPY。
  高亮矩形为比例近似模型(行距实测、字符按比例),画在文字之下
- 已知延迟项: D2D 后端下 `calcRect(NULL DC)` 会陷入 GDI+ calcRect 的 while(1)(任务 #21),  
  Debug demo 暂停 D2D dogfood

### 4.5 hm_layoutdecoder_i —— 布局解码器（inc/win/frame/hm_layout_obj.h:53）

```cpp
virtual void decoderLayout() = 0;   // 由 ref rect 计算本节点 rect,经 setOutObjRect 写回
```

构造注入 out obj；`setLayoutRefObj` 建立引用（自动挂 POSCHANGED 观察级联）。  
五个现成派生（manifest "DecoderType"）：

| 派生           | 语义         | 关键参数                                             |
| ------------ | ---------- | ------------------------------------------------ |
| `clientarea` | = 参考对象客户区  | —                                                |
| `wndarea`    | = 参考对象窗口区  | —                                                |
| `corner`     | 钉某角,定宽高    | m_eCornerType/m_space1/m_space2/m_width/m_height |
| `dock`       | 贴边,定厚      | m_eDockType/m_space1-3/m_thickness               |
| `offset`     | 四边内缩,随参考伸缩 | m_nOffsetL/T/R/B                                 |

自定义布局 = 派生此类 + manifest 新 DecoderType + loader 解析点。

### 4.6 hm_pos_decoder_i —— WMP 内部微布局（inc/win/frame/hm_pos_decoders.h:6）

```cpp
virtual bool getPosition( const RECT& rcRefObj, RECT& rcDestObj ) = 0;
// 由 district 的画布矩形求 showobj 的显示矩形
```

派生：dock（贴边定厚）、slider（值域→位置,滚动条滑块）、offset（内缩）。district 的 showobj  
经 `PosDecoder` 字段配置。

### 4.7 hm_rs_uires_i —— 抽象资源（inc/win/resource_system/hm_rs_uires_i.h:15）

继承 subject（内容变更广播 CONTENTCHANGED,框架级失效契约在此层）。三个纯虚：

| 签名                                                                                     | 语义                                               |
| -------------------------------------------------------------------------------------- | ------------------------------------------------ |
| `virtual void show( HDC hDC, const RECT& rcCanvas, hm_ps_drawtool_i* pDrawTool ) = 0;` | 经指定后端把自己画进 rcCanvas                              |
| `virtual bool loadRawRes( hm_ps_drawtool_i* ) = 0;` / `unloadRawRes(...)`              | 后端原资源加载/卸载（drawtool 分派到 loadRes(pic/font/color)） |

派生：`hm_rs_uires_text / pic / color`。新增资源类型 = 派生 + loader `_createUIRes` 分支 +  
drawtool 后端补 draw 重载。


### 4.8 hm_cmn_refcnt —— 原资源引用计数（inc/common/hm_cmn_refcnt.h:6）

```cpp
virtual void doFirstRef( refres_id_type rrId ) = 0;    // 引用数 0→1: 加载实体
virtual void doFinalRelase( refres_id_type rrId ) = 0; // 引用数 →0: 释放实体
```

`hm_rs_rawres_pic/font/color` 实现之——drawtool 的 loadRes/unloadRes 增减引用，  
实体生命周期由计数驱动。

### 4.9 hm_ps_drawtool_i —— 绘制后端 Visitor（inc/win/paint_system/hm_ps_drawtool_i.h:13）

除两个圆角重载外全纯虚。三实现：gdi / gdiplus / d2d（混合后端:文字 DWrite,余转发 gdiplus）。

```cpp
virtual bool loadRes/unloadRes( hm_rs_rawres_pic* ) = 0;    // 图片编解码
virtual bool loadRes/unloadRes( hm_rs_rawres_font* ) = 0;   // 字体实体
virtual bool loadRes/unloadRes( hm_rs_rawres_color* ) = 0;
virtual void draw( HDC, rcCanvas, hm_rs_rawres_pic*, rcRawResPart ) = 0;   // 九宫格等
virtual bool draw( HDC, rcCanvas, hm_rs_rawres_color* ) = 0;              // 纯色
virtual bool draw( HDC, rcCanvas, hm_rs_rawres_color*, const hm_box_radius& );              // 圆角纯色:默认转给上面
virtual void draw( HDC, rcCanvas, hm_rs_rawres_pic*, rcRawResPart, const hm_box_radius& );  // 圆角整图:默认转给上面
virtual bool draw( HDC, rcCanvas, hm_uires_text_data*, font*, color*, bool bMultiLine ) = 0;
virtual bool calcRect( HDC, &rcCanvas, szText, font*, color*, bool bMultiLine ) = 0;  // 文字测量
```

新后端 = 实现全接口（d2d 即此路径接入）。注意点制字体自动换算 DPI,loader 勿手动乘 scale。

### 4.10 msg_sink_i —— 窗口消息汇（inc/win/hook_system/hm_hs_wnd_msg_dispatch.h:12）

```cpp
virtual void WndProc( HWND hWndDest, UINT message, WPARAM& wParam, LPARAM& lParam,
    WNDPROCPARAM* pParamWndProc ) = 0;   // 窗口消息入口,转发给观察者链
virtual void OnStartSink( HWND ) {} / OnStopSink( HWND ) {}   // 可选:挂上/摘除钩子
```

派生 `hm_msg_sink` 把消息广播给 orderWndMsg 登记的 keelobj 们。生命周期自管  
（析构前必须反注册——派发器不持有所有权）。

### 4.11 控件内模板方法钩子（示例: checkbox → radio）

`hm_wmp_checkbox` 留两个钩子供 radio 特化：

- `virtual BOOL _keepCheckedOnClick() { return FALSE; }` —— 点击后是否保持选中（radio 覆写 TRUE）
- `virtual unsigned int _getClickEventId() { return HMSKIN_EVENT_CHECKBOX_CLICK; }` —— 对外事件 id（radio 覆写 RADIO_CLICK）

新增行为近似的控件优先走模板方法钩子而非复制类。

### 4.12 cmn::hm_cmn_observer_i —— 全库事件入口

```cpp
virtual void Update( void* pSubject, UINT idEvent, LPARAM p1, LPARAM p2, BOOL* pbContinue ) = 0;
```

约定：pSubject=广播源；p1/p2 语义逐事件见 hm_event_defs.h；`*pbContinue=FALSE` 截断。  
**Register 非幂等**（重复注册同 observer+event 触发 assert）——订阅一处一责。

### 4.6 wcmp —— WXSS 解析 + CSS 布局引擎（进行中，doc/WCMP.md）

微信小程序作为皮肤源的第 1 步（纯计算层，`inc/win/wcmp/`）：`hm_wxss`（WXSS 子集解析：
tag / .class / .a.b / .a .b 选择器、var() / calc() / env()、层叠与文字继承）产出 `hm_css_style`；
`hm_css_layout` 对 `hm_css_node` 树做 **flex 单行子集**布局（内在尺寸、grow/shrink、justify、
align、margin/padding/box-sizing、relative、scroll-view 内容 extent），文字经 `hm_css_text_metrics_i`
（确定性假实现供回归、DirectWrite 实现供引擎）。全部**逻辑 px**（rpx 按设计宽度换算），引擎缩放只在
适配层写矩形时乘。接入框架的方式：`hm_layoutdecoder_css` 挂页面根 keelobj 的 layout，重排时把每个
节点的矩形写进对应 keelobj 的 layout obj（设计见 doc/WCMP.md §3）。**第 2 步 `hm_manifest_wcmp`
已取代原 `hm_manifest_xml` 空壳**：构建仍走**同一条 section loader 链**——每个 loader 的
`load(hm_manifest_wcmp*, hm_uiroot*)`（顶替原 `load(hm_manifest_xml*)` 槽位），`visit` 即
`pLoader->load(this, pUIRoot)`；`hm_loader_keelobj` 给页面根挂 `hm_layoutdecoder_css`。
控件按类分发：文字 → `hm_wmp_static`、纯表面 → `hm_wmp_bkgnd`、`<button>` → `hm_wmp_button`（四态外观由 css 层按微信规则算好，按下 = `hover-class`）。

**第 3 步（③-1，2026-12-10）：页面成为「活」的文档**
- `hm_manifest_wcmp` 只剩**文档**：`hm_wcmp_doc`（`wcmp/`）= 元素树 + 样式表 + 页面数据，`getDocument()` 交给各 loader 读、`detachDocument()` 交给页面根的 `hm_layoutdecoder_css` **持有**（随根 keelobj 最先销毁）。清单对象照旧加载后即删。
- `hm_wxml` 只管结构：每个元素进树，属性原文留 `m_mapAttrs`，文字留模板 `m_strTextTpl`；`<block>` / `<page-meta>` 是透明节点（布局把子元素并进父级的流）。
- `hm_wxss_expr`（纯计算的 JS 子集求值器）+ `hm_wcmp_doc::bind()`：一遍 = 文字 / class / style / src / hidden / disabled / 组件 props 按数据求值，然后层叠与控件状态外观重算。wx:if/elif/else 按兄弟链在 bind 里决定。
- `hm_wcmp_runtime`（`loader/`）：页面皮肤的引擎对象由文档派生——`hm_wcmp_sync_pics/fonts/colors/wmps`、`hm_wcmp_render`。各 loader 的 wcmp 分支只是一句调用；**重渲染 = `hm_manifest_loader::load( manifest, uiroot )` 用同一张登记表把文档再访问一遍**（`hm_manifest_wcmp` 向页面根的解码器借用文档），每个 `load( hm_manifest_wcmp* )` 写成「对账」：已有的跳过、缺的补建、离开的释放。构建只发生在 loader 的 `load()` 里，顺序只在 `init()` 一处。表面 WMP 用 `hm_wmp_display::replaceDistrict()` 原地替换，每个非透明节点加载时就有一个（可为空）表面，之后不增删。
- `hm_wmp_page`（页面根上，id 2002）：`hm_page_set_data( root, JSON )` 只合并数据并投递一次 `HMWM_PAGE_RENDER`；重渲染只从这条投递消息跑——事件处理函数里同步调 setData 也安全（那时没有鼠标消息在分发）。
- **wx:for（③-2，2026-12-11）**：带 `wx:for` 的元素是模板（永不渲染、无引擎对象），每条数据是模板子树的一个克隆，插在模板前；条数不变时克隆原地重新绑定，变了才在尾部增删（不做 key diff）。每个有盒子的元素带一个号 `hm_css_node::m_uId`（静态元素加载时编一次，循环实例克隆时领号）——keelobj 用它、表面 WMP 用 `hm_wcmp_surface_id()`。重渲染时离开树的元素的 keelobj / WMP 被销毁、新元素的被建立——都在 `hm_loader_keelobj::load( hm_manifest_wcmp* )` 里（私有 `_CreatePageKeelObj` / `_CreateLayoutObj` 的 wcmp 重载 / `_CreateLayoutDecoderCSS`，与 JSON 分支的 `_CreateXxx` 家族同形）。
- **事件（③-3，2026-12-12）**：`hm_css_node::m_containerHandlers`——元素上写的事件监听，**每个（事件，阶段）一条**（微信实测如此：多个绑定按属性名序生效，后者定名字、最先的定种类）；处理函数名在 `bind()` 里和别的属性一样求值（可来自数据，不修剪；空名不注册）。`hm_wmp_page` 在鼠标按下 / 抬起做集中命中测试，tap 按微信的两段式分发（捕获：根 → 目标；冒泡：目标 → 根；`catch` 在本元素终结、一次事件只触发一个 `mut-bind`；**禁用的 button / checkbox / radio / switch 在冒泡阶段到它为止，捕获阶段照常** `m_bNoTap`），路径上每个会被调用的监听器报一条 `HMSKIN_EVENT_PAGE_EVENT`（处理函数名 + 所在元素的 dataset + `{"x","y"}`）——投递，不在鼠标消息里。页面皮肤的 WMP 不单独通知宿主（`HM_WMP_MANIFEST_WCMP`，见 §4.1）：按钮的点击不上报，只走页面事件。
- **滚动与输入（③-4，2026-12-12）**：`hm_css_node::m_dScrollTop`（逻辑 px）在 `_CssApplyTree` 里让滚动容器的子树整体上移（钳位），所以绘制 / 命中 / 查询的矩形天然一致；`hm_layoutdecoder_css::applyScroll()` 只重写矩形不重排（滚轮一格不走布局）。`hm_wmp_page` 绑 `WM_MOUSEWHEEL`（一格 100 逻辑 px，最近的还能滚的 `scroll-y` 祖先），按基础库规则投递 `scroll` / `scrolltolower` / `scrolltoupper`（组件事件，只发给该元素自己的监听器，`_FireSelf`）；命中按滚动视口裁剪，被遮住的目标让页面控制器截断后续 keelobj 观察者。`<input>`：tap 聚焦 → 投递 `HMSKIN_EVENT_PAGE_INPUT`（`hm_page_input`：矩形 / 值 / placeholder / maxlength / type），宿主用 `hm_page_input_text` / `hm_page_input_confirm` 把文字喂回来（原地改输入框的文字层，节点记「用户输入」直到绑定的 value 变化）。 `<input>` 的文字层带 `TEXTFLAG_VCENTER`（那行在盒子高度的中间，浏览器 / 微信如此；2026-12-19 实测后补），`hm_page_input` 带字号和底色（`m_dFontSize` / `m_clrBack`）供宿主自己的编辑控件照着做。 **拖动与惯性（2026-12-19）**：也是 `hm_wmp_page`——按下记下最近的能滚的 `scroll-y` 祖先，移动过 10 逻辑 px 起拖（`SetCapture`，内容 1:1 跟着指针，走滚轮的 `_ScrollTo`），松开由最后 100ms 的样本算速度起一个 16ms 的 `WM_TIMER` 滑行（指数减速 τ = 400ms，到边 / 低速 / 按下 / 滚轮停）；拖动不算点击，点击也改成微信的 10px 起手距离。顺带修正 flex 自动最小尺寸（有确定尺寸的取 `min( 尺寸, 内容 )`）。
- 框架侧的两处修正：`~hm_keel_obj` 维护父节点的子节点表（关机按 id 升序先销毁父节点；运行期销毁的前提）；`hm_manifest_json` 对「不是 JSON」不再 assert（它是 `CreateManifestData` 的第一个探测对象）。
- **组件样式隔离（③-5，2026-12-12）**：节点带三个输入（`m_uScope` 样式归属 / `m_bAcceptShared` / `m_uHostOf`），解析时顺着 `_ParseChildren` 打标记；每个选择器带（作用域，适用方式 `ALWAYS` / `SCOPED` / `SHARED`）。组件默认 isolated、页面默认 shared，json 的 `styleIsolation` 与 `page-*` 照微信；层叠顺序 app.wxss < 页面 < 各组件，带作用域的规则不多算特异性；`:host` 只染自己的宿主；标签选择器不受隔离限制。详见 doc/WCMP.md §7.6。
- **文字按步进（③-5，2026-12-13）**：量宽 `hm_css_metrics_dwrite`（DirectWrite，盒子 = 步进宽）；绘制仍是 GDI+——`hm_uires_text_data::TEXTFLAG_EXACT_ADVANCE` 让 `hm_ps_drawtool_gdiplus::draw` 把 DrawString 的内边距 ( px + 2 ) / 6 挪出布局矩形（否则笔位偏右、布局盒放不下的末字被丢），文字从盒子的左边起笔；`TEXTFLAG_CLIP_BOX` 才按 district 裁剪（css `overflow: hidden`）。文字层用 pos decoder 内缩元素的内边距（排在内容盒里）。JSON 皮肤的文字不带这两个标志，外观不变。
- **字体回退（③-5b，2026-12-20）**：`hm_css_text_metrics_i::HasGlyph( px, weight, codePoint, face )`（DirectWrite：`IDWriteFont::HasCharacter`，按族缓存；默认实现恒 true）+ 共享实例 `hm_css_shared_metrics()`。级联之后 `_DeriveTextRuns` 按码点把文字叶子 / `<input>` 的文字切成字体不同的几截 `hm_css_node::m_textruns`（`{ 范围, 字体名, m_dX, m_dW }`，DirectWrite 步进；回退表 `Segoe UI Emoji` → `Segoe UI Symbol`；主字体全覆盖时不留截），`m_dTextW` = 各截之和。loader 把截带进 `hm_wcmp_showobj::m_runs` → `hm_uires_text_data::m_runs`（字体 id + 笔位），`hm_wcmp_sync_fonts` 给每截的字体登记；`hm_ps_drawtool_gdiplus::draw( text )` 见到截就按对齐算整段起点、逐截以自己的字体走 `EXACT_ADVANCE` 那条路（GDI+ 单色——D2D 的 DCRenderTarget 也不出彩色彩色字体，spike 实测）。JSON 皮肤的文字没有截，外观不变。详见 doc/WCMP.md §7.7。
- **彩色 emoji（③-5c，2026-12-20）**：`wcmp/hm_emoji_raster.*`——引擎里唯一知道 Direct2D 在后面的地方：`hm_emoji_face_is_color`（`IDWriteFontFace2::IsColorFont`，按族缓存）、`hm_emoji_baseline_dy`（两族 ascent 之差）、`hm_emoji_rasterize`（DC render target + `ENABLE_COLOR_FONT` 把一段彩色字体的文字画进透明 DIB → 直通 alpha 的 BGRA；首次用 `new`、永不销毁的工厂 / render target / DIB，同共享 metrics 的约定；没有 D2D 就 false）。资源 `hm_rs_rawres_emoji : public hm_rs_rawres_pic`（一份字节 + GDI+ Bitmap，照 svg；只在文字层的截循环里 `prepare` 后画，**永远不做 PIC showobj**）；id `hm_wcmp_emoji_id( text, face, px, colour )`（0x05000000 基）；`_PushSurface` 对彩色字体的截登记并在渲染期光栅（`_CreateEmoji`，`s_setEmojiUsed` 在 `hm_wcmp_sync_pics` 清、`_PruneEmojis` 在 `hm_wcmp_render` 末尾）；`hm_uires_text_run` 带 pic id + `m_dH`；GDI+ 截循环 `_drawRunPic`：按 ( `x0 + dX`, `top + dy` ) 画，VCENTER 先居中，`CLIP_BOX` 用 GDI 区域；失败退回单色文字。彩色字体里的单色字形用画刷色 = CSS color（缓存键带颜色）。JSON 皮肤不变。详见 doc/WCMP.md §7.8。
- **颜色带 alpha（路线图 ①，2026-12-20）**：`hm_css_color { COLORREF m_clr; unsigned char m_a; }`（hm_wxss.h）替代样式里的 `COLORREF`（隐式转换，不透明的世界照旧；比较用自由函数）；`hm_wxss_parse_color( …, unsigned char* pAlpha = NULL )` 认 rgba 第 4 项 / `#RRGGBBAA` / `transparent` / `%`；id：不透明 `0x01000000 | clr` 不变，半透明 `0x06000000 | hash24`（`hm_wcmp_color_id` 两个重载，导出）；`hm_rs_rawres_color::setAlpha()` 只改 GDI+ 色。按钮状态：`hm_wxss_rule::m_bBuiltin` + `hm_css_style::m_bTextColorSet / m_bBgColorSet`，默认按下态（底色 10% 黑压扁、文字 `rgba(0,0,0,.6)`）只套在作者没声明的属性上（微信实测：写样式的按钮按下不变）。子树 `opacity` 仍延后。详见 doc/WCMP.md §9.1。
- **`<image mode>`（路线图 ②，2026-12-20）**：`HM_CSS_IMG_MODE` + `hm_css_node::m_eImgMode / m_dImgW / m_dImgH`；`hm_wcmp_sync_pics` 建图后把 `fetchSize` 的固有尺寸写进节点（布局之前）；`_ApplyDefaults` 对 widthFix / heightFix 留开一个边，`_Intrinsic` 的 `_IsLeaf` 分支按比例算它（比例未知 → 组件默认 240 / 320），`_CrossDefinite` 把它当确定值；画法 = `hm_wcmp_imgfit_of( mode )` → showobj 的 `m_bgfit`（aspectFit = contain、aspectFill = cover 都居中，九个裁剪 = auto + 百分比位置，其余拉伸），走背景图那条绘制链。详见 doc/WCMP.md §9.2。
- **border / linear-gradient / 结构伪类（路线图 ③，2026-12-20，接 mine 页带出的三个缺口）**：`hm_css_border`（四边宽 / 色 / 样式，`hm_css_style::m_border`；简写任意顺序、1~4 值铺开、单边与 longhand、`var()`；dashed / dotted 先按 solid 画）——**布局只改一处**：`_Padding` 把边框宽折进内边距（内容盒 = 边框盒 − 边框 − 内边距，content-box / border-box / 百分比全都自动对），文字层的内缩含边框宽；画是独立 uires `hm_rs_uires_border`（语义是描边不是填充；drawtool `draw( hDC, rc, nWidths[4], colour, radius )`：无圆角四条矩形、四边等宽的圆角环 = 内缩 w/2 的圆角路径 + `Pen` + `DrawPath` 抗锯齿；单边边框遇圆角先按矩形画）。`hm_css_gradient`（角度 deg + 停 `[色, 位置 %]`；`background` / `background-image: linear-gradient(..)`，`to` 关键字、未写位置均分）→ uires `hm_rs_uires_gradient`（drawtool `draw( hDC, rc, gradient, radius )`：GDI+ `LinearGradientBrush` 两端点按 CSS 公式（过中心、长 |W sin θ| + |H cos θ|）+ `SetInterpolationColors`；画在背景色之上、背景图之下）。选择器加 `:first-child / :last-child / :nth-child( an+b ) / :nth-last-child`（compound 带 nth 字段，特异性同 class；序号 = 父元素**渲染中的**子元素里的位置——跳过 wx:for 模板和 wx:if 隐藏的，`<block>` 透明，`display: none` 算）。顺带：app.json `"style": "v2"` → 内置样式表再解析一段 v2 按钮（`font-size 17 / bold / line-height 1.41 / padding 8px 24px`）；文字层按 css 行高留半行距（`line-height` 大于字体自身行高时上下各加 ( 行高 − 字高 ) / 2，`<input>` 的居中不加）。**box-sizing 的默认值仍是 content-box**（实测纠正过一次，见 doc/WCMP.md §9.3）。顺带：页面皮肤里盖在别的元素底下的控件不再被鼠标「穿过」——`hm_wmp_page` 命中测试后目标不在 `<button>` 里就把消息切给后面的 keelobj（`DISABLE_OTHER_MSGOBSRV`），`hm_wmp_button` 对页面皮肤改为失效自己的矩形经绘制树重画、不再 `GetDC` 直画窗口（JSON 皮肤不变）。详见 doc/WCMP.md §9.3。

- **程序 + 多页常驻（§10，2026-12-20）**：`hm_lib_startup` 可以吃小程序的 `app.json`（`CreateManifestData` 先探 wcmp：`.wxml` = 单页程序、有 `pages` 数组的 `.json` = 程序清单；入口页 = `pages[0]`）；`hm_wcmp_program`（`loader/hm_wcmp_program.*`，每 uiroot 一个 static 表，shutdown 释放）持 app.json 信息与常驻页表 `{ 规范化路径, 页号, 解码器 }`；节点号按页分段（`1000 + (p<<24) + n`，循环实例 `0x40000000 + (p<<24) + 计数`，页级三件 WMP p=0 仍 2000~2002、p≥1 = `0x0F000000 + 16(p−1) + kind`，`isNodeId` 只认本页——否则一页的孤儿扫描会放掉另一页的循环实例）；`hm_page_show( root, path )`：未知页走首建链（`hm_manifest_wcmp( file, p )` + `hm_manifest_loader(NULL).load()`，根的可见性来自程序对象 → 建出来就是隐藏的）、旧页控制器 `deactivate()`（停滑行 / 清按下拖动 / ReleaseCapture / 同步投递 blur / 清 pending）、旧根 `setVisible(FALSE)`、新根 `TRUE`、`sync_viewport` + `render_at`；页面根各自是 keelobj 树的根（多根，隐藏的整棵不画不收消息），各带自己的 drawtrigger / layouttrigger / 控制器（drawtrigger 画时自适配画布）；`HMWM_PAGE_RENDER` 的 wParam 带页号，控制器只应答自己的；字体 / emoji 的 used 集合按页分桶，prune 是程序级的；`hm_page_set_data` / `set_tab_bar_data` / 查询 / 输入 = 前台页，`hm_page_set_data_at` = 后台页，`hm_page_set_device` = 全部页。**立场：机制在引擎（按需建、常驻、显示 / 隐藏、每页自己的数据 / 事件 / 状态），策略在宿主（switchTab 只是页面事件）**；非 tab 页的栈另立。
- **设备（④-1，2026-12-13）**：`hm_wcmp_device`——宿主经 `hm_page_set_device( root, json )` 交的 JSON（platform / statusBarHeight / safeArea / menuButton / safeAreaInsets，逻辑 px），存在文档里，不传 = 桌面默认档。`env( safe-area-inset-* )` 经 `hm_wxss_ctx` 的四边取值（`hm_wxss_compute*` 的 ctx 重载）。组件脚本不跑——**脚本替身**：`_SpawnComponent` 按组件标记读到的数据名判定是哪个组件（WeUI navigation-bar），bind 时按设备算出它的 attached() 会 set 的四个值，作为该组件子树最内层的作用域帧（props 之外）。微信的胶囊（客户端自己的菜单 / 关闭按钮）**不画**：它只以「导航栏右边让多少位」存在——手机有、桌面没有（标题居中）。顺带：盒子不窄于自己的内边距（CSS 规则，主轴 / 侧轴）。
- **圆角 `border-radius`（2026-12-13）**：`hm_css_style::m_radius[4]`（CSS 1~4 个值的铺法，px / rpx 成逻辑 px、`%` 留到画的时候）→ `hm_wcmp_showobj::m_radius` → uires 的 `setRadius()`。`hm_box_radius`（`paint_system/hm_ps_drawtool_i.h`）由矩形在画的时候解析（`hm_ps_roundrect.*`：缩放、百分比、相邻半径之和超边长时同比缩小）。GDI+：颜色 `FillPath`（抗锯齿）、整图 `TextureBrush` + `FillPath`；drawtool 接口的两个圆角重载带默认实现（GDI 后端照旧画矩形，JSON 皮肤不变）。`overflow: hidden`（任一轴）或滚动容器的 keelobj：`setClipChildren( TRUE )` + `setClipRadius()`——子元素裁到圆角（GDI 区域，按矩形缓存）；命中测试同步。详见 doc/WCMP.md §8.2。
- **视口（④-2a，2026-12-13）**：`hm_wcmp_doc` 带视口（逻辑 px；窗口没有尺寸之前 = 设备档案的窗口尺寸，否则 375×667），`bind()` 用它换算 rpx / vw / vh。`hm_wcmp_sync_viewport()` 读页面窗口的客户区，`hm_wcmp_render()` 开头先调它；`hm_wmp_page` 绑 `WM_SIZE` / `WM_WINDOWPOSCHANGED`，视口变了才 `requestRender()`（仍是「只从投递的消息重渲染」）。页面建的原始字体有登记，重渲染末尾把没人用的释放；DirectWrite 的 TextFormat 缓存有上限。两个 drawtrigger 的 `_OnSize` 失效整个客户区（见 §3.5）。详见 doc/WCMP.md §8.3。
- **`position: fixed`（④-2b，2026-12-13）**：解析成独立的位置值；布局时视口是它的包含块（ctx 带着视口，absolute 和 fixed 共用 `_LayoutPositioned`），`m_dX / m_dY` 即视口坐标，`_CssApplyTree` 从视口原点写它的矩形；keelobj loader 把 fixed 元素的 keelobj 挂到**页面根的末尾**（画在非定位内容之上、不被 scroll-view / `overflow: hidden` 的祖先裁剪；文档树不变，`dump_tree` 里它的 parentId 是页面根），命中先测 fixed。详见 doc/WCMP.md §8.4。
- **rpx 取整（④-2c，2026-12-13）**：`hm_wxss_ctx::Rpx()`——整像素向下取整、逐项（`calc()` 里也是）、0 保持 0、不足 1px 的非零值取 `m_dRpxMin`（iPhone 0.5，其余 1；来自设备档案的 `RpxMin()`）。`vw` / `vh` / `%` 不取整。详见 doc/WCMP.md §8.5。
- **SVG 背景图（2026-12-19，插在 ④-3 之前）**：内联 SVG（`url("data:image/svg+xml,...")`，lllclient 的全部图标）经 **nanosvg**（`hmskin/dependence/nanosvg/`，zlib，未改动；引擎只经 `wcmp/hm_svg_raster.*` 用它：svg 文本 + 目标宽高 → 直通 alpha 的 RGBA，换库只换这一个文件）光栅化。资源 `hm_rs_rawres_svg : public hm_rs_rawres_pic`（懒解析、按 (w,h) 缓存位图、每次重填随引用释放）；基类加了不预加载的构造、virtual `fetchSize`、`prepare( w, h )` / `hasIntrinsicSize()`，整条按基类指针写的绘制链不变。`hm_wcmp_ids` 加 `hm_wcmp_data_uri`（解码）和 `hm_wcmp_svg_id`；`_PicIdOf` 让背景图和 `<image>` 共用一条「url → 资源 id」的路（`<image>` 不认 svg——微信实测不画）。`background-size / position / repeat` 进 `hm_css_style`，经 `hm_wcmp_bgfit_of` → showobj 的 `m_bgfit` → `hm_rs_uires_pic::setBgFit`；`hm_bg_fit`（`paint_system/hm_ps_drawtool_i.h`）和 `_showBackground` 在画的时候按 CSS 规则算瓦片与位置（只有 viewBox 的 svg 在 `auto` 下按 contain——实测）；矢量按绘制的设备像素光栅化（1:1）。wcmp 背景图的默认从「拉伸」变成 CSS 的 `auto` + `repeat`；JSON 皮肤和 `<image>` 不变。顺带剥 `url()` 的引号（以前带引号的文件路径也画不出来）。详见 doc/WCMP.md §8.6。
- **custom-tab-bar（④-3，2026-12-19）**：`hm_wxml_load_page` 读 app.json 的 `tabBar`（custom + list → `hm_wxml_page::m_bTabBar`；路径规范化后以 `pagePath.wxml` 结尾匹配）；tab 页把开发者写的 `custom-tab-bar/index` 按合成标签 `"tab-bar"`（微信自己的实例标签）注册——`_RegisterComponent` 从 `_LoadComponents` 抽出，和 usingComponents 的组件同一条路；`hm_wcmp_doc::load` 解析完页面后用新导出的 `hm_wxml_spawn` 把宿主挂到根的末尾、标 `HM_WCMP_STANDIN_TAB_BAR`。组件的数据由宿主交：`hm_wcmp_doc::m_tabBarData` + `hm_page_set_tab_bar_data( root, json )`（= `getTabBar().setData`，合并；connect 之前调进首帧），bind 时作为该子树最内层的帧（和 navigation-bar 的替身同一个位置，`_StandInFrame`）。**没有新 WMP 类**：栏的元素是组件标记展开出的 static / bkgnd，fixed 的根走 ④-2b 的路。顺带改正两处 flex（实测 50px 的栏装着内容更高的项才暴露）：① 容器的交叉轴尺寸确定时行就是它，不再被子项撑大（css 的自动最小尺寸只管主轴）；② flex 容器里子项的自动最小尺寸按 css 取「忽略自己主轴尺寸的内容尺寸」（空 view = 只有内边距），收缩循环算外尺寸（含 margin）——27px 的图标压成 21px、48px 的发布钮压成 34px，和微信一致；块容器里的子项照旧不收缩（指定尺寸即最小值），`<image>` / `<input>` 保留自己的尺寸。详见 doc/WCMP.md §8.7。
- **transform: translate + 三个开关（2026-12-19）**：`hm_css_style::m_transform`（`hm_css_transform`：translate 的 x / y，长度或自己边框盒的 %；translate 之后的函数忽略、之前的让整条不生效）+ `m_eVisibility` + `m_bNoPointerEvents`。偏移在唯一咽喉 `_CssApplyTree` 里折进矩形（`dblShiftX / dblShiftY` 累加传给子孙，fixed 换视口原点但保留 shift）——画 / 命中 / 查询 / 输入焦点全部自动跟上，布局不动、没有新类。级联之后 `_DeriveVisuals` 给每个节点 `m_bNoPaint`（visibility hidden / opacity 0，按子树）和 `m_bNoHit`（visibility hidden / pointer-events none，按子树；opacity 0 仍可点）；loader `setVisible( shown && !NoPaint )`，`_HitTest` 自测处跳过 NoHit（底下的拿到点击）。详见 doc/WCMP.md §8.8。
门禁：`HMSkinRegressionWcmp`（解析 / 求值 / bind / 隔离纯计算 + parking 页的数据流 + 按钮页 + 隔离页 + 圆角试样页 + fixed 试样页 + svg 背景试样页 + transform 试样页 + tab bar 试样页（桌面 + ios 两条） + 文字绘制 / 字体回退 / 彩色 emoji（纯计算 + 字体回退试样页）+ 颜色 alpha（纯计算 + 圆角试样页）+ image mode（纯计算 + 图片试样页）+ border / gradient / 伪类（纯计算 + lllclient 的 mine 页） + 设备（两条 `--device-first` 整页路径） + 视口（拉伸后重渲染））。

## 5. manifest 装配契约（声明式皮肤）

```
{
  "WndStyle"/"PopupSkin"/"CoordinateSystem"/"RawPic"/"Font"/"Color",
  "WndMsgProcessor": [ { idWMP, WMPClsName, [控件专属 Cfg], DrawTool,
                         BufStrategy, DistrictObjs: [ { id, ShowObjs: [
                           { UIRes{UIResName,...}, PosDecoder{...} } ] } ] } ],
  "MsgSink":     [ { id, WndMark/CtrlId } ],
  "KeelObj":     [ { idKeelObj, WndMsgSource{Type,MsgSinkId|KeelObjId},
                      ParentKeelObjId, ClipChildren?, LayoutObj{ CSId, LayoutDecoder{...} },
                      WMP: [ { id, RegEvts:[事件id...] } ] } ]
}
```

- WMP 区先于 KeelObj 区解析（keelobj 条目引用 WMP id 时必须已存在）
- 几何数值一律 96 基准,loader 咽喉点乘 `hm_layout_scale`（D2D/DCRT 保持 96 像素制）
- 位数图 = district 实绘尺寸（引擎整体拉伸,非原生比例会变形发糊）
- RegEvts 数值 = hm_event_defs 的 (HM_EVENT_BEGIN+N) 值（如 6=DRAWSELF, 11=KEELOBJ_POSCHANGED）
- 几何键一律素名（`AvatarLen`/`WheelStep`…）,整份 manifest 都是 96 基准,由 loader 咽喉点缩放

## 6. 公共 API 正门（hmskin.h,32 函数）

```
会话:     hm_lib_startup / hm_lib_shutdown / hm_wndpropid_connect / disconnect
弹窗:     hm_lib_enable_trackpopupmenu_hook / hm_lib_popupmenu_show
查询:     hm_get_keelobj / hm_keelobj_get_layout_rect / hm_keelobj_dump_tree
控件操纵: hm_keelobj_set_visible / set_clip_children
文字:     hm_wmp_set_text / set_text_at / get_text
消息列表: hm_msgout_append_text / append_item(宿主条目类) / append_image(路径|HBITMAP)
          / hm_msgout_clear / hm_msgout_get_scroll_top
渲染:     hm_set_drawtool_all / hm_lib_warm_render(首绘预热) / hm_layout_scale(转发)
页面皮肤: hm_page_set_data / set_data_at(后台页) / hm_page_show(程序的页: 按需建、常驻、切到前台)
          / hm_page_input_text / input_confirm / hm_page_set_device / hm_page_set_tab_bar_data
          / hm_wcmp_query_rect / hm_wcmp_query_node   （doc/WCMP.md §6 ~ §10）
```

高级面（过渡形态）: getWMP 指针配置流（setValRange 等）、invlog 诊断——  
按控件完善进度逐步收编引擎化（见 DESIGN.md 登记册决策）。
