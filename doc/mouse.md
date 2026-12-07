# 鼠标

支持多种鼠标输入模式：

 - `--mouse=sdk`（默认）
 - `--mouse=uhid`（或 `-M`）：使用设备上的 UHID 内核模块模拟物理 HID 鼠标
 - `--mouse=aoa`：使用 AOAv2 协议模拟物理 HID 鼠标
 - `--mouse=disabled`


## SDK 鼠标

在该模式（`--mouse=sdk`，或省略参数）下，鼠标输入事件会以绝对坐标通过 Android API 注入。

注意：在某些设备上，必须在开发者选项中启用额外选项，该鼠标模式才能工作。详情参见[前置条件](/README.md#prerequisites)。

### 鼠标悬停

默认情况下，鼠标悬停（不点击时移动鼠标）事件会转发到设备。可以通过以下参数禁用：

```bash
scrcpy --no-mouse-hover
```

<a id="physical-mouse-simulation"></a>
## 模拟物理鼠标

有两种模式可以在设备上模拟物理 HID 鼠标。

在这些模式中，电脑鼠标会被“捕获”：鼠标指针从电脑上消失，并显示在 Android 设备上。

使用[快捷键修饰键](shortcuts.md)（默认是 <kbd>Alt</kbd> 或 <kbd>Super</kbd>）切换鼠标捕获状态（禁用或启用）。按其中一个键即可将鼠标控制权交还电脑。


### UHID

该模式使用设备上的 [UHID] 内核模块模拟物理 HID 鼠标。

[UHID]: https://kernel.org/doc/Documentation/hid/uhid.txt

要启用 UHID 鼠标，请运行：

```bash
scrcpy --mouse=uhid
scrcpy -M  # 简写形式
```

注意：由于权限错误，UHID 在旧版 Android 上可能无法使用。


### AOA

该模式使用 [AOAv2] 协议模拟物理 HID 鼠标。

[AOAv2]: https://source.android.com/devices/accessories/aoa2#hid-support

要启用 AOA 鼠标，请运行：

```bash
scrcpy --mouse=aoa
```

与其他模式不同，该模式直接工作在 USB 层，因此只能通过 USB 使用。

该模式不使用 scrcpy 服务端，也不要求 `adb`（USB 调试）。因此，即使 USB 调试已关闭，也可以控制设备（但不能投屏），详情参见 [OTG](otg.md)。

注意：在 Windows 上，该模式可能只能在 [OTG 模式](otg.md)下使用；投屏期间无法使用，因为如果 USB 设备已被其他进程打开（例如 _adb daemon_），便无法再次打开它。


<a id="mouse-bindings"></a>
## 鼠标按键绑定

默认情况下，在使用 SDK 鼠标时：

 - 右键触发 `BACK`（如果屏幕关闭则开机）
 - 中键触发 `HOME`
 - 第 4 个按键触发 `APP_SWITCH`
 - 第 5 个按键展开通知面板

按住 <kbd>Shift</kbd> 时，次级鼠标按键会改为直接转发到设备（例如 <kbd>Shift</kbd>+右键会向设备注入一次右键）。

在 AOA 和 UHID 鼠标模式中，默认绑定相反：所有按键默认都会转发，按住 <kbd>Shift</kbd> 才能使用快捷键（由于光标由设备处理，在这些模式下默认转发所有鼠标按键更合理）。

任何鼠标模式都可以通过 `--mouse-bind=xxxx:xxxx` 配置快捷键。参数必须是由 `:` 分隔的一到两个序列，每个序列恰好包含 4 个字符，分别对应每个次级鼠标按键：

```
                  .---- Shift + 右键
       次级       |.--- Shift + 中键
       绑定       ||.-- Shift + 第 4 键
                  |||.- Shift + 第 5 键
                  ||||
                  vvvv
--mouse-bind=xxxx:xxxx
             ^^^^
             ||||
   主要      ||| `- 第 5 键
   绑定      || `-- 第 4 键
             | `--- 中键
              `---- 右键
```

每个字符必须是以下之一：

 - `+`：将按键转发到设备
 - `-`：忽略该按键
 - `b`：触发快捷键 `BACK`（如果屏幕关闭则打开屏幕）
 - `h`：触发快捷键 `HOME`
 - `s`：触发快捷键 `APP_SWITCH`
 - `n`：触发“展开通知面板”快捷键

例如：

```bash
scrcpy --mouse-bind=bhsn:++++  # SDK 鼠标的默认模式
scrcpy --mouse-bind=++++:bhsn  # AOA 和 UHID 鼠标的默认模式
scrcpy --mouse-bind=++bh:++sn  # 转发右键和中键，
                               # 使用第 4、5 键触发 BACK 和 HOME，
                               # 使用 Shift+第 4、5 键触发 APP_SWITCH
                               # 和展开通知面板
```

第二组绑定可以省略。此时它等同于第一组：

```bash
scrcpy --mouse-bind=bhsn
scrcpy --mouse-bind=bhsn:bhsn  # 等价
```
