<a id="verify-release-signatures"></a>
# 验证发行版签名

所有发行版均使用 Romain Vimont 的 [GPG 密钥][GPG key]（[原始密钥][raw]）签名：

[GPG key]: https://blog.rom1v.com/about/#gpg-key
[raw]: https://blog.rom1v.com/keys/rom1v.asc

```console
PS> curl.exe -s https://blog.rom1v.com/keys/rom1v.asc | gpg --show-keys --with-fingerprint --with-subkey-fingerprints
pub   rsa4096 2021-03-15 [C]
      4569 58E8 5A18 5DD5 C2D1  E4E8 0C82 2B29 8461 FA03
uid                      Romain Vimont <rom@rom1v.com>
sub   rsa4096 2021-03-15 [S] [expires: 2030-05-14]
      E39E 2DE6 A55F 5AA6 D8EF  B79A CA01 F46F 1868 3B3D
sub   rsa4096 2021-03-15 [E] [expires: 2030-05-14]
      2C86 255E 6D65 241D 8248  F1B3 F212 10AE 292B 63D1
sub   rsa4096 2021-03-15 [A] [expires: 2030-05-14]
      1782 0F23 CB1D 1921 5572  6FAD 0F0B 58E1 3784 09AA
```

<a id="import-the-key"></a>
## 导入密钥

```powershell
# 导入密钥
curl.exe -s https://blog.rom1v.com/keys/rom1v.asc | gpg --import

# 也可以从密钥服务器获取密钥
gpg --keyserver hkps://keys.openpgp.org --recv-keys 456958E85A185DD5C2D1E4E80C822B298461FA03

# 验证密钥指纹
gpg --fingerprint 456958E85A185DD5C2D1E4E80C822B298461FA03
```

<a id="verify-releases"></a>
## 验证发行版

每个发行版还会发布两个附加文件：

 - `SHA256SUMS.txt`：SHA-256 校验和
 - `SHA256SUMS.txt.asc`：校验和文件的签名

验证发行版需要两个步骤。

首先验证校验和文件的签名：

```powershell
# SHA256SUMS.txt 必须位于同一目录
gpg --verify SHA256SUMS.txt.asc
```

例如：

```console
PS> gpg --verify SHA256SUMS.txt.asc
gpg: assuming signed data in 'SHA256SUMS.txt'
gpg: Signature made Wed Dec 17 20:16:30 2025 CET
gpg:                using RSA key E39E2DE6A55F5AA6D8EFB79ACA01F46F18683B3D
gpg: Good signature from "Romain Vimont <rom@rom1v.com>" [ultimate]
```

然后验证发行版文件的校验和：

```powershell
# 发行版文件必须位于同一目录
Get-Content SHA256SUMS.txt | ForEach-Object {
    if ($_ -match '^([0-9a-fA-F]{64})\s+\*?(.+)$') {
        $expected = $matches[1].ToLowerInvariant()
        $file = $matches[2]
        $actual = (Get-FileHash -Algorithm SHA256 -LiteralPath $file).Hash.ToLowerInvariant()
        if ($actual -eq $expected) {
            "$file`: OK"
        } else {
            "$file`: FAILED"
            exit 1
        }
    }
}
```

例如：

```console
PS> Get-Content SHA256SUMS.txt | ForEach-Object { ... }
scrcpy-server-v5.0.1: OK
scrcpy-win64-v5.0.1.zip: OK
```
