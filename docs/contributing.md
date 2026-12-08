# 如何新增一个组件

以 `feat/a05-stack` 分支为例，新增一个 WPF 控件需要改四个层，并跑一次回归。

## 1. 定义组件类型

`native/src/elwp.h`：

```cpp
enum ELWP_KIND
{
    K_WINDOW = 0,
    K_PANEL  = 1,
    K_BUTTON = 2,
    K_MENU   = 3,
    // A05-A09 布局组件占用 4-8
    K_FOO    = 9,   // 新增
};
```

同时在 `ELWP_PROP` 里追加跨层属性号（从 **60** 起），并在 `UnitBlob` 末尾追加属性字段、提高 `ELWP_BLOB_VERSION`（旧字段顺序不能动）。**不要改已有字段的偏移**，否则旧工程属性块会错位。

新组件的属性表末尾记得加 `ATTACHED_LAYOUT_PROPS`（行/列/跨行/跨列/停靠），
这样它放进布局容器后也能被排版。

## 2. 注册到支持库

`native/src/libinfo.cpp`：

1. 写属性表 `s_stackProps`：**前 8 项必须是固定属性**（左边/顶边/宽度/高度/标记/可视/禁止/鼠标指针），自定义属性从索引 8 开始；
2. 写事件表 `s_stackEvents`，状态位必须含 `EV_IS_VER2`；带文本参数的事件在 `EVENT_ARG_INFO2` 里写 `SDT_TEXT`；
3. 在 `s_cmds` / `s_cmdFuncs` / `s_cmdNames` 里加成员命令（如「取句柄」），函数名必须唯一；更新 `s_stackCmdIdx`；
4. 在 `s_dataTypes` 里追加一项，`m_dwState` 置 `LDT_WIN_UNIT`，`m_dwUnitBmpID` 指向 `ELanguageWPF.rc` 里新增的 24×24 位图资源 ID。

## 3. 原生属性映射与创建

`native/src/unit.cpp`：

1. `SetDefaults()` 里加该类型的默认值；
2. `PropIdForIndex()` 里加「自定义属性索引 → 跨层属性号」的映射；
3. 加 `Create_Stack` 入口、`Receiver_Stack`（默认设计尺寸），并在 `Interface_Stack` 里调用 `MakeInterface`；
4. 组件若需要归属某个 WPF 窗口，`CreateUnitCommon` 已统一处理 `FindOwnerWindow` + `BridgeCreate`；若是新的顶层窗口类型，则按 `K_WINDOW` 分支处理（隐藏宿主、收编、定时器）；
5. `native/src/paint.cpp` 加设计期/回退期绘制；
6. 如果新增属性要在托管侧生效，在 `bridge.cpp` 的 `BridgeCreate` / `BridgeSet` 里不用改（它们按属性块和 propId 透传），但托管 `Ui.Set` 要加 case。

## 4. 托管实现

`managed/src/Ui.cs`：

1. `BuildChildElement()` 里按 `kind` 构造 WPF 元素；
2. `BuildStack()` 参考 `BuildPanel/BuildButton/BuildMenu`，用 `U(c, px)` 处理 DPI 缩放；
3. 需要交互的元素在事件里调 `Raise(c.Id, Const.EV_CLICK/…, 参数, 文本)`；
4. 需要特效/动画的参考 `ApplyEffect` / `AnimateScale`；`Window` 本身不允许 `RenderTransform`，动画作用在内容元素；
5. `Set` 里处理新增属性号；改文本/菜单这类结构变化可直接调 `RebuildChild`（它会重新设置 `Canvas.Left/Top`）。

布局类组件（参考 A05–A09）：

- 不改变 WPF 父子关系：子组件仍在窗口 `Canvas` 上，布局容器只算目标矩形；
- 在 `Ui` 里加 `ArrangeXxx`，由 `ArrangeLayout` 按 `kind` 分派；
- 归属和嵌套由 `RelayoutWindow` / `FindLayoutParent` 统一处理，不要自己挂父级；
- 新增布局参数时，在 `UnitBlob` 末尾追加字段，属性表里追加在「布局附加属性」之前，
  并同步 `Protocol.cs` / `PropIdForIndex` / `GetPropValue` / `SetPropValue` / `Ui.Set`。

## 5. 文档与回归

- 更新 `docs/components.md` 的属性/事件/默认值表；
- 更新 `docs/architecture.md` 的协议（如果新增了命令字段）；
- `build.cmd`；
- `build\tools\fnetest.exe build\fne\ELanguageWPF.fne`：类型数、属性数、图标数要对得上；
- `build\tools\fnesim.exe build\fne\ELanguageWPF.fne` 必须 PASS（它会自动遍历新类型的属性表）；
- `build\tools\demo.exe build\fne\ELanguageWPF.fne native` / `design` / 默认 WPF 三种模式目视检查；
- 在 `tools/demo.cpp` 的组件数组里追加一项。

## 约定

- 属性索引一经发布不要改，否则已保存的窗体属性会错位；
- 文本属性一律 GBK 进、GBK 出；跨到托管时用 `Encoding.GetEncoding(936)` 解码；
- `ITF_NOTIFY_PROPERTY_CHANGED` 必须返回 `FALSE`（不需要重建），除非确实需要销毁重建；
- `ITF_GET_PROPERTY_DATA` 的文本返回内部缓冲区，不要临时分配；
- 设计期不加载 CLR；占位窗口必须能在没有托管侧的情况下独立显示；
- 原生 → 托管只允许 `PostMessage`，禁止 `SendMessage` 等待；托管 → 原生只允许回调里 `PostMessage`；
- 不修改进程 DPI 感知级别，只设置 WPF 线程自己的感知上下文；
- 新组件先跑通 `fnesim`，再进易语言 IDE 验证。

## 分支

```bat
git checkout main
git checkout -b feat/a05-stack
```

完成后合并回 `main`，同时更新 `docs/progress.md`、`docs/roadmap.md` 勾选状态，并在 `docs/status.md` 的「进度变更记录」追加一行。
