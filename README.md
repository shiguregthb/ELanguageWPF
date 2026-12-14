# ELanguageWPF

易语言 WPF 组件支持库：把 WPF 作为易语言窗口组件的渲染后端，让易语言程序用上现代 UI、主题、动画与数据绑定。

- 仓库：<https://github.com/shiguregthb/ELanguageWPF>
- 当前实现：**build 244，从零重写**（旧 build 23 的实现已被替换，git 历史仍可查）
- 组件：`WPF窗口` / `WPF容器` / `WPF按钮` / `WPF菜单` / `WPF网格布局` / `WPF堆叠布局` / `WPF停靠布局` / `WPF换行布局` / `WPF画布` / `WPF边框` / `WPF滚动视图` / `WPF分组框` / `WPF标签页` / `WPF展开面板` / `WPF分割条` / `WPF弹出层` / `WPF标签` / `WPF编辑框` / `WPF密码框` / `WPF富文本框` / `WPF复选框` / `WPF单选按钮` / `WPF切换按钮` / `WPF组合框` / `WPF数值框` / `WPF滑块` / `WPF进度条` / `WPF图片框` / `WPF超链接` / `WPF提示` / `WPF分隔线` / `WPF日期选择` / `WPF日历` / `WPF颜色选择器` / `WPF等待动画` / `WPF列表框` / `WPF列表视图` / `WPF数据表格` / `WPF树型框` / `WPF数据类` / `WPF分页条` / `WPF数据集合` / `WPF状态栏` / `WPF通知条` / `WPF托盘图标` / `WPF工具栏` / `WPF形状` / `WPF媒体播放器` / `WPF网页` / `WPF绘图板` / `WPF图表` / `WPF动画` / `WPF变换` / `WPF_Flash浏览器` / `WPF_Flash`（58 类型 / 301 命令；另含 `WPF信息框` / `WPF打开文件` 等全局对话框命令）

## 现在是什么状态

| 项 | 状态 |
| --- | --- |
| 原生支持库 `.fne`（58 组件、设计期绘制、属性/事件/命令/属性块） | 完成（build 244：4 基础组件 + A05–A16 + B01–B19 + C01–C08 + D01–D10 + E01 媒体/E02 形状/E03 绘图板/E04 网页/E05 图表/E06 动画/E07 变换/E08 Flash浏览器/E09 Flash；字体/对齐/效果/统一磨砂；UTF-8/Unicode 模式；GIF/APNG/GAF 动画解码；网络 GAF + 嵌套 timeline；高 DPI 图片适配；GAF 网页播放器同源解析；列表/表格/树/分页条/数据集合/数据绑定/虚拟化；菜单/右键菜单/状态栏/通知条/托盘/工具栏/形状/媒体播放器/WebView2；WPF 消息框（含超时自动取消）/文件对话框/文件夹选择；原生 zlib/字节集批量替换） |
| C# WPF 桥（`ELanguageWPF.Core.dll`，net48 x86） | 完成（异步协议 + 窗口/元素/特效/动画 + 字体/对齐 + 布局排版） |
| 原生回退（没有 Core.dll / WPF 初始化失败） | 完成，组件仍可显示和交互 |
| 构建脚本（MSVC x86 + Roslyn） | 完成，`build.cmd` 一键构建 |
| `fnetest` 结构校验、`fnesim` 协议模拟、`smoke` 冒烟、`demo` 可视化 | 全部通过（含 build 102 v4/v5 旧属性块兼容测试） |
| 易语言 5.95 IDE：支持库配置显示“58 种数据类型、301 种命令”；支持库树显示 58 个组件；设计期占位框可显示/选中 | 待 IDE 复测（本地库已安装 build 244） |
| IDE 运行期实跑（F5） | 已验证：新建「Windows窗口程序」+ 放置 `WPF窗口`，managed 日志显示窗口 `shown` 与子元素创建 |

**文档总索引见 [docs/index.md](docs/index.md)，示例索引见 [samples/README.md](samples/README.md)。** 总体清单与进度表见 [docs/status.md](docs/status.md)；详细进度、失败复盘与测试记录见 [docs/progress.md](docs/progress.md)，新会话交接见 [docs/handoff.md](docs/handoff.md)。

## 设计要点（一句话版）

组件库是**原生优先**的：`.fne` 自己就是完整可用的窗口组件库，设计期用 GDI 自绘，运行期在 WPF 不可用时也能显示；WPF 就绪后，`WPF窗口` 变成真正的 WPF `Window`，菜单/容器/按钮变成窗口 `Canvas` 上的元素。原生与托管之间用**异步 `PostMessage` 命令 + 回调事件**，任何一侧都不等待另一侧，避免死锁和 IDE 卡死。

完整说明见 [docs/architecture.md](docs/architecture.md)，窗口模型见 [docs/wpf-native-plan.md](docs/wpf-native-plan.md)，组件规格见 [docs/components.md](docs/components.md)，GAF 支持/已知问题见 [docs/gaf.md](docs/gaf.md)。

## UTF-8 / Unicode 模式

默认是 **GBK 兼容模式**，和旧工程、旧易语言源码完全兼容。需要完整 Unicode（emoji、生僻字、补充平面字符）时，在**创建任何窗口之前**调用：

```text
置UTF8模式 (真)
```

之后所有组件（现有的窗口/按钮/标签/菜单/标签页/编辑框/富文本框/复选框/单选按钮/切换按钮，以及后续新增组件）的：

- 文本、标题、菜单项、标签项、提示文字等属性；
- `文本被改变` 等事件参数；
- `加入文本`、`加入RTF`、`取RTF`、`置RTF` 等命令；

全部按 **UTF-8 字节**收发。`取文本` 返回的也是 UTF-8 字节。

因为易语言 5.95 的文本常量本身是 GBK，建议用库自带的转换命令：

```text
置UTF8模式 (真)
utf8文本 = 转换为UTF8 ("中文 😀")
组件.标题 = utf8文本
' 需要显示回 GBK 时：
gbk文本 = 转换为GBK (utf8文本)
```

如果不想依赖“UTF-8 模式”的文本表示，也可以把 UTF-8 当**字节集**处理（易语言不能直接输入 UTF-8 时推荐这种方式）：

```text
bin = 取UTF8标题字节 (窗口1.取窗口句柄 ())
' bin 是字节集，可以直接写入文件/网络
置UTF8标题字节 (窗口1.取窗口句柄 (), bin)
```

字节集布局遵循易语言 SDT_BIN：`[INT 1][INT 长度][数据]`。

> UTF-8 模式下，组件的 `文本` 已经是 UTF-8 字节，`转换为UTF8字节集` 会原样返回，不会重复转换；
> GBK 模式下才做 GBK→UTF-8。也可以直接用 `取UTF8文本字节(组件句柄)` 取当前文本的 UTF-8 字节集。

### 直接改 UTF-8 字节集（build 219）

`WPF_字节集批量替换` 一次最多 10 组「查找/替换」，**全程按字节处理**，不经过易语言文本，所以不会出现 GBK/UTF-8 乱码。查找串支持 `*`（任意字节）、`?`（一个字节）；替换串支持 `$1..$9`（第 N 个 `*` 捕获）、`$0`（整段）、`$$`（字面 `$`）。

```text
.局部变量 配置, 字节集
.局部变量 新配置, 字节集
配置 ＝ WPF_Zlib解压 (HTTP读文件 (“http://.../Angel.config”))
' 规则按 1 → 10 顺序执行；只填需要的组，后面的可省略
新配置 ＝ WPF_字节集批量替换 (配置, 到字节集 (“name="aaa"”), 到字节集 (“name="xxx"”), 到字节集 (“aaa/bbb/ccc.png”), 到字节集 (“D:/local/ccc.png”))
' 通配符 + 捕获：
新配置 ＝ WPF_字节集批量替换 (新配置, 到字节集 (“name="*" type="*"”), 到字节集 (“name="$2" type="$1"”))
' 替换次数在 WPF_取正则匹配数 ()
调试输出 (WPF_取正则匹配数 (), WPF_取压缩错误 ())
```

`WPF_Zlib压缩` / `WPF_Zlib解压` 现在直接调用系统的 32 位 `zlib1.dll`（不再依赖 WPF 桥）：
压缩输出标准 zlib 流；解压自动识别 zlib / gzip / 裸 deflate，并支持前面带自定义头的资源（例如洛克的 7 字节头）。`zlib1.dll` 放在 `ELanguageWPF.fne` 同目录即可，库也会自动在 `OgreDll`、易语言 `lib`、系统目录里找。

### 写文件后英文正常、汉字乱码？（build 220）

这不是解压错了，也不是 `写到文件` 把内容转成了 ANSI：

- `写到文件` 只是**原样写字节**，不会改编码；
- 英文/ASCII 在 UTF-8 和 ANSI 里字节完全一样，所以看起来正常；
- 汉字在 UTF-8 里是 3 字节，编辑器如果按 ANSI/GBK 打开，就会逐字节误解，显示乱码；
- 根本原因是文件是 **UTF-8 无 BOM**，编辑器猜成了 ANSI。

用 `WPF_写到文件` 可以按需要处理：

```text
r ＝ WPF_Zlib解压 (b)

' 只想看原始解压内容：模式 1（默认）会识别“4 字节段头 + 段间标记”结构并补 BOM
WPF_写到文件 (取运行目录 () ＋ “\a.txt”, r, 1)
' 也可以显式强制补 BOM
WPF_写到文件 (取运行目录 () ＋ “\a.txt”, r, 2)

' 想得到干净的 XML 文本：先去掉 4 字节段头和 5 字节段间标记，再自动补 BOM
r2 ＝ WPF_拆段字节 (r)
WPF_写到文件 (取运行目录 () ＋ “\a.txt”, r2, 1)

' 写回游戏：必须原样写，不能补 BOM、不能拆段
WPF_写到文件 (取运行目录 () ＋ “\Angel.config”, r, 0)
```

模式：`0` 原样；`1` 自动（默认，识别 UTF-8 无 BOM、以及“4 字节段头 + 段间标记”的原始 config，补 BOM）；`2` 强制 UTF-8+BOM；`3` 强制 UTF-8 无 BOM；`4` 转 ANSI/GBK。成功返回 1，失败返回 0，原因看 `WPF_取压缩错误 ()`。

> 原始 `Angel.config` 解压后含有 4 字节段头和段间 5 字节二进制标记；模式 `1` 会识别这种结构并补 BOM，汉字即可正常显示；如果要做纯文本编辑，最好先用 `WPF_拆段字节` 去掉这些二进制结构。

编辑框/密码框/富文本框还提供文件导入导出：

- `导出文本(路径)` / `导入文本(路径)`：UTF-8 纯文本；
- 富文本框 `导出RTF(路径)` / `导入RTF(路径)`：UTF-8 RTF，含图片。

注意：

- `置UTF8模式` 必须在第一次创建窗口/组件前调用；运行期切换只影响之后新建的组件；
- UTF-8 模式下，源码里的中文常量仍是 GBK，直接赋给属性会变成乱码，请先 `转换为UTF8`；
- 原生回退（没有 WPF）的 EDIT/按钮使用宽字符 API，文本可显示 Unicode，但 GDI 设计期绘制和部分系统控件仍可能有字体限制；
- 富文本框的 RTF/图片粘贴在 UTF-8 模式下同样按 UTF-8 收发。

## 目录

```
native/     原生支持库（C++ / MSVC x86），产出 ELanguageWPF.fne
managed/    C# WPF 桥（.NET Framework 4.8 x86），产出 ELanguageWPF.Core.dll
docs/       总体清单/进度表、架构、组件规格、路线图、进度、IDE 测试清单
samples/    易语言示例（拖放步骤 + 可粘贴代码）
tools/      构建与验证脚本（build.ps1、fnetest、fnesim、smoke、demo）
```

## 构建

前置条件：

- Windows 10/11 x64
- 易语言 5.9x（提供支持库 SDK 头文件，默认 `D:\Language-E\sdk\cpp\elib`）
- Visual Studio 2022/2026 的 C++ 生成工具（x86）
- .NET Framework 4.8 参考程序集

```bat
:: 可选：指定易语言安装目录（默认 D:\Language-E）
set E_LANG_HOME=D:\Language-E
build.cmd
```

或：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools\build.ps1
```

产物：

- `build\fne\ELanguageWPF.fne`
- `build\managed\ELanguageWPF.Core.dll`（构建脚本会复制到 `build\fne`）
- `build\tools\fnetest.exe` / `fnesim.exe` / `smoke.exe` / `demo.exe`
- `build\dist\ELanguageWPF-1.0.0.zip`（`.fne` + `Core.dll`）

把 `.fne` 与 `Core.dll` **放在同一目录**，把 `.fne` 放入易语言 `lib` 目录（或在 IDE 支持库配置中加载）。在“工具 → 支持库配置”里勾选「易语言WPF组件库」，完全重启 IDE 后，支持库树会出现 58 个组件。

## 验证

```bat
build\tools\fnetest.exe build\fne\ELanguageWPF.fne
build\tools\fnesim.exe  build\fne\ELanguageWPF.fne
build\tools\smoke.exe   build\fne\ELanguageWPF.fne

:: 原生回退界面（不加载 WPF）
build\tools\demo.exe build\fne\ELanguageWPF.fne native
:: 设计期占位框
build\tools\demo.exe build\fne\ELanguageWPF.fne design
:: WPF 真实窗口（自动点按钮/菜单并打印事件）
build\tools\demo.exe build\fne\ELanguageWPF.fne
:: 字体与文本对齐
build\tools\demo.exe build\fne\ELanguageWPF.fne align
:: 菜单项/字号/菜单磨砂
build\tools\demo.exe build\fne\ELanguageWPF.fne menu
:: Aero 磨砂背景
build\tools\demo.exe build\fne\ELanguageWPF.fne aero
:: 布局：网格/堆叠/停靠/换行
build\tools\demo.exe build\fne\ELanguageWPF.fne layout
:: 布局嵌套
build\tools\demo.exe build\fne\ELanguageWPF.fne layout2
:: 布局设计期占位
build\tools\demo.exe build\fne\ELanguageWPF.fne layoutdesign
:: 边框
build\tools\demo.exe build\fne\ELanguageWPF.fne border
:: 滚动视图（滚轮）
build\tools\demo.exe build\fne\ELanguageWPF.fne scroll
:: 分组框/标签页/展开面板/分割条/弹出层
build\tools\demo.exe build\fne\ELanguageWPF.fne extra
:: 标签（透明/边框/投影/发光/对齐）
build\tools\demo.exe build\fne\ELanguageWPF.fne label
:: 编辑框（单行/多行/只读/提示文字/效果）
build\tools\demo.exe build\fne\ELanguageWPF.fne edit
:: 编辑框原生回退（标准 EDIT 子窗口）
build\tools\demo.exe build\fne\ELanguageWPF.fne editnative
:: 编辑框设计期占位
build\tools\demo.exe build\fne\ELanguageWPF.fne editdesign
:: 组件磨砂（编辑框/边框/分组框/标签页/按钮/菜单）
build\tools\demo.exe build\fne\ELanguageWPF.fne frost
:: 密码框（掩码/提示/只读/透明/磨砂）
build\tools\demo.exe build\fne\ELanguageWPF.fne pwd
:: 密码框原生回退 / 设计期
build\tools\demo.exe build\fne\ELanguageWPF.fne pwdnative
build\tools\demo.exe build\fne\ELanguageWPF.fne pwdesign
:: 富文本框（多行/富文本/只读/磨砂）
build\tools\demo.exe build\fne\ELanguageWPF.fne rich
build\tools\demo.exe build\fne\ELanguageWPF.fne richnative
build\tools\demo.exe build\fne\ELanguageWPF.fne richdesign
:: 富文本框粘贴图片回归（应插入图片、重建后保留、不卡死）
build\tools\demo.exe build\fne\ELanguageWPF.fne richpaste
:: 富文本框 RTF 粘贴（粗体/斜体/下划线）
build\tools\demo.exe build\fne\ELanguageWPF.fne richrtf
:: 成员命令：加入文本/RTF/图片、取RTF/置RTF
build\tools\demo.exe build\fne\ELanguageWPF.fne richcmd
:: UTF-8/Unicode 模式（编辑框/富文本框/按钮/标签）
build\tools\demo.exe build\fne\ELanguageWPF.fne utf8
:: 复选框（选中/禁用/背景边框/磨砂）
build\tools\demo.exe build\fne\ELanguageWPF.fne check
build\tools\demo.exe build\fne\ELanguageWPF.fne checknative
build\tools\demo.exe build\fne\ELanguageWPF.fne checkdesign
:: 单选按钮（组内互斥/磨砂）
build\tools\demo.exe build\fne\ELanguageWPF.fne radio
build\tools\demo.exe build\fne\ELanguageWPF.fne radionative
build\tools\demo.exe build\fne\ELanguageWPF.fne radiodesign
:: 切换按钮（选中/选中色/禁用/磨砂）
build\tools\demo.exe build\fne\ELanguageWPF.fne toggle
build\tools\demo.exe build\fne\ELanguageWPF.fne togglenative
build\tools\demo.exe build\fne\ELanguageWPF.fne toggledesign
:: 组合框（项目/选中项/可编辑/磨砂）
build\tools\demo.exe build\fne\ELanguageWPF.fne combo
build\tools\demo.exe build\fne\ELanguageWPF.fne combonative
build\tools\demo.exe build\fne\ELanguageWPF.fne combodesign
:: 数值框（整数/小数/禁用/磨砂）
build\tools\demo.exe build\fne\ELanguageWPF.fne number
build\tools\demo.exe build\fne\ELanguageWPF.fne numbernative
build\tools\demo.exe build\fne\ELanguageWPF.fne numberdesign
:: 滑块（水平/垂直/禁用/磨砂）
build\tools\demo.exe build\fne\ELanguageWPF.fne slider
build\tools\demo.exe build\fne\ELanguageWPF.fne slidernative
build\tools\demo.exe build\fne\ELanguageWPF.fne sliderdesign
:: 进度条（系统样式/自定义未加载/已加载/位置图片/跑马灯）
build\tools\demo.exe build\fne\ELanguageWPF.fne progress
build\tools\demo.exe build\fne\ELanguageWPF.fne progressnative
build\tools\demo.exe build\fne\ELanguageWPF.fne progressdesign
:: 图片框（本地 PNG/APNG/GAF + 网络 URL + 平铺）
build\tools\demo.exe build\fne\ELanguageWPF.fne image
build\tools\demo.exe build\fne\ELanguageWPF.fne imagenative
build\tools\demo.exe build\fne\ELanguageWPF.fne imagedesign
:: 超链接（普通/大字号/禁用/磨砂）
build\tools\demo.exe build\fne\ELanguageWPF.fne link
build\tools\demo.exe build\fne\ELanguageWPF.fne linknative
build\tools\demo.exe build\fne\ELanguageWPF.fne linkdesign
:: 提示（显示/自动隐藏/磨砂）
build\tools\demo.exe build\fne\ELanguageWPF.fne tip
build\tools\demo.exe build\fne\ELanguageWPF.fne tipnative
build\tools\demo.exe build\fne\ELanguageWPF.fne tipdesign
:: 列表/表格/树/分页条
build\tools\demo.exe build\fne\ELanguageWPF.fne list
build\tools\demo.exe build\fne\ELanguageWPF.fne view
build\tools\demo.exe build\fne\ELanguageWPF.fne table
build\tools\demo.exe build\fne\ELanguageWPF.fne tree
:: C07/C08 数据绑定 + 1000 行虚拟化（WPF 分页条联动）
build\tools\demo.exe build\fne\ELanguageWPF.fne bind
build\tools\demo.exe build\fne\ELanguageWPF.fne bindnative
:: D06 消息框超时自动取消（1 秒后返回 2）
build\tools\demo.exe build\fne\ELanguageWPF.fne dialog
:: D01/D02 菜单项勾选/禁用/分隔线/图标
build\tools\demo.exe build\fne\ELanguageWPF.fne menu
build\tools\demo.exe build\fne\ELanguageWPF.fne menuopen
:: D03 右键菜单
build\tools\demo.exe build\fne\ELanguageWPF.fne context
:: D05 状态栏（左/右文本）
build\tools\demo.exe build\fne\ELanguageWPF.fne status
:: D10 通知条（信息/成功/警告/错误、自动关闭）
build\tools\demo.exe build\fne\ELanguageWPF.fne notify
:: D04 工具栏（图标/文字/勾选/禁用/分隔线）
build\tools\demo.exe build\fne\ELanguageWPF.fne toolbar
:: E02 形状（矩形/椭圆/线/路径）
build\tools\demo.exe build\fne\ELanguageWPF.fne shape
:: E01 媒体播放器（Alpha MOV；需先设置 ELWP_FFMPEG）
set ELWP_FFMPEG=D:\path\to\ffmpeg.exe
build\tools\demo.exe build\fne\ELanguageWPF.fne media
:: E04 WebView2（F12/抓包/改包/重定向）
set ELWP_WEB_URL=http://127.0.0.1:8765/index.html
build\tools\demo.exe build\fne\ELanguageWPF.fne web
```

## 许可

本项目代码采用 MIT 许可。**不分发**易语言官方支持库 SDK 的头文件（版权归易语言作者所有），构建时从本机安装目录引用。WPF / .NET Framework 属 Microsoft，按其许可使用。
