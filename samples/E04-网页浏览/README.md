# 示例：E04 WPF网页（WebView2）

> 适用 build 195。支持 F12 DevTools、抓包/过滤、拦截/改包、重定向、显示区圆角。

## 一、拖放

新建「Windows窗口程序」，放 `WPF窗口`，再放 `WPF网页`（宽 640、高 480）。

`WPF窗口.透明窗口` 保持默认「真」即可（窗口圆角/阴影/磨砂都靠它），WebView2 在分层窗口下也能正常加载。
想让网页四角也变圆，把 `WPF网页.圆角` 设成和窗口圆角一样的像素值（例如 20）。

## 二、属性

| 属性 | 示例 | 说明 |
| --- | --- | --- |
| 网址 | `https://example.com` | 初始地址 |
| 开发者工具 | 真 | F12 / `打开开发者工具` |
| 用户数据目录 | 空 | 空=临时目录 |
| 抓包 | 真 | Network 记录 |
| 过滤 | `*api*;*.json` | URL 通配符，`;` 分隔 |
| 重定向 | `https://a.com/x|https://b.com/y` | 一行一个 |
| 拦截 | 假 | 真=Fetch 暂停，等事件回调 |
| 注入脚本 | `document.body.style.background='#fff'` | 页面创建时执行 |

## 三、命令

```text
WPF网页1.导航 ("https://example.com")
WPF网页1.后退 ()
WPF网页1.刷新 ()
WPF网页1.打开开发者工具 ()
WPF网页1.执行脚本 ("alert(1)")
WPF网页1.置过滤 ("*api*;*.json")
WPF网页1.导出抓包 ("D:\capture.jsonl")
```

拦截模式下，事件返回请求 `id`：

```text
WPF网页1.继续请求 (id)
WPF网页1.重定向请求 (id, "https://other.example/x")
WPF网页1.伪造响应 (id, 200, "Content-Type: application/json", "{""ok"":true}")
```

## 四、事件

- `导航完成`：URL；
- `网络请求`：JSON（`id` / `url` / `method`）；
- `网络响应`：JSON（`id` / `status` / `url`）；
- `控制台`：文本；
- `错误`：文本。

## 五、抓包/改包流程

1. `抓包=真`，`过滤=*`，先看 `网络请求`/`网络响应`；
2. 需要改包时 `拦截=真`；在 `网络请求` 事件里保存 `id`；
3. 用 `继续请求` / `重定向请求` / `伪造响应` 决定结果；
4. 不处理会一直暂停，务必在事件里放行。

## 六、限制

- 响应体走 512 字节桥接文本，建议 <400 字节；
- 当前构建在受限桌面可能返回 E_UNEXPECTED，需要交互桌面；
- WebView2 运行时需安装（Evergreen Runtime）。

## 七、离线验证

```bat
build\tools\demo.exe build\fne\ELanguageWPF.fne web
build\tools\fnesim.exe build\fne\ELanguageWPF.fne
```
