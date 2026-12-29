# hook 换肤的风险与应对

一句话：**这是一个跑在宿主进程里的引擎，与宿主同生共死。** 它不改你的磁盘、不开网络、
不注入别人的进程——但它确实用了杀毒软件最敏感的那几种技术。

下面每一条都可以对着代码核对。

## 一、它到底动了什么

| 技术 | 用在哪 | 为什么需要 | 杀软观感 |
|---|---|---|---|
| `SetWindowLongPtr( GWLP_WNDPROC )` | 子类化宿主窗口 | 接管绘制与输入 | 常见，低 |
| `SetWindowsHookEx( WH_CALLWNDPROC, …, GetCurrentThreadId() )` | 线程级窗口消息钩子 | 消息分发 | 低 |
| `SetWindowsHookEx( WH_MOUSE, …, GetCurrentThreadId() )` | 线程级鼠标钩子 | 鼠标命中 | 低 |
| `SetWindowsHookEx( WH_MOUSE_LL, …, 0 )` | **全局**低级鼠标钩子 | 拿滚轮方向（`WH_MOUSE` 的结构里没有 wheel delta） | **高** |
| `VirtualProtectEx` + 改写 `user32!TrackPopupMenu` 序言 | inline API hook | 透明接管弹出菜单 | **高** |

几条边界，同样可以核对：

- **只 hook 一个 API**：`user32!TrackPopupMenu`，而且是完全替换（不回调原函数）。
  x86 改 5 字节、x64 改 12 字节、ARM64 改 16 字节，卸载时按快照还原。
- **磁盘**：只有当 exe 旁边放了 `hmskin.trace` 标记文件时才写日志
  （ `hmskin_trace.log` / `hmskin_perf.log` / `hmskin_invalidate.log` ），
  没有标记就一个字节都不写。
- **网络**：引擎本身零 socket。只有 `demo.exe` 起了一个
  `127.0.0.1:9321` 的本地 agent 服务，宿主不写就没有。
- **进程**：改的是**自己**——`m_dwPID` 取的是 `GetCurrentProcessId()`。但写法上走的是
  `OpenProcess( PROCESS_ALL_ACCESS )` → `VirtualProtectEx` → `WriteProcessMemory`，
  这正是「进程注入」的标准调用序列。杀软不看 PID 是不是自己，只看这组调用，
  所以它一定会被当成注入行为来评分。（ 更稳妥的写法是用 `GetCurrentProcess()`
  伪句柄直接 `WriteProcessMemory`，少一次 `OpenProcess`——已在待办里。 ）

## 二、杀软为什么天然会看它不顺眼

因为「inline hook + 全局低级钩子 + 改内存页属性」这套动作，和恶意软件的
手法是重合的。启发式引擎看的是**行为**，不是意图——它不知道你只是想换个皮肤。

能做的和不能做的：

| | 现状 |
|---|---|
| 代码签名 | **没做**（暂未购买证书）。未签名 + 无信誉 → SmartScreen 会拦一道 |
| 误报申诉 | 各家厂商都有通道，被误报时提交样本和说明 |
| 行为文档化 | 本文；把「只 hook 一个 API」写清楚，比任何辩解都有用 |
| 从源码构建 | `doc/BUILDING.md`：VS2022 起，只要 C++ 工作负载，不用 ATL |

## 三、稳定性：引擎崩了会怎样

**会带死宿主。** 这是最需要说清楚的一条，不粉饰：

- 引擎跑在宿主进程的 UI 线程上，没有 SEH / 向量化异常处理器
  （代码里搜不到 `__try` / `AddVectoredExceptionHandler` ），
  绘制路径里抛出的异常会一路传到宿主的消息循环。
- 没有进程隔离，没有看门狗，没有自动回滚。

已有的保护（同样可以核对）：

- **启动失败就不接管**：`hm_lib_startup` 先解析皮肤清单，解析失败直接返回
  `false`，**一个钩子都不装**——宿主的界面保持原样，这是最重要的一条防线。
- **一个进程一个会话**：第二次 `hm_lib_startup` 会被拒绝，不会出现两套钩子打架。
- **卸载会还原**：`hm_lib_shutdown` 拆掉所有钩子，包括 `TrackPopupMenu`
  被改写的那些字节。
- **资源缺失不崩**：图片找不到时 GDI+ 返回一个 0×0 的 `Image`，
  画出来是空的，不会抛异常（代价是现在没有任何提示）。

## 四、怎么退回去

接入姿势（也是 `doc/INTEGRATION.md` 里推荐的顺序）：

```cpp
hm_uiroot* pRoot = nullptr;
if ( !hm_lib_startup( &param, L"skin\\app.json", &pRoot ) )
    return 0;                      // 清单有问题：什么都不做，界面照旧
// ... 这里才开始 hm_wndpropid_connect( pRoot, hWnd, id ) 接管窗口
```

- **接管是显式的**：`hm_lib_startup` 成功只说明皮肤能读，真正替换控件是
  `hm_wndpropid_connect` 那一步。中间任何一步退出，宿主都还是原生界面。
- **保留原生代码路径**：不要把 `WM_PAINT` / `WM_COMMAND` 的原有处理删掉，
  让「关掉皮肤」永远是一个可选项。
- **皮肤是数据**：换皮肤 = 换目录，出问题把旧目录换回来即可，不用重新编译。

## 五、什么时候不该用

- **有反作弊 / DRM 的进程**：它们把 inline hook 当作弊，别去碰。
- **服务进程、系统进程、安全软件本身**：全局低级鼠标钩子在这种环境里是负担。
- **需要过等保 / 无障碍合规的客户端**：自绘控件对 UI Automation 不可见，
  屏幕阅读器读不到——这是当前明确的能力缺口。
- **不能容忍任何第三方代码的高可用服务**：见第三节，引擎崩了会带死宿主。

## 六、现在的承诺，和明确的缺口

**承诺（可核对）**

1. 不改磁盘（除非你放了 `hmskin.trace` 标记）
2. 不开网络端口（引擎零 socket）
3. 只 inline hook 一个 API（`user32!TrackPopupMenu`），卸载即还原
4. 皮肤解析失败就不接管
5. 只改自己的进程（`m_dwPID = GetCurrentProcessId()`），不碰别的进程

**缺口（同样可核对）**

1. 未签名 —— SmartScreen 会拦，杀软误报概率偏高
2. 没有 kill switch —— 目前只有 `HMSKIN_TEXT_HINT` 一个环境变量，
   不能用环境变量一键禁用引擎
3. 没有崩溃隔离 —— 引擎异常会带死宿主
4. 没有 UIA —— 自绘控件对无障碍工具不可见

这四条都在路线图上，但没有时间表；在它们落地之前，请按第五节判断适不适合你。
