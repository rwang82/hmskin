# HTMLSKIN — 用 HTML 写皮肤（语法层）

> 同一份皮肤既想当网页预览、又想被 hmskin 渲染成 APP，分三层做：**语法层**（HTML ⇄ manifest）、布局层（流式排版）、样式层（选择器/级联）。本文是第 1 层的契约。
> 形态：**构建期转换、引擎零改动**——运行时仍然加载 JSON manifest；HTML 是人写的、机器转的。

| 件 | 位置 |
|---|---|
| 转换器 / lint / 自测 | `tools/htmlskin.py`（单文件，仅标准库） |
| demo 皮肤的 HTML 版 | `demo/assets/demo.hm.html`（由 manifest 导出，往返字节一致） |
| 门禁 | `run_regression.cmd` 开头跑 `htmlskin.py --selftest` |

```
python tools\htmlskin.py to-html      [manifest] [html]    JSON -> HTML（默认 demo）
python tools\htmlskin.py to-manifest  [html] [manifest]    HTML -> JSON（indent 2，无尾换行）
python tools\htmlskin.py --check      [html]               lint：标签 / 属性 / style 属性
python tools\htmlskin.py --selftest                        往返 + 手写片段单测
```

## 1. 书写规则（通用，任何结构都适用）

HTML 必须是**良构标记**（XHTML 风格：每个标签闭合、属性带引号），用 ElementTree 严格解析——写错立刻报错，浏览器也能直接打开。

| HTML | JSON |
|---|---|
| 元素名 | 对象键 |
| 属性 | 标量字段（按出现顺序） |
| 子元素 | 嵌套对象（按出现顺序） |
| 文本 | 值 |
| 子元素全为 `<item>` 的元素 | **数组**（单元素数组也不会歧义） |
| `<x data-object="1"/>` | 空对象 `{}` |

值的类型自动推断：整数 / 小数 / `true|false`，其余是字符串；**`='…'` 强制字符串**（`="='258'"` 得到字符串 `"258"`）。

**顺序保真**：JSON 的键顺序、数组顺序就是文档顺序。导出器按原顺序写、转换器按文档顺序重建，所以 `manifest → html → manifest` 字节一致（门禁断言的就是这个）。同一类对象在旧皮肤里键顺序不一致时（demo 有几处），导出器会逐个保真，不要期待它们长得一样。

## 2. 词汇表

### 2.1 资源与杂项

```html
<hmskin>
  <events>                                   <!-- HMEvent: 总线事件 id 表 -->
    <event name="HM_EVENT_DRAW_SELF">6</event>
  </events>
  <pics dir="image">                         <!-- RawPic -->
    <pic id="35" name="btn_nor.png"/>
  </pics>
  <fonts>                                    <!-- Font -->
    <font id="6" face="Microsoft YaHei UI" style="REGULAR" unit="POINT" size="9"/>
  </fonts>
  <colors>                                   <!-- Color: #RRGGBB -> R,G,B -->
    <color id="1" value="#FFFFFF"/>
  </colors>
  <coords>                                   <!-- CoordinateSystem: mark="Flag:id" -->
    <coord id="1" mark="PropId:258" type="Client"/>
  </coords>
  <msgsinks>                                 <!-- MsgSink -->
    <sink id="10" mark="PropId:258"/>
  </msgsinks>
  <wndstyle corner="ROUND"/>                 <!-- WndStyle -->
  <popupskin propid="21"/>                   <!-- PopupSkin -->
  <enums>                                    <!-- ENUMDISTRICTID -->
    <enum name="hm_wmp_button">
      <id name="EDISTRICTID_BK_NOR">0</id>
    </enum>
  </enums>
```

### 2.2 WMP：`<wmps> <wmp>`

```html
<wmps>
  <wmp id="4" class="hm_wmp_button">        <!-- idWMP / WMPClsName -->
    <DrawTool>Gdiplus</DrawTool>             <!-- 其余键按原顺序，逐个成为子元素 -->
    <district id="0">                        <!-- DistrictObjs（连续的 district 合成一个数组） -->
      <show res="pic" raw="35" fix="6,6,6,6" select="0,48,36,83"/>   <!-- UIRes pic -->
      <show res="text" font="0" color="1" align="1" text="查看皮肤清单">
        <pos type="offset" inset="5,5,5,5"/>                        <!-- PosDecoder -->
      </show>
      <show res="color" raw="6"/>                                     <!-- UIRes color -->
    </district>
  </wmp>
  <wmp id="88" class="hm_wmp_msgout">
    <DrawTool>Gdiplus</DrawTool>
    <MsgOutCfg>                              <!-- 类专属 Cfg：通用子元素，任何类都适用 -->
      <BarWMPId>70</BarWMPId>
      <FixedThumbLen>48</FixedThumbLen>
    </MsgOutCfg>
  </wmp>
</wmps>
```

| `<show>` 属性 | JSON |
|---|---|
| `res="pic\|text\|color"` | `UIResName = hm_rs_uires_<res>` |
| `raw` | pic → `RawPicId`，color → `RawColorId` |
| `fix="l,r,t,b"` | `m_ufixL, m_ufixR, m_ufixT, m_ufixB`（九宫格） |
| `select="l,r,t,b"` | `m_rcSelect{L,R,T,B}` |
| `font` `color` `align` `text` | `Font` `Color` `Alignment` `text` |

| `<pos>` 属性 | PosDecoder |
|---|---|
| `type="dock" dock="DOCK_LEFT" space="5,5,5" thick="15"` | `hm_posdecoder_dock{eDockType, m_space1..3, m_nThickness}` |
| `type="offset" inset="5,5,5,5"` | `hm_posdecoder_offset{m_nOffsetL,T,R,B}` |

### 2.3 控件树：`<keelobjs> <k>`

```html
<keelobjs>
  <!-- 嵌套 = 父子关系（ParentKeelObjId），style 用 CSS 写几何 -->
  <k id="1" msgsource="sink:10" coord="1" layout="clientarea" ref="0" wmp="1:[6],2:[],3:[]">
    <k id="12" msgsource="sink:10" coord="1" style="left:16px; top:48px; right:430px; bottom:40px" ref="1" wmp="30:[6]">
      <k id="3" msgsource="sink:10" coord="1" style="left:20px; top:104px; width:150px; height:42px" ref="12" wmp="4:[6]"/>
    </k>
  </k>
  <!-- 平铺：parent 属性显式写（demo 导出用的就是这种，见 §4） -->
  <k id="47" msgsource="sink:10" parent="2" clip="true" coord="1"
     style="top:0px; right:0px; width:12px; height:633px" ref="2" wmp="70:[6,11]"/>
</keelobjs>
```

| `<k>` 属性 | JSON |
|---|---|
| `id` | `idKeelObj` |
| `clip="true"` | `ClipChildren` |
| `msgsource="sink:10"` / `"keelobj:6"` | `WndMsgSource{Type, MsgSinkId\|KeelObjId}` |
| `parent` | `ParentKeelObjId`（**嵌套时不写**，由包含关系隐含；二者只能选一） |
| `coord` | `LayoutObj.CSId` |
| `style` / `layout` | `LayoutObj.LayoutDecoder`（§3） |
| `ref` | `LayoutDecoder.RefKeelObjId`（定位参考，可省） |
| `wmp="19:[6],88:[6,11]"` | `WMP:[{id, RegEvts}]` |

## 3. `style` → 布局解码器（双射）

所有值都是整数像素（96 基准，和 manifest 一样由 loader 缩放）；`px` 可省。

| 写法 | 解码器 | 字段 |
|---|---|---|
| `left/top` + `width/height` | `hm_layoutdecoder_corner` `CORNER_LT` | space1=left, space2=top |
| `left/bottom` + `width/height` | corner `CORNER_LB` | space1=left, space2=bottom |
| `right/top` + `width/height` | corner `CORNER_RT` | space1=right, space2=top |
| `right/bottom` + `width/height` | corner `CORNER_RB` | space1=right, space2=bottom |
| `top` + `left` + `right` + `height` | `hm_layoutdecoder_dock` `DOCK_TOP` | space1=top, space2=left, space3=right, thickness=height |
| `bottom` + `left` + `right` + `height` | dock `DOCK_BOTTOM` | 同上 |
| `left` + `top` + `bottom` + `width` | dock `DOCK_LEFT` | space1=left, space2=top, space3=bottom, thickness=width |
| `right` + `top` + `bottom` + `width` | dock `DOCK_RIGHT` | 同上 |
| `left` `top` `right` `bottom`（无宽高） | `hm_layoutdecoder_offset` | 四内缩 `m_nOffsetL/T/R/B` |
| `layout="clientarea"` / `"wndarea"` | 对应解码器 | 无几何字段 |

推断顺序：有宽有高 → corner；只有高 → 上下 dock；只有宽 → 左右 dock；都没有 → offset。corner 必须恰好一个水平锚点和一个垂直锚点。

解码器字段顺序不标准的旧条目（demo 里有一处 dock）导出时会把字段**按原名逐个写成属性**（`DecoderType="…" m_eDockType="…" …`），转换器原样映射回 `LayoutDecoder`——仍然保真。

## 4. 已知限制

- **嵌套只对前序数组成立**：导出器只有在"子节点紧跟在父节点后面"时才嵌套，否则平铺 + `parent`。demo 的数组不是干净的前序（子树交错、后期追加），所以 `demo.hm.html` 以平铺为主。手写新皮肤按"父在前、子紧随"写就会得到漂亮的嵌套。
- `fix` / `select` 四元组的顺序是 **L,R,T,B**（皮肤里实际的键顺序），不是 CSS 的上右下左。
- 文件是良构标记、无脚本，浏览器/编辑器能直接打开并高亮；但不会按 `style` 排版预览（那需要一层预览 CSS，属于后续层）。
- 流式布局（flex/grid 的"自动排"）、CSS 选择器与级联、运行时直接加载 HTML——都不在本层。

## 5. 以 HTML 为真源

目前构建输入仍是 JSON。要让 HTML 成为唯一真源：编辑 `demo.hm.html` → `python tools\htmlskin.py to-manifest` → 提交生成的 `demo.hm.manifest`（门禁保证两者一致）。
