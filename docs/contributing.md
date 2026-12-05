# 如何新增一个组件

以 `feat/a04-grid` 分支为例，新增一个 WPF 控件需要改四个地方，并跑一次回归。

## 1. 定义组件类型

`native/src/fne.h`：

```cpp
enum ELWP_KIND
{
    K_WINDOW = 0,
    K_PANEL  = 1,
    K_BUTTON = 2,
    K_GRID   = 3,   // 新增
};
```

## 2. 注册到支持库

`native/src/libinfo.cpp`：

1. 写属性表 `s_gridProps`：**前 8 项必须是固定属性**（左边/顶边/宽度/高度/标记/可视/禁止/鼠标指针），自定义属性从索引 8 开始；
2. 写事件表 `s_gridEvents`，状态位必须含 `EV_IS_VER2`；
3. 在 `s_cmds` / `s_cmdFuncs` 里加成员命令（如「取句柄」），并更新命令索引数组；
4. 在 `s_dataTypes` 里追加一项，`m_dwState` 置 `LDT_WIN_UNIT`，`m_dwUnitBmpID` 对应图标条里的序号（1 起）。

## 3. 原生属性映射

`native/src/unit.cpp`：

1. `SetDefaults()` 里加该类型的默认值；
2. `PropIdForIndex()` 里加「属性索引 → 跨层属性号」的映射；
3. 文件末尾加 `Create_Grid` 入口，并在 `MakeInterface()` 调用处补一个 `Interface_Grid`。

## 4. 托管实现

`managed/src/Bridge.cs`：

1. `CreateCore()` 里按 `kind` 构造 WPF 控件，赋给 `unit.Root`；
2. `Apply()` 里处理新增的属性号；
3. 需要交互的控件在创建时挂 `RaiseEvent(unit, 事件索引, 参数)`。

## 5. 文档与回归

- 更新 `docs/components.md` 的属性/事件表；
- `build.cmd`；
- `build\tools\fnesim.exe build\fne\ELanguageWPF.fne` 必须 PASS（它会自动遍历新类型的属性表）；
- `build\tools\demo.exe build\fne\ELanguageWPF.fne` 目视检查（可在 `tools/demo.cpp` 的 `items` 数组里追加一项）。

## 约定

- 属性索引一经发布不要改，否则已保存的窗体属性会错位；
- 文本属性一律 GBK 进、GBK 出，跨到托管侧时由原生转 UTF-8 + base64；
- `ITF_NOTIFY_PROPERTY_CHANGED` 必须返回 `FALSE`（不需要重建），除非确实需要销毁重建；
- `ITF_GET_PROPERTY_DATA` 的文本返回内部缓冲区，不要临时分配；
- 新组件先跑通 `fnesim`，再进易语言 IDE 验证。

## 分支

```bat
git checkout main
git checkout -b feat/a04-grid
```

完成后合并回 `main`，同时更新 `docs/progress.md` 与 `docs/roadmap.md` 的勾选状态。
