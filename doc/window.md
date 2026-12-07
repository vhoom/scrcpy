<a id="window"></a>
# 窗口

<a id="disable-window"></a>
## 禁用窗口

要禁用窗口（适用于录制或仅播放音频）：

```bash
scrcpy --no-window --record=file.mp4
# 按 Ctrl+C 中断
```

<a id="title"></a>
## 标题

默认情况下，窗口标题为设备型号。可以修改：

```bash
scrcpy --window-title='My device'
```

除非设置了 `--no-terminal-title`，否则终端标题也会同步更新。

<a id="position-and-size"></a>
## 位置和尺寸

可以指定窗口的初始位置和尺寸：

```bash
scrcpy --window-x=100 --window-y=100 --window-width=800 --window-height=600
```

默认情况下，调整窗口大小时会保持窗口宽高比。要禁用该行为：

```bash
scrcpy --no-window-aspect-ratio-lock
```

<a id="background-color"></a>
## 背景颜色

为了保持设备宽高比（在使用 `--no-window-aspect-ratio-lock` 或全屏模式时），设备周围会添加填充。默认颜色为深灰色（`#222`）。

可以修改：

```bash
# 使用十六进制颜色代码 #234567
# (r, g, b) = (0x23, 0x45, 0x67) = (35, 69, 103)
scrcpy --fullscreen --background-color=#234567

# 开头的 '#' 可以省略
scrcpy --fullscreen --background-color=234567

# 支持十六进制颜色简写（3 位形式）
scrcpy --fullscreen --background-color=#567
# 等价于：
scrcpy --fullscreen --background-color=#556677
```

<a id="borderless"></a>
## 无边框

要禁用窗口装饰：

```bash
scrcpy --window-borderless
```

<a id="always-on-top"></a>
## 窗口置顶

要让窗口始终保持在其他窗口上方：

```bash
scrcpy --always-on-top
```

<a id="fullscreen"></a>
## 全屏

应用可以直接以全屏模式启动：

```bash
scrcpy --fullscreen
scrcpy -f   # 简写形式
```

之后可以通过 <kbd>MOD</kbd>+<kbd>f</kbd> 或 <kbd>F11</kbd> 动态切换全屏模式（参见[快捷键](shortcuts.md)）。


<a id="disable-screensaver"></a>
## 禁用屏幕保护程序

默认情况下，_scrcpy_ 不会阻止电脑启动屏幕保护程序。要阻止：

```bash
scrcpy --disable-screensaver
```


<a id="render-fit"></a>
## 渲染适配

默认情况下，视频流使用[信箱模式][letterbox]渲染：在保持宽高比的同时，让内容尽可能适配窗口。

对于[弹性显示器][flex displays]，显示尺寸会持续调整以匹配窗口，因此渲染适配方式为 _unscaled_：内容不缩放。

也可以将内容_拉伸_以填满窗口，同时不保持宽高比（`--render-fit=stretched`）。

```bash
scrcpy --render-fit=letterbox  # 默认
scrcpy --render-fit=unscaled   # 弹性显示器的默认值
scrcpy --render-fit=stretched
```

[letterbox]: https://en.wikipedia.org/wiki/Letterboxing_(filming)
[flex displays]: virtual-display.md#flex-display
