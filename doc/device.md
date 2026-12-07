<a id="device"></a>
# 设备

某些命令行参数会在 scrcpy 运行期间直接对设备执行操作。


<a id="keep-active"></a>
## 保持活动

为防止设备因闲置而关闭，`--keep-active` 会定期向系统发送用户活动信号：

```bash
scrcpy --keep-active
```


<a id="stay-awake"></a>
## 保持唤醒

要防止设备在**已连接电源**时因超时休眠：

```bash
scrcpy --stay-awake
scrcpy -w
```

关闭 _scrcpy_ 时会恢复初始状态。

如果设备未连接电源（即只通过 TCP/IP 连接），`--stay-awake` 不会生效（这是 Android 自身的行为）。

该选项会修改 [`stay_on_while_plugged_in`] 的值，也可以手动修改：

[`stay_on_while_plugged_in`]: https://developer.android.com/reference/android/provider/Settings.Global#STAY_ON_WHILE_PLUGGED_IN


```bash
# 获取当前的 stay_on_while_plugged_in 值
adb shell settings get global stay_on_while_plugged_in
# 针对 AC/USB/无线充电启用
adb shell settings put global stay_on_while_plugged_in 7
# 禁用
adb shell settings put global stay_on_while_plugged_in 0
```


<a id="screen-off-timeout"></a>
## 屏幕关闭超时

Android 屏幕会在一段时间后自动关闭。

要在 scrcpy 运行期间修改该超时时间：

```bash
scrcpy --screen-off-timeout=300  # 300 秒（5 分钟）
```

退出时会恢复初始值。

也可以手动修改该设置：

```bash
# 获取当前的 screen_off_timeout 值
adb shell settings get system screen_off_timeout
# 设置新值（单位为毫秒）
adb shell settings put system screen_off_timeout 30000
```

注意，Android 设置中的值以毫秒为单位，而 scrcpy 命令行参数以秒为单位。


<a id="turn-screen-off"></a>
## 关闭设备屏幕

可以通过命令行参数在开始投屏时关闭设备屏幕：

```bash
scrcpy --turn-screen-off
scrcpy -S   # 简写形式
```

也可以随时按 <kbd>MOD</kbd>+<kbd>o</kbd>（参见[快捷键](shortcuts.md)）。

要重新打开屏幕，请按 <kbd>MOD</kbd>+<kbd>Shift</kbd>+<kbd>o</kbd>。

在 Android 上，`POWER` 按键总是会打开屏幕。为了方便，如果通过 _scrcpy_ 发送 `POWER`（右键或 <kbd>MOD</kbd>+<kbd>p</kbd>），它会在短暂延迟后尽力再次关闭屏幕。物理 `POWER` 按键仍会打开屏幕。

该选项也可与保持唤醒功能配合，防止设备休眠：

```bash
scrcpy --turn-screen-off --stay-awake
scrcpy -Sw   # 简写形式
```

从 Android 15 开始，也可以手动修改此设置：

```bash
# 关闭屏幕（0 表示主显示器）
adb shell cmd display power-off 0
# 打开屏幕
adb shell cmd display power-on 0
```

<a id="show-touches"></a>
## 显示触摸点

在演示时，显示物理设备上的触摸点会很有用。Android 在“开发者选项”中提供了该功能。

_Scrcpy_ 提供了相应选项：启动时启用该功能，退出时恢复初始值：

```bash
scrcpy --show-touches
scrcpy -t   # 简写形式
```

注意，它只显示设备上手指造成的_物理_触摸。

也可以手动修改该设置：

```bash
# 获取当前的 show_touches 值
adb shell settings get system show_touches
# 启用 show_touches
adb shell settings put system show_touches 1
# 禁用 show_touches
adb shell settings put system show_touches 0
```

<a id="power-off-on-close"></a>
## 关闭时关机

要在关闭 _scrcpy_ 时关闭设备屏幕：

```bash
scrcpy --power-off-on-close
```

<a id="power-on-on-start"></a>
## 启动时开机

默认情况下，启动 scrcpy 时会打开设备电源。要禁止该行为：

```bash
scrcpy --no-power-on
```


<a id="start-android-app"></a>
## 启动 Android 应用

要列出设备上已安装的 Android 应用：

```bash
scrcpy --list-apps
```

可以在启动时按包名启动应用：

```bash
scrcpy --start-app=org.mozilla.firefox
```

该功能可用于在[虚拟显示器](virtual-display.md)中运行应用：

```bash
scrcpy --new-display=1920x1080 --start-app=org.videolan.vlc
```

可以在包名前添加 `+`，在启动应用前强制停止它：

```bash
scrcpy --start-app=+org.mozilla.firefox
```

也可以在名称前添加 `?`，按应用名称选择应用：

```bash
scrcpy --start-app=?firefox
```

不过，读取应用名称可能需要一些时间（有时需要数秒），因此建议直接传入包名。

`+` 和 `?` 前缀可以按此顺序组合：

```bash
scrcpy --start-app=+?firefox
```
