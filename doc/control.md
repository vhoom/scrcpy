# 控制

## 只读模式

要禁用所有控制功能（包括所有可与设备交互的操作：按键、鼠标事件和文件拖放）：

```bash
scrcpy --no-control
scrcpy -n   # 简写形式
```

## 键盘和鼠标

请参阅[键盘](keyboard.md)和[鼠标](mouse.md)。


## 仅控制

要在不投屏的情况下控制设备：

```bash
scrcpy --no-video --no-audio
```

默认情况下，关闭视频播放时鼠标也会被禁用。

要使用相对鼠标控制设备，请启用 UHID 鼠标模式：

```bash
scrcpy --no-video --no-audio --mouse=uhid
scrcpy --no-video --no-audio -M  # 简写形式
```

如果还需要 UHID 键盘，请显式设置：

```bash
scrcpy --no-video --no-audio --mouse=uhid --keyboard=uhid
scrcpy --no-video --no-audio -MK  # 简写形式
```

也可以改用 AOA（仅限 USB）：

```bash
scrcpy --no-video --no-audio --keyboard=aoa --mouse=aoa
```


<a id="copy-paste"></a>
## 复制粘贴

只要 Android 剪贴板发生变化，内容就会自动同步到电脑剪贴板。

所有 <kbd>Ctrl</kbd> 快捷键都会转发到设备，尤其是：

 - <kbd>Ctrl</kbd>+<kbd>c</kbd> 通常用于复制
 - <kbd>Ctrl</kbd>+<kbd>x</kbd> 通常用于剪切
 - <kbd>Ctrl</kbd>+<kbd>v</kbd> 通常用于粘贴（会先将电脑剪贴板同步到设备）

通常它的行为符合预期。

不过，实际行为取决于当前应用。例如，_Termux_ 会把 <kbd>Ctrl</kbd>+<kbd>c</kbd> 作为 SIGINT，而 _K-9 Mail_ 会新建邮件。

要在这些情况下复制、剪切和粘贴（仅支持 Android >= 7）：

 - <kbd>MOD</kbd>+<kbd>c</kbd> 注入 `COPY`
 - <kbd>MOD</kbd>+<kbd>x</kbd> 注入 `CUT`
 - <kbd>MOD</kbd>+<kbd>v</kbd> 注入 `PASTE`（会先将电脑剪贴板同步到设备）

此外，<kbd>MOD</kbd>+<kbd>Shift</kbd>+<kbd>v</kbd> 会把电脑剪贴板文本作为一串按键事件注入。当目标组件不接受文本粘贴时（例如 _Termux_）很有用，但可能会破坏非 ASCII 内容。

**警告：** 将电脑剪贴板粘贴到设备（无论使用 <kbd>Ctrl</kbd>+<kbd>v</kbd> 还是 <kbd>MOD</kbd>+<kbd>v</kbd>）都会把内容写入 Android 剪贴板。因此，任何 Android 应用都可以读取该内容。应避免通过这种方式粘贴密码等敏感内容。

某些 Android 设备在以程序方式设置剪贴板时行为异常。`--legacy-paste` 选项可以改变 <kbd>Ctrl</kbd>+<kbd>v</kbd> 和 <kbd>MOD</kbd>+<kbd>v</kbd> 的行为，使其也把电脑剪贴板文本作为一串按键事件注入（与 <kbd>MOD</kbd>+<kbd>Shift</kbd>+<kbd>v</kbd> 相同）。

要禁用自动剪贴板同步，请使用 `--no-clipboard-autosync`。


## 模拟双指缩放、旋转和倾斜

要模拟“双指缩放”：按住 <kbd>Ctrl</kbd> 并点击拖动。

更准确地说，按住 <kbd>Ctrl</kbd> 后按下鼠标左键；在释放左键之前，所有鼠标移动都会以屏幕中心为基准缩放和旋转内容（前提是应用支持）。

https://github.com/Genymobile/scrcpy/assets/543275/26c4a920-9805-43f1-8d4c-608752d04767

要模拟垂直倾斜手势：按住 <kbd>Shift</kbd> 并点击后向上或向下拖动。

https://github.com/Genymobile/scrcpy/assets/543275/1e252341-4a90-4b29-9d11-9153b324669f

类似地，要模拟水平倾斜手势：按住 <kbd>Ctrl</kbd>+<kbd>Shift</kbd> 并点击后向左或向右拖动。

从技术上说，_scrcpy_ 会根据以屏幕中心反向映射的位置生成一个“虚拟手指”的额外触摸事件。按住 <kbd>Ctrl</kbd> 时会反转 _x_ 和 _y_ 坐标；只按住 <kbd>Shift</kbd> 时只反转 _x_ 坐标；按住 <kbd>Ctrl</kbd>+<kbd>Shift</kbd> 时只反转 _y_ 坐标。

该功能只适用于默认鼠标模式（`--mouse=sdk`）。


## 文件拖放

### 安装 APK

要将 APK 安装到设备，请把 APK 文件（以 `.apk` 结尾）拖放到 _scrcpy_ 窗口。

该操作没有可视化反馈，只会在控制台输出日志。


### 向设备推送文件

要将文件推送到设备的 `/sdcard/Download/`，请把非 APK 文件拖放到 _scrcpy_ 窗口。

该操作没有可视化反馈，只会在控制台输出日志。

可以在启动时修改目标目录：

```bash
scrcpy --push-target=/sdcard/Movies/
```

每次推送成功后，_scrcpy_ 都会请求媒体扫描器扫描“推送目录”，以便新文件立即出现在媒体应用中。

注意：某些图库应用只在主界面显示固定文件夹列表中的文件（通常是 `DCIM/Camera`）；此时文件仍可通过系统照片选择器和文件夹视图访问，但可能不会显示在图库首页。
