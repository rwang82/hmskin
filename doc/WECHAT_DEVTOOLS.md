# 用微信开发者工具核实小程序行为

wcmp 的依据顺序：**开发者工具实测 > 基础库源码 > 官方文档 > glass-easel**（lllclient 跑 WebView + exparser，glass-easel 只是参考）。
本文只写怎么量；量到的数字在 WCMP.md 对应节的「依据」里。

## 两条路，怎么选

| | `wechatide -c`（开发者工具自带的 skill CLI） | `cli auto` + `miniprogram-automator`（Node） |
|---|---|---|
| 适合 | 看某页长相、截图、量几个盒子、点一下、读写 page data、看 console | 一次量几十个选择器、截图量像素、批量对照 |
| 工程 | 直接开 lllclient（`/Users/rom/work/cr/lllclient`） | 测试工程 `/tmp/wxtap`（见 §2） |
| 说明书 | 开发者工具包里的 `wechatide-skill/`（见 §1） | `node_modules/miniprogram-automator` |

## 1. skill CLI（首选）

说明书：`/Applications/wechatwebdevtools.app/Contents/Resources/app.asar.unpacked/wechatide-skill/`
——`SKILL.md`（根入口、门禁、scene 移交）、`skills/<scene>/SKILL.md`（initializer / compiler / simulator / automator / debugger /
previewer / project-config / project-manager / cloudbase-operator / installer）、`references/tool-index.md`（工具索引）、
`wechatide-tools/references/tools.yaml`（每个工具的参数）。拿不准先 `wechatide <tool> -h`。

```bash
W=/Applications/wechatwebdevtools.app/Contents/MacOS/wechatide
P=/Users/rom/work/cr/lllclient
$W -c codex check_wechatide_status --skill-version 0.3.16   # 每会话一次：loginExpired 为 false 才继续
$W -c codex open_project_window --project $P                # 默认 liteMode，只开模拟器
$W -c codex simulator_open_page --project $P --page pages/parking/parking
$W -c codex simulator_screenshot --project $P --path /tmp/p.png --wait 2 --optimize false   # 原始 PNG，640×1386
$W -c codex automation_element_action --project $P --selector .card --action offset          # size / text / wxml 同理；style 要配 --name
$W -c codex automation_page_action --project $P --action getData --data-path list            # setData 用 --patch '{...}'
$W -c codex automation_navigate --project $P --action reLaunch --url /pages/mine/mine
$W -c codex automation_evaluate --project $P --fn-source 'function(){ return wx.getSystemInfoSync() }'
$W -c codex get_simulator_console --project $P --command "grep -i error"
$W -c codex simulator_get_device --project $P                # 换机型 simulator_set_device --device "iPhone 12/13 (Pro)"
```

- `-c` 后面是调用方名字（codex / claude），只做标记。CLI 令牌未启用（`cliTokenRequired: false`）时不用带；
  `wechatide mcp` / Inspector 才要独立的 MCP Token（设置 → 安全），别把 CLI 令牌当它用。
- **不能在沙箱里跑**（要拉起桌面 IDE）。
- 截图默认 `optimize=true` 写 JPEG（长边 1280）；量像素要 `--optimize false` 拿原始 PNG。
- `simulator_open_page` / `simulator_refresh` 成功 ≠ 编译通过，编译错误看 `get_simulator_console`。
- `tap` / `touch*` 可改传坐标 `--x --y`（视口 CSS px），和 `--selector` 二选一。

## 2. 测试工程 + Node automator

`cli auto` 开自动化端口，Node 连上去批量量：

```bash
/Applications/wechatwebdevtools.app/Contents/MacOS/cli auto --project /tmp/wxtap --auto-port 9420 --trust-project
node /tmp/wxauto/s0x.js   # automator.connect({ wsEndpoint: 'ws://localhost:9420' })
                          # → mp.reLaunch('/pages/x/x') → page.$$('.cls') → el.offset() / size() / style() → mp.screenshot({ path })
```

- **`/tmp` 重启会丢**（`/tmp/wxtap` 工程、`/tmp/wxauto` 脚本、`/tmp/wxlib` 解包脚本）。重建工程 =
  `project.config.json`（appid 用 lllclient 的 `wx0feab39f50fd2674`，`libVersion 3.1.5`，
  `setting: { es6, postcss, minified, urlCheck: false }`，`simulatorType: wechat`）+ `app.json` + `app.js`
  + **和目标工程一样的 `app.wxss`**（lllclient 开了 `"style": "v2"`，工程里也要写，否则按钮 / 盒子全错）+ 页面；
  页面 js 换成空处理函数的 `Page` / `Component`，数据用 `page.setData` 喂；`npm i miniprogram-automator`。
- 只跑 `cli auto`：IDE 开着时它会重开工程；`cli close` 紧接 `cli auto` 会卡在 Fetching AppID permissions。命令行不认游客 AppID。
- 选择器坑：`page.$('.cls')` 对 `<image>` 返回 null → `page.$$('image')` + `attribute('class')`；
  tab bar 在独立上下文 → `mp.evaluate` 里 `getCurrentPages()[0].getTabBar().createSelectorQuery()`；
  `currentPage()` = app.json 的第一页，试样页要排第一或用 `reLaunch`。
- `el.tap()` 是合成 tap，直接派发给元素、**不经命中测试**（opacity 0 / hidden / pointer-events none 都触发）；
  按住用 `el.touchstart({ touches, changedTouches })` → 截图 → `touchend`。`InputElement.input()` 直接设值，绕过 maxlength。
- 自动化切不了机型（要 `simulator_set_device`）：模拟器 iPhone 12/13，390×844，安全区顶 47，导航栏 91。

## 3. 截图量像素

截图拍整个模拟器：640×1386 ↔ 390×844 逻辑（比例 1.641），带刘海、状态栏、胶囊、底部指示条。
**颜色有描述文件偏移**（纯红读出 f53818）——透明度用通道比值算、颜色分类用通道差，别拿绝对色值当真。
`navigationStyle: custom` 的页截图 y = 页 y × 1.641；默认导航栏的页 `offset()` 从导航栏下算起，截图 y = ( 页 y + 91 ) × 1.641。
顶部中间约 200×30 的黑块是刘海，底部有指示条，探针别落在里面。

## 4. 官方文档与基础库源码

- 官方文档：页面地址后加 `.md`——`curl -s --compressed https://developers.weixin.qq.com/miniprogram/dev/<path>.md`
  （不加 `--compressed` 是 gzip 二进制；404 = 路径不对）。
- 基础库源码：`~/Library/Application Support/微信开发者工具/<hash>/WeappVendor/<版本>.wxvpkg`。
  wxapkg 格式：`BE` + indexLen（BE u32 @5）+ bodyLen（@9）+ `ED` + fileCount + 索引项 { nameLen, name, offset, size }，
  数据从 `14 + indexLen` 起（名字带前导 `/` 要 lstrip）。关键文件 `WAWebview.js`（视图层：tap 手势、内置组件、v2 WeUI 样式）、
  `WAServiceMainContext.js`（组件属性表）。
