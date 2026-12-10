# 示例：E02 WPF形状

> 适用 build 190。`WPF形状` 支持矩形、椭圆、线、路径。

## 一、拖放

新建「Windows窗口程序」，放一个 `WPF窗口`，再放若干 `WPF形状`（每个形状一个组件）。

## 二、属性

| 属性 | 示例 | 说明 |
| --- | --- | --- |
| 形状 | 矩形 | 矩形 / 椭圆 / 线 / 路径 |
| 填充色 | `#3A6EA5` | 线可忽略 |
| 线条色 | `#1F1F1F` | |
| 线宽 | 2 | |
| 圆角 | 10 | 矩形使用 |
| 路径数据 | `M 10,80 L 40,10 L 70,80 L 100,10 L 130,80` | WPF Path mini-language |
| 不透明度 | 100 | 0-100，只影响填充 |
| 线方向 | 水平 | 水平 / 垂直 / 斜线 |

## 三、命令

```text
WPF形状1.置填充色 (RGB (58, 110, 165))
WPF形状1.置线条色 (RGB (31, 31, 31))
色 = WPF形状1.取填充色 ()
```

## 四、事件

`被单击`。

## 五、离线验证

```bat
build\tools\demo.exe build\fne\ELanguageWPF.fne shape
build\tools\fnesim.exe build\fne\ELanguageWPF.fne
```
