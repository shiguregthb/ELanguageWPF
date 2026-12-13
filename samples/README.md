# 示例目录

> 示例以「README + 可运行测试资产」为主；`.e` 工程需要在易语言 IDE 里按 README 拖放组件后保存。

| 目录 | 组件 / 内容 |
| --- | --- |
| `A01-A03/` | WPF窗口、容器、按钮基础示例 |
| `M1-原生窗口/` | 原生窗口宿主、隐藏宿主 |
| `M1.5-布局/` | 网格/堆叠/停靠/换行/画布/边框/滚动 |
| `C07-数据绑定/` | 数据集合、列表视图、分页条、绑定 |
| `D03-右键菜单/` | 菜单、右键菜单 |
| `D04-工具栏/` | 工具栏 |
| `D05-状态栏/` | 状态栏 |
| `D06-D08-对话框/` | 信息框、文件对话框、文件夹选择 |
| `D09-托盘图标/` | 托盘 |
| `D10-通知条/` | 通知条 |
| `E01-媒体播放器/` | 媒体播放器 |
| `E02-形状/` | 形状 |
| `E03-绘图板/` | 绘图板 |
| `E04-网页浏览/` | WebView2、抓包、Fetch 改包、重定向、WebSocket 抓包；含 `wstest.html` / `wstest-server.js` |
| `E05-图表/` | 图表 |
| `E06-动画/` | 动画 |
| `E07-变换/` | 变换 |
| `E08-Flash浏览器/` | Ruffle / IE Flash 浏览器 |
| `E09-Flash/` | 纯 Flash ActiveX、资源修改 |
| `E10-E12-封包与代理/` | Recv / Send 封包、Proxy 本地代理 |

## E10–E12 快速入口

- [封包与代理示例](E10-E12-封包与代理/README.md)
- [网页 WebSocket 示例](E04-网页浏览/README.md)

## 运行 WebSocket 本地验证

```powershell
node samples\E04-网页浏览\wstest-server.js
```

在 E 里：

```text
WPF网页1.WebSocket抓包 ＝ 真
WPF网页1.WS规则 ＝ “发送|ABC|XYZ” ＋ #换行符 ＋ “接收|ABC|XYZ”
WPF网页1.导航 (“file:///D:/.../samples/E04-网页浏览/wstest.html”)
```

服务器应打印 `data=XYZ`，页面应显示 `recv:XYZ`。
