> [!WARNING]
> **本 GitHub 仓库（<https://github.com/Genymobile/scrcpy>）是项目的唯一官方来源。请勿从随机网站下载发行版，即使其名称包含 `scrcpy`。**

# scrcpy（v5.0.1）

<img src="app/data/scrcpy.svg" width="128" height="128" alt="scrcpy" align="right" />

_发音为“**scr**een **c**o**py”_

本应用可通过 USB 或 [TCP/IP](doc/connection.md#tcpip-wireless) 投屏 Android 设备的画面和音频，并允许使用电脑的键盘和鼠标控制设备。它不需要设备的 _root_ 权限，也无需在设备上安装应用。本仓库当前仅面向 **Windows 64 位（x86_64）**，并提供图形界面。

[![Windows 64 位](https://img.shields.io/badge/Windows%2064--bit-download-blue?style=for-the-badge&logo=windows)](doc/windows.md)

主要优势：

 - **轻量**：原生投屏，只显示设备画面
 - **高性能**：根据设备性能可达 30～120 FPS
 - **高质量**：支持 1920×1080 或更高分辨率
 - **低延迟**：[35～70 毫秒][lowlatency]
 - **快速启动**：约 1 秒显示第一帧画面
 - **低侵入**：不会在 Android 设备上残留任何内容
 - **使用便利**：无需账号、没有广告、不需要联网
 - **自由开放**：免费且开源

[lowlatency]: https://github.com/Genymobile/scrcpy/pull/646

主要功能：

 - [音频转发](doc/audio.md)（Android 11+）
 - [录制](doc/recording.md)
 - [虚拟显示器](doc/virtual-display.md)
 - 在 [Android 设备屏幕关闭](doc/device.md#turn-screen-off) 时继续投屏
 - 双向[复制粘贴](doc/control.md#copy-paste)
 - 可配置[画质](doc/video.md)
 - [摄像头投屏](doc/camera.md)（Android 12+）
 - 模拟实体[键盘][hid-keyboard]和[鼠标][hid-mouse]（HID）
 - 支持[游戏手柄](doc/gamepad.md)
 - 支持 [OTG 模式](doc/otg.md)
 - 以及更多功能……

[hid-keyboard]: doc/keyboard.md#physical-keyboard-simulation
[hid-mouse]: doc/mouse.md#physical-mouse-simulation

## 前提条件

Android 设备至少需要 API 21（Android 5.0）。

[音频转发](doc/audio.md)需要 API 30 或更高版本（Android 11+）。

请确认已在设备上[启用 USB 调试][enable-adb]。

[enable-adb]: https://developer.android.com/studio/debug/dev-options#enable

部分设备（尤其是小米设备）可能显示以下错误：

```
Injecting input events requires the caller (or the source of the instrumentation, if any) to have the INJECT_EVENTS permission.
```

此时需要额外启用[一项设置][control] `USB debugging (Security Settings)`（此设置与 `USB debugging` 不是同一项），才能使用键盘和鼠标控制设备。启用后需要重启设备。

[control]: https://github.com/Genymobile/scrcpy/issues/70#issuecomment-373286323

在 [OTG 模式](doc/otg.md)下运行 scrcpy 不需要启用 USB 调试。


## 获取应用

 - [Windows 64 位](doc/windows.md)（阅读[安装和运行方法](doc/windows.md#run)）


## 重要提示

 - [降低分辨率](doc/video.md#size)通常可以显著提升性能
   （`scrcpy -m1024`）
 - [单击鼠标右键](doc/mouse.md#mouse-bindings)会触发 `BACK`
 - [单击鼠标中键](doc/mouse.md#mouse-bindings)会触发 `HOME`
 - <kbd>Alt</kbd>+<kbd>f</kbd> 可切换[全屏](doc/window.md#fullscreen)
 - 还有更多[快捷键](doc/shortcuts.md)


## 使用示例

scrcpy 提供大量选项，并将它们分页记录在[用户文档](#用户文档)中。以下仅列出一些常见示例。

 - 使用 H.265（画质更好）采集屏幕，将尺寸限制为 1920，帧率限制为 60 FPS，关闭音频，并通过模拟实体键盘控制设备：

    ```bash
    scrcpy --video-codec=h265 --max-size=1920 --max-fps=60 --no-audio --keyboard=uhid
    scrcpy --video-codec=h265 -m1920 --max-fps=60 --no-audio -K  # 短参数版本
    ```

 - 在新的虚拟显示器中启动 VLC（与设备主屏幕相互独立）：

    ```bash
    scrcpy --new-display=1920x1080 --start-app=org.videolan.vlc
    ```

 - 使用 H.265 和 16 Mbps 码率，在新的 _flex_ 虚拟显示器中启动 VLC，同时保持显示器常亮：

    ```bash
    scrcpy --new-display -x --keep-active --start-app=org.videolan.vlc --video-codec=h265 -b16M
    ```

 - 以 1920×1080 分辨率使用 H.265 录制设备摄像头（包含麦克风），并保存为 MP4 文件：

    ```bash
    scrcpy --video-source=camera --video-codec=h265 --camera-size=1920x1080 --record=file.mp4
    ```

 - 不投屏画面，仅通过模拟实体键盘和鼠标控制设备（无需 USB 调试）：

    ```bash
    scrcpy --otg
    ```

 - 使用连接到电脑的游戏手柄控制设备：

    ```bash
    scrcpy --gamepad=uhid
    scrcpy -G  # 短参数版本
    ```

## 用户文档

本应用提供大量功能和配置选项，具体说明见以下页面：

 - [连接](doc/connection.md)
 - [视频](doc/video.md)
 - [音频](doc/audio.md)
 - [控制](doc/control.md)
 - [键盘](doc/keyboard.md)
 - [鼠标](doc/mouse.md)
 - [游戏手柄](doc/gamepad.md)
 - [设备](doc/device.md)
 - [窗口](doc/window.md)
 - [录制](doc/recording.md)
 - [虚拟显示器](doc/virtual-display.md)
 - [隧道](doc/tunnels.md)
 - [OTG](doc/otg.md)
 - [摄像头](doc/camera.md)
 - [快捷键](doc/shortcuts.md)


## 相关资源

 - [常见问题](FAQ.md)
 - [翻译][wiki]（可能不是最新版本）
 - [构建说明](doc/build.md)
 - [开发者文档](doc/develop.md)
 - [验证发行版签名](doc/verify-release.md)

[wiki]: https://github.com/Genymobile/scrcpy/wiki


## 文章

- [scrcpy 介绍][article-intro]
- [scrcpy 现已支持无线投屏][article-tcpip]
- [支持音频的 scrcpy 2.0][article-scrcpy2]

[article-intro]: https://blog.rom1v.com/2018/03/introducing-scrcpy/
[article-tcpip]: https://www.genymotion.com/blog/open-source-project-scrcpy-now-works-wirelessly/
[article-scrcpy2]: https://blog.rom1v.com/2023/03/scrcpy-2-0-with-audio/

## 联系

如遇缺陷、希望请求新功能或有一般性问题，可以提交 [Issue][issue]。

提交缺陷报告前，请先阅读[常见问题](FAQ.md)，其中可能已有可直接采用的解决方案。

[issue]: https://github.com/Genymobile/scrcpy/issues

也可以通过以下渠道联系：

 - Reddit：[`r/scrcpy`](https://www.reddit.com/r/scrcpy)
 - BlueSky：[`@scrcpy.bsky.social`](https://bsky.app/profile/scrcpy.bsky.social)
 - Twitter：[`@scrcpy_app`](https://twitter.com/scrcpy_app)


## 捐赠

我是 [@rom1v](https://github.com/rom1v)，_scrcpy_ 的作者和维护者。

如果你喜欢这个应用，可以[支持我的开源工作][donate]：

 - [GitHub Sponsors](https://github.com/sponsors/rom1v)
 - [Liberapay](https://liberapay.com/rom1v/)
 - [PayPal](https://paypal.me/rom2v)

[donate]: https://blog.rom1v.com/about/#support-my-open-source-work

## 许可证

以下为项目使用的 Apache License 2.0 原始许可文本：

    Copyright (C) 2018 Genymobile
    Copyright (C) 2018-2026 Romain Vimont

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.
