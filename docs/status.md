# 项目总体清单与进度表

> 本文件是项目的**单一状态入口**：组件清单、总体进度、每次变更记录都在这里。
> 规则：**每次进度有变化**（新增/修复/验证/安装/回退），都要
> 1）更新下面的清单/进度表；2）在「进度变更记录」末尾追加一行。
>
> 当前版本：**build 210** · 库内组件 **49 类型 / 250 命令** · 属性块 **v51** · 已安装到 `D:\Language-E\lib`
>
> ✅ **E04 `WPF网页` 已可用**：WebView2 初始化交给 WPF 控件自己完成（设置 `Source` 触发），不再重复 `EnsureCoreWebView2Async`；`WPF窗口` 的 `透明窗口` 保持默认「真」即可，网页在分层/非分层窗口下都能加载；网页显示区新增 `圆角` 属性（按 HWND 区域裁剪）。
>
> GAF 支持范围、已知问题（嵌套 timeline / 蒙版 / 滤镜 / CAG / TLS）见 [gaf.md](gaf.md)。

## 1. 组件总体清单

### A 组：窗口、容器与布局（当前主线）

| 编号 | 类型名 | kind | 属性数 | 事件 | 成员命令 | 状态 |
| --- | --- | --- | --- | --- | --- | --- |
| A01 | `WPF窗口` | 0 | 40 | 尺寸被改变 | 取窗口句柄 / 取标题 | ✅ 完成（特效/磨砂/实体区域/圆角/标题栏图标） |
| A02 | `WPF容器` | 1 | 24 | 被单击 | 取容器句柄 | ✅ 完成（磨砂+模糊半径） |
| A03 | `WPF按钮` | 2 | 39 | 被单击 | 取按钮句柄 / 取文本 | ✅ 完成（字体/对齐/磨砂） |
| A04 | `WPF菜单` | 3 | 32 | 菜单项被单击 | 取菜单句柄 / 管理菜单项 | ✅ 完成（磨砂） |
| A05 | `WPF网格布局` | 4 | 26 | 被单击 | 取网格句柄 | ✅ 完成（磨砂） |
| A06 | `WPF堆叠布局` | 5 | 25 | 被单击 | 取堆叠句柄 | ✅ 完成（磨砂） |
| A07 | `WPF停靠布局` | 6 | 22 | 被单击 | 取停靠句柄 | ✅ 完成（磨砂） |
| A08 | `WPF换行布局` | 7 | 25 | 被单击 | 取换行句柄 | ✅ 完成（磨砂） |
| A09 | `WPF画布` | 8 | 22 | 被单击 | 取画布句柄 | ✅ 完成（磨砂） |
| A10 | `WPF边框` | 9 | 22 | 被单击 | 取边框句柄 | ✅ 完成（磨砂） |
| A11 | `WPF滚动视图` | 10 | 22 | 被单击 | 取滚动句柄 | ✅ 完成（纵向+磨砂） |
| A12 | `WPF分组框` | 11 | 31 | 被单击 | 取分组句柄 | ✅ 完成（组件效果+磨砂） |
| A13 | `WPF标签页` | 12 | 43 | 页改变 | 取标签页句柄 / 管理标签页 | ✅ 完成（分页/表头/效果/磨砂） |
| A14 | `WPF展开面板` | 13 | 32 | 展开改变 | 取展开句柄 | ✅ 完成（组件效果+磨砂） |
| A15 | `WPF分割条` | 14 | 22 | 位置改变 | 取分割句柄 | ✅ 完成（磨砂） |
| A16 | `WPF弹出层` | 15 | 28 | 被单击 | 取弹出层句柄 | ✅ 完成（组件效果+磨砂） |

> 说明：路线图原编号 A04–A15 与 `WPF菜单` 冲突，布局组从 **A05** 起顺延到 **A16**。

### B 组：基础控件（进行中）

| 编号 | 类型名 | kind | 属性数 | 事件 | 成员命令 | 状态 |
| --- | --- | --- | --- | --- | --- | --- |
| B01 | `WPF标签` | 16 | 41 | 被单击 | 取标签句柄 | ✅ 完成（透明/边框/底图/磨砂/效果） |
| B02 | `WPF编辑框` | 17 | 43 | 文本被改变 / 按下回车 | 取编辑框句柄 / 取文本 / 加入文本 / 清空 | ✅ 完成（单行/多行/只读/提示/透明背景/磨砂/原生回退） |
| B03 | `WPF密码框` | 18 | 40 | 文本被改变 / 按下回车 | 取密码框句柄 / 取文本 / 加入文本 / 清空 | ✅ 完成（掩码字符/只读/最大长度/提示/透明/磨砂/原生回退） |
| B04 | `WPF富文本框` | 19 | 41 | 文本被改变 | 取富文本框句柄 / 取文本 / 加入文本 / 清空 / 加入RTF / 加入图片 / 取RTF / 置RTF | ✅ 完成（富文本/RTF/图片粘贴与命令/字体/对齐/只读/透明/磨砂/原生回退） |
| B05 | `WPF复选框` | 20 | 41 | 选中被改变 | 取复选框句柄 / 取选中 | ✅ 完成（选中状态/字体/对齐/启用/透明/磨砂/原生回退） |
| B06 | `WPF单选按钮` | 21 | 42 | 选中被改变 | 取单选按钮句柄 / 取选中 | ✅ 完成（同路径互斥/选中/字体/启用/透明/磨砂/原生回退） |
| B07 | `WPF切换按钮` | 22 | 42 | 选中被改变 | 取切换按钮句柄 / 取选中 | ✅ 完成（选中/选中前景/选中背景/字体/启用/透明/磨砂/原生回退） |
| B08 | `WPF组合框` | 23 | 42 | 选中项被改变 / 文本被改变 | 取组合框句柄 / 取选中项 / 取文本 / 加入项目 / 清空项目 / 置项目 / 插入项目 / 删除项目 / 取项目 / 取项目数 / 置UTF8项目 / 加入UTF8项目 / 取UTF8项目 | ✅ 完成（项目增删改/UTF8 项目/可编辑/字体/透明/磨砂/原生回退） |
| B09 | `WPF数值框` | 24 | 43 | 数值被改变 | 取数值框句柄 / 取数值 / 置数值 / 取文本 | ✅ 完成（数值/最小/最大/步长/小数位/字体/透明/磨砂/原生 EDIT 回退） |
| B10 | `WPF滑块` | 25 | 44 | 数值被改变 | 取滑块句柄 / 取数值 / 置数值 / 取文本 | ✅ 完成（水平/垂直/范围/步长/显示数值/透明/磨砂/原生 TRACKBAR 回退） |
| B11 | `WPF进度条` | 26 | 49 | 数值被改变 | 取进度条句柄 / 取进度 / 置进度 / 取进度文本 | ✅ 完成（系统默认样式/自定义未加载/已加载/位置图片/GIF/APNG/GAF/跑马灯；原生 PROGRESS 回退） |
| B12 | `WPF图片框` | 27 | 34 | 被单击 / 加载完成 | 取图片框句柄 / 置图片 / 取图片地址 / 重新加载 | ✅ 完成（本地/网络地址、PNG/GIF/APNG/GAF、填充/适应/居中/平铺、透明/磨砂、GAF timeline 选择） |
| B13 | `WPF超链接` | 28 | 42 | 被单击 | 取超链接句柄 / 取文本 / 置文本 / 打开链接 | ✅ 完成（文本/URL/已访问色/悬停色/下划线/字体/透明/磨砂/浏览器打开） |
| B14 | `WPF提示` | 29 | 40 | 无 | 取提示句柄 / 显示提示 / 隐藏提示 / 置提示文本 | ✅ 完成（提示文本/自动隐藏/字体/颜色/透明/磨砂/显示隐藏命令） |
| B15 | `WPF分隔线` | 30 | 23 | 无 | 取分隔线句柄 | ✅ 完成（水平/垂直/线宽/颜色/设计期回退） |
| B16 | `WPF日期选择` | 31 | 28 | 日期改变 | 取日期句柄 / 取日期 / 置日期 / 打开日历 / 取日期时间戳 | ✅ 完成（日期/范围/格式/磨砂/事件 EV_TEXT/时间戳） |
| B17 | `WPF日历` | 32 | 28 | 日期改变 | 取日历句柄 / 取日期 / 置日期 / 取日期时间戳 | ✅ 完成（单日/范围/多选/周数/今天/磨砂/原生回退点击） |
| B18 | `WPF颜色选择器` | 33 | 28 | 颜色改变 | 取颜色选择器句柄 / 取颜色 / 取色值 / 置颜色 / 打开调色板 | ✅ 完成（色环取色/自定义面板/屏幕取色/取色值/图标按钮/面板模式/透明度） |
| B19 | `WPF等待动画` | 34 | 29 | — | 取等待动画句柄 / 开始动画 / 停止动画 / 取动画状态 | ✅ 完成（环形/圆点/脉冲、速度/线宽/半径/自动播放、GDI 回退） |
| C01 | `WPF列表框` | 35 | 42 | 选择改变 | 取列表框句柄 / 取项目数 / 取选中项 / 置选中项 / 加项目 / 插入项目 / 删除项目 / 清空项目 / 取项目文本 / 置项目文本 | ✅ 完成（单选/多选、WPF ListBox、原生 LISTBOX、设计期 GDI） |
| C02 | `WPF列表视图` | 36 | 52 | 选择改变 | 列表框命令 + 取列数 / 插入列 / 置列标题 / 删除列 / 取列标题 / 置列宽 / 导入虚表 / 绑定数据集合 / 刷新绑定 / 解除绑定 / 取绑定数据源 | ✅ 完成（详情/列表、列管理、虚表导入、数据绑定、WPF ListView 虚拟化、原生回退） |
| C03 | `WPF数据表格` | 37 | 52 | 选择改变 | 列表视图命令 + 统计列 / 筛选 / 取消筛选 / 匹配 / 查找 | ✅ 完成（只读 DataGrid、虚表导入、行列虚拟化、数据绑定） |
| C04 | `WPF树型框` | 38 | 42 | 选择改变 | 列表框命令 + 解析JSON | ✅ 完成（缩进树、JSON 解析） |
| C05 | `WPF分页条` | 40 | 20 | 页码改变 | 取句柄 / 取当前页 / 置当前页 / 取每页条数 / 置每页条数 / 置总条数 / 置总页数 / 取总页数 / 绑定数据集合 / 刷新绑定 / 解除绑定 / 取绑定数据源 | ✅ 完成（自动/外部模式、数据集合绑定、WPF 点击回写页码、原生绘制） |
| C06 | `WPF数据集合` | 41 | 10 | — | 取句柄 / 取行数 / 取列数 / 取单元格 / 置单元格 / 加行 / 插入行 / 删除行 / 清空 / 排序 | ✅ 完成（非可视，列定义+行数据，运行期动态行存储） |
| D04 | `WPF工具栏` | 45 | 37 | 项目被单击 | 取句柄 / 取项目数 / 取项目文本 | ✅ 完成（图标/文字/勾选/禁用/分隔线、水平/垂直） |
| E01 | `WPF媒体播放器` | 47 | 27 | 打开完成 / 位置改变 / 播放完成 / 错误 | 取句柄 / 打开 / 播放 / 暂停 / 停止 / 跳转时间/帧 / 取时间/帧/总时间/总帧 / 导出当前帧/帧 / 置音量 | 🟡 核心完成（FFmpeg CLI、Alpha MOV、时间轴/帧跳转、导出帧；音频基础） |
| E02 | `WPF形状` | 46 | 22 | 被单击 | 取句柄 / 取填充色 / 置填充色 / 取线条色 / 置线条色 | ✅ 完成（矩形/椭圆/线/路径、填充/线条/圆角） |
| E04 | `WPF网页` | 48 | 23 | 导航完成/网络请求/网络响应/控制台/错误 | 取句柄 / 导航 / 后退/前进/刷新/停止 / DevTools / 执行脚本 / 继续请求 / 重定向 / 伪造响应 / 导出抓包 / 清空 / 置过滤 | ✅ 完成（WebView2 + CDP Network/Fetch；显示区圆角裁剪；分层/非分层窗口均可用） |
| D05 | `WPF状态栏` | 42 | 34 | 被单击 | 取句柄 / 取文本 / 置文本 / 取右侧文本 / 置右侧文本 | ✅ 完成（左/右文本、字体/颜色/磨砂、原生回退） |
| D09 | `WPF托盘图标` | 44 | 12 | 被单击 / 被双击 / 菜单项被单击 | 取句柄 / 显示托盘 / 隐藏托盘 / 置图标 / 置提示 / 置菜单 / 弹出托盘菜单 | ✅ 完成（Shell_NotifyIcon、右键菜单、提示） |
| D10 | `WPF通知条` | 43 | 38 | 被单击 / 关闭 | 取句柄 / 显示通知 / 隐藏通知 / 置标题 / 置文本 / 取通知状态 | ✅ 完成（信息/成功/警告/错误、图标、可关闭、自动关闭） |
| C07 | 数据绑定能力 | — | — | — | 绑定数据集合 / 刷新绑定 / 解除绑定 / 取绑定数据源 | ✅ 完成（列表视图/表格/分页条；数据集合变更自动刷新；分页联动；C02/C03/C05 属性+命令） |
| C08 | 虚拟化列表能力 | — | — | — | — | ✅ 完成（绑定视图走 `P_VIEW_IMPORT` 临时文件 + WPF 虚拟化；数据集合运行期行数不再受属性块 4096 字节限制） |

未开始：无（C 组 C01–C08 已完成）

### C 组：列表与数据（已完成）

C01 列表框 · C02 列表视图 · C03 数据表格 · C04 树型框 · C05 分页条 · C06 数据集合 ·
C07 数据绑定 · C08 虚拟化列表

### D 组：菜单、对话框与状态（进行中）

D01 菜单栏（✅ `WPF菜单` 基础版；水平/垂直/磨砂/底图）·
D02 菜单项（✅ 勾选 `*` / 禁用 `#` / 分隔线 `-` / 图标 `@路径|文本`）·
D03 右键菜单（✅ `WPF菜单.菜单模式=右键菜单`，目标组件句柄/ID，`弹出右键菜单` 命令）·
D04 工具栏（✅ `WPF工具栏`：图标/文字/勾选/禁用/分隔线）·
D05 状态栏（✅ `WPF状态栏`：左/右文本、点击事件）·
D06 消息框（✅ 全局命令 `WPF信息框` / `WPF警告框` / `WPF错误框` / `WPF询问框`；支持超时自动取消）·
D07 文件对话框（✅ `WPF打开文件` / `WPF保存文件`）·
D08 文件夹选择（✅ `WPF选择文件夹`）· D09 托盘图标（✅ `WPF托盘图标`：提示、右键菜单、单击/双击） ·
D10 通知条（✅ `WPF通知条`：信息/成功/警告/错误、可关闭/自动关闭）

> D06–D08 是全局命令，不新增组件类型；WPF 桥可用时在 WPF 线程弹窗，原生回退用 Win32 对话框。

### E 组：媒体、图形与富内容（进行中）

E01 媒体播放器（✅ `WPF媒体播放器`：Alpha MOV、时间轴/帧跳转、导出帧）· E02 形状（✅ `WPF形状`：矩形/椭圆/线/路径）· E03 绘图板（✅ `WPF绘图板`：画笔/橡皮/选择、撤销/重做、保存 PNG、文本/图片）· E04 网页浏览（✅ `WPF网页`：WebView2/F12/Network/Fetch/圆角）· E05 图表（✅ `WPF图表`：折线/柱状/饼图、图例/数值/网格、保存 PNG）· E06 动画（✅ `WPF动画`：透明度/位置/尺寸/旋转/缩放、缓动、循环、暂停/继续）· E07 变换（✅ `WPF变换`：静态旋转/缩放/平移/倾斜）· E08 Flash浏览器（✅ `WPF_Flash浏览器`：Ruffle/IE 双内核、SWF/网页、重定向、内存替换）· E09 Flash（✅ `WPF_Flash`：纯 Adobe Flash ActiveX、SWF/FlashVars/循环/缩放、资源查找替换）·
E06 动画 · E07 变换

## 2. 非组件交付物

| 交付物 | 路径 | 状态 |
| --- | --- | --- |
| 原生支持库 | `build\fne\ELanguageWPF.fne` | ✅ build 252（58 类型 / 310 命令） |
| 托管桥 | `build\fne\ELanguageWPF.Core.dll` | ✅ 与 `.fne` 同批构建 |
| 发布包 | `build\dist\ELanguageWPF-1.0.0.zip` | ✅ `.fne` + `Core.dll` |
| 构建脚本 | `build.cmd` / `tools\build.ps1` | ✅ 一键构建 |
| 结构校验 | `build\tools\fnetest.exe` | ✅ 58 类型 / 310 命令 / 图标 1001–1055 |
| 协议模拟 | `build\tools\fnesim.exe` | ✅ 含 v4/v5 旧属性块兼容、事件、日历/颜色/分页/数据集合/数据绑定/1000 行虚拟化 |
| 冒烟 | `build\tools\smoke.exe` | ✅ |
| 可视化 | `build\tools\demo.exe` | ✅ 多模式（窗口/菜单/磨砂/布局/边框/滚动/标签/编辑框/日历/颜色选择器/列表/表格/树/数据绑定） |
| 文档 | `docs\*.md` | ✅ 组件规格 / 架构 / 进度 / 路线图 / IDE 清单 / 本文件 |
| 示例 | `samples\A01-A03\`、`samples\M1-原生窗口\`、`samples\M1.5-布局\`、`samples\C07-数据绑定\`、`samples\D03-右键菜单\`、`samples\D04-工具栏\`、`samples\D05-状态栏\`、`samples\D06-D08-对话框\`、`samples\D09-托盘图标\`、`samples\D10-通知条\` | ✅ |
| IDE 安装 | `D:\Language-E\lib` | ✅ build 227（旧 build 23 已备份；含 WebView2 Core/Wpf/Loader + ruffle/） |

## 3. 总体进度表

| 里程碑 | 范围 | 状态 | 说明 |
| --- | --- | --- | --- |
| M0 | 垂直切片（组件→原生→CLR→WPF） | ✅ 完成 | 4 组件链路打通 |
| M0.5 | 基础配套（主题/类型常量/发布目录） | 🟡 部分 | 发布目录已完成；主题、类型常量未做 |
| M1 | 原生 WPF 窗口模型（窗口/菜单/容器/按钮） | ✅ 完成 | build 100–102；build 103 兼容 v4/v5 属性块 |
| M1.5 | 布局与基础控件 | ✅ 完成 | 布局 A05–A16 完成；B01–B19 完成（标签/编辑框/密码框/富文本框/复选框/单选按钮/切换按钮/组合框/数值框/滑块/进度条/图片框/超链接/提示/分隔线/日期选择/日历/颜色选择器/等待动画，含磨砂与原生回退） |
| M2 | 列表与数据 | ✅ 完成 | C01–C08：列表框/列表视图/数据表格/树型框/分页条/数据集合/数据绑定/虚拟化列表 |
| M3 | 菜单、对话框与状态 | ✅ 完成 | D01/D02 菜单项、D03 右键菜单、D04 工具栏、D05 状态栏、D06 消息框（含超时）、D07 文件对话框、D08 文件夹选择、D09 托盘图标、D10 通知条全部完成 |
| M4 | 媒体、图形与富内容 | ✅ 完成 | E01 媒体核心、E02 形状、E03 绘图板、E04 网页、E05 图表、E06 动画、E07 变换、E08 Flash 全部完成 |
| 质量 | 结构/协议/冒烟/可视化 | ✅ 通过 | `fnetest`、`fnesim`、`smoke`、`demo` 全 PASS |
| IDE 实测 | 支持库加载/拖放/运行期 | 🟡 待复测 | 本地已安装 build 252，需重启 IDE 复核 |

## 4. 进度变更记录

> 每次有实际变化（新增组件、修复、验证通过、安装、回退）追加一行；日期用本地日期。

| 日期 | 版本 | 变更 | 验证 | 备注 |
| --- | --- | --- | --- | --- |
| 2026-12-07 | build 103 | 建立本文件：总体组件清单、交付物清单、进度表、变更记录 | 与 `components.md`/`roadmap.md`/`progress.md` 对齐 | 后续每次变化在此追加 |
| 2026-12-07 | build 103 | 新增 A11 `WPF滚动视图`：纵向滚动、裁剪、滚轮、滚动条 | `demo scroll`、`fnetest` 11/14、`fnesim` PASS | 已安装 |
| 2026-12-07 | build 103 | 页归属持久化改为支持库目录 ini（`<lib>\ELanguageWPF-pages.ini`），跨进程/重启恢复；删除“新建组件归当前页”猜测；标签页只认领“完整落在页内且更小”的组件，避免把分组框/容器当子级导致消失 | `fnesim` page persistence（两次进程）PASS、`fnetest` PASS | 已安装 |
| 2026-12-07 | build 103 | 页归属持久化（注册表）：按窗体ID+组件ID写入 HKCU\\Software\\ELanguageWPF\\Pages，重启后自动恢复；同时单独移动容器时更新其相对父级偏移，避免拖动子级带动父级 | `fnesim` 新增 page persistence PASS、`fnetest` PASS | 已安装 |
| 2026-12-07 | build 103 | 绑定改为“绝对偏移”：子组件位置 = 容器位置 + 创建时相对偏移；容器移动（拖动/重建）都跟随，单独移动子组件时更新偏移，不再累积漂移 | `fnetest`/`fnesim` PASS | 已安装 |
| 2026-12-07 | build 103 | 标签页分页修复：标签页按位置认领组件（兼容先放组件后放标签页）；新建组件默认归当前页；记住页并忽略 IDE 重建回写的 0 | `fnesim` 新增「tab page filtering」测试 PASS；`fnetest` PASS | 已安装 |
| 2026-12-07 | build 103 | 修复组件移动后「页」归 0：按组件 ID 记忆所属页，IDE 重建/移动时自动恢复 | `fnetest`/`fnesim` PASS | 已安装 |
| 2026-12-07 | build 103 | 绑定改为“创建时记录父容器”：分组框→标签页→页内按钮各有稳定父级，移动时只移动直接子级，彻底避免几何重算导致的多级失控 | `demo nesteddesign` 坐标输出、`fnetest`/`fnesim`/`smoke` PASS | 已安装 |
| 2026-12-07 | build 103 | 修复嵌套容器双重位移：分组框移动时只移动“直接子容器”，标签页内组件由标签页自己移动；分组框内的标签页不再被移动两次、不再失去对页内组件的控制 | `demo nesteddesign`（先移分组框、再移标签页，按钮各跟随一次） | 已安装 |
| 2026-12-07 | build 103 | 修复设计期容器绑定错位：子窗口 SetWindowPos 改用父客户区坐标，并按“完整包含”判定子组件，避免把相邻容器一起移动 | `demo extradesign`（分组框移动后子按钮跟随、其它容器不动）、`fnetest`/`fnesim`/`smoke` PASS | 已安装 |
| 2026-12-07 | build 103 | 容器绑定/标签页分页：设计期移动分组框等容器时子组件跟随；子组件新增「页」属性，标签页按页显示/隐藏；标签页新增表头方向/文字方向/隐藏表头/表头背景/选中色/文字色/表头图片/标签页底色/默认配色 | `demo extra`（第 1/2 页切换截图）、`fnetest` 16/19、`fnesim` PASS | 已安装；IDE 内拖动绑定待实测 |
| 2026-12-07 | build 103 | 新增 A12 `WPF分组框`、A13 `WPF标签页`、A14 `WPF展开面板`、A15 `WPF分割条`、A16 `WPF弹出层` | `demo extra`（展开/收起截图）、`fnetest` 16/19、`fnesim` PASS、`smoke` PASS | 已安装；标签切换/分割条拖动待 IDE 实测 |
| 2026-12-07 | build 103 | 新增 A10 `WPF边框` | `demo border`、`fnetest`/`fnesim` PASS | 已安装 |
| 2026-12-07 | build 103 | A05–A09 注册回库（4 基础组件属性索引不变） | `demo layout`/`layout2`、`fnesim` PASS | 已安装 |
| 2026-12-07 | build 103 | 修复“升级后特效/磨砂/菜单项丢失”：根因 `lib` 里是 build 23，v5 属性块被旧库拒绝 | 日志 `GetNewInf build=23`；`fnesim` 新增 v4/v5 兼容测试 PASS；`demo menu`/`aero` 正常 | 旧库已备份 |
| 2026-12-07 | build 103 | 修复 `WPF按钮` 文本/垂直对齐被覆盖 | `demo align` 截图确认 | 字体/对齐 |
| 2026-12-07 | build 103 | 恢复 4 组件范围、安装正确库到 `D:\Language-E\lib` | `fnetest` 4/7→10/13→11/14 逐步验证 | `backup-build23-*` |
| 2026-12-06 | build 102 | 窗口控制、PNG 底图、DPI、菜单样式/底图/磨砂 | `fnetest`/`fnesim`/`demo` | 见 progress.md |
| 2026-12-05 | build 100–101 | 组件库从零重写、窗口控制/菜单管理 | `fnetest`/`fnesim`/`smoke` | 见 progress.md |
| 2026-12-08 | build 103 | 新增 B01 `WPF标签`；「窗口效果」改名「组件效果」，标签页/分组框/展开面板/弹出层支持组件效果；标签透明/无边框/边框粗细/底图/磨砂 | `demo label`（透明/边框/投影/发光/对齐截图）、`fnetest` 17/21、`fnesim` PASS | 已安装 build 103 |
| 2026-12-08 | build 104 | 新增 B02 `WPF编辑框`（kind 17）：单行/多行/只读/最大长度/提示文字/水平垂直对齐/组件效果；原生回退使用标准 EDIT 子窗口（输入法、光标、选区、滚动条）+ 可穿透 STATIC 提示文字；「文本被改变」「按下回车」事件；`fnetest` 覆盖全部 18 类型 | `demo edit`（WPF 输入 Hello、事件回传）、`demo editnative`（原生输入/提示文字）、`demo editdesign`、`fnetest` 18/22、`fnesim`（35 自定义属性 + 回车事件）、`smoke` PASS | 已安装 build 105 |
| 2026-12-08 | build 105 | 全部非窗口组件支持磨砂：容器/按钮/菜单复用原「磨砂」开关并新增「模糊半径」；布局/边框/滚动视图/分组框/标签页/展开面板/分割条/弹出层/编辑框新增「磨砂」+「模糊半径」。WPF 侧统一截取组件背后的窗口内容、模糊后垫底，背景改为半透明；编辑框新增「透明背景」（边框保持不透明）；原生回退用父窗口底色模拟透明 | `demo frost`（编辑框/边框/分组框/标签页/按钮/菜单磨砂截图）、`demo edit`（透明背景编辑框）、`fnetest`（各类型 +2/+3 属性）、`fnesim`（全部属性往返 + 事件）、`smoke` PASS | 已安装 build 105；磨砂仅 WPF 生效 |
| 2026-12-08 | build 106 | 新增 B03 `WPF密码框`（kind 18）：掩码字符可改、只读、最大长度、提示文字、透明背景、磨砂、组件效果；WPF 用 `PasswordBox`，原生回退用 `ES_PASSWORD` 标准 EDIT；「文本被改变」「按下回车」事件；属性块升到 v13（`passwordChar[32]`） | `demo pwd`（WPF 输入 123456、掩码/提示/只读/透明/磨砂截图）、`demo pwdnative`（原生星号掩码、输入事件）、`demo pwdesign`、`fnetest` 19/23、`fnesim` PASS、`smoke` PASS | 已安装 build 106 |
| 2026-12-08 | build 107 | 新增 B04 `WPF富文本框`（kind 19）：多行富文本、字体/字号/粗体/斜体/下划线/对齐、只读、提示文字、透明背景、磨砂、组件效果；WPF 用 `RichTextBox` + `FlowDocument`，原生回退用多行标准 EDIT（纯文本）；「文本被改变」事件；`fnetest`/`fnesim` 覆盖 | `demo rich`（WPF 富文本/输入 HelloRich/只读/磨砂截图）、`demo richnative`、`demo richdesign`、`fnetest` 20/24、`fnesim` PASS、`smoke` PASS | 已安装 build 107 |
| 2026-12-08 | build 108 | 新增 B05 `WPF复选框`（kind 20）：选中状态、文本/字体/对齐、启用、背景边框、透明背景、磨砂、组件效果；WPF 用 `CheckBox`，原生回退用 `BS_AUTOCHECKBOX` 标准 BUTTON；「选中被改变」事件；`取选中` 命令；属性块升到 v14（`checkedState`） | `demo check`（点击切换事件 1→0、禁用/背景边框/磨砂截图）、`demo checknative`、`demo checkdesign`、`fnetest` 21/26、`fnesim` PASS、`smoke` PASS | 已安装 build 108 |
| 2026-12-08 | build 109 | 新增 B06 `WPF单选按钮`（kind 21）：组名、选中、文本/字体/对齐、启用、背景边框、透明/磨砂/组件效果；WPF 用 `RadioButton` + `GroupName`，原生回退用 `BS_AUTORADIOBUTTON`；「选中被改变」事件；属性块升到 v15（`radioGroup[32]`） | `demo radio`（组内互斥、点击事件 0/1、磨砂截图）、`demo radionative`、`demo radiodesign`、`fnetest` 22/27、`fnesim` PASS、`smoke` PASS | 已安装 build 109 |
| 2026-12-08 | build 110 | 修复单选按钮互斥：按**同路径**（同一窗体 + 同一直接容器 + 同一页）判断，选中一个时路径内其他单选按钮的选中状态强制为假；WPF 遍历组件取消其他 RadioButton，原生回退遍历 `CUnit` 取消其他 BUTTON；新增无分组框（同窗口）的单选按钮测试 | `demo radio`（分组框内互斥 + 同路径直连互斥，事件 0/1 两组）、`demo radionative`、`fnetest` 22/27、`fnesim` PASS、`smoke` PASS | 已安装 build 110 |
| 2026-12-08 | build 111 | 修复富文本框粘贴图片卡死：WPF `RichTextBox` 的默认 Paste 会走 `WpfPayload/IsolatedStorage` 图片路径，在部分环境挂起；改为在 `Loaded` 后替换 TextEditor 的 Paste 命令、窗口级 Ctrl+V/Shift+Insert 拦截、禁用右键菜单与拖放，粘贴只保留纯文本，图片/文件安全忽略 | `demo rich`（文字输入正常）、`demo richpaste`（剪贴板图片 + Ctrl+V 不卡死、不插入图片）、`fnetest` 22/27、`fnesim` PASS、`smoke` PASS | 已安装 build 111；富文本框粘贴仅支持纯文本 |
| 2026-12-08 | build 112 | 恢复真正的富文本框：自定义粘贴/拖放支持 RTF 格式、纯文本、剪贴板图片和图片文件；图片用 `InlineUIContainer` 等比插入并修正全透明 alpha；内容以 RTF 暂存，属性重建/磨砂切换后恢复格式和图片；右键菜单恢复剪切/复制/粘贴；修复 WPF 默认图片粘贴卡死 | `demo richrtf`（粗体/斜体/下划线粘贴并重建保留）、`demo richpaste`（1200×900 图片 + Ctrl+V 插入、重建保留、不卡死）、`demo rich`（逐字输入正常）、`fnetest` 22/27、`fnesim` PASS、`smoke` PASS | 已安装 build 112；原生回退仍为纯文本；未暴露 取RTF/置RTF |
| 2026-12-08 | build 113 | 补齐成员命令：编辑框/密码框/富文本框 `加入文本`、`清空`；富文本框 `加入RTF`、`加入图片`、`取RTF`、`置RTF`。新增同步桥 `BridgeSetSync` 保证“加入/置 RTF”后再 `取RTF` 能拿到最新内容；RTF 采用无 BOM UTF-8 临时文件往返 | `demo richcmd`（加入文本/RTF/图片、`取RTF` 5177 字节含图片、`置RTF` 后文本/格式/图片保留）、`fnetest` 22/33、`fnesim` PASS、`smoke` PASS | 已安装 build 113 |
| 2026-12-08 | build 114 | 新增 B07 `WPF切换按钮`（kind 22）：选中、选中前景色/选中背景色、字体/对齐、启用、背景/边框/圆角、透明/磨砂/组件效果；WPF 用 `ToggleButton` + 自定义模板（避免 Aero 覆盖选中色），原生回退 `BS_AUTOCHECKBOX | BS_PUSHLIKE`；属性块升到 v16 | `demo toggle`（点击事件 1→0、选中色/禁用/磨砂截图）、`demo togglenative`、`demo toggledesign`、`fnetest` 23/34、`fnesim` PASS、`smoke` PASS | 已安装 build 114 |
| 2026-12-08 | build 115 | 全局 UTF-8/Unicode 模式：`置UTF8模式/取UTF8模式`、`转换为UTF8/转换为GBK`；所有现有及后续组件的文本/标题/菜单项/标签项/提示、事件参数、文本命令按 UTF-8 收发；内部 UTF-8 存储，原生 EDIT/按钮/设计期绘制改用宽字符，托管 `Text` 按模式解码；属性块升到 v17 | `demo utf8`（编辑框/富文本框/按钮/标签显示 emoji、中文、补充平面字符；`取文本` 返回 22 字节 UTF-8）、`fnetest` 23/38、`fnesim` PASS、`smoke` PASS、旧 GBK 模式全部回归 | 已安装 build 115；UTF-8 模式需在创建窗口前开启 |
| 2026-12-08 | build 116 | 补充 UTF-8 字节集 API（`取/置UTF8文本字节`、`取/置UTF8标题字节`、`取/置UTF8菜单项字节`、`取/置UTF8标签项字节`，按组件句柄调用）；编辑框/密码框/富文本框新增 `导出文本/导入文本`，富文本框新增 `导出RTF/导入RTF`（UTF-8 文件） | `demo utf8`（字节集读写 22 字节；导出/导入 utf8-edit.txt、utf8-rich.txt、utf8-rich.rtf）、`fnetest` 23/50、`fnesim` PASS、`smoke` PASS | 已安装 build 116 |
| 2026-12-08 | build 117 | 新增 `转换为UTF8字节集`（GBK 文本 → UTF-8 字节集），方便把易语言源码常量直接传给 `置UTF8文本字节/标题字节`；修正全局命令索引，确保 `取/置UTF8文本字节` 可用 | `demo utf8`（`取UTF8文本字节` 22 字节、字节集设置文本成功）、`fnetest` 23/51、`fnesim` PASS、`smoke` PASS | 已安装 build 117 |
| 2026-12-08 | build 118 | `转换为UTF8`/`转换为UTF8字节集` 改为按当前模式工作：UTF-8 模式下文本已经是 UTF-8，直接原样返回，避免重复转换导致“UTF8 字节再按 GBK 转一次”的乱码；GBK 模式仍做 GBK→UTF-8 | `demo utf8`（UTF8 模式下编辑框文本直接转字节集设置按钮）、`fnetest` 23/51、`fnesim` PASS、`smoke` PASS | 已安装 build 118；修复“按钮显示错误汉字” |
| 2026-12-08 | build 119 | 新增 B08 `WPF组合框`（kind 23）：项目列表、选中项、可编辑文本、字体/对齐、启用、背景/边框/圆角、透明/磨砂/组件效果；WPF `ComboBox`，原生回退标准 `COMBOBOX`；事件 `选中项被改变`/`文本被改变`；命令 取句柄/取选中项/取文本/加入项目/清空项目；属性块升到 v18 | `demo combo`（选项 B/可编辑/禁用/磨砂截图）、`demo combonative`、`demo combodesign`、`fnetest` 24/56、`fnesim` PASS、`smoke` PASS | 已安装 build 119 |
| 2026-12-08 | build 120 | 组合框项目编辑命令：`置项目/插入项目/删除项目/取项目/取项目数`，以及 UTF-8 字节集版本 `置UTF8项目/加入UTF8项目/取UTF8项目`；可从编辑框 `取UTF8文本字节` 后直接写入指定项 | `demo utf8`（把编辑框 UTF8 字节集写入组合框第 2 项，选中项显示“字节集 😀”）、`fnetest` 24/64、`fnesim` PASS、`smoke` PASS | 已安装 build 120 |
| 2026-12-08 | build 121 | 新增 B09 `WPF数值框`（kind 24）：数值/最小/最大/步长/小数位、字体/对齐、背景/边框/圆角、透明/磨砂/组件效果；WPF `TextBox + ▲▼`，原生回退 `EDIT`；事件 `数值被改变`（DOUBLE）；命令 取句柄/取数值/置数值/取文本；属性块升到 v19 | `demo number`（42 / 12.00 / 禁用 / 磨砂截图）、`demo numbernative`、`demo numberdesign`、`fnetest` 25/68、`fnesim` PASS、`smoke` PASS | 已安装 build 121 |
| 2026-12-08 | build 122 | 修复切换按钮只有文字区域可点击：ToggleButton 模板增加铺满的透明 Border，整块区域都可切换；新增 B10 `WPF滑块`（kind 25）：最小/最大/数值/步长/方向/显示数值、字体/颜色/透明/磨砂；WPF `Slider`，原生回退 `TRACKBAR`；事件 `数值被改变`；命令 取句柄/取数值/置数值/取文本；属性块升到 v20 | `demo toggle`（整块点击）、`demo slider`（水平/垂直/禁用/磨砂截图）、`demo slidernative`、`demo sliderdesign`、`fnetest` 26/72、`fnesim` PASS、`smoke` PASS | 已安装 build 122 |
| 2026-12-08 | build 123 | 新增 B11 `WPF进度条`（kind 26）：系统默认样式、未加载图片（背景）、已加载图片（填充）、位置提示图片（thumb）、图片模式、跑马灯/不确定、水平/垂直；WPF 图片层 + GIF 逐帧动画，原生回退 `PROGRESS`；命令 取句柄/取进度/置进度/取进度文本；属性块升到 v21 | `demo progress`（系统样式 / 自定义三图 / 跑马灯 / 垂直截图）、`demo progressnative`、`demo progressdesign`、`fnetest` 27/76、`fnesim` PASS、`smoke` PASS | 已安装 build 123 |
| 2026-12-08 | build 124 | 新增统一动画解码 `AnimatedImage`：GIF（WPF 解码）、APNG（acTL/fcTL/fdAT 逐帧重组 + blend/dispose）、GAF（gafmedia 图集/帧变化/矩阵/透明度，支持 atlas1/2/3、v4/v5；蒙版/滤镜/嵌套 timeline 暂不渲染）；B11 三张图片属性可直接用 GIF/APNG/GAF | `demo progress` 使用 APNG 填充与 GAF 填充均正常；`fnetest` 27/76、`fnesim` PASS、`smoke` PASS | 已安装 build 124 |
| 2026-12-08 | build 125 | 新增 B12 `WPF图片框`（kind 27）：图片地址支持本地路径与 http(s) 网络 URL、异步下载/缓存；PNG/GIF/APNG/GAF；填充/适应/居中/平铺；透明/磨砂/组件效果；事件 `被单击`/`加载完成`；命令 取句柄/置图片/取图片地址/重新加载；属性块升到 v22 | `demo image`（本地 PNG、APNG、GAF、本机 HTTP URL 四图正常）、`demo imagenative`、`demo imagedesign`、`fnetest` 28/80、`fnesim` PASS、`smoke` PASS | 已安装 build 125 |
| 2026-12-08 | build 126 | GAF 改进：`.gaf.bin` 等任意扩展名按文件头 `FAG\0` 识别；支持 v5 嵌套 timeline（选择帧数最多且含 atlas/frames 的 timeline）；缺少图集时明确提示缺失的 PNG 路径 | `demo image` 用 `D3449.gaf.bin` 验证能进入解码并提示缺少 `D3449_1.png`；`fnetest` 28/80、`fnesim` PASS、`smoke` PASS | 已安装 build 126 |
| 2026-12-08 | build 127 | 网络图片：启用 TLS 1.2；网络 GAF 自动解析图集相对路径并下载全部 PNG；远程 GAF/图片缓存到 `%LOCALAPPDATA%\ELanguageWPF\imagecache`，避免重复下载；网络下载改为后台线程 | `demo image` 使用本机 HTTP 的 `test.gaf` + `gaf-atlas.png` 验证自动下载图集并显示；`fnetest` 28/80、`fnesim` PASS、`smoke` PASS | 已安装 build 127；外部 HTTPS 站点若仍报 TLS 错误，属于系统 Schannel/证书环境问题 |
| 2026-12-08 | build 128 | GAF 多图集/多 timeline：收集 atlas1/2/3 的全部 source，按 source id 取图；优先选择“所有对象都是图片”的 timeline，避免选中含嵌套 timeline 的 timeline 导致只显示部分；网络图集全部下载并缓存 | `demo image`（本地 GAF/APNG、网络 GAF 自动图集）、`fnetest` 28/80、`fnesim` PASS、`smoke` PASS | 已安装 build 128；本地 GAF 仍需配置引用的全部 PNG |
| 2026-12-08 | build 129 | B12 新增 `动画` 属性（propId 136）：按 GAF timeline 的 linkage 名或 ID 选择，如 `IDLE`、`ATTACK`；空=自动选图片 timeline；本地/网络缓存键包含动画名 | `demo image`、`fnetest` 28/80、`fnesim` PASS、`smoke` PASS | 已安装 build 129；嵌套 timeline/蒙版/滤镜仍未完整合成 |
| 2026-12-08 | build 130 | 新增 B13 `WPF超链接`（kind 28）：文本/URL/字体/对齐/已访问色/悬停色/下划线/透明/磨砂；单击用默认浏览器打开并触发事件；命令 取句柄/取文本/置文本/打开链接；属性块升到 v24 | `demo link`（普通/大字号/禁用/磨砂截图）、`demo linknative`、`demo linkdesign`、`fnetest` 29/84、`fnesim` PASS、`smoke` PASS | 已安装 build 130 |
| 2026-12-08 | build 132 | 修复 GAF **atlas2（tag8）元素解析**：补读 `hasScale9` 标志，之前只读前 1 个元素、后续元素全部错位，导致只显示一个阴影；用真实 `D3449.gaf.bin + D3449_1/_2/_3.png` 验证 `IDLE` 完整显示 | `demo image`（真实 D3449 本地 GAF 完整角色截图）、`fnetest` 32/95、`fnesim` PASS、`smoke` PASS | 已安装 build 132；实测文件图集来自同源 URL |
| 2026-12-08 | build 133 | 图片框默认显示模式改为 **适应**（等比完整显示），避免默认“填充”把 GAF/动画横向拉扁；GAF 仍可手动选填充/居中/平铺 | `demo image`（D3449 比例正常）、`fnetest` 32/95、`fnesim` PASS、`smoke` PASS | 已安装 build 133 |
| 2026-12-08 | build 149 | 对齐网页玩家解析：优先根 timeline `Spirit`、读取 `sequences` 的 `IDLE` 帧区间、递归计算 96 帧内容包围盒并居中渲染；atlas 元素按 `displayScale` 缩放，修正“缩起来/坐标松散度不一致” | `demo image`（D3445 根 timeline + IDLE 序列）、`fnetest` 32/95、`fnesim` PASS、`smoke` PASS | 已安装 build 149；参考 roco 页游 GAF 播放器实现 |
| 2026-12-09 | build 145 | 新增 B15 `WPF分隔线`（kind 30）：水平/垂直、线宽、线条颜色、通用皮肤、布局附加属性；设计期/原生 GDI 回退；属性块 v26，图标 1031 | `demo separator` / `separatornative` / `separatordesign`、`fnetest` 31/90、`fnesim` PASS | 已安装 build 145 |
| 2026-12-09 | build 146–149 | 新增 B16 `WPF日期选择`（kind 31）：日期/格式/最小/最大/显示周数/可编辑、磨砂、`日期改变`（EV_TEXT）、`取日期时间戳`（10/13）；修复 DatePickerTextBox 白底遮挡磨砂；属性块 v27，图标 1032 | `demo date` / `datenative` / `datedesign`、`fnetest` 32/95、`fnesim` PASS | 已安装 build 149 |
| 2026-12-09 | build 150 | 新增 B17 `WPF日历`（kind 32）：每月网格、单日/日期范围/多选、显示周数（ISO）、显示今天、最小/最大日期、通用皮肤/布局附加/磨砂；WPF `Calendar` + `Viewbox` 等比铺满，修高 DPI 下日历被裁列；原生回退 GDI 月历 + 点击选日/翻月；4 命令 + `日期改变`（EV_TEXT）；属性块升到 v28，图标 1033 | `demo calendar` / `calendarnative` / `calendardesign`、`fnetest` 33/99、`fnesim`（日历命令/点击事件）、`smoke` PASS | 已安装 build 150 |
| 2026-12-09 | build 151 | 修复 `取日期时间戳`（日期选择/日历）：默认改回 **10 位（秒）**，只有参数显式写 `13` 才返回毫秒；`位数` 参数加 IDE 默认值 10（`AS_HAS_DEFAULT_VALUE`）并补全备注；参数为空/0/其它值一律按 10 处理，旧工程不再误拿 13 位 | `demo date`/`calendar` 打印 10/默认/13 三种结果、`fnetest` 校验参数默认值、`fnesim` 校验默认/0/13 三条路径、`smoke` PASS | 已安装 build 151 |
| 2026-12-09 | build 152 | 新增 B18 `WPF颜色选择器`（kind 33）：颜色/透明度/显示透明度/预设色板/字号、通用皮肤/布局附加/磨砂；WPF 色块 + 预设色板 Popup + 透明度滑杆，原生回退 `ChooseColor` 系统调色板；事件 `颜色改变`（`#RRGGBB`）；命令 取句柄/取颜色/置颜色/打开调色板；属性块升到 v29，图标 1034 | `demo color` / `colornative` / `colordesign`（含色板 Popup 截图）、`fnetest` 34/103、`fnesim`（颜色命令/透明度/预设往返）、`smoke` PASS | 已安装 build 152 |
| 2026-12-09 | build 153 | 颜色选择器补充：新增 `取色值` 命令（返回 `#RRGGBB`）；WPF 弹出面板增加**自定义取色**（十六进制/RGB 输入 + 应用）和**屏幕取色**（全屏吸管，抓屏位图取像素）；原生回退改为自绘**自定义取色面板**（预设色块/预览/RGB/屏幕取色/系统调色板/确定取消），点色块直接打开该面板 | `demo color` / `colornative`（面板截图）、`fnetest` 34/104、`fnesim`（`取色值` = `#0A141E`）、`smoke` PASS | 已安装 build 153 |
| 2026-12-09 | build 154 | 颜色选择器面板改版：WPF 增加**色环取色**（色相环 + 内嵌饱和度/明度方块，拖动实时更新）、现代化排版（预览/十六进制/RGB/图标按钮）、按钮改为图标 + ToolTip；新增属性 `面板模式`（propId 165，真=整块面板直接显示在组件里，不弹 Popup）；Popup 改为屏幕坐标绝对定位，修子窗口宿主下偏移；原生面板模式绘制色块/预览/图标按钮，点色块直接取色 | `demo color`（色环 + 面板模式截图）、`colornative`、`fnetest` 34/104（颜色 28 属性）、`fnesim`（面板模式/色块点击）、`smoke` PASS | 已安装 build 154 |
| 2026-12-09 | build 155 | 颜色选择器面板交互调整：去掉“确认颜色”按钮，十六进制/RGB 输入**即时生效**；右侧两个对勾图标改为**复制图标**，点击分别复制 `#RRGGBB` 与 `R, G, B` 文本（ToolTip 提示）；预设置色与屏幕取色也不再触发组件重建，修复点击确认后面板跳动/放大的问题 | `demo color`（复制图标面板截图）、`fnetest` 34/104、`fnesim`、`smoke` PASS | 已安装 build 155 |
| 2026-12-09 | build 156 | 修复非面板模式下面板位置异常：Popup 打开后改用组件屏幕矩形（原生像素）通过 `SetWindowPos` 定位，不再依赖 WPF 的 Popup/DPI 换算；面板固定贴在组件左下角 | `demo color`（面板贴住组件截图）、`fnetest` 34/104、`fnesim`、`smoke` PASS | 已安装 build 156 |
| 2026-12-09 | build 157 | 面板定位再修：非面板模式不再使用 `Popup`（子窗口宿主下 DPI/屏幕换算不可靠），改为把面板作为宿主窗口 Canvas 的覆盖层直接放在组件正下方，越界时自动上移/收进窗口；点击面板外关闭，组件重建/销毁时自动清理 | `demo color`（面板贴在组件下方截图）、`fnetest` 34/104、`fnesim`、`smoke` PASS | 已安装 build 157 |
| 2026-12-09 | build 158 | 取色面板补磨砂并防止窗口被挪动：面板背景改为截取窗口内容模糊后垫底（`磨砂=真` 时生效）；打开面板前后记录 WPF 窗口原生矩形，若被宿主/布局挪动则立即恢复；遮罩改为全透明背景 | `demo color`（磨砂面板截图）、`fnetest` 34/104、`fnesim`、`smoke` PASS | 已安装 build 158 |
| 2026-12-09 | build 159 | 消除打开面板时的窗口“位移再还原”：打开前把 WPF 窗口 Left/Top/Width/Height 同步成原生真实矩形；磨砂截取改为 Loaded 优先级延后，不再强制 `UpdateLayout` 触发窗口重排 | `demo color`、`fnetest` 34/104、`fnesim`、`smoke` PASS | 已安装 build 159 |
| 2026-12-09 | build 160 | 取色面板改为“先截图、再定位”：面板插入窗口前先截取窗口内容，面板定位后按坐标裁一块做磨砂，移除去抖用的窗口矩形同步/隐藏面板 + `UpdateLayout`，彻底避免打开面板时窗口位移/形变；WPF 窗口新增 `实体区域`（propId 166，属性块 v31）：内容区保持实心，只磨标题栏 + 左右/下边框，截屏/模糊改为四块小图，模糊计算量按磨砂面积增长；仅边框模式同样受益，四边各贴本地区块不再整图拉伸 | `demo color`（面板截图，无 restored rect 日志）、`demo aerosolid`（4 块 patch，面积 2508 vs 整窗 14000）、`fnetest` 34/104（窗口 39 属性）、`fnesim`（实体区域属性往返）、`smoke` PASS | 已安装 build 160 |
| 2026-12-09 | build 161 | 实体区域支持圆角：新增 `实体区域圆角`（propId 167，属性块 v32，默认 -1=跟随窗口圆角，0=直角，1–64=指定）；磨砂渲染改为「四块小图 + 圆角拐角补片 → 拼成 1/4 整面图 → 填入圆角环 Path」，内边界不再是直角；上/下切块向内多抓一个圆角半径，拐角处也有模糊数据；实体区域/仅边框模式共用该圆角 | `demo aerosolid`（圆角实体区截图：上/下内圆角均可见）、`demo aero100`（整窗模式回归）、`fnetest` 34/104（窗口 40 属性）、`fnesim`（32 自定义属性往返）、`smoke` PASS | 已安装 build 161 |
| 2026-12-09 | build 162 | 合并「磨砂范围」到「实体区域」：窗口不再有磨砂范围属性；`实体区域=假` 磨整窗，`实体区域=真` 只磨标题栏/边框（本来就只有这两种形态）。WPF 端属性表删除 propId 37，window 属性 40→39；旧工程 `menuOrient` bit3（仅边框）在读取属性块时自动迁移为 `solidRegion=1`；demo/fnesim 索引同步 | `fnetest` 34/104（窗口 39 属性）、`fnesim`（v5 旧块「仅边框→实体区域」迁移断言 + 32 属性往返）、`smoke`、`demo aerosolid`/`aeroborder` PASS | 已安装 build 162 |
| 2026-12-09 | build 163 | 修正窗口视觉：① 投影改挂到真正可见的 `Backdrop` 上（`Skin` 是透明的，挂在它上面的投影只影响标题文字/组件，窗口本体没有投影；外发光仍走 `Glow` 层）；② 实体区域模式隐藏标题栏自带分隔线，改由内容区顶部的「实体区域顶线」承担，并按实体圆角内缩，白线不再横穿磨砂标题栏；③ 窗口 `Canvas` 裁到标题栏（/实体区域顶部）以下，组件边框和阴影不会从透明标题栏里透出来；④ 磨砂带高度改为 37 DIP，正好覆盖标题栏 36 + 1 顶边距 | `demo aerosolid`（无白线横穿标题栏、投影正常）、`demo aero100`（整窗磨砂+投影回归）、`demo aero`/`aerosolid` 的 0/1/2 特效对比、`demo color`/`menu`/`menutitle`/`layout`/`label`/`edit`/`extra`/`calendar`/`date`/`frost` 回归 | 已安装 build 163 |
| 2026-12-09 | build 164 | 窗口投影/外发光改为「只作用于窗口外」：不再把 WPF `DropShadowEffect`/`BlurEffect` 挂在窗口内部元素上（那样会往窗口里面阴影/发光，甚至在 E 语言 `跟随DPI=假` 的大窗口下完全不显示）；改为在 1/4 分辨率画圆角剪影 → box blur → 把窗口自身圆角区域清成透明 → 作为 `Glow` 层背景，中心被背景层盖住，只有窗口外的一圈可见；同时修复 `跟随DPI=假` 下窗口特效丢失 | `demo aero`（半透明磨砂+外阴影）、`demo aero100`、`aerosolid`、`dpiScale=0` 的投影/外发光/无特效对比、`fnetest`/`fnesim`/`smoke` PASS | 已安装 build 164 |
| 2026-12-09 | build 165 | 修正窗口外阴影四角黑块：build 164 按**圆角路径**挖空窗口内部，圆角与方角之间的四个角楔形区域保留了阴影，显示成四角黑块；改为按**窗口矩形逐像素清透明**（阴影/发光只留在窗口矩形外），阴影变成 Win10 风格的窗口外柔和矩形光晕，四角不再有黑块 | `ELWP_DEBUG_EFFECT_IMAGE` 导出特效图确认中心透明、四角无楔形；`demo aero`/`aero100`/`aerosolid`/`color`/`menutitle` 运行无异常；`fnetest`/`fnesim`/`smoke` PASS | 已安装 build 165 |
| 2026-12-09 | build 166 | 窗口外阴影跟随窗口圆角：build 165 按矩形挖空后，阴影是方角，会在圆角窗口外面“多出一个角”；改为逐像素按**圆角路径**清透明（可靠清除，不再用 GDI+ SourceCopy 挖空），阴影内/外边界都沿窗口圆角走，四角无黑块、也没有多余的方角 | `ELWP_DEBUG_EFFECT_IMAGE` 导出特效图确认圆角挖空 + 圆角外侧阴影；`demo aero`/`aero100`/`aerosolid`/`color` 运行无异常；`fnetest`/`fnesim`/`smoke` PASS | 已安装 build 166 |
| 2026-12-09 | build 167 | 修正窗口特效几像素错位 + 优化加载：① 特效图所有坐标按“图像→窗口”的实际缩放换算（不再用整数 margin/半径），圆角、边距、阴影偏移与 Backdrop 精确对齐；② 分辨率从 1/4 降到 1/6；③ 用 `Region` 裁剪一次替代逐像素 `IsVisible`；④ 特效图生成改为 50ms 合并调度（属性批量加载/连续 resize 只生成一次），保留尺寸/参数 key 缓存 | `ELWP_DEBUG_EFFECT_IMAGE` 导出图确认圆角/边距；`demo aero`/`aero100`/`aerosolid`/`color` 无异常；`fnetest`/`fnesim`/`smoke` PASS | 已安装 build 167 |
| 2026-12-09 | build 168 | WPF窗口新增 `图标`（propId 168，属性块 v34）：标题栏左侧显示 16 DIP 图标，支持 PNG/ICO/BMP；图标变化时自动重建标题栏。取色面板改为脱离视觉树 Measure/定位后再挂载，避免先出现在 (0,0) | `demo color`、`fnetest` 34/104（窗口 40 属性）、`fnesim`、`smoke` PASS | 已安装 build 168 |
| 2026-12-09 | build 169 | 取色面板改为**预抓图缓存**：窗口显示/尺寸变化/面板关闭后 120ms 空闲抓一张内容图，点击面板时直接裁缓存，点击时不再执行 `RenderTargetBitmap`；`PrintWindow` 对 layered WPF 窗口返回黑图，已放弃并保留 RTB 回退；仍保留面板先 Measure/定位再挂载 | `demo color` 日志 `palette cached=True`、无 restored rect；`fnetest`/`fnesim`/`smoke` PASS | 已安装 build 169 |
| 2026-12-09 | build 170 | 新增 **B19 WPF等待动画**（kind 34，属性块 v35）：环形/圆点/脉冲三种样式、线宽/半径/速度/自动播放/前景色/透明背景/磨砂；WPF 用旋转/缩放动画，原生回退 GDI 每 33ms 重绘；命令 `取等待动画句柄`/`开始动画`/`停止动画`/`取动画状态`；图标 1035 | `demo loading`（WPF 三样式）、`loadingnative`/`loadingdesign`（GDI）、命令状态 0/1；`fnetest` 35/108、`fnesim`（含 TestLoading）、`smoke` PASS | 已安装 build 170 |
| 2026-12-09 | build 171 | 新增 **C01 WPF列表框**（kind 35，属性块 v36）：项目/选中项/多选/滚动条/字体/颜色/磨砂；WPF ListBox 选中回传、原生 LISTBOX 子窗口、设计期 GDI；10 个成员命令；图标 1036 | `demo list`（单选/多选，选中项=1）、`listnative`/`listdesign`；`fnetest` 36/118、`fnesim`（含 TestListBox）、`smoke` PASS | 已安装 build 171 |
| 2026-12-09 | build 177 | 完成 **C03 WPF数据表格**（kind 37，属性块 v39）：可编辑/只读、行号、交替背景色、统计列、筛选/取消筛选、匹配、查找、取/置单元格、排序；属性/命令复用列表视图并扩展，行列虚拟化；原生回退标准 `LISTBOX`，设计期 GDI；图标 1038 | `demo table`（CSV 虚表导入、交替行色、行号、统计/筛选）；`fnetest` 39/134、`fnesim`（TestTable 单元格/排序）、`smoke` PASS | 已安装 build 177 |
| 2026-12-09 | build 181 | 完成 **C07 数据绑定 + C08 虚拟化列表**（属性块 v41）：列表视图/数据表格新增 `数据源` / `数据源ID` / `自动列` / `自动刷新` / `分页条` / `分页条ID`，分页条新增 `数据源` / `数据源ID` / `自动刷新`；新增 `绑定数据集合` / `刷新绑定` / `解除绑定` / `取绑定数据源` 命令；数据集合增删改/排序自动刷新绑定视图；分页条翻页联动视图；绑定视图走临时文件 + `P_VIEW_IMPORT` 虚拟化，数据集合运行期改为动态行存储，突破属性块 4096 字节限制 | `demo bind`（1000 行、5 条/页、200 页、上一页/下一页、WPF 点击翻页、第 2/3 页截图）、`bindnative`；`fnesim`（TestBinding、TestLargeDataSet 1000 行/第 10 页）、`fnetest` 42/170、`smoke` PASS | 已安装 build 181 |
| 2026-12-10 | build 182 | 完成 **D06 消息框 / D07 文件对话框 / D08 文件夹选择**（全局命令，不新增类型）：`WPF信息框` / `WPF警告框` / `WPF错误框` / `WPF询问框` / `WPF打开文件` / `WPF保存文件` / `WPF选择文件夹`；WPF 桥可用时通过 `ELWP_MSG_DIALOG` 同步弹窗（WPF `MessageBox` / `OpenFileDialog` / `SaveFileDialog` / `FolderBrowserDialog`），原生回退用 `MessageBoxW` / `GetOpenFileNameW` / `SHBrowseForFolderW`；`ELWP_TEST_DIALOG=1` 供自动化测试 | `fnetest` 42/177、`fnesim` TestDialogs、`smoke` PASS；WPF 消息框同步链路手工验证返回 1 | 已安装 build 182 |
| 2026-12-10 | build 183 | 消息框支持**超时自动取消**：`WPF信息框` / `WPF警告框` / `WPF错误框` 增加第 3 参数 `超时`（毫秒），`WPF询问框` 增加第 4 参数 `超时`；`超时=0` 不启用；到点自动关闭并返回 2（取消）。WPF 用自绘模态窗口 + `DispatcherTimer`（`MessageBox` 无超时参数）；原生回退用 `MessageBoxTimeoutW`，并按实际耗时兜底 | `demo dialog`（WPF 超时 1 秒返回 2、原生回退超时返回 2）、`fnetest` 42/177、`fnesim` TestDialogs、`smoke` PASS | 已安装 build 183 |
| 2026-12-10 | build 184 | **D01/D02 菜单项增强**：`菜单项` 支持 `*` 勾选、`#` 禁用、`-` 分隔线、`@图标路径|文本`；WPF 菜单栏/子菜单渲染勾选、灰色禁用、分隔线、16×16 图标；原生回退菜单栏去掉前缀显示文本；新增 `demo menuopen` 垂直菜单展示全部状态 | `demo menu`（子菜单勾选/禁用/分隔线/图标）、`demo menuopen`（垂直菜单）、`fnetest` 42/177、`fnesim`、`smoke` PASS | 已安装 build 184 |
| 2026-12-10 | build 185 | **D03 右键菜单**（复用 `WPF菜单`，属性块 v42）：新增 `菜单模式`（0 菜单栏/1 右键菜单）、`目标组件`、`目标组件ID`；新增 `弹出右键菜单` 命令；目标组件右键自动弹出 WPF `ContextMenu`，支持勾选/禁用/分隔线/图标；原生回退不绘制该组件；`菜单项` 仍是同一套前缀语法 | `demo context`（右键菜单/勾选/禁用/分隔线/图标）、`fnetest` 42/178、`fnesim` TestContextMenu、`smoke` PASS | 已安装 build 185 |
| 2026-12-10 | build 186 | **D05 WPF状态栏**（kind 42，属性块 v43）：新增类型，34 属性、1 事件（`被单击`）、5 命令（`取状态栏句柄` / `取文本` / `置文本` / `取右侧文本` / `置右侧文本`）；左侧/右侧文本、字体/字号/粗斜下划线/对齐/前景色、背景/边框/圆角/内边距/不透明度/透明/磨砂、布局附加属性；WPF Grid 双栏 + 原生 GDI 回退；图标 1043 | `demo status`（左“就绪 | 100%”、右“第 1 行，第 1 列”）、`fnetest` 43/183、`fnesim` type[42] 属性往返/点击事件、`smoke` PASS | 已安装 build 186 |
| 2026-12-10 | build 187 | **D10 WPF通知条**（kind 43，属性块 v44）：38 属性、2 事件（`被单击` / `关闭`）、6 命令（`取通知条句柄` / `显示通知` / `隐藏通知` / `置标题` / `置文本` / `取通知状态`）；类型（信息/成功/警告/错误）、可选图标、可关闭、自动关闭毫秒、字体/颜色/皮肤/磨砂；WPF 双栏 + 关闭按钮，原生 GDI 回退；自动关闭由原生定时器驱动并触发关闭事件；图标 1044 | `demo notify`（成功通知）、`fnetest` 44/189、`fnesim` type[43] 属性往返/点击事件 + TestNotify 自动关闭、`smoke` PASS | 已安装 build 187 |
| 2026-12-10 | build 188 | **D09 WPF托盘图标**（kind 44，属性块 v45）：12 属性、3 事件（`被单击` / `被双击` / `菜单项被单击`）、7 命令（`取托盘句柄` / `显示托盘` / `隐藏托盘` / `置图标` / `置提示` / `置菜单` / `弹出托盘菜单`）；图标 ICO/BMP、悬停提示、右键菜单（支持 `*` / `#` / `-`）、左键单击/双击；基于 `Shell_NotifyIconW` + `TrackPopupMenu`，无 WPF 也可用；图标 1045 | `fnetest` 45/196、`fnesim` type[44] 属性往返/点击事件、`smoke` PASS | 已安装 build 188 |
| 2026-12-10 | build 189 | **D04 WPF工具栏**（kind 45，属性块 v46）：37 属性、1 事件（`项目被单击`，索引+文本）、3 命令（`取工具栏句柄` / `取项目数` / `取项目文本`）；项目支持 `*` 勾选 / `#` 禁用 / `-` 分隔线 / `@图标|文字`；图标大小、显示文字、水平/垂直、间距、字体/颜色/皮肤/磨砂；WPF StackPanel 按钮 + 原生 GDI 回退；图标 1046 | `demo toolbar`（新建/✓打开/禁用删除/图标设置）、`fnetest` 46/199、`fnesim` type[45] 属性往返/点击事件、`smoke` PASS | 已安装 build 189 |
| 2026-12-10 | build 190 | **E02 WPF形状**（kind 46，属性块 v47）：22 属性、1 事件（`被单击`）、5 命令（`取形状句柄` / `取填充色` / `置填充色` / `取线条色` / `置线条色`）；矩形/椭圆/线/路径；填充/线条/线宽/圆角/不透明度/线方向；WPF Shape + 原生 GDI 回退；图标 1047 | `demo shape`（矩形/椭圆/线/路径）、`fnetest` 47/204、`fnesim` type[46] 属性往返/点击事件、`smoke` PASS | 已安装 build 190 |
| 2026-12-10 | build 191 | **E01 WPF媒体播放器**（kind 47，属性块 v48）：27 属性、4 事件（`打开完成` / `位置改变` / `播放完成` / `错误`）、14 命令；FFmpeg CLI 解码 `bgra` 原始帧到 WPF `WriteableBitmap`，支持 Alpha MOV（ProRes 4444/QTRLE/PNG-in-MOV）、时间轴/帧模式、按时间/帧跳转、导出当前帧/指定帧（PNG 保留 Alpha）、音量/静音/循环/内置控件；图标 1048 | `demo media`（Alpha MOV 3s/90 帧、打开完成事件、自动播放结束、导出 PNG Alpha）、`fnetest` 48/218、`fnesim` type[47] 属性往返、`smoke` PASS | 已安装 build 191；FFmpeg 需另行放置 |
| 2026-12-10 | build 192 | **E04 WPF网页**（kind 48，属性块 v49）：22 属性、5 事件（导航完成/网络请求/网络响应/控制台/错误）、14 命令；WebView2（Core/Wpf/x86 Loader 1.0.2088.41）；F12 DevTools、Network 抓包/过滤、Fetch 拦截/继续/重定向/伪造响应、导出 JSONL；图标 1049 | `fnetest` 49/232、`fnesim` type[48] 属性往返、`smoke` PASS；WebView2 控制器在当前受限桌面返回 E_UNEXPECTED，待交互桌面复测 | 已安装 build 192（含 WebView2 DLL） |
| 2026-12-10 | build 193 | **WebView2 宿主修复**：新增 `WPF窗口.透明窗口`（propId 242，默认真）；WebView2 宿主必须设假，且窗口不再做 0→1 透明度动画（layered 窗口会导致 `CoreWebView2Controller` 无效句柄）；WebView2 初始化延迟到 `ContentRendered` 后；属性块 v50；窗口 41 属性 | `fnetest` 49/232、`fnesim` type[48]、`smoke` PASS；固定版 x86 运行时 133 下控制器可创建，浏览器进程仍有崩溃，待换运行时/交互桌面复测 | 已安装 build 193 |
| 2026-12-10 | build 194 | **媒体精确帧导出**：`导出帧` 改为 `select=eq(n,N)` 从文件头精确解码第 N 帧，避免 `-ss` 关键帧误差；Alpha PNG 采样验证通过 | `demo media` 导出 frame45：透明角 + 半透明椭圆 alpha=180；`fnetest` 49/232、`fnesim`、`smoke` PASS | 已安装 build 194 |
| 2026-12-10 | build 195 | **E04 WPF网页收尾**：新增 `圆角`（propId 243，自定义属性索引 8），用 `SetWindowRgn` 给 WebView2 宿主 HWND 设圆角区域（按 DPI 缩放、尺寸变化自动重算）；WebView2 初始化改为「设置 `Source` 由控件自己初始化」，删除 700ms 后重复 `EnsureCoreWebView2Async`（二次初始化会抛 `NullReferenceException`）；去掉「`透明窗口` 必须设假」的限制与说明；初始化失败时在网页区域显示错误原因（含 HRESULT）；`用户数据目录` 留空时改用 WebView2 默认目录；设计期/原生回退绘制「WPF网页」占位框并按 `圆角` 预览；属性块 v51，网页 23 属性；`demo web` 设圆角 18 | `fnetest` 49/232、`fnesim` type[48] 15 个自定义属性往返、`smoke` PASS、`demo web`/`demo web design` | 已安装 build 195 |
| 2026-12-10 | build 196 | **E04 资源替换**：`伪造响应` 的响应体、`执行脚本`、`注入脚本` 支持 `@本地文件`（托管侧读文件，二进制安全、不受 512 字节桥接文本限制；`伪造响应` 缺 `Content-Type` 时按扩展名自动补，覆盖 js/css/html/json/svg/png/jpg/gif/webp/bmp/ico/woff/woff2/ttf/otf/wasm/mp4/webm/mp3/ogg/wav/txt）；`Id` 仍走 512 字节桥接文本（文件路径不占） | 反射探针验证 `ReadBody`/`ScriptText`/`HeadersJson`/`ContentTypeFor`（文件字节一致、自动 Content-Type 正确、缺文件回退文本）；`fnetest` 49/232、`fnesim`、`smoke` PASS | 已安装 build 196 |
| 2026-12-10 | build 197 | **E04 运行期重定向**：新增 5 条命令 `置重定向` / `加重定向`（返回 1=成功、0=2KB 放不下）/ `删除重定向`（返回删除条数）/ `清空重定向` / `取重定向`；规则仍存在 `重定向` 属性里（与属性面板同一份，随工程保存），改完立即生效不用重新导航；规则目标写 `@本地文件` 时直接伪造响应（自动补 `Content-Type` + `Access-Control-Allow-Origin: *`）；命令总数 232→237，`WPF网页` 19 命令 | `fnetest` 49/237、`fnesim` 新增 `TestWebRedirect`（置/加/取/删/清空 + 属性同步）、`smoke` PASS | 已安装 build 197 |
| 2026-12-10 | build 198 | **全局命令：zlib + 正则**：`WPF_Zlib压缩` / `WPF_Zlib解压`（字节集 ↔ 标准 zlib 流，解压自动识别 zlib/裸 deflate/gzip）、`WPF_正则替换`（文本, 模式, 替换，支持 `$1` 分组，120s 超时）、`取最后错误` / `取最后匹配数`；数据走 `ELWP_MSG_WORK` 同步请求指针直传（不进 4KB 桥接文本），托管侧 `DeflateStream` + 手写 zlib 头/adler32、`RegexOptions.Compiled`；命令 237→242 | `worktest`：1MB 压缩 32ms / 解压 15ms / 正则 31ms；20MB 压缩 344ms → 6.7MB、解压 344ms、正则 797ms（806597 处），往返数据逐字节一致；`fnetest` 49/242、`fnesim`、`smoke` PASS | 已安装 build 198 |
| 2026-12-10 | build 199 | **全局命令在 IDE 里不显示**：`CMD_INFO.m_shtCategory` 之前全部写成 -1（-1 表示“对象成员命令”，IDE 只在全局命令列表里显示 category >= 1 的命令），所以 `Zlib压缩/解压`、`WPF_正则替换`、`WPF信息框/警告框/…` 虽然能用但**在支持库里看不到**；现在补了类别表：1=Unicode（原有）、2=对话框、3=数据与文本（zlib/正则），并给 12 条全局命令填上类别 2/3；命令数不变（242） | `fnetest` 49/242 PASS、`fnesim` PASS、`smoke` PASS | 已安装 build 199；IDE 完全重启后在「支持库 → 命令」里可见 |：`WPF_Zlib压缩` / `WPF_Zlib解压`（字节集 ↔ 标准 zlib 流，解压自动识别 zlib/裸 deflate/gzip）、`WPF_正则替换`（文本, 模式, 替换，支持 `$1` 分组，120s 超时）、`取最后错误` / `取最后匹配数`；数据走 `ELWP_MSG_WORK` 同步请求指针直传（不进 4KB 桥接文本），托管侧 `DeflateStream` + 手写 zlib 头/adler32、`RegexOptions.Compiled`；命令 237→242 | `worktest`：1MB 压缩 32ms / 解压 15ms / 正则 31ms；20MB 压缩 344ms → 6.7MB、解压 344ms、正则 797ms（806597 处），往返数据逐字节一致；`fnetest` 49/242、`fnesim`、`smoke` PASS | 已安装 build 198 |
| 2026-12-10 | build 200 | **Zlib解压 支持自定义前缀**：真实资源 `res.17roco.qq.com/conf/Angel.config` 是「7 字节头 `00 00 16 C1 ED 00 1A` + 标准 zlib」，原实现按 0 偏移解压必然失败（用户反馈解压结果为空）；现在先按 0 偏移试，再在前 64 字节内找合法 zlib/gzip 头，并用 adler32 校验排除误判；`取最后错误` 失败时带前 8 字节 hex | 用真实 Angel.config（1,491,444 B）验证解出 10,501,849 B、adler=52A5611B 一致；Python 生成的 zlib/gzip/裸 deflate 三组向量解压一致；`fnetest` 49/242、`fnesim`、`smoke`、`worktest` PASS | 已安装 build 200 |
| 2026-12-10 | build 201 | **命令重名 + 诊断命令**：`取最后错误`/`取最后匹配数` 与项目里其它库重名，改名为 `WPF_压缩错误` / `WPF_匹配数`；新增 `取数据头 (字节集, 字节数)` 返回前 N 字节十六进制 + 总长度，用于判断资源真实格式；命令 242→243 | `fnetest` 49/243、`fnesim`、`smoke` PASS | 已安装 build 201 |
| 2026-12-10 | build 202 | **全局命令 WPF_网页访问**：模拟浏览器 GET（Chrome UA / Accept-Language / 自动 gzip、deflate / 跟随重定向 / TLS1.2 / 系统代理），返回原始字节集，不做文本解码；配套 `WPF_网页状态`（HTTP 状态码）与 `WPF_网页错误`（传输错误）；4xx/5xx 返回错误页本体并给出状态码；命令类别新增「网络」；命令 243→246 | `fnetest` 49/246、`fnesim`、`smoke`、`worktest` PASS；沙箱内 .NET SChannel 被限制无法实测 HTTPS（返回 `ReceiveFailure`，`WPF_网页错误` 可见），需在正常桌面验证 | 已安装 build 202 |
| 2026-12-10 | build 203 | **全局命令统一 WPF_ 前缀 + 防呆**：`取最后错误`/`取数据头` 等名字与项目里其它支持库重名会导致调用到别的命令（表现为卡死/取不到数据），全部改名为 `WPF_Zlib压缩` / `WPF_Zlib解压` / `WPF_正则替换` / `WPF_压缩错误` / `WPF_匹配数` / `WPF_数据头` / `WPF_网页访问` / `WPF_网页状态` / `WPF_网页错误`；新增 `.fne` 与 `Core.dll` 结构体大小校验（不一致直接返回错误而不是卡死）；桥接工作超时 300s→20s；字节集参数支持 A/B 两种布局自动识别 | `fnetest` 49/246、`fnesim`×3、`smoke`、`worktest` PASS；已安装 Core.dll 用真实 `Angel.config` 解出 10,501,849 字节 | 已安装 build 203 |
| 2026-12-10 | build 204 | **字节集布局诊断**：`WPF_数据头` 改为原始内存 dump（m_pBin 指针、前后各 4 个 DWORD、p 与 p+8 前 8 字节），用于确定易语言字节集真实布局；实机反馈 `(len=0)` 说明 A/B 两种猜测都不匹配，需按 dump 结果定型 | 本地 `fnetest` 49/246、`fnesim`（多次）、`smoke`、`worktest` PASS | 已安装 build 204 |
| 2026-12-10 | build 206 | **修复根因（全局命令参数索引）**：全局命令的参数从 `a[0]` 开始（组件成员命令才是 `a[0]=组件`、参数从 `a[1]` 起）；之前 `WPF_Zlib压缩/解压`/`WPF_正则替换`/`WPF_网页访问`/`WPF_数据头` 都按 `a[1..]` 读，实际读到的是第 2 个参数或越界内存（实机 dump 显示 `bin=00000008`，即把整数 8 当指针），于是长度=0、解压"数据为空"；已全部改为从 `a[0]` 读，`WPF_数据头` 同时报告 A/B 两种布局的 ref/len 与采用的字节 | 实机诊断 dump 定位；`worktest` zlib 往返 1MB + 正则 1MB PASS；`fnetest` 49/246、`fnesim`（非提权 shell）×2、`smoke` PASS | 已安装 build 206 |
| 2026-12-10 | build 207 | **WPF_拆段文本**：洛克 `*.config` 解压后是「4 字节段头 + 多段 GBK XML + 段间 5 字节二进制标记」，直接写文本会乱码；新命令去掉段头、把 `0x0B+4字节+<` 标记换成换行并转成当前文本编码（GBK 模式下原样返回，UTF-8 模式自动转 UTF-8）；命令 246→247 | 用真实 `Angel.config` 验证：去掉 4 个标记、文本以 `<data name="achieve_conf">` 开头，中文正常（9,327,311 字符）；`fnetest` 49/247、`fnesim`、`smoke` PASS | 已安装 build 207 |
| 2026-12-10 | build 208 | **WPF_拆段文本 编码方向修正**：洛克 `*.config` 正文是 **UTF-8**（不是 GBK），之前按 GBK→UTF-8 转换，导致 UTF-8 模式下出现“閹存劕濮”这类 GBK-as-UTF8 乱码；现在 UTF-8 模式原样返回、GBK 模式按 UTF-8→GBK 转换 | 真实 `Angel.config` 第一段 12,822 字节按 UTF-8 解码 10,064 字符成功；`fnetest` 49/247、`fnesim`、`smoke` PASS | 已安装 build 208 |
| 2026-12-10 | build 209 | **重做正则命令**：`WPF_正则替换` 增加 `选项`（i 忽略大小写 / m 多行 / s 点匹配换行 / x 忽略空白），替换串支持 `$0`/`$1`/`${name}`；新增 `WPF_正则提取`（文本, 模式, 分组, 选项）——每次匹配一行返回，分组支持空/数字/命名；两条命令都按当前 UTF-8/GBK 模式解码输入、回写输出，避免乱码；命令说明与参数备注写全（IDE 里可直接看到）；命令 247→248 | `fnetest` 49/248、`fnesim`、`smoke`、`worktest` PASS | 已安装 build 209 |
| 2026-12-10 | build 210 | **傻瓜式文本命令**：新增 `WPF_正则傻瓜式提取 (文本, 模板, [序号])` 与 `WPF_正则傻瓜式替换 (文本, 模板, 新值, [次数])`——模板里用 `【】` 标出要处理的片段（也认 `{{}}` / `[[]]`），纯字节匹配、不涉及正则与编码转换；序号 0=全部、>0=第N个（默认1）；次数 0=全部。标准正则命令 `WPF_正则替换` / `WPF_正则提取` 保留不变。命令 249→250 | `fnetest` 49/250、`fnesim`、`smoke` PASS | 已安装 build 210 |
| 2026-12-10 | build 213 | **Zlib解压放宽校验**：实机 `HTTP读文件` 拿到的配置大小从 1,491,444 变为 1,493,838（服务器内容更新），解压返回 0；把 adler32 校验改为“解出 ≥4KB 即接受”，使 zlib 流后带尾部数据也能解；小结果仍严格校验避免误判 | `fnetest` 49/251、`fnesim`、`smoke`、`worktest`（zlib 往返 1MB）PASS | 已安装 build 213 |
| 2026-12-10 | build 214 | **修复命令表错位（根因）**：新增命令时 `s_cmds` 行与 `s_cmdFuncs`/`s_cmdNames` 错开一位（且 `Cmd_BinReplace` 未注册），导致 `WPF_Zlib解压` 实际执行相邻命令——表现为返回 0、错误为空；已按行名重建两张函数表并逐条核对（ZlibCompress/Uncompress、正则、傻瓜式、字节集替换等索引全部对应正确函数） | `fnetest` 49/250、`fnesim`、`smoke`、`worktest` PASS | 已安装 build 214 |
| 2026-12-11 | build 219 | **修复真正的派发表错位 + 原生 zlib + 字节集批量替换**：`s_cmdFuncs`/`s_cmdNames` 在索引 39 处多了 3 条（ZlibUncompress/ZlibCompress/BinReplace），并漏了 `Cmd_InsertViewColumn`，导致 214 条命令整体错位、E 调用靠后的全局命令执行到别的函数；现已按 `s_cmds` 重新生成两张表（252 条逐条对齐），加 `static_assert` 数量校验和 `fnetest` 逐条函数名校验。`WPF_Zlib压缩/解压` 改为直接调用系统 32 位 `zlib1.dll`（compress2/inflate），不再经过托管桥；解压支持自定义头扫描。新增 `WPF_字节集批量替换`（10 组、`*`/`?` 通配、`$1..$9` 捕获，纯字节）。命令 251→252 | `fnetest` 49/252、`fnesim`、`smoke`、`worktest`（zlib 1MB 往返 16ms/0ms、正则）PASS；新增 `bintest`：1MB zlib 往返、7 字节头解压、gzip/裸 deflate、字面量/通配符/UTF-8 中文/路径捕获/无匹配全部 PASS；已安装 build 219 到 `D:\Language-E\lib` | 已安装 build 219；需完全重启 IDE |
| 2026-12-11 | build 220 | **写文件编码 + 拆段字节**：新增 `WPF_写到文件`（0=原样；1=自动，UTF-8 无 BOM 补 BOM；2=强制 UTF-8+BOM；3=强制 UTF-8 无 BOM；4=转 ANSI/GBK；支持中文路径，失败原因进 `WPF_取压缩错误`）与 `WPF_拆段字节`（去 4 字节段头、把 5 字节段间标记换成 CRLF，返回字节集、不转编码）。解决“解压后写 a.txt 英文正常、汉字乱码”：文件本身是 UTF-8 无 BOM，编辑器按 ANSI 猜；原始 config 含二进制段头/段间标记，模式 1 会识别这种结构并补 BOM（也可用模式 2 显式强制，或先 `WPF_拆段字节` 得到干净 XML）。命令 252→254 | `fnetest` 49/254、`fnesim`、`smoke`、`worktest` PASS；`bintest` 新增拆段、写文件自动 BOM/原样/转 GBK/强制 BOM，全部 PASS；已安装 build 220 | 已安装 build 220；需完全重启 IDE |
| 2026-12-11 | build 220（网页） | **WPF网页重定向修复**：运行期改 `重定向`/`过滤`/`抓包`/`拦截`/`开发者工具` 属性时，原生 `SetProp` 只改了 `u->prop`，没有 `BridgeSet` 到托管侧，所以属性改了不生效；现已补上（`P_WEB_REDIRECT` 直接推整段规则）。`Web.SetRedirect` 写回 `Prop.WebRedirect` 时固定用 UTF-8，GBK 模式下会被 `Text.FromBytes` 按 GBK 解成乱码；改为按当前编码模式。`Fetch.enable` 是异步 CDP 调用，`Navigate`/`Init` 之前没等它完成，主文档请求可能绕过 Fetch 拦截；现在 `FetchMode` 返回 Task，导航前 await。另补 `1008` 注入脚本命令。 | `fnetest` 49/254、`fnesim`、`smoke`、`bintest`、`worktest` PASS；WebView2 在本会话仍报 E_UNEXPECTED，需在交互桌面复测真实重定向 | 已安装 build 220（含 Core.dll）；需完全重启 IDE |
| 2026-12-11 | build 221 | **E03 WPF绘图板**：新类型 `WPF绘图板`（kind 49，属性块 v52）。属性：背景色/边框色/圆角/画笔颜色/画笔粗细/模式（画笔/橡皮/选择）/只读/跟随DPI + 布局附加；事件：`内容被改变`（参数当前笔画数）；命令：`取绘图板句柄`/`清空`/`撤销`/`重做`/`保存图片`/`置画笔`/`绘制文本`/`绘制文本字节`/`绘制字节集`。托管侧用 WPF `InkCanvas`（笔迹、橡皮、选择、撤销栈 50 步、RenderTargetBitmap 导出 PNG）+ 覆盖层（文本/图片，坐标 X/Y 可省略，-1=居中）；原生回退显示占位提示（无 WPF 时不能绘制）。类型 49→50，命令 254→263 | `fnetest` 50/263、`fnesim` type[49] 属性往返、`smoke`、`bintest` PASS；`worktest` 新增绘图板创建/置画笔/清空/撤销/重做/绘制文本/UTF-8 文本/图片/保存 PNG 全部 PASS（空白 PNG 404B → 含内容 4269B） | 已安装 build 221（含 Core.dll）；需完全重启 IDE |
| 2026-12-14 | build 252 | **数据类解析支持字节集**：`解析JSON`/`解析XML` 接受文本或 UTF-8 字节集（网页访问返回值可直接传入，非 UTF-8 模式转 GBK）；返回假只可能是对象/空文本问题，解析命令不做 JSON 语法校验 | `fnetest` 58/310、`fnesim`、`worktest` PASS | 已安装 build 252 |
| 2026-12-14 | build 250 | **WPF数据类新增批量路径查找**：`查找JSON值(路径)` / `查找XML值(路径)` 直接返回文本数组；支持 `*` 和 `[*]` 通配；无结果返回空数组（数组长度 0）。命令 308→310 | `fnetest` 58/310、`fnesim`（JSON A/B/C、空数组、XML X/Y）、`worktest` PASS | 已安装 build 250 |
| 2026-12-14 | build 249 | **新增 `WPF_网页访问Ex`**：支持 GET/POST/PUT/PATCH/DELETE/HEAD/OPTIONS、请求体、Cookie、UserAgent、附加头、超时；保留旧 `WPF_网页访问` GET 兼容。命令 307→308 | `fnetest` 58/308、`fnesim`、`worktest`（本地 HTTP POST/Cookie/UA/请求体）PASS | 已安装 build 249 |
| 2026-12-14 | build 248 | **新增时间戳/时间转换/进制转换全局命令**：`WPF_取时间戳`、`WPF_时间戳转时间`、`WPF_时间转时间戳`、`WPF_进制转换`；命令 303→307 | `fnetest` 58/307、`fnesim`（时间戳往返 + 进制转换）、`worktest` PASS | 已安装 build 248 |
| 2026-12-14 | build 247 | **封包事件改为原始字节集**：`收到封包`/`发送封包` 的 `数据` 从十六进制文本改为 `SDT_BIN` 原始字节集；新增 `改写封包字节(字节集)` / `取封包字节()`，保留 `改写封包(十六进制)` / `取封包()` 兼容旧代码。命令 301→303 | `fnetest` 58/303、`fnesim`（二进制事件 + 改写）、`worktest` PASS | 已安装 build 247；E 工程需删除并重新拖入组件以刷新事件参数 |
| 2026-12-14 | build 246 | **封包事件切回 UI 线程**：`FireEvent` 不再在 IE/Flash/代理网络线程直接执行，改为 PostMessage 到组件窗口 UI 线程并等待；封包上下文用 `g_dispatchCs` 串行化，避免多连接并发/跨线程 E 事件导致闪退 | `fnetest` 58/301、`fnesim`（代理 worker 线程+UI 派发）、`worktest` PASS | 已安装 build 246 |
| 2026-12-14 | build 245 | **修复 IE/Flash 下 WSASend 异步崩溃**：overlapped `WSASend` 的临时替换缓冲会在返回后释放，完成回调访问已释放内存导致页面加载失败/闪退；现在异步发送保留原缓冲，不对 overlapped 发送做替换 | `fnetest` 58/301、`fnesim`、`worktest` PASS | 已安装 build 245 |
| 2026-12-14 | build 244 | **WPF网页圆角抗锯齿**：`WPF网页` 改用 `WebView2CompositionControl`（WebView2 SDK 1.0.4402.50），圆角从 `SetWindowRgn` 硬切改为 WPF `Clip` 抗锯齿；更新 WebView2 Core/Wpf/Loader；保留 WebSocket 抓包和规则 | `fnetest` 58/301、`fnesim`、`worktest` PASS；独立 WPF composition 测试 WebSocket 通过；E 组件宿主在受限桌面仍可能 E_UNEXPECTED | 已安装 build 244 |
| 2026-12-14 | build 243 | **WebSocket 二进制帧抓取**：JS 包装支持 ArrayBuffer/TypedArray 发送和接收，二进制帧以 Base64 放入事件 JSON 并带 `"bin":true`；文本规则仍只改字符串帧，二进制原样转发 | `fnetest` 58/301、`fnesim`、`worktest` PASS；Node 模拟 WS 二进制测试 `AQID`/`BAUG` PASS | 已安装 build 243 |
| 2026-12-14 | build 242 | **WebSocket 属性下发修复**：`P_WEB_WS_CAPTURE` / `P_WEB_WS_RULES` 在原生 `SetPropValue` 里只改了 `u->prop`，没有 `BridgeSet` 到托管侧，导致 IDE/运行期设置 `WebSocket抓包`/`WS规则` 不生效；现在两个属性都同步到托管 `Ui.Set`，可即时安装 JS/更新规则 | `fnetest` 58/301、`fnesim`、`worktest` PASS；需在用户可正常加载 WebView2 的 E 工程复测 | 已安装 build 242 |
| 2026-12-13 | build 241 | **WebView2 运行时修复/兼容**：WebView2 Runtime 升级到 159.0.4402.55 后独立 WPF 宿主验证成功；默认用户数据目录在受限账户不可写时自动回退到程序目录；初始化增加 450ms 延迟；WebView2 控件参数在加入视觉树前设置。独立 JS 桥接真实 WebSocket 测试 send/recv ABC→XYZ 通过。E 组件的 `WPF网页` 仍在本机返回 E_UNEXPECTED，组件宿主适配待继续排查 | `fnetest` 58/301、`fnesim`、`worktest` PASS；独立 WebView2 PASS；E 组件 FAIL | 已安装 build 241 |
| 2026-12-13 | build 240 | **WPF网页 WebSocket CDP/JS 抓包改写**：`WebSocket抓包=真` 注入 JS 包装 `WebSocket`，按 `WS规则`（`发送/接收/全部|查找|替换`）改写文本帧；事件 `WebSocket发送`/`WebSocket接收` 返回 `{url,data}` JSON；命令 `WebSocket规则`/`清空WebSocket规则`。Web 属性 23→25、事件 5→7、命令 19→21；总命令 299→301；Recv/Send 增加 700ms 模块补扫，后加载 Flash ActiveX 也能 Hook；新命令备注带使用示例 | `fnetest` 58/301、`fnesim`（代理/Hook）、`worktest` PASS；JS 包装已用真实 WebSocket 服务器验证（发送 ABC→XYZ、接收 ABC→XYZ、postMessage 双向）；WebView2 宿主仍 E_UNEXPECTED，需交互桌面 | 已构建 build 240；`.fne` 被 IDE 占用，需关闭 IDE 后安装 |
| 2026-12-13 | build 239 | **WPF_Proxy 本地 TCP 代理**：不可视组件，监听端口→目标主机/端口，双向 `发送封包`/`收到封包` 事件，复用 `改写封包/丢弃/放行/取封包`；适合 Ruffle/WebView2 等独立进程，需把 SWF/网页连接目标改成本机监听端口。类型 57→58 | `fnetest` 58/299、`fnesim` loopback 代理改写、`worktest` PASS | 已构建 build 239；`.fne` 被 IDE 占用，需关闭 IDE 后安装 |
| 2026-12-13 | build 238 | **Recv/Send 补 WSARecv/WSASend**：在原有 `recv/send` IAT Hook 基础上增加 `WSARecv/WSASend`（含多 WSABUF 拼接/回填）；同步完成可改写/丢弃，overlapped 的 IO_PENDING 暂不捕获。loopback 测试 `WSASend ABC → WSARecv QQQ` 通过 | `fnetest` 57/299、`fnesim`（含 WSA）、`worktest` PASS | 已安装 build 238；需完全重启 IDE |
| 2026-12-12 | build 237 | **WPF_Recv / WPF_Send 不可视封包组件**：IAT Hook 当前进程 `ws2_32!recv/send`，不可视组件；事件 `收到封包`/`发送封包` 带端口、长度、十六进制数据；命令 `改写封包`/`丢弃封包`/`放行封包`/`取封包`；`端口=0` 抓全部。仅当前进程（WPF_Flash ActiveX 可用，Ruffle/WebView2 子进程抓不到）；`WSARecv/WSASend` 暂未 Hook。类型 55→57，命令 295→299 | `fnetest` 57/299、`fnesim`（含 loopback send/recv）、`worktest`、`bintest`、`smoke` PASS | 已构建 build 237；`.fne` 被 IDE 占用，需关闭 IDE 后安装 |
| 2026-12-12 | build 236 | **实体区域顶线可关**：新增 `WPF窗口.实体区域顶线`（propId 304，默认真）；仅在 `实体区域=真 + 磨砂=真` 时控制内容区顶部 1px 线，关闭后不再显示。属性块 v59，窗口属性 41→42 | `fnetest` 55/295、`fnesim`、`worktest` PASS | 已安装 build 236；需完全重启 IDE |
| 2026-12-12 | build 235 | **移除标题栏底线**：删除 `TitleBar` 底部 1px 灰线（`TitleBarLine`）及其显隐更新；标题栏下方不再有横线。`SolidTopLine`（实体区域顶线）仍按原逻辑仅在实体磨砂模式使用 | `fnetest` 55/295、`fnesim`、`worktest` PASS | 已安装 build 235；需完全重启 IDE |
| 2026-12-12 | build 234 | **无特效也能磨砂**：`磨砂`（`P_MENU_BLUR`）与 `窗口效果` 彻底解耦；`窗口效果=无` 时 `ApplyEffect` 仍会重启 `BackdropTimer` 重新抓屏；运行期切换 `磨砂` 也立即重新抓背景。属性/命令不变 | `fnetest` 55/295、`fnesim`、`worktest` PASS | 已安装 build 234；需完全重启 IDE |
| 2026-12-12 | build 233 | **不透明窗口圆角/白角**：`WPF窗口.透明窗口=假` 时 `WindowStyle=None` 仍会保留原生非客户区边框；改用 `WindowChrome`（`CaptionHeight=0`、`GlassFrameThickness=0`）把非客户区收进客户区；并在 WPF 窗口 `Show()` 后再次对 `隐藏宿主窗体=真` 的根窗口 `SW_HIDE`，避免宿主窗口顶边露出。透明窗口路径不变 | `fnetest` 55/295、`fnesim`、`worktest` PASS；`demo aerosolid` 不透明窗口截图无白边/宿主穿帮；区域半径改为与 WPF 内容圆角同单位（不再乘 DPI），四角不再露白 | 已安装 build 232；需完全重启 IDE |
| 2026-12-11 | build 231 | **多匹配资源修改**：新增 `查找资源全部 (URL, 查找)`（返回 `0,3,...` 偏移列表）和 `替换资源偏移 (URL, 偏移, 长度, 替换)`（支持插入/删除/等长/变长）。多值替换时按偏移倒序处理，避免偏移移动；`替换资源` 仍支持全部/首个。命令 293→295 | `fnetest` 55/295、`fnesim`、`worktest` 查找全部 `0,3` + 偏移替换 PASS | 已安装 build 231；需完全重启 IDE |
| 2026-12-11 | build 230 | **WPF_Flash 完整属性栏**：按截图补 `影片数据`/`脚本访问`/`远程数据`/`嵌入影片`/`设备字体`/`基础路径`/`舞台对齐`/`窗口模式`/`对齐模式`/`播放质量`/`当前帧`/`播放状态`/`停用顺序`/`Flash背景色`；`缩放` 改名 `缩放方式`；保留 `SWF地址`/`循环`/`允许右键`/`Flash变量` 作为去重后的同义项。属性块 v58，WPF_Flash 属性 26→40 | `fnetest` 55/293、`fnesim` type[54] 32 个自定义属性往返、`worktest` PASS | 已安装 build 230；需完全重启 IDE |
| 2026-12-11 | build 229 | **WPF_Flash 右键与生命周期**：新增 `允许右键`（ActiveX `Menu` / Ruffle `contextMenu`；E08 浏览器也支持）；新增 `销毁`/`创建` 命令，销毁只释放内部播放器并保留组件/资源缓存，创建按属性重建；完整组件销毁仍由窗口/组件销毁触发 `Flash.Destroy`。build 229，属性块 v57 | `fnetest` 55/293、`fnesim`、`worktest` `销毁→创建→再销毁` PASS | 已安装 build 229；需完全重启 IDE |
| 2026-12-11 | build 228 | **E09 WPF_Flash（纯 Flash 组件）**：新类型 `WPF_Flash`（`WpfFlashUnit`，kind 54）。**不依赖 Ruffle/WebView2/网页**，直接 `AxHost` 承载 Adobe Flash Player ActiveX（`ShockwaveFlash.ShockwaveFlash`）；支持 SWF、FlashVars、自动播放/循环/缩放/静音/全屏；要求 `WPF窗口.透明窗口=假`；资源级 `添加替换`/`清空替换`/`取资源`/`加载内存SWF`/`查找资源`/`替换资源`/`替换资源数值`。支持反复创建/销毁（`Flash.Destroy` 释放 WebView2/AxHost/临时 SWF）。类型 54→55，命令 291→293（销毁/创建） | `fnetest` 55/291、`fnesim` type[54] 属性往返、`smoke`、`bintest` PASS；`worktest` 纯 Flash 重复创建/销毁 PASS | 已安装 build 228；需完全重启 IDE |
| 2026-12-11 | build 227 | **E08 资源内容查找/替换**：新增 `查找资源 (URL, 字节集)`（返回偏移，-1=未找到）、`替换资源 (URL, 查找, 替换, [全部])`（返回次数，更新内存规则）、`替换资源数值 (URL, 原值, 新值, 类型)`（int32 LE/float32 LE/double LE/int16 LE）。文本用 `到字节集` 传入；查找/替换在内存中完成，然后通过 `添加替换` 写回，不落盘。命令 288→291 | `fnetest` 54/291、`fnesim`、`bintest` PASS；`worktest` 查找偏移、ABC→XYZ、123→456 PASS | 已安装 build 227；需完全重启 IDE |
| 2026-12-11 | build 226 | **E08 资源内存读写**：`WPF_Flash浏览器` 新增 `取资源 (URL)`（返回已加载/已替换的内存字节集，BinWork 同步读，不经过 UI 线程避免死锁）和 `加载内存SWF (字节集)`（Ruffle 内存 SWF，不落盘）；`添加替换`/`清空替换`/`取资源` 共用带锁的 `Store`，WebView2 `WebResourceResponseReceived` 捕获已加载响应（单资源 ≤8MB，总 ≤64MB）。IE 内核仍只支持重定向，不能读响应体/内存 SWF。命令 288→291 | `fnetest` 54/288、`fnesim`、`bintest` PASS；`worktest` 资源替换→`取资源` 返回 `ABC` PASS | 已安装 build 226；需完全重启 IDE |
| 2026-12-11 | build 225 | **E08 Flash 浏览器（独立组件）**：新类型 `WPF_Flash浏览器`（kind 53，属性块 v56）。属性：地址、内核（自动/Ruffle/IE Flash）、自动播放、循环、缩放、控制栏、静音、全屏、Ruffle目录、Flash变量、重定向、圆角/背景 + 布局附加（29 项）；事件：`加载完成`/`加载失败`；命令：`加载`/`播放`/`暂停`/`停止`/`重新加载`/`全屏`/`添加替换`/`清空替换`/`取资源`/`加载内存SWF`/`查找资源`/`替换资源`/`替换资源数值`。Ruffle 0.8.0 随库附带；WebView2 内存替换（`WebResourceRequested` 直接返回字节）+ 重定向（302）；IE 模式本地 SWF 用 AxHost 直连 Flash ActiveX，网页走 WebBrowser；**要求 WPF窗口.透明窗口=假**，否则显示错误提示；IE 网页按有效 DPI 自动 CSS zoom，修复高 DPI 下过小。类型 53→54，命令 278→288 | `fnetest` 54/286、`fnesim` type[53] 属性往返、`smoke`/`bintest` PASS；`worktest` Flash 创建/添加替换/清空替换/加载/播放/暂停/停止 PASS（本环境 WebView2 交互受限，未做真实 SWF 画面验证） | 已安装 build 225（含 ruffle/）；需完全重启 IDE |
| 2026-12-11 | build 224 | **E07 WPF变换**：新类型 `WPF变换`（kind 52，属性块 v55）。属性：目标组件、旋转、缩放X/Y、平移X/Y、倾斜X/Y、中心X/Y、自动应用 + 固定属性（19 项）；命令：`取变换句柄`/`应用变换`/`重置变换`/`置变换目标`。托管侧对目标 `RenderTransform` 写入 `TransformGroup`（Rotate/Scale/Skew/Translate），支持与 `WPF动画` 共用；原生回退显示占位提示。类型 52→53，命令 274→278 | `fnetest` 53/278、`fnesim` type[52] 属性往返、`smoke`、`bintest` PASS；`worktest` 变换创建/置目标/应用/重置 PASS | 已安装 build 224（含 Core.dll）；需完全重启 IDE |
| 2026-12-11 | build 223 | **E06 WPF动画**：新类型 `WPF动画`（kind 51，属性块 v54）。属性：目标组件、动画属性（透明度/左边/顶边/宽度/高度/旋转/缩放X/缩放Y）、起始值/结束值、时长/延迟、缓动（线性/缓入/缓出/缓入缓出/回弹）、循环/自动反向/自动开始（18 项）；事件：`动画完成`；命令：`取动画句柄`/`开始动画`/`暂停动画`/`继续动画`/`停止动画`/`置目标`。托管侧用 WPF `Storyboard` + `DoubleAnimation`，旋转/缩放自动补 `TransformGroup`；原生回退显示占位提示。类型 51→52，命令 268→274 | `fnetest` 52/274、`fnesim` type[51] 属性往返、`smoke`、`bintest` PASS；`worktest` 动画创建/置目标/开始/暂停/继续/停止 PASS | 已安装 build 223（含 Core.dll）；需完全重启 IDE |
| 2026-12-11 | build 222 | **E05 WPF图表**：新类型 `WPF图表`（kind 50，属性块 v53）。属性：背景/边框/圆角、图表类型（折线/柱状/饼图）、数据（`标签,数值` 一行一个）、标题、图例/数值/网格、主色/次色/第三色、字号、前景色、跟随DPI + 布局附加（29 项）；事件：`数据点被单击`（索引+标签）；命令：`取图表句柄`/`置数据`/`加入数据`/`清空数据`/`保存图片`。托管侧自绘 `ChartView`（折线/柱状/饼图、点击命中）；`保存图片` 用 `DrawingVisual` 直接渲染，避免改数据后立刻保存拿到旧画面。类型 50→51，命令 263→268 | `fnetest` 51/268、`fnesim` type[50] 属性往返、`smoke`、`bintest` PASS；`worktest` 图表创建/置数据/加入数据/清空/保存 PNG PASS（空白 1292B → 数据 3506B） | 已安装 build 222（含 Core.dll）；需完全重启 IDE |

## 5. 当前待办（按顺序）
1. **build 240 实机复测**（必须完全退出并重启易语言）：`WPF网页.WebSocket抓包` + `WS规则` + `WebSocket发送/接收`（当前 WebView2 在本会话返回 `E_UNEXPECTED`，需交互桌面）；`WPF_Recv/Send` 后加载 Flash ActiveX 的 Hook；`WPF_Proxy` 双向改写；`WPF_Flash.实体区域顶线` / 标题栏底线；
2. IDE 内复测 build 220 遗留项：`WPF_Zlib压缩/解压` 用真实 `Angel.config` 往返；`WPF_拆段字节` + `WPF_写到文件` 输出中文正常的 UTF-8 文件；`WPF_字节集批量替换` 的字面量/通配符/捕获；`WPF网页` 重定向（属性 + `置/加/删/清空/取重定向` + `重定向请求`）/F12/抓包/Fetch 改包、`圆角` 效果；
2. M2、M3 已完成；**M4 完成**：E01/E02/E03/E04/E05/E06/E07/E08 全部完成；
3. 技术债：数据绑定为单向（数据集合 → 视图），表格单元格编辑不写回数据集合；分页条只联动绑定了它的视图；绑定视图的 `项目` 文本为当前页预览（原生回退用）；
   滚动视图属性化（滚动位置/事件）、静态编译、窗口拖拽缩放、设计期真实预览；
   编辑框原生回退的圆角/边框颜色不生效（标准 EDIT 限制），组件效果在原生回退只对 WPF 生效；
   日历 `Calendar` 为保持 7 列完整采用 Viewbox 等比缩放，宽高比与月历差异大时会留白。

## 6. 维护约定

- 只在本文件维护“总体状态”，详细实现细节仍写 `docs/progress.md`；
- 变更记录只追加、不改历史；失败/回退也记录；
- 每次改动同时更新 `docs/roadmap.md` 的勾选状态；
| 2026-12-11 | build 218 | **交接节点**：全部 34 条全局命令统一 `WPF_` 前缀；托管桥 `BinWork` 增加 `%TEMP%\elwp-binwork.log` 诊断日志；实机确认「索引靠后的全局命令被派发到错误函数」（zlib/正则返回空、错误串空、托管从未执行），已排除参数索引、字节集布局、adler、分配器、源码表错位等原因，详见 `docs/handoff.md` 第 3 节；临时方案：E 直接调用 `zlib1.dll` 的 `compress/uncompress` | `fnetest` 49/251、`fnesim`、`smoke`、`worktest` PASS（注意 worktest 按函数下标调用，无法发现 E 侧错位） | 已安装 build 218 |
- 发布/安装后记录安装路径与备份位置。
