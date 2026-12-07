<a id="video"></a>
# 视频

<a id="source"></a>
## 视频来源

默认情况下，scrcpy 会投屏设备屏幕。

也可以改为采集设备摄像头。

详情参见专门的[摄像头](camera.md)页面。


<a id="size"></a>
## 尺寸

默认情况下，scrcpy 会尝试按 Android 设备分辨率投屏。

为了提升性能，可能需要使用较低的分辨率投屏。要将宽度和高度都限制在某个最大值以内（本例为 1024）：

```bash
scrcpy --max-size=1024
scrcpy -m 1024   # 简写形式
```

另一个维度会按 Android 设备的宽高比计算（弹性显示器除外）。因此，1920×1080 的设备会以 1024×576 投屏。

如果编码失败，scrcpy 会自动尝试较低的分辨率（除非启用了 `--no-downsize-on-error`）。

对于摄像头投屏，`--max-size` 会用于从可用分辨率中选择摄像头源尺寸。

尺寸会按编码器要求的 _对齐值_ 取整。对齐值是 2 的幂（1、2、4、8 或 16），视频宽度和高度必须是它的倍数。

可以将对齐值强制设为某个最小值。例如，强制宽度和高度为 8 的倍数：

```bash
scrcpy --min-size-alignment=8
```


<a id="bit-rate"></a>
## 比特率

默认视频比特率为 8 Mbps。要修改：

```bash
scrcpy --video-bit-rate=2M
scrcpy --video-bit-rate=2000000  # 等价
scrcpy -b 2M                     # 简写形式
```


<a id="frame-rate"></a>
## 帧率

可以限制采集帧率：

```bash
scrcpy --max-fps=15
```

实际采集帧率可以输出到控制台：

```bash
scrcpy --print-fps
```

也可以随时通过 <kbd>MOD</kbd>+<kbd>i</kbd> 启用或禁用（参见[快捷键](shortcuts.md)）。

帧率本身是可变的：只有屏幕内容变化时才会生成新帧。例如，如果在设备上以 24 fps 播放全屏视频，scrcpy 中的帧率不应超过 24 fps。


<a id="codec"></a>
## 编解码器

可以选择视频编解码器，可用值为 `h264`（默认）、`h265`、`av1`、`vp8` 和 `vp9`：

```bash
scrcpy --video-codec=h264  # 默认
scrcpy --video-codec=h265
scrcpy --video-codec=av1
scrcpy --video-codec=vp8
scrcpy --video-codec=vp9
```

H.265 可能提供更好的画质，但 H.264 应具有更低的延迟。当前 Android 设备上的 AV1 编码器并不常见。

如需高级用法，例如向 [`MediaFormat`] 传递任意参数，请查看 manpage 或 `scrcpy --help` 中的 `--video-codec-options`。

[`MediaFormat`]: https://developer.android.com/reference/android/media/MediaFormat


<a id="encoder"></a>
## 编码器

设备上可能提供多个编码器，可以这样列出：

```bash
scrcpy --list-encoders
```

有时默认编码器可能存在问题，甚至会崩溃，此时可以尝试其他编码器：

```bash
scrcpy --video-codec=h264 --video-encoder=OMX.qcom.video.encoder.avc
```


<a id="hardware-decoding"></a>
## 硬件解码

视频流在电脑上解码。默认使用第一个可用的硬件解码器；否则使用软件解码。

可以显式配置硬件解码：

```bash
scrcpy --hwdec=auto      # 尽可能使用硬件解码（默认）
scrcpy --hwdec=disabled  # 软件解码
scrcpy --hwdec=d3d11va   # D3D11VA，Windows 64 位
```

只有在启用视频播放时才支持硬件解码。

Windows 64 位构建使用 `d3d11va` 硬件解码器。使用 `--hwdec=auto` 时，如果硬件解码器无法解码视频流，FFmpeg 会回退到软件解码；如果显式指定 `--hwdec=d3d11va`，失败时会直接报错。

<a id="orientation"></a>
## 屏幕方向

可以在三个不同层面应用方向：

 - [快捷键](shortcuts.md) <kbd>MOD</kbd>+<kbd>r</kbd> 会请求设备在竖屏和横屏之间切换（如果当前应用不支持请求的方向，可能会拒绝）。
 - `--capture-orientation` 修改投屏方向，即从设备发送到电脑的视频方向。它会影响录制结果。
 - `--orientation` 在客户端应用，会影响显示和录制。对于显示，可以通过[快捷键](shortcuts.md)动态修改。

要以特定方向采集视频：

```bash
scrcpy --capture-orientation=0
scrcpy --capture-orientation=90       # 顺时针 90°
scrcpy --capture-orientation=180      # 180°
scrcpy --capture-orientation=270      # 顺时针 270°
scrcpy --capture-orientation=flip0    # hflip
scrcpy --capture-orientation=flip90   # hflip + 顺时针 90°
scrcpy --capture-orientation=flip180  # hflip + 180°
scrcpy --capture-orientation=flip270  # hflip + 顺时针 270°
```

可以使用 `@` 锁定采集方向，使物理旋转设备时不改变采集视频的方向：

```bash
scrcpy --capture-orientation=@         # 锁定为初始方向
scrcpy --capture-orientation=@0        # 锁定为 0°
scrcpy --capture-orientation=@90       # 锁定为顺时针 90°
scrcpy --capture-orientation=@180      # 锁定为 180°
scrcpy --capture-orientation=@270      # 锁定为顺时针 270°
scrcpy --capture-orientation=@flip0    # 锁定为 hflip
scrcpy --capture-orientation=@flip90   # 锁定为 hflip + 顺时针 90°
scrcpy --capture-orientation=@flip180  # 锁定为 hflip + 180°
scrcpy --capture-orientation=@flip270  # 锁定为 hflip + 顺时针 270°
```

采集方向变换在 `--crop` 之后、`--angle` 之前应用。

要在客户端调整视频方向：

```bash
scrcpy --orientation=0
scrcpy --orientation=90       # 顺时针 90°
scrcpy --orientation=180      # 180°
scrcpy --orientation=270      # 顺时针 270°
scrcpy --orientation=flip0    # hflip
scrcpy --orientation=flip90   # hflip + 顺时针 90°
scrcpy --orientation=flip180  # vflip（hflip + 180°）
scrcpy --orientation=flip270  # hflip + 顺时针 270°
```

如有需要，可以通过 `--display-orientation` 和 `--record-orientation` 分别设置显示和录制方向。

录制文件中的旋转会通过向 MP4 或 MKV 目标文件写入显示变换实现。不支持翻转，因此录制时只允许前四个值。


<a id="angle"></a>
## 角度

要以自定义角度（单位为度，顺时针）旋转视频内容：

```bash
scrcpy --angle=23
```

旋转中心为可见区域的中心。

该变换在 `--crop` 和 `--capture-orientation` 之后应用。


<a id="crop"></a>
## 裁剪

可以裁剪设备屏幕，只投屏屏幕的一部分。

例如，只投屏 Oculus Go 的一只眼睛：

```bash
scrcpy --crop=1224:1440:0:0   # 在偏移 (0,0) 处裁剪 1224x1440
```

这些值以设备自然方向表示（手机为竖屏，平板为横屏）。

裁剪在 `--capture-orientation` 和 `--angle` 之前执行。

对于屏幕投屏，`--max-size` 在裁剪后应用。对于摄像头，`--max-size` 先应用（因为它选择源尺寸，而不是调整内容大小）。


<a id="display"></a>
## 显示器

如果 Android 设备有多个显示器，可以选择要投屏的显示器：

```bash
scrcpy --display-id=1
```

可以通过以下命令获取显示器 ID 列表：

```bash
scrcpy --list-displays
```

只有当设备至少运行 Android 10 时，才能控制副显示器（否则会以只读方式投屏）。

也可以创建[虚拟显示器](virtual-display.md)。


<a id="buffering"></a>
## 缓冲

默认情况下不会缓冲视频，以获得尽可能低的延迟。

可以增加缓冲来延迟视频流，补偿抖动，从而获得更流畅的播放效果（参见 [#2464]）。

[#2464]: https://github.com/Genymobile/scrcpy/issues/2464

视频和音频播放可以分别配置缓冲：

```bash
scrcpy --video-buffer=50     # 为视频播放增加 50ms 缓冲
scrcpy --audio-buffer=200    # 为音频播放设置 200ms 缓冲
```

<a id="no-playback"></a>
## 不播放

可以在不于电脑上播放视频或音频的情况下采集 Android 设备。该选项适用于[录制](recording.md)场景：

```bash
scrcpy --record=file.mkv --no-playback
# 按 Ctrl+C 中断
```

也可以分别禁用视频和音频播放：

```bash
# 同时录制视频和音频，但只播放视频
scrcpy --record=file.mkv --no-audio-playback
```

<a id="no-video"></a>
## 不传输视频

要完全禁用视频转发，只转发音频：

```bash
scrcpy --no-video
```
