# 示例：E09 WPF_Flash（build 228）

> **纯 Flash 动画组件**，不是浏览器。
> 直接依赖系统安装的 **Adobe Flash Player ActiveX**，不使用 Ruffle/WebView2。

## 一、准备

1. 安装 **32 位 Adobe Flash Player ActiveX**（E 语言是 32 位进程）；
2. 把 `WPF窗口.透明窗口` 设为 **假**（ActiveX 子窗口在透明窗口里会黑屏）；
3. 拖入 `WPF_Flash`，设置宽高。

```text
WPF窗口1.透明窗口 ＝ 假
WPF_Flash1.SWF地址 ＝ “D:\anim\demo.swf”
WPF_Flash1.自动播放 ＝ 真
WPF_Flash1.循环 ＝ 真
WPF_Flash1.缩放方式 ＝ 0          ' 0 显示全部 / 1 无边框 / 2 精确 / 3 原始
WPF_Flash1.加载 (“D:\anim\demo.swf”)
```

## 二、Flash 参数

```text
WPF_Flash1.Flash变量 ＝ “name=abc&level=3&lang=zh”
WPF_Flash1.加载 (“D:\anim\demo.swf”)
```

这些变量会作为 SWF 的 `FlashVars` 传入，SWF 可用 `_root.name` / `LoaderInfo.parameters` 读取。

## 三、右键菜单

```text
WPF_Flash1.允许右键 ＝ 假       ' 关闭 Flash 右键菜单
WPF_Flash1.重新加载 ()
```

## 四、播放控制

```text
WPF_Flash1.播放 ()
WPF_Flash1.暂停 ()
WPF_Flash1.停止 ()
WPF_Flash1.重新加载 ()
WPF_Flash1.全屏 ()
```

## 五、销毁后重新创建

`销毁` 只释放内部 ActiveX 播放器，不删除 E 组件和资源缓存：

```text
WPF_Flash1.销毁 ()
WPF_Flash1.创建 ()
WPF_Flash1.加载 (“D:\anim\demo.swf”)
```

真正的组件销毁（窗口关闭/删除组件）会自动释放 ActiveX 和临时 SWF，不能用命令在已销毁的
组件上再创建；那种情况请用易语言的 `复制窗口组件` 重新创建组件实例。

## 六、资源修改

```text
' 用替换后的 SWF 字节集覆盖原文件 URL
WPF_Flash1.添加替换 (“*demo.swf”, 新SWF字节集)
WPF_Flash1.重新加载 ()

' 直接从字节集加载
WPF_Flash1.加载内存SWF (SWF字节集)

' 查找/替换资源内容
WPF_Flash1.查找资源 (“*demo.swf”, 到字节集 (“金币”))
WPF_Flash1.替换资源 (“*demo.swf”, 到字节集 (“金币”), 到字节集 (“钻石”), 真)
WPF_Flash1.清空替换 ()
```

### 多匹配、不同值

```text
.局部变量 偏移表, 文本型
.局部变量 偏移数组, 文本型, , "0"
.局部变量 i, 整数型

偏移表 ＝ WPF_Flash1.查找资源全部 (“*demo.swf”, 到字节集 (“金币”))
偏移数组 ＝ 分割文本 (偏移表, “,”, )

' 从后往前替换，避免前面的长度变化移动后面的偏移
.计次循环首 (取数组成员数 (偏移数组), i)
    .局部变量 偏移, 整数型
    偏移 ＝ 到整数 (偏移数组 [取数组成员数 (偏移数组) － i ＋ 1])
    WPF_Flash1.替换资源偏移 (“*demo.swf”, 偏移, 6, 到字节集 (“钻石”))
.计次循环尾 ()

WPF_Flash1.重新加载 ()
```

`长度` 是要删除的原字节数；文本长度不同也能替换，`长度=0` 表示插入。

> ActiveX 只能按文件/URL 加载，`加载内存SWF` 内部会落一个临时 `.swf` 给 ActiveX；
> 组件销毁时自动删除。资源级替换/查找仍在内存完成。

## 七、事件

```text
.子程序 _WPF_Flash1_加载完成
.参数 地址, 文本型

.子程序 _WPF_Flash1_加载失败
.参数 错误, 文本型
```

## 八、限制

- 必须安装 32 位 Flash Player ActiveX（已 EOL，Win10/11 可能已被系统移除）；
- 必须 `透明窗口 = 假`；
- PPAPI 版 Flash 需要 Chromium/PPAPI 宿主，WPF 不能直接使用；
- 只接受 `.swf`，不接受网页；
- 资源替换后需 `重新加载`；
- 反复创建/销毁可用；销毁时会释放 ActiveX 和临时文件。
