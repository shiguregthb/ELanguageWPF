# IDE 实测清单（易语言 5.95，build 192）

目标：确认重写后的组件库在真实 IDE / 运行时可用，并把结果反馈回来。

## 准备

- `build\fne\ELanguageWPF.fne` 与 `build\fne\ELanguageWPF.Core.dll` **同目录**；
- 把两个文件都复制到 `D:\Language-E\lib`；
- 启动易语言，在“工具 → 支持库配置”里勾选「易语言WPF组件库」，点“确认”；
- **完全退出并重启易语言**（IDE 会缓存支持库信息）；
- 建议先不打开易语言，运行一次 demo 确认 WPF 侧单独正常：

```bat
build\tools\demo.exe build\fne\ELanguageWPF.fne
```

应出现一个白色圆角窗口（标题「WPF 窗口」）、一条菜单「文件 编辑 帮助」、一个浅灰容器和一个蓝色按钮；demo 会自动点按钮和菜单，并在控制台打印事件。

原生回退（不加载 WPF）：

```bat
build\tools\demo.exe build\fne\ELanguageWPF.fne native
```

设计期占位框：

```bat
build\tools\demo.exe build\fne\ELanguageWPF.fne design
```

字体与对齐（窗口标题 + 按钮）：

```bat
build\tools\demo.exe build\fne\ELanguageWPF.fne align
```

布局组件（运行期 / 嵌套 / 设计期）：

```bat
build\tools\demo.exe build\fne\ELanguageWPF.fne layout
build\tools\demo.exe build\fne\ELanguageWPF.fne layout2
build\tools\demo.exe build\fne\ELanguageWPF.fne layoutdesign
```

标签与编辑框：

```bat
build\tools\demo.exe build\fne\ELanguageWPF.fne label
build\tools\demo.exe build\fne\ELanguageWPF.fne edit
build\tools\demo.exe build\fne\ELanguageWPF.fne editnative
build\tools\demo.exe build\fne\ELanguageWPF.fne editdesign
build\tools\demo.exe build\fne\ELanguageWPF.fne frost
build\tools\demo.exe build\fne\ELanguageWPF.fne pwd
build\tools\demo.exe build\fne\ELanguageWPF.fne rich
build\tools\demo.exe build\fne\ELanguageWPF.fne richpaste
build\tools\demo.exe build\fne\ELanguageWPF.fne richrtf
build\tools\demo.exe build\fne\ELanguageWPF.fne richcmd
build\tools\demo.exe build\fne\ELanguageWPF.fne utf8
build\tools\demo.exe build\fne\ELanguageWPF.fne check
build\tools\demo.exe build\fne\ELanguageWPF.fne radio
build\tools\demo.exe build\fne\ELanguageWPF.fne toggle
build\tools\demo.exe build\fne\ELanguageWPF.fne combo
build\tools\demo.exe build\fne\ELanguageWPF.fne number
build\tools\demo.exe build\fne\ELanguageWPF.fne slider
build\tools\demo.exe build\fne\ELanguageWPF.fne progress
build\tools\demo.exe build\fne\ELanguageWPF.fne image
build\tools\demo.exe build\fne\ELanguageWPF.fne link
build\tools\demo.exe build\fne\ELanguageWPF.fne tip
build\tools\demo.exe build\fne\ELanguageWPF.fne list
build\tools\demo.exe build\fne\ELanguageWPF.fne view
build\tools\demo.exe build\fne\ELanguageWPF.fne table
build\tools\demo.exe build\fne\ELanguageWPF.fne tree
:: C07/C08：1000 行数据集合 -> 表格 + 分页条（WPF 点击翻页）
build\tools\demo.exe build\fne\ELanguageWPF.fne bind
build\tools\demo.exe build\fne\ELanguageWPF.fne bindnative
build\tools\demo.exe build\fne\ELanguageWPF.fne dialog
build\tools\demo.exe build\fne\ELanguageWPF.fne menu
build\tools\demo.exe build\fne\ELanguageWPF.fne menuopen
build\tools\demo.exe build\fne\ELanguageWPF.fne context
build\tools\demo.exe build\fne\ELanguageWPF.fne status
build\tools\demo.exe build\fne\ELanguageWPF.fne notify
build\tools\demo.exe build\fne\ELanguageWPF.fne toolbar
build\tools\demo.exe build\fne\ELanguageWPF.fne shape
set ELWP_FFMPEG=D:\path\to\ffmpeg.exe
build\tools\demo.exe build\fne\ELanguageWPF.fne media
set ELWP_WEB_URL=http://127.0.0.1:8765/index.html
build\tools\demo.exe build\fne\ELanguageWPF.fne web
```

## 检查项

| # | 检查 | 预期 | 实际 |
| --- | --- | --- | --- |
| 1 | 支持库配置出现「易语言WPF组件库」 | 版本 1.0；详情显示“42 种数据类型，177 种命令，0 个常量” | 待复测 |
| 2 | 支持库树展开「数据类型」 | 出现窗口/容器/按钮/菜单/布局/标签/编辑框/密码框/富文本框/复选框/单选按钮/切换按钮/组合框/数值框/滑块/进度条/图片框/超链接/提示/分隔线/日期选择/日历/颜色选择器/等待动画/列表框/列表视图/数据表格/树型框/数据类/分页条/数据集合 共 42 个 | 待复测 |
| 3 | 新工程拖入 4 个基础组件 | 出现圆角占位框；菜单显示 `文件 \| 编辑 \| 帮助` | 待新工程复测 |
| 4 | 拖入布局组件 | 网格显示列参考虚线，其余显示圆角面板 | 待复测 |
| 5 | 选中/移动/缩放 | 出现选择框，可拖动，不崩溃 | 设计期已见选择框；完整拖动待复测 |
| 6 | 属性面板 | 各类型属性数与 `docs/status.md` 清单一致（日历 28、日期选择 28、分隔线 23），中文名正确 | 待复测 |
| 7 | 「窗口效果」下拉 | 无 / 投影 / 外发光 / 模糊 | 待复测 |
| 8 | 字体属性 | 窗口/按钮/菜单的「字体/粗体/斜体/下划线/字号」生效 | `demo align` 已验证 |
| 9 | 按钮文本对齐 | 「文本对齐」「垂直对齐」在按钮内生效 | `demo align` 已验证 |
| 10 | 保存窗体后重开 | 属性值保留（菜单项/磨砂/特效/字体） | `fnesim` v4/v5 属性块测试已验证 |
| 11 | 打开 build 23 旧工程 | 不崩溃，旧属性块按长度兼容 | 已打开旧 `.e` |
| 11b | 边框 | 圆角边框正确绘制，子组件保持坐标；空白处单击触发事件 | `demo border` 已验证 |
| 11c | 滚动视图 | 超出内容裁剪、滚轮/滚动条滚动、滚动条自动显示 | `demo scroll` 已验证 |
| 11d | 分组框/标签页/展开面板/分割条/弹出层 | 标题、标签切换、展开收起、拖动、浮层显示 | `demo extra` 已验证 |
| 11e | 标签 | 透明/背景/边框/圆角/投影/发光/对齐/运行期改文本 | `demo label` 已验证 |
| 11f | 编辑框 | 单行/提示文字/多行/只读/最大长度/组件效果；输入触发「文本被改变」；单行回车触发「按下回车」 | `demo edit` / `editnative` / `editdesign` 已验证 |
| 11g | 组件磨砂 | 编辑框/边框/分组框/标签页/按钮/菜单背景模糊、前景清晰；改「模糊半径」有变化 | `demo frost` 已验证 |
| 11h | 编辑框透明背景 | 勾选「透明背景」后背景透出、边框保留 | `demo edit` 已验证 |
| 11i | 密码框 | 掩码显示、「取文本」返回真实密码、提示/只读/透明/磨砂 | `demo pwd` / `pwdnative` / `pwdesign` 已验证 |
| 11j | 富文本框 | 多行富文本、粗体/斜体/下划线/对齐、只读、提示/透明/磨砂；粘贴 RTF 和图片、拖放、右键菜单；`加入文本/清空/加入RTF/加入图片/取RTF/置RTF` | `demo rich` / `richpaste` / `richrtf` / `richcmd` 已验证 |
| 11k | 复选框 | 点击切换、「选中被改变」参数 1/0、禁用/背景/磨砂 | `demo check` / `checknative` / `checkdesign` 已验证 |
| 11l | 单选按钮 | 同路径互斥（分组框内 + 窗口直连）、事件 0/1、磨砂 | `demo radio` / `radionative` / `radiodesign` 已验证 |
| 11m | 切换按钮 | 点击切换、事件 0/1、选中前景/背景色、禁用、磨砂 | `demo toggle` / `togglenative` / `toggledesign` 已验证 |
| 11o | 组合框 | 项目列表、选中项、可编辑文本、禁用、磨砂、加入/清空项目 | `demo combo` / `combonative` / `combodesign` 已验证 |
| 11p | 数值框 | 42 / 12.00、▲▼ 调整、范围限制、小数位、禁用、磨砂、数值事件 | `demo number` / `numbernative` / `numberdesign` 已验证 |
| 11q | 滑块 | 水平/垂直、范围/步长、显示数值、禁用、磨砂、数值事件 | `demo slider` / `slidernative` / `sliderdesign` 已验证 |
| 11r | 进度条 | 系统样式、未加载/已加载/位置图片、跑马灯、垂直、禁用 | `demo progress` / `progressnative` / `progressdesign` 已验证 |
| 11s | 图片框 | 本地 PNG/APNG/GAF、本机 HTTP URL、填充/适应/居中/平铺、加载完成事件 | `demo image` / `imagenative` / `imagedesign` 已验证 |
| 11t | 超链接 | 文本/URL、已访问色、悬停色、下划线、大字号、禁用、磨砂、默认浏览器打开 | `demo link` / `linknative` / `linkdesign` 已验证 |
| 11u | 提示 | 显示/隐藏、自动隐藏、手动提示、磨砂 | `demo tip` / `tipnative` / `tipdesign` 已验证 |
| 11v | 分隔线 | 水平/垂直、线宽、颜色、设计期可见 | `demo separator` / `separatornative` / `separatordesign` 已验证 |
| 11w | 日期选择 | 日期/范围/格式、最小/最大、磨砂、`日期改变` 事件、`取日期时间戳`（默认 10 位秒，填 13 为毫秒） | `demo date` / `datenative` / `datedesign` 已验证 |
| 11x | 日历 | 整月网格、单日/范围/多选、显示周数/今天、最小/最大、翻月、点击选日触发 `日期改变`、`取/置日期`、`取日期时间戳`（默认 10 位秒，填 13 为毫秒）、磨砂 | `demo calendar` / `calendarnative` / `calendardesign` 已验证 |
| 11y | 颜色选择器 | 色块 + `#RRGGBB`、WPF 色环取色（色相环 + 饱和度/明度方块）、自定义取色（十六进制/RGB）、屏幕取色、复制色值图标（ToolTip）、`面板模式` 内联面板、选色触发 `颜色改变`、透明度、`取颜色`/`取色值`/`置颜色`/`打开调色板`；**非面板模式打开面板时窗口不位移/不变形、面板不闪跳**（面板磨砂用预抓图缓存，点击不现场截图） | `demo color` / `colornative` / `colordesign` 已验证 |
| 11n | UTF-8/Unicode | `置UTF8模式(真)` 后编辑框/富文本框/按钮/标签显示 emoji、中文、补充平面字符；`取文本` 返回 UTF-8；`转换为UTF8/GBK` 正常 | `demo utf8` 已验证 |
| 12 | 运行（F5） | 占位框消失，出现真实 WPF 窗口；`_启动窗口` 默认隐藏 | 已验证（日志：`create kind=0` → `shown` → 子元素创建） |
| 13 | 菜单 | 点击「文件」触发「菜单项被单击」，参数 索引=0、文本=`文件` | demo 已验证事件链 |
| 14 | 菜单项/菜单磨砂 | 自定义菜单项、字号、底图、磨砂显示正常；`*` 勾选、`#` 禁用、`-` 分隔线、`@图标|文本` 在菜单栏/子菜单中正确显示 | `demo menu` / `menuopen` 已验证 |
| 14b | 右键菜单 | `WPF菜单.菜单模式=右键菜单` + `目标组件` 后，右键目标组件弹出 ContextMenu；`弹出右键菜单` 命令可主动弹出；勾选/禁用/分隔线/图标正确 | `demo context` 已验证；IDE 内右键待复测 |
| 14c | 状态栏 | `WPF状态栏` 左侧/右侧文本、字体/颜色/边框/磨砂；`取文本`/`置文本`/`取右侧文本`/`置右侧文本`；点击触发「被单击」；原生回退 GDI 同样显示左右文本 | `demo status` 已验证；IDE 内待复测 |
| 14d | 通知条 | `WPF通知条` 信息/成功/警告/错误配色、图标、标题/正文、关闭按钮；`自动关闭` 到点隐藏并触发「关闭」；`显示通知`/`隐藏通知`/`取通知状态` | `demo notify`、`fnesim` TestNotify |
| 14e | 托盘图标 | `WPF托盘图标` 显示/隐藏、悬停提示、右键菜单、左键单击/双击；菜单项索引+文本回传；图标 ICO/BMP | `fnesim` type[44]；托盘区域需在 IDE/桌面手动确认 |
| 14f | 工具栏 | `WPF工具栏` 项目图标/文字、勾选/禁用/分隔线、水平/垂直、图标大小、项目点击索引+文本 | `demo toolbar`、`fnesim` type[45] |
| 14g | 形状 | `WPF形状` 矩形/椭圆/线/路径、填充/线条/线宽/圆角/不透明度/线方向；点击事件 | `demo shape`、`fnesim` type[46] |
| 14h | 媒体 | `WPF媒体播放器` Alpha MOV、播放/暂停/停止、时间/帧跳转、导出当前帧/指定帧、音量/循环/控件；打开完成/位置/结束/错误事件 | `demo media`、`fnesim` type[47]；需 `ELWP_FFMPEG` |
| 14i | 网页 | `WPF网页` 导航、F12、Network 抓包/过滤、Fetch 拦截/继续/重定向/伪造响应、导出 JSONL | `demo web`；需交互桌面，当前受限桌面 E_UNEXPECTED |
| 15 | Aero 磨砂 | 窗口内显示模糊桌面背景（整个窗口 / 实体区域） | `demo aero` / `demo aerosolid` 已验证 |
| 15b | 实体区域磨砂 | 属性面板不再有「磨砂范围」；`磨砂=真` + `实体区域=真`：内容区实心不磨砂，只有标题栏和左右/下边框（宽度=`磨砂边宽`）模糊；`实体区域=假` 时整窗磨砂；`实体区域圆角` 可调，标题栏无白线横穿；旧工程“仅边框”自动迁移 | `demo aerosolid`、`fnesim` 旧块迁移已验证 |
| 15c | 窗口投影/外发光 | 设置 `窗口效果=投影/外发光` 后，效果出现在**窗口外**、跟随窗口圆角、与窗口边缘对齐（无明显几像素错位）；窗口内部内容不被阴影/发光影响；`跟随DPI=假` 的工程也正常 | `demo aero` / `aero100` / `aerosolid`（含 `ELWP_DEMO_DPI0`）已验证 |
| 15d | 窗口打开速度 | 属性批量加载/连续 resize 时特效图只生成一次（50ms 合并），打开窗口不再被特效计算拖慢 | `demo aero` / `aerosolid` 加载耗时对比 |
| 15e | 标题栏图标 | 设置 `图标`（PNG/ICO/BMP）后，标题栏左侧显示 16 DIP 图标，文字在右侧；改图标立即更新 | `demo color` / 默认窗口（待补 demo 图标截图） |
| 15f | 等待动画 | `WPF等待动画` 三样式：环形/圆点/脉冲；线宽、半径、速度、自动播放、前景色可调；`开始动画`/`停止动画` 生效，`取动画状态` 返回 1/0 | `demo loading` / `loadingnative` / `loadingdesign` |
| 15g | 列表框 | `WPF列表框` 项目多行、选中项、多选、滚动条；`加项目/插入/删除/清空/取项目文本/置项目文本` 生效；点选触发 `选择改变`（索引+文本） | `demo list` / `listnative` / `listdesign` |
| 15h | 列表视图 | `WPF列表视图` 详情模式按 `列定义` 显示多列、项目 TAB 分列；列表模式单列；选中/多选/选择事件；列管理命令；`导入虚表` 结构 0/1/2 | `demo view` / `viewnative` / `viewdesign` |
| 15i | 数据表格 | `WPF数据表格` 只读多列、CSV/TAB 虚表导入、列管理、选择事件 | `demo table` / `tablenative` / `tabledesign` |
| 15j | 树型框 | `WPF树型框` 缩进文本建树、选中、增删改；`解析JSON` 对象/数组转节点并返回节点数 | `demo tree` / `treenative` / `treedesign` |
| 15k | 数据集合 | `WPF数据集合` 项目/列定义；`取行数/取列数/取/置单元格/加行/插入/删除/清空/排序`；运行期 1000 行后 `取行数` 仍正确 | `demo bind`、`fnesim` TestLargeDataSet |
| 15l | 数据绑定 | 列表视图/表格 `绑定数据集合`/`刷新绑定`/`解除绑定`/`取绑定数据源`；`自动列` 套用列定义；数据集合改单元格/加行后视图自动刷新；`数据源ID` 设计期绑定 | `demo bind`、`fnesim` TestBinding |
| 15m | 分页联动 | 分页条绑定数据集合后总页数正确；`置当前页` 或点击「上一页/下一页」时，绑定的表格只显示该页行 | `demo bind`（1000 行/200 页，WPF 点击下一页） |
| 15n | 虚拟化 | 绑定视图显示 1000 行不卡顿，只创建可见行；`取项目数` 返回当前页行数，`取项目文本` 返回当前页文本 | `demo bind` |
| 15o | 消息框 | `WPF信息框` / `WPF警告框` / `WPF错误框` / `WPF询问框` 弹出 WPF 消息框，返回 1/2/6/7；询问框按钮 0/1/2 正确；`超时=1000` 时约 1 秒自动关闭并返回 2 | `fnesim` TestDialogs；`demo dialog`（WPF/原生超时均返回 2）；WPF 链路已手工验证 |
| 15p | 文件对话框 | `WPF打开文件` / `WPF保存文件` 弹出 WPF 文件对话框，返回路径；取消返回空文本；过滤器生效 | 待 IDE 复测 |
| 15q | 文件夹选择 | `WPF选择文件夹` 弹出文件夹选择框，返回路径；取消返回空文本 | 待 IDE 复测 |
| 16 | 网格排布 | 子组件按行列拉伸到单元格；改「列定义」后立即重排 | `demo layout` 已验证 |
| 17 | 堆叠 / 换行 / 停靠 | 按方向排列、折行、贴边与填充 | `demo layout` 已验证 |
| 18 | 布局嵌套 / 显式行列 | 网格单元格内的堆叠、按钮「行/列」生效 | `demo layout2` / `demo layout` 已验证 |
| 19 | 按钮/容器/布局单击 | 触发对应「被单击」子程序 | demo 已验证按钮；容器/布局待复测 |
| 20 | 窗口尺寸事件 | 改变窗体大小后触发，参数为新宽高 | `fnesim` 已验证 |
| 21 | 移动窗口组件 | WPF 窗口与子组件跟随移动 | 待复测 |
| 22 | 可视 = 假/真 | 对应元素/窗口隐藏、恢复 | 待复测 |
| 23 | 关闭窗口 | `_启动窗口` 收到关闭流程，程序正常结束、无残留窗口 | 待复测 |
| 24 | 多组件（≥12 个） | 正常显示与交互 | `demo layout`（17 个）已验证 |
| 25 | DPI 125%/150%/200% | 布局不糊、不偏移 | demo 已在 200% 下对齐；更多档位待测 |

## 反馈方式

每项填「通过 / 失败 + 现象」，失败的附：

- 设计期与运行期截图；
- `D:\Language-E\lib\ELanguageWPF-trace.log`（支持库跟踪）；
- `%TEMP%\ELanguageWPF-managed.log`（WPF 桥异常）；
- 易语言版本与系统版本。

### 打开调用跟踪

在启动易语言**之前**设置环境变量：

```bat
set ELWP_TRACE=1
```

之后每次加载支持库、创建组件、读写属性、桥启动/命令、事件都会追加到 `.fne` 同目录的 `ELanguageWPF-trace.log`。默认关闭，避免长期运行产生大日志。

### 关闭 WPF（只测原生回退）

```bat
set ELWP_NO_WPF=1
```

组件仍然创建、显示、响应，只是使用 GDI 自绘。用于把“WPF 问题”和“组件库协议问题”分开。

## 已知会踩的坑

1. **只复制 `.fne` 不复制 `Core.dll`**：组件会走原生回退，能看到界面但看不到 WPF 效果；两个文件必须同目录。
2. **旧 `Core.dll`**：`.fne` 与 `Core.dll` 必须来自同一次构建；旧版 Core.dll 的入口是 `Entry`，新版是 `Start`，混用会回退原生。
3. **IDE 缓存**：替换 `.fne` 后必须完全退出 IDE 再启动；只关闭工程不够。
4. **设计期占位框**：有意为之，设计期不加载 CLR；真实 WPF 外观只在运行时出现。
5. **“容器”不是父控件**：`WPF容器` 只是画在窗口上的面板，不会把拖进去的组件当作子级；
   归属按“中心点落在哪个 `WPF窗口` 内”判断。
6. **布局组件**：A05–A09 已注册，可在“扩展组件”里拖放；布局在运行期（F5）才真正排版，
   设计期只显示占位框（网格带列参考虚线）。
7. **标题栏 36px**：窗口标题栏是内容区顶部的覆盖层，子组件放在顶部 36px 内会被盖住；`无边框 = 真` 时没有这一层。
8. **窗口大小**：由组件矩形决定，`ResizeMode=NoResize`，暂不支持用户拖拽缩放。
9. **模糊效果**：模糊的是窗口自身内容，不是桌面背景。
10. **阴影边距**：窗口四周预留特效边距；`特效模糊`/`特效深度` 过大时会被裁剪。
11. **32 位**：易语言本体是 32 位，`.fne` 与 `Core.dll` 都必须 x86。
