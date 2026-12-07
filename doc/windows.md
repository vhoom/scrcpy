<a id="on-windows"></a>
# 在 Windows 64 位上使用

本项目当前仅面向 **Windows 64 位（x86_64）**。

<a id="install"></a>
## 安装

<a id="from-the-official-release"></a>
### 使用官方发行版

下载[最新发行版][latest release]中的 Windows 64 位压缩包：

 - [`scrcpy-win64-v5.0.1.zip`][direct-win64]<br>
   <sub>SHA-256：`b12a2c4ee8be317422451fc7dcf8ee20a71b5ea7ef9ad73ddd825a25316227a5`</sub>

[latest release]: https://github.com/Genymobile/scrcpy/releases/latest
[direct-win64]: https://github.com/Genymobile/scrcpy/releases/download/v5.0.1/scrcpy-win64-v5.0.1.zip

下载后解压到任意有写入权限的目录。

<a id="from-a-package-manager"></a>
### 使用包管理器

使用 [WinGet]（ADB 和其他依赖项会随 scrcpy 一起安装）：

```bash
winget install --exact Genymobile.scrcpy
```

使用 [Chocolatey]：

```bash
choco install scrcpy
choco install adb    # 如果尚未安装
```

使用 [Scoop]：

```bash
scoop install scrcpy
scoop install adb    # 如果尚未安装
```

[WinGet]: https://github.com/microsoft/winget-cli
[Chocolatey]: https://chocolatey.org/
[Scoop]: https://scoop.sh

_如需从源码构建，请参阅 [build.md](build.md)。_

<a id="run"></a>
## 运行

_请确保设备满足[前置条件](/README.md#prerequisites)。_

scrcpy 是命令行应用，主要设计为在终端中通过命令行参数运行。

要用正确的当前目录打开终端，请双击 scrcpy 目录中的 `open_a_terminal_here.bat`，然后输入命令。例如，不带参数运行：

```bash
scrcpy
```

也可以附带参数运行（下面的示例关闭音频并录制到 `file.mkv`）：

```bash
scrcpy --no-audio --record=file.mkv
```

命令行参数文档见：

 - `scrcpy --help`
 - [GitHub 仓库](/README.md)

如果总是使用相同参数，可以创建一个 `myscrcpy.bat` 文件（启用[显示文件扩展名]以避免混淆），并在其中写入命令。例如：

```bat
scrcpy --prefer-text --turn-screen-off --stay-awake
```

如果希望 scrcpy 失败时控制台保持打开，请添加 `--pause-on-exit=if-error`：

```bat
scrcpy --prefer-text --turn-screen-off --stay-awake --pause-on-exit=if-error
```

[显示文件扩展名]: https://www.howtogeek.com/205086/beginner-how-to-make-windows-show-file-extensions/

之后直接双击该文件即可运行。

如果不想打开终端就启动 scrcpy，可以双击 `scrcpy-noconsole.vbs`（注意：错误信息不会显示）。如需传递参数，请编辑 `scrcpy-noconsole.vbs`（或其副本），添加所需参数。
