# 会话交接（2026-12-13，build 252）

> 本期修复了 build 218 遗留的「全局命令派发错位」：根因是 `s_cmdFuncs`/`s_cmdNames`
> 比 `s_cmds` 多出 3 条并漏了 `Cmd_InsertViewColumn`，导致索引 39 之后整体错位。
> 两张表已按 `s_cmds` 重新生成并逐条对齐，`fnetest` 新增了逐条函数名校验。
>
> 同时把 zlib 改成直接调用系统 32 位 `zlib1.dll`，新增纯字节的
> `WPF_字节集批量替换`（10 组、`*`/`?` 通配、`$1..$9` 捕获），以及
> `WPF_拆段字节` / `WPF_写到文件`（解决“UTF-8 无 BOM 被编辑器当 ANSI”的问题）。

## 1. 当前状态

| 项 | 值 |
| --- | --- |
| 仓库 | `D:\Deepseek-Projects\ElanguageWINUI3` |
| 构建号 | `ELWP_BUILD 252`（`native/src/elwp.h`） |
| 类型/命令 | **58 类型 / 301 命令** |
| 安装位置 | `D:\Language-E\lib`（`ELanguageWPF.fne` + `ELanguageWPF.Core.dll` + WebView2 三个 dll） |
| 构建 | `powershell -NoProfile -ExecutionPolicy Bypass -File tools\build.ps1` |
| 测试 | `fnetest`（表结构/函数名顺序）、`fnesim`（原生协议）、`smoke`、`worktest`（桥接 e2e + 绘图板）、`bintest`（原生 zlib + 字节集批量替换 + 拆段/写文件） |
| 最近提交 | 见 `git log`；build 252 的改动尚未提交 |

`fnetest` / `fnesim` / `smoke` / `worktest` / `bintest` 全部 PASS；
安装后的 `D:\Language-E\lib\ELanguageWPF.fne` 已用 `bintest` 直接跑过一遍。

## 2. 已解决：E 侧命令派发错位（根因）

### 根因

`native/src/libinfo.cpp` 的三张表必须逐条同序：

- `s_cmds[]`：命令元数据（build 220 共 254 条）
- `s_cmdFuncs[]`：每个命令的实现函数指针
- `s_cmdNames[]`：每个命令的实现函数名（`NL_GET_CMD_FUNC_NAMES` 返回给 E）

build 218 时：

1. 索引 **39–41** 多插入了 `Cmd_ZlibUncompress`、`Cmd_ZlibCompress`、`Cmd_BinReplace`
   三条（它们是后来追加的全局命令，本应只在表尾出现）；
2. 索引 **119** 附近漏了 `Cmd_InsertViewColumn`；
3. 结果 `s_cmdFuncs` 有 253 条、`s_cmds` 只有 251 条，且从索引 39 起大量错位；
4. 真实易语言按 `m_pCmdsFunc[i]` 调用，于是 `WPF_Zlib压缩` 实际执行了
   `Cmd_WebClearRedirect`（返回空字节集）、`WPF_正则替换` 执行了 `Cmd_ZlibCompress`，
   错误串自然也是空的。

`worktest` 当时硬编码函数下标调用，和 E 的派发路径不同，所以一直 PASS，
掩盖了问题——这是历史误判的根源。

### 修复

- 用脚本从 `s_cmds` 的英文名重新生成 `s_cmdFuncs` 和 `s_cmdNames`，当前 254 条逐条对齐；
  仅保留少量真实函数名差异（`Cmd_ComboSetItem`、`Cmd_WebFetch`、`Cmd_ContentGet` 等）。
- 增加编译期校验：
  `static_assert(sizeof(s_cmdFuncs)/sizeof(...) == sizeof(s_cmds)/sizeof(...))`，
  `s_cmdNames` 同理。
- `fnetest` 新增逐条校验：`NL_GET_CMD_FUNC_NAMES` 返回的函数名必须等于
  `s_cmds[i]` 对应的实现函数名，任何未来插入/删除都会立刻报错。
- `worktest` 改为按英文命令名查找下标，不再硬编码 237–241。

### 维护规则

新增/删除全局命令时：

1. 只在 `s_cmds` 末尾追加/删除命令行（不要动已有顺序，组件成员命令索引 `s_*CmdIdx[]`
   依赖它）；
2. 重新生成 `s_cmdFuncs`/`s_cmdNames`（或手工严格同序追加）；
3. 跑 `fnetest`，它会把错位直接打出来。

## 3. 原生 zlib（build 219）

`WPF_Zlib压缩` / `WPF_Zlib解压` 不再走 `ELWP_MSG_WORK` 托管桥，直接在
`native/src/binwork.cpp` 里调用系统 32 位 `zlib1.dll`：

- 压缩：`compress2(..., level=6)`，输出标准 zlib 流（`78 9C` 头 + adler32）；
- 解压：`inflateInit2_` + `inflate`，支持
  - 标准 zlib（`windowBits=15`）
  - gzip（`31`）
  - 裸 deflate（`-15`，仅偏移 0）
  - 自定义头：在**前 64 字节**内找合法 zlib/gzip 头，最多尝试 16 个候选；
- 解压输出按 1MB 起步、倍增扩容，上限 512MB；解出即用 zlib 自带 adler32 校验，
  流后带尾部数据也能正常结束；
- 错误串通过 `SetLastErrorGbk`（本地源码常量是 GBK）转换，`WPF_取压缩错误` 不再为空；
  托管侧回传的错误走 `SetLastErrorUtf8`，两种来源分开处理。

### `zlib1.dll` 搜索顺序

1. `ELanguageWPF.fne` 同目录
2. 同目录 `OgreDll\`
3. `D:\Language-E\lib\OgreDll\`
4. `D:\Language-E\lib\`
5. 系统目录
6. `PATH`

分发时把 32 位 `zlib1.dll` 放到 `.fne` 同目录即可；当前开发机使用
`D:\Language-E\lib\OgreDll\zlib1.dll`。

## 4. 新增：`WPF_字节集批量替换`

一次最多 **10 组**「查找/替换」，全部按字节处理，不做任何编码转换：

```text
WPF_字节集批量替换 (原字节集,
    查找1, 替换1,
    查找2, 替换2,
    ...
    查找10, 替换10,
    [次数])
```

- 查找串支持通配符：
  - `*` 任意字节序列（尽量短；在结尾时匹配到数据末尾）
  - `?` 任意一个字节
  - `\*`、`\?`、`\\` 匹配字面量
- 替换串支持：
  - `$1..$9`：第 1..9 个 `*` 捕获到的内容
  - `$0`：整段匹配
  - `$$`：字面量 `$`
- 规则按 1 → 10 顺序执行，前一条的输出作为后一条的输入；
- 空查找串自动跳过；只填前 N 组即可，后面的可选参数省略；
- `次数`：每组最多替换前几个，0/省略=全部；
- 返回替换后的字节集，总替换次数用 `WPF_取正则匹配数` 取；
- 找不到匹配时原样返回，`WPF_取压缩错误` 写“没有找到匹配内容”。

示例：

```text
.局部变量 新配置, 字节集
新配置 ＝ WPF_字节集批量替换 (配置,
    到字节集 (“name="aaa"”), 到字节集 (“name="xxx"”),
    到字节集 (“aaa/bbb/ccc.png”), 到字节集 (“D:/local/ccc.png”))
' 通配符 + 捕获：
新配置 ＝ WPF_字节集批量替换 (新配置,
    到字节集 (“name="*" type="*"”), 到字节集 (“name="$2" type="$1"”))
```

## 5. 写文件与中文乱码（WPF_拆段字节 / WPF_写到文件）

`写到文件` 只是原样写字节，不会把 UTF-8 转成 ANSI。**英文正常、汉字乱码**是典型现象：
ASCII 在 UTF-8 和 ANSI 里字节相同；汉字 UTF-8 是 3 字节，编辑器按 ANSI/GBK 解码就乱了。
根因是文件为 **UTF-8 无 BOM**，编辑器猜成了 ANSI。

- `WPF_写到文件 (路径, 字节集, [模式])`：
  - `0` 原样（二进制安全，写回游戏必须用这个）
  - `1` 自动（默认）：合法 UTF-8 无 BOM 时补 BOM；识别“4 字节段头 + 段间标记”的原始 config 也补 BOM；有 BOM/UTF-16 原样；GBK/ASCII 原样
  - `2` 强制 UTF-8 + BOM
  - `3` 强制 UTF-8 无 BOM
  - `4` UTF-8 → ANSI/GBK
- `WPF_拆段字节 (字节集)`：和 `WPF_拆段文本` 一样去掉 4 字节段头、把段间 5 字节标记换成
  CRLF，但**返回字节集、不转编码**，适合保留 UTF-8。
- 原始 `r` 含二进制段头/段间标记，不是合法 UTF-8，但模式 1 会按“4 字节段头 + 段间标记”结构
  识别并补 BOM；也可以用模式 2 显式强制，或先 `WPF_拆段字节` 再用模式 1：

```text
r ＝ WPF_Zlib解压 (b)
WPF_写到文件 (路径, r, 1)                    ' 默认自动：识别原始 config，补 BOM
WPF_写到文件 (路径, r, 2)                    ' 强制补 BOM（更明确）
WPF_写到文件 (路径, WPF_拆段字节 (r), 1)     ' 干净 XML 文本，UTF-8+BOM
WPF_写到文件 (路径, r, 0)                    ' 写回游戏，原样
```

## 6. WPF网页重定向（build 220 修复）

用户反馈 `WPF网页` 的 `重定向` 不生效，根因有三处：

1. **运行期属性没下发**：`unit.cpp` 的 `P_WEB_REDIRECT` / `P_WEB_FILTER` / `P_WEB_CAPTURE` /
   `P_WEB_INTERCEPT` / `P_WEB_DEVTOOLS` 只改了 `u->prop`，没有 `BridgeSet`，托管侧
   `c.WebRedirect` 仍是旧值；只有 `置/加/删/清空重定向` 命令（1017）能到托管侧。
   已在 `SetProp` 补 `BridgeSet`。
2. **GBK 模式写回 UTF-8**：`Web.SetRedirect` 的 `ToBytes` 固定 UTF-8，下一次
   `Text.FromBytes` 按 GBK 解码会乱码（ASCII URL 看不出，中文路径会坏）。已改为按
   `Text.Utf8Mode` 选 UTF-8/GBK。
3. **Fetch 启用与导航竞态**：`Fetch.enable` 是异步 CDP 调用，`Navigate`/`Init` 没等它完成
   就导航，主文档请求可能绕过拦截。`FetchMode` 现在返回 `Task`，存到 `Ui.Comp.WebFetchTask`，
   `Init`/`Navigate` 导航前 `await`。

另补 `Web.Command` 的 `case 1008`（注入脚本属性）。

复测：

```text
WPF网页1.重定向 ＝ “*logo.png*|https://.../logo.png”   ' 运行期属性
WPF网页1.导航 (“https://...”)

WPF网页1.置重定向 (“*a.png|https://.../a.png”)
WPF网页1.加重定向 (“*app.js”, “@D:\patch\app.js”)
WPF网页1.导航 (“https://...”)                         ' 规则应立刻生效
```

拦截模式下，`网络请求` 事件里用 `重定向请求 (id, 新URL)`；目标写 `@D:\patch\logo.png`
可验证本地文件替换。WebView2 在受限会话会 E_UNEXPECTED，需在交互桌面复测。

## 7. E03 WPF绘图板（build 221）

新类型 `WPF绘图板` / `WpfDraw`，`kind = 49`，属性块 v52。

- 属性：背景色 / 边框色 / 圆角 / 画笔颜色 / 画笔粗细 / 模式（画笔/橡皮/选择）/
  只读 / 跟随DPI + 布局附加属性（共 22 项）。
- 事件：`内容被改变`，参数为当前笔画数。
- 命令（全局索引 254–262）：`取绘图板句柄` / `清空` / `撤销` / `重做` /
  `保存图片` / `置画笔` / `绘制文本` / `绘制文本字节` / `绘制字节集`。
- 托管：`managed/src/Draw.cs` 用 WPF `InkCanvas`；`DrawLastSnapshot` 保存“变化前”
  的笔迹，`StrokeCollected` / `StrokeErased` 时压入撤销栈（最多 50 步）；
  `DrawRoot = Border(Grid(InkCanvas + Canvas Overlay))`，文本/图片加到 Overlay
  （不参与命中测试，X/Y 省略=0、-1=居中）；`保存图片` 渲染 `DrawRoot`（含背景/边框/
  文本/图片）。
- 原生：`native/src/draw.cpp` 转发命令；文本/图片字节写 `%TEMP%\elwp-draw-*.bin`，
  payload 只传路径，托管读完删除，不占 4KB 桥接文本；`paint.cpp` 的 `PaintDraw`
  在无 WPF 时画占位提示（原生回退不能绘制）。
- 测试：`fnetest` 54/286；`fnesim` type[49] 属性往返；`worktest` 创建绘图板、
  置画笔、清空、撤销、重做、绘制文本/UTF-8 文本/图片、保存 PNG 全部 PASS；
  空白 PNG 404B，含内容 4269B。

注意：笔迹只存在运行期，不写入属性块；`选择` 模式的移动不进入撤销栈（MVP）；
`清空` 会同时清掉覆盖层的文本/图片，但覆盖层不进入撤销栈。

## 8. E05 WPF图表（build 222）

新类型 `WPF图表` / `WpfChart`，`kind = 50`，属性块 v53。

- 属性（29 项）：背景/边框/圆角、图表类型（折线/柱状/饼图）、数据（一行一个
  `标签,数值`）、标题、图例/数值/网格、主色/次色/第三色、字号、前景色、跟随DPI +
  布局附加。
- 事件：`数据点被单击`（索引 + 标签）。
- 命令（全局索引 263–267）：`取图表句柄` / `置数据` / `加入数据` / `清空数据` /
  `保存图片`。
- 托管：`managed/src/Chart.cs` 的 `ChartView` 纯 WPF 自绘折线/柱状/饼图、点击命中；
  `保存图片` 用 `DrawingVisual` 直接绘制（含背景/边框）再 `RenderTargetBitmap`，
  避免“改完数据立刻保存”拿到旧画面。
- 原生：`native/src/chart.cpp` 转发命令；`paint.cpp` 的 `PaintChart` 无 WPF 时显示占位提示。
- 测试：`fnetest` 54/286；`fnesim` type[50] 属性往返；`worktest` 图表创建/置数据/
  加入数据/清空/保存 PNG PASS（空白 1292B → 数据 3506B）。

限制：只绘制非负数值，饼图需要 >0；数据点太多 X 轴标签会挤；原生回退不能绘图。

## 9. E06 WPF动画（build 223）

新类型 `WPF动画` / `WpfAnim`，`kind = 51`，属性块 v54。

- 属性（18 项）：目标组件、动画属性（透明度/左边/顶边/宽度/高度/旋转/缩放X/缩放Y）、
  起始值/结束值、时长/延迟、缓动（线性/缓入/缓出/缓入缓出/回弹）、循环/自动反向/
  自动开始 + 固定属性。
- 事件：`动画完成`（无参数；循环不触发）。
- 命令（全局索引 268–273）：`取动画句柄` / `开始动画` / `暂停动画` / `继续动画` /
  `停止动画` / `置目标`。
- 托管：`managed/src/Animation.cs`，`Storyboard` + `DoubleAnimation`；透明度/位置/
  尺寸直接动 `Opacity`/`Canvas.Left/Top`/`Width/Height`，旋转/缩放自动补
  `TransformGroup` 并按 `RenderTransform.Children[i]` 路径动；`Pause/Resume/Stop`
  用 `Storyboard` 可控模式。
- 原生：`native/src/anim.cpp` 转发命令；`paint.cpp` 的 `PaintAnim` 无 WPF 时显示占位提示。
- 测试：`fnetest` 54/286；`fnesim` type[51] 属性往返；`worktest` 动画创建/置目标/
  开始/暂停/继续/停止 PASS。

注意：`目标组件` 是运行期句柄，建议在 `窗口创建完毕` 后 `置目标`；一个控制器只动一个属性；
位置动画需要 `WPF画布` 父容器。

## 10. E07 WPF变换（build 224）

新类型 `WPF变换` / `WpfTrans`，`kind = 52`，属性块 v55。

- 属性（19 项）：目标组件、旋转、缩放X/Y、平移X/Y、倾斜X/Y、中心X/Y、自动应用 +
  固定属性。
- 命令（全局索引 274–277）：`取变换句柄` / `应用变换` / `重置变换` / `置变换目标`。
- 托管：`managed/src/Trans.cs`，对目标 `RenderTransform` 写入 `TransformGroup`
  （Rotate/Scale/Skew/Translate），中心和动画共用；`重置变换` 恢复单位变换并清空托管属性。
- 原生：`native/src/trans.cpp` 转发命令；`paint.cpp` 的 `PaintTrans` 无 WPF 时显示占位提示。
- 测试：`fnetest` 54/286；`fnesim` type[52] 属性往返；`worktest` 变换创建/置目标/
  应用/重置 PASS。

注意：控制器本身不可见；静态变换和 `WPF动画` 共用 `TransformGroup`，动画运行期会覆盖
静态旋转/缩放；位置动画仍需 `WPF画布`。

## 11. E08 WPF_Flash浏览器（build 225）

新类型 `WPF_Flash浏览器` / `WpfFlash`，`kind = 53`，属性块 v56。**独立组件，不改 WPF网页。**

- 双内核：Ruffle（WebView2，默认）/ IE + Flash ActiveX（属性 `内核`）。
- Ruffle 0.8.0 随库附带在 `lib\ruffle`（`ruffle.js` + wasm + MIT/Apache 许可）；
  `Ruffle目录` 可覆盖。
- 支持本地 SWF、Flash 网页（Ruffle 注入 polyfill）；IE 模式支持网页/本地 SWF object。
- 重定向：属性 `重定向`，格式 `原URL|新URL` 一行一个，`*` 通配；Ruffle 返回 302，
  IE 在 `Navigating` 改地址。
- **内存替换**：`添加替换 (URL, 字节集)`；原生写临时文件传大字节集，托管读入
  `Dictionary<string,byte[]>`，命中后 `WebResourceRequested` 直接
  `CreateWebResourceResponse(new MemoryStream(bytes), ...)`，不落盘；`清空替换` 清除。
  IE 内核不支持改响应体。
- 命令（索引 278–290）：`加载` / `播放` / `暂停` / `停止` / `重新加载` / `全屏` /
  `添加替换` / `清空替换` / `取资源` / `加载内存SWF` / `查找资源` / `替换资源` / `替换资源数值`。
- 内存读写：`取资源` 走 BinWork op 6（同步、不经过 UI 线程，避免死锁），
  数据源是 `WebResourceResponseReceived` 捕获的已加载响应 + `添加替换` 的规则；
  `加载内存SWF` 把字节集写成虚拟 URL 的替换规则，Ruffle 从内存加载。
  IE 内核仍不支持读响应体和内存 SWF。
- 事件：`加载完成` / `加载失败`（文本参数）。

测试：`fnetest` 54/286；`fnesim` type[53] 属性往返；`worktest` Flash 创建/添加替换/
清空替换/加载/播放/暂停/停止 PASS。**本环境 WebView2 交互受限，尚未验证真实 SWF 画面**，
需要在交互桌面用 `lib\test.swf` 或真实 SWF 复测。

## 12. E09 WPF_Flash（build 228）

新类型 `WPF_Flash` / `WpfFlashUnit`，`kind = 54`，属性块 v57（与浏览器共用 flash 字段）。
**纯 Flash 组件，不是浏览器；不使用 Ruffle/WebView2。**

- 依赖系统 32 位 **Adobe Flash Player ActiveX**（`ShockwaveFlash.ShockwaveFlash`），
  托管侧用 `AxHost` 直接承载，绕过 IE 对 Flash 的禁用。
- 属性（40 项）：背景/边框/圆角、SWF地址、自动播放、循环、缩放、静音、允许全屏、
  Flash变量、跟随DPI + 布局附加。无 `内核`/`Ruffle目录`。
- 命令与 E08 共用：加载/播放/暂停/停止/重新加载/全屏/添加替换/清空替换/取资源/
  加载内存SWF/查找资源/替换资源/替换资源数值。
- `Flash.Destroy` 释放 AxHost/WebView2、删除临时 SWF，支持反复创建/销毁。
- 要求 `WPF窗口.透明窗口=假`；透明窗口下显示错误提示而不是黑屏。
- 本地 SWF 的替换/内存加载通过临时 `.swf` 给 ActiveX；资源查找/替换在内存完成。

测试：`fnetest` 55/291；`fnesim` type[54] 属性往返；`worktest` 纯 Flash 重复创建/销毁 PASS。

## 13. 验证记录（build 228）

| 测试 | 结果 |
| --- | --- |
| `fnetest` | 58 类型 / 301 命令，301 条函数名逐条匹配，PASS |
| `fnesim` | 54 类型创建/属性/事件/销毁 PASS |
| `smoke` | PASS |
| `worktest` | 1MB zlib 压缩 16ms / 解压 0ms；1MB 正则 40330 处 31ms；绘图板/图表/动画/变换/Flash 命令全部 PASS；Flash 内存替换→取资源 PASS |
| `bintest` | 1MB zlib 往返、7 字节自定义头解压、gzip、裸 deflate、字面量替换、通配符捕获、UTF-8 中文替换、路径捕获、无匹配原样返回、拆段字节、写文件（自动 BOM/原样/转 GBK/强制 BOM），全部 PASS |
| 已安装库 | `D:\Language-E\lib\ELanguageWPF.fne` 与 build 输出 SHA256 一致，直接跑 `bintest` PASS |

`fnetest` 现在会打印 51 个类型和 268 条全局命令的元数据；新增命令后请以它的
`268` 和函数名检查为准。

## 14. 洛克 `Angel.config` 结构（保留）

- 原始文件 = **7 字节自定义头**（`00 00 16 C1 ED 00 1A`）+ zlib 流；
- 解压后 = 4 字节段头（`0B 81 C8 35`）+ 5 段 **UTF-8** XML，段间是 5 字节二进制标记
  （`0B ?? ?? ?? ??` 紧跟 `<`）；
- 解压后约 10,501,849 字节；
- `WPF_拆段文本`（原生）可去掉段头/段间标记，输出可直接读的文本。

用 build 220 的 `WPF_Zlib解压` 可直接处理这 7 字节头；改完配置后用
`WPF_字节集批量替换` 在字节集上改，再 `WPF_Zlib压缩` 写回、拼回原 7 字节头即可。

## 15. 工程注意

- 源码是 **UTF-8**，编译参数 `/source-charset:utf-8 /execution-charset:.936`；
  本地中文字符串常量在运行时是 GBK，`SetLastErrorGbk` 按 GBK 转，托管错误按 UTF-8 转。
- 编辑中文源码请用 `[IO.File]::ReadAllText/WriteAllText(..., UTF8Encoding($false))`，
  不要用 PowerShell 默认编码写。
- 构建前若 `build\fne\ELanguageWPF.fne` 被占用（LNK1104），先结束 `worktest/demo/e.exe`。
- 安装到 `D:\Language-E\lib` 需要 danger-full-access；IDE 运行中 `.fne` 会被锁，
  必须先关闭易语言。安装后必须**完全退出并重启 IDE**（不是只关工程）。
- `s_cmdFuncs`/`s_cmdNames` 的人工拼接极易丢 `{` 或错位；改动后务必跑 `fnetest`，
  它会逐条比较函数名。
