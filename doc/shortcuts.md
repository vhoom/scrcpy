# 快捷键

可以在 scrcpy 窗口中使用键盘和鼠标快捷键执行操作。

在下表中，<kbd>MOD</kbd> 表示快捷键修饰键，默认是（左）<kbd>Alt</kbd> 或（左）<kbd>Super</kbd>。

可以通过 `--shortcut-mod` 修改。可用按键为 `lctrl`、`rctrl`、`lalt`、`ralt`、`lsuper` 和 `rsuper`。例如：

```bash
# 使用 RCtrl 作为快捷键修饰键
scrcpy --shortcut-mod=rctrl

# 使用 LCtrl 或 LSuper 作为快捷键修饰键
scrcpy --shortcut-mod=lctrl,lsuper
```

_<kbd>[Super]</kbd> 通常是 <kbd>Windows</kbd> 或 <kbd>Cmd</kbd> 键。_

[Super]: https://en.wikipedia.org/wiki/Super_key_(keyboard_button)

 | 操作                                      |   快捷键
 | ------------------------------------------- |:-----------------------------
 | 退出                                        | <kbd>MOD</kbd>+<kbd>q</kbd>
 | 切换全屏模式                                | <kbd>MOD</kbd>+<kbd>f</kbd> \| <kbd>F11</kbd>
 | 向左旋转显示                                | <kbd>MOD</kbd>+<kbd>←</kbd> _（左方向键）_
 | 向右旋转显示                                | <kbd>MOD</kbd>+<kbd>→</kbd> _（右方向键）_
 | 水平翻转显示                                | <kbd>MOD</kbd>+<kbd>Shift</kbd>+<kbd>←</kbd> _（左方向键）_ \| <kbd>MOD</kbd>+<kbd>Shift</kbd>+<kbd>→</kbd> _（右方向键）_
 | 垂直翻转显示                                | <kbd>MOD</kbd>+<kbd>Shift</kbd>+<kbd>↑</kbd> _（上方向键）_ \| <kbd>MOD</kbd>+<kbd>Shift</kbd>+<kbd>↓</kbd> _（下方向键）_
 | 暂停或重新暂停显示                          | <kbd>MOD</kbd>+<kbd>z</kbd>
 | 取消暂停显示                                | <kbd>MOD</kbd>+<kbd>Shift</kbd>+<kbd>z</kbd>
 | 重置视频采集/编码                           | <kbd>MOD</kbd>+<kbd>Shift</kbd>+<kbd>r</kbd>
 | 将窗口调整为 1:1（像素级精确）              | <kbd>MOD</kbd>+<kbd>g</kbd>
 | 调整窗口以移除黑边                          | <kbd>MOD</kbd>+<kbd>w</kbd> \| _双击左键¹_
 | 点击 `HOME`                                 | <kbd>MOD</kbd>+<kbd>h</kbd> \| _点击中键_
 | 点击 `BACK`                                 | <kbd>MOD</kbd>+<kbd>b</kbd> \| <kbd>MOD</kbd>+<kbd>Backspace</kbd> \| _点击右键²_
 | 点击 `APP_SWITCH`                           | <kbd>MOD</kbd>+<kbd>s</kbd> \| _点击第 4 键³_
 | 点击 `MENU`（解锁屏幕）⁴                    | <kbd>MOD</kbd>+<kbd>m</kbd>
 | 点击 `VOLUME_UP`                            | <kbd>MOD</kbd>+<kbd>↑</kbd> _（上方向键）_
 | 点击 `VOLUME_DOWN`                          | <kbd>MOD</kbd>+<kbd>↓</kbd> _（下方向键）_
 | 点击 `POWER`                                | <kbd>MOD</kbd>+<kbd>p</kbd>
 | 开机                                        | _点击右键²_
 | 关闭设备屏幕（保持投屏）                    | <kbd>MOD</kbd>+<kbd>o</kbd>
 | 打开设备屏幕                                | <kbd>MOD</kbd>+<kbd>Shift</kbd>+<kbd>o</kbd>
 | 旋转设备屏幕                                | <kbd>MOD</kbd>+<kbd>r</kbd>
 | 展开通知面板                                | <kbd>MOD</kbd>+<kbd>n</kbd> \| _点击第 5 键³_
 | 展开设置面板                                | <kbd>MOD</kbd>+<kbd>n</kbd>+<kbd>n</kbd> \| _双击第 5 键³_
 | 收起面板                                    | <kbd>MOD</kbd>+<kbd>Shift</kbd>+<kbd>n</kbd>
 | 复制到剪贴板⁵                               | <kbd>MOD</kbd>+<kbd>c</kbd>
 | 剪切到剪贴板⁵                               | <kbd>MOD</kbd>+<kbd>x</kbd>
 | 同步剪贴板并粘贴⁵                           | <kbd>MOD</kbd>+<kbd>v</kbd>
 | 注入电脑剪贴板文本                          | <kbd>MOD</kbd>+<kbd>Shift</kbd>+<kbd>v</kbd>
 | 打开键盘设置（仅 HID 键盘）                 | <kbd>MOD</kbd>+<kbd>k</kbd>
 | 启用/禁用 FPS 计数器（输出到 stdout）       | <kbd>MOD</kbd>+<kbd>i</kbd>
 | 双指缩放/旋转                               | <kbd>Ctrl</kbd>+_点击并移动_
 | 垂直倾斜（双指滑动）                        | <kbd>Shift</kbd>+_点击并移动_
 | 水平倾斜（双指滑动）                        | <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+_点击并移动_
 | 拖放 APK 文件                               | 从电脑安装 APK
 | 拖放非 APK 文件                             | [将文件推送到设备](control.md#向设备推送文件)
 | 打开摄像头闪光灯（仅摄像头模式）            | <kbd>MOD</kbd>+<kbd>t</kbd>
 | 关闭摄像头闪光灯（仅摄像头模式）            | <kbd>MOD</kbd>+<kbd>Shift</kbd>+<kbd>t</kbd>
 | 放大摄像头画面（仅摄像头模式）              | <kbd>MOD</kbd>+<kbd>↑</kbd> _（上方向键）_
 | 缩小摄像头画面（仅摄像头模式）              | <kbd>MOD</kbd>+<kbd>↓</kbd> _（下方向键）_

_¹双击黑边可将其移除。_<br>
_²如果屏幕已关闭，右键会打开屏幕；否则会按下 BACK。_<br>
_³指鼠标上的第 4、5 个按键（如果你的鼠标具备）。_<br>
_⁴对于开发中的 React Native 应用，`MENU` 会触发开发菜单。_<br>
_⁵仅适用于 Android >= 7。_

重复按键的快捷键需要先释放按键，再按第二次才能执行。例如，要执行“展开设置面板”：

 1. 按住 <kbd>MOD</kbd> 不放。
 2. 双击 <kbd>n</kbd>。
 3. 最后释放 <kbd>MOD</kbd>。

所有 <kbd>Ctrl</kbd>+_按键_ 快捷键都会转发到设备，因此由当前应用处理。
