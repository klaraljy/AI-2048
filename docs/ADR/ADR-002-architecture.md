---
id: AI2048-2-ADR-002
version: 0.2.0
status: Approved
owner: klaraljy
stage: S3
last_verified: 2026-12-26
related: ../REQUIREMENTS.md, ../ARCHITECTURE.md, ../PROJECT_PLAN.md, ADR-001-technology-stack.md
superseded_by:
---

# ADR-002: 单一 C++20 核心、同源 Web/Android 前端与可解释状态生成

- **状态**：Accepted（用户 2026-12-26 认可；frontmatter status: Approved）
- **日期**：2026-12-26
- **决策所有者**：用户（klaraljy）
- **相关需求**：REQ-001~009 / AC-001~009（重点 REQ-002、003、004、005、006、007）；详见 [REQUIREMENTS.md](../REQUIREMENTS.md)

## Context

S1-R 已批准 C++20 原生栈与 TDL2048+（MIT）第一主线；S2 批准了目标、范围、验收与 KIT 先行。现在还缺一个可落地的整体结构，同时要解决旧项目暴露的四类问题：

1. **规则重复/漂移**：旧网页有 `LocalTransport` 和 JS 权重表副本，允许在引擎不可用时用 JS 跑规则；旧注释/实现里多次出现规则、生成分布和权重表分叉。
2. **标准口径被污染**：旧 normal 实际 15% 出 4，旧 hard 又是 88% 加权 + `exp(score×0.60)` 的多项启发式，导致公开标准成绩不可直接比较、难度规则难解释。
3. **Web/Android 同源靠手工**：旧 Android 的 `assets/web` 是 `web/` 的手工副本，曾发生「桌面改了、APK 里还是旧 UI」；必须用可校验的单一 UI 源。
4. **TDL 的搜索假设固定为 90/10 均匀**，不能原样拿来给 easy/hard 算 chance；若混用会让 AI 的世界模型与真实生成规则不一致。

## Options

### A. 单一 C++ 规则核心 + 超薄 host/JNI + 同一份 HTML UI（**采用**）

- **做法**：`core` 唯一实现规则/RNG/生成；`ai` 读 core 的 `SpawnPolicy`；Windows 本地 host 提供 loopback 静态资源 + WebSocket 协议；Android 在同一份 `web/` 上通过 JNI 调用同一 `core/ai/protocol`；UI 不做规则/不保留 JS 规则回退。
- **优点**：彻底消除双规则；桌面/Android 共享同一语义与同一 UI 源；保留用户认可的旧 UI/Android 资产（可升级而非推倒重来）；TDL 只绑定标准规则，不污染难度模型；适合 KIT 门禁。
- **缺点**：需要写/冻协议、host 与 JNI 桥；引擎不可用时 UI 不能用 JS 继续玩（必须显示错误/重连）；构建多一个本地服务/Android 同步步骤。

### B. 保留旧的双实现（C++ 引擎 + JS LocalTransport 规则/权重表）

- **优点**：改造成本看起来最低；引擎断线时网页仍能本地玩。
- **缺点**：规则、生成权重、难度公式存在第二份实现；必然重演旧项目漂移/分数不可比；难度重设计要同步 JS；KIT 无法用一个门禁约束整个语义。**拒绝**。

### C. 每个平台写原生 UI（WinUI/Qt + Kotlin Compose）

- **优点**：原生手感/性能最佳，无 WebView。
- **缺点**：旧 UI 资产全部重写；Windows/Android 两套 UI 代码与两套 E2E；大量时间从算法/核心移走，不符合用户「旧 UI/Android 做得不错，升级即可」的偏好。**首版拒绝**（未来可另立 ADR）。

### D. 全部用 C++→WASM/JS 统一跑（浏览器 + Android WebView）

- **优点**：单一部署介质、跨平台简单。
- **缺点**：需要 Emscripten/WASM 工具链（未装）；性能/内存受浏览器限制；TDL 需要 WASM 化且难用上本机原生 CPU 极限；Android JNI 现有经验被丢弃。**拒绝为主力**（未来仅可作网页演示编译目标）。

### E. 只保留 C++ 无头引擎、不做 Web/Android

- **优点**：最小工作量。
- **缺点**：违背用户明确要求：旧网页 UI、Android 都保留并按新规范升级，不是永久后置。**拒绝**。

## Decision

1. **单一规则源**：`src/core` 的 C++20 实现是唯一规则/生成/计分/终局/PRNG 实现。`web/` 不得实现任何走子/合并/生成/计分规则，不保留旧式 JS 规则回退；AI/benchmark/host/JNI 都只调用 core。旧 JS 的 LocalTransport/权重表副本不迁入。
2. **规范棋盘与边界**：core 使用可表示到 131072（至少指数 0..17）的规范棋盘表示（计划 `std::array<uint8_t,16>` 指数）；旧的 4-bit/32768 硬上限不继承；若以后为了热路径加位棋盘，必须是等价优化并通过全量差分，禁止静默截断。TDL 自有位棋盘只存在于隔离适配层，边界做显式转换测试。
3. **AI 适配边界**：
   - `std-v1`：`Tdl2048Advisor` 使用 TDL2048+（MIT，锁 commit）+ `4x6patt.w` + DG + expectimax；AI 只给方向建议，core 再校验并应用。
   - `easy-v1` / `hard-mix-v1`：使用第一方 `PolicyExpectimaxAdvisor`，chance 枚举来自同一 `SpawnPolicy`；**禁止**把 TDL 写死的 0.9/0.1 均匀搜索用于 easy/hard。TDL 的剩余可用部分是未来可选的叶子评估器（另评）。
   - `hell-v1`：使用第一方确定性 `AdversarialAdvisor`（minimax，玩家 max、spawner min），与确定性 `AdversarialSpawner` 使用同一合法走子与第一方评估；**禁止**把 TDL 或 `PolicyExpectimaxAdvisor` 的随机期望模型用于 hell。
   - AI 在工作线程运行；状态变更只在 session 所有者线程；新游戏/撤销/重开通过 `state_seq`/世代丢弃过期结果；取消不落子。
4. **难度状态生成**（REQ-005；normal/easy/hard 参数已由用户 2026-12-26 确认）：采用 [REQUIREMENTS.md §3.1](../REQUIREMENTS.md) 的 **H2 三意图混合**。`normal=std-v1`（p4=0.10，均匀）；`easy-v1`（p4=0.05，均匀）；`hard-mix-v1`（p4=0.20）：每次生成位置以 0.45 的「贴最高可贴方块（上下左右正交邻格，最大不可贴时依次找次高）」意图、0.30 的「堵行列」意图（按 `f(c)=max(行占格数,列占格数)` 权重 `[1,2,4,8]`）、0.25 的纯均匀意图混合；数值与位置独立。A 的语义与 H2 精确公式见 REQUIREMENTS §3.1。不沿用旧 hard 的 `HostileScore`/`exp`/88% 权重；决策路径用整数/定点，不依赖 libm；全部空格概率 >0、和为 1；任何参数改动升 ruleset id 并作废旧成绩对比。
5. **状态与持久化所有权**：活动 `GameState`/PRNG/undo 栈只在 engine/session；UI 只读快照；最高分/设置由 UI 的版本化 SettingsStore 写（localStorage/WebView），引擎不写；权重只读并登记 SHA256；基准报告由 CLI 原子写；旧数据升级保留/迁移。
6. **传输与同源**：
   - Windows host 只绑定 `127.0.0.1`，提供本地静态 UI 资源与 WebSocket JSON；不暴露公网。
   - Android 用 WebView 加载由 `web/` 同步的本地资源，经 JNI 调用同一协议语义；`web/` 是唯一 UI 源，同步脚本生成/校验哈希，禁止手工副本。
   - 协议用传输无关 DTO；`protocol_version`/`ruleset_id`/AI adapter/权重 hash 在快照/报告中可见；不兼容版本显式拒绝。
7. **KIT 与可验证性**：S4 第一个切片必须先落盘真实 `.clang-format`/`.clang-tidy`/CMakePresets/编译告警/GoogleTest/CTest/本地门禁 + 反例验证；源码、测试、资源、权重许可清单纳入 `REQ-001/AC-001`。EGTB 仍是 REQ-008/AC-008 可选、隔离、非阻塞探针，不影响本决策。
8. **标准基线口径修订（用户 2026-12-26 已确认）**：因旧 normal 是 15% 出 4，旧引擎不能直接作为标准规则同种子基线；REQ-003/AC-003 改用同一新核心 `std-v1` 上的第一方基线 AI/获许可参考实现做同种子对照，旧约 7 万分只作历史量级参考、不记录为新基线。
9. **地狱模式 `hell-v1`（REQ-010；用户 2026-12-26 确认）**：独立第 4 档 ruleset，移动/合并/计分仍按标准；**初始两格为标准随机 90/10、均匀、显式 seed**，不做对抗放置。之后每次合法走子（若未终局）由确定性 `AdversarialSpawner` 枚举全部 `(空格 c, v∈{2,4})`，对每个候选计算玩家最优一步回应后的评估 `M(c,v)=max_{合法方向 d} Evaluate(Step(c,v,d))`，选择使 `M` 最小者；**最坏数值不固定为 4**（2 可选）。平局固定顺序（行优先格索引、同格 2 先于 4）。初始后不再消耗 RNG；同 seed+走子序列 → 同整局。**人类在所有模式始终可用撤销**（不由模式禁用）；AI/自动/搜索/基准不调用 undo；标准对外基准的 no-undo 只是评测协议。hell 的最高分/最大方块/步数独立记录，不与 normal/easy/hard 混。
10. **地狱专用对抗 AI（REQ-011；用户确认纳入）**：第一方 `AdversarialAdvisor` 基于经典 minimax 组合搜索（不是大语言模型、不调用外部生成模型），玩家节点 max、spawner 节点 min；可使用 alpha-beta 等确定性剪枝；返回合法方向、不使用 undo。搜索深度/评估权重 S4 实测调优（先浅层），但不得改变 hell 生成规则。

## Consequences

### Positive

- 规则/生成/难度只有一个 C++ 实现；JS 仅显示，不再可能与引擎漂移。
- 同一份网页 UI 同时服务 Windows 与 Android；旧 UI/Android 资产可保留/升级而不是重写。
- 标准模式用 TDL 的能力，同时 easy/hard 的 AI 不会拿错误 chance 模型自欺；新难度可手算、自动测试、用户可理解。
- 地狱模式与 TDL/PolicyExpectimax 的随机模型彻底分离；确定性对抗给人类可学习/可回放的高难生存体验，并让项目拥有一个真正的零和搜索 AI。
- 权重、规则集、协议、报告版本可审计，适配 KIT 的自动门禁。

### Negative / Cost

- 需要 S4 实现并测试 host、WebSocket/协议与 JNI 桥；UI 离线依赖本地 host（没有 JS 规则回退）。
- hard AI 的第一方 policy-aware 搜索初版可能比标准 TDL 弱；未来接入 n-tuple 叶子评估需另做，不能改生成规则冒充。
- 新难度参数需要用户试玩/确认；改动会升 ruleset id，历史 hard 成绩不可混用。
- 地狱模式会非常难（公开 Evil 2048 的经验：256 就可能像正常 2048）；需要独立记录/预期管理。首版 minimax AI 深度/评估初版可能不够强，需要 S4 实测和调优。
- 旧行为（旧 normal 15%、旧 hard 权重、旧 JS 回退/手工 APK 副本）必须明确弃用，迁移旧设置/最高分要写迁移方案。

### Risks / Mitigation

- TDL 在本机慢/重量不明 → S4 2/4-ply 小批量实测；必要时调档/记录例外；高上限 EGTB 仅可选探针。
- 协议/JNI 分叉 → 一份 protocol DTO + 跨端同种子对拍 + JNI/WS 共用契约测试。
- 难度手感不满意 → H2/easy/hell 参数已由用户确认；S4 试玩后只改参数并升 ruleset id，不改公式语义。
- hell AI 搜索过慢/评估偏差 → 先用浅层 1 步回应（4×4 分支小），测延迟与固定种子强度；不得改用随机期望冒充；如实记录未达目标。
- Android 设备/构建不可用 → 先构建/模拟器 E3，真机 E4 如实标注；不伪造。

## Verification

- REQ-001/AC-001：KIT 反例/正例门禁证据。
- REQ-002/AC-002：全 65536 行状态 + 高位数边界差分；normal 90/10；无效移动不耗 RNG。
- REQ-003/AC-003：TDL 适配/合法步/权重哈希；standard 固定种子 ≥100 局 >100,000 且配对优于新核心基线；SHOULD 1000 局 ≥400,000。
- REQ-004/AC-004：报告元数据/复跑一致/延迟/内存（目标 p95≤1s、峰值≤4GB，S4 冻结）。
- REQ-005/AC-005：按 §3.1 分布枚举/采样、数值位置独立、AI chance 一致、用户试玩。
- REQ-006/007/AC-006/007：Windows 网页 E2E/离线、Android 构建/离线/跨端同种子对拍。
- REQ-008/AC-008：若做探针，单独记录；**不阻塞**上述验证。
- REQ-009/AC-009：追踪矩阵/TEST_PLAN/HANDOFF/本地 Git 提交。
- REQ-010/AC-010：初始两格标准随机；`AdversarialSpawner` 与暴力枚举一致、平局确定性、无额外 RNG；撤销在 UI 所有模式可用、AI 不调用；hell 记录独立。
- REQ-011/AC-011：`AdversarialAdvisor` 合法步/确定性/与 spawner 相同规则；固定种子 hell 对局与基线对照记录；延迟/资源。

## Supersedes / Superseded By

- Supersedes：无（首个架构 ADR）
- Superseded by：无

## Approval

- 2026-12-26：用户认可 S3；本 ADR v0.2.0（含单一核心、H2/easy 生成、hell-v1 与 minimax 对抗 AI）通过并进入 S4。
