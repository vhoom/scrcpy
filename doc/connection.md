# 连接

<a id="selection"></a>
## 设备选择

如果只连接了一台设备（即 `adb devices` 只列出一台），scrcpy 会自动选择它。

如果连接了多台设备，则必须通过以下四种方式之一指定要使用的设备：

 - 使用序列号：
   ```bash
   scrcpy --serial=0123456789abcdef
   scrcpy -s 0123456789abcdef   # 简写形式

   # 如果通过 TCP/IP 连接，序列号就是 ip:port（行为与 adb 相同）
   scrcpy --serial=192.168.1.1:5555
   ```
 - 选择通过 USB 连接的设备（必须恰好有一台）：
   ```bash
   scrcpy --select-usb
   scrcpy -d   # 简写形式
   ```
 - 选择通过 TCP/IP 连接的设备（必须恰好有一台）：
   ```bash
   scrcpy --select-tcpip
   scrcpy -e   # 简写形式
   ```
 - 使用一台已在 TCP/IP 上监听的设备（参见[下文](#tcpip-wireless)）：
   ```bash
   scrcpy --tcpip=192.168.1.1:5555
   scrcpy --tcpip=192.168.1.1        # 默认端口为 5555
   ```

也可以通过环境变量 `ANDROID_SERIAL` 提供序列号（`adb` 同样会使用该变量）：

```cmd
:: 在 cmd 中
set ANDROID_SERIAL=0123456789abcdef
scrcpy
```

```powershell
# 在 PowerShell 中
$env:ANDROID_SERIAL = '0123456789abcdef'
scrcpy
```


<a id="tcpip-wireless"></a>
## TCP/IP（无线）

_Scrcpy_ 通过 `adb` 与设备通信，而 `adb` 可以通过 TCP/IP [连接][connect]设备。设备必须与电脑处于同一网络。

[connect]: https://developer.android.com/studio/command-line/adb.html#wireless


### 自动配置

`--tcpip` 选项可以自动配置连接。它有两种用法。

如果设备上的 _adb_ TCP/IP 模式尚未启用（或者你不知道设备 IP 地址），请先用 USB 连接设备，然后运行：

```bash
scrcpy --tcpip   # 不带参数
```

scrcpy 会自动查找设备 IP 地址和 adb 端口，如有必要则启用 TCP/IP 模式，并在启动前连接到设备。

如果设备（本例中地址为 192.168.1.1）已经在某个端口（通常是 5555）上接受 _adb_ 连接，请运行：

```bash
scrcpy --tcpip=192.168.1.1       # 默认端口为 5555
scrcpy --tcpip=192.168.1.1:5555
```

在地址前添加 `+` 可以强制重新连接：

```bash
scrcpy --tcpip=+192.168.1.1
```


### 手动配置

也可以使用 `adb` 手动启用 TCP/IP 连接：

1. 通过 USB 将设备连接到电脑。
2. 让设备连接到与电脑相同的 Wi-Fi 网络。
3. 在“设置 → 关于手机 → 状态”中查看设备 IP 地址，或执行以下命令：

    ```bash
    adb shell ip route | awk '{print $9}'
    ```

4. 在设备上启用 `adb` TCP/IP：`adb tcpip 5555`。
5. 拔下设备。
6. 连接设备：`adb connect DEVICE_IP:5555` _（将 `DEVICE_IP` 替换为查到的设备 IP 地址）_。
7. 像平常一样运行 `scrcpy`。
8. 使用完毕后运行 `adb disconnect`。

从 Android 11 开始，可以使用[无线调试选项][adb-wireless]，无需先用数据线将设备连接到电脑。

[adb-wireless]: https://developer.android.com/studio/command-line/adb#wireless-android11-command-line


## 自动启动

一个由 scrcpy 作者编写的小工具可以在每次连接新的 Android 设备时运行任意命令：[AutoAdb]。可以用它启动 scrcpy：

```bash
autoadb scrcpy -s '{}'
```

[AutoAdb]: https://github.com/rom1v/autoadb
