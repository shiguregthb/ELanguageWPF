# 示例：E04 WPF网页（WebView2）

> 适用 build 220。支持 F12 DevTools、抓包/过滤、拦截改包、重定向、资源替换（本地文件）、显示区圆角。
> build 220 修复了运行期改 `重定向`/`过滤`/`抓包`/`拦截` 属性不下发、GBK 规则乱码、以及
> `Fetch.enable` 未完成就导航导致主文档绕过拦截的问题。

## 一、拖放

新建「Windows窗口程序」，放 `WPF窗口`，再放 `WPF网页`（宽 640、高 480）。

`WPF窗口.透明窗口` 保持默认「真」即可（窗口圆角/阴影/磨砂都靠它），WebView2 在分层窗口下也能正常加载。
想让网页四角也变圆，把 `WPF网页.圆角` 设成和窗口圆角一样的像素值（例如 20）。

## 二、属性

| 属性 | 示例 | 说明 |
| --- | --- | --- |
| 网址 | `https://example.com` | 初始地址 |
| 开发者工具 | 真 | F12 / `打开开发者工具` |
| 用户数据目录 | 空 | 空=WebView2 默认目录 |
| 抓包 | 真 | Network 记录 |
| 过滤 | `*api*;*.json` | URL 通配符，`;` 分隔 |
| 重定向 | `https://a.com/x|https://b.com/y` | 一行一个，命中直接换地址 |
| 拦截 | 假 | 真=Fetch 暂停，等事件回调 |
| 注入脚本 | `document.body.style.background='#fff'` 或 `@D:\hook.js` | 页面创建时执行 |
| 圆角 | 20 | 网页显示区圆角（像素） |

## 三、命令

```text
WPF网页1.导航 ("https://example.com")
WPF网页1.后退 ()
WPF网页1.刷新 ()
WPF网页1.打开开发者工具 ()
WPF网页1.执行脚本 ("alert(1)")
WPF网页1.执行脚本 ("@D:\patch\hook.js")      ' 从文件执行任意长度的 JS
WPF网页1.置过滤 ("*api*;*.json")
WPF网页1.导出抓包 ("D:\capture.jsonl")
```

拦截模式下，事件返回请求 `id`，三选一必须回一个：

```text
WPF网页1.继续请求 (id)
WPF网页1.重定向请求 (id, "https://other.example/x")
WPF网页1.伪造响应 (id, 200, "Content-Type: application/json", "{""ok"":true}")
WPF网页1.伪造响应 (id, 200, "Content-Type: text/javascript", "@D:\patch\app.js")
```

## 四、事件

- `导航完成`：URL；
- `网络请求`：JSON（`id` / `url` / `method`）；
- `网络响应`：JSON（`id` / `status` / `url`）；
- `控制台`：文本；
- `错误`：文本。

## 五、WebSocket 抓包/改写（build 243）

先启用抓包，再导航：

```text
WPF网页1.WebSocket抓包 ＝ 真
WPF网页1.WS规则 ＝ “发送|ABC|XYZ” ＋ #换行符 ＋ “接收|ABC|XYZ”
WPF网页1.导航 (“https://你的页面”)
```

事件参数是 JSON：

```json
{"url":"wss://example.com/ws","data":"XYZ"}
```

二进制帧会变成：

```json
{"url":"wss://example.com/ws","data":"AQID","bin":true}
```

`data` 是 Base64；文本规则不会改二进制。

运行期加规则：

```text
WPF网页1.WebSocket规则 (“发送|ABC|XYZ”)
WPF网页1.WebSocket规则 (“接收|ABC|XYZ”)
WPF网页1.清空WebSocket规则 ()
```

注意：

- 只处理**文本帧**的替换；二进制只抓取；
- 必须先设 `WebSocket抓包=真` 再导航；已加载页面要重新导航；
- iframe / Worker 里的 WebSocket 暂不覆盖；
- 页面关闭/重新导航后需要重新确认抓包属性。

本目录附带一个最小验证页：

```text
node wstest-server.js
```

它监听 `ws://127.0.0.1:19090`。把 `wstest.html` 的路径填到 `WPF网页.网址`，
开启 `WebSocket抓包`，规则设置：

```text
发送|ABC|XYZ
接收|ABC|XYZ
```

服务器日志应打印 `data=XYZ`，页面应显示 `recv:XYZ`。

## 六、运行期改重定向（build 197 起）

`重定向` 属性是初始规则，运行期可以增删改，改完立即生效：

```text
WPF网页1.加重定向 (“*logo.png*”, “https://dp.gtimg.cn/xxx.png/0”)   ' 返回 1 表示加成功
WPF网页1.加重定向 (“*app.js”, “@D:\patch\app.js”)                   ' 目标写 @文件 = 直接换成本地文件
WPF网页1.删除重定向 (“*app.js”)                                     ' 返回删掉几条
WPF网页1.取重定向 ()                                                ' 看当前规则
WPF网页1.清空重定向 ()
WPF网页1.置重定向 (“*a.png|https://x/a.png” ＋ #换行符 ＋ “*b.png|https://x/b.png”)
```

规则存在 `重定向` 属性里（`取重定向` 与属性面板是同一份），运行期加的也会随工程保存；规则总长 2 KB。

## 七、改网页里的资源（三种做法）

### 1. 按 URL 自动重定向（不写事件）

`重定向` 属性，一行一条 `原URL通配符|新URL`：

```text
*://game.example.com/js/app.js|http://127.0.0.1:8000/app.js
*cdn.example.com/ui/*|http://127.0.0.1:8000/ui/*
```

### 2. 拦截后整段替换成自己的文件（推荐）

```text
.版本 2
.子程序 _WPF网页1_网络请求
.参数 请求, 文本型
.局部变量 id, 文本型
id ＝ 取JSON值 (请求, "id")                 ' 自己解析，或用「WPF数据类」
.如果 (寻找文本 (请求, "app.js", , 假) ≠ -1)
    ' 文件二进制安全、大小不限；没写 Content-Type 会按扩展名自动补
    WPF网页1.伪造响应 (id, 200, "Content-Type: text/javascript", "@D:\patch\app.js")
.否则 (寻找文本 (请求, "logo.png", , 假) ≠ -1)
    WPF网页1.伪造响应 (id, 200, "", "@D:\patch\logo.png")
.否则
    WPF网页1.继续请求 (id)
.如果结束
```

跨域资源（XHR/fetch 到别的域名）要在响应头里加 `Access-Control-Allow-Origin: *`：

```text
WPF网页1.伪造响应 (id, 200, "Content-Type: application/json" ＋ #换行符 ＋ "Access-Control-Allow-Origin: *", "{""ok"":true}")
```

### 3. 注入脚本改引用（JS 层）

`注入脚本`（页面创建前执行）或 `执行脚本`（运行期）都支持 `@文件`，适合批量改写 `fetch`/`XHR`/DOM：

```js
// D:\patch\hook.js
const _fetch = window.fetch;
window.fetch = async (...args) => {
  const r = await _fetch(...args);
  if (String(args[0]).includes('/api/state')) {
    const data = await r.json();
    data.gold = 999999;                       // 只改一个字段
    return new Response(JSON.stringify(data), { headers: r.headers });
  }
  return r;
};
```

## 八、限制

- `伪造响应` / `重定向请求` / `执行脚本` 的参数走桥接命令文本（build 197 起 4096 字节，够放 id + 状态码 + 响应头 + 路径）；
  大内容请写成 `@文件`（文件本身不占桥接文本）；
- `伪造响应` 是整包替换，不能只改原响应体的一部分；目前只拦“请求阶段”，拿不到原始响应体；
- 命中 `过滤` 的请求必须回一个命令，否则页面会一直停在暂停状态；
- WebView2 运行时需安装（Evergreen Runtime）。

## 九、离线验证

```bat
build\tools\demo.exe build\fne\ELanguageWPF.fne web
build\tools\fnesim.exe build\fne\ELanguageWPF.fne
```
