<a id="audio"></a>
# 音频

Android 11 或更高版本的设备支持音频转发，并且默认启用：

 - 对于 **Android 12 或更高版本**，开箱即用。
 - 对于 **Android 11**，启动 scrcpy 时需要确保设备屏幕已解锁。系统会短暂显示一个假弹窗，使系统认为 shell 应用位于前台。否则音频采集会失败。
 - 对于 **Android 10 或更早版本**，无法采集音频，因此会自动禁用。

如果音频采集失败，投屏会继续，但只保留视频（由于音频默认启用，因此不能在音频不可用时让整个 scrcpy 失败），除非设置了 `--require-audio`。


<a id="no-audio"></a>
## 不使用音频

要禁用音频：

```bash
scrcpy --no-audio
```

如果只想禁用音频播放，请参阅[不播放](video.md#no-playback)。

<a id="audio-only"></a>
## 仅音频

要只播放音频，请禁用视频和控制：

```bash
scrcpy --no-video --no-control
```

要在不显示窗口的情况下播放音频：

```bash
# --no-window 会隐式启用 --no-video 和 --no-control
scrcpy --no-window
# 按 Ctrl+C 中断
```

没有视频时，音频延迟通常不太关键，因此可以增加[缓冲](#buffering)来减少杂音：

```bash
scrcpy --no-video --audio-buffer=200
```

<a id="source"></a>
## 音频来源

默认情况下，scrcpy 会转发设备音频输出。

也可以改为采集设备麦克风：

```bash
scrcpy --audio-source=mic
```

例如，把设备当作录音笔，直接将采集内容录制到电脑：

```bash
scrcpy --audio-source=mic --no-video --no-playback --record=file.opus
```

可用的音频来源很多：

 - `output`（默认）：转发整个音频输出，同时禁用设备上的播放（对应 [`REMOTE_SUBMIX`](https://developer.android.com/reference/android/media/MediaRecorder.AudioSource#REMOTE_SUBMIX)）。
 - `playback`：采集音频播放内容（Android 应用可以选择退出，因此不一定能采集到全部输出）。
 - `mic`：采集麦克风（对应 [`MIC`](https://developer.android.com/reference/android/media/MediaRecorder.AudioSource#MIC)）。
 - `mic-unprocessed`：采集未经处理的麦克风原始声音（对应 [`UNPROCESSED`](https://developer.android.com/reference/android/media/MediaRecorder.AudioSource#UNPROCESSED)）。
 - `mic-camcorder`：采集针对视频录制调校的麦克风；如果可用，会使用与摄像头相同的方向（对应 [`CAMCORDER`](https://developer.android.com/reference/android/media/MediaRecorder.AudioSource#CAMCORDER)）。
 - `mic-voice-recognition`：采集针对语音识别调校的麦克风（对应 [`VOICE_RECOGNITION`](https://developer.android.com/reference/android/media/MediaRecorder.AudioSource#VOICE_RECOGNITION)）。
 - `mic-voice-communication`：采集针对语音通信调校的麦克风（例如可用时会利用回声消除或自动增益控制）（对应 [`VOICE_COMMUNICATION`](https://developer.android.com/reference/android/media/MediaRecorder.AudioSource#VOICE_COMMUNICATION)）。
 - `voice-call`：采集语音通话（对应 [`VOICE_CALL`](https://developer.android.com/reference/android/media/MediaRecorder.AudioSource#VOICE_CALL)）。
 - `voice-call-uplink`：只采集语音通话上行链路（对应 [`VOICE_UPLINK`](https://developer.android.com/reference/android/media/MediaRecorder.AudioSource#VOICE_UPLINK)）。
 - `voice-call-downlink`：只采集语音通话下行链路（对应 [`VOICE_DOWNLINK`](https://developer.android.com/reference/android/media/MediaRecorder.AudioSource#VOICE_DOWNLINK)）。
 - `voice-performance`：采集用于现场演出（卡拉 OK）处理的音频，包括麦克风和设备播放内容（对应 [`VOICE_PERFORMANCE`](https://developer.android.com/reference/android/media/MediaRecorder.AudioSource#VOICE_PERFORMANCE)）。

<a id="duplication"></a>
### 音频复制

还提供另一种设备音频采集方式（仅支持 Android 13 及以上）：

```bash
scrcpy --audio-source=playback
```

使用 `--audio-dup` 时，该音频来源可以在投屏的同时继续通过设备播放音频：

```bash
scrcpy --audio-source=playback --audio-dup
# 或简写为：
scrcpy --audio-dup  # 隐式启用 --audio-source=playback
```

不过，它要求 Android 13，并且 Android 应用可以选择退出（因此可能不会被采集）。


参见 [#4380](https://github.com/Genymobile/scrcpy/issues/4380)。


<a id="codec"></a>
## 编解码器

可以选择音频编解码器，可用值为 `opus`（默认）、`aac`、`flac` 和 `raw`（未压缩 PCM 16 位小端）：

```bash
scrcpy --audio-codec=opus  # 默认
scrcpy --audio-codec=aac
scrcpy --audio-codec=flac
scrcpy --audio-codec=raw
```

特别是，如果出现以下错误：

> Failed to initialize audio/opus, error 0xfffffffe

说明设备没有 Opus 编码器：请尝试 `scrcpy --audio-codec=aac`。

如需高级用法，例如向 [`MediaFormat`] 传递任意参数，请查看 manpage 或 `scrcpy --help` 中的 `--audio-codec-options`。

例如，要修改 [FLAC 压缩级别][FLAC compression level]：

```bash
scrcpy --audio-codec=flac --audio-codec-options=flac-compression-level=8
```

[`MediaFormat`]: https://developer.android.com/reference/android/media/MediaFormat
[FLAC compression level]: https://developer.android.com/reference/android/media/MediaFormat#KEY_FLAC_COMPRESSION_LEVEL


<a id="encoder"></a>
## 编码器

设备上可能提供多个编码器，可以这样列出：

```bash
scrcpy --list-encoders
```

要选择特定编码器：

```bash
scrcpy --audio-codec=opus --audio-encoder='c2.android.opus.encoder'
```


<a id="bit-rate"></a>
## 比特率

默认音频比特率为 128 Kbps。要修改：

```bash
scrcpy --audio-bit-rate=64K
scrcpy --audio-bit-rate=64000  # 等价
```

_该参数不适用于 RAW 音频编解码器（`--audio-codec=raw`）。_


<a id="buffering"></a>
## 缓冲

音频缓冲无法避免。它必须足够小，以保持可接受的延迟，同时又要足够大，以减少缓冲区欠载（欠载会导致声音出现杂音）。

默认缓冲区大小为 50ms，可以调整：

```bash
scrcpy --audio-buffer=40   # 小于默认值
scrcpy --audio-buffer=100  # 大于默认值
```

注意，该选项修改的是_目标_缓冲量。实际缓冲量可能无法达到目标值（特别是在频繁发生缓冲欠载时）。

如果你不操作设备（例如只是观看视频），可以将[视频](video.md#buffering)和音频的延迟都调高，以避免杂音并让播放更平滑：

```bash
scrcpy --video-buffer=200 --audio-buffer=200
```

还可以配置另一个音频缓冲（音频输出缓冲），默认值为 10ms。除非有充分理由，否则不要修改该设置（参见[声音机械化和杂音问题][#3793]）。例如：

```bash
scrcpy --audio-output-buffer=5
```

[#3793]: https://github.com/Genymobile/scrcpy/issues/3793
