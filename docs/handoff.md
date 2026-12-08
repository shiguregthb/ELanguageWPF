# 会话交接（build 150）

> 新会话直接读本文件 + `docs/status.md` + `docs/components.md`，即可继续。
> 本文件只记录“当前状态/约定/下一步”，详细历史看 git 与 `docs/progress.md`。

## 1. 当前状态

| 项 | 值 |
| --- | --- |
| 仓库 | `D:\Deepseek-Projects\ElanguageWINUI3` |
| 分支 | `20261208` |
| 最新提交 | 见 `git log -1`（build 150） |
| 构建号 | **0.1.0.150** |
| 类型/命令 | **33 类型 / 99 命令** |
| 属性块 | **v28** |
| 已安装 | `D:\Language-E\lib`（`.fne` + `Core.dll`，均 150） |
| IDE 复测 | 待用户完全重启易语言后验证 |

当前已实现 kind 0–32：

```text
0窗口 1容器 2按钮 3菜单 4网格 5堆叠 6停靠 7换行 8画布 9边框
10滚动视图 11分组框 12标签页 13展开面板 14分割条 15弹出层
16标签 17编辑框 18密码框 19富文本框 20复选框 21单选按钮 22切换按钮
23组合框 24数值框 25滑块 26进度条 27图片框 28超链接 29提示
30分隔线 31日期选择 32日历
```

图标 1001–1033。

## 2. 本轮完成：B17 日历

- `WPF日历`（kind 32，图标 1033）：28 属性 / 1 事件 / 4 命令；
- 属性：选中日期、最小/最大日期、显示周数（ISO 周）、显示今天、选择模式（单日/日期范围/多选）、
  通用皮肤 + 布局附加属性 + 磨砂/模糊半径；
- 事件：`日期改变`（文本参数，走 `EV_TEXT`）；
- 命令：`取日历句柄`、`取日期`、`置日期`、`取日期时间戳(10/13)`；
- WPF：`Calendar` 控件 + 外层 `Viewbox` 等比缩放铺满组件；`显示周数` 用叠加层按
  `PART_MonthView` 的实际位置/行高绘制，随翻月/缩放同步；磨砂时 `Calendar` 与
  `CalendarItem` 背景透明；
- 原生回退：GDI 自绘月历（`< 年 月 >` 表头、周一起的星期行、6 行日期、相邻月淡色、
  选中实心圆、今天描边），点击日期触发事件、点击表头箭头翻月、左侧可选周数列；
- 属性块 v28；build 150。

### 构建期踩过的坑（重要）

- WPF 里 `Calendar` 的日按钮是固定尺寸，**组件较窄时右侧日列会被裁掉**；用 `Viewbox`
  （`Stretch=Uniform`）包住 `Calendar` 才能保证 7 列完整。
- 走 `Viewbox` 后，叠加层定位不能直接拿 `monthView.ActualWidth` 当行高：
  布局尺寸是缩放前的，位置要用 `TransformToVisual`，行高要乘 Viewbox 缩放比。
- 周数列宽度和字号要用 `U(c, px)` 换算成当前 DPI 的逻辑单位。

## 3. 易语言命令约定（重要）

- **无参数命令不要写 `()`**：
  ```e
  WPF图片框1.导出动画序列表
  ```
  写成 `导出动画序列表 ()` 会被当成 1 个空参数，报“参数过多”。
- E 语言的 `ARG_INFO` 可选参数标志不可靠，**不要设计可选参数命令**；需要可选行为就拆成无参数命令或必填命令。
- 日期/时间戳参数必须写 `10` 或 `13`。
- 事件参数必须与 `EVENT_INFO2` 的 argCount 严格一致：文本类事件用 `EV_TEXT`，不能复用 `EV_CLICK`。

## 4. 构建/测试命令

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools\build.ps1
.\build\tools\fnetest.exe .\build\fne\ELanguageWPF.fne
.\build\tools\fnesim.exe .\build\fne\ELanguageWPF.fne
.\build\tools\smoke.exe .\build\fne\ELanguageWPF.fne
```

安装到 `D:\Language-E\lib` 与 `git push` 需要 `danger-full-access`。

Demo 模式：

```text
demo.exe <fne> calendar / calendarnative / calendardesign
demo.exe <fne> date / datenative / datedesign
demo.exe <fne> separator / separatornative / separatordesign
demo.exe <fne> image          # D3445 本地 GAF 测试
demo.exe <fne> tip ...
```

## 5. 下一步：B18 颜色选择器

建议实现：

- kind **33**，类型名 `WPF颜色选择器`，图标 1034；
- 属性：
  - 选中颜色（COLORREF，建议同时给 `取颜色`/`置颜色` 命令）
  - 显示透明度/Alpha 通道
  - 预设色板（文本或内置）
  - 通用皮肤 + 布局附加属性 + 磨砂/模糊半径
- 事件：`颜色改变`（文本参数用 `EV_TEXT`，如 `#RRGGBB`）
- 命令：`取颜色选择器句柄`、`取颜色`、`置颜色`、`打开调色板`
- 原生回退：色块 + 点击弹出 `ChooseColor` 通用对话框（`comdlg32.lib`）；
- WPF：色板 + `ColorPicker`（无内置控件，可自绘色板 + `Popup`，或色块按钮打开系统对话框）；
- 更新：
  - `fnetest` 34 类型 / 103 命令（预计 B18 4 命令）
  - `fnesim` 覆盖新属性/命令/事件
  - `docs/status.md`、`docs/components.md`、`docs/progress.md`、`README.md`、本文件
  - 图标 1034、RC/build 151、blob v29

## 6. 待办

1. 用户在易语言里复测 build 150：日历拖放/属性/选日/事件/周数、日期选择、分隔线；
2. B18 颜色选择器；
3. B19 等待动画；
4. IDE 全量复测（旧 build 23 已备份）；
5. 日历宽高比与月历差异大时 Viewbox 会留白（可考虑按可用尺寸调整字号/内边距）；
6. 真正的 Calendar Popup 磨砂（独立 DWM 窗口/亚克力）；
7. GAF 蒙版/滤镜/CAG（见 `docs/gaf.md`）。

## 7. 最近提交

```text
（build 150）feat: B17 WPF日历（单日/范围/多选、周数、原生回退，build 150）
112f83e fix: 日期改变事件改用 EV_TEXT，修复事件参数数目不匹配（build 149）
c6fd9e2 fix: 日期框内部透明化，修复磨砂被白底遮挡（build 148）
c555db5 feat: 日期框磨砂与取日期时间戳（10/13 位，build 147）
86d672a feat: B16 WPF日期选择（日期/范围/事件/命令，build 146）
fb8a59e feat: B15 WPF分隔线（水平/垂直/线宽/颜色，build 145）
```
