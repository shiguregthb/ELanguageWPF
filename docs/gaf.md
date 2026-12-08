# GAF 支持与已知问题（build 129 记录）

> 本文记录 B11/B12 的 GAF 支持范围、已知问题和排查方式。后续补完整嵌套 timeline / 蒙版 / 滤镜时更新本文。

## 1. GAF 文件的结构

GAF 不是单一图片文件，而是两部分：

```text
动画配置：  D3449.gaf.bin / D3449.gaf
贴图集：    D3449_1.png、D3449_1_2.png、D3449_1_3.png ...
```

配置里保存 timeline、对象、帧变化、每张图在 atlas 中的位置；像素本身在 PNG 图集里。
**只拿到 `.gaf.bin` 时无法显示动画**，必须同时拿到它引用的全部 PNG。

本地加载时，PNG 必须和 GAF 放在同一目录（或按 GAF 内部的相对路径放置）：

```text
C:\Users\HUAWEI\Downloads\D3449.gaf.bin
C:\Users\HUAWEI\Downloads\D3449_1.png
C:\Users\HUAWEI\Downloads\D3449_1_2.png
C:\Users\HUAWEI\Downloads\D3449_1_3.png
```

## 2. 已支持

- 文件头 `FAG\0` 识别，不依赖扩展名，`.gaf.bin` 也可以；
- GAF v4/v5 的基本结构；
- atlas1 / atlas2 / atlas3；
- 多图集 source：按 `atlasId` 匹配对应 PNG；
- atlas2（tag8）的 `hasScale9` 标志正确读取（build 132 修复，之前后续元素错位导致只显示一个阴影）；
- 多 timeline：可按 `动画` 属性选择 linkage 名或数字 ID；
- 本地实测 `D3449.gaf.bin + D3449_1/_2/_3.png`，`动画=IDLE` 可完整显示角色；
- 本地实测 `D3445.gaf.bin`，`IDLE` 通过嵌套 timeline 合成，坐标已修复；
- GAF atlas `displayScale=1.667` 时，图集像素坐标换算到内容坐标（pivot/宽高除以 displayScale）；
- 图集矩形对比：D3445 的 21 个元素矩形与 atlas 图像内容一致；
- build 138 对齐 roco 页游播放器：根 timeline `Spirit`、`sequences.IDLE` 帧区间、内容包围盒居中、atlas `displayScale`；
- D3445 的 `sequences.IDLE = 1–5`，所以只循环 5 帧是文件本身如此；完整动作可试 `ATTACK`（22–29）等；
- 网络 GAF：自动解析图集相对路径并下载全部 PNG；
- 网络缓存：`%LOCALAPPDATA%\ELanguageWPF\imagecache`；
- TLS 1.2（网络图片/GAF）；
- 对象矩阵、透明度、Z 序；
- 帧变化的增量状态。

## 3. 已知问题

### 3.1 嵌套 timeline 已支持基础合成

build 134 起，父 timeline 引用的子 timeline 会递归绘制，子帧按父帧比例推进。D3445 的 `IDLE` 本身没有图集，靠子 timeline，已验证能完整显示。

限制：

- 嵌套深度上限 5；
- 子 timeline 的序列/循环控制未实现，按父帧比例取帧；
- 复杂嵌套（同一子 timeline 多次实例化、不同 playhead）仍可能与官方播放器有差异。

### 3.2 蒙版（masks）未渲染

帧变化里的 `hasMask/maskParams` 目前只读取、不应用。带遮罩的动画会显示完整图层，而不是被裁切后的效果。

### 3.3 滤镜未渲染

GAF 的 drop shadow / blur / glow / color matrix 等效果当前忽略。图片框自身的“组件效果”是另一套，和 GAF 内滤镜无关。

### 3.4 序列（sequence）和播放控制未实现

GAF 的 `TAG_DEFINE_SEQUENCES` 可定义命名播放区间；当前按 timeline 全帧循环播放，没有“播放/暂停/跳帧/循环次数/速度”属性。

### 3.5 压缩 GAF（`CAG`）未支持

文件头为 `CAG` 的压缩 GAF 会提示：

```text
压缩 GAF（CAG）暂不支持，请用 GAF Converter 导出未压缩 .gaf
```

### 3.6 网络 TLS 环境问题

组件已启用 TLS 1.2，但以下情况仍可能报“未能创建 SSL/TLS 安全通道”：

- 系统根证书缺失；
- 代理/防火墙拦截；
- 服务器只支持 TLS 1.3，而 .NET Framework/Schannel 不支持；
- 系统 Schannel 凭据损坏。

排查：

1. 用浏览器打开同一个 URL；
2. 用 `curl -I` 或 PowerShell `Invoke-WebRequest` 测试；
3. 仍失败时，把 GAF 和全部 PNG 下载到本地，用本地路径加载。

## 4. 本地路径常见错误

错误示例：

```text
C:\Users\HUAWEINDownloads\D3449_1.png
```

正确：

```text
C:\Users\HUAWEI\Downloads\D3449_1.png
```

`HUAWEI` 和 `Downloads` 之间必须有反斜杠。

## 5. 网络缓存

缓存目录：

```text
%LOCALAPPDATA%\ELanguageWPF\imagecache
```

缓存不可写时自动退到：

```text
%TEMP%\ELanguageWPF\imagecache
```

升级组件后如果怀疑旧缓存不完整，直接删除整个 `imagecache` 目录再重试。

## 6. 后续计划

1. 递归合成嵌套 timeline（父 timeline 引用子 timeline）；
2. 应用 masks 裁切；
3. 映射 GAF 滤镜到 WPF `DropShadowEffect` / `BlurEffect` / 颜色矩阵；
4. 增加 `序列`、`播放速度`、`循环`、`暂停` 属性；
5. 如确实需要压缩 GAF，再实现 `CAG` 解压。

## 7. 相关提交

- `1d5d9cc` GIF/APNG/GAF 解码器
- `a96c195` `.gaf.bin` 识别、嵌套 timeline 解析、缺少图集提示
- `2202068` 网络 GAF 图集下载、TLS1.2、持久缓存
- `67bf113` 多图集识别、优先图片 timeline
- `a55e3b7` `动画` 属性选择 timeline
- `build 132` 修复 atlas2 `hasScale9` 读取，真实 D3449 本地 GAF 完整显示
