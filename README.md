# ESimManager

ESimManager 是一个 Windows x64 原生 eUICC/eSIM 管理器，界面使用 wxWidgets 3.2.11 静态库。它通过 Windows PC/SC 枚举 USB 智能卡读卡器，并调用独立的官方 lpac v2.3.0 完成芯片读取、Profile 管理和下载。

## 当前能力

- 枚举 PC/SC 读卡器并区分“已插卡/未插卡”；
- 读取并遮罩显示 EID、默认 SM-DP+ 和可用空间；
- 列出 eSIM Profile；
- 二次确认后启用、停用和永久删除 Profile；
- 修改 Profile 昵称；
- 使用激活码、可选确认码和 IMEI 下载 Profile，并显示阶段进度和支持取消；
- 可选指定自定义 ISD-R AID，供双 SE 等特殊 eUICC 使用。

## 构建环境

- Windows 10 1903 或更高版本；
- Visual Studio Professional 2026 / MSVC `v145`；
- Windows SDK 10；
- 用户指定的 wxWidgets 静态库：
  `D:\100.Working\SVN\0.RlySpt\CpuProgram\SptV2\Win32\SptExLib\wxWidgets`。

项目默认使用上述 wxWidgets 路径，也可在 MSBuild 命令中通过 `/p:WxWidgetsRoot=<路径>` 覆盖。

```powershell
$msbuild = 'C:\Program Files\Microsoft Visual Studio\18\Professional\MSBuild\Current\Bin\amd64\MSBuild.exe'
& $msbuild .\src\ESimManager.vcxproj /m /p:Configuration=Debug /p:Platform=x64
& $msbuild .\tests\ESimManagerTests.vcxproj /m /p:Configuration=Debug /p:Platform=x64
& .\x64\Debug\ESimManagerTests.exe
& .\x64\Debug\ESimManager.exe
```

Release 构建：

```powershell
& $msbuild .\src\ESimManager.vcxproj /m /p:Configuration=Release /p:Platform=x64
```

wxWidgets 以静态库链接，不需要随程序分发 wxWidgets DLL。构建会把 `tools/lpac` 中的 lpac 运行文件和许可证复制到输出目录的 `lpac` 子目录。

## 安全边界

- 激活码和确认码仅保存在本次操作的内存及 lpac 子进程参数中，应用不写配置或普通日志；同一 Windows 用户或管理员仍可能在进程存活期间检查到命令行参数。
- eUICC 操作串行执行，避免同一读卡器被并发访问。
- 启用、停用和删除均要求确认；已启用的 Profile 不允许直接删除。
- 删除 Profile 通常不可恢复。没有明确授权时，只执行读卡器枚举与芯片/Profile 读取验证。

## 运行排查

- 显示“智能卡服务未运行”：启动 Windows `SCardSvr` 服务。
- 显示“未插卡”：读卡器已正常识别，但当前没有芯片或智能卡。
- lpac 不可用：确认输出目录存在 `lpac\lpac.exe` 和 `lpac\libcurl.dll`。

第三方组件与许可证见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。
