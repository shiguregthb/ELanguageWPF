# 架构设计（build 149，从零重写）

## 1. 目标

让易语言程序以组件方式使用 WPF：工具箱拖出 `WPF窗口` / `WPF容器` / `WPF按钮` / `WPF菜单`，属性面板改属性，事件里写易语言代码，运行时由 WPF 渲染。

这一版的第一原则是**先保证组件库能被 IDE 正常使用**：原生层可以在没有 CLR、没有 `Core.dll`、WPF 初始化失败的情况下独立完成创建、设计期绘制、属性读写、事件和运行；WPF 只是叠加在上面的渲染层。

## 2. 分层

```
易语言 IDE / 运行时
   │  ITF_* / 成员命令 / NRS_EVENT_NOTIFY2
   ▼
ELanguageWPF.fne（原生，C++ / MSVC x86）
   │  BridgeCommand*（PostMessage，异步，不等待）
   ▼
ELanguageWPF.Core.dll（C# / .NET Framework 4.8 x86）
   │  WPF Window / Canvas 元素
   ▼
DWM
```

- 设计期：原生 `.fne` 用 GDI 自绘占位框，**完全不加载 CLR**；
- 运行期：先创建原生占位窗口；若 `Core.dll` 可用且 WPF 启动成功，再由 WPF 画真实界面；
- WPF 失败/缺失：保留原生回退界面，组件仍然可用（不会白屏、不会把宿主窗体藏没）。

## 3. 原生组件协议

支持库是导出 `GetNewInf` 的 32 位 DLL，返回 `LIB_INFO`：

- 9 个 `LDT_WIN_UNIT` 数据类型（窗口 / 容器 / 按钮 / 菜单 / 网格 / 堆叠 / 停靠 / 换行 / 画布），各自的 `m_pfnGetInterface` 提供 `ITF_CREATE_UNIT`、`ITF_NOTIFY_PROPERTY_CHANGED`、`ITF_GET_PROPERTY_DATA`、`ITF_GET_ALL_PROPERTY_DATA`、`ITF_PROPERTY_UPDATE_UI`、`ITF_IS_NEED_THIS_KEY`、`ITF_GET_NOTIFY_RECEIVER`；
- `ITF_CREATE_UNIT` 创建真正的子窗口，再用 `NAS_CREATE_CWND_OBJECT_FROM_HWND` 取得易系统 `CWnd*` 作为 `HUNIT` 返回；
- 所有回调按 `HUNIT` 反查组件；成员命令按 `pArgInf[0]` 的 formID/unitID 反查；
- 事件通过 `NRS_EVENT_NOTIFY2` 抛回运行时。

关键约定（旧版踩过的坑，本版在代码里固定下来）：

| 约定 | 原因 |
| --- | --- |
| 不使用 `GWLP_USERDATA` 存组件指针 | 设计器/运行时会占用该槽位 |
| `HUNIT` 必须是 `NAS_CREATE_CWND_OBJECT_FROM_HWND` 返回的系统 `CWnd*` | IDE 把它当 `CWnd*` 使用 |
| 属性回调索引是“自定义属性”的 0 基索引 | 固定 8 项由系统处理；误当整表索引会让改颜色变成改坐标 |
| `ITF_NOTIFY_PROPERTY_CHANGED` 始终返回假 | 返回真会被 IDE 理解成“需要重建组件” |
| 设计期不加载 CLR | 避免 IDE 进程被 .NET/WPF 初始化影响 |
| 不修改进程 DPI 感知级别 | 会让宿主进程/其它组件出现难以解释的尺寸和字体问题 |

## 4. 组件生命周期

1. `ITF_CREATE_UNIT`：分配 `CUnit`，读属性块（v1/v2 兼容），创建 `WS_CHILD` 占位窗口；
2. 调 `NAS_CREATE_CWND_OBJECT_FROM_HWND`，把返回的 `CWND*` 作为 `HUNIT`；
3. 注册到库内表（按 HWND / HUNIT / formID+unitID / bridgeId 四种键）；
4. 运行期若 `BridgeStart()` 成功，给组件分配 `bridgeId`，把 `BridgeCommand` `PostMessage` 给 WPF 线程；
5. `WM_NCDESTROY`：停止定时器、恢复宿主窗体、通知托管销毁、`NAS_DELETE_CWND_OBJECT`、释放 `CUnit`。

## 5. 原生 ↔ 托管协议

### 原生 → 托管

`PostMessage(g_msgWnd, WM_APP+100, 0, BridgeCommand*)`，托管处理完负责 `GlobalFree`。结构（`Pack=1`）：

```
UINT size; UINT type; INT bridgeId; INT ownerBridge; INT kind; INT_PTR hwnd;
RECT rect; UnitBlob prop; INT propId; INT intValue; char text[512];
```

命令类型：

| type | 含义 |
| --- | --- |
| 1 `create` | 创建组件，携带屏幕矩形和完整属性 |
| 2 `set` | 改属性，`propId` + `intValue` + GBK 文本 |
| 3 `geom` | 几何变化（屏幕矩形） |
| 4 `vis` | 可视性 |
| 5 `destroy` | 销毁 |
| 6 `attach` | 收编到某个 WPF 窗口 |
| 7 `activate` | 激活窗口 |

原生侧**从不等待** WPF 线程：`PostMessage` 失败或消息窗口消失就保留原生回退。这样不会出现“父窗口销毁等子线程、子线程等父窗口”的死锁。

### 托管 → 原生

启动时把回调函数指针（stdcall）传给托管：

```c
void __stdcall OnManagedEvent(INT bridgeId, INT eventId, INT arg, LPCSTR utf8Text);
```

托管在 WPF 线程调用它；原生只做三件事：

1. 按 `bridgeId` 找组件 HWND；
2. 把 UTF-8 文本转 GBK，装进 `EventPacket`；
3. `PostMessage(hwnd, WM_APP+10, 0, packet)`，由易语言 UI 线程释放并抛 `NRS_EVENT_NOTIFY2`。

事件 ID：`0` 按钮/容器单击，`1` 菜单项（arg=索引，text=文本），`3` WPF 就绪，`4` WPF 失败，`5` 关闭请求。

## 6. 承载模型

| 组件 | 运行期实体 |
| --- | --- |
| `WPF窗口` | 真正的 `Window`（`WindowStyle=None`、`AllowsTransparency`、`ShowInTaskbar=false`） |
| `WPF菜单` | 窗口 `Canvas` 上的横向菜单 `Border+StackPanel` |
| `WPF容器` | 窗口 `Canvas` 上的圆角 `Border` |
| `WPF按钮` | 窗口 `Canvas` 上的圆角 `Border+TextBlock`，带悬停/按下动画 |
| `WPF网格布局` | 窗口 `Canvas` 底层的圆角 `Border`（`ZIndex = -1`）+ 排版结果 |
| `WPF堆叠布局` | 同上；按方向/间距依次排列 |
| `WPF停靠布局` | 同上；按「停靠」贴边，填充项平分剩余区域 |
| `WPF换行布局` | 同上；排满一行/列后换行 |
| `WPF画布` | 同上；不改变子组件位置 |

### 6.1 布局引擎

布局容器**不改变 WPF 父子关系**：所有子组件仍然挂在窗口 `Canvas` 上，
布局容器只负责算出每个子组件的目标矩形，再换算成 `Canvas.Left/Top` 与宽高：

1. 归属：子组件中心点落在哪个布局容器内就归谁（嵌套取最小面积），否则归窗口；
2. 排序：按设计期位置（上→下、左→右）排序，网格的自动填充也按这个顺序；
3. 计算：网格按「列定义 / 行定义」算单元格；堆叠按方向累计；停靠按剩余矩形贴边；
   换行按容器尺寸折行；画布保持原坐标；
4. 递归：布局容器先由父容器定位，再排它自己的子组件（支持嵌套）；
5. 应用：`ApplyChildGeometry` / `UpdateChildPosition` 统一使用排版结果，
   DPI 换算仍走 `1/scale`。

任何 `create` / `geom` / 属性变化 / `attach` / `destroy` 都会触发所属窗口重排，
所以设计期拖动子组件、运行期改列定义都会立即生效。设计期不加载 CLR，
布局容器只画占位框（网格带列参考虚线）。

- 子组件中心点落在哪个运行期窗口矩形内，就归属哪个窗口；
- 后创建的窗口收编此前创建的独立子组件（原生 `attach` + 托管侧按中心点兜底）；
- 找不到宿主窗口的子组件**不创建独立 WPF 窗口**，而是保留原生回退界面——少一个窗口，少一类 DPI/焦点问题；
- `WPF窗口` 的标题栏是内容区顶部 36px 的覆盖层；`无边框 = 真` 时没有这一层。

## 7. 属性数据

`UnitBlob` 是 `Pack=1` 的 POD，魔数 `'ELWP'`，版本 `18`：

```
magic, version, kind,
bg, fg, border, radius, enabled, borderless, padding, fontSize,
tag[64], title[128], text[256],
menuItems[512], effect, effectColor, effectAlpha, effectBlur, effectDepth,
effectDir, effectOpacity, animate, hideHost, menuFontSize, menuBg, menuFg, menuRadius,
imageFile[260], imageMode, movable, btnMin, btnMax, btnClose, dpiScale,
menuOrient, menuImage[260], menuImageMode, menuOpacity, menuBlur,
fontName[64], fontBold, fontItalic, fontUnderline, textAlign, textValign,
gridCols[128], gridRows[128], gridGapX, gridGapY,
stackOrient, stackSpacing, stackStretch, wrapOrient, wrapGapX, wrapGapY,
dockEdge, gridRow, gridCol, gridRowSpan, gridColSpan,
tabIndex, expanded, tabItems[256], pageIndex, tabHeaderPos, tabTextVert,
tabHideHeader, tabHeaderBg, tabHeaderSel, tabHeaderFg, tabImageFile[260],
tabPageBg, tabDefaultColors, tabHeaderW, tabHeaderH, tabHeaderNav,
labelTransparent, labelBorderless, labelBorderWidth, labelFrost, labelFrostBlur,
editHint[128], editMultiline, editReadOnly, editMaxLength,
passwordChar[32], checkedState, radioGroup[32], checkedBg, checkedFg, comboItems[512], selectedIndex, comboEditable, numberValue, numberMin, numberMax, numberStep, numberDecimals, sliderMin, sliderMax, sliderValue, sliderStep, sliderOrient, sliderShowValue, progressMin, progressMax, progressValue, progressOrient, progressShowText, progressIndeterminate, progressSystemStyle, progressBgImage[260], progressFillImage[260], progressThumbImage[260], progressImageMode, imageSource[520], imageAnim[64], linkUrl[520], linkVisited, linkHover, tipAutoHide, tipVisible, solidRegion, solidRadius
```

- 布局附加属性（`dockEdge` / `gridRow` / `gridCol` / 行跨 / 列跨 / `pageIndex`）**所有子组件共用**；
- v7 追加标签页当前页、展开状态、标签项文本；随后追加表头位置/文字方向/隐藏表头/表头配色/底图/底色/默认配色/表头宽高/翻页按钮；
- v8–v11 追加标签的透明/无边框/边框粗细/磨砂/模糊半径；build 105 起 `labelFrost/labelFrostBlur` 作为**所有非窗口组件**的通用磨砂字段复用；
- v12 追加编辑框的提示文字、多行、只读、最大长度；v13 追加密码框掩码字符；v14 追加复选框选中状态；v15 追加单选按钮组名；v16 追加切换按钮选中背景色/前景色；v17 起文本按全局 UTF-8/GBK 模式编码；v18 追加组合框项目/选中项/可编辑；v19 追加数值框数值/最小/最大/步长/小数位；v20 追加滑块范围/数值/步长/方向/显示数值；v21 追加进度条范围/数值/方向/图片/系统样式；v22 追加图片框地址；v23 追加图片框 GAF 动画名；v24 追加超链接 URL/已访问色/悬停色；v25 追加提示自动隐藏/可见；v31 追加窗口实体区域开关；v32 追加实体区域圆角（-1=跟随窗口圆角）；v33 删除窗口「磨砂范围」属性（旧的仅边框设置迁移为实体区域=真）。
- `gridCols` / `gridRows` 是网格的行列定义文本，其余是堆叠/换行参数；
- `imageFile` 为 PNG 路径，窗口/容器/按钮/标签共用；设置后自动关闭特效；
- `menuOrient`/`menuImage`/`menuImageMode`/`menuOpacity`/`menuBlur` 控制菜单栏方向、底图、背景不透明度与磨砂；`menuOrient` 的 bit1 表示“置入标题栏”；
- `btnMin/btnMax/btnClose` 控制标题栏按钮，`movable` 控制拖动，`dpiScale` 控制像素到 DIP 的换算；
- `ITF_GET_ALL_PROPERTY_DATA`：`GlobalAlloc(sizeof(UnitBlob))` 后整块写入；
- `ITF_CREATE_UNIT`：校验魔数/版本/kind；旧块按实际长度拷贝，缺失的新字段保留 `SetDefaults` 默认值；
- **文本编码模式**：默认 GBK 兼容模式；启动时调用全局命令 `置UTF8模式(真)` 后，所有组件的文本字段、属性、事件参数、文本命令统一按 **UTF-8** 存储/收发。`UnitBlob` 的 `char[]` 字段、`BridgeCommand.text`、`Text.FromBytes/CopyString`、原生 `CopyGbk/CopyUtf8` 都遵守当前模式；
- UTF-8 模式下原生 `EDIT`/BUTTON/设计期绘制用 `MultiByteToWideChar(CP_UTF8)` + `W` API；GBK 模式仍用 936；
- 托管 WPF 内部始终是 UTF-16，`Text` 静态模式决定字节解码；
- 事件：UTF-8 模式直接传 UTF-8 字节；GBK 模式传 GBK。可用 `转换为UTF8`/`转换为GBK` 在两种文本表示间转换；
- 模式必须在第一次创建窗口/组件前设置；运行期切换只影响之后新建的组件。

## 8. 线程与 DPI

- 易语言 UI 线程：组件创建/销毁、属性、设计期绘制、事件；
- WPF 专用 STA 线程：`Application.Run()`，所有 WPF 对象只在该线程；
- 原生 → 托管用 `PostMessage`，托管 → 原生用回调 + `PostMessage`，双向都不阻塞；
- 启动时原生读取宿主线程的 `DPI_AWARENESS_CONTEXT`，传给托管；托管只对**自己的 WPF 线程**调用 `SetThreadDpiAwarenessContext`，不改进程；
- 托管用 `GetDpiForWindow` 算出缩放，把“原生像素”统一换算成 WPF DIP：窗口位置/尺寸、标题栏、字号、圆角、边距、特效参数都乘 `1/scale`，保证 125%/150%/200% 下与原生矩形对齐；
- 原生组件窗口不做 `SetWindowRgn` 空区域裁剪：WPF 窗口是独立顶层窗口，天然盖住占位窗口；WPF 失败时占位窗口还能正常显示。

## 9. 效果与动画

- 窗口根布局：`Grid` → 发光层 `Border` + 背景层 `Border` + 磨砂环 `Path` + 皮肤 `Border`（外边距 = 特效预留）→ `Canvas` + 标题栏；
- 投影/外发光：不再使用 WPF `Effect`（挂在窗口内部元素上会向内作用，且大窗口/`跟随DPI=假` 时可能完全不显示）；
  改为 CPU 在 1/6 分辨率画圆角剪影 → box blur → 用 `Region` 按窗口**圆角路径**裁掉中心 → 作为背景层下面 `Glow` 的 `ImageBrush`，只显示窗口外的一圈；坐标按“图像→窗口”实际缩放换算，生成用 50ms 合并调度避免批量属性加载时重复计算；模糊：皮肤自身 `BlurEffect`（模糊窗口内容本身）；
- 窗口内容 `Canvas` 会裁到标题栏以下（实体区域模式裁到实体区域顶部），组件边框/阴影不会透过透明标题栏；
- 无效果时外边距为 0；
- 窗口打开：`Opacity` 0→1（160ms）；按钮悬停 1.02、按下 0.98；菜单项悬停底色；均由 `动画 = 真` 控制；
- 窗口 `AllowsTransparency` 下 `Window` 不允许 `RenderTransform`，动画只作用在内容元素上。

## 10. 动画图片解码（build 124）

`managed/src/AnimatedImage.cs` 与 `GafDecoder.cs` 统一解码，B11 及后续 B12 共用：

- GIF：WPF `GifBitmapDecoder`；
- APNG：解析 `acTL`/`fcTL`/`fdAT`，按帧重组 PNG、处理 `dispose_op`/`blend_op`；
- GAF：读取 `FAG\0` 头、atlas1/2/3、stage、objects、animation frames，按对象矩阵/透明度合成帧；
- 暂不渲染 GAF 蒙版、滤镜和嵌套 timeline。

## 11. 已知限制（M1）

1. 只有 `WPF窗口` 是真正的窗口；其它组件单独使用走原生回退，没有 WPF 外观；
2. 窗口大小由组件矩形决定，`ResizeMode=NoResize`；
3. 标题栏 36px 是覆盖层，子组件放在顶部 36px 内会被盖住；
4. 阴影/发光预留边距，`特效模糊`/`特效深度` 过大时会被裁剪；
5. 模糊模糊的是窗口自身内容，不是桌面背景；
6. `WPF窗口` 默认隐藏 `_启动窗口`：直接 `ShowWindow(SW_HIDE)`；WPF 窗口保持设计期组件矩形，不再撑满宿主客户区（否则外围会出现宿主/背景色大白框）；
7. `磨砂` 在窗口内抓取桌面背景并做两遍 box blur（近似高斯），作为窗口内部背景；窗口特效 margin 不参与磨砂；
   窗口磨砂只有两种形态：`实体区域=假` 磨整个窗口，`实体区域=真` 只磨标题栏/左右/下边框；
   开启实体区域后只抓取四小块，内容区保持实心背景，模糊计算量按磨砂面积而不是窗口面积增长；
   实体区域模式用「外圆角矩形 − 内圆角矩形」的环 Path 绘制，内圆角由「实体区域圆角」控制（默认跟随窗口圆角）；
8. 只支持 .NET Framework 4.8 x86；目标机需装 4.8；
9. 不支持静态编译（未提供 `.lib`）。

## 11. 布局组件限制（A05–A09）

1. 布局只在运行期生效；设计期仍按组件矩形显示占位框（网格会画列参考虚线），
   不加载 CLR 预演真实排布；
2. 网格的单元格固定拉满子组件，暂不支持单元格内边距、独立对齐、子组件固定尺寸；
3. 停靠布局没有独立「间距」属性，需要间隔时用内边距或嵌套容器；
4. 布局容器不裁剪子组件：超出容器的子组件仍会画在容器外（与 Canvas 行为一致）；
5. 子组件归属按设计期中心点计算，运行期移动布局容器不会重新分配归属顺序；
6. 布局容器背景固定在窗口 `Canvas` 最底层（`ZIndex = -1`），不能盖住其它组件。
