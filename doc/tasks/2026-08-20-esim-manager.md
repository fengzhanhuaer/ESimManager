# 任务：构建 ESimManager

- 任务标识：`2026-08-20-esim-manager`
- 状态：`进行中`
- 创建时间：`2026-08-20 14:45 +08:00`
- 更新时间：`2026-08-20 18:51 +08:00`
- 用户原始需求：`开始需求跟踪，做一个ESimManager`
- 用户最新指令：在不使用 Docker 的前提下，为 Windows ESimManager 增加基于 Wi‑Fi Calling/IMS 的短信收发；只需要短信，不需要语音通话、来电、RTP 或音频；SQLite 以明文记录短信、PIN 和软件实际可见的 AKA 密钥材料；数据、日志和临时文件分别放在程序目录下的 `.\data`、`.\log`、`.\tmp`。当前仍无芯片，先做设计和无硬件验证，不执行真实短信或 Profile 写操作。
- 启用方式：用户明确要求“开始需求跟踪”。

## 一、需求定义

### 1.1 背景与问题

目标工作区在任务启动时为空；现已初始化 Git 并建立 ESimManager 工程。用户在要求读取 `D:\100.Working\Git\mdd-sim-gateway` 后提出构建 ESimManager；该参考仓库已有基于 PC/SC 与 lpac 的 eUICC 芯片读取、配置文件管理和下载能力，产品形态随后已明确为独立 Windows 原生工具。

### 1.2 目标

在当前工作区交付一个基于 wxWidgets、可独立运行和验证的 Windows 原生 ESimManager，用于管理本机 PC/SC eUICC 读卡器及 eSIM Profile。

### 1.3 范围、非范围与约束

- 范围内：Windows 原生 wxWidgets 桌面界面、eUICC 读卡器检测、芯片信息、eSIM Profile 列表与生命周期管理、激活码下载、操作反馈、安装运行文档和自动化测试；新增纯 Windows、无 Docker 的 SWu/ePDG + IMS 短信收发能力。
- 范围外：语音拨号、来电、RTP、音频编解码、浏览器软电话、蜂窝数据、国家网络出口和完整 MDD 网关编排。
- 约束：不得写入真实 EID、ICCID 或激活码；按用户最新要求允许 SQLite 明文保存 PIN 和软件在鉴权过程中实际取得或派生的 AKA 材料，但不得在普通日志或临时文件中产生副本；普通运营商 SIM 无法通过标准 APDU 导出 Ki/OP/OPc，不得把不可读取值伪造为已记录；涉及启用、停用、删除 Profile 的操作必须显式确认并失败关闭；参考实现为 GPL-3.0-only，复用代码时必须保留许可证与归属；先通过准备门禁再开始业务实现。
- 工作假设：首版使用 Windows Smart Card/PCSC 能力连接 USB eUICC 读卡器；优先适配本机可发现的 lpac Windows 构建或确定可行的 Windows LPA 接入方式。wxWidgets 的版本、编译宏、运行库和链接配置以用户指定的 `SptExLib` 静态库工程为准；当前已升级为 3.2.11。

### 1.4 需求与验收标准

| 需求编号 | 需求描述 | 验收标准 | 优先级 | 状态 | 来源或最新变更 |
|---|---|---|---|---|---|
| REQ-001 | 交付 Windows 原生 ESimManager | 使用本机 wxWidgets 工具链构建成功；生成可启动的 Windows 桌面程序；核心自动化测试通过 | P0 | `待开始` | 用户明确 Windows + wxWidgets |
| REQ-002 | 发现本机 eUICC 读卡器并读取芯片信息 | API 与界面能列出读卡器、选择目标安全元件并显示脱敏 EID/芯片状态；无卡或工具缺失时返回可理解错误 | P0 | `待开始` | 从产品名称及参考实现推导，待确认 |
| REQ-003 | 管理 eSIM Profile 生命周期 | 能列出 Profile，并在明确确认后启用、停用、删除和修改昵称；操作后刷新真实状态；失败不伪造成功 | P0 | `待开始` | 从参考实现推导，待确认 |
| REQ-004 | 下载新的 eSIM Profile | 接受标准激活码并通过 lpac 下载；敏感输入不写入普通日志；支持取消或明确报告不可取消阶段 | P0 | `待开始` | 从参考实现推导，待确认 |
| REQ-005 | 提供桌面应用安全边界 | 激活码不进入日志或持久化；PIN/AKA 材料仅按 REQ-009 写入数据库，不写日志或临时文件；破坏性操作二次确认；并发设备操作互斥且失败关闭 | P0 | `待开始` | 用户最新指令允许特定凭据持久化，但不扩大到激活码或普通日志 |
| REQ-006 | 提供清晰的 wxWidgets 原生界面 | 主窗口可选择读卡器/SE、查看芯片与 Profile、发起受保护操作并看到进度/错误；中英文范围待定 | P1 | `待开始` | 用户明确 wxWidgets 原生应用 |
| REQ-007 | 提供可重复的开发、测试和部署流程 | 文档包含环境要求、开发启动、生产安装、备份与卸载；后端测试和前端构建可重复执行 | P0 | `待开始` | 工程交付要求 |
| REQ-008 | 无 Docker 的 Windows VoWiFi 短信收发 | 使用 WinSCard 中的 SIM/eSIM 完成 EAP-AKA 和 IMS-AKA，不读取 Ki/OP/OPc；经 ePDG/IPsec 注册 IMS 后收发 SMS over IMS；界面显示隧道、注册、发送和接收状态；使用 SQLite 记录正文与收发历史并支持删除；不包含语音/RTP/音频 | P0 | `待开始` | 用户将 VoWiFi 范围收缩为仅短信，明确不用 Docker并允许本机记录短信 |
| REQ-009 | 记录 PIN 与 AKA 密钥材料 | SQLite 明文保存用户提供的 PIN，以及软件通过标准鉴权流程实际获得的 RAND、AUTN、RES/RES*、CK、IK 和派生会话材料；若使用可配置测试卡且用户另行提供 Ki/OP/OPc，可记录其输入值；不得声称从普通运营商 SIM 读取不可导出的 Ki/OP/OPc；支持删除和清空 | P0 | `待开始` | 用户明确要求“记录 pin aka 秘钥材料”且此前明确不加密 |
| REQ-010 | 固定本地运行目录布局 | 数据库及持久数据位于 `ESimManager.exe` 同目录的 `.\data`，普通日志位于 `.\log`，临时文件位于 `.\tmp`；不得依赖进程当前工作目录；目录不可写时明确报错且不回退到其他位置 | P0 | `待开始` | 用户指定 `.\data .\log .\tmp` |

## 二、总体架构

### 2.1 当前现状

- `D:\100.Working\GithubWork\ESimManager`：已初始化 Git 并创建 Windows wxWidgets 工程、测试、第三方运行文件和本账本；当前文件均尚未提交。
- 参考实现 `D:\100.Working\Git\mdd-sim-gateway` 当前为 `v1.3.14`，其 eSIM 入口包括 `control/app/lpa.py`、`control/app/main.py` 中 `/api/esim/*` API，以及 `webui/src/views/Esim.jsx`。
- 已完成参考实现 eSIM 调用链专项调查：`lpa.py` 负责 NDJSON 子进程、超时、进度、Profile/通知命令和双 SE 聚合；`estkme.py` 负责 ESTKme 双 SE 探测；`main.py` 的 eSIM API 负责读卡器解析、互斥锁、缓存、后台下载和 WebSocket 广播；`Esim.jsx` 负责二维码本地解析、Profile 操作与下载进度。
- MDD 的线路停启、Modem SIM 桥恢复、自动开通与国家出口不属于独立 ESimManager 的必要依赖，应从新服务边界剥离。
- 参考实现有一处不能照搬的异步契约问题：`lpa.cancel_download` 是异步函数，而 `main.py:5502` 未 `await` 调用；新项目需用契约测试覆盖取消终态。

### 2.2 目标架构

候选目标结构已随用户指令切换为 Windows 原生：

1. wxWidgets 主窗口负责读卡器/SE 选择、芯片/Profile 展示、下载对话框、确认和进度反馈。
2. Application Service 负责串行化设备操作、输入验证、任务状态和 UI 线程事件投递。
3. LPA Adapter 受控调用官方 Windows x64 `lpac.exe` v2.3.0，以 NDJSON 获取结果和进度；它作为独立第三方进程随程序部署，不与 ESimManager 静态链接。
4. PC/SC Reader Service 使用 Windows Smart Card API 或经确认兼容的库枚举读卡器和在卡状态。
5. SQLite 按用户要求明文保存短信、PIN 与软件实际可见的 AKA 材料；激活码和确认码仍不持久化，敏感值不得进入普通日志或临时文件。
6. 核心逻辑通过模拟 LPA/PCSC 适配器测试；真实硬件冒烟测试独立记录。
7. 新增的短信路径采用纯 Windows 分层：WinSCard SIM 鉴权 → SWu IKEv2/EAP-AKA/ESP → Windows 虚拟三层接口 → IMS SIP/IMS-AKA → SMS over IMS。语音、RTP 和音频模块不进入产品。

### 2.3 关键模块与职责

| 模块 | 当前职责 | 目标职责 | 输入 | 输出 | 依赖 |
|---|---|---|---|---|---|
| wxWidgets UI | 不存在 | 读卡器/eUICC/Profile 操作、确认、进度与错误反馈 | 用户操作、服务事件 | 原生窗口状态 | wxWidgets、Application Service |
| Application Service | 不存在 | 业务规则、互斥操作、任务生命周期和错误归一化 | UI 命令 | 领域结果与线程安全事件 | LPA Adapter、Reader Service |
| LPA Adapter | 不存在 | 安全执行 Windows lpac、解析 NDJSON、报告进度和取消 | PC/SC 索引、可选 SE AID、激活码、Profile 标识 | 结构化结果或分类错误 | lpac v2.3.0、libcurl.dll |
| PC/SC Reader Service | 不存在 | 枚举 Windows 智能卡读卡器及在卡状态 | 系统智能卡上下文 | 读卡器列表和状态 | Windows Smart Card API |
| Settings | 不存在 | 非敏感偏好和最小本地配置 | UI 偏好 | 配置状态 | wxWidgets 配置 API/文件系统 |
| VoWiFi SMS Engine | 待实现 | ePDG 发现、IKEv2/EAP-AKA、ESP、P-CSCF、IMS 注册和 SMS over IMS；密钥运算留在 SIM | SIM APDU、网络、IMEI/运营商配置 | 隧道/注册状态、短信事件 | WinSCard、Windows 虚拟网络接口、待选 SIP/IMS 组件 |
| SQLite Store | 待实现 | 以普通 SQLite 字段保存短信、线路元数据、状态历史、PIN、AKA 材料和 schema 版本；提供事务、迁移与删除 | 领域消息、状态和鉴权材料 | 查询结果或持久化错误 | SQLite |
| Runtime Paths | 待实现 | 以可执行文件目录解析并创建 `.\data`、`.\log`、`.\tmp`，不受启动工作目录影响 | 可执行文件绝对路径 | 三个规范化绝对目录或错误 | Windows 文件系统 API |

### 2.4 关键流程

| 流程 | 发起方 | 处理方 | 数据或状态变化 | 失败处理 | 关联需求 |
|---|---|---|---|---|---|
| 发现 eUICC | wxWidgets UI | Application Service → Reader/LPA Adapter | 更新内存中的读卡器与芯片视图 | 缺工具、无读卡器、无卡和协议错误分类显示 | REQ-002 |
| Profile 操作 | 本机用户 | UI → Application Service → LPA Adapter | 真实 eUICC Profile 状态改变并重新读取 | 二次确认、串行化操作；失败保留原显示并报告 | REQ-003、REQ-005 |
| 下载 Profile | 本机用户 | UI → Application Service → LPA Adapter | eUICC 新增 Profile；内存任务状态变化 | 敏感信息不持久化；失败和取消有明确终态 | REQ-004、REQ-005 |
| VoWiFi 短信 | 本机用户/运营商 IMS | UI → SMS Service → SWu/IMS Engine → SIM/ePDG | 建立安全隧道、IMS 注册；发送或接收短信；按配置保存消息、PIN 和软件可见的 AKA 材料 | SIM/网络/运营商拒绝分类；不可导出密钥记为不可用而非伪造值；未确认发送时不自动跨通道重试；无隧道时失败关闭 | REQ-005、REQ-008、REQ-009 |

### 2.5 接口记录

| 接口编号 | 接口名称 | 调用方 | 提供方 | 输入、输出与错误契约 | 实现位置 | 兼容要求 | 关联需求、任务与测试 | 状态与证据 |
|---|---|---|---|---|---|---|---|---|
| IF-001 | PC/SC Reader Service | Application Service/UI | `PcscReaderService` | 输入为空；输出按 PC/SC 顺序排列的 `{index,name,cardPresent}`；服务停止、无读卡器和系统错误分类返回 | `src/services/PcscReaderService.*` | Windows 10 1903+；链接 `WinSCard.Lib` | REQ-002 / TASK-003、004 / TEST-001、003 | 设计完成；真实读卡器已枚举 |
| IF-002 | LPA Operation | Application Service | `LpacClient` | 输入命令、读卡器索引、可选 AID与取消令牌；输出最终 LPA 数据、进度或分类错误；一次只允许一个操作 | `src/services/LpacClient.*` | lpac v2.3.0 NDJSON；`LPAC_APDU=pcsc`、`LPAC_HTTP=curl` | REQ-002～005 / TASK-004 / TEST-001、003、004 | 设计完成；官方二进制校验和已验证 |
| IF-003 | UI Worker Event | 后台 Application Service | wxWidgets 主线程 | 后台仅发布不可变结果、进度和错误；UI 更新必须通过 `CallAfter` 回到主线程；关闭窗口触发取消并等待线程结束 | `src/MainFrame.*` | wxWidgets 3.2.11、C++20 | REQ-001～006 / TASK-003、005 / TEST-001、002 | 已用 3.2.11 Debug/Release 构建验证 |
| IF-004 | VoWiFi SMS Engine | wxWidgets/Application Service | 待实现的 Windows SWu/IMS 服务 | 输入读卡器、PIN、IMEI、运营商身份和短信；输出隧道/IMS状态、发送结果、入站短信及软件实际可见的 AKA 材料；普通 SIM 的 Ki/OP/OPc 不可读取时返回 `unavailable`；单卡 LPA 与 IMS 访问必须互斥 | 待设计 | Windows x64；无 Docker；不含语音/RTP | REQ-005、REQ-008、REQ-009 / TASK-007、008 / TEST-006 | 设计中；依赖与协议边界待验证 |
| IF-005 | SQLite Persistence Schema | Application/SMS Service | SQLite Store | `messages`、`lines`、`state_history`、`credentials`、`aka_material`、`schema_migrations`；正文、PIN 和 AKA 材料以普通字段持久化，不做应用层或数据库层加密；激活码禁止写库；写入事务化；支持删除和清空 | 待新增 `src/storage/` | 数据库固定为 `.\data\esim-manager.db`；SQLite 向前迁移；单进程多线程串行写；默认保留到用户删除 | REQ-005、REQ-008、REQ-009、REQ-010 / TASK-007、008 / TEST-004、006 | 用户已确认明文记录特定凭据；表字段待实现时固化 |
| IF-006 | Runtime Path Contract | 全部本地服务 | Runtime Paths | 输入 `ESimManager.exe` 绝对路径；输出 `<exe-dir>\data`、`<exe-dir>\log`、`<exe-dir>\tmp`；启动时创建；不可写返回明确错误；不使用当前工作目录，不静默回退 | 待新增 `src/platform/RuntimePaths.*` | Windows x64；发布目录必须可写 | REQ-005、REQ-007、REQ-010 / TASK-008 / TEST-005、006 | 用户已指定目录；待实现 |

### 2.6 架构决策引用

| 决策编号 | 对架构的影响 | 相关模块或接口 |
|---|---|---|
| DEC-001 | 暂按“独立 eSIM 管理器，而非完整通信网关”调查；实现前须确认 | 全部候选模块 |
| DEC-003 | 采用分层服务与可替换 lpac 适配器，避免复制 MDD 的全局 Hub/线路耦合 | Control API、eSIM Service、lpac Adapter、测试 |
| DEC-004 | Web/FastAPI/React 方案被用户明确替代为 Windows wxWidgets 原生应用 | 全部模块、接口、任务和测试 |
| DEC-005 | wxWidgets 使用用户指定的 3.2.10 x64 Unicode 静态库和 `v145` 工具集 | 构建、UI、部署 |
| DEC-006 | LPA 使用独立且固定校验和的官方 lpac v2.3.0 Windows x64 发布包 | IF-002、部署、许可证和测试 |

## 三、单元设计

### 3.1 受影响单元

| 单元编号 | 文件或位置 | 职责 | 输入 | 输出 | 依赖 | 关联需求 |
|---|---|---|---|---|---|---|
| UNIT-001 | `src/domain/EsimModels.*`、`src/services/LpacJson.*` | 领域模型、lpac NDJSON 与 Profile/芯片解析 | UTF-8 NDJSON | 类型化芯片、Profile、进度和错误 | cJSON | REQ-002～005 |
| UNIT-002 | `src/services/PcscReaderService.*` | Windows 读卡器和在卡状态枚举 | Windows Smart Card 服务 | Reader 列表或分类错误 | WinSCard | REQ-002 |
| UNIT-003 | `src/services/LpacClient.*` | 子进程、环境、输出、超时/取消和敏感参数边界 | LPA 命令 | `LpaResult`/进度/错误 | lpac、UNIT-001 | REQ-002～005 |
| UNIT-004 | `src/MainFrame.*` | wxWidgets 主界面、操作互斥、确认和线程投递 | 用户动作、UNIT-002/003结果 | 界面状态 | wxWidgets 静态库 | REQ-001～006 |
| UNIT-005 | `tests/ESimManagerTests.cpp` | 无硬件领域与契约测试 | 固定测试数据 | 进程退出码 | UNIT-001、UNIT-003 可测试纯函数 | REQ-001～005、007 |
| UNIT-006 | `.slnx`、`.vcxproj`、`README.md`、`tools/lpac/` | v145 x64 构建、静态 wx 链接和第三方部署 | 本机工具链 | EXE、测试程序和说明 | SptExLib wxWidgets 3.2.11、MSBuild | REQ-001、007 |
| UNIT-007 | `src/vowifi/`、`src/sms/`、待新增界面 | Windows SWu/ePDG、SIM AKA、IMS 注册和 SMS over IMS | 读卡器、IMEI、IMS 配置、出站短信和网络事件 | 状态机、发送结果、入站短信 | WinSCard、虚拟网络接口、待选 SIP/IMS 组件 | REQ-005、008 |
| UNIT-008 | `src/storage/`、`src/platform/RuntimePaths.*`、SQLite 数据库 | 本地短信、状态、PIN 和 AKA 材料持久化；固定运行目录解析、查询、删除与迁移 | 领域对象、凭据、鉴权材料、查询和迁移版本 | 事务结果、分页记录、规范化目录或存储错误 | SQLite、Windows 文件系统 API | REQ-005、008、009、010 |

### 3.2 处理与异常规则

| 单元编号 | 正常处理规则 | 异常处理规则 | 兼容要求 | 验证方式 |
|---|---|---|---|---|
| UNIT-001 | 只接受最终 `type=lpa` 作为命令结果，逐条发布 `type=progress` | 无最终结果、非零 code、无效 JSON 均明确失败，不从 stderr 猜测成功 | 接受 lpac 字段缺失并保留安全默认值 | 固定 NDJSON 单元测试 |
| UNIT-002 | 保留 `SCardListReadersW` 返回顺序，使索引与 lpac 一致 | `SCARD_E_NO_SERVICE`、`SCARD_E_NO_READERS_AVAILABLE` 与其他错误分别呈现 | Windows Unicode API | 真实空卡读卡器 + 纯错误映射测试 |
| UNIT-003 | 每次仅运行一个 lpac；工作目录固定为其目录；不记录完整命令 | 取消终止子进程并返回 cancelled；敏感参数不写日志；失败不更新 UI 为成功 | 固定 lpac 2.3.0 与 SHA-256 | 命令/转义/解析/取消测试及真实只读冒烟 |
| UNIT-004 | 后台执行耗时操作，完成后刷新芯片/Profile；启停删均二次确认 | 无卡时禁用写按钮并保留读卡器状态；关闭时取消并回收线程 | wxWidgets 3.2.11 x64 Unicode 静态库 | 构建、启动和人工界面冒烟 |
| UNIT-005 | 测试不依赖真实 eUICC | 不删除或放宽失败断言 | MSVC v145 x64 | MSBuild + 测试进程 |
| UNIT-006 | Debug/Release x64 均使用 `SptExLib/wxWidgets/lib/vc_x64_lib` | 缺少外部 wx 路径或 lpac 运行文件时给出明确构建/运行提示 | Windows 10 1903+ | Debug/Release 构建与打包检查 |
| UNIT-007 | 先通过模拟 ePDG/IMS 和 APDU 适配器验证状态机，再接真实 SIM；短信发送必须有明确终态 | AKA、IKE、P-CSCF、IMS 或短信错误分层呈现；不从失败响应猜测成功；LPA 与 IMS 串行占卡 | Windows x64、无 Docker；仅 SMS，无 RTP/音频 | 协议单元/契约测试、模拟端到端、最终真实运营商测试 |
| UNIT-008 | WAL、外键、事务和 schema migration；消息按稳定 UUID 去重；状态、PIN 与 AKA 材料原子提交；所有相对目录以 EXE 目录解析 | 数据库损坏、迁移失败、目录不可写或磁盘满时失败关闭并保留不含敏感值的诊断错误；不丢弃原库；不可导出的 AKA 字段保存状态而非伪造数据 | 数据库固定在 `.\data\esim-manager.db`；日志和临时目录固定为 `.\log`、`.\tmp`；短信、PIN 和 AKA 材料按用户要求明文保存 | 临时数据库单元测试、迁移测试、路径解析/权限测试、凭据写入与日志泄漏测试、崩溃恢复与重复消息测试 |

## 四、执行任务

### 4.1 当前交接

- 当前阶段：VoWiFi 短信架构设计
- 当前计划步骤：`TASK-007` 调查并设计纯 Windows SMS over IMS 路径
- 当前门禁：准备门禁—`有条件通过`（原 eSIM 范围通过；REQ-008 实现尚未通过）
- 最近完成检查点：wxWidgets 3.2.11 的 Debug/Release 均已全量重建成功（0 警告、0 错误），自动测试通过；Release 启动、运行文件完整性与无 wx DLL 依赖已验证。
- 工作区状态：新建完整 ESimManager 工程，所有文件尚未提交；无基线用户代码需要合并。
- 下一步唯一动作：验证可用于 Windows 的 IKEv2/EAP-AKA、虚拟网络和 IMS SIP 组件及许可证，固化 IF-004 实现边界。
- 恢复时先读取：本账本、用户级 `AGENTS.md`、`$manage-long-tasks/SKILL.md`，再检查当前目录状态及参考仓库的 eSIM 相关文件。

### 4.2 任务计划

| 任务编号 | 工作内容 | 状态 | 关联需求 | 文件或接口范围 | 完成条件 |
|---|---|---|---|---|---|
| TASK-001 | 调查参考实现与本机 Windows 开发/设备环境 | `已完成` | REQ-001～REQ-007 | 参考仓库、本机工具链；本账本 | wxWidgets、编译器、PC/SC、LPA 和真实读卡器证据已形成 |
| TASK-002 | 固化 Windows 总体架构、接口、单元设计和测试策略 | `已完成` | REQ-001～REQ-007 | 本账本及待创建项目结构 | IF-001～003、UNIT-001～006、准确验证方式和准备门禁已建立 |
| TASK-003 | 初始化 C++/wxWidgets 项目骨架和基础服务 | `已完成` | REQ-001、REQ-005、REQ-007 | UNIT-001、002、005、006 / IF-001 | Debug x64 构建成功，程序启动，基础测试通过 |
| TASK-004 | 实现 PC/SC、LPA 适配器与 eSIM 业务服务 | `已完成` | REQ-002～REQ-005 | UNIT-001～003 / IF-001、IF-002 | NDJSON、命令转义、PC/SC 和 lpac 子进程适配已实现并通过现有自动测试 |
| TASK-005 | 实现 wxWidgets 原生管理界面 | `已完成` | REQ-002～REQ-006 | UNIT-004 / IF-003 | 核心界面和 Unicode 修复已实现并构建；人工界面验收保留在 TASK-006/TEST-002 |
| TASK-006 | 集成验证、文档、部署与安全复核 | `待开始` | REQ-001～REQ-007 | 全项目 | 自动测试、构建及文档验收完成 |
| TASK-007 | 调查并设计纯 Windows SMS over IMS 路径 | `进行中` | REQ-005、REQ-008 | UNIT-007 / IF-004 | 依赖、许可证、协议状态机、接口、风险和测试策略达到准备门禁要求 |
| TASK-008 | 实现无 Docker 的 VoWiFi SMS Engine、SQLite Store、固定运行目录与 wxWidgets 短信界面 | `待开始` | REQ-005、REQ-006、REQ-008～010 | UNIT-004、007、008 / IF-003～006 | 模拟端到端、固定目录、数据库迁移、PIN/AKA 记录、敏感日志排除、去重与删除通过；有卡后完成真实收发验收 |

### 4.3 变更记录

| 文件、配置或接口 | 变更内容 | 原因 | 关联需求与任务 | 验证方式 | 回滚引用 |
|---|---|---|---|---|---|
| `doc/tasks/2026-08-20-esim-manager.md` | 创建任务账本 | 用户明确启动需求跟踪 | 全部 / TASK-001 | 文件存在且章节齐全 | 不适用：纯文档，可删除新增文件 |
| `src/`、`tests/`、`ESimManager.slnx` | 新建 Windows x64 wxWidgets 应用、PC/SC/lpac 服务和自动测试 | 实现 REQ-001～006 | REQ-001～006 / TASK-003～005 | Debug 构建、测试程序、首次运行截图 | 删除本任务新增文件可回滚；无设备数据变更 |
| `tools/lpac/`、`third_party/cjson/`、许可证文档 | 加入固定版本运行组件、JSON 解析器和许可证 | 支持本机 LPA 运行与可审计分发 | REQ-002～007 / TASK-003、004、006 | 构建复制检查、第三方摘要校验 | 删除新增第三方目录；不影响设备 |
| `README.md`、`THIRD_PARTY_NOTICES.md` | wxWidgets 版本更新为 3.2.11，并修正为直接构建 x64 C++ 工程的命令 | 用户升级依赖；`.slnx` 外层平台映射为 `Any CPU` | REQ-001、007 / TASK-005、006 | 按文档命令完成 Debug/Release 重建 | 恢复旧文档不影响二进制，但会造成版本说明过期 |

## 五、测试与验证

### 5.1 测试计划与结果

| 测试编号 | 测试目标 | 关联需求与任务 | 方法或准确命令 | 预期结果 | 实际结果 | 状态 | 证据 |
|---|---|---|---|---|---|---|---|
| TEST-001 | C++ 领域、服务和适配器单元测试 | REQ-001～REQ-005 / TASK-003、TASK-004 | 构建 `tests\ESimManagerTests.vcxproj` Debug x64 后运行 `x64\Debug\ESimManagerTests.exe` | 无硬件环境覆盖解析、错误和命令转义 | `All ESimManager tests passed` | `已完成` | 2026-08-20 Debug x64 测试输出 |
| TEST-002 | Windows 构建与 wxWidgets 界面冒烟 | REQ-001～REQ-006 / TASK-003、TASK-005 | 分别 MSBuild Debug/Release x64；启动生成的 `ESimManager.exe` | 静态 wx 构建成功，程序启动，核心界面可访问 | wx 3.2.11 Debug/Release 全量构建均 0 警告/0 错误，Release 启动存活；Unicode 源码已修复，仍待人工查看中文 | `进行中` | `x64\Debug\ESimManager.exe`、`x64\Release\ESimManager.exe`、DEF-001 |
| TEST-003 | 真实 lpac/PCSC 硬件冒烟 | REQ-002～REQ-004 / TASK-006 | 先验证读卡器枚举；插入 eUICC 后运行应用只读刷新；写操作仅在用户明确授权后执行 | 无芯片时正确显示读卡器和“未插卡”；有芯片时读取 EID/Profile | 已验证 PC/SC 读卡器路径；用户确认当前无芯片，芯片读取与写操作未执行 | `进行中` | `Generic EMV Smartcard Reader 0`，VID_2CE3&PID_9563 |
| TEST-004 | 安全与敏感信息测试 | REQ-004、REQ-005、REQ-009 / TASK-003、TASK-004、TASK-008 | 单元测试激活码、PIN 和 AKA 材料不进入普通日志或 `.\tmp`；验证仅授权字段进入 SQLite；单操作互斥、取消终态；人工确认破坏性按钮 | 激活码不持久化；PIN/AKA 仅进入 SQLite；日志与临时文件无敏感副本；并发拒绝；启停删有二次确认 | 未执行：新增存储尚未实现 | `待开始` | 待补 |
| TEST-005 | 安装与运行验收 | REQ-001、REQ-007 / TASK-006 | 从 `x64\Release` 启动并检查 lpac/libcurl/许可证与 README；`dumpbin /DEPENDENTS` 检查依赖 | 无 wx DLL 依赖；第三方运行文件完整；应用可启动 | Release 进程成功启动；lpac/libcurl/许可证齐全；依赖表没有 wx DLL | `已完成` | `x64\Release`、2026-08-20 `dumpbin /DEPENDENTS` 输出 |
| TEST-006 | 纯 Windows SMS over IMS 与本地记录 | REQ-005、REQ-008～010 / TASK-007、008 | 模拟 WinSCard AKA、IKE/ePDG、P-CSCF、IMS 401/AKA 和 SIP MESSAGE；验证 EXE 相对目录、SQLite 迁移、明文正文、PIN、软件可见 AKA 材料、不可导出字段状态、去重、删除和崩溃恢复；最终使用已开通 VoWiFi 的真实 SIM 双向短信 | 无 Docker 完成状态机与发送终态；可见材料准确持久化，不可读取的 Ki/OP/OPc 不伪造；数据库位于 `.\data`，日志位于 `.\log`，临时文件位于 `.\tmp`；真实发送和接收可观察 | 未执行：架构设计中且当前无芯片 | `待开始` | 待补 |

### 5.2 未执行测试

当前尚无可运行实现；真实芯片读写因用户明确当前未插入芯片而不能执行。TEST-003 已保留该缺口和替代证据，不能将其标记为完整通过。

## 六、端到端追踪

| 需求编号 | 验收标准 | 架构或单元 | 任务编号 | 文件、配置或接口 | 测试编号 | 结果与证据 | 状态 |
|---|---|---|---|---|---|---|---|
| REQ-001 | Windows 原生构建、启动、核心测试通过 | 候选 wxWidgets App/Application Service；UNIT 待定 | TASK-001、TASK-002、TASK-003、TASK-006 | 待定 | TEST-001、TEST-002、TEST-005 | 待实现 | `待开始` |
| REQ-002 | 发现读卡器并显示脱敏芯片信息 | 候选 Reader Service/LPA Adapter/wxWidgets UI；UNIT 待定 | TASK-001、TASK-002、TASK-004、TASK-005 | IF 待定 | TEST-001、TEST-003 | 待实现 | `待开始` |
| REQ-003 | Profile 生命周期操作真实且失败关闭 | 候选 Application Service/LPA Adapter/wxWidgets UI；UNIT 待定 | TASK-001、TASK-002、TASK-004、TASK-005 | IF 待定 | TEST-001、TEST-003、TEST-004 | 待实现 | `待开始` |
| REQ-004 | 安全下载、取消与终态反馈 | 候选 Application Service/LPA Adapter/wxWidgets UI；UNIT 待定 | TASK-001、TASK-002、TASK-004、TASK-005 | IF 待定 | TEST-001、TEST-003、TEST-004 | 待实现 | `待开始` |
| REQ-005 | 敏感值只进入明确授权的 SQLite 字段，不进入日志/临时文件；二次确认和互斥 | Application Service/LPA Adapter/wxWidgets UI、UNIT-007/008 | TASK-002～004、TASK-008 | IF-002～006 | TEST-001、TEST-004、TEST-006 | 原 eSIM 边界已部分实现；新增凭据存储边界待实现 | `待开始` |
| REQ-006 | wxWidgets 原生核心界面 | 候选 wxWidgets UI；UNIT 待定 | TASK-002、TASK-005 | IF 待定 | TEST-002 | 待实现 | `待开始` |
| REQ-007 | 开发、测试、部署流程可重复 | 全部；UNIT 待定 | TASK-002、TASK-003、TASK-006 | 待定 | TEST-001、TEST-002、TEST-005 | 待实现 | `待开始` |
| REQ-008 | 无 Docker 的 Windows VoWiFi 短信收发 | UNIT-007 | TASK-007、TASK-008 | IF-004、待新增 `src/vowifi/`、`src/sms/` | TEST-006 | 参考实现链路已确认；Windows 依赖与真实 SIM 验证待完成 | `待开始` |
| REQ-009 | 明文记录 PIN 与软件实际可见的 AKA 材料，且不伪造不可导出密钥 | UNIT-007、UNIT-008 | TASK-007、TASK-008 | IF-004、IF-005、待新增 `src/storage/` | TEST-004、TEST-006 | 用户已接受明文风险；存储尚未实现 | `待开始` |
| REQ-010 | EXE 相对的 `.\data`、`.\log`、`.\tmp` 固定目录 | UNIT-006、UNIT-008 | TASK-008 | IF-005、IF-006、待新增 `src/platform/RuntimePaths.*` | TEST-005、TEST-006 | 路径契约已确定；尚未实现 | `待开始` |

## 七、决策与冲突记录

### 7.1 决策记录

| 决策编号 | 触发原因 | 采用方案 | 理由与证据 | 替代方案 | 影响范围 | 替代关系 | 状态 |
|---|---|---|---|---|---|---|---|
| DEC-001 | 用户只给出产品名，且此前要求读取 MDD 网关 | 调查阶段暂按“从 MDD 能力边界提炼独立 eSIM 管理器”推进，不复制通话、短信和网络出口 | 目标目录为空；MDD 已存在清晰 eSIM 子系统；可先做只读调查 | 完整复刻 MDD；仅做桌面工具；仅做后端 CLI | 全部需求和架构 | 被 DEC-004 部分替代 | `已替代` |
| DEC-002 | 任务跨调查、设计、实现与验证阶段 | 使用唯一中文账本并执行双门禁 | 用户明确要求需求跟踪；`manage-long-tasks` 强制流程 | 仅在对话中记录 | 项目全过程 | 无 | `有效` |
| DEC-003 | MDD eSIM API 与完整网关状态耦合且参考取消端点存在异步调用缺口 | 保留 Service → LPA Adapter 分层与模拟测试思想，不复制 Web/API/HUB 实现 | `main.py` eSIM 路径依赖 Hub、线路停启和 Modem 恢复；`lpa.py:283` 与 `main.py:5502` 契约不一致 | 直接复制 MDD eSIM 文件 | 架构、接口、测试 | 被 DEC-004 修订产品形态 | `有效` |
| DEC-004 | 用户明确“不是 web，本机有 wxwidgets，开发一个 windows 版本” | 采用 C++/wxWidgets Windows 原生应用，移除 React/FastAPI/HTTP/会话鉴权方案；保留分层 Service/Adapter 和模拟测试思想 | 用户最新明确指令优先；本机工具链可探测 | Linux Web 应用、Electron、CLI | 全部需求、架构、任务和测试 | 替代 DEC-001 的产品形态，并修订 DEC-003 | `有效` |
| DEC-005 | 用户指定 `SptExLib` 且要求静态库 | 使用其中 wxWidgets 3.2.10、Unicode x64 `vc_x64_lib`，MSVC v145、C++20；项目导入其 `wxwidgets.props` | 静态 Debug/Release 库和现有消费工程均已检查，ABI/工具链明确 | 复制 wx 源码；动态 wx DLL；独立发现的另一份 wx | 构建、部署、UNIT-004/006 | 被 DEC-007 更新版本 | `已替代` |
| DEC-006 | Windows 需要完整 SGP.22 能力但本机无 lpac | ESimManager 与官方 lpac v2.3.0 Windows x64 以独立进程集成；固定发布包 SHA-256；随包保留许可证 | 官方包支持 PC/SC/curl 和所需 Profile 命令；已校验并成功枚举真实读卡器 | 静态链接 libeuicc；Windows 受限 eSIM API；自行实现 SGP.22 | IF-002、UNIT-003/006、许可证和部署 | 无 | `有效` |
| DEC-007 | 用户升级指定 wxWidgets 依赖 | 保持原路径和静态链接方式，版本基线更新为 3.2.11；通过 Debug/Release 全量重建确认兼容 | `version.h` 为 3.2.11；`vc_x64_lib` 和 v145 属性表继续存在 | 锁定旧版 3.2.10；改为动态链接 | 构建、部署、UNIT-004/006、TEST-001/002/005 | 更新 DEC-005 的版本基线 | `有效` |
| DEC-008 | 用户要求不用 Docker，且 VoWiFi 只需短信 | 新能力按纯 Windows SMS over IMS 设计；保留 SWu/ePDG、EAP-AKA、IMS-AKA 和 SIP 短信，删除 Asterisk 语音、WebRTC、RTP 和音频范围 | 短信仍依赖运营商 IMS，但不需要媒体面；参考项目证明 PC/SC SIM 可完成两级 AKA | Docker/WSL 引擎；完整语音 VoWiFi；蜂窝 Modem SMS | REQ-008、UNIT-007、IF-004、TASK-007/008、TEST-006 | 修订原“VoWiFi/短信范围外”边界 | `有效` |
| DEC-009 | 用户选择 SQLite 并确认允许记录短信 | 原方案：使用系统 SQLite 数据库保存短信与状态，并以当前 Windows 用户 DPAPI 加密正文 | 单机桌面程序无需数据库服务；SQLite 事务、WAL和迁移适合本地记录 | 不记录正文；SQLCipher；外部数据库 | UNIT-008、IF-005、TASK-008、TEST-006、隐私说明 | DEC-010 | `已替代` |
| DEC-010 | 用户明确短信记录不需要加密 | SQLite 以普通字段保存短信正文和收发历史，不引入 DPAPI 或 SQLCipher；初始边界仍禁止 PIN 和 AKA 材料持久化 | 遵循用户对本机单用户工具的明确取舍，减少存储实现和迁移复杂度 | DPAPI 字段加密；SQLCipher；不记录正文 | UNIT-008、IF-005、TASK-008、TEST-006、RISK-008、隐私说明 | DEC-011、DEC-012 | `已替代` |
| DEC-011 | 用户随后明确要求记录 PIN 和 AKA 密钥材料 | SQLite 继续不加密，并新增 `credentials` 与 `aka_material`；保存用户输入的 PIN、软件在标准鉴权中实际获得或派生的 AKA 材料；普通运营商 SIM 不允许导出的 Ki/OP/OPc 记为不可用，只有用户为可配置测试卡另行提供时才可保存输入值；所有这些值禁止进入普通日志和临时文件 | 最新用户指令优先；明确区分“持久化软件可见材料”与“从 SIM 导出长期根密钥”，避免产生虚假能力 | 继续禁止凭据持久化；只保存散列；使用 DPAPI/SQLCipher | REQ-005、REQ-009、UNIT-007/008、IF-004/005、TASK-008、TEST-004/006、RISK-008 | 修订 DEC-010 的字段范围 | `有效` |
| DEC-012 | 用户指定数据、日志和临时目录为 `./data ./log ./tmp` | 三个相对路径统一以 `ESimManager.exe` 所在目录解析，不以进程当前工作目录解析；不可写时启动或对应操作明确失败，不静默换目录 | EXE 基准可保证从快捷方式、命令行或其他工作目录启动时行为一致；严格遵循用户指定布局 | `%LOCALAPPDATA%`；当前工作目录；可配置路径 | REQ-007、REQ-010、UNIT-006/008、IF-005/006、TASK-008、TEST-005/006、部署说明 | 替代 DEC-010 的用户目录位置 | `有效` |

### 7.2 冲突记录

| 冲突编号 | 冲突输入 | 优先级或处理结论 | 理由与证据 | 影响产物 | 状态 |
|---|---|---|---|---|---|
| CON-001 | 初始候选 Linux Web 架构与用户最新 Windows wxWidgets 指令冲突 | 以用户最新指令为准，取消 Web 路线 | 用户明确否定 Web 并指定 Windows/wxWidgets | REQ-001、REQ-005、REQ-006、架构、TASK-002～TASK-005、TEST-001～TEST-005、DEC-001/003/004 | 已解决 |
| CON-002 | 自动探测发现另一份 wxWidgets，但用户指定 `SptExLib` 并要求静态库 | 以用户指定路径与静态库为准，其他 wx 路径不参与构建 | 用户最新指令优先；指定路径现为 3.2.11 x64 静态库 | UNIT-004/006、DEC-005、DEC-007 | 已解决 |
| CON-003 | 原范围明确排除 VoWiFi/短信，用户最新要求无 Docker 的 SMS over IMS | 以最新用户指令为准，新增 REQ-008；语音和媒体仍明确排除 | 用户先询问参考实现，随后把目标收缩为仅短信 | 范围、架构、UNIT-007、IF-004、TASK-007/008、TEST-006、准备门禁 | 已解决 |
| CON-004 | 既有设计禁止保存 PIN/AKA 且把数据库放在用户数据目录；最新用户要求保存这些材料并使用 `./data ./log ./tmp` | 以最新用户指令为准，明文保存授权字段并切换为 EXE 相对目录；日志与临时文件仍排除敏感值 | 用户明确连续修正存储内容和路径；DEC-011/012 保留风险与准确能力边界 | REQ-005、REQ-009、REQ-010、IF-004～006、UNIT-008、TASK-008、TEST-004/006、RISK-008 | 已解决 |

## 八、缺陷记录

| 缺陷编号 | 严重程度 | 现象 | 根因 | 修复状态 | 修改位置 | 复测证据 |
|---|---|---|---|---|---|---|
| DEF-001 | 高 | 首次运行截图中读卡器名称正常，但所有中文标签、按钮和状态文本乱码 | 源文件以 `/utf-8` 编译，用户可见文本使用窄字符串；Unicode wxWidgets 按本机窄字符代码页构造 `wxString`，造成 UTF-8 二次误解码 | `进行中` | `src/MainFrame.cpp` | 待重新构建并截图核对 |

## 九、回滚方案

| 变更或风险 | 触发条件 | 回滚步骤 | 数据与兼容影响 | 回滚后验证 | 状态 |
|---|---|---|---|---|---|
| 当前仅新增账本文档 | 用户取消此独立任务 | 删除新增账本及空目录 | 无产品数据或兼容影响 | 工作区恢复为空 | 可用 |
| 后续 eUICC 写操作 | 实现或真实验证可能错误修改 Profile | 默认使用模拟适配器；真实硬件测试需单独确认目标与备份信息；操作前读取状态，操作后复核 | Profile 删除通常不可逆，不能承诺软件回滚 | 重新读取 eUICC 状态并比对 | 待接口设计细化 |
| SQLite 凭据 schema 与便携目录 | 用户取消 PIN/AKA 记录或改回系统用户目录 | 通过向前迁移清空 `credentials`/`aka_material` 并删除相关 UI；关闭程序后由用户备份或删除 `.\data`、`.\log`、`.\tmp`；修改 IF-006 后重新部署 | 已产生的明文备份不会被 schema 回滚自动擦除；目录迁移需显式复制或清理 | 验证旧字段不可查询、日志/临时文件无副本、应用使用新目标目录 | 设计完成，待实现时细化迁移版本 |

## 十、已验证事实

| 事实编号 | 已验证事实 | 证据 | 对任务的影响 |
|---|---|---|---|
| FACT-001 | 任务启动时目标目录为空且不是 Git 仓库；现已初始化并新增完整工程，文件尚未提交 | 启动检查 `Get-ChildItem -Force` 为 0、`git status` 报非仓库；2026-08-20 18:51 `git status --short` 显示全部工程文件为未跟踪 | 可确认所有现有工程文件来自本任务；继续避免覆盖用户后续修改 |
| FACT-002 | 目标目录及父路径没有现有任务账本 | 在父目录检索 `doc/tasks/*.md` 无结果 | 可创建本任务唯一账本 |
| FACT-003 | 用户级 `AGENTS.md` 要求用户说“启动/启用需求跟踪”时使用 `$manage-long-tasks` | `C:\Users\fengz\.codex\AGENTS.md` | 本任务已按 Skill 管理 |
| FACT-004 | MDD 参考仓库为 GPL-3.0-only，存在 PC/SC + lpac 的 eSIM 管理路径 | `mdd-sim-gateway/README.md`、`LICENSE`、`control/app/lpa.py`、`control/app/main.py`、`webui/src/views/Esim.jsx` | 若直接复用代码，新项目许可证与归属必须兼容 |
| FACT-005 | lpac 适配层通过环境变量选定 PC/SC 读卡器与自定义 ISD-R AID，并从 NDJSON stdout 获取进度和最终结果 | `control/app/lpa.py:_env_for_reader`、`run_lpac`、`load_all_ses` | 新项目可建立稳定的适配器接口，并用模拟进程输出测试 |
| FACT-006 | MDD 支持 ESTKme Max/Plus+ 双 SE，使用 ATR、产品 AID 和 SKU 探测 | `control/app/estkme.py` | REQ-002 应保留显式 SE 选择和双 SE 测试 |
| FACT-007 | MDD 前端已验证的有价值交互包括浏览器本地二维码识别、下载分阶段进度、Profile 昵称/启停/删除确认与通知处理 | `webui/src/views/Esim.jsx` | 可作为独立版 UX 验收输入，但需要移除线路停启提示 |
| FACT-008 | 参考实现的取消 API 未等待异步 `cancel_download` | `control/app/lpa.py:283`、`control/app/main.py:5502` | 不能机械复用；新接口需测试实际发送取消信号及最终状态 |
| FACT-009 | 本机安装 Visual Studio Professional 2026、MSVC x64 编译器、CMake 4.2.1、Windows SDK 10.0.26100.0，且 SDK 提供 `winscard.h`/`WinSCard.Lib` | `vswhere`、CMake generator 列表、Windows Kits 文件检查 | Windows x64 C++/PCSC 构建基础可用 |
| FACT-010 | 用户指定 `SptExLib` 为 wxWidgets 实际参考入口，并要求静态链接 | 用户最新指令 | 新工程必须匹配该工程的 wxWidgets 静态库 ABI 与构建配置 |
| FACT-011 | `SptExLib` 提供 wxWidgets 3.2.10、x86/x64、Debug/Release Unicode 静态库；现有工程使用 `v145`、C++20 并导入 `wxwidgets.props` | `wx/version.h`、`lib/vc_x64_lib`、`SptMd5Verifier.vcxproj` | 新项目采用 x64 Debug/Release 与相同属性表 |
| FACT-012 | 官方 lpac v2.3.0 Windows x64 发布包 SHA-256 与 GitHub 资产摘要一致，包含 `lpac.exe`、`libcurl.dll` 和许可证 | 下载包计算值 `4781E867...199A915EA6F` | 可作为固定、可审计的独立第三方运行组件 |
| FACT-013 | Windows 已识别读卡器 `Microsoft Usbccid Smartcard Reader (WUDF)`，USB `VID_2CE3&PID_9563`；lpac 枚举为 `Generic EMV Smartcard Reader 0`，索引 0 | `Get-PnpDevice`、`lpac driver apdu list` | IF-001/002 的真实 Windows PC/SC 路径成立 |
| FACT-014 | 用户确认当前读卡器内没有芯片 | 用户最新说明 | 只能验证无卡状态；不能执行芯片/Profile 真实测试 |
| FACT-015 | 用户指定路径内 wxWidgets 已升级到 3.2.11，`vc_x64_lib` 已重建，属性表支持 Visual Studio 18/v145 | `include/wx/version.h`、`lib/vc_x64_lib`、`wxwidgets.props` | 必须重新链接 Debug/Release，旧构建证据不能代表升级后兼容性 |
| FACT-016 | ESimManager 与 wxWidgets 3.2.11 静态库兼容，Release 不依赖 wx DLL | Debug/Release `/t:Rebuild` 均 0 警告/0 错误；`dumpbin /DEPENDENTS x64\Release\ESimManager.exe` | 依赖升级无需修改工程链接配置或额外分发 wx DLL |
| FACT-017 | MDD 参考实现用 PC/SC SIM 完成 EAP-AKA，用户态 SWu 建立 ePDG 隧道，随后通过 sysmocom Asterisk/pjproject 使用 IMS-AKA 注册并收发 SMS over IMS；语音媒体是可分离上层 | `engine/entrypoint.sh`、`engine/swu_ike.py`、`engine/templates/pjsip.conf.j2`、`engine/templates/extensions.conf.j2` | 仅短信仍需要隧道和 IMS 注册，但可省去 WebRTC、RTP、编解码与通话 UI |

## 十一、风险与阻塞

| 编号 | 类型 | 描述与证据 | 影响 | 缓解或所需动作 | 状态 |
|---|---|---|---|---|---|
| RISK-001 | 产品边界 | 首版已收敛为 Windows x64 wxWidgets + PC/SC + lpac；双 SE 以可选 AID 契约保留，二维码识别不纳入首版 | 避免无边界扩展 | 后续需求变更再纳入二维码/系统内置 eSIM API | 已关闭 |
| RISK-002 | 目标平台 | Windows x64、v145、wx 3.2.11 与 lpac 2.3.0 已完成构建验证 | 无阻塞；发布机需相同或兼容 MSVC 运行库 | README 已更新；仍需 Release 启动测试 | 已缓解 |
| RISK-003 | 不可逆设备操作 | 删除 Profile 可能不可恢复，真实测试可能影响在用 eSIM | 可能造成服务中断或资产损失 | CI 全部使用模拟器；真实写操作需显式确认、二次确认和操作后复核 | 开放 |
| RISK-004 | 许可证 | MDD 为 GPL；lpac 主程序为 AGPL；libeuicc 为 LGPL/商业；wxWidgets 与 cJSON 有各自许可证 | 影响发布与分发 | 不复制 MDD 实现；lpac 保持独立进程并附原始许可证；wx/cJSON 按原许可；最终分发前仍需项目所有者完成法律审查 | 已有技术缓解，法律复核开放 |
| RISK-005 | 参考实现契约 | MDD 取消下载端点把 coroutine 当作布尔值返回，专项测试中未找到取消端点覆盖 | 照搬会导致响应序列化失败或未实际取消 | 新项目重新定义任务控制器并增加取消契约测试 | 已有缓解方案 |
| RISK-006 | VoWiFi/运营商 | SMS over IMS 是否可用依赖 SIM 套餐、区域、IMEI/设备身份、ePDG 与运营商策略；当前无芯片无法实测 | 模拟测试不能证明真实运营商可用 | 协议适配器先模拟；最终必须用已开通 VoWiFi 的真实 SIM 验证，失败须保留准确网络拒绝证据 | 开放 |
| RISK-007 | Windows 协议与许可证 | 参考 SWu 和 sysmocom IMS 代码为 Linux/GPL 体系，不能直接当作宽松许可的 Windows 静态库复制 | 影响实现工作量和产品许可证 | TASK-007 先选定可移植依赖与发布许可证；未完成前不进入 TASK-008 | 开放 |
| RISK-008 | 本地明文凭据与短信隐私 | `.\data\esim-manager.db` 将明文保存通信对象、正文、PIN 和 AKA 材料；便携目录可能位于访问控制较弱或会被整体复制/备份的位置；数据库泄露可能导致账户滥用或鉴权材料暴露 | 高：不仅泄露短信隐私，还可能泄露 SIM PIN 和有效会话材料；用户提供测试卡根密钥时风险更高 | 用户已明确要求记录且不加密；只保存明确授权字段；激活码仍禁止持久化；日志和 `.\tmp` 禁止敏感副本；提供按类型删除与全部清空；文档醒目标注明文和备份风险；发布目录必须由用户自行限制访问 | 开放，用户已接受功能取舍；实现和文档缓解待完成 |

## 十二、质量门禁

### 12.1 准备门禁

| 检查项 | 结论 | 证据或条件 |
|---|---|---|
| 最新目标、范围、非范围和约束已记录 | 通过 | Windows x64、wxWidgets 静态库、PC/SC、独立 lpac；无 Docker 的 SMS over IMS；明文 PIN/AKA 存储；EXE 相对 `.\data/.\log/.\tmp`；明确排除语音/RTP/音频 |
| 验收标准可观察、可测试 | 通过 | 已建立 MSBuild、测试程序、GUI 启动、无卡与有卡硬件验收 |
| 必要架构和单元设计达到可实现程度 | 条件满足 | 原范围 IF-001～003、UNIT-001～006 已完成；REQ-008 已建立 UNIT-007/IF-004，但 Windows 依赖和许可证待 TASK-007 关闭 |
| 每项需求已有任务、范围和测试思路 | 通过 | REQ-008～010 已关联 TASK-007/008、UNIT-007/008、IF-004～006 和 TEST-004/005/006 |
| 工作区基线和用户已有改动已识别 | 通过 | 启动时为空目录；现已初始化 Git，全部工程文件尚未提交 |
| 高风险变更已有回滚思路 | 通过 | 默认仅执行无卡/只读测试；Profile 写操作需 UI 二次确认且真实测试另行授权；删除不可逆已记录 |
| 无改变实现方向的未解决冲突 | 通过 | CON-001 已按用户最新指令解决；剩余未知项可通过本机调查收敛 |

- 门禁结论：有条件通过
- 条件及关闭要求：原 eSIM 范围可继续；REQ-008 只能进行调查和设计。在 TASK-007 验证 Windows IKEv2/EAP-AKA、虚拟网络、IMS/SIP 组件及许可证并完善 IF-004 前，不得开始 TASK-008。真实芯片测试缺口必须保留，不能伪造通过。

### 12.2 完成门禁

| 检查项 | 结论 | 证据或条件 |
|---|---|---|
| 用户最新目标和有效需求逐项验收 | 未满足 | 尚未实现 |
| 端到端追踪闭合 | 未满足 | 尚未实现 |
| 测试已执行或缺口影响已准确记录 | 未满足 | 尚未实现 |
| 缺陷已关闭或成为用户接受的遗留风险 | 未满足 | 尚未进入验证 |
| 决策、冲突、回滚、风险和阻塞状态已更新 | 条件满足 | 已建立初始记录，后续持续维护 |
| 最终差异无范围漂移、无关回退和调试残留 | 未满足 | 尚未实现 |
| 账本与工作区一致，下一步唯一动作为“无” | 未满足 | 当前仍有后续动作 |

- 门禁结论：不通过
- 条件及关闭要求：完成全部有效任务与测试，关闭或接受遗留风险后重新执行。

## 十三、检查点

| 时间 | 已完成 | 新发现或变化 | 影响 | 下一步唯一动作 |
|---|---|---|---|---|
| 2026-08-20 14:45 +08:00 | 启用 Skill、读取模板与规则、检查基线、创建唯一账本 | 目标目录为空；产品与平台边界未定义 | 准备门禁不通过，但可继续只读调查 | 专项读取 MDD eSIM 实现并整理复用边界 |
| 2026-08-20 14:52 +08:00 | 完成 MDD eSIM、认证、PC/SC、安装与前端专项调查 | eSIM 核心可独立分层；完整 API 不能直接抽取；参考取消端点有异步契约问题 | 设计方向已收敛，仍需用户确认目标平台和非范围 | 请求用户确认推荐的 Linux Web MVP |
| 2026-08-20 14:56 +08:00 | 记录用户将产品改为 Windows wxWidgets 原生应用 | Web/FastAPI/React 路线失效；eUICC/lpac 领域规则仍有效 | 重写架构、任务、测试与冲突记录；准备门禁重新评估 | 探测本机 Windows 开发与设备依赖 |
| 2026-08-20 15:02 +08:00 | 记录用户指定 `SptExLib` 路径和 wxWidgets 静态库要求 | 先前自动发现的独立 wxWidgets 路径不再作为默认依赖 | 新工程必须复制/适配 `SptExLib` 的静态链接契约 | 读取 `SptExLib` 工程配置 |
| 2026-08-20 15:08 +08:00 | 用户确认已插入读卡器 | 可验证 Windows PC/SC 与 lpac 真实读取路径 | 仅授权任务内安全的只读探测，未授权 Profile 写操作 | 枚举读卡器并读取芯片信息 |
| 2026-08-20 15:12 +08:00 | 完成真实读卡器、wx 静态库和官方 lpac 验证，固化接口与单元设计，准备门禁通过 | 读卡器存在但用户确认无芯片；官方 lpac 独立进程方案可用 | 允许开始业务实现；TEST-003 芯片/Profile 部分继续未执行 | 创建 v145 x64 wxWidgets 静态工程和基础服务 |
| 2026-08-20 15:12 +08:00 | 完成 Debug 主程序构建和自动测试；用户提供首次运行截图 | 读卡器识别成功；中文界面因窄字符串编码发生系统性乱码（DEF-001） | TASK-003/004 完成，TASK-005 转入 Unicode 缺陷修复；无芯片写操作继续禁止 | 将用户可见中文改为 wxWidgets Unicode 宽字符串并复测 |
| 2026-08-20 15:44 +08:00 | 接收 wxWidgets 升级通知并核对依赖目录 | 新版本为 3.2.11；x64 静态库布局保持兼容，属性表新增 VS18/v145 映射 | DEC-005 被 DEC-007 更新；需重新建立构建、测试和运行证据 | 使用新静态库重建 Debug/Release 并运行自动测试 |
| 2026-08-20 15:47 +08:00 | 完成 wx 3.2.11 Debug/Release 全量重建、自动测试、Release 启动和静态依赖检查 | 新库无需工程改造；无 wx DLL 依赖；第三方运行文件完整 | 升级兼容性已验证；DEF-001 仍缺人工可视复核 | 人工查看 Release 窗口的中文和未插卡提示 |
| 2026-08-20 16:27 +08:00 | 用户将新增能力明确为“无 Docker、仅收发短信” | 语音、WebRTC、RTP 和音频均排除；SMS over IMS 仍需 SWu/ePDG、EAP-AKA、IMS-AKA 和 SIP | 新增 REQ-008、UNIT-007、IF-004、TASK-007/008、TEST-006；准备门禁改为有条件通过 | 验证 Windows 协议组件与许可证并固化 IF-004 |
| 2026-08-20 16:58 +08:00 | 用户确认 SQLite 并允许记录短信正文与收发历史 | 可定义持久消息模型；正文属于本地敏感数据 | 新增 UNIT-008、IF-005、DEC-009、RISK-008；初始方案纳入迁移、DPAPI、去重与删除 | 继续验证 Windows 协议组件与许可证并固化 IF-004 |
| 2026-08-20 16:59 +08:00 | 用户明确本地短信记录不需要加密 | 存储边界改为 SQLite 普通字段，接受数据库文件可直接读取正文的风险 | DEC-009 标记为已替代；新增 DEC-010；同步修订 IF-005、UNIT-008、TASK-008、TEST-006 和 RISK-008；仍禁止保存 PIN、激活码和 AKA 密钥材料 | 继续验证 Windows 协议组件与许可证并固化 IF-004 |
| 2026-08-20 18:51 +08:00 | 用户要求明文记录 PIN/AKA 材料，并指定 `.\data`、`.\log`、`.\tmp` | 存储安全边界和运行目录再次改变；普通 SIM 的 Ki/OP/OPc 仍不可由程序读取 | 新增 REQ-009/010、IF-006、DEC-011/012、CON-004；修订 REQ-005、IF-004/005、UNIT-008、TASK-008、TEST-004/006、RISK-008 和回滚方案；日志/临时文件仍禁止敏感副本 | 继续验证 Windows 协议组件与许可证并固化 IF-004 |

## 十四、完成摘要

- 交付结果：原 eSIM 管理器已进入验证阶段；新增无 Docker SMS over IMS 处于架构设计阶段。
- 需求验收：尚未开始。
- 测试结论：现有自动测试和 wx 3.2.11 Debug/Release 构建通过；TEST-002/003/004/006 尚未闭合。
- 缺陷与风险：见第八、十一章。
- 回滚说明：见第九章。
- 完成门禁：不通过。
- 下一步唯一动作：验证 Windows IKEv2/EAP-AKA、虚拟网络、IMS/SIP 组件及许可证，固化 IF-004。
