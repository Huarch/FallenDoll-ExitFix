# FDExitFix v1.0

独立的 Playtest 退出修复 Mod，默认启用，无快捷键。

绕过布料系统 `ph.Cloth.Status` 的失效退出回调，处理已确认的退出崩溃及随后约一分钟的后台残留。

- 启动时设置一次，无定时检查或游玩期间的 Hook。
- 仅修改当前进程内存中的一个字节，保留布料模拟和命令的正常运行入口。
- 不修改游戏程序文件、签名缓存、存档或云端同步流程。
- 严格校验游戏程序哈希和目标代码；不匹配时停用。

## 安装与卸载

下载 Release ZIP 并解压。需要已安装兼容的 UE4SS；ZIP 不包含 UE4SS。

完全退出游戏后，在解压目录运行：

```powershell
.\Install-ExitFix.ps1 -GameRoot '你的 Playtest 游戏目录'
```

卸载运行 `Uninstall-ExitFix.ps1`，使用同样的 `-GameRoot` 参数。升级前先卸载旧版；卸载会备份 Mod。

## 验证范围

桌面版完成一次实际退出验证：退出码 0，后台残留从约 67 秒降至约 1.2 秒（采样范围 0.9–1.5 秒）。用户已确认修复成功，VR 退出尚未单独验证。

v1.0 保留已测试的修复逻辑。本补丁只处理已确认的这一条退出回调。

开发与检查见 [BUILDING.md](https://github.com/Huarch/FallenDoll-ExitFix/blob/main/BUILDING.md)。
