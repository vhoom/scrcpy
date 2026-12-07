<a id="camera"></a>
# 摄像头

Android 12 或更高版本的设备支持摄像头投屏。

要采集摄像头而不是设备屏幕：

```bash
scrcpy --video-source=camera
```

默认情况下，[音频来源](audio.md#source)会自动切换为麦克风（等同于同时传入 `--audio-source=mic`）。

```bash
scrcpy --video-source=display  # 默认音频来源为 --audio-source=output
scrcpy --video-source=camera   # 默认音频来源为 --audio-source=mic
scrcpy --video-source=display --audio-source=mic    # 强制使用屏幕和麦克风
scrcpy --video-source=camera --audio-source=output  # 强制使用摄像头和设备音频输出
```

可以禁用音频：

```bash
# 完全不采集音频
scrcpy --video-source=camera --no-audio
scrcpy --video-source=camera --no-audio --record=file.mp4

# 采集并录制音频，但不播放
scrcpy --video-source=camera --no-audio-playback --record=file.mp4
```


<a id="list"></a>
## 列出摄像头

要列出可用摄像头（以及它们声明支持的有效尺寸和帧率）：

```bash
scrcpy --list-cameras
scrcpy --list-camera-sizes
```

_注意：尺寸和帧率只是声明值，并非在所有设备上都准确。某些值虽已声明却不受支持，而另一些虽未声明却实际可用。_


<a id="selection"></a>
## 选择摄像头

可以传入明确指定的摄像头 ID（通过 `--list-cameras` 获取）：

```bash
scrcpy --video-source=camera --camera-id=0
```

也可以让 scrcpy 自动选择摄像头：

```bash
scrcpy --video-source=camera                           # 使用第一个摄像头
scrcpy --video-source=camera --camera-facing=front     # 使用第一个前置摄像头
scrcpy --video-source=camera --camera-facing=back      # 使用第一个后置摄像头
scrcpy --video-source=camera --camera-facing=external  # 使用第一个外接摄像头
```

如果指定了 `--camera-id`，则禁止同时指定 `--camera-facing`（ID 已确定摄像头）：

```bash
scrcpy --video-source=camera --camera-id=0 --camera-facing=front  # 错误
```


<a id="size-selection"></a>
### 选择尺寸

可以传入明确的摄像头尺寸：

```bash
scrcpy --video-source=camera --camera-size=1920x1080
```

给定尺寸可以位于 `--list-camera-sizes` 列出的有效尺寸中，也可以是其他值（某些设备支持任意尺寸）：

```bash
scrcpy --video-source=camera --camera-size=1840x444
```

也可以自动选择一个已声明的有效尺寸（即 `list-camera-sizes` 列出的尺寸）。

支持两个约束条件：

 - `-m`/`--max-size`（与屏幕投屏共用），例如 `-m1920`；
 - `--camera-ar`，用于指定宽高比（`<num>:<den>`、`<value>` 或 `sensor`）。

示例：

```bash
scrcpy --video-source=camera                          # 使用最大宽度及对应的最大高度
scrcpy --video-source=camera -m1920                   # 使用不超过 1920 的最大宽度及对应的最大高度
scrcpy --video-source=camera --camera-ar=4:3          # 使用宽高比为 4:3（±10%）的最大尺寸
scrcpy --video-source=camera --camera-ar=1.6          # 使用宽高比为 1.6（±10%）的最大尺寸
scrcpy --video-source=camera --camera-ar=sensor       # 使用摄像头传感器宽高比（±10%）下的最大尺寸
scrcpy --video-source=camera -m1920 --camera-ar=16:9  # 使用不超过 1920、且最接近 16:9 的最大宽度
```

如果指定了 `--camera-size`，则禁止同时使用 `-m`/`--max-size` 和 `--camera-ar`（尺寸由显式值确定）：

```bash
scrcpy --video-source=camera --camera-size=1920x1080 -m3000  # 错误
```


<a id="rotation"></a>
## 旋转

要旋转采集的视频，请使用[视频方向](video.md#orientation)选项：

```bash
scrcpy --video-source=camera --camera-size=1920x1080 --orientation=90
```


<a id="frame-rate"></a>
## 帧率

默认情况下，摄像头按 Android 默认帧率（30 fps）采集。

要配置其他帧率：

```bash
scrcpy --video-source=camera --camera-fps=60
```


<a id="high-speed-capture"></a>
## 高速采集

Android 摄像头 API 还支持[高速采集模式][high speed]。

该模式仅限 `--list-camera-sizes` 中列出的特定分辨率和帧率。

```bash
scrcpy --video-source=camera --camera-size=1920x1080 --camera-high-speed --camera-fps=240
```

[high speed]: https://developer.android.com/reference/android/hardware/camera2/CameraConstrainedHighSpeedCaptureSession



<a id="torch"></a>
## 闪光灯

可以通过 `--camera-torch` 在启动时打开摄像头闪光灯：

```
scrcpy --video-source=camera --camera-torch
```

也可以分别使用 <kbd>MOD</kbd>+<kbd>t</kbd> 和 <kbd>MOD</kbd>+<kbd>Shift</kbd>+<kbd>t</kbd> 动态打开和关闭闪光灯。


<a id="zoom"></a>
## 缩放

可以通过 `--camera-zoom` 设置摄像头缩放：

```bash
scrcpy --video-source=camera --camera-zoom=1.5
```

也可以使用 <kbd>MOD</kbd>+<kbd>↑</kbd> _（上方向键）_ 和 <kbd>MOD</kbd>+<kbd>↓</kbd> _（下方向键）_ 动态调整缩放。
