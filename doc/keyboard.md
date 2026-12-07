# 键盘

支持多种键盘输入模式：

 - `--keyboard=sdk`（默认）
 - `--keyboard=uhid`（或 `-K`）：使用设备上的 UHID 内核模块模拟物理 HID 键盘
 - `--keyboard=aoa`：使用 AOAv2 协议模拟物理 HID 键盘
 - `--keyboard=disabled`

默认使用 `sdk` 模式。如果你经常使用 scrcpy，建议启用 [`uhid`](#uhid)，并一次性配置好键盘布局。


## SDK 键盘

在该模式（`--keyboard=sdk`，或省略参数）下，键盘输入事件通过 Android API 注入。它适用于所有场景，但只支持 ASCII 和部分其他字符。

注意：在某些设备上，必须在开发者选项中启用额外选项，该键盘模式才能工作。详情参见[前置条件](/README.md#prerequisites)。

下面介绍专用于 `--keyboard=sdk` 的其他参数，可用于自定义行为。


### 文本注入偏好

输入文本时会产生两种[事件][textevents]：

 - _按键事件_：表示按键被按下或释放；
 - _文本事件_：表示输入了一段文本。

默认情况下，数字和“特殊字符”通过文本事件输入，而字母通过按键事件注入，从而让键盘在游戏中（尤其是 WASD 按键）保持预期行为。

但这可能[引发问题][prefertext]。如果遇到此类问题，可以将字母作为文本注入（也可以直接改用 [UHID](#uhid)）：

```bash
scrcpy --prefer-text
```

（但这会破坏键盘在游戏中的行为）

相反，也可以强制始终注入原始按键事件：

```bash
scrcpy --raw-key-events
```

[textevents]: https://blog.rom1v.com/2018/03/introducing-scrcpy/#handle-text-input
[prefertext]: https://github.com/Genymobile/scrcpy/issues/650#issuecomment-512945343


### 按键重复

默认情况下，按住按键会生成重复按键事件。这在某些游戏中可能导致性能问题，而这些事件在游戏中通常没有用处。

要禁止转发重复按键事件，请运行：

```bash
scrcpy --no-key-repeat
```


<a id="physical-keyboard-simulation"></a>
## 模拟物理键盘

有两种模式可以在设备上模拟物理 HID 键盘。

为了正常工作，需要一次性将设备上的键盘布局配置为与电脑一致。

可以通过以下任一方式打开配置页面：

 - 在使用 `uhid` 或 `aoa` 时，从 scrcpy 窗口按 <kbd>MOD</kbd>+<kbd>k</kbd>（参见[快捷键](shortcuts.md)）
 - 在设备上依次打开“设置 → 系统 → 语言和输入法 → 物理设备”
 - 在电脑终端中执行 `adb shell am start -a android.settings.HARD_KEYBOARD_SETTINGS`

在该配置页面中，也可以启用或禁用屏幕键盘。


### UHID

该模式使用设备上的 [UHID] 内核模块模拟物理 HID 键盘。

[UHID]: https://kernel.org/doc/Documentation/hid/uhid.txt

要启用 UHID 键盘，请运行：

```bash
scrcpy --keyboard=uhid
scrcpy -K  # 简写形式
```

配置好键盘布局后（见上文），它是在投屏时使用键盘的最佳模式：

 - 支持所有字符和输入法（不同于 `--keyboard=sdk`）
 - 可以禁用屏幕键盘（不同于 `--keyboard=sdk`）
 - 支持通过 TCP/IP 无线使用（不同于 `--keyboard=aoa`）
 - 在 Windows 上没有问题（不同于 `--keyboard=aoa`）

缺点是由于权限错误，它可能无法在旧版 Android 上使用。


### AOA

该模式使用 [AOAv2] 协议模拟物理 HID 键盘。

[AOAv2]: https://source.android.com/devices/accessories/aoa2#hid-support

要启用 AOA 键盘，请运行：

```bash
scrcpy --keyboard=aoa
```

与其他模式不同，该模式直接工作在 USB 层，因此只能通过 USB 使用。

该模式不使用 scrcpy 服务端，也不要求 `adb`（USB 调试）。因此，即使 USB 调试已关闭，也可以控制设备（但不能投屏），详情参见 [OTG](otg.md)。

注意：在 Windows 上，该模式可能只能在 [OTG 模式](otg.md)下使用；投屏期间无法使用，因为如果 USB 设备已被其他进程打开（例如 _adb daemon_），便无法再次打开它。
