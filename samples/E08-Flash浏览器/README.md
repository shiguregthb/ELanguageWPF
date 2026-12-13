# 示例：E08 WPF_Flash浏览器（build 225）

> **独立组件**，不改 `WPF网页`。双内核：
> - Ruffle（默认，WebView2 + 自带 Ruffle 0.8.0，不需要 Adobe Flash）
> - IE / Flash ActiveX（需要系统安装 Flash Player ActiveX）

Ruffle 资源在 `lib\ruffle`（`ruffle.js` + wasm），随库附带。

## 一、播本地 SWF（Ruffle，推荐）

拖一个 `WPF_Flash浏览器`：

```text
WPF_Flash浏览器1.内核 ＝ 1                 ' Ruffle
WPF_Flash浏览器1.地址 ＝ 取运行目录 () ＋ “\demo.swf”
WPF_Flash浏览器1.自动播放 ＝ 真
WPF_Flash浏览器1.循环 ＝ 真
WPF_Flash浏览器1.加载 (取运行目录 () ＋ “\demo.swf”)
```

`缩放`：

- 显示全部（默认）
- 无边框
- 精确
- 原始

## 二、浏览 Flash 网页

```text
WPF_Flash浏览器1.内核 ＝ 1
WPF_Flash浏览器1.地址 ＝ “https://example.com/flash-game/”
WPF_Flash浏览器1.加载 (“https://example.com/flash-game/”)
```

Ruffle 会注入到页面，替换 `<object>/<embed>` 的 Flash 内容。
网页的 CSP 可能阻止注入；这种站点请用 IE 内核或 Ruffle 浏览器扩展。

## 三、IE / Flash ActiveX

```text
WPF窗口1.透明窗口 ＝ 假       ' 必须！IE 内核不能在透明窗口里显示
WPF_Flash浏览器1.内核 ＝ 2                 ' IE
WPF_Flash浏览器1.地址 ＝ “https://legacy.example.com/”
WPF_Flash浏览器1.加载 (“https://legacy.example.com/”)
```

需要：

- **`WPF窗口.透明窗口 = 假`**；默认是真，透明窗口里 WinForms/AxHost 子窗口无法显示，会黑屏
  （组件会显示错误提示，不会无声黑屏）；
- 系统已安装 **Flash Player ActiveX**（已 EOL，Win10/11 可能已被移除）；
- IE11 内核可用（WPF WebBrowser）。本地 SWF 会直接用 `AxHost` 承载 Flash ActiveX，
  绕过 IE 对 Flash 的禁用；
- 高 DPI 下 IE 网页会自动应用 CSS `zoom`（按窗口 DPI；窗口不跟随 DPI 时按系统 DPI），
  不需要手动设置浏览器缩放。

## 四、重定向

`重定向` 一行一个 `原URL|新URL`，支持 `*`：

```text
WPF_Flash浏览器1.重定向 ＝
    “http://old.example.com/*|https://new.example.com/*” ＋ #换行符 ＋
    “*game.swf|https://cdn.example.com/game.swf”
WPF_Flash浏览器1.加载 (“http://old.example.com/index.html”)
```

Ruffle 模式下重定向返回 302；IE 模式在 `Navigating` 里改地址。

## 五、内存替换（重点）

`添加替换` 用 URL 通配符 + 字节集，**直接替换响应体，不写磁盘**：

```text
' 替换 SWF
WPF_Flash浏览器1.添加替换 (“*game.swf”, 新的SWF字节集)

' 替换 XML/图片/JS
WPF_Flash浏览器1.添加替换 (“*config.xml”, 到字节集 (“<config>...</config>”))
WPF_Flash浏览器1.添加替换 (“*logo.png”, 新的PNG字节集)

WPF_Flash浏览器1.清空替换 ()
```

实现：WebView2 `WebResourceRequested` 命中规则后直接
`CreateWebResourceResponse(new MemoryStream(bytes), ...)`，浏览器只看到内存响应。
重定向规则优先于虚拟资源；替换规则优先于重定向。

### 读取已加载资源

```text
.局部变量 字节, 字节集
字节 ＝ WPF_Flash浏览器1.取资源 (“https://example.com/game.swf”)
```

`取资源` 返回：

- 已通过 `添加替换` 写入的内存字节；
- WebView2 `WebResourceResponseReceived` 捕获到的实际已加载响应（单资源 ≤8MB，总缓存 ≤64MB）。

没有缓存时返回空字节集，`取最后错误()` 会给出原因。

### 查找并替换资源内容

```text
.局部变量 偏移, 整数型
.局部变量 次数, 整数型

' 文本：先转字节集（按当前编码）
偏移 ＝ WPF_Flash浏览器1.查找资源 (“https://example.com/game.swf”, 到字节集 (“金币”))

' 查找并替换全部
次数 ＝ WPF_Flash浏览器1.替换资源 (
    “https://example.com/game.swf”,
    到字节集 (“金币”),
    到字节集 (“钻石”),
    真)

' 数值：int32 小端 123 -> 456
次数 ＝ WPF_Flash浏览器1.替换资源数值 (
    “https://example.com/game.swf”, 123, 456, 0)
```

数值类型：`0` int32 LE、`1` float32 LE、`2` double LE、`3` int16 LE。

替换后重新 `加载`/`重新加载` 才会用新资源；`取资源` 可以立刻读到替换后的内存字节。

### 直接用字节集加载 SWF（Ruffle）

```text
WPF_Flash浏览器1.内核 ＝ 1
WPF_Flash浏览器1.加载内存SWF (SWF字节集)
```

不写临时 SWF 文件，SWF 只存在于内存资源缓存里；IE 内核不支持这个命令。

限制：

- 内存替换/取资源/内存SWF 只在 **Ruffle/WebView2 内核**可用；IE 内核只支持重定向，改不了响应体；
- 规则按添加顺序匹配，先加先命中；
- 只拦截 WebView2 发起的请求；Flash 内部某些二进制加载方式可能绕过；
- SWF 被替换后需要 `重新加载` 或重新 `加载` 才生效；
- 读缓存是“已加载响应”的副本，不是 SWF 解压后的运行时堆内存；AS3 对象/变量不能通过它读写。

## 六、事件

```text
.子程序 _WPF_Flash浏览器1_加载完成
.参数 地址, 文本型
调试输出 (“加载完成：”, 地址)

.子程序 _WPF_Flash浏览器1_加载失败
.参数 错误, 文本型
调试输出 (“Flash 错误：”, 错误)
```

## 七、限制

- Ruffle 不是 100% Flash：Stage3D、DRM、部分 AS3/老网站可能不支持；
- IE 内核需要已 EOL 的 Flash Player ActiveX，安全风险高；
- Ruffle 资源约 15MB，必须随 `Core.dll` 放在 `lib\ruffle`；
- 本组件的重定向/内存替换不依赖 `WPF网页`，两者互不影响。
