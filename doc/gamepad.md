# 游戏手柄

支持多种游戏手柄输入模式：

 - `--gamepad=disabled`（默认）
 - `--gamepad=uhid`（或 `-G`）：使用设备上的 UHID 内核模块模拟物理 HID 游戏手柄
 - `--gamepad=aoa`：使用 AOAv2 协议模拟物理 HID 游戏手柄


## 模拟物理游戏手柄

这两种模式可以在设备上模拟物理 HID 游戏手柄；电脑上接入的每个物理游戏手柄都会对应一个模拟设备。


### UHID

该模式使用设备上的 [UHID] 内核模块模拟物理 HID 游戏手柄。

[UHID]: https://kernel.org/doc/Documentation/hid/uhid.txt

要启用 UHID 游戏手柄，请运行：

```bash
scrcpy --gamepad=uhid
scrcpy -G  # 简写形式
```

注意：由于权限错误，UHID 在旧版 Android 上可能无法使用。


### AOA

该模式使用 [AOAv2] 协议模拟物理 HID 游戏手柄。

[AOAv2]: https://source.android.com/devices/accessories/aoa2#hid-support

要启用 AOA 游戏手柄，请运行：

```bash
scrcpy --gamepad=aoa
```

与其他模式不同，该模式直接工作在 USB 层，因此只能通过 USB 使用。

该模式不使用 scrcpy 服务端，也不要求 `adb`（USB 调试）。因此，即使 USB 调试已关闭，也可以控制设备（但不能投屏），详情参见 [OTG](otg.md)。

注意：由于某些原因，在此模式下，Android 会把多个物理游戏手柄识别为一个行为异常的手柄。如果你需要同时使用多个游戏手柄，请改用 UHID。

注意：在 Windows 上，该模式可能只能在 [OTG 模式](otg.md)下使用；投屏期间无法使用，因为如果 USB 设备已被其他进程打开（例如 _adb daemon_），便无法再次打开它。
