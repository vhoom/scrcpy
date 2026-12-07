# UI 设计与实现记忆

本目录记录 scrcpy Win64 GUI 的稳定设计结论和实现约束。修改界面、启动流程或视频窗口标题栏时，应同步更新这里的对应记录。

## 文件

- [win32-gui.md](win32-gui.md)：主界面技术选型、模块边界和启动流程。
- [titlebar.md](titlebar.md)：投影与相机窗口标题栏功能栏。
- [logging.md](logging.md)：GUI 与子进程日志的 `.log` 文件规则。
- [design-memory.md](design-memory.md)：视觉、交互、DPI 和无障碍规则。

## 适用范围

- 客户端仅面向 Windows 64 位。
- 程序无参数启动时进入 GUI。
- 带参数启动时保持现有 CLI 行为，便于脚本和 GUI 子进程复用同一可执行文件。
- 平台相关代码放在 `_WIN32` 条件内，公共模块不依赖 Win32。
