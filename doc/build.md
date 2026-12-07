<a id="build-scrcpy"></a>
# 构建 scrcpy（Windows 64 位）

本仓库当前只维护 Windows 64 位（x86_64）构建目标。下面的流程只覆盖该平台。

<a id="branches"></a>
## 分支

项目有两个主要分支：

 - `master`：包含最新发行版，也是 GitHub 上的默认分支。
 - `dev`：当前开发分支。`dev` 中的所有提交都会进入下一版本。

如需贡献代码，请基于最新 `dev` 分支提交。

<a id="requirements"></a>
## 依赖要求

需要 [adb]。它是 [Android SDK 的 platform-tools][platform-tools] 的一部分；也可以将 `adb.exe`、`AdbWinApi.dll` 和 `AdbWinUsbApi.dll` 放到 `PATH` 中的目录。

scrcpy 的 Windows 发行包也自带这些文件。

客户端依赖 [FFmpeg] 和 [SDL3]。

[adb]: https://developer.android.com/studio/command-line/adb.html
[platform-tools]: https://developer.android.com/studio/releases/platform-tools.html
[ffmpeg]: https://en.wikipedia.org/wiki/FFmpeg
[SDL3]: https://www.libsdl.org/

<a id="windows-build-environment"></a>
## Windows 构建环境

推荐使用 [MSYS2] 的 MinGW64 终端构建 Windows 64 位客户端。

[MSYS2]: https://www.msys2.org/

在 MSYS2 中安装运行时和客户端构建依赖：

```bash
pacman -S mingw-w64-x86_64-sdl3 \
          mingw-w64-x86_64-ffmpeg \
          mingw-w64-x86_64-libusb \
          mingw-w64-x86_64-make \
          mingw-w64-x86_64-gcc \
          mingw-w64-x86_64-pkg-config \
          mingw-w64-x86_64-meson
```

默认只构建客户端时，还需要将预构建的 `scrcpy-server` 放到指定路径；这样不必安装 Java 和 Android SDK。

如果要同时从源码构建设备端服务端，请在 Windows 主机上安装 JDK 17 和 Android SDK，并将 `ANDROID_SDK_ROOT` 指向 SDK 目录，例如：

```bat
set ANDROID_SDK_ROOT=%LOCALAPPDATA%\Android\Sdk
```

随后确保 `java` 可以从 `PATH` 访问。

<a id="common-steps"></a>
## 通用步骤

以普通用户身份克隆项目：

```bash
git clone https://github.com/Genymobile/scrcpy
cd scrcpy
```

<a id="build"></a>
## 构建

### 方式一：同时构建客户端和服务端

确认 `ANDROID_SDK_ROOT` 和 Java 17 已正确配置，然后在 MSYS2 MinGW64 终端中运行：

```bash
meson setup x --buildtype=release --strip -Db_lto=true
ninja -Cx
```

### 方式二：使用预构建服务端

下载当前版本对应的预构建服务端：

 - [`scrcpy-server-v5.0.1`][direct-scrcpy-server]  
   <sub>SHA-256：`764eb6f79811d5211fe9df341120882ba9994c7a61b897d7bf3fb662e53bc536`</sub>

[direct-scrcpy-server]: https://github.com/Genymobile/scrcpy/releases/download/v5.0.1/scrcpy-server-v5.0.1

将服务端文件放到本地，并在 Meson 配置时指定路径（以下示例使用当前目录下的文件）：

```bash
meson setup x --buildtype=release --strip -Db_lto=true \
    -Dprebuilt_server=./scrcpy-server
ninja -Cx
```

设备端服务端只能与版本完全匹配的客户端配合使用。该服务端应与当前 `master` 分支配套。

<a id="run-from-build-directory"></a>
## 从构建目录运行

```bash
./run x [options]
```

<a id="build-only-release-package"></a>
## 构建 Windows 64 位发行包

如果已有交叉编译环境，可在项目根目录生成 Windows 64 位构建产物：

```bash
./release/build_windows.sh 64
```

发布脚本的具体输出位置以脚本打印的信息为准。

<a id="manual-deployment"></a>
## 手动部署

构建完成后，可以将生成的 `scrcpy.exe`、所需运行库和 `scrcpy-server` 放在同一目录，以可移动方式运行。实际所需运行库以 Meson/Ninja 生成结果为准。
