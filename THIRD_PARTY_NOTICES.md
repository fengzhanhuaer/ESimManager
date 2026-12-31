# 第三方组件说明

## wxWidgets 3.2.11

ESimManager 在本机构建时链接用户指定的 wxWidgets 静态库。wxWidgets 使用 wxWindows Library Licence；其源码与许可证位于外部 `SptExLib/wxWidgets` 目录，本仓库不复制该依赖。

## lpac 2.3.0

`tools/lpac` 保存官方 Windows x64 发布包中的独立 `lpac.exe`、`libcurl.dll` 和原始许可证文件。ESimManager 只通过子进程及 JSON 输出与 lpac 通信，不把 lpac/libeuicc 静态链接进主程序。

- 上游：https://github.com/estkme-group/lpac
- 发布资产：`lpac-windows-x86_64-mingw.zip`
- 固定版本：`v2.3.0`
- 发布包 SHA-256：`4781e8673d19c08c41cd104e8bc59f901e352eb10e8c952bcf2aa199a915ea6f`
- 原始许可证：`tools/lpac/LICENSE-*`

## cJSON

`third_party/cjson` 包含未经功能修改的 cJSON 源文件，用于解析 lpac 的 JSON 输出。许可证见 `third_party/cjson/LICENSE`。
