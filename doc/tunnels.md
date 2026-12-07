<a id="tunnels"></a>
# 隧道

scrcpy 设计用于投屏本地 Android 设备。隧道可用于连接远程设备（例如通过互联网）。

要连接远程设备，可以让本地 `adb` 客户端连接远程 `adb` 服务端（二者必须使用相同版本的 _adb_ 协议）。


<a id="remote-adb-server"></a>
## 远程 ADB 服务端

要连接远程 _adb 服务端_，请让服务端监听所有网络接口：

```bash
adb kill-server
adb -a nodaemon server start
# 保持此终端运行
```

**警告：客户端与 _adb 服务端_ 之间的所有通信均未加密。**

假设该服务端可通过 192.168.1.2 访问。然后在另一个终端中运行 `scrcpy`：

```cmd
:: 在 cmd 中
set ADB_SERVER_SOCKET=tcp:192.168.1.2:5037
scrcpy --tunnel-host=192.168.1.2
```

```powershell
# 在 PowerShell 中
$env:ADB_SERVER_SOCKET = 'tcp:192.168.1.2:5037'
scrcpy --tunnel-host=192.168.1.2
```

默认情况下，`scrcpy` 使用本地为 `adb forward` 隧道建立的端口（通常是 `27183`，参见 `--port`）。也可以强制使用其他隧道端口（在涉及更多重定向的复杂场景中可能有用）：

```bash
scrcpy --tunnel-port=1234
```


<a id="ssh-tunnel"></a>
## SSH 隧道

要安全地与远程 _adb 服务端_ 通信，建议使用 SSH 隧道。

首先确保远程电脑上的 _adb 服务端_ 正在运行：

```bash
adb start-server
```

然后建立 SSH 隧道：

```bash
# 本地  5038 --> 远程  5037
# 本地 27183 <-- 远程 27183
ssh -CN -L5038:localhost:5037 -R27183:localhost:27183 your_remote_computer
# 保持此终端运行
```

在另一个终端中运行 `scrcpy`：

```cmd
:: 在 cmd 中
set ADB_SERVER_SOCKET=tcp:localhost:5038
scrcpy
```

```powershell
# 在 PowerShell 中
$env:ADB_SERVER_SOCKET = 'tcp:localhost:5038'
scrcpy
```

如果不想启用远程端口转发，可以强制使用正向连接（注意使用的是 `-L` 而不是 `-R`）：

```bash
# 本地  5038 --> 远程  5037
# 本地 27183 --> 远程 27183
ssh -CN -L5038:localhost:5037 -L27183:localhost:27183 your_remote_computer
# 保持此终端运行
```

在另一个终端中运行 `scrcpy`：

```cmd
:: 在 cmd 中
set ADB_SERVER_SOCKET=tcp:localhost:5038
scrcpy --force-adb-forward
```

```powershell
# 在 PowerShell 中
$env:ADB_SERVER_SOCKET = 'tcp:localhost:5038'
scrcpy --force-adb-forward
```
