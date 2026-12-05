# 进度日志

## 2026-12-05 · M0 垂直切片

### 环境勘察

- 易语言 5.95：`D:\Language-E`，支持库 SDK 位于 `sdk\cpp\elib`（`lib2.h` 等），示例 `sdk\cpp\samples\HtmlView` 为组件型支持库参考。
- 工具链：VS 2026（MSVC 14.51，x86）、.NET SDK 10、.NET Framework 4.8 参考程序集。
- 发现两处必须处理的兼容问题：
  1. 现代 MSVC 拒绝 SDK 头中函数指针 typedef 的默认参数（C2383）→ 构建脚本生成去掉默认参数的本地 `build\sdk\lib2.h`；
  2. SDK 头是 GBK 编码 → 构建时转 UTF-8，源文件用 `/source-charset:utf-8 /execution-charset:.936`，保证中文字面量以 GBK 进入 DLL。

### 已实现

- 原生支持库 `ELanguageWPF.fne`（x86）：
  - `GetNewInf` 通过 `.def` 导出为无修饰名；
  - 3 个窗口组件类型：`WPF窗口`、`WPF容器`、`按钮`，各 14 / 12 / 14 个属性（含 8 个固定属性）、1 个事件、成员命令；
  - 设计期创建原生占位窗口（灰底 + 边框 + 名称），**不加载 CLR**；
  - 运行期延迟初始化 CLR（`ICLRRuntimeHost::ExecuteInDefaultAppDomain`），字符串协议驱动托管侧；
  - 运行期由父窗口线程把 WPF 子窗口 `SetParent` 到组件窗口（避免跨线程 `SetParent` 死锁）；
  - 事件：托管回调 → `PostMessage` → 组件窗口过程 → `NRS_EVENT_NOTIFY2`。
- 托管桥 `ELanguageWPF.Core.dll`（net48 x86，纯代码构建 UI，无 XAML 编译）：
  - WPF 专用 STA 线程 + `Dispatcher`；
  - 窗口/容器/按钮三种宿主，属性即时生效；
  - 按钮单击、容器单击回调。
- 构建：`build.cmd` / `tools\build.ps1`，一条命令产出 `.fne` + `Core.dll` 并复制到同目录。
- 开发工具：`tools\fnetest.cpp`（校验 `GetNewInf` 结构）、`tools\smoke.cpp`（运行时创建组件并检查子窗口）。

### 验证结果

- `fnetest`：格式号 20000101、3 个数据类型、5 条命令；属性/事件表内容与中文名称正确（GBK → UTF-8 显示正常）。
- `smoke`：创建按钮组件后父窗口子窗口数 = 2（占位窗口 + WPF 宿主窗口），退出码 0，无死锁。
- `fnesim`：模拟易语言运行时的完整调用序列，3 个组件全部通过 —— 设计期创建、属性逐项往返（14/12/14）、属性数据块保存与重建、成员命令、运行期创建（WPF 子窗口出现）、事件（窗口尺寸 2 参数 / 按钮与容器单击 0 参数）、销毁。
- 待验证：在易语言 5.95 IDE 中加载 `.fne`、工具箱拖放、属性面板、事件表、运行期交互（清单见 [ide-test.md](ide-test.md)）。

### 2026-12-05 · 圆角外的背景采样（build 21）

用户问能否按圆角把额外区域真正透明掉。结论：普通子窗口没有逐像素 alpha，只有“区域挖空（真透明但锯齿）”和“背景色填充（平滑但非真透明）”两条路。

- build 21 改进填充方式：从组件四周的屏幕像素采样（多数表决），按钮叠在容器上时能取到容器底色，而不是父窗体底色；
- 限制：渐变/图片/背景复杂时仍可能不贴合；
- 构建号 21。

### 2026-12-05 · 按钮浮到桌面的真正原因（build 20）

用户运行日志显示：`setparent err=0 parent=00000000 expect=00E70A54` —— SetParent 调用后 GetParent 仍是 0，窗口没有真正挂接。

原因：代码先 `SetParent` 再把 `WS_POPUP` 改成 `WS_CHILD`。对 WS_POPUP 窗口先 SetParent 不会真正改变父子关系，随后改样式时窗口又回到桌面顶层。

- 修复：先改样式（去掉 WS_POPUP/WS_CAPTION，加上 WS_CHILD|WS_VISIBLE），再 SetParent；
- demo 验证 `setparent err=0 parent=... expect=...` 一致；
- 用户进程 `dpi awareness=0`（非感知），WPF 线程固定为非感知；
- 构建号 20。

### 2026-12-05 · 宿主 DPI 感知对齐（build 19）

用户反馈 demo 外观正常、但放进易语言就“很奇怪”，怀疑调用方式。

分析：demo.exe 是 DPI 非感知的，而易语言调试进程的感知级别可能不同；之前我们强行把进程/线程改成某一级别，在另一种宿主下就会尺寸/清晰度异常。

- build 19 改为用 `GetThreadDpiAwarenessContext`/`GetAwarenessFromDpiAwarenessContext` 读取宿主当前级别，WPF 线程按同级别设置（unaware/system/per-monitor），不再强行改写；
- 检测结果写入跟踪日志 `dpi awareness=N`；
- 构建号 19。

### 2026-12-05 · 焦点白边与“XP 风格”（build 18）

用户反馈：点击按钮获得焦点后按钮内缩、出现一圈白边，窗口看起来变成 XP 风格。

定位：build 17 在 GotFocus 时把 BorderThickness 从 0 改成 1、边框色设为前景色（白色），既占用了 1px 内部空间（内缩），又画出一圈白边；这种“凸起/描边”观感很像经典按钮。

- 构建号 18

### 2026-12-05 · 平滑圆角与按钮反馈（build 17）

用户反馈：区域挖角后全是锯齿，按钮也没有焦点反馈。

处理：
- 去掉 `SetWindowRgn`（1 位裁剪必然锯齿），回到 WPF Border 抗锯齿圆角 + 宿主底色填充；
- 首次 `WM_PAINT` 时从父窗口 DC 采样真实底色，新增 `bgp|handle|color` 命令更新 WPF 宿主 Grid 背景；
- 按钮自绘悬停/按下状态（背景变暗）、获得焦点时 1px 边框、支持 Enter/Space 触发；
- 构建号 17。

已知限制：组件叠在另一组件/图片/渐变上时，圆角处填的是父窗体底色，可能不完全贴合；真正逐像素透明需要顶层分层窗口。

### 2026-12-05 · 按钮“跳出窗口”与圆角透明（build 16）

现象：调试运行时按钮单独出现在桌面左上角；圆角四角不是透明而是白/底色。

根因（跳出窗口）：build 15 让 WPF 线程 per-monitor DPI 感知，而易语言父窗口是 DPI 非感知，两者感知级别不一致，`SetParent` 失败，WPF 顶层窗口停留在桌面 (0,0)。

修复：
- 加载 CLR 前强制进程/线程 DPI 非感知，WPF 线程也设为非感知，保证与易语言父窗口一致；
- 去掉 build 15 的物理像素换算，按虚拟坐标传尺寸；
- 用 `SetWindowRgn(CreateRoundRectRgn)` 同时给占位窗口和 WPF 子窗口挖出圆角，四角真正透明（父窗体透出）；
- 代价：区域边缘是 1 位裁剪，可能有轻微锯齿；
- 验证：demo 枚举子窗口，占位与 WPF 窗口 rgnType 均为 3（COMPLEXREGION）；
- 构建号 16。

### 2026-12-05 · DPI 错位根因与 build 15

用户反馈：200% 缩放下窗口整体没放大、标题栏却放大了（右上角内容被裁一半）；按钮圆角有白边、获得焦点后圆角消失、字体焦点后才变。

根因：易语言进程是 DPI 非感知的，原生线程拿到的客户区是**虚拟坐标**（如 296×152）；而运行期加载 CLR/WPF 后，WPF 线程是 DPI 感知的，把 296 当成**物理像素**按 192 DPI 布局 → 内容只有一半大小，标题栏相对变大。

build 15：

- WPF 线程启动时显式 `SetThreadDpiAwarenessContext(PER_MONITOR_AWARE_V2)`；
- 原生把客户区尺寸按系统缩放（EnumDisplaySettings 物理宽度 / GetSystemMetrics 虚拟宽度）换算成物理像素后再传给 WPF；
- 按钮不再使用 WPF Button 默认模板，改为圆角 Border + TextBlock，避免焦点/主题画出的方形底和字体变化；字体统一 Microsoft YaHei；
- 构建号 15。

### 2026-12-05 · 圆角渲染与 DPI

用户反馈：按钮圆角初次加载有锯齿、获得焦点后圆角尺寸变化；窗口顶部标题栏像被切掉一半、标题看不见。

排查：

- 本机系统缩放为 **200%**（`AppliedDPI=192`），易语言进程是 DPI 非感知，WPF 在宿主进程中同样按 96 DPI 渲染后被 DWM 放大，圆角边缘会发虚/有锯齿；
- 之前用 `RectangleGeometry` 对根 Border 做 `Clip` 实现圆角，`ActualWidth/ActualHeight` 在布局完成前为 0，导致裁剪区域在创建时/布局后不一致——这正是“初次与获得焦点后尺寸不一样”和“标题栏被切掉一半”的来源；
- 用 `PrintWindow` 截图只能抓到 GDI 占位层，WPF 的 DirectX 内容抓不到，无法在本会话做像素级验证。

build 14：

- 去掉根 Border 的 `Clip`，改为用 Border 自带的 `CornerRadius` 绘制圆角：窗口根 Border 圆角、标题栏单独设置上方两角圆角；按钮改为“圆角 Border + 透明 Button”，避免裁剪；
- 开启 `UseLayoutRounding` / `SnapsToDevicePixels`，减少半像素导致的锯齿；
- 构建号 14。

### 2026-12-05 · build 12 实测：属性编辑恢复；build 13 圆角

用户确认：标题/文本可编辑、颜色不再改坐标、圆角不再改尺寸（build 12 的属性索引修复生效）。

- 遗留 1：设计期改圆角没有视觉变化——占位窗口之前只画矩形。build 13 改为采样父窗口底色 + `RoundRect` 画圆角；运行时用父底色填充宿主 Grid 并按圆角裁剪（子窗口无逐像素透明，只能模拟）。
- 遗留 2：用户反馈“按钮点击后标题被改变”，需要确认改的是按钮文本还是窗口标题，以及代码里写的是哪个属性。

### 2026-12-05 · 属性索引根因：回调收到的是“自定义属性”的 0 基索引

对照 SDK 的 HtmlView 示例发现：属性表里虽然按“固定 8 项 + 自定义项”排列，但
`ITF_GET_PROPERTY_DATA` / `ITF_NOTIFY_PROPERTY_CHANGED` 收到的 `nPropertyIndex`
是**自定义属性**的 0 基索引（HtmlView 的 0 对应“字体大小”，即表中的第 9 项）。

我们此前把回调索引当成整张表的索引，于是：

- 容器改「背景色」（自定义 #0）→ 被当成「左边」，窗口跳到颜色值 255；
- 改「圆角」（自定义 #2）→ 被当成「宽度」，宽度变成 30；
- 改「标题」（自定义 #0）→ 被当成「左边」，把文本指针当坐标，窗口飞出，IDE 卡死；
- 读属性时同样错位，所以「圆角」显示的是宽度值，且改完无法保存。

修复（build 12）：`PropIdForIndex` 改为按自定义索引映射；移除回调里的固定属性处理
（固定属性由易语言系统自己处理）；`fnesim` 同步改为只遍历自定义属性并断言返回值为假。
构建号 12。

### 2026-12-05 · IDE 自动化排查与 build 11

用本机易语言直接打开测试工程（`测试用e语言源码.e`）验证到：

- `ITF_CREATE_UNIT` 的 `pAllData` 尺寸正是 492 字节（我们的 `UnitBlob`），说明属性块保存/回传格式是对的；
- `NAS_CREATE_CWND_OBJECT_FROM_HWND` 返回了有效的 CWnd*（`eunit=02775140` 等），HUNIT 修复方向正确；
- 创建完成后 IDE 会向每个组件发送 `WM_APP+111`（WU_INIT）和 `WM_APP+118`（WU_INIT2）；
- IDE 会子类化组件窗口：直接 `PostMessage` 鼠标点击不会进入我们的窗口过程（被子类过程吞掉），因此无法用消息模拟选中/编辑。

系统事件日志中 e.exe 的崩溃点为 `e.exe+0x92708`，反汇编对应 `cmp byte ptr [eax],0`（字符串判空），即 IDE 在属性处理中拿到了**无效的字符串指针**。因此 build 11：

- `ITF_GET_PROPERTY_DATA` 先把输出结构清零，再填值；找不到组件时记录日志并返回，避免 IDE 忽略返回值时读到未初始化指针；
- 跟踪日志路径改到 `.fne` 同目录（`D:\Language-E\lib\ELanguageWPF-trace.log`），便于收集；
- 构建号 11。

### 2026-12-05 · build 8 实测：选中/移动已恢复，剩两个新问题

用户反馈（build 8）：

- ✅ 组件可以选中、可以拖动、可以修改位置；
- ✅ `WPF容器` 可以放置；
- ❌ 修改「标题 / 文本」属性时 IDE 卡死；
- ❌ 容器修改背景色时组件坐标会变，不同颜色对应不同坐标。

处理（build 9）：

- 跟踪日志改为**默认开启**（`ELWP_TRACE=0` 可关闭），并记录：`setprop enter/applied/done`、`getprop -> 值`、`geom 新坐标`、`create` 的 `pAllData` 尺寸与魔数、`WM_SETTEXT` 等，用于定位卡死点；
- 标题/文本变化时同步 `SetWindowText`，避免 IDE 用窗口文本校验时反复比较；
- 构建号 9。

待用户复现后提供 `%TEMP%\ELanguageWPF-trace.log`；同时可通过保存后的 `.e` 里 `ELWP` 属性块核对背景色与几何数据。

### 2026-12-05 · 真正根因：HUNIT 必须是易系统创建的 CWnd*

对照 Delphi SDK 的 `ELib_RegControl` 实现发现关键约定：库不能把自己的对象指针当作 HUNIT 返回，必须先调用 `NAS_CREATE_CWND_OBJECT_FROM_HWND` 让易系统为组件窗口创建 CWnd 对象，并以该对象作为 HUNIT；后续所有 `ITF_*` 回调收到的 `hUnit` 也是这个 CWnd*，需要库自己映射回内部对象。

我们之前直接把 `CUnit*` 当 HUNIT 返回，IDE 把它当成 CWnd*/内部结构使用，于是出现：无法选中、改属性崩溃、容器拖入崩溃、保存后位置错乱。之前的 `GWLP_USERDATA` 冲突是次要问题。

修复（build 8）：

- 创建时调用 `NAS_CREATE_CWND_OBJECT_FROM_HWND` 取得 `eUnit` 并作为 HUNIT 返回；销毁时 `NAS_DELETE_CWND_OBJECT`；
- 所有属性回调按 `eUnit` 反查组件（`FindUnitByHUnit`）；
- 成员命令按 `formID/unitID` 反查（`FindUnitByIDs`），不再依赖 `NRS_GET_AND_CHECK_UNIT_PTR`；
- `WU_GET_WND_PTR` 返回 `eUnit`；
- `fnesim` 模拟 `NAS_*` 并回归通过；构建号 8。

### 2026-12-05 · 设计期崩溃复盘：疑似 GWLP_USERDATA 冲突

现象（build 4 实测）：`WPF容器` 拖入即崩、进程消失；`WPF窗口`/`WPF按钮` 无法选中/移动/改属性。

排查：组件窗口把 `CUnit*` 存进 `GWLP_USERDATA`。易语言设计器/运行时同样需要用这个槽位标识组件窗口，双方互相覆盖：IDE 读到我们的指针当作自己的数据、我们又可能把 IDE 的指针当作 `CUnit` 解引用——这与“选中失效 + 操作即崩”的现象吻合。

修复（build 6）：

- 不再使用 `GWLP_USERDATA`，改为库内 `HWND → CUnit` 注册表（`FindUnitByHwnd`），窗口过程、`WU_GET_WND_PTR` 全部走该表；
- 修正 `UD_CURSOR` 属性返回值：同时写 `m_data.m_pData` 与 `m_nDataSize`，避免 IDE 读到未初始化的长度；
- 所有属性/接口回调加 SEH 保护，出现异常时记录并返回失败，而不是让 IDE 进程崩溃；
- 构建号升到 6。

注：用户提供的 `build\dist\测试用e语言源码.e` 是 0 字节，无法作为测试工程。

### 2026-12-05 · IDE 实测反馈 2：容器闪退、窗口/按钮无法选中移动

现象（用户反馈）：工具箱已经出现组件（24×24 图标修复生效）；`WPF容器` 拖拽/调用即闪退；`WPF窗口`、`WPF按钮` 拖到窗体后不能被选中、不能移动。

处理：

- 补 `WU_GET_WND_PTR`（`WM_APP + 2`）：SDK 要求窗口单元能由 HWND 反查组件指针，IDE 选中和运行时事件反馈都会用到；之前未处理会返回 0，可能是“无法选中/移动”的直接原因；
- 组件窗口改为使用 IDE 传入的 `dwStyle`（官方 HtmlView 示例同样是 `dwStyle | WS_CHILD | WS_CLIPSIBLINGS`），此前完全忽略该参数；
- 三个组件的成员命令改为不同名称（取窗口句柄/取容器句柄/取按钮句柄），避免同名成员命令在 IDE 方法表里冲突；
- 创建入口增加空父窗口保护与负尺寸钳制；跟踪日志增加创建步骤、`dwStyle`、鼠标/命中测试消息，用来定位闪退发生在哪一步；
- 构建号升到 4。

### 2026-12-05 · IDE 首次反馈：工具箱无组件

用户反馈：支持库能在配置里勾选，但工具箱没有出现 `WPF窗口` / `WPF容器` / `WPF按钮`。

排查与处理：

- `m_dwUnitBmpID` 之前被设为 1/2/3，但该字段是**位图资源 ID**（SDK 示例用 `IDB_HTMLVIEWER_BITMAP = 1000`，资源是 24×24 BMP），库里并不存在这些资源；IDE 取不到组件图标时可能直接跳过该组件。先将三个类型的图标 ID 全部改为 0（SDK 文档明确 0 表示无图标），排除该因素；
- 构建号升到 2，避免 IDE 复用旧的库信息缓存；
- 进一步对照 SDK 示例（HtmlView 用 `IDB_HTMLVIEWER_BITMAP=1000`、Delphi 示例用 101）确认：该字段必须是库内 **24×24 位图的数字资源 ID**。已内嵌 `1001/1002/1003` 三张 24×24 图标，三个类型分别指向它们，构建号升到 3；
- 让窗口组件引用「取标题」命令，消除未被任何类型引用的成员命令；
- 待用户替换 `.fne` 并**完全重启 IDE**后复测。

如果重启后仍无组件，需要用 `ELWP_TRACE=1` 的日志确认 IDE 是否真的调用了 `GetNewInf`：日志出现 `GetNewInf build=2 types=3` 说明库已加载，问题在类型表解析；完全没有日志则说明 IDE 没有加载这个 DLL（路径/配置/重启问题）。

### 2026-12-05 · IDE 前加固

- 文本属性 `ITF_GET_PROPERTY_DATA` 改为返回组件内部缓冲区（与 SDK 的 HtmlView 示例一致），不再依赖设计期的 `NRS_MALLOC`，避免 IDE 属性面板文本显示为空；
- 第三个组件中文名 `按钮` → `WPF按钮`，避免与系统自带「按钮」在工具箱重名；
- 新增 `ELWP_TRACE=1` 环境变量开关，记录创建/属性读写/事件调用到 `%TEMP%\ELanguageWPF-trace.log`，便于根据 IDE 实测日志定位问题；
- 修复销毁路径死锁：`WM_NCDESTROY` 中同步调用托管销毁会与父窗口销毁互相等待，改为 `BeginInvoke` 异步清理；该问题在独立演示程序关闭窗口时复现并已排除；
- 事件回调线程改为只取窗口句柄（`FindHwndByBridge`），避免持锁后解引用已释放的组件；
- 新增 `tools\demo.cpp`：在普通 Win32 窗口里直接显示三个 WPF 组件，用于把“WPF 侧问题”和“易语言集成问题”分开；
- 支持库内嵌组件图标（`LIB_BITMAP`，16×13 三格），工具箱里三个组件不再是空白图标；
- 修正 `ITF_NOTIFY_PROPERTY_CHANGED` 返回值语义：原来成功时返回真，会被 IDE 理解为“需要重建组件”，导致每次改属性都销毁重建；现改为始终返回假（属性均可原地生效）；
- 新增 [contributing.md](contributing.md)：新增组件的四步改动清单、分支约定与回归要求；
- `fnesim` 增加断言：属性通知必须返回假（不触发重建）、非法/过短属性块必须回退默认值而不是崩溃；
- 桥接初始化失败后允许下次重试；运行期缺少 `Core.dll` 时组件上直接显示「WPF 初始化失败」，不再是毫无提示的灰框；
- DLL 增加版本信息（0.1.0.0）；
- 构建产出发布包 `build\dist\ELanguageWPF-0.1.0.zip`（`.fne` + `Core.dll`）；
- `fnesim` 回归通过（含跟踪日志验证）。

### 同步记录

- 远端 `main` 初始只有 GitHub 生成的 `README.md`；本地提交已在其之上重放为 `M0: ELanguageWPF 支持库骨架`，推送到 `origin/main`（提交 `f79b38c`）。
- 推送时发现：受限环境会阻止 Git 凭据助手创建管道，需在完全权限下执行 `git push`；已使用本机保存的 GitHub 凭据完成。
- 后续文档更新提交 `1d77179` 已同步。

### 待办

1. 在易语言 5.95 IDE 中加载 `build\fne\ELanguageWPF.fne`，按 [ide-test.md](ide-test.md) 逐项验证；
2. 根据实测结果修正组件元数据（位图、默认尺寸、属性可编辑性、英文名冲突）；
3. 把 `samples\A01-A03` 的拖放步骤走通，必要时用 IDE 存一份真实 `.e` 示例并提交；
4. 通过后进入 M1（布局与基础控件），按组件拉分支。
