# 会话交接（2026-12-11，build 218）

> 本期唯一未解决的硬问题：**在真实易语言里，索引靠后的全局命令派发到了错误的函数**（zlib/正则等返回空、错误串为空，托管侧从未被调用）。其余功能（组件、WebView2、UTF-8 文本命令、原生文本/字节集替换）均正常。下一位接手请先读第 3 节"已排除项"，不要重复试错。

## 1. 当前状态

| 项 | 值 |
| --- | --- |
| 仓库 | `D:\Deepseek-Projects\ElanguageWINUI3`，分支 `20261209` |
| 构建号 | `ELWP_BUILD 218`（`native/src/elwp.h`） |
| 类型/命令 | **49 类型 / 251 命令** |
| 安装位置 | `D:\Language-E\lib`（`ELanguageWPF.fne` + `ELanguageWPF.Core.dll` + WebView2 三个 dll） |
| 构建 | `powershell -NoProfile -ExecutionPolicy Bypass -File tools\build.ps1` |
| 测试 | `build\tools\fnetest.exe`（表结构）、`fnesim.exe`（原生模拟）、`smoke.exe`、`worktest.exe`（桥接 e2e，1MB zlib 往返） |
| 最近提交 | `3c71385` 全部全局命令 `WPF_` 前缀；其后 build 218 加了托管侧日志（未提交日志相关的文档更新） |

`fnetest` / `fnesim` / `smoke` / `worktest` 全部 PASS —— 但 **worktest 是按"函数数组下标"直接调用命令的，它无法发现 E 侧的派发错位**，这是历史误判的根源。

## 2. 全局命令（34 条，全部 `WPF_` 前缀）

- 编码：`WPF_置UTF8模式`、`WPF_取UTF8模式`、`WPF_转换为UTF8`、`WPF_转换为GBK`、`WPF_转换为UTF8字节集`、`WPF_取UTF8文本字节`、`WPF_置UTF8文本字节`、`WPF_取UTF8标题字节`、`WPF_置UTF8标题字节`、`WPF_取UTF8菜单项字节`、`WPF_置UTF8菜单项字节`、`WPF_取UTF8标签项字节`、`WPF_置UTF8标签项字节`
- 对话框：`WPF_信息框`、`WPF_警告框`、`WPF_错误框`、`WPF_询问框`、`WPF_打开文件`、`WPF_保存文件`、`WPF_选择文件夹`
- 数据与文本：`WPF_Zlib压缩`、`WPF_Zlib解压`、`WPF_正则替换`、`WPF_正则提取`、`WPF_正则傻瓜式提取`、`WPF_正则傻瓜式替换`、`WPF_字节集替换`、`WPF_拆段文本`、`WPF_取压缩错误`、`WPF_取正则匹配数`、`WPF_取数据头`
- 网络：`WPF_网页访问`、`WPF_取网页状态`、`WPF_取网页错误`

命令表在 `native/src/libinfo.cpp`：`s_cmds[]`（行）、`s_cmdFuncs[]`（函数）、`s_cmdNames[]`（名称）三张表必须**逐条同序**；另有按类型的 `s_*CmdIdx[]`（组件成员命令的全局索引），**插入全局命令会让这些索引整体偏移**，务必同步更新（本轮踩过）。

## 3. 未解决问题：E 侧命令派发错位

### 现象（真实易语言，已重启、库版本正确）

| 调用 | 期望 | 实际 |
| --- | --- | --- |
| `WPF_转换为UTF8 ("中文")` | 长度 6 | ✅ 长度 6（正常） |
| `WPF_Zlib压缩 (到字节集("hello"))` | 11 字节 | **0 字节**，`WPF_取压缩错误()` 为空 |
| `WPF_Zlib解压 (b)` | 千万级字节 | **0**（调试器显示 `-1414812757` 哨兵） |
| `WPF_正则替换 ("abc123","\d+","X")` | `abcX` | **空**，错误为空 |
| `WPF_网页状态 ()` | 0 | **直接闪退** |
| `WPF_自检 ()`（已移除） | `55043 (0xD703)` | 返回堆指针 `0x73xxxx`，等于调到了下一条命令 `WPF_自检指针` |

### 关键证据

1. build 218 在托管侧 `BinWork.Handle` 写了 `%TEMP%\elwp-binwork.log`（START/END/EX），**实机调用后日志文件不存在** → 托管代码**从未执行**，说明 E 执行的不是 `Cmd_ZlibCompress`/`Cmd_RegexReplace`。
2. 结论：偏移从某个索引开始（≤236），偏移量约 +1；靠前（≤38）正常。
3. `-1414812757` 是易语言对"空字节集"的显示哨兵，不是真实长度。

### 已排除（不要再试）

- ~~参数从 `a[1]` 起~~：全局命令参数从 `a[0]` 起，已修正（build 206）。
- ~~字节集头布局 A/B~~：已加双布局探测（`ProbeBin`），入参可正常读出（`WPF_取数据头` 能看到正确 len/head）。
- ~~adler32 校验过严~~：已放宽（解出 ≥4KB 即接受，build 213）。
- ~~NRS_MALLOC 分配失败~~：自检命令返回有效堆指针，分配正常；文本返回正常（UTF-8 转换长度 6）。
- ~~命令表源码错位~~：从基线 `8ada85b` 整表恢复 + 按名重建 `s_cmdFuncs`，源码侧已逐条核对（`ZlibCompress→Cmd_ZlibCompress` 等全部正确），**但 E 侧仍然错位**。
- ~~命令数量不符~~：IDE 显示 253 时与当时代码一致；现在 251。
- ~~旧 DLL 缓存~~：`.fne` 与 `.Core.dll` 每次一起复制，SHA256 校验一致，且用户已重启。

### 下一步建议（按优先级）

1. **做最小复现库**：只注册 1 个类型 + 3 条全局命令（分别返回常量 111、222、333），装进 E 调 3 次看是否错位；确认 E 是否按"数组顺序"派发。若最小库正常，逐步加命令直到错位出现 → 那条就是元凶。
2. **检查 `s_*CmdIdx[]`（按类型命令索引）是否与全局索引一致**：插入/删除全局命令后必须整体重排；fnetest 只校验"类型命令数"，不校验索引内容。可用 `fnesim` 调 `Cmd` 索引路径验证。
3. **核对 LIB_INFO 字段语义**：`m_nCmdCount`、`m_szzCategory`/`m_nCategoryCount`、`m_pCmdsFuncs` 的类型与 E 5.95 期望是否一致；参考 `D:\Language-E\sdk\cpp\elib\lib2.h` 与 E 自带示例支持库（`D:\Language-E\samples`、`static_lib`）。
4. **考虑 E 是否按"类别分组"枚举命令**：把 `s_cmds` 按 `m_shtCategory` 连续排列（1→2→3→4，不要交叉），再测；当前尾部存在交叉（`数据头(3), 网页(4), 网页(4), 网页(4), 正则提取(3)…`）。
5. 若仍无解：把新功能全部收进**固定编号的单一入口命令** `WPF_执行 (功能号, 参数…)`，放在靠前位置（≤38），彻底摆脱索引依赖。

## 4. 已交付的临时方案（用户当前可用）

用系统 `zlib1.dll`（机器上有多份，例如 `D:\Language-E\lib\OgreDll\zlib1.dll`）在 E 里直接 `调用DLL命令`：

```
.DLL命令 zlib_解压, 整数型, "zlib1.dll", "uncompress"
    .参数 目标缓冲, 字节集
    .参数 目标长度, 整数型, 传址
    .参数 源数据, 字节集
    .参数 源长度, 整数型

.DLL命令 zlib_压缩, 整数型, "zlib1.dll", "compress"
    .参数 目标缓冲, 字节集
    .参数 目标长度, 整数型, 传址
    .参数 源数据, 字节集
    .参数 源长度, 整数型
```

流程：`b=HTTP读文件` → 去掉前 7 字节 → `zlib_解压`（预分配 12MB，r=0 成功）→ 字节集层面替换 → `zlib_压缩`（上限 = n + n/1000 + 12）→ 写回时拼回原 7 字节头。

## 5. 洛克 `Angel.config` 结构（本轮已确认）

- 原始文件 = **7 字节自定义头**（`00 00 16 C1 ED 00 1A`）+ zlib 流；
- 解压后 = 4 字节段头（`0B 81 C8 35`）+ 5 段 **UTF-8** XML，段间是 5 字节二进制标记（`0B ?? ?? ?? ??` 紧跟 `<`）；
- 解压后约 10,501,849 字节；正文为 UTF-8（不是 GBK，早期误判）；
- `WPF_拆段文本`（原生）可去掉段头/段间标记，输出可直接读的文本（GBK 模式自动转 GBK）。

## 6. 工程注意

- 编辑 UTF-8 中文源码请用 `[IO.File]::ReadAllText/WriteAllText(..., UTF8Encoding($false))`，PowerShell 直接写会破坏编码；
- 构建前若 `build\fne\ELanguageWPF.fne` 被占用（LNK1104），先结束 `worktest/demo/e.exe`；
- 安装到 `D:\Language-E\lib` 需要 `danger-full-access`；IDE 运行中 `.fne` 会被锁，必须先关闭易语言；
- `s_cmdFuncs`/`s_cmdNames` 的人工拼接极易丢 `{` 或错位，改动后务必跑 `fnetest` 并核对尾部映射。
