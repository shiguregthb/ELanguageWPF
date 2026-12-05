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
- 未验证：在易语言 5.95 IDE 中加载 `.fne`、工具箱拖放、属性面板、事件表、运行期交互（需要真机 IDE 操作）。

### 下一步

1. 把 `build\fne` 复制到易语言 `lib` 目录，在 IDE 支持库配置中加载，确认工具箱出现三个组件；
2. 处理 IDE 加载期可能出现的版本/依赖校验问题；
3. 补 `samples\A01-A03.e` 示例工程并截图；
4. 域名与路径确认后推送 `main`。

### 阻塞项

- GitHub 推送需要凭据：本机未配置 git 用户名/邮箱，且沙箱内访问 GitHub 的 TLS 握手失败（`schannel: AcquireCredentialsHandle failed`）。需要 PAT 或在本机已登录的凭据管理器下推送。
