# 会话交接（build 206）

> 新会话直接读本文件 + `docs/status.md` + `docs/components.md` 即可继续。
> 本文件只记录“当前状态 / 约定 / 下一步”，详细历史看 `git log` 与 `docs/progress.md`。

## 1. 当前状态

| 项 | 值 |
| --- | --- |
| 仓库 | `D:\Deepseek-Projects\ElanguageWINUI3` |
| 分支 | `20261209` |
| 构建号 | **0.1.0.206** |
| 类型/命令 | **49 类型 / 246 命令** |
| 属性块 | **v51** |
| 已安装 | `D:\Language-E\lib`（`.fne` + `Core.dll` + WebView2 Core/Wpf/Loader，均 206） |
| IDE 复测 | 待用户重启易语言后验证（`WPF网页` 圆角 + 透明窗口=真） |

## 0. E04 `WPF网页`（build 199 已可用）

### 0.0 术语（先分清三个“窗口”，别混）

| 叫法 | 具体是谁 | 显隐 |
| --- | --- | --- |
| **宿主窗体**（`_启动窗口`） | 易语言「Windows窗口程序」那个原生窗体 | `WPF窗口.隐藏宿主窗体=真`（默认）时 `ShowWindow(SW_HIDE)`，由 WPF 窗口替代它；=假时原生窗体保留、WPF 窗口盖在它上面 |
| **WPF 窗口** | 插件用 WPF 造的顶层窗口，就是 `WPF窗口` 组件本身 | 始终可见；`WPF窗口.透明窗口=真`（默认）时是分层窗口，圆角/阴影/磨砂靠它 |
| **WebView2 宿主 HWND** | WPF `WebView2` 控件内部 `HwndHost` 创建的子窗口 | 承载网页内容；圆角只能对它 `SetWindowRgn` 裁剪 |

> 旧会话把“预创建的 WPF 宿主窗口”也简写成“宿主窗口”，和 `隐藏宿主窗体`（易语言窗体）撞词，已按上表统一：
> “宿主窗体”只指易语言原生窗体。

### 0.1 现在的做法（不要再改回旧写法）

- WebView2 初始化交给 WPF 控件自己完成：`导航()` 在 `CoreWebView2` 还没就绪时设置 `Source`，
  控件 Loaded 后自己初始化；只有「没有网址」时才主动 `EnsureCoreWebView2Async` 一次。
- **不要**再延迟 700ms 后重复 `EnsureCoreWebView2Async`：初始化失败后再调一次会抛
  `NullReferenceException`（旧会话里除了 `0x80004004 E_ABORT`，那个“空引用”就是它）。
- `WPF窗口.透明窗口` 保持默认「真」即可；网页在分层/非分层窗口下都能加载，不再需要设为假。
- 网页显示区圆角：`圆角` 属性（propId 243，自定义属性索引 8）。给 WebView2 宿主 HWND 设
  `SetWindowRgn` 圆角区域，按 DPI 缩放、尺寸变化自动重算（`Web.ApplyRadius`）。
- 初始化失败时网页区域直接显示失败原因（含 HRESULT）并触发「错误」事件，不再是一片空白。
- 改网页资源（build 196）：`重定向` 属性按 URL 自动换地址；`拦截`+`过滤` 后在「网络请求」事件里用
  `继续请求/重定向请求/伪造响应` 决定结果；`伪造响应` 的响应体、`执行脚本`、`注入脚本` 都支持
  `@本地文件`（托管侧读文件，二进制安全、大小不限；缺 `Content-Type` 按扩展名自动补）。
- 运行期重定向（build 197）：`置重定向` / `加重定向` / `删除重定向` / `清空重定向` / `取重定向`。
  规则存 `重定向` 属性，改完立即生效；目标写 `@文件` 等于直接伪造响应（自动 Content-Type + CORS）。
- zlib + 正则（build 198，全局命令）：`WPF_Zlib压缩` / `WPF_Zlib解压` / `WPF_正则替换` / `取最后错误` / `取最后匹配数`。
  数据走 `ELWP_MSG_WORK` 指针直传（`BinWorkRequest`），托管侧同步处理；20MB 压缩/解压 344ms、正则替换 797ms。
  同步调用：处理期间 E 线程与 WPF UI 都等待（与对话框命令同一机制）。
- 设计期/原生回退会画「WPF网页」占位框，并按 `圆角` 预览圆角。

### 0.2 之前那一串报错的真实原因（已排除）

| 现象 | 原因 |
| --- | --- |
| `E_UNEXPECTED` / `E_ABORT` | 在 DSH 沙箱/受限桌面里跑 WebView2：浏览器进程需要命名管道，沙箱下必然失败 |
| `NullReferenceException`（`Web.Build` 的 lambda） | 重复 `EnsureCoreWebView2Async`（700ms 定时器 + 设置 `Source` 引发的自动初始化） |
| 浏览器进程 `BrowserProcessExited` | 固定版 133 运行时与 SDK 不匹配；直接用系统 x86 Evergreen（150）即可 |

### 0.3 已知限制

- 桥接命令文本 build 197 起是 **4096 字节**（`BridgeCommand.text`），`.fne` 与 `Core.dll` 结构体已同步，
  **必须两个文件一起安装**，不能只换其中一个。
- `重定向` 规则文本上限 2 KB（`webRedirect[2048]`）。
- 圆角是 HWND 区域裁剪（`SetWindowRgn`），边缘没有抗锯齿；要抗锯齿需要 WebView2 组合合成，
  而 WPF 没有官方的 `RootVisualTarget` 宿主（只支持 IDCompositionVisual / UWP Visual），暂不做。
- 网页圆角与窗口圆角要手动设成同一个像素值（窗口 `圆角` 与 `WPF网页.圆角`）。
- 沙箱里跑 `demo web` 必然 `E_UNEXPECTED`，这不代表真实桌面失败。

### 0.4 下一会话建议步骤

1. 用户在 IDE 里复测：`WPF窗口`（`透明窗口`=真，`圆角` 例如 20）+ `WPF网页`（`圆角` 20、`网址` 填一个页面），
   看网页是否铺满且四角被裁圆；
2. 若圆角边缘锯齿明显，再讨论是否给网页外面加一圈 WPF 边框挡住（HwndHost 会盖住 WPF，
   只能靠 `SetWindowRgn` 或给窗口加边框）；
3. 验证 F12、Network 抓包/过滤、Fetch 拦截/继续/重定向/伪造响应。

### 0.5 不要回退的东西

- `WPF窗口.透明窗口`（propId 242）必须保留，默认真；
- `WPF网页.圆角`（propId 243）与 `Web.ApplyRadius`；
- WebView2 DLL 已提交，构建/安装脚本已带 `Microsoft.Web.WebView2.Wpf.dll`；
- E04 的 14 条命令、5 个事件、CDP 逻辑都已实现，不要重写；
- 媒体播放器已完成，不要因 WebView2 改动它。

已实现 kind 0–41：

```text
0窗口 1容器 2按钮 3菜单 4网格 5堆叠 6停靠 7换行 8画布 9边框
10滚动视图 11分组框 12标签页 13展开面板 14分割条 15弹出层 16标签 17编辑框 18密码框 19富文本框
20复选框 21单选按钮 22切换按钮 23组合框 24数值框 25滑块 26进度条 27图片框 28超链接 29提示
30分隔线 31日期选择 32日历 33颜色选择器 34等待动画 35列表框 36列表视图 37数据表格
38树型框 39WPF数据类 40分页条 41数据集合
```

图标 1001–1042。

## 2. 本轮完成：C07 数据绑定 + C08 虚拟化列表（build 181）

### C07 数据绑定

- 列表视图/数据表格新增属性：
  `数据源`(191) / `数据源ID`(192) / `自动列`(193) / `自动刷新`(194) / `分页条`(195) / `分页条ID`(196)。
- 分页条新增属性：`数据源` / `数据源ID` / `自动刷新`。
- 新增命令（列表视图/表格/分页条通用）：
  `绑定数据集合` / `刷新绑定` / `解除绑定` / `取绑定数据源`。
- 数据集合增删改/排序 -> `RefreshBoundViews` 自动刷新所有绑定视图与分页条。
- 分页条翻页（命令或 WPF 点击）-> `RefreshViewsForPager` 刷新绑定视图；WPF 点击的页码现在会回写原生属性。
- 绑定为单向：数据集合 -> 视图；绑定期内 `加项目/置项目文本` 等编辑命令被忽略。

### C08 虚拟化列表

- 绑定视图不再复制全部行到 4096 字节的 `项目`：
  原生写 UTF-8 临时文件（稳定路径 + 原子替换），发 `P_VIEW_IMPORT`；
  WPF `ListView`/`DataGrid` 虚拟化，只创建可见行。
- `WPF数据集合` 运行期改用 `CUnit::dsRows` 动态 vector，突破属性块 4096 字节限制；
  超出部分不随工程保存。
- 验证：`demo bind` 1000 行、5 条/页、200 页、WPF 点击下一页；`fnesim` TestLargeDataSet 1000 行/第 10 页。

## 2.0 本轮完成：D01/D02 菜单项增强（build 184）

- `WPF菜单.菜单项` 新增前缀语法：
  - `*文本` = 勾选（显示 ✓）
  - `#文本` = 禁用（灰色、不可点）
  - `-` / `--` = 分隔线
  - `@图标路径|文本` = 16×16 图标 + 文本
- 前缀可组合，如 `*#打开`；WPF 菜单栏和下拉子菜单都支持。
- 原生回退菜单栏去掉前缀显示纯文本（子菜单原生回退不展开）。
- 新增 `demo menuopen`（垂直菜单）展示勾选/禁用/分隔线/图标；`demo menu` 展示子菜单。
- 验证：`demo menu` / `menuopen`、`fnetest` 42/177、`fnesim`、`smoke` PASS。

## 2.0.1 本轮完成：D03 右键菜单（build 185）

- 复用 `WPF菜单`，新增属性：`菜单模式`（0 菜单栏/1 右键菜单）、`目标组件`、`目标组件ID`；
- 新增命令 `弹出右键菜单`（WPF 下主动弹出）；
- 目标组件右键自动弹出 WPF `ContextMenu`，复用 `* / # / - / @图标|文本` 语法；
- 目标组件/菜单销毁时自动解除；设计期 `目标组件ID` 在目标创建后由原生解析成句柄；
- 属性块升到 **v42**，`WPF菜单` 35 属性，库 42 类型 / 178 命令；
- `demo context` 验证：右键按钮弹出菜单（勾选复制、禁用删除、分隔线、图标属性）。

## 2.0.2 本轮完成：D05 WPF状态栏（build 186）

- 新类型 `WPF状态栏`（kind 42，34 属性、1 事件、5 命令，图标 1043）；
- 左侧 `文本`、右侧 `右侧文本`；字体/字号/粗斜下划线/对齐/前景色；
- 背景/边框/圆角/内边距/不透明度/透明/磨砂；布局附加属性；
- WPF `Border` + 双栏 `Grid`，右侧文本前置竖线；原生回退 GDI 绘制；
- 点击触发 `被单击`；命令 `取状态栏句柄` / `取文本` / `置文本` / `取右侧文本` / `置右侧文本`；
- 属性块升到 **v43**，库 43 类型 / 183 命令；`demo status` 截图验证。

## 2.0.0.2 本轮修复：WPF网页圆角 + 去掉透明窗口限制（build 195）

- 新增 `WPF网页.圆角`（propId 243，自定义索引 8，0–128）：`SetWindowRgn` 裁 WebView2 宿主 HWND，
  按 `GetDpiForWindow` 缩放、`LayoutUpdated` 里去抖重算；设计期/原生回退占位框同样按它画圆角。
- 删除 700ms 后的重复 `EnsureCoreWebView2Async`：设置 `Source` 时 WPF 控件会自己初始化，
  二次初始化在失败状态下抛 `NullReferenceException`。
- `WPF窗口.透明窗口` 不再需要设为假（结论修正：这是上一轮的误判）。
- 初始化失败时网页区域显示原因（含 HRESULT）+ 触发「错误」事件，不再是空白。
- 属性块 **v51**，网页 23 属性，库 49 类型 / 232 命令；`demo web` 设圆角 18。

## 2.0.0 上一轮修复：WebView2 宿主（build 193）

- 新增 `WPF窗口.透明窗口`（propId 242，默认真）；~~WebView2 宿主必须设假~~（build 195 已推翻，两种都可用）。
- 窗口不再做 `Opacity 0→1` 动画：WPF 会变成 layered 窗口，WebView2 报无效句柄。
- WebView2 初始化延迟到 `ContentRendered` 后（700ms）执行。~~（build 195 改为控件自动初始化）~~
- 固定版 x86 运行时 133 已下载到 `build\runtime\wv2fixed`，可用 `WEBVIEW2_BROWSER_EXECUTABLE_FOLDER` 指定。
- 当前结果：控制器可创建（无 E_UNEXPECTED），但固定运行时 133 的浏览器进程仍会 `BrowserProcessExited`；需换 150 x86 固定运行时或在正常桌面安装 x86 Evergreen 后复测。

## 2.0.0.1 E04 WPF网页（build 192）

- 新类型 `WPF网页`（kind 48，22 属性、5 事件、14 命令，图标 1049）；
- WebView2 Core/Wpf/Loader 1.0.2088.41 已引入 `managed\lib`、随库安装；
- F12 DevTools、Network 抓包/过滤、Fetch 拦截/继续/重定向/伪造响应、导出 JSONL；
- 属性块 **v49**，49 类型 / 232 命令；
- `fnetest`/`fnesim`/`smoke` 通过；**WebView2 控制器在本机受限桌面返回 E_UNEXPECTED，必须在交互桌面复测**。

## 2.0.1 E01 WPF媒体播放器（build 191）

- 新类型 `WPF媒体播放器`（kind 47，27 属性、4 事件、14 命令，图标 1048）；
- FFmpeg CLI 解码 `bgra` 原始帧 -> WPF `WriteableBitmap`，保留 Alpha；
- Alpha MOV：ProRes 4444 / QTRLE / PNG-in-MOV（由 FFmpeg 解码能力决定）；
- 时间轴/帧模式、按时间/帧跳转、导出当前帧/指定帧 PNG（Alpha）；
- 音量/静音/循环/自动播放/内置控件；音频用 WPF MediaPlayer 基础同步；
- 属性块 **v48**，48 类型 / 218 命令；
- 实测 3s/90 帧 Alpha MOV：打开完成/位置/结束事件、导出 PNG Alpha 正确。

## 2.0.1 E02 WPF形状（build 190）

- 新类型 `WPF形状`（kind 46，22 属性、1 事件、5 命令，图标 1047）；
- 矩形/椭圆/线/路径；填充/线条/线宽/圆角/不透明度/线方向；
- WPF Shape + 原生 GDI 回退；属性块 **v47**，47 类型 / 204 命令；
- `demo shape` 截图验证。

## 2.0.2 D04 WPF工具栏（build 189）

- 新类型 `WPF工具栏`（kind 45，37 属性、1 事件、3 命令，图标 1046）；
- 项目语法：`*` 勾选 / `#` 禁用 / `-` 分隔线 / `@图标|文字`；
- 图标大小、显示文字、水平/垂直、间距、字体/颜色/皮肤/磨砂、布局附加属性；
- 事件 `项目被单击`（索引+文本）；命令 `取工具栏句柄` / `取项目数` / `取项目文本`；
- WPF StackPanel 按钮；原生回退 GDI 绘制文字/分隔线；
- 属性块升到 **v46**，库 46 类型 / 199 命令；`demo toolbar` 截图验证；
- **M3 全部完成**。

## 2.0.3 D09 WPF托盘图标（build 188）

- 新类型 `WPF托盘图标`（kind 44，12 属性、3 事件、7 命令，图标 1045）；
- 基于 `Shell_NotifyIconW` + `TrackPopupMenu`，不依赖 WPF；
- 图标（ICO/BMP）、提示文字、右键菜单（支持 `*` / `#` / `-`）、显示开关；
- 事件：`被单击` / `被双击` / `菜单项被单击`（索引+文本）；
- 命令：`取托盘句柄` / `显示托盘` / `隐藏托盘` / `置图标` / `置提示` / `置菜单` / `弹出托盘菜单`；
- 组件销毁时自动 `NIM_DELETE` 并释放图标；
- 属性块升到 **v45**，库 45 类型 / 196 命令；`fnesim` type[44] 验证。

## 2.0.4 D10 WPF通知条（build 187）

- 新类型 `WPF通知条`（kind 43，38 属性、2 事件、6 命令，图标 1044）；
- 类型 0 信息 / 1 成功 / 2 警告 / 3 错误；可选图标路径；
- 标题/正文、字体/颜色/皮肤/磨砂、布局附加属性；
- 可关闭、自动关闭毫秒（原生定时器，到点隐藏并触发「关闭」）；
- 命令：`取通知条句柄` / `显示通知` / `隐藏通知` / `置标题` / `置文本` / `取通知状态`；
- 属性块升到 **v44**，库 44 类型 / 189 命令；`demo notify` 截图验证；
- `fnesim` TestNotify 验证 120ms 自动关闭状态与关闭事件。

## 2.1 D06–D08 对话框 + 超时（build 182–183）

- 新增 7 个全局命令（不新增类型）：
  `WPF信息框` / `WPF警告框` / `WPF错误框` / `WPF询问框` /
  `WPF打开文件` / `WPF保存文件` / `WPF选择文件夹`。
- 同步协议：`ELWP_MSG_DIALOG` + `DialogRequest`（`elwp.h` / `Protocol.cs` / `Bridge.cs` / `Ui.cs`）。
- WPF 桥可用：WPF 线程弹 `MessageBox` / `OpenFileDialog` / `SaveFileDialog` / `FolderBrowserDialog`；
  原生回退：`MessageBoxW` / `GetOpenFileNameW` / `GetSaveFileNameW` / `SHBrowseForFolderW`。
- `ELWP_TEST_DIALOG=1` 自动返回默认结果，供 `fnesim` 无人值守测试。
- build 183 增加消息框 `超时` 参数（毫秒，0=不超时）：到点自动关闭并返回 2（取消）。
  WPF 用自绘模态窗口 + `DispatcherTimer`；原生回退用 `MessageBoxTimeoutW` 并按实际耗时兜底。
- 验证：`fnetest` 42/177、`fnesim` TestDialogs、`smoke` PASS；`demo dialog` WPF/原生超时均返回 2。

### 近期完成（倒序）

- build 198 全局命令：zlib 压缩/解压 + 正则替换（`worktest` 覆盖 1MB/20MB）
- build 197 E04：运行期重定向增删改（`置/加/删/清空/取重定向`）
- build 196 E04：`伪造响应`/`执行脚本`/`注入脚本` 支持 `@本地文件`（资源替换）
- build 195 E04 收尾：`WPF网页.圆角`（HWND 区域裁剪）、去掉「透明窗口=假」限制、初始化改为控件自初始化、失败显示原因
- build 189 D04 WPF工具栏（图标/文字/勾选/禁用/分隔线）
- build 188 D09 WPF托盘图标（Shell_NotifyIcon、右键菜单、单击/双击）
- build 187 D10 WPF通知条（类型/关闭/自动关闭、GDI 回退）
- build 186 D05 WPF状态栏（左右文本、点击事件、GDI 回退）
- build 185 D03 右键菜单（复用 WPF菜单，ContextMenu + 目标组件绑定）
- build 184 D01/D02 菜单项勾选/禁用/分隔线/图标
- build 183 消息框超时自动取消（WPF 自绘定时弹窗 + 原生 MessageBoxTimeoutW）
- build 182 D06–D08 对话框全局命令（WPF 同步弹窗 + 原生回退）
- build 181 C07 数据绑定 + C08 虚拟化列表（绑定/分页联动/1000 行）
- build 180 C06 `WPF数据集合`（行列/单元格/增删改/排序）
- build 179 C05 `WPF分页条`（0 基、自动/外部模式、原生回退）
- build 178 `WPF数据类`（JSON/XML 路径查询，14 命令）
- build 177 C04 `WPF树型框` + `解析JSON`
- build 176 C03 `WPF数据表格` 编辑/行号/单元格/排序/统计/筛选
- build 173 C02 `WPF列表视图` 列管理 + 导入虚表
- build 171 C01 `WPF列表框`

## 3. 固定约定

- 属性索引 = 属性表顺序，前 8 项是易语言固定属性。
- 属性块只追加、不改旧字段；当前 `ELWP_BLOB_VERSION 41`。
- 新增组件/属性/命令要同步：
  `elwp.h`、`unit.cpp`（默认值/映射/Get/Set/创建/命令）、`binding.cpp`（绑定）、
  `libinfo.cpp`（属性表/命令表/类型表/图标）、`paint.cpp`（设计期/回退）、
  `managed/src/Protocol.cs`（UnitBlob 字段必须与原生完全一致）、`managed/src/Ui.cs`、
  `tools/fnetest.cpp`（计数数组）、`tools/fnesim.cpp`（测试/跳过规则）、
  `docs/components.md`、`docs/status.md`。
- 构建：`tools\build.ps1`；安装：复制 `build\fne\ELanguageWPF.fne` 与 `ELanguageWPF.Core.dll` 到 `D:\Language-E\lib`。
- 测试：`build\tools\fnetest.exe build\fne\ELanguageWPF.fne`、`fnesim.exe`、`smoke.exe`、`demo.exe ... bind`。
- E 语言完整重启 IDE 后才加载新 `.fne`。

## 4. 下一步

E01/E02/E04 已完成，M4 还剩 E03/E05/E06/E07：

1. **用户在 E IDE 复测 build 200**：`WPF网页` 圆角（`透明窗口` 保持真）、导航/F12/抓包/过滤/Fetch 改包；
   媒体播放器、形状、工具栏、托盘、通知条、状态栏一起过一遍。
2. 媒体完善：精确帧定位、音频同步、硬解/性能；可选 FFmpeg 原生库替代 CLI。
3. E03 绘图板 / E05 图表 / E06 动画 / E07 变换。

## 5. 待办 / 已知问题

1. IDE 复测 build 200（见上）；WebView2 圆角是 HWND 区域裁剪、边缘无抗锯齿，若需要抗锯齿再评估。
2. 绑定单向：表格 `置单元格文本/排序` 不写回数据集合；分页条只联动显式绑定它的视图。
3. 绑定视图的 `项目` 文本是当前页预览（原生回退用），不是全量数据。
4. 数据集合超出属性块 4096 字节的运行期行不随工程保存。
5. 数据类 JSON/XML 是轻量路径解析，未覆盖全部 XML 命名空间/JSON 转义边界。
6. 分页条 WPF 按钮已改为「上一页/下一页」，原生回退仍为 `< 第 N/M 页 >`。
7. 对话框是同步的：原生 UI 线程会等待用户关闭对话框；不要在其他对话框的回调里再次弹对话框。
8. WPF 文件/文件夹对话框已编译并走标准 API，但本项目内无法无人值守点击，需在 IDE 内手工复测一次。

## 6. 最近提交

```text
6597ff5 feat: WPF网页支持从本地文件替换资源（@文件，build 196）
2601727 fix: WPF网页圆角裁剪与初始化修复（build 195）
f48a988 docs: build 195 交接与术语澄清
17c7d23 feat: E04 WPF网页（WebView2/F12/抓包改包，build 192）
9ca4765 feat: E01 WPF媒体播放器（Alpha MOV/导出帧，build 191）
c458ac5 feat: E02 WPF形状（build 190）
f4af5cf feat: D04 WPF工具栏（build 189，M3 完成）
ef327a6 feat: D09 WPF托盘图标（build 188）
a866ac4 feat: D10 WPF通知条（build 187）
9eca50e feat: D05 WPF状态栏（build 186）
eafa6f9 feat: D03 右键菜单（复用 WPF菜单，build 185）
36abf87 feat: 菜单项勾选/禁用/分隔线/图标（build 184）
957d0eb feat: 消息框支持超时自动取消（build 183）
d74e32b feat: D06-D08 消息框/文件对话框/文件夹选择（build 182）
fe86e4e feat: C07 数据绑定 + C08 虚拟化列表（build 181）
4354ef4 feat: 新增 C06 WPF数据集合（非可视行列数据，build 180）
edd34e6 feat: 分页条原生回退绘制/点击（build 179）
ba27100 feat: 新增 C05 WPF分页条（自动/外部模式，build 179）
d28f56e feat: 新增 WPF数据类 JSON/XML 路径查询（build 178）
c0cbcca feat: C04 WPF树型框 + JSON 解析（build 177）
```
