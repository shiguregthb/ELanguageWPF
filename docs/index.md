# ELanguageWPF 文档总索引

> 当前版本：**build 252**，58 类型 / 310 命令。  
> 适合从易语言 5.95 + Windows 10/11 开始。

## 1. 先看这些

| 文档 | 内容 |
| --- | --- |
| [README](../README.md) | 项目简介、构建、安装、组件总览 |
| [docs/status.md](status.md) | 总体完成度、版本记录、当前待办 |
| [docs/components.md](components.md) | 全部组件的属性 / 事件 / 命令 / 示例 |
| [docs/architecture.md](architecture.md) | 原生 `.fne` + C# WPF 桥的架构 |
| [docs/wpf-native-plan.md](wpf-native-plan.md) | WPF 窗口/原生宿主模型 |

## 2. 使用与测试

| 文档 | 内容 |
| --- | --- |
| [docs/ide-test.md](ide-test.md) | 易语言 IDE 内必测清单 |
| [samples/README.md](../samples/README.md) | 示例目录索引 |
| [docs/gaf.md](gaf.md) | GAF / APNG / GIF 动画支持与已知问题 |
| [docs/progress.md](progress.md) | 每次构建的详细进度、失败复盘 |
| [docs/handoff.md](handoff.md) | 新会话交接、构建/安装/测试命令 |
| [docs/contributing.md](contributing.md) | 二次开发约定 |
| [docs/release.md](release.md) | 发布包、SHA256、安装步骤 |

## 3. 组件分类

| 分类 | 组件 |
| --- | --- |
| A 窗口/布局 | `WPF窗口`、容器、网格、堆叠、停靠、换行、画布、边框、滚动、分组、标签页、展开、分割条、弹出层 |
| B 基础控件 | 标签、编辑框、密码框、富文本、复选框、单选、切换、组合框、数值、滑块、进度、图片、超链接、提示、分隔线、日期、日历、颜色选择器、等待动画 |
| C 数据 | 列表框、列表视图、数据表格、树型框、数据类、分页条、数据集合 |
| D 菜单/状态 | 菜单、右键菜单、状态栏、通知条、托盘、工具栏、对话框 |
| E 富媒体 | 媒体播放器、形状、绘图板、网页、图表、动画、变换、Flash 浏览器、Flash、Recv、Send、Proxy |

### 新增组件（build 229–250）

| 组件 | 说明 |
| --- | --- |
| `WPF_Recv` | 不可视；Hook 当前进程 `recv/WSARecv`，事件 `收到封包` |
| `WPF_Send` | 不可视；Hook 当前进程 `send/WSASend`，事件 `发送封包` |
| `WPF_Proxy` | 不可视本地 TCP 代理；双向 `发送封包` / `收到封包` |
| `WPF网页` WebSocket | `WebSocket抓包`、`WS规则`、`WebSocket发送/接收`、`WebSocket规则` |

## 4. 快速命令

```text
' 封包
WPF_Send1.改写封包 (“515151”)
WPF_Recv1.丢弃封包 ()

' 代理
WPF_Proxy1.监听端口 ＝ 18080
WPF_Proxy1.目标主机 ＝ “127.0.0.1”
WPF_Proxy1.目标端口 ＝ 18081
WPF_Proxy1.启用 ＝ 真

' 网页 WebSocket
WPF网页1.WebSocket抓包 ＝ 真
WPF网页1.WS规则 ＝ “发送|ABC|XYZ”
WPF网页1.导航 (“https://example.com”)
```

## 5. 构建、安装、测试

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools\build.ps1
build\tools\fnetest.exe build\fne\ELanguageWPF.fne
build\tools\fnesim.exe  build\fne\ELanguageWPF.fne
build\tools\worktest.exe build\fne\ELanguageWPF.fne
build\tools\bintest.exe build\fne\ELanguageWPF.fne
build\tools\smoke.exe   build\fne\ELanguageWPF.fne
```

安装到易语言：

```text
D:\Language-E\lib\
  ELanguageWPF.fne
  ELanguageWPF.Core.dll
  Microsoft.Web.WebView2.Core.dll
  Microsoft.Web.WebView2.Wpf.dll
  WebView2Loader.dll
  ruffle\
```

安装后**完全退出并重启易语言**。

## 6. 已知待验证

- `WPF网页` 的 WebView2 在部分 E 组件宿主/受限桌面下仍可能 `E_UNEXPECTED`；
- 独立 WPF + WebView2 已通过；
- WebSocket 的 JS 规则只改文本帧，二进制只抓取（Base64）；
- iframe / Worker 的 WebSocket 暂未覆盖。

## 7. 版本

- 当前构建：**243**
- 类型 / 命令：**58 / 310**
- 支持库格式：`LIB_FORMAT_VER`
- 属性块版本：**62**
