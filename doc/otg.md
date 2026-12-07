<a id="otg"></a>
# OTG

默认情况下，_scrcpy_ 通过 Android API 注入输入事件。另一种方式是发送 HID 事件，让 scrcpy 表现为连接在 Android 设备上的[物理键盘][physical keyboard]和/或[物理鼠标][physical mouse]（参见[键盘](keyboard.md)和[鼠标](mouse.md)）。

[physical keyboard]: keyboard.md#physical-keyboard-simulation
[physical mouse]: mouse.md#physical-mouse-simulation

OTG 是一种特殊模式，可以使用 AOA [键盘](keyboard.md#aoa)、[鼠标](mouse.md#aoa)和[游戏手柄](gamepad.md#aoa)控制设备，而完全不使用 _adb_（因此不需要 USB 调试）。在此模式下，视频和音频会被禁用，并隐式设置 `--keyboard=aoa` 和 `--mouse=aoa`。不过，游戏手柄默认禁用，因此必须显式设置 `--gamepad=aoa`（在 OTG 模式下也可使用 `-G`）。

因此，可以只使用物理键盘、鼠标和游戏手柄模拟来运行 _scrcpy_，就好像电脑的键盘、鼠标和游戏手柄通过 OTG 线直接连接到设备一样。

要启用 OTG 模式：

```bash
scrcpy --otg
# 如果有多个 USB 设备，请传入序列号
scrcpy --otg -s 0123456789abcdef
```

也可以通过环境变量 `ANDROID_SERIAL` 提供序列号（参见[连接](connection.md#selection)）。

可以禁用键盘或鼠标：

```bash
scrcpy --otg --keyboard=disabled
scrcpy --otg --mouse=disabled
```

也可以启用游戏手柄：

```bash
scrcpy --otg --gamepad=aoa
scrcpy --otg -G  # 简写形式
```

该模式仅在设备通过 USB 连接时可用。

<a id="otg-issues-on-windows"></a>
## Windows 上的 OTG 问题

请参阅 [FAQ](/FAQ.md#otg-issues-on-windows)。


<a id="control-only"></a>
## 仅控制

注意，OTG 的目的是在无需 USB 调试（adb）的情况下控制设备。

如果已启用 USB 调试，只想在不投屏的情况下控制设备，则不需要 OTG 模式。

此时应禁用视频和音频，并选择 UHID（或 AOA）：

```bash
scrcpy --no-video --no-audio --keyboard=uhid --mouse=uhid --gamepad=uhid
scrcpy --no-video --no-audio -KMG  # 简写形式
scrcpy --no-video --no-audio --keyboard=aoa --mouse=aoa --gamepad=aoa
```

UHID 的一个优点是它也支持无线使用。
