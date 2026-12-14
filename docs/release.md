# 发布包

## 当前版本

- 构建：**build 244**
- 类型 / 命令：**58 / 301**
- Git 标签：`v1.0.0-build244`

## 发布文件

```text
release\ELanguageWPF-1.0.0-release.zip
release\SHA256.txt
```

SHA256：

```text
687A5BEDE3F62D9159595BF706D68D334AE64828EF04518B7F6C0E0FCD3CACD7
```

> `release/` 是本地发布产物目录，默认不提交到 git；需要上传到 GitHub Releases 或网盘时直接取这个 zip。

## 包含内容

```text
ELanguageWPF.fne
ELanguageWPF.Core.dll
Microsoft.Web.WebView2.Core.dll
Microsoft.Web.WebView2.Wpf.dll
WebView2Loader.dll
ruffle\                 (Ruffle 0.8.0)
docs\                   (含 docs/index.md)
samples\                (含 E10–E12、WebSocket 测试页)
README.md
LICENSE
VERSION.txt
```

## 安装

把以下文件复制到：

```text
D:\Language-E\lib\
```

- `ELanguageWPF.fne`
- `ELanguageWPF.Core.dll`
- `Microsoft.Web.WebView2.Core.dll`
- `Microsoft.Web.WebView2.Wpf.dll`
- `WebView2Loader.dll`
- `ruffle\` 整个目录

然后**完全退出并重启易语言**。

## 验证

```powershell
build\tools\fnetest.exe build\fne\ELanguageWPF.fne
build\tools\fnesim.exe  build\fne\ELanguageWPF.fne
build\tools\worktest.exe build\fne\ELanguageWPF.fne
build\tools\bintest.exe  build\fne\ELanguageWPF.fne
build\tools\smoke.exe    build\fne\ELanguageWPF.fne
```

预期：`fnetest` 58 类型 / 301 命令 PASS；其余 PASS。

## 说明

- WebView2 需要系统安装 WebView2 Runtime；
- `WPF_Flash` 需要 32 位 Adobe Flash Player ActiveX；
- `WPF网页` 的 WebView2 宿主在部分 E/受限桌面环境仍可能 `E_UNEXPECTED`，发布包不改变这一待验证项。
