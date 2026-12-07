# Win32 GUI

## 技术选型

主界面使用 Win32 API 与 Common Controls 编写，使用 C 并复用现有 Meson/MinGW64 构建链。项目不引入 Qt、WinUI、.NET、WebView2 或前端运行时。

GUI 编入现有 `scrcpy.exe`，避免新增发布文件。无参数运行进入 GUI；带参数运行继续走现有 CLI。GUI 启动工作会话时以非空参数创建同一可执行文件的子进程，并设置内部环境变量，防止误入 GUI。

## 模块边界

```text
app/src/win/gui/
  gui_app.c/h         主窗口、布局、消息循环和界面状态
  gui_command.c/h     表单状态到 scrcpy 参数的转换
  gui_device.c/h      adb 设备发现和结果适配
  gui_file_log.c/h    时间戳 `.log` 文件与 UTF-8 写入
  gui_process.c/h     子进程、输出管道和生命周期
  gui_text.c/h        中文文本与 UTF-8/WideChar 转换
  gui_tooltip.c/h     控件原生悬浮说明
app/src/win/titlebar.c/h
                      视频窗口标题栏扩展
```

- `gui_app` 只负责界面生命周期和用户命令，不解析 scrcpy 参数。
- `gui_command` 是无 Win32 窗口依赖的适配层，输出可审计的参数。
- `gui_device` 只返回设备序号和状态，不管理选择控件。
- `gui_file_log` 选择 `.log` 路径并串行写入 UTF-8 时间戳记录。
- `gui_process` 封装 `CreateProcessW`、输出读取和退出通知，并用会话 ID 隔离重启后的退出消息。
- `gui_tooltip` 封装主界面控件的原生 Win32 悬浮说明。
- `titlebar` 只作用于 `struct sc_screen` 的视频窗口，不进入普通主界面。

## 启动与状态

```text
无参数 -> GUI
有参数 -> CLI
GUI 启动 -> 构造参数 -> CLI 子进程 -> scrcpy 工作窗口
```

GUI 配置控件在工作进程运行时仍可编辑。“启动”按钮会变为“应用并重启”；点击后先结束旧工作会话，再使用当前设置启动，旧会话迟到的退出通知通过会话 ID 丢弃。停止或异常退出后按钮恢复为“启动”。日志窗口显示 GUI 事件和子进程输出，并同步写入 `.log` 文件；它不把渲染帧或设备内容复制进 GUI。

## 参数策略

首版主界面提供：

- 设备序号，留空时由 scrcpy 自动选择。
- 投影或相机视频源。
- 相机 ID，仅在相机模式下启用。
- 音频、控制、全屏、始终置顶。

参数由独立构建器生成，禁止在主窗口消息处理函数中临时拼接命令行。新增选项时先扩展构建器，再增加界面控件。

## 失败处理

- `adb` 不存在或刷新失败时保留手动输入设备序号的能力。
- 子进程创建失败时在界面内显示原因并恢复“启动”按钮。
- 子进程退出后释放句柄，并把“应用并重启”恢复为“启动”。
- 关闭 GUI 时终止仍在运行的子进程，避免残留无主窗口。
