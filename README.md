# ELanguageWPF

易语言 WPF 组件支持库：把 WPF 作为易语言窗口组件的渲染后端，让易语言程序用上现代 UI、主题、动画与数据绑定。

- 仓库：<https://github.com/shiguregthb/ELanguageWPF>
- 主线段：**A01 WPF窗口 / A02 WPF容器 / A03 WPF按钮**（M0 垂直切片）
- 后续组件以分支形式在本主线基础上拓展

## 现在是什么状态

| 项 | 状态 |
| --- | --- |
| 架构与组件规格文档 | 完成 |
| 原生支持库 `.fne`（3 个组件、设计期占位、属性/事件表） | 完成（M0，可编译） |
| C# WPF 桥接（`ELanguageWPF.Core.dll`，net48 x86） | 完成（M0） |
| 构建脚本（MSVC x86 + Roslyn） | 完成，`build.cmd` 一键构建 |
| 结构校验（`fnetest`）、运行时冒烟（`smoke`）、协议模拟（`fnesim`） | 全部通过 |
| 示例工程（拖放步骤 + 可粘贴代码） | 完成（`samples/A01-A03`） |
| 易语言 IDE 内实测 | 首次反馈工具箱无组件，已按“位图资源 ID”修复，等待复测 |
| GitHub 同步 | 完成（`main`） |

详细进度见 [docs/progress.md](docs/progress.md)。

## 设计要点（一句话版）

每个组件是一个真实的子窗口（运行时由 WPF `HwndSource` 承载，设计期由原生占位窗口承载）；原生 `.fne` 只负责易语言组件协议，所有 WPF 逻辑在 C# 侧，CLR 按需加载，通过一条极简字符串协议通信。

完整说明见 [docs/architecture.md](docs/architecture.md)。

## 目录

```
native/     原生支持库（C++ / MSVC x86），产出 ELanguageWPF.fne
managed/    C# WPF 桥接（.NET Framework 4.8 x86），产出 ELanguageWPF.Core.dll
docs/       架构、组件规格、路线图、进度
samples/    易语言示例（拖放步骤 + 可粘贴代码）
tools/      构建与辅助脚本
```

示例入口：[samples/A01-A03](samples/A01-A03/README.md)。新增组件见 [docs/contributing.md](docs/contributing.md)。

## 构建

前置条件：

- Windows 10/11 x64
- 易语言 5.9x（提供支持库 SDK 头文件，默认 `D:\Language-E\sdk\cpp`）
- Visual Studio 2022/2026 的 C++ 生成工具（x86）
- .NET Framework 4.8 参考程序集

```bat
:: 可选：指定易语言安装目录（默认 D:\Language-E）
set E_LANG_HOME=D:\Language-E
build.cmd
```

或 `powershell -NoProfile -ExecutionPolicy Bypass -File tools\build.ps1`。

产物：

- `build\fne\ELanguageWPF.fne`
- `build\managed\ELanguageWPF.Core.dll`（构建脚本会复制到 `build\fne`）
- `build\tools\*.exe`（`fnetest` 结构校验、`smoke` 运行时冒烟、`fnesim` 协议模拟、`demo` 可视化演示）
- `build\dist\ELanguageWPF-0.1.0.zip`（发布包：`.fne` + `Core.dll`）

将 `.fne` 与 `Core.dll` 放在同一目录，把 `.fne` 放入易语言 `lib` 目录（或在 IDE 支持库配置中加载），即可在工具箱看到组件。

## 许可

本项目代码采用 MIT 许可。**不分发**易语言官方支持库 SDK 的头文件（版权归易语言作者所有），构建时从本机安装目录引用。WPF / .NET Framework 属 Microsoft，按其许可使用。
