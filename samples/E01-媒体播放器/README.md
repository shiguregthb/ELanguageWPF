# 示例：E01 WPF媒体播放器

> 适用 build 191。支持 Alpha MOV、时间轴/帧模式、按时间/帧跳转、导出帧。

## 一、准备 FFmpeg

播放器通过 FFmpeg CLI 解码，需要 `ffmpeg.exe`（x86/x64 均可）：

1. 设置环境变量 `ELWP_FFMPEG=D:\tools\ffmpeg.exe`；
2. 或放到程序目录 `runtime\ffmpeg\ffmpeg.exe`。

## 二、拖放

新建「Windows窗口程序」，放 `WPF窗口`，再放 `WPF媒体播放器`
（宽 420、高 280），设置 `文件` 为视频路径。

## 三、属性

| 属性 | 示例 | 说明 |
| --- | --- | --- |
| 文件 | `D:\media\alpha.mov` | Alpha MOV 也可 |
| 自动播放 | 真 | |
| 循环 | 假 | |
| 静音 / 音量 | 假 / 80 | |
| 显示控件 | 真 | 播放、时间轴、时间/帧 |
| 帧模式 | 假 | 真=显示帧号 |
| 比例 | 适应 | 适应/填充/原始/拉伸 |
| 透明背景 | 真 | Alpha 视频透出下层 |

## 四、命令

```text
WPF媒体播放器1.打开媒体 ("D:\media\alpha.mov")
WPF媒体播放器1.播放 ()
WPF媒体播放器1.暂停 ()
WPF媒体播放器1.停止 ()
WPF媒体播放器1.跳转到时间 (1500)      ' 毫秒
WPF媒体播放器1.跳转到帧 (45)
WPF媒体播放器1.导出当前帧 ("D:\media\frame.png")
WPF媒体播放器1.导出帧 ("D:\media\f45.png", 45)
```

## 五、事件

- `打开完成`：参数 1=总毫秒，参数 2=总帧数；
- `位置改变`：参数 1=当前毫秒，参数 2=当前帧；
- `播放完成`；
- `错误`：文本。

## 六、说明

- Alpha 保留由 FFmpeg 解码 `bgra` + WPF `WriteableBitmap` 实现；
- 帧跳转按 `帧号 / fps` 计算时间，近似到最近可解码帧；
- 音频用 WPF `MediaPlayer` 做基础同步；Alpha MOV 通常无音轨；
- 导出 PNG 使用 `-pix_fmt rgba`，保留 Alpha。

## 七、离线验证

```bat
set ELWP_FFMPEG=D:\tools\ffmpeg.exe
build\tools\demo.exe build\fne\ELanguageWPF.fne media
build\tools\fnesim.exe build\fne\ELanguageWPF.fne
```
