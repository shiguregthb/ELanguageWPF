# 会话交接（build 149）

> 新会话直接读本文件 + `docs/status.md` + `docs/components.md`，即可继续。
> 本文件只记录“当前状态/约定/下一步”，详细历史看 git 与 `docs/progress.md`。

## 1. 当前状态

| 项 | 值 |
| --- | --- |
| 仓库 | `D:\Deepseek-Projects\ElanguageWINUI3` |
| 分支 | `20261208` |
| 最新提交 | `112f83e fix: 日期改变事件改用 EV_TEXT…（build 149）` |
| 构建号 | **0.1.0.149** |
| 类型/命令 | **32 类型 / 95 命令** |
| 属性块 | **v27** |
| 已安装 | `D:\Language-E\lib`（`.fne` + `Core.dll`，均 149） |
| IDE 复测 | 待用户完全重启易语言后验证 |

当前已实现 kind 0–31：

```text
0窗口 1容器 2按钮 3菜单 4网格 5堆叠 6停靠 7换行 8画布 9边框
10滚动视图 11分组框 12标签页 13展开面板 14分割条 15弹出层
16标签 17编辑框 18密码框 19富文本框 20复选框 21单选按钮 22切换按钮
23组合框 24数值框 25滑块 26进度条 27图片框 28超链接 29提示
30分隔线 31日期选择
```

图标 1001–1032。

## 2. 本轮刚修完的关键问题

### 日期选择

- B16 日期选择：26 属性 → 现在 **28 属性**（新增磨砂/模糊半径）；
- `取日期`：返回 `yyyy-MM-dd` 文本；
- `取日期时间戳(10/13)`：返回 `SDT_INT64`，10=秒，13=毫秒；
- `日期改变` 事件：必须走 `EV_TEXT` 事件号，不能走 0（EV_CLICK），否则报“事件数据参数数目不匹配”；
- 日期框磨砂：`DatePickerTextBox` 必须透明，否则白底挡住磨砂快照；
- 下拉 `Calendar` 是独立 Popup，当前用半透明玻璃底色，不是真正的 DWM 模糊。

### GAF

已支持：

- atlas1/2/3，atlas2 `hasScale9`；
- 多图集、网络自动下载、缓存；
- 根 timeline `Spirit`、`sequences.IDLE`；
- 嵌套 timeline 递归合成；
- 内容包围盒、`displayScale`、高 DPI 图片框适配；
- `导出动画序列表` 命令（无参数；网络 URL 走缓存）。

仍限制：

- GAF 蒙版、滤镜、序列播放控制未实现；
- 复杂嵌套多实例播放头可能与官方播放器有差异；
- `CAG` 未支持。

### 易语言命令约定（重要）

- **无参数命令不要写 `()`**：
  ```e
  WPF图片框1.导出动画序列表
  ```
  写成 `导出动画序列表 ()` 会被当成 1 个空参数，报“参数过多”。
- E 语言的 `ARG_INFO` 可选参数标志不可靠，**不要设计可选参数命令**；需要可选行为就拆成无参数命令或必填命令。
- 日期时间戳参数必须写 `10` 或 `13`。

## 3. 构建/测试命令

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools\build.ps1
.\build\tools\fnetest.exe .\build\fne\ELanguageWPF.fne
.\build\tools\fnesim.exe .\build\fne\ELanguageWPF.fne
.\build\tools\smoke.exe .\build\fne\ELanguageWPF.fne
```

安装到 `D:\Language-E\lib` 与 `git push` 需要 `danger-full-access`。

Demo 模式：

```text
demo.exe <fne> date / datenative / datedesign
demo.exe <fne> separator / separatornative / separatordesign
demo.exe <fne> image          # D3445 本地 GAF 测试
demo.exe <fne> tip ...
```

## 4. 下一步：B17 日历

建议实现：

- kind **32**，类型名 `WPF日历`，图标 1033；
- 属性：
  - 选中日期
  - 最小/最大日期
  - 显示周数
  - 显示今天
  - 选择模式（单日/多日）
  - 通用皮肤 + 布局附加属性 + 磨砂/模糊半径
- 事件：`日期改变`（文本参数，必须用 `EV_TEXT`）
- 命令：
  - `取日历句柄`
  - `取日期`
  - `置日期`
  - `取日期时间戳(10/13)`（SDT_INT64）
- 原生回退：绘制月历网格/选中日；
- WPF：`Calendar` 控件，磨砂时内部背景透明；
- 更新：
  - `fnetest` 33 类型 / 99 命令（预计 B17 4 命令）
  - `fnesim` 跳过事件索引 32
  - `docs/status.md`、`docs/components.md`、`docs/progress.md`、`README.md`
  - 图标 1033、RC/build 150、blob v28

## 5. 待办

1. 用户在易语言里复测 build 149：日期事件、时间戳、磨砂、GAF 序列表；
2. B17 日历；
3. B18 颜色选择器；
4. B19 等待动画；
5. IDE 全量复测（旧 build 23 已备份）；
6. 真正的 Calendar Popup 磨砂（独立 DWM 窗口/亚克力）；
7. GAF 蒙版/滤镜/CAG（见 `docs/gaf.md`）。

## 6. 最近提交

```text
112f83e fix: 日期改变事件改用 EV_TEXT，修复事件参数数目不匹配（build 149）
c6fd9e2 fix: 日期框内部透明化，修复磨砂被白底遮挡（build 148）
c555db5 feat: 日期框磨砂与取日期时间戳（10/13 位，build 147）
86d672a feat: B16 WPF日期选择（日期/范围/事件/命令，build 146）
fb8a59e feat: B15 WPF分隔线（水平/垂直/线宽/颜色，build 145）
8e12848 fix: 序列表命令支持网络 GAF 缓存，修复列表为空（build 144）
```
