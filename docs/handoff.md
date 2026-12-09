# 会话交接（build 158）

> 新会话直接读本文件 + `docs/status.md` + `docs/components.md`，即可继续。
> 本文件只记录“当前状态/约定/下一步”，详细历史看 git 与 `docs/progress.md`。

## 1. 当前状态

| 项 | 值 |
| --- | --- |
| 仓库 | `D:\Deepseek-Projects\ElanguageWINUI3` |
| 分支 | `20261208` |
| 最新提交 | 见 `git log -1`（build 158） |
| 构建号 | **0.1.0.158** |
| 类型/命令 | **34 类型 / 104 命令** |
| 属性块 | **v30** |
| 已安装 | `D:\Language-E\lib`（`.fne` + `Core.dll`，均 158） |
| IDE 复测 | 待用户完全重启易语言后验证 |

当前已实现 kind 0–33：

```text
0窗口 1容器 2按钮 3菜单 4网格 5堆叠 6停靠 7换行 8画布 9边框
10滚动视图 11分组框 12标签页 13展开面板 14分割条 15弹出层
16标签 17编辑框 18密码框 19富文本框 20复选框 21单选按钮 22切换按钮
23组合框 24数值框 25滑块 26进度条 27图片框 28超链接 29提示
30分隔线 31日期选择 32日历 33颜色选择器
```

图标 1001–1034。

## 2. 本轮完成：取色面板磨砂与窗口位置保护（build 158）

- `磨砂=真` 时，取色面板背景 = 截取面板背后的窗口内容 → 模糊 → 半透明白玻璃；
- 打开面板前记录 WPF 窗口原生矩形，面板打开后若被挪动立即 `SetWindowPos` 恢复；
- 遮罩改为全透明；
- 构建号 158。

### 上一轮：取色面板改用窗口内覆盖层（build 157）

- 现象：非面板模式调出面板，位置仍不对；
- 根因：`Popup` 是独立顶层窗口，在“WPF 窗口作为易语言窗体子窗口”的宿主里，
  屏幕坐标/DPI 换算不可靠，`SetWindowPos` 也会被 WPF 后续布局覆盖；
- 修复：非面板模式**不再用 Popup**，改为把面板作为宿主窗口 `Canvas` 的覆盖层：
  - 透明遮罩铺满窗口（点面板外关闭），面板在遮罩上方；
  - 面板放在组件正下方、左对齐；超出窗口右侧自动左移，超出底部自动上移/收进窗口；
  - 组件重建（`RebuildChild`）或销毁时自动关闭并移除覆盖层；
  - `面板模式`（内联）不变；
- 构建号 157（属性块不变，仍 v30）。

### 上一轮：取色面板定位（build 156）

- 曾改用 `SetWindowPos` + 组件屏幕矩形定位 Popup；在部分宿主下仍会被 Popup 布局覆盖，
  最终在 157 改为窗口内覆盖层。

### 上一轮：取色面板交互（复制色值 / 即时生效，build 155）

- 去掉面板里的“确认颜色”按钮：十六进制/RGB 输入修改后**即时生效**；
- 两个对勾图标改为**复制图标**：分别复制当前 `#RRGGBB` 与 `R, G, B` 文本（带 ToolTip）；
- 预设置色、屏幕取色不再触发组件重建，修复点击确认后面板跳动/放大的问题；
- 面板模式（`面板模式 = 真`）直接显示整块面板，行为与弹出模式一致。

### 上一轮：色环与面板模式（build 154）

- `WPF颜色选择器`（kind 33，图标 1034）：**28 属性** / 1 事件 / **5 命令**；
- 新增属性 `面板模式`（propId 165，追加在属性表末尾）：真 = 整块取色面板直接显示在组件里；
- WPF 面板改版：
  - **色环取色**：`ColorWheel` 自绘 2x 位图色相环 + 内嵌饱和度/明度方块，拖动实时更新；
  - 预览 + 十六进制/RGB 输入 + 图标按钮（屏幕取色）+ 预设色板 + 透明度滑杆；
- 原生回退：面板模式自绘色块 + 预览 + 十六进制 + 图标按钮（屏幕取色/系统调色板）；
- 属性块 v30。

### 上一轮：颜色选择器命令与自定义面板（build 153）

- 新增 `取色值`（返回 `#RRGGBB`）；
- WPF 面板增加自定义取色（十六进制/RGB）与屏幕取色（抓屏位图取像素）；
- 原生回退自绘自定义取色面板（预设/预览/RGB/屏幕取色/系统调色板）；
- 属性块 v29。

### 上一轮：时间戳位数修复（build 151）

- `取日期时间戳`（日期选择/日历）默认改回 **10 位（秒）**，只有参数显式写 `13` 才返回毫秒；
- `位数` 参数设 `m_nDefault = 10` + `AS_HAS_DEFAULT_VALUE`，运行时兜底“非 13 即 10”；
- 命令/参数备注补全；旧工程不再误拿 13 位。

### 更早：B17 日历（build 150）

- `WPF日历`（kind 32，图标 1033）：28 属性 / 1 事件 / 4 命令；
- 属性：选中日期、最小/最大日期、显示周数（ISO 周）、显示今天、选择模式（单日/日期范围/多选）、
  通用皮肤 + 布局附加属性 + 磨砂/模糊半径；
- 事件：`日期改变`（文本参数，走 `EV_TEXT`）；
- 命令：`取日历句柄`、`取日期`、`置日期`、`取日期时间戳`；
- WPF：`Calendar` 控件 + 外层 `Viewbox` 等比缩放铺满组件；`显示周数` 用叠加层按
  `PART_MonthView` 的实际位置/行高绘制，随翻月/缩放同步；磨砂时 `Calendar` 与
  `CalendarItem` 背景透明；
- 原生回退：GDI 自绘月历（`< 年 月 >` 表头、周一起的星期行、6 行日期、相邻月淡色、
  选中实心圆、今天描边），点击日期触发事件、点击表头箭头翻月、左侧可选周数列；
- 属性块 v28。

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
- 时间戳类命令统一语义：**默认 10 位（秒）**，只有显式传 `13` 才返回毫秒；
  参数要设 `m_nDefault = 10` + `AS_HAS_DEFAULT_VALUE`，运行时同时兜底“非 13 即 10”。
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
demo.exe <fne> color / colornative / colordesign
demo.exe <fne> date / datenative / datedesign
demo.exe <fne> separator / separatornative / separatordesign
demo.exe <fne> image          # D3445 本地 GAF 测试
demo.exe <fne> tip ...
```

## 5. 下一步：B19 等待动画

建议实现：

- kind **34**，类型名 `WPF等待动画`，图标 1035；
- 造型：转圈（环形/圆弧）、进度点、脉冲；支持系统强调色/前景色；
- 属性：样式（环形/圆点/脉冲）、线宽、半径、旋转速度、自动播放、前景色、
  通用皮肤 + 布局附加属性 + 磨砂/模糊半径；
- 命令：`取等待动画句柄`、`开始动画`、`停止动画`、`取动画状态`；
- WPF：`Path` + `RotateTransform`/`DoubleAnimation`（环形），点阵用 Storyboard；
- 原生回退：用 GDI 定时器画旋转圆弧（`SetTimer` + 角度递进）；
- 事件：无（纯展示）；
- 更新：
  - `fnetest` 35 类型 / 108 命令（预计 B19 4 命令）
  - `fnesim` 覆盖新属性/命令
  - `docs/status.md`、`docs/components.md`、`docs/progress.md`、`README.md`、本文件
  - 图标 1035、RC/build **159**、blob v31

## 6. 待办

1. 用户在易语言里复测 build 158：颜色选择器（自定义取色/屏幕取色/取色值/色板事件/透明度）、日历、日期选择、
   `取日期时间戳` 默认 10 位、分隔线；
2. B19 等待动画；
3. IDE 全量复测（旧 build 23 已备份）；
4. 日历宽高比与月历差异大时 Viewbox 会留白（可考虑按可用尺寸调整字号/内边距）；
5. 真正的 Calendar Popup 磨砂（独立 DWM 窗口/亚克力）；
6. GAF 蒙版/滤镜/CAG（见 `docs/gaf.md`）。

## 7. 最近提交

```text
（build 158）fix: 取色面板磨砂 + 窗口位置保护
（build 157）fix: 取色面板改用窗口内覆盖层，修复位置异常
（build 156）fix: 取色面板改用原生屏幕矩形定位
（build 155）feat: 取色面板复制色值/即时生效/去掉确认
（build 154）feat: 颜色选择器色环取色/面板模式/图标按钮
（build 153）feat: 颜色选择器补齐自定义取色/屏幕取色/取色值
（build 152）feat: B18 WPF颜色选择器（预设色板/透明度/原生 ChooseColor）
（build 151）fix: 日期时间戳默认 10 位，位数参数补默认值与备注
7a6d9e5 feat: B17 WPF日历（单日/范围/多选、周数与原生回退，build 150）
112f83e fix: 日期改变事件改用 EV_TEXT，修复事件参数数目不匹配（build 149）
c6fd9e2 fix: 日期框内部透明化，修复磨砂被白底遮挡（build 148）
c555db5 feat: 日期框磨砂与取日期时间戳（10/13 位，build 147）
86d672a feat: B16 WPF日期选择（日期/范围/事件/命令，build 146）
fb8a59e feat: B15 WPF分隔线（水平/垂直/线宽/颜色，build 145）
```
