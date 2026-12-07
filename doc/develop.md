<a id="develop"></a>
# scrcpy 开发者文档

<a id="overview"></a>
## 概述

应用程序由两部分组成：

- 运行在 Android 设备上的服务端（`scrcpy-server`）；
- 运行在电脑上的客户端（`scrcpy.exe`）。

客户端负责将服务端推送到设备并启动它。

客户端与服务端通过相互独立的 socket 传输视频、音频和控制数据。可以关闭其中任意一种，但不能全部关闭，因此实际会建立 1 至 3 个 socket。

服务端会先在第一个 socket 上发送设备名称（用于 scrcpy 窗口标题），之后每个 socket 只承担各自的工作。客户端和服务端都会为每个 socket 使用独立线程完成读写。

启用视频后，服务端会发送设备屏幕的原始视频流（默认 H.264），并在每个数据包前附加头部。客户端解码视频帧后会尽快显示，默认不缓冲；如果指定 `--video-buffer=delay`，则会引入缓冲。这样可以尽量降低延迟。设备旋转由服务端处理，客户端只关心收到的视频帧尺寸。

启用音频后，服务端会发送设备音频输出的原始音频流（默认 OPUS）；如果指定 `--audio-source=mic`，则改为发送麦克风输入。客户端解码音频流，并通过维持平均缓冲来控制延迟。scrcpy 2.0 发布时的[博客文章][scrcpy2]对音频功能有更详细的说明。

启用控制后，客户端会捕获相关的键盘和鼠标事件并发送到服务端，由服务端注入设备。控制 socket 是唯一双向使用的连接：输入事件从客户端发往设备；设备剪贴板变化时，新内容会从设备发往客户端，从而实现无缝复制粘贴。

[scrcpy2]: https://blog.rom1v.com/2023/03/scrcpy-2-0-with-audio/

客户端与服务端的角色是按应用层职责划分的：

- 服务端提供视频和音频流，并处理客户端请求；
- 客户端通过服务端控制设备。

但默认情况下（未设置 `--force-adb-forward` 时），网络层角色会反过来：

- 客户端先打开服务端 socket 并监听端口，然后启动服务端；
- 服务端再连接到客户端。

这种角色反转可以避免轮询，并消除竞态条件导致的连接失败。

<a id="server"></a>
## 服务端

<a id="privileges"></a>
### 权限

捕获屏幕需要相应权限，这些权限由 `shell` 用户获得。

服务端是一个 Java 应用程序，包含 [`public static void main(String... args)`][main] 入口，针对 Android 框架编译，并以 `shell` 用户在 Android 设备上运行。

[main]: https://github.com/Genymobile/scrcpy/blob/19057b48afb9d5388bd143c6f885008f48055552/server/src/main/java/com/genymobile/scrcpy/Server.java#L212

运行这样的 Java 应用时，类文件必须先进行 [_dex_ 处理][dex]，通常会生成 `classes.dex`。如果入口类为 `my.package.MainClass`，编译结果为 `classes.dex`，并且已推送到设备的 `/data/local/tmp`，可以这样启动：

    adb shell CLASSPATH=/data/local/tmp/classes.dex app_process / my.package.MainClass

`/data/local/tmp` 适合放置服务端：`shell` 用户可以读写该目录，但其他应用不能写入，因此恶意应用无法在客户端执行服务端前将其替换。

`app_process` 除原始 _dex_ 文件外，也接受包含 `classes.dex` 的 _jar_ 文件（例如 [APK]）。为了简化构建并利用 Gradle，服务端会构建为未签名 APK，再重命名为 `scrcpy-server.jar`。

[dex]: https://en.wikipedia.org/wiki/Dalvik_(software)
[apk]: https://en.wikipedia.org/wiki/Android_application_package

<a id="hidden-methods"></a>
### 隐藏方法

虽然服务端是针对 Android 框架编译的，但 Android 框架中的[隐藏][hidden]方法和类不能直接访问，而且不同 Android 版本的实现可能不同。

这些隐藏组件可以通过反射调用。与隐藏组件通信的功能由 [_wrapper_ 类][wrappers]和 [AIDL] 提供。

[hidden]: https://stackoverflow.com/a/31908373/1987178
[wrappers]: https://github.com/Genymobile/scrcpy/tree/master/server/src/main/java/com/genymobile/scrcpy/wrappers
[aidl]: https://github.com/Genymobile/scrcpy/tree/master/server/src/main/aidl

<a id="execution"></a>
### 启动方式

客户端大致通过以下命令启动服务端：

```bash
adb push scrcpy-server /data/local/tmp/scrcpy-server.jar
adb forward tcp:27183 localabstract:scrcpy
adb shell CLASSPATH=/data/local/tmp/scrcpy-server.jar app_process / com.genymobile.scrcpy.Server 5.0.1
```

第一个参数（示例中的 `5.0.1`）是客户端版本。客户端与服务端版本必须完全一致，否则服务端会拒绝运行。客户端和服务端之间的协议可能随版本变化（参见下文的[协议](#protocol)），既不保证向后兼容，也不保证向前兼容。使用不同版本没有实际意义。这项检查可以及时发现误用旧版或新版服务端等配置错误。

版本参数之后可以传入任意数量的 `key=value` 参数，参数顺序不影响结果。可用键及其值类型可查看[服务端][server-options]和[客户端][client-options]代码。

[server-options]: https://github.com/Genymobile/scrcpy/blob/19057b48afb9d5388bd143c6f885008f48055552/server/src/main/java/com/genymobile/scrcpy/Options.java#L339
[client-options]: https://github.com/Genymobile/scrcpy/blob/19057b48afb9d5388bd143c6f885008f48055552/app/src/server.c#L265

例如执行 `scrcpy -m1920 --no-audio` 时，服务端启动命令大致如下：

```bash
# scid 是用于区分同一设备上多个客户端的随机标识
adb shell CLASSPATH=/data/local/tmp/scrcpy-server.jar app_process / com.genymobile.scrcpy.Server 5.0.1 scid=12345678 log_level=info audio=false max_size=1920
```

<a id="components"></a>
### 组件

服务端启动后会在主线程执行 [`main()`][main]。该方法解析参数、与客户端建立连接，并启动以下组件：

- **视频流组件**：捕获屏幕，在视频线程中通过 _video_ socket 发送编码后的视频包；
- **音频流组件**：使用多个线程捕获原始音频包，将其交给编码器，再通过 _audio_ socket 发送编码后的音频包；
- **控制器**：一个线程从 _control_ socket 读取控制消息（通常是输入事件），另一个线程通过同一个 socket 发送设备消息（例如向客户端发送设备剪贴板内容）。因此 _control_ socket 是双向的，而 _video_ 和 _audio_ socket 只单向传输。

<a id="screen-video-encoding"></a>
### 屏幕视频编码

屏幕捕获由 [`ScreenCapture`] 管理，视频编码由 [`SurfaceEncoder`] 完成。

视频通过 [`MediaCodec`] API 编码。编码器读取与显示画面关联的 `Surface`，并将编码后的数据包通过 _video_ socket 发送给客户端。

[`ScreenCapture`]: https://github.com/Genymobile/scrcpy/blob/19057b48afb9d5388bd143c6f885008f48055552/server/src/main/java/com/genymobile/scrcpy/video/ScreenCapture.java
[`SurfaceEncoder`]: https://github.com/Genymobile/scrcpy/blob/19057b48afb9d5388bd143c6f885008f48055552/server/src/main/java/com/genymobile/scrcpy/video/SurfaceEncoder.java
[`MediaCodec`]: https://developer.android.com/reference/android/media/MediaCodec.html

设备旋转或折叠时，编码会话会重置并重新启动。

只有画面发生变化时才会生成新帧，从而避免发送不必要的帧。但默认行为会产生两个问题：

- 启动后如果屏幕没有变化，不会发送任何帧；
- 快速动态变化结束后，最后一帧的画质可能较差。

通过 [`KEY_REPEAT_PREVIOUS_FRAME_AFTER`][repeat-flag] 标志，可以[解决][repeat]这两个问题。

[repeat]: https://github.com/Genymobile/scrcpy/blob/19057b48afb9d5388bd143c6f885008f48055552/server/src/main/java/com/genymobile/scrcpy/video/SurfaceEncoder.java#L313-L314
[repeat-flag]: https://developer.android.com/reference/android/media/MediaFormat.html#KEY_REPEAT_PREVIOUS_FRAME_AFTER

<a id="audio-encoding"></a>
### 音频编码

类似地，音频通过 [`AudioRecord`] [捕获][captured]，并通过 [`MediaCodec`] 的异步 API [编码][encoded]。

介绍音频功能的[博客文章][scrcpy2]提供了更多细节。

[captured]: https://github.com/Genymobile/scrcpy/blob/19057b48afb9d5388bd143c6f885008f48055552/server/src/main/java/com/genymobile/scrcpy/audio/AudioDirectCapture.java
[encoded]: https://github.com/Genymobile/scrcpy/blob/19057b48afb9d5388bd143c6f885008f48055552/server/src/main/java/com/genymobile/scrcpy/audio/AudioEncoder.java
[`AudioRecord`]: https://developer.android.com/reference/android/media/AudioRecord

<a id="input-events-injection"></a>
### 输入事件注入

客户端发送的控制消息由 [`Controller`] 在独立线程中接收。输入事件包括：

- 按键码（参见 [`KeyEvent`]）；
- 文本（部分特殊字符无法直接通过按键码处理）；
- 鼠标移动和点击；
- 鼠标滚轮；
- 其他命令（例如点亮屏幕或复制剪贴板）。

部分事件需要通过隐藏方法 [`InputManager.injectInputEvent()`] 注入系统。

[`Controller`]: https://github.com/Genymobile/scrcpy/blob/19057b48afb9d5388bd143c6f885008f48055552/server/src/main/java/com/genymobile/scrcpy/control/Controller.java
[`KeyEvent`]: https://developer.android.com/reference/android/view/KeyEvent.html
[`MotionEvent`]: https://developer.android.com/reference/android/view/MotionEvent.html
[`InputManager.injectInputEvent()`]: https://github.com/Genymobile/scrcpy/blob/19057b48afb9d5388bd143c6f885008f48055552/server/src/main/java/com/genymobile/scrcpy/wrappers/InputManager.java#L48

<a id="client"></a>
## 客户端

Windows 64 位（x86_64）客户端基于 [SDL]，由 SDL 提供界面、输入事件、线程等公共 API。视频和音频流由 [FFmpeg] 解码；Windows 64 位构建可使用 FFmpeg 的 D3D11VA 硬件解码。

[SDL]: https://www.libsdl.org
[ffmpeg]: https://ffmpeg.org/

<a id="initialization"></a>
### 初始化

客户端解析命令行参数后，会进入两条代码路径之一：

- scrcpy 普通模式（[`scrcpy.c`]）；
- scrcpy [OTG 模式](otg.md)（[`scrcpy_otg.c`]）。

[run]: https://github.com/Genymobile/scrcpy/blob/19057b48afb9d5388bd143c6f885008f48055552/app/src/main.c#L93
[`scrcpy.c`]: https://github.com/Genymobile/scrcpy/blob/19057b48afb9d5388bd143c6f885008f48055552/app/src/scrcpy.c#L305-L306
[`scrcpy_otg.c`]: https://github.com/Genymobile/scrcpy/blob/19057b48afb9d5388bd143c6f885008f48055552/app/src/usb/scrcpy_otg.c#L61-L62

本文后续内容默认使用普通模式，OTG 模式请直接阅读源码。

启动时，客户端会：

- 打开 _video_、_audio_ 和 _control_ socket；
- 将服务端推送到设备并启动；
- 初始化解复用器、解码器、录制器等组件。

<a id="video-and-audio-streams"></a>
### 视频和音频流

根据传给 `scrcpy` 的参数，客户端会启用部分组件。视频和音频组件概览如下：

```text
                                      decoder --- display
                                    /
          VIDEO ---> demuxer ------<
                                    \
                                      recorder

                                      decoder --- audio player
                                    /
          AUDIO ---> demuxer ------<
                                    \
                                      recorder
```

_解复用器_ 负责提取视频和音频数据包，例如读取头部、按照正确的边界把视频流拆分为数据包等。

解复用后的数据包可以交给 _解码器_（每种流一个，用于生成帧），也可以交给录制器（同时接收视频和音频流，写入单个文件）。数据包在设备端由 `MediaCodec` 编码；录制时，客户端会以异步方式将其 _复用_ 到 MKV 或 MP4 容器。

视频帧会送到屏幕，在 scrcpy 窗口中渲染。音频“帧”（解码后的采样数组）会送到音频播放器。

<a id="controller"></a>
### 控制器

_控制器_ 负责向设备发送 _控制消息_，运行在独立线程中，避免主线程执行 I/O。

_输入管理器_ 在主线程收到 SDL 事件后创建相应的 _控制消息_，负责将 SDL 事件转换为 Android 事件，再把消息放入控制器维护的队列。控制器在自己的线程中取出消息，序列化后发送到设备。

<a id="protocol"></a>
## 协议

客户端与服务端之间的协议属于 _内部协议_，可能因任何原因随时变化。socket 数量、打开顺序、网络数据格式等内容都可能随版本变化。客户端必须使用版本完全匹配的服务端。

本节描述 scrcpy 5.0.1 的当前协议。

<a id="connection"></a>
### 连接

客户端首先建立 adb 隧道：

```bash
# 默认使用反向重定向：电脑监听，设备连接
adb reverse localabstract:scrcpy_<SCID> tcp:27183

# 回退方案（或设置 --force-adb-forward 时）使用正向重定向：
# 设备监听，电脑连接
adb forward tcp:27183 localabstract:scrcpy_<SCID>
```

`<SCID>` 是一个 31 位随机数，用于避免同一设备上多个 scrcpy 实例同时启动时发生冲突。

然后最多按以下顺序打开 3 个 socket：

- _video_ socket；
- _audio_ socket；
- _control_ socket。

每项都可以被直接或间接关闭，分别对应 `--no-video`、`--no-audio` 和 `--no-control`。例如设置 `--no-audio` 后，会先打开 _video_ socket，再打开 _control_ socket。

在第一个打开的 socket 上，如果隧道使用 _正向重定向_，设备会向客户端发送一个[占位字节][dummy byte]。只要 adb 正向重定向存在，即使设备端没有进程监听，客户端连接也可能成功，因此这个字节用于检测连接错误。

仍然在这个 _第一个_ socket 上，设备会向客户端发送[元数据][device meta]。目前只有设备名称，用作窗口标题，将来可能增加其他字段。

[dummy byte]: https://github.com/Genymobile/scrcpy/blob/19057b48afb9d5388bd143c6f885008f48055552/server/src/main/java/com/genymobile/scrcpy/device/DesktopConnection.java#L70
[device meta]: https://github.com/Genymobile/scrcpy/blob/19057b48afb9d5388bd143c6f885008f48055552/server/src/main/java/com/genymobile/scrcpy/device/DesktopConnection.java#L155

如需了解细节，可以阅读[客户端][client-connection]和[服务端][server-connection]的实现。

[client-connection]: https://github.com/Genymobile/scrcpy/blob/19057b48afb9d5388bd143c6f885008f48055552/app/src/server.c#L604-L605
[server-connection]: https://github.com/Genymobile/scrcpy/blob/19057b48afb9d5388bd143c6f885008f48055552/server/src/main/java/com/genymobile/scrcpy/device/DesktopConnection.java#L56

之后，每个 socket 会用于其对应的数据流。

<a id="video-and-audio"></a>
### 视频和音频

在 _video_ 和 _audio_ socket 上，设备会先发送编解码器 ID（`u32`）。

有效的 _视频_ 编解码器 ID 为：

- `"h264"`（`0x68323634`）
- `"h265"`（`0x68323635`）
- `"av1"`（`0x00617631`）
- `"vp8"`（`0x00767038`）
- `"vp9"`（`0x00767039`）

有效的 _音频_ 编解码器 ID 为：

- `"opus"`（`0x6F707573`）
- `"aac"`（`0x00616163`）
- `"flac"`（`0x666C6163`）
- `"raw"`（`0x00726177`）

对于 _视频_ 流，每次捕获会话（设备旋转时也会开始新会话）都会发送一个 12 字节的 _会话包_：

```text
     byte 0   byte 1   byte 2   byte 3
    10000000 00000000 00000000 0000000R
    ^<------------------------------->^
    |               padding           |
     `- session packet flag            `- client resized flag

     byte 4   byte 5   byte 6   byte 7   byte 8   byte 9   byte 10  byte 11
    ........ ........ ........ ........ ........ ........ ........ ........
    <---------------------------------> <--------------------------------->
                video width                         video height
```

“客户端调整尺寸”标志用于 _flex 显示_，表示由于客户端尺寸调整请求，帧尺寸发生了变化（参见 [#6772]）。

[#6772]: https://github.com/Genymobile/scrcpy/pull/6772

_音频_ 流不包含 _会话包_。

随后发送 _媒体包_。每个媒体包包含 `MediaCodec` 生成的负载，并在前面附加 12 字节的[帧头][frame header]：

- 媒体包标志（`u1`）；
- 配置包标志（`u1`）；
- 关键帧标志（`u1`）；
- PTS（`u61`）；
- 数据包大小（`u32`）。

帧头结构如下：

```text
    [. . . . . . . .|. . . .]. . . . . . . . . . . . . . . ...
     <-------------> <-----> <-----------------------------...
           PTS        packet        raw packet
                       size
     <--------------------->
           frame header

PTS 的最高位用于表示数据包标志：

     byte 0   byte 1   byte 2   byte 3   byte 4   byte 5   byte 6   byte 7
    0CK..... ........ ........ ........ ........ ........ ........ ........
    ^^^<------------------------------------------------------------------>
    |||                                PTS
    || `- key frame
    | `-- config packet
     `--- media packet flag

     byte 8   byte 9   byte 10  byte 11
    ........ ........ ........ ........ ........ ........ . . .
    <---------------------------------> <---------------- . . .
               packet size                       raw packet

```

通过首字节的最高位区分 _会话包_ 和 _媒体包_。

[frame header]: https://github.com/Genymobile/scrcpy/blob/19057b48afb9d5388bd143c6f885008f48055552/server/src/main/java/com/genymobile/scrcpy/device/Streamer.java#L107

<a id="controls"></a>
### 控制消息

控制消息通过自定义二进制协议传输。

该协议目前只能通过两端测试中的序列化与反序列化用例来了解：

- `ControlMessage`（客户端到设备）：[序列化](https://github.com/Genymobile/scrcpy/blob/master/app/tests/test_control_msg_serialize.c)
  | [反序列化](https://github.com/Genymobile/scrcpy/blob/master/server/src/test/java/com/genymobile/scrcpy/control/ControlMessageReaderTest.java)
- `DeviceMessage`（设备到客户端）：[序列化](https://github.com/Genymobile/scrcpy/blob/master/server/src/test/java/com/genymobile/scrcpy/control/DeviceMessageWriterTest.java)
  | [反序列化](https://github.com/Genymobile/scrcpy/blob/master/app/tests/test_device_msg_deserialize.c)

<a id="standalone-server"></a>
## 独立服务端

虽然服务端主要为 scrcpy 客户端设计，但任何实现相同协议的客户端都可以使用它。

为便于生成原始数据流，服务端提供了一些[专用选项][server-specific options]：

- `send_device_meta=false`：不在 _第一个_ socket 上发送设备元数据（实际内容为设备名称）；
- `send_frame_meta=false`：不发送每个数据包前的 12 字节帧头；
- `send_dummy_byte=false`：不发送正向连接中的占位字节；
- `send_stream_meta=false`：不发送编解码器和视频尺寸元数据；
- `raw_stream=true`：关闭以上全部附加数据。

[server-specific options]: https://github.com/Genymobile/scrcpy/blob/19057b48afb9d5388bd143c6f885008f48055552/server/src/main/java/com/genymobile/scrcpy/Options.java#L542-L562

例如，可以通过 TCP socket 暴露原始 H.264 视频流：

```bash
adb push scrcpy-server-v5.0.1 /data/local/tmp/scrcpy-server-manual.jar
adb forward tcp:1234 localabstract:scrcpy
adb shell CLASSPATH=/data/local/tmp/scrcpy-server-manual.jar `
    app_process / com.genymobile.scrcpy.Server 5.0.1 `
    tunnel_forward=true audio=false control=false cleanup=false `
    raw_stream=true max_size=1920
```

客户端连接 TCP 端口 1234 后，设备就会开始发送视频。例如可以用 VLC 播放视频，但延迟会非常高，详情参见[此说明][vlc-0latency]：

```bash
vlc -Idummy --demux=h264 --network-caching=0 tcp://localhost:1234
```

[vlc-0latency]: https://code.videolan.org/rom1v/vlc/-/merge_requests/20

<a id="hack"></a>
## 开发与调试

更多细节请直接阅读源码。

如果发现缺陷或有新想法，欢迎先讨论，再提交贡献。

<a id="debug-the-server"></a>
### 调试服务端

客户端启动时会自动把服务端推送到设备。

如需调试服务端，可在配置阶段启用调试器：

```bash
meson setup x -Dserver_debugger=true
# 如果 x 已配置，也可以直接修改配置
meson configure x -Dserver_debugger=true
```

重新编译并运行 scrcpy。

在 Android 11 以下，服务端会在设备上监听 5005 端口并等待调试器。请把该端口转发到电脑：

```bash
adb forward tcp:5005 tcp:5005
```

在 Android 11 及以上，先找到正在监听的进程：

```bash
adb jdwp
# 按 Ctrl+C 中断
```

然后转发该进程的 PID：

```bash
adb forward tcp:5005 jdwp:XXXX  # 将 XXXX 替换为实际 PID
```

在 Android Studio 中，依次选择 _Run_ > _Debug_ > _Edit configurations..._。在左侧点击 `+`，选择 _Remote_，填写：

- Host：`localhost`
- Port：`5005`

最后点击 _Debug_。
