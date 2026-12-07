<a id="virtual-display"></a>
# 虚拟显示器

<a id="new-display"></a>
## 新建显示器

要投屏一个新虚拟显示器，而不是设备屏幕：

```bash
scrcpy --new-display=1920x1080
scrcpy --new-display=1920x1080/420  # 强制使用 420 dpi
scrcpy --new-display         # 使用主显示器的尺寸和密度
scrcpy --new-display=/240    # 使用主显示器的尺寸和 240 dpi
```

退出时，新的虚拟显示器会被销毁。


<a id="flex-display"></a>
## 弹性显示器

要让虚拟显示器持续调整大小以匹配窗口，请使用 `--flex-display`（或 `-x`）启用“弹性显示器”：

```bash
# 在窗口中启动 Android 设置
scrcpy --new-display=1024x768 --start-app=com.android.settings --flex-display

# -x 等同于 --flex-display
scrcpy --new-display=1024x768 --start-app=com.android.settings -x

# 显示器尺寸/DPI 默认为 1280x960/160
scrcpy --new-display --start-app=com.android.settings --flex-display
```

使用 [`--keep-active`][keep-active] 防止屏幕自动关闭：


```bash
scrcpy --new-display --flex-display --keep-active
```

[keep-active]: device.md#keep-active

提高[比特率][bit rate]（和/或更改[编解码器][codec]），以便在窗口较大时仍保持良好画质：

```bash
scrcpy --new-display -x --video-codec=h265 -b16M
```

[bit rate]: video.md#bit-rate
[codec]: video.md#codec


<a id="start-app"></a>
## 启动应用

某些设备会在虚拟显示器中提供启动器。

如果没有可用的启动器（或者通过 [`--no-vd-system-decorations`](#system-decorations) 显式禁用了它），虚拟显示器将是空白的。此时必须[启动一个 Android 应用](device.md#start-android-app)。

例如：

```bash
scrcpy --new-display=1920x1080 --start-app=org.videolan.vlc
```

应用本身也可以是启动器。例如，要运行开源启动器 [Fossify Launcher]：

```bash
scrcpy --new-display=1920x1080 --no-vd-system-decorations --start-app=org.fossify.home
```

[Fossify Launcher]: https://f-droid.org/en/packages/org.fossify.home/


<a id="system-decorations"></a>
## 系统装饰

默认启用虚拟显示器的系统装饰。要禁用：

```bash
scrcpy --new-display --no-vd-system-decorations
```

这适用于会在显示界面出现异常的设备，也可用于禁用虚拟显示器中的默认启动器界面。

注意，如果没有启动任何应用，就不会渲染内容，因此不会生成任何视频帧。


<a id="destroy-on-close"></a>
## 关闭时销毁内容

默认情况下，关闭虚拟显示器时，其中运行的应用也会被销毁。

要将它们移至主显示器：

```bash
scrcpy --new-display --no-vd-destroy-content
```


<a id="display-ime-policy"></a>
## 显示输入法策略

默认情况下，虚拟显示器的输入法会显示在默认显示器上。

要让输入法显示在本地显示器上，请使用 `--display-ime-policy=local`：

```bash
scrcpy --display-id=1 --display-ime-policy=local
scrcpy --new-display --display-ime-policy=local
```
