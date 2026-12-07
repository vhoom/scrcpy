<a id="recording"></a>
# 录制

要在投屏时录制视频和音频流：

```bash
scrcpy --record=file.mp4
scrcpy -r file.mkv
```

只录制视频：

```bash
scrcpy --no-audio --record=file.mp4
```

只录制音频：

```bash
scrcpy --no-video --record=file.opus
scrcpy --no-video --audio-codec=aac --record=file.aac
scrcpy --no-video --audio-codec=flac --record=file.flac
scrcpy --no-video --audio-codec=raw --record=file.wav
# opus、aac 和 flac 也支持 .m4a/.mp4 和 .mka/.mkv
```

时间戳在设备上采集，因此[数据包延迟变化][packet delay variation]不会影响录制文件，文件始终干净（前提是使用 `--record`，而不是在电脑上采集 scrcpy 窗口和音频输出）。

[packet delay variation]: https://en.wikipedia.org/wiki/Packet_delay_variation


<a id="format"></a>
## 格式

视频和音频流在设备上编码，但在客户端复用。支持多种格式（容器）：

 - MP4（`.mp4`、`.m4a`、`.aac`）
 - Matroska（`.mkv`、`.mka`）
 - OPUS（`.opus`）
 - FLAC（`.flac`）
 - WAV（`.wav`）

容器会根据文件名自动选择。

也可以显式选择容器（此时文件名不必以已知扩展名结尾）：

```bash
scrcpy --record=file --record-format=mkv
```


<a id="rotation"></a>
## 旋转

可以录制旋转后的视频。参见[视频方向](video.md#orientation)。


<a id="no-playback"></a>
## 不播放

要在录制时禁用播放和控制：

```bash
scrcpy --no-playback --no-control --record=file.mp4
```

也可以分别禁用视频和音频播放：

```bash
# 同时录制视频和音频，但只播放视频
scrcpy --record=file.mkv --no-audio-playback
```

还要禁止显示窗口：

```bash
scrcpy --no-playback --no-window --record=file.mp4
# 按 Ctrl+C 中断录制
```

<a id="time-limit"></a>
## 时间限制

要限制录制时间：

```bash
scrcpy --record=file.mkv --time-limit=20  # 单位为秒
```

`--time-limit` 选项不只适用于录制，也会影响普通投屏：

```bash
scrcpy --time-limit=20
```
