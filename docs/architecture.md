# 架构设计

## 1. 目标与非目标

**目标**：让易语言程序以“组件”的方式使用 WPF —— 在工具箱里拖出 `WPF窗口`、`WPF容器`、`按钮`，在属性面板改属性，在事件里写易语言代码，运行时由 WPF 渲染。

**非目标**（至少 M0 不做）：

- 不做完整的 XAML 框架移植；
- 不让易语言直接操作 WPF 对象树（没有 `WPF_取控件` 这类反射式 API）；
- 不支持 64 位（易语言本体只有 32 位）；
- 不追求炫彩/EXUI 那种“给原生控件换皮”，WPF 组件就是独立渲染的控件。

## 2. 易语言组件协议要点

支持库是一个导出 `GetNewInf` 的 32 位 DLL，返回 `LIB_INFO`。关键约定（来自易语言支持库 SDK）：

- 数据类型标 `LDT_WIN_UNIT` 即为窗口组件；`m_pfnGetInterface` 返回 `ITF_CREATE_UNIT` / `ITF_NOTIFY_PROPERTY_CHANGED` / `ITF_GET_PROPERTY_DATA` / `ITF_GET_ALL_PROPERTY_DATA` 等实现。
- `ITF_CREATE_UNIT` 返回 `HUNIT`（本库中就是组件对象指针），并收到 `dwWinFormID` / `dwUnitID` 用于事件通知。
- 成员命令的参数 `pArgInf[0]` 是 `MUNIT`（窗体 ID + 组件 ID），用 `NL_SYS_NOTIFY_FUNCTION` 拿到的通知函数发 `NRS_GET_AND_CHECK_UNIT_PTR` 取回 `HUNIT`。
- 事件用 `NRS_EVENT_NOTIFY2` 抛给运行时，`m_dwFormID` / `m_dwUnitID` 必须与创建时一致。
- 组件的全部属性数据由库自行序列化（`ITF_GET_ALL_PROPERTY_DATA`），创建时原样传回（`pAllData`）；格式是本库私有的。

## 3. 承载模型：一个组件 = 一个子 HWND

| 阶段 | 窗口 | 渲染 |
| --- | --- | --- |
| 设计期（`blInDesignMode = TRUE`） | 原生占位窗口（自绘灰底 + 名称 + 边框） | GDI，不加载 CLR |
| 运行期 | WPF `HwndSource`（`WS_CHILD`，父窗口为易语言窗体） | WPF |

选择“每组件一个 `HwndSource`”而不是“共享宿主 + 元素代理”，原因：

- 组件的移动/缩放/裁剪/层级全部交给 Win32，不需要在易语言和 WPF 之间同步布局；
- 组件销毁由窗口销毁驱动，生命周期简单；
- 不需要在易语言侧伪造无窗口组件。

代价：每个组件一个合成层，组件数量多时开销上升；后续可以在 M2 引入“共享宿主 + 元素代理”作为可选模式。

**设计期不加载 CLR** 是硬约束：易语言 IDE 会加载 `.fne` 并在设计器里实例化组件，任何托管初始化、崩溃、弹窗都会污染 IDE。

## 4. CLR 宿主方式

原生侧用 `mscoree.dll` 的 `CLRCreateInstance` → `ICLRRuntimeInfo("v4.0.30319")` → `ICLRRuntimeHost`：

- `Start()` 启动 CLR（首次创建运行期组件时才调用，设计期绝不调用）；
- `ExecuteInDefaultAppDomain(assembly, L"ELanguageWPF.Bridge", L"Entry", command, &ret)` 调用托管入口。

`Entry` 必须是 `public static int Entry(string)`，这正是 `ExecuteInDefaultAppDomain` 的约定。选它而不是 `_AppDomain` 反射或 C++/CLI 的理由：

- **不用 C++/CLI**：混合模式程序集在 `LoadLibrary` 时就会初始化 CLR，等于把 .NET 拖进 IDE；
- **不用 `_AppDomain` + `InvokeMember`**：能传任意参数，但需要一堆 COM 接口和反射，出错面大；
- **字符串协议**足够：创建组件、改属性都是低频操作，一次调用几十微秒的解析成本可以忽略。

## 5. 原生 ↔ 托管协议

一行一条命令，`|` 分隔，文本字段用 `base64(UTF-8)`：

```
init|<回调函数指针>
create|<kind>|<parentHwnd>|<x>|<y>|<w>|<h>|<title_b64>|<text_b64>|<bg>|<fg>|<border>|<radius>|<enabled>|<borderless>|<padding>|<fontSize>
set|<handle>|<propId>|<intValue>|<text_b64>
destroy|<handle>
ping
```

返回值：`create` 返回组件句柄（>0），其余返回 1/0。

颜色统一用 Win32 `COLORREF`（`0x00BBGGRR`），托管侧拆成 RGB。

## 6. 属性数据

`UnitBlob` 是 POD 结构，带魔数 `'ELWP'` 与版本号，字段固定：

```
magic, version, kind,
bg, fg, border, radius, enabled, borderless, padding, fontSize,
title[128], text[256]   // GBK
```

- `ITF_GET_ALL_PROPERTY_DATA`：`GlobalAlloc` 一块 `sizeof(UnitBlob)` 的内存写入并返回；
- `ITF_CREATE_UNIT`：校验魔数与尺寸后直接 `memcpy`，否则用默认值；
- 文本属性一律 GBK，跨到托管侧时转 UTF-8。

## 7. 事件

```
WPF 事件（托管 UI 线程）
  → 原生回调函数指针（stdcall）
  → PostMessage(组件窗口, WM_APP+1, 事件ID, 参数)
  → 组件窗口过程（易语言 UI 线程）
  → NotifySys(NRS_EVENT_NOTIFY2, &EVENT_NOTIFY2, 0)
  → 易语言事件子程序
```

必须绕回组件窗口的线程再抛事件：`NotifySys` 只能在易语言运行时所在线程调用。

## 8. 线程模型

- 易语言 UI 线程：创建/销毁组件、设置属性、接收事件；
- WPF 专用 STA 线程：`Dispatcher.Run()`，所有 WPF 对象只在该线程创建和修改；
- 跨线程调用统一 `Dispatcher.Invoke`（同步），避免托管侧出现竞态。

## 9. 编码

- 易语言字符串是 GBK（代码页 936）；
- 源文件 UTF-8，MSVC 编译加 `/utf-8 /execution-charset:.936`，保证字符串字面量以 GBK 进入 DLL；
- 跨协议文本统一 `UTF-8` 再 `base64`，避免分隔符与编码歧义。

## 10. 生命周期

- 组件窗口销毁（`WM_NCDESTROY`）→ 通知托管销毁对应单元 → 释放 `CUnit`；
- 支持库卸载（`NL_FREE_LIB_DATA`）→ 停止 CLR 调用、释放全局表；
- 托管侧在进程退出时由 CLR 回收，不强行 `Shutdown`。

## 11. 已知限制（M0）

1. 组件窗口是矩形子窗口，**没有逐像素透明**，圆角只能在窗口内绘制；
2. 不是真正的顶层 `Window`：`WPF窗口` 是“窗体外观的容器”，标题栏是画出来的，不参与系统窗口管理；
3. 每个组件一个 `HwndSource`，几十个组件时内存与合成开销明显；
4. 只支持 .NET Framework 4.8 x86，目标机需装 4.8（Win10 1903+ 自带）；
5. 设计期只能看到占位框，真实外观要运行后才可见；
6. 不支持静态编译（未提供 `.lib`）。
