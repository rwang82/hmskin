# 给老 Win32 程序装一个 agent 能读、能点的界面

让 AI agent 去操作一个 2009 年写的 Windows 程序，通常只剩一条路：截图，然后猜。

这篇讲 hmskin 给出的另一条：**运行中的控件树是一份 JSON，截图按需取，点击落在树说的那个位置上。**

（英文版：[`doc/AGENT.md`](../AGENT.md)）

## 截图为什么是个糟糕的接口

截图是**用户**看到的东西，不是**程序**知道的东西。靠像素工作的 agent 只能猜「第二个 tab」
在哪：回路里塞一个视觉模型、坐标随 DPI / 主题 / 窗口大小漂移，而且没法把同一个按钮
指认两次。

UI Automation 是另一个答案，但它只能看见控件愿意暴露的东西。一个自绘的 Win32 客户端——
正是 hmskin 存在的理由——几乎什么都不暴露：整个窗口一个 HWND，没有子窗口，没有名字。

## 引擎本来就认识这棵树

hmskin 把宿主的原生控件换成自己的树（ keelobj ）。替换本身就是要点：每个节点**随时**
都有 id、父节点、矩形和可见性，因为画它们的就是引擎。
`hm_keelobj_dump_tree( pRoot, hWnd, path )` 把它写出来：

```json
{
  "hwnd": 8324246,
  "hmskin_tree": [
    { "id": 1,  "parentId": -1, "visible": true, "rect": { "l": 0,   "t": 0,   "r": 1280, "b": 660 } },
    { "id": 4,  "parentId": 1,  "visible": true, "rect": { "l": 8,   "t": 6,   "r": 1272, "b": 40  } },
    { "id": 12, "parentId": 1,  "visible": true, "rect": { "l": 16,  "t": 48,  "r": 826,  "b": 610 } },
    { "id": 13, "parentId": 1,  "visible": true, "rect": { "l": 846, "t": 48,  "r": 1264, "b": 610 } }
  ]
}
```

这是真实的 dump：demo 运行时抓的，66 个节点。还没排版的节点会老实报
`rect: null` 和 `rectRaw`，而不是装作有位置。

## agent 拿它做什么

树是几何，皮肤清单是语义。两边一 join，每个节点就有类名了：

```python
wmp_cls   = { w["idWMP"]: w["WMPClsName"] for w in manifest["WndMsgProcessor"] }
keelobjs  = [ { "id": k["idKeelObj"], "parent": k.get( "ParentKeelObjId", -1 ),
                "wmps": [ { "id": w["id"], "class": wmp_cls.get( w["id"], "?" ) }
                          for w in k.get( "WMP", [] ) ] }
              for k in manifest["KeelObj"] ]
```

于是「第二个 tab 下面那个复选框」是一个 id，不是一个像素：

```
live_tree  ->  节点 14，rect ( 862, 64 ) - ( 1222, 84 )，可见
click 14   ->  在这个矩形的中心发一对真实的 down/up
shot       ->  PrintWindow，看发生了什么
```

定位是确定性的：回路里没有视觉模型，坐标来自引擎而不是猜测，窗口被别的窗口挡住也照样
能用——`PrintWindow` 读的是窗口，不是桌面。

## 线上协议

引擎本身零网络。端点归宿主程序：demo 在 `127.0.0.1:9321` 上服务，一行 JSON 进、一行 JSON 出。

| op | 做什么 |
|---|---|
| `ping` | 活着吗 |
| `live` | 把当前的树 dump 到 `hmskin_tree.live.json` |
| `dump <path>` | 按需做一次深度 dump |
| `shot` | `PrintWindow` 成 `_mcp_shot.png` |
| `shotscreen` | 整个桌面 |
| `click x,y` / `rclick` / `ncclick` | 合成 down/up，走真实输入同一条路 |
| `drag` / `realdrag` / `wheel` / `resize` | 输入面的其余部分 |
| `quit` | 关掉 |

`tools/hmskin_mcp.py` 把它包成六个 MCP 工具（ `load_manifest` / `dump_tree` / `live_tree` /
`screenshot` / `click_keelobj` / `stop_demo` ），通过 `ssh -L` 隧道够到另一台机器上的 demo：
不开端口、不动防火墙，而那个让远程启动 GUI 全军覆没的 window-station 墙，根本不存在——
因为 demo 本来就跑在它自己的桌面会话里。

## 边界，说清楚

- **只有 localhost，没有鉴权。** 这是一个调试面。别把它暴露到网络上；要随产品发出去，
  就用一个编译开关关掉。
- **树里有几何，没有文字。** 标题在皮肤的资源里；清单给你的是类名和布局，不是文案。
- **hover 会粘住。** 合成的鼠标移动不会产生 `WM_MOUSELEAVE`，脚本点完之后悬停态可能留着。
- **这是要自己接进去的。** 它不是一个「给任意 exe 装 agent API」的注入器。端点由宿主程序
  提供——这是设计：面是 opt-in 的、可审计的。

## 适合做什么

- 给没有测试钩子的 UI 做回归：点 id、读树、断言
- 脚本化的演示和截图：改版之后还活得住（认 id，不认坐标）
- 让 agent 端到端操作一个老客户端：面对一棵它能推理的树，而不是一张它得去猜的图
