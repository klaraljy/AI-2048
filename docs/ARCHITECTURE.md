---
id: AI2048-2-ARCHITECTURE
version: 0.2.0
status: Approved
owner: klaraljy
stage: S3
last_verified: 2026-12-26
related: REQUIREMENTS.md, ADR/ADR-002-architecture.md, PROJECT_PLAN.md
---

# AI-2048-2 架构（S3 Approved）

> **Approved（用户 2026-12-26 认可）**。配套：正式需求见 [REQUIREMENTS.md](REQUIREMENTS.md)，决策记录见 [ADR-002](ADR/ADR-002-architecture.md)，技术栈见 [ADR-001](ADR/ADR-001-technology-stack.md)。
> 本文件是结构与边界，不是实现代码。所有路径/模块名均为 S3 设计，S4 前**尚不存在**。

## 1. Context

- **系统边界**：单用户、离线优先的 2048 工具。包含 ①C++20 规则/AI 核心；②Windows 本地 host 提供的网页 UI；③Android 离线 APK（WebView + JNI）；④无头基准/CLI。没有云服务、账号、远程排行榜或外部 AI 服务。
- **用户/外部系统**：用户（玩家/评测者）；Windows 11 x64 本机文件系统；用户的浏览器（本机）；Android OS/WebView；可选测试设备；只读的 TDL2048+ 权重资产。可选的 EGTB Standalone 探针在本机缓存中隔离运行，不是产品依赖。
- **输入**：方向键/WASD/hjkl/触屏/按钮；新游戏、撤销、设置；固定种子集与 AI 配置（CLI）；经校验的第三方权重/许可文件。
- **输出**：棋盘/移动轨迹/动画/音效/分数；最高分与设置；基准 JSON/CSV 报告与退出码；规则/AI 版本标识。
- **信任边界**：下载的第三方源码/权重先做许可/SHA256 审查，视为不可信；AI 的建议只是**建议**，必须经 core 校验后才可能改变状态；WebView 只加载本地资源、不加载远程内容；桌面 host 只绑定 `127.0.0.1`，不暴露公网；不记录用户隐私/密钥。
- **核心约束**：C++20 + MinGW GCC 13.1.0 + CMake 3.31.6 + Ninja 1.12.1（ADR-001）；纯 CPU；TDL2048+ 只用于标准规则；easy/hard 用 policy-aware AI；旧仓库只读；所有写入限本项目/本项目缓存。

## 2. Modules

| 模块（S4 计划目录） | Responsibility | Allowed Dependencies | Forbidden Dependencies |
|---|---|---|---|
| `src/core` → `ai2048_core`（静态库） | 4×4 规则唯一实现：Board/Move/Merge/Score/Spawn、`SpawnPolicy`（normal/easy/hard）、`RulesetRegistry`、显式 PRNG 状态、`GameState`/历史快照（undo）、显式边界与错误；实际落子/合并只由 core 应用 | C++20 标准库；其它 core 单元；纯接口的 `IEvaluate`/生成器接口 | UI、网络、文件系统、线程、平台 API；禁止另一份走子/生成规则 |
| `src/ai` → `ai2048_ai`（静态库） | `MoveAdvisor` 接口、搜索/评估、AI 配置与统计；`Tdl2048Advisor`（仅 `std-v1`）；`PolicyExpectimaxAdvisor`（easy/hard，严格用 core SpawnPolicy 的 chance 枚举）；**hell 专用 `AdversarialSpawner`（确定性最坏落点+最坏数值）与 `AdversarialAdvisor`（minimax）**；返回经校验的合法方向 | core（调用合法走子/评估接口）；隔离的 TDL 适配 target | UI、网络、规则实现；不得把 0.9/0.1 的 TDL 搜索用于 easy/hard；不得把随机期望用于 hell |
| `third_party/tdl2048` | 固定 commit 的 TDL2048+ 上游源码（MIT），单独 target/许可；第一方只写薄适配，不混入 `src/` 风格 | 上游自身；由 `src/ai/tdl` 引用 | 修改上游习惯/无记录补丁；成为规则源 |
| `src/protocol` → `ai2048_protocol` | 与传输无关的请求/响应/快照 DTO 与 JSON codec、协议版本；**不含规则/AI** | core 的公开类型；标准库/JSON 依赖（S4 选型） | 规则逻辑、AI 搜索、文件/UI 副作用 |
| `src/host` → `ai2048-host`（Windows 可执行） | 桌面 composition root：`GameSession` 单一状态所有者、本地静态资源 HTTP(127.0.0.1)、WebSocket 协议、AI 工作线程、会话/世代取消、日志/错误映射 | core、ai、protocol；本地 `web/` 资源 | 规则/AI 的第二份实现；绑定公网；绕过 core 直接改棋盘 |
| `src/bench` → `ai2048_bench`（库） | 种子集读取/校验、批量对局、配对 A/B、统计（均分/中位/分位/到达率）、计时、峰值内存采样、报告模型 | core、ai、protocol DTO（如复用） | UI；玩法规避（如 undo/提示）；把单局最高当平均 |
| `src/cli` → `ai2048-cli`（可执行） | 无头入口：`bench`、`selfcheck`、规则/AI 版本测例；解析参数、调用 bench、输出报告 | core、ai、bench | UI；直接输出未测得的“通过” |
| `web/` | 唯一的网页 UI 源：DOM/Canvas/CSS、输入、动画、音效、设置/最高分、`Transport` 抽象（WebSocket / JNI），只渲染引擎快照 | 浏览器/WebView API、protocol 语义 | 任何走子/合并/生成/计分/终局规则；直接调用 AI；另一份“本地规则回退” |
| `android/` | 薄 Android shell：Activity + WebView 加载由 `web/` 同步的资源；JNI bridge；权限/生命周期；不写规则 | core、ai、protocol、`web/` 资源拷贝 | 第二套 Kotlin/JS 规则；独立 AI 实现 |
| `tests/` | 各层测试：GTest 单测/差分、协议契约、host/bench 集成、UI/Android 端到端、资源/许可检查 | 被测模块 | 只测 mock 不测真实规则、跳过当通过 |
| `benchmarks/` | 版本化固定种子集与配置；只读数据 | — | 把不同 ruleset/种子集混在一个版本 id |
| `scripts/` | KIT 门禁、Web 资源哈希同步、打包、辅助生成；不含游戏逻辑 | 工具链 | 未登记全局依赖；写入用户其它目录 |

**分层依赖方向**：`core ← ai ← bench/cli/host/JNI`；`core ← protocol ← host/JNI`；`web` 只依赖抽象 transport；`android` 是传输/JNI 外壳。禁止循环依赖、禁止 UI/网络/文件系统回流进 core。

## 3. Key Flows

### 3.1 Success — 玩家走子（Windows 网页或 Android）

1. UI 通过 transport 发送 `new_game {difficulty, seed?}`（省略 seed 时由引擎用安全源生成并回传种子）。
2. `host`/Android JNI 把请求交给 `GameSession`（引擎侧唯一写者）；core 用 selected ruleset 创建 `GameState`（2 个初始方块、RNG 状态、ruleset id），返回只读快照（board、score、legal moves、game over、ruleset id、state_seq）。
3. 玩家输入方向 → `move {dir}`。core 先判合法：非法则返回 `moved:false`，**状态、分数、PRNG 均不变**；合法则走子/合并/计分（2048 后继续），若终局则结束，否则按当前生成器生成一个方块（normal/easy/hard 用 `SpawnPolicy`；hell 用 `AdversarialSpawner`，见 §3.2.1），返回新快照与 `MoveResult`（含方块的 from→to、合并标记、spawn 位置/数值），供 UI 播放动画/音效。
4. UI 只根据引擎返回的事件渲染与更新本地显示；不得在 JS 侧重新算规则。

### 3.2 Success — AI 提示/自动演示

1. UI `ai_move {profile, state_seq}` → session 校验 `state_seq` 并复制不可变快照/世代号。
2. `MoveAdvisor`：
   - `std-v1`：`Tdl2048Advisor`（4x6patt + DG，2/4-ply 档）用 TDL 自有位棋盘搜索。
   - `easy-v1` / `hard-mix-v1`：`PolicyExpectimaxAdvisor` 从 core 的 `SpawnPolicy::EnumerateOutcomes(board)` 取精确 (cell,value,prob) 列表做 chance 期望；只返回合法方向。
   - **地狱模式（hell-v1）**：独立 `AdversarialAdvisor`（minimax/alpha-beta 可选）；对手不是随机事件，**不使用 TDL/`PolicyExpectimaxAdvisor` 的随机期望**。它读取与 `AdversarialSpawner` 相同的确定性生成规则/评估。
3. 结果带 `state_seq` 返回；若仍是当前世代，UI 显示提示或由用户/自动演示把该方向作为普通 `move` 发给 core（**仍经 core 合法性与生成**）。若新游戏/撤销/重开已使 `state_seq` 过期，结果丢弃。
4. 超时/取消：搜索保留已找到的最佳合法步；若尚未有合法候选则返回明确错误；取消不改变棋盘。

### 3.2.1 Success — 地狱模式 `hell-v1`（REQ-010 / REQ-011）

1. `new_game {difficulty:"hell", seed?}` → `hell-v1`：初始两个方块按**标准随机 90/10、均匀空格**生成（由 seed 决定、不搞对抗放置）；此后 `AdversarialSpawner` 接管。
2. 玩家合法走子并合并后、若未终局：`AdversarialSpawner` 枚举所有 `(空 c, v∈{2,4})`，用第一方 `Evaluate` 计算「玩家最优合法回应」的评估上界 `M(c,v)`，选 `M` 最小者；平局用固定顺序（行优先、同格 2 先于 4）。core 只负责把选中的 spawn 落下；初始后 hell 不再消耗 PRNG。
3. 人类可在 UI 所有模式使用**撤销**（包括 hell），`undo` 由 core 的历史快照精确恢复（含标准模式的 RNG/分数）；AI/自动演示/搜索/基准**绝不调用 undo**。标准基准的“无 undo”只是评测协议，不是 UI 限制。
4. AI 提示/自动玩调用 `AdversarialAdvisor`：玩家 max、spawner min；返回合法方向；深度/评估权重在 S4 实测调校，但不改 hell 规则；TDL/PolicyExpectimax 不参与 hell。

### 3.3 Success — 撤销、重开、设置

- 撤销：仅由 core/GameSession 维护的**有界历史栈**（快照或反向差分 + 旧 RNG 状态）恢复；UI 发 `undo`，返回恢复后的快照与反向动画所需的 move 记录。**人类在所有模式（含 hell）始终可用撤销；AI/搜索/基准不得调用 undo**；标准规则对外基准配置按公开口径不放撤销。
- 重开：新 `new_game` 递增 session 世代并取消进行中的 AI；旧请求响应丢弃。
- 设置/最高分：UI 自己的版本化 `SettingsStore`（localStorage/WebView 持久存储）单写；引擎不写；升级需按版本迁移并保留旧数据，不静默清空。

### 3.4 Success — Android 离线

- APK 内打包 `web/` 构建产物与 C++ 共享库；WebView 加载本地资源，`NativeTransport` 通过 `window.AI2048Native` 的异步请求调用 JNI；JNI 只做参数/返回 DTO 翻译，调用同一 `ai2048_core`/`ai2048_ai`/`protocol` 语义。
- 资源同步以脚本生成哈希清单；`web/` 是唯一 UI 源，禁止手工维护 Android 副本导致漂移。断网下所有游戏与 AI 功能可用。

### 3.5 Success — 无头基准

- `ai2048-cli bench --seeds <file> --ruleset std-v1 --ai tdl ...` 读取固定种子集 → 对每局创建 `GameState` + advisor → 循环 AI 走子直至 game over（无 undo/提示）→ 记录分、最大块、到达率、步数、每步 wall time/RSS → 报告写入用户指定路径（唯一 run 目录，原子写）。
- 基线对比必须同 ruleset、同种子集、同 AI 配置；旧引擎 15% normal 不作为标准同种子基线（见 REQUIREMENTS AC-003 口径修订）。

### 3.6 Failure

- **非法/未知请求**：protocol 返回明确错误码/消息；session 状态不变；UI 显示提示并保持可操作；不得 JS 私自模拟。
- **权重缺失/损坏/哈希不符**：拒绝加载 TDL，报告清晰错误（可选显式降级到 policy advisor；必须显示实际使用的是哪个 AI，不得静默）。
- **AI worker 失败/超时**：记录错误；若已有合法最佳步可返回（标记部分搜索）；否则 UI 提示 AI 不可用；不会修改棋局除非用户/自动演示再次发合法 `move`。
- **无合法步/棋盘满**：core 返回 `game_over:true`，无 spawn；UI 显示结束并可新开。
- **保存失败/损坏**：设置/最高分保留上一个有效版本；报告写失败则退出非零；不覆盖用户已有文件（用唯一路径/临时+改名）。
- **host 端口占用/断连**：启动失败明确报错/换端口规则；UI 显示重连状态，不用本地 JS 规则继续。

### 3.7 Cancellation / Recovery

- `GameSession` 维护单调 `state_seq`/`generation`；任何新游戏/撤销/重开使旧 AI 结果失效；取消仅丢弃结果，绝不部分应用。
- AI 运行在独立工作线程，状态变更只在 session 所有者线程；UI 事件循环/动画在 worker 计算期间保持响应。
- 进程崩溃/被杀：活动对局可丢（未要求持久化），最高分/设置落盘前用原子写；下次启动不显示损坏状态。基准被杀保留已写标记/部分报告或临时文件，不谎报完成。
- 测试/构建失败保留原文件与现场；不删除已有文档/用户数据。

## 4. State and Data

| State/Data | Single Writer | Readers | Persistence |
|---|---|---|---|
| 活动 `GameState`（board、score、步数、终局、ruleset id） | `GameSession`（host 或 Android JNI 内的引擎实例） | 同一 session 的 UI 快照、bench 统计 | 仅内存；崩溃丢失可接受 |
| PRNG 状态 / undo 历史栈 | core/GameSession | core、undo 流程 | 仅内存（每局）；undo 不影响基准（基准禁用） |
| `RulesetRegistry` / `SpawnPolicy` 参数/id | 第一方源码（编译期不可变） | core、ai、protocol、报告、UI 显示 | 随程序版本；每次报告记录 id |
| TDL 权重 `4x6patt.w` 与许可/哈希 | 发布资产只读（安装/缓存文件） | ai worker、依赖清单 | 本地文件；SHA256/来源记录；不提交 Git |
| AI 搜索临时结果/统计 | ai worker（结果交回 session 后失效） | session/UI debug 面板 | 不需要持久化 |
| UI 设置/最高分 | `web` SettingsStore（每个平台本地 UI 存储） | UI | localStorage / WebView 本地存储；按 schema 版本迁移/保留 |
| 基准种子集（`benchmarks/`） | 项目维护者/PR | bench、cli | 只读文件；版本+哈希 |
| 基准报告 | `ai2048-cli bench`（每次运行唯一输出） | 用户/评审 | 用户指定目录；原子写；记录 commit/配置/种子哈希 |
| 研究缓存/第三方下载 | 研究/构建脚本 | 开发/研究 | `E:\DeepSeekProjects\_tmp\AI-2048-2\`；不入 Git |

## 5. Irreversible Operations

| Action | Sole Decision Point | Allowed Root | Evidence | Rollback |
|---|---|---|---|---|
| 修改旧仓库 | 永不 | — | 用户决定（2026-12-26） | 不适用 |
| 删除/覆盖项目或用户文件 | 用户明确命令 | 本项目 `E:\DeepSeekProjects\AI-2048-2` 或用户指定路径；缓存仅本项目 `_tmp\AI-2048-2` | 备份/列清单/diff | 备份或 Git 历史 |
| 安装/升级工具 | 用户批准 | `D:\Codex Tools`（优先，新目录） | 版本/命令/结果 | 保留旧版，不覆盖 |
| 下载/生成大权重或表 | 用户预算批准 | 仅项目缓存/经批准目录 | 体积/时间/哈希预估 | 重下/保留原件 |
| 本地 Git init/提交 | 用户已授权本地 | 项目根 | status/diff/测试 | reflog/备份；不重写历史 |
| push/发布/改远程 | 另行明确批准 | — | — | 不适用 |

## 6. Quality Scenarios

| ID | Scenario | Measure | Verification | Links |
|---|---|---|---|---|
| QA-01 | 规则实现是否正确可对拍 | 65536 经典 4-bit 行状态 + 随机/高位边界棋盘 0 不匹配；无静默截断 | 慢速参考实现差分 + 单测 | REQ-002/AC-002 |
| QA-02 | 同种子是否可复现 | 重复运行逐局分数/轨迹相同；1 vs N 线程逐局相同 | 固定种子回归/线程 A/B | REQ-004/AC-004 |
| QA-03 | AI 是否真的更强 | 标准规则目标机 ≥100 局均分 >100k 且配对显著优于新核心基线；SHOULD 1000 局 ≥400k | 固定种子本机基准（E4） | REQ-003/AC-003 |
| QA-04 | 交互是否可用 | 默认 AI 目标 p95 ≤1s、峰值 ≤4GB；AI 思考期间 UI 帧/输入仍响应；取消后不落旧子 | 基准 + 浏览器/安卓响应测试 | REQ-004/AC-004、REQ-006/AC-006 |
| QA-05 | 难度生成是否可信 | 声明分布=实测分布（统计容差）；概率和为1；空格概率>0；数值/位置独立；AI chance 同分布 | 枚举/采样测试 + 用户试玩 | REQ-005/AC-005 |
| QA-06 | Windows 与 Android 是否同源 | 同种子/同规则/同配置的走子与终局一致；无第二套规则 | 跨端对拍/检查源码 | REQ-007/AC-007 |
| QA-07 | 是否真正离线/隐私 | 断网完成完整对局/AI/撤销；无外部请求/遥测/密钥日志 | 网络隔离端到端 + 审查 | REQ-006/AC-006、REQ-007/AC-007 |
| QA-08 | 失败是否隔离与可恢复 | 非法移动不改状态/RNG；AI 取消不落子；缺权重/断连显式错误、不静默回退；报告原子写 | 故障注入/契约测试 | REQ-002/AC-002、REQ-006/AC-006 |
| QA-09 | KIT 是否真能拦住坏代码 | 故意违规示例必须失败；修复后通过；零告警、测试数>0；依赖清单完整 | KIT 反例/正例门禁 | REQ-001/AC-001、REQ-009/AC-009 |
| QA-10 | 1000 局基准是否可完成 | 在目标 16GB 机器完成并记录耗时/峰值；不 OOM；不同 ruleset 不混表 | 目标机 E4 基准 | REQ-003/AC-003、REQ-004/AC-004 |
| QA-11 | hell 最坏生成是否正确/确定 | 固定局面暴力枚举与 `AdversarialSpawner` 选择一致；初始后面无额外 RNG；seed+走子轨迹可复现；2 或 4 均可能被选中 | 枚举器单测/固定种子回归/UI 撤销测试 | REQ-010/AC-010 |
| QA-12 | hell 对抗 AI 是否可用 | `AdversarialAdvisor` 返回合法步、不调用 undo、不借用随机期望；固定种子 hell 对局完成，基线对照与延迟有记录 | 单测/固定种子对局/性能采样 | REQ-011/AC-011 |

## 7. Decisions

| ADR | Decision | Reason | Cost |
|---|---|---|---|
| [ADR-001](ADR/ADR-001-technology-stack.md) | C++20 原生核心 + GCC13.1.0/CMake/Ninja + MIT TDL2048+ 主线；EGTB GPL 只作可选探针 | 当前硬件/许可/工具链综合最优 | TDL 研究代码集成、未在本机验证性能 |
| [ADR-002](ADR/ADR-002-architecture.md) | **单一 C++ 核心 + 超薄 host/JNI + 同源网页 UI**；移除旧 JS 规则回退（LocalTransport 不再模拟规则） | 消除规则漂移/重复实现；Web/Android 共用语义；符合用户保留 UI 的意愿 | 需要协议/JNI 维护；引擎不可用时 UI 无离线 JS fallback |
| ADR-002（同上） | 标准 `std-v1` 用 TDL 搜索；easy/hard 用第一方 `PolicyExpectimaxAdvisor`，严格读 `SpawnPolicy` | TDL 的 0.9/0.1 写死，无法诚实优化 easy/hard；避免错误世界模型 | hard AI 初版强度可能低于标准 TDL |
| ADR-002（同上） | §3.1 `SpawnPolicy` 使用显式 H2 三意图混合与整数/定点权重、纯函数、无隐藏状态；normal/easy/hard 参数已确认 | 可手算/可测/可复现，替代旧 hard 复杂调参 | 新难度手感需试玩；参数调整需升 ruleset id |
| ADR-002（同上） | 新增第 4 档 `hell-v1`：初始两格标准随机+seed，之后确定性 `AdversarialSpawner`（最坏落点+最坏数值）；人类撤销始终可用、AI 不撤销；独立记录 | 用户明确要更难的对抗生存模式；保留随机开局与人类撤销 | 极难、独立计分；评估函数/深度 S4 调优 |
| ADR-002（同上） | hell 专用 `AdversarialAdvisor`（minimax），不使用 TDL/PolicyExpectimax 的随机期望 | hell 是确定性对手；用户把 AI 算法视为项目核心 | 需新写对抗搜索/评估；初版强度待实测 |
| ADR-002（同上） | 网页源唯一在 `web/`，Android 资源由脚本复制并校验哈希 | 防止旧项目「APK 里旧 UI」漂移 | 构建需同步步骤（纳入 KIT/CI 脚本） |

## 8. Risks / Open Questions

| Item | Impact | Next Action |
|---|---|---|
| H2 与 easy-v1 已确认（2026-12-26）；hell 核心/初始标准随机/撤销始终可用/AI 纳入也已确认；评估函数、搜索深度和平局细节留 S4 调优 | 新增 REQ/AC/TASK 已同步；hell AI 强度/性能需实测 | 按 REQ-010/011 实现；S4 记录实测，不改确定性生成规则 |
| 旧 normal 15% 非标准，旧引擎不能直接作标准同种子基线 | SC-03 比较口径需修订 | **已确认 2026-12-26**：改用新核心 std-v1 第一方/获许可基线；旧分数仅历史参考 |
| TDL 在 5500U 的实际搜索速度/内存未知 | 可能达不到默认 p95≤1s 或 400k 目标 | S4 先 10–30 局测速，再 100/1000 局；必要时调档/记录例外 |
| TDL 上游无测试/CI，适配层/坐标转换有错位风险 | AI 输出被 core 拒绝或变弱 | 适配层单测 + 全合法步验证 + 固定种子对拍；第三方隔离 |
| hard AI 初版只求合法/正确 policy-aware，强度可能不如标准 | 用户对 hard AI 体验不满 | 先交付正确分布；后续可在同一 `PolicyExpectimax` 接入 n-tuple 叶子评估（不改变生成规则） |
| 旧 Web/Android 已有大量实现细节（撤销动画、音效、触屏、APK 构建链） | 升级可能漏功能 | S4 前做旧功能对齐清单；以旧项目只读为参照；E2E 覆盖 |
| Android 真机/模拟器是否可得、最低版本未定 | E4 验证可能缺设备 | 用户确认；无真机则明确记录未验证项，不伪造 |
| 依赖/权重体积、哈希/许可清单未建立 | 供应链/发布风险 | S4 引入时登记 TDL commit/模型卡/权重 SHA256；GPL 仅探针隔离 |

## 9. Interface Contracts（S3 方向，S4 冻结细节）

- **传输无关请求**：`{id, op, payload}` → `{id, ok, result | error{code,message}}`；`op` 至少包括 `new_game`、`move`、`undo`、`state`、`ai_move`、`cancel_ai`、`list_rulesets`。请求/响应带 `protocol_version`；不兼容版本明确拒绝而不是猜测。
- **快照**：`board`（16 格指数或等价可读形式）、`score`、`step_count`、`ruleset_id`、`legal_directions`、`game_over`、`state_seq`；必要时 `spawn_policy` 版本/参数摘要。
- **`SpawnPolicy` 契约**：输入只读 board + ruleset（以及由 core 管理的 RNG 状态）；输出 `p4`、每个空格的整数权重/概率、可选 `EnumerateOutcomes`；**不调用 AI、墙钟、全局可变参数**。normal/easy 均匀；hard 按 REQUIREMENTS §3.1 H2 三意图混合（A 最高可贴方块 45% + B 行列压力 30% + C 均匀 25%）。实现用整数/定点权重 + 整数 CDF 抽样、数值/位置独立；不得依赖 `std::exp`/libm 浮点结果决定分支。hell 的确定性对抗生成另设接口，不走随机 SpawnPolicy。
- **`AdversarialSpawner` 契约（hell-v1）**：输入只读 `GameState`（无 RNG）；输出确定性的 `(cell,value)`；必须枚举全部合法 `(空,2/4)`，计算 `M(c,v)=max_{玩家合法一步} Evaluate`，取最小；平局固定序（行优先、2 先于 4）。初始两格不经过它；之后不消耗 RNG；不使用墙钟/随机/AI 的未声明状态。
- **AI 结果**：`{direction, profile, stats{nodes, depth, elapsed_ms, ...}, state_seq}`；方向必须由 core 校验合法；取消/过期结果不得应用。`std-v1` → `Tdl2048Advisor`；`easy-v1`/`hard-mix-v1` → `PolicyExpectimaxAdvisor`；`hell-v1` → `AdversarialAdvisor`。AI 不调用 undo。
- **协议/Core 版本**：`protocol_version`、`ruleset_id`、`ai_adapter_version`、`weight_sha256` 在快照/报告/诊断中可读；不兼容或缺失时明确报错。

## 10. Approval

- 2026-12-26：用户认可 S3；本架构 v0.2.0 与配套 REQUIREMENTS/ADR-002 进入 Approved，下一步 S4 首切片 KIT。
- **Host 安全边界**：HTTP/WS 只绑 loopback；静态资源仅来自打包的 `web/`；不执行远程代码/不联网；Android 只加载本地资产；`web` 不实现规则回退。
