---
id: AI2048-2-IMPLEMENTATION-PLAN
version: 0.2.0
status: Active
owner: klaraljy
stage: S4
last_verified: 2026-12-28
related: PROJECT_PLAN.md, REQUIREMENTS.md, ARCHITECTURE.md, CODING_STANDARDS.md, ADR/ADR-002-architecture.md, CHANGE_REQUEST_001_CREATIVE_MODES.md, ADR/ADR-003-creative-mode-and-editions.md
---

# AI-2048-2 详细实施计划（S4 长计划）

> 用户 2026-12-26：「开始吧，写个详细一点的，做一个长一点的计划。可能要写很久哦，不要紧。」
> 本文件是 S4 的工作路线图（Active），不是新的需求/审批门。需求与验收以已批准的 [REQUIREMENTS.md](REQUIREMENTS.md) 为准；任何范围变化先更新计划并让用户确认。

> **2026-12-28 范围变更（用户确认，分阶段验收）**：标准端冻结在现有 4×4 + AI，新增
> 独立“创造工坊”（纯 JS、无走棋 AI）。最新需求和阶段边界以
> [CHANGE_REQUEST_001_CREATIVE_MODES.md](CHANGE_REQUEST_001_CREATIVE_MODES.md) 与
> [ADR-003](ADR/ADR-003-creative-mode-and-editions.md) 为准；下文 M1~M9 及“当前基线”
> 中与 Android/桌面产物、Web 资产数或“第 4 点只评审”冲突的内容是历史记录，以本节
> 和 CR-001 为准。

## 当前执行快照（2026-12-28，CR-001 阶段 1–3 实现候选）

- **代码**：`ce16c8a`（阶段 1）与 `b469a56`（阶段 2/3：更多目标、计时/生存/禅意、
  配方码/模板、记录中心与 21 条分模式成就）。
- **实现**：标准端能力开关与双模式导航；创造工坊 v8 玩法基线（3/4/5/6、100 张均衡
  牌库、1/3 预告、编辑器/收藏/关卡码、4×4 BFS 谜题生成/最短解/星级）；阶段 2 的
  timed/endless/zen/survival 与 score/merges/survival/none 目标；阶段 3 的 C1. 配方码、
  10 个模板、保存/分享/导入严格校验、分模式统计与成就；独立版本化存储；Android
  `ai`/`noai` 双 flavor 与原生关闭 AI；桌面单 host 双页面。
- **门禁**：最终 `scripts/kit-check.ps1 -Config both` PASS（exit 0），69 个首方文件、
  Debug/Release 各 60/60 CTest、4 个负例、14 个浏览器脚本、9 个 Node 测试文件、20 个
  Web 资产；日志 `evidence/kit-check-creative-phase3-final.log` 与 `.exit`。专项普通测试
  121+34+121+9+24 项全通过。
- **交付候选**：`E:\MyGithubProjects\AI-2048\v 0.3.0`。桌面 875,036,700 B（host+新
  Web+805 MB 权重，快捷方式指向此处）；AI APK 67,132,646 B /`84754245…24cda`；
  无 AI APK 1,440,567 B /`c2c74bed…86bc6`。API34 两包并存并完成能力/走子/创造页新
  功能检查；API30 WebView 83 完成启动/能力/限时计时/配方/记录运行语义，但旧 WebView
  `aspect-ratio` 不支持导致布局不完整（详见 TEST_PLAN/TEST-042 与 EVID-069）。
- **候选验收状态**：TEST-037..046 见 `docs/TEST_PLAN.md`；REQ-020..033 的实现候选
  均已列证据，REQ-024/025/026 已从“未实现”更新为阶段 2/3 候选通过；REQ-029 仍是
  PARTIAL，因为用户 v0.2.0 托盘实例仍在运行，新快捷方式点击/托盘未重跑（启动器二进制
  与历史实测相同）。所有 Draft/Approved 状态仍需用户确认，AI 不自批准。
- **遗留边界**：用户分阶段验收；桌面 launcher 实际点击/托盘；Android 8/API24、
  arm64/armeabi 真机/实体手机；API30 旧 WebView 完整布局。阶段 4 终验/交付新包已完成
  候选门禁（v0.3.0），真机/旧 WebView 完整布局仍需后续补测；不新开 7×7/8×8、额外特殊
  块或自定义合并。

## 0. 执行原则（每个切片都适用）

1. **KIT 门禁先行且持续生效**：每加一份第一方代码，`scripts/kit-check.ps1 -Config both` 必须保持全绿（含 4 个负例自测）；任何降门槛都要用户批准并记录。
2. **单一规则核心**：规则/生成/计分/PRNG 只在 `src/core`；AI、bench、网页、Android 只调用它。
3. **先慢速参考 → 再第一方实现**：规则类代码先写独立的缓慢参考实现，再做差分/固定种子测试；不靠手算猜。
4. **第三方只做隔离与适配**：TDL2048+ (MIT) 单独放 `third_party/tdl2048`（留 LICENSE/commit）；不修改旧仓库、不复制 GPL/无许可证代码、不把旧实验代码当模板。
5. **先测量再优化**：任何搜索深度、线程、SIMD/位棋盘优化必须有固定种子 A/B；不得只凭公开分数或单局高分。
6. **可追溯提交**：每个切片意味着本地 `git` 提交（无 remote、不 push）；每份成绩/测试写证据日志到 `E:\DeepSeekProjects\_tmp\AI-2048-2\evidence\`（不入库）。
7. **用户可随时叫停**；AI 不得自行改已批准范围/状态。
8. **实现来源按用户 2026-12-26 澄清**：核心规则/生成自己按规范写，但可参考公开 Evil 2048 思路；AI 代码必须以 TDL2048+ 等现有成熟算法/权重为基础做适配和微调，不能重写成另一个实验室玩具。

## 1. 目前基线（2026-12-28）

| 项 | 状态 |
|---|---|
| S0/S1/S1-R/S2/S3 | 已完成并获批（文档见 `docs/`） |
| KIT | **完成**：Debug+Release 构建、两套 CTest **60/60**、69 个首方文件 clang-format、首方 C++ clang-tidy（Win32 启动器例外，仅 format）、13 个 Android Web 资产同步、4 个 C++/CTest 负例、9 个 Web 脚本语法、1 个 Web 语法负例、5 个 Web 测试文件 PASS；最新全量门禁日志 `evidence/kit-check-memory-desktop-final.log`（commit `4ca59c2`） |
| 本地 Git | `main` 跟踪原 GitHub 仓库 `origin`（`klaraljy/AI-2048`）；旧版历史已合并保留；KIT 基线 `7981f26` |
| AI 调优（用户反馈后） | **桌面 AI 已调优并落地**：标准不动（393k/1000 局 386k）；easy/hard 优先跨规则复用 TDL2048+（100 局分别 449,015 / hard expert 3-ply 194,382）；**hell 真实确定性生成器深搜 depth6 100 局 103,394.44**（p10 59,884.8、max8192、2048/4096=100/100%），排除 d5 的 30% 低分簇；标准=exact5/最强=exact6。详见 `docs/AI_TUNING.md`。生成规则未改；AI 调优暂停，前端修复/Android 模拟器验证见 M6/M7 |
| 产品代码 | **M1~M5 核心 + M6 用户原版 UI + M7 Android shell + M8 S5 文档候选 + 桌面 AI 调优 + 2026-12-27 前端修复 + 2026-12-28 Android 图标/启动崩溃修复 + 无权重标准回退/Android Debug 优化 + Android 压缩 TDL 权重打包 + 设置/对局记忆 + Android 后台自动演示 + Windows GUI 启动器/桌面包已落盘**；60 CTest + Chrome CDP E2E + Android API 24/28/30/34/35 模拟器（最终 APK 在 API30/34 复验记忆/后台）；Android 真机最终复测、用户 S5 确认与 M9 交付待做；5×5/6×6 等第 4 点只评审未实现 |
| 外部缓存 | `_tmp/.../downloads/`：GTest v1.17.0、`4x6patt.w`（SHA256 已核）；`_tmp/.../backups/`：文档快照；`evidence/` 测试日志 |

## 2. 里程碑总览

| 里程碑 | 对应 REQ/TASK | 主要产物 | 退出条件（必须实测） | 依赖 |
|---|---|---|---|---|
| **M0 KIT** ✅ | REQ-001 / TASK-001 | CMake presets、clang 配置、GTest 冒烟、负例门禁 | 完整 KIT gate 退出 0 | — |
| **M1 Core 基础** | REQ-002 / TASK-002/003 | `src/core` 规则、PRNG、SpawnPolicy、GameState/undo、tests | 65536 行差分 + 随机棋盘差分 + 固定种子；KIT 全绿 | M0 |
| **M2 TDL2048 标准主线** | REQ-003 / TASK-004 | `third_party/tdl2048` 隔离、适配层、权重校验、标准基准初测 | 权重/许可/hash 记录；合法步；标准固定种子 >100k（最低）与基线对照 | M1 |
| **M3 Benchmark CLI** | REQ-004 / TASK-005 | `src/bench`、`src/cli`、种子集、统计/延迟/RSS 报告 | 复跑同结果、报告元数据齐、目标机 100/1000 局 | M1/M2 |
| **M4 H2 / easy 生成与 AI** | REQ-005 / TASK-006 | normal/easy/hard SpawnPolicy、PolicyExpectimax、分布测试 | §3.1 公式逐项、整格概率、A 邻格语义、chance 一致 | M1 |
| **M5 Hell 生成 + 对抗 AI** | REQ-010/011 / TASK-011/012 | `AdversarialSpawner`、`AdversarialAdvisor`、评估、独立记录 | 暴力枚举一致、标准随机开局、无额外 RNG、人类撤销可用、AI 不撤销、固定种子对局 | M1/M4 |
| **M6 Windows 网页升级** | REQ-006 / TASK-007 | `src/host`、`src/protocol`、`web/` 升级、http/ws | 离线 E2E、旧功能清单、AI 不阻塞、撤销始终可用 | M1~M5 |
| **M7 Android 升级** | REQ-007 / TASK-008 | `android/` WebView+JNI、资源同步、APK | 构建/安装/离线、跨端同种子一致、真机/模拟器记录 | M6 |
| **M8 S5 全量验证** | REQ-009 / TASK-010 | TEST_PLAN、证据账本、红检、全量门禁 | 所有 MUST AC 有证据或批准例外 | M1~M7 |
| **M9 S6 交付** | REQ-009 / TASK-010 | HANDOFF、交付包、许可证/哈希清单 | 用户接受交付 | M8 |

> 顺序硬约束：M1 先于 AI/前端；M2 可先于 M3 的完整版；M4/M5 不阻塞 TDL 标准主线，但仍是 MUST 验收（REQ-005/010/011）。Web 在 Android 之前。任何阶段不跳过 KIT 重跑。

## 3. 详细工作包

### M1 Core 基础（当前切片）

**目标**：建立全部上层唯一依赖的规则核心，先把「标准 2048 + 确定性 + 边界」钉死。

**进度（2026-12-26）**：M1a + M1b 已落盘并通过 KIT（Debug+Release）与 **25 个 CTest**：65536 行左移对拍、1000 随机板×4 方向参考差分、溢出显式、PRNG 黄金向量、H2 整数权重手算/落格语义、normal/easy/hard 固定种子 Game 与 undo 重放。下一步 M2。

1. **文件规划**
   - `src/core/board.h/.cpp`：Board（16×uint8 指数，至少支持到 131072，显式上限错误）、方向、计数、比较/序列化辅助。
   - `src/core/rng.h/.cpp`：显式可复现 PRNG（固定算法，不改 STL 实现）；`NextBounded` 无偏；状态可存/恢复。
   - `src/core/rules.h/.cpp`：`MoveResult`（moved、board、score_gained、overflow 等）与四方向移动/合并；不生成、不改分数调用方职责。
   - `src/core/ruleset.h/.cpp`：RulesetId（`std-v1`、`easy-v1`、`hard-mix-v1`、`hell-v1`）与规则名/版本。
   - `src/core/spawn_policy.h/.cpp`：normal/easy/hard 的整数权重/概率接口；初始先实现 `std-v1`，M4 补 easy/hard；hell 用独立 `AdversarialSpawner`（M5）。
   - `src/core/game.h/.cpp`：GameState（seed、Rng、board、score、step_count、game_over、ruleset）、初始两格、合法/无效移动、生成、undo 历史（有界）、snapshot/serialize。
   - `src/core/reference/`（或 tests 中）：慢速以数值数组/向量实现的独立参考规则，仅测试用。
2. **先写测试（红→绿）**
   - 行状态枚举：全部 65536 种 4-bit 行状态，与慢速参考比较左/右移结果与得分。
   - 随机棋盘差分：固定 PRNG 种子生成 2000+ 板 × 4 方向，逐格/分数/overflow 比较。
   - 边界：`kMaxExponent` 合并时 `overflow=true` 且不静默截断；越界输入构造返回/拒绝规则写入文档与测试。
   - 已知例：`[2,2,4,4]` 左移 → `[4,8,0,0]`，得分 12；`[2,2,2,2]` → `[4,4,0,0]` 得分 8（不二次合并）；无效移动不改 board/score/PRNG。
   - 固定种子：同 seed/同规则逐字节一致；不同 seed 产生不同序列；PRNG 黄金向量（把当前实现输出写进测试，任何算法变更须显式升版本）。
   - 初始两格/生成：normal 90/10、空格均匀；无效移动不消耗 RNG；合法移动只生成一次。
3. **Done 定义（M1）**
   - 上述测试全部通过；KIT 全绿（Debug+Release）；本切片提交本地 Git；`docs/TEST_PLAN.md` 可暂不建（S5），但测试结果/命令记录在 evidence 下。
   - `AGENTS.md` 可执行命令/现状更新。
4. **风险/注意**
   - 用 `std::array<uint8_t,16>` 不是旧 4-bit 32768 位棋盘；如果后续优化成位棋盘，只能做等价优化并跑同一差分套件。
   - 不要把「合法方向」与「实际棋盘变化」混：无效移动绝不消耗 RNG。
   - 统一生成调用顺序（例如先抽数值再抽位置）并写测试，避免不同版本/端分叉。

### M2 TDL2048+ 标准主线

**进度（2026-12-26）**：固定 commit `a99f620…` 源码已原样放入 `third_party/tdl2048/`；权重从官方 HF 模型卡镜像取得，大小 805,306,497 B、SHA256 `aa5f…` 与 HF LFS 元数据一致（详见 `docs/THIRD_PARTY.md`）。`src/ai/tdl2048_upstream_bridge.cpp`（独立 TU 包含上游、`main` 改名、编译隔离）→ `src/ai/tdl2048_advisor.{h,cpp}` 已接入 core；固定样例+40 步游戏映射验证通过；2-ply 标准规则固定种子实测：**20 局**（seeds 0..19）均分 439,460.8；**100 局**（seeds 0..99）单线程均分 **393,240.56**、中位 385,238、最大方块到 32768。**4-ply ×5 局试跑超过 10 分钟未完成（已终止，不作成绩）；当前批量默认先用 2-ply。** M3 的 100 局配对实验补齐了相对第一方基线的显著提升证据（见 M3）；AC-003 的 MUST 最低门槛已有本机证据，SHOULD 的 400k/1000 局尚未达成。

1. 将官方 `moporgic/TDL2048` 固定 commit `a99f620…` 的源码放入 `third_party/tdl2048/`（保留 README/LICENSE.md/模型卡链接）；在 `THIRD_PARTY.md`（S4 建）记录 URL、commit、MIT、修改、SHA256。
2. 下载 `4x6patt.w`（官方 `moporgic.info`/HuggingFace MIT；~164.8MB 压缩）；放缓存/经批准位置，不默认入 Git；记录压缩/解压 SHA256。只有哈希/许可核对通过才加载。
3. `src/ai/tdl` 写薄 adapter：core Board/GameState → TDL board，输出方向 → core Direction；做坐标/方向映射的固定样例（含旋转/镜像？至少上下左右映射）与所有合法步校验。**优先把 TDL 当外部 engine/适配器**，不把研究代码风格混进第一方。
4. 先小批量（10–30 局/lower depth）实测吞吐/RSS；再 100 局决策、1000 局确认。记录 `p95`、均值、中位、分档到达率；TDL 的 0.9/0.1 概率只对应 `std-v1`。
5. 若 Ryzen 5500U 上太慢：A/B `BMI2=no`/默认、2-ply→4-ply；不达标记录例外或回退基线；不要直接改用随机期望给 easy/hard。
6. **Done**：REQ-003 的适配/合法步/许可/hash/固定种子标准基准初步证据（≥100 局 >100k + 相对新核心基线）；否则明确未达标、不夸张。

### M3 Benchmark CLI 与种子/统计

**进度（2026-12-26）**：`src/bench` + `src/cli`（`ai2048-cli` v0.1.0）已落盘，33 CTest 全过；`benchmarks/seeds-v1-100.txt`（LF，SHA256 `f051bfe9…7258c2`）与 `benchmarks/seeds-v1-1000.txt`（SHA256 `1365d588…7927fbda`）已版本化。`ai2048-cli bench` 支持 `--ai tdl|baseline --seeds --out [--threads N] [--paired-baseline]`，JSON 报告含 commit/build/compiler/ruleset/AI 描述/种子集与 SHA256/线程/分位/到达率/每步延迟/峰值工作集/逐局结果，原子替换写文件。

**100 局配对实测（std-v1，2-ply，seeds 0..99，单线程，Release 342da92）**：
- TDL2048+：均分 **393,240.56**、中位 385,238、p10 251,055.6、p90 563,542.8；2048/4096/8192/16384/32768 到达率 100%/100%/99%/90%/31%，65536 为 0%；每步 AI 均值 20.92µs、p95 36µs、p99 52µs；峰值工作集约 335.9MiB。
- 第一方 one-ply expectimax baseline：均分 4,990.56、中位 3,998、p90 8,316.8、最大方块 1024。
- **配对差（TDL−baseline）均值 388,250，95% CI [364,451.5, 412,048.5]，不含 0（significant_positive=true）**；报告 `evidence/tdl-vs-baseline-100.json`。
- **线程复跑**：同一配置用 `--threads 2` 重跑，两个 arm 的每局 score/max_tile/steps 与单线程逐项完全一致（顺序也一致）；TDL 桥接全局锁使 2 线程没有加速且延迟变大，结果不变仍满足 AC-004。报告 `evidence/tdl-vs-baseline-100-t2.json`。
- **未做**：1000 局确认（可继续用 seeds-v1-1000）、4-ply 基准（前面 5 局试跑超时）、更多 AI 基线（easy/hard 在 M4）。

1. `src/bench`: 种子集加载/校验（版本+SHA256）；`GameRunner` 无 UI/无 undo/无提示；逐局统计（score、max tile、steps、到达率、延迟分位、峰值 RSS）；配对 A/B 与置信区间（可后置，但报告模型先定）。
2. `src/cli`: `ai2048-cli bench|selfcheck|version` 参数；原子写报告到唯一 run 目录（JSON/CSV）；退出码非零 on failure。
3. 版本化种子：`benchmarks/seeds-v1`（先小 100 局 + 1000 局集；新种子集不沿用旧 normal 15% 口径）。旧项目种子只可作格式参考/经检查后重建；不复制旧成绩。
4. **Done**：同配置复跑逐局一致；100 局决策/1000 局确认实际跑通；报告元数据齐全（commit/ruleset/AI 配置/种子哈希/线程数/构建类型/机器）。

### M4 easy/hard 生成与 PolicyExpectimax

**2026-12-27 用户反馈后的调优（覆盖下述初版 Policy 成绩，不是生成规则变更）**：见 `docs/AI_TUNING.md`。新增强第一方评估（旧 `EvaluateBoard` 保留给 baseline/greedy/hell 生成规则），easy/hard 桌面有 `4x6patt.w` 时优先复用 TDL2048+ expectimax（上游标准概率模型，跨规则；hard 最强档 3p、其余 1/2p），缺权重回退第一方 Policy。100 局：hard 2p 134,710、hard 3p（最强）**194,382.08**、easy 2p **449,014.72**。用户明确允许不同算法/权重融合；跨概率模型事实已写入 AI_TUNING，需在 S5 如实说明。原 hard d1/d2=4,118.76/8,603.32 只作历史。

**进度（2026-12-26）**：`src/ai/policy_expectimax_advisor.{h,cpp}` + 共享 `board_evaluation` 已落盘。chance 节点严格从 `core::ComputeSpawnWeights(board, ruleset)` 枚举，不使用 TDL 0.9/0.1；深度为玩家步数 1/2；CLI 支持 `--ai policy --ruleset easy-v1|hard-mix-v1 [--depth 1|2]`。38 CTest 全过：新的参考对拍、hard/std 权重决策区分样例、std policy=第一方 baseline、depth2 合法/确定性。100 局固定种子基准（Release 6e40496，seeds-v1-100，单线程）：

| AI | 均分 | 中位 | p10/p90 | 最大方块 | 平均步数 | 每步均值/p95 |
|---|---:|---:|---:|---:|---:|---:|
| easy-v1 policy depth1 | 5,281.16 | 4,950 | 2,846.4 / 10,300.4 | 1024 | 387.05 | 2.77µs / 5µs |
| hard-mix-v1 policy depth1 | 4,118.76 | 3,384 | 1,566.4 / 6,638.4 | 1024 | 288.53 | 3.23µs / 6µs |
| easy-v1 policy depth2 | 10,593 | 9,376 | 3,652.8 / 16,276.4 | 2048 | 680.92 | 121.99µs / 278µs |
| hard-mix-v1 policy depth2 | 8,603.32 | 7,232 | 3,703.2 / 14,145.2 | 2048 | 520.35 | 128.22µs / 293µs |

报告：`evidence/policy-{easy-v1,hard-mix-v1}-d{1,2}-100.json`。这些是**浅层第一方 policy-aware AI** 的初版成绩，不与 TDL 标准成绩混表；用户对 hard 的试玩验收（AC-005 最后一项）尚未进行。1000 局确认仍未跑。

1. 按已批准 `REQUIREMENTS §3.1`：
   - `normal/std-v1`: p4=10%，均匀；`easy-v1`: p4=5%，均匀。
   - `hard-mix-v1`: p4=20%；每次位置先抽意图 45%/30%/25%：A=最高可贴方块的正交空邻格均匀（最大无空邻格则依次找次高；同值多块合并空邻格）、B=`f(c)=max(行占、列占)` 权重 [1,2,4,8]、C=全空格均匀。
2. 整数/定点实现，不使用 `std::exp`；提供 `SpawnWeights/EnumerateOutcomes` 给 AI 与测试；验证概率和 1、空格 >0、A 语义、数值/位置独立、固定种子可复现。
3. `src/ai/policy_expectimax`: 玩家 max、chance 枚举全部 `(cell,value,prob)`、深度 1/2 可选；只用于 `easy-v1`/`hard-mix-v1`；返回合法方向；与 TDL 隔离，不借用 0.9/0.1。
4. 测试：H2 概率解析/采样大样本；A 在「最大被围→次大可贴」样本上正确；与 core 生成实路频率一致；AI 的 chance 分布=core 生成分布。
5. **Done**：REQ-005/AC-005 证据；fixed seed benchmarks easy/hard 记录（不混标准）。

### M5 hell-v1 + minimax 对抗 AI

**2026-12-27 调优（生成规则不变）**：`AdversarialSpawner` 仍使用冻结的 `EvaluateBoard`；`AdversarialAdvisor` 改用独立的强 `EvaluateAdversarialBoard`（mono 1200 / snake 15 / merge 750）并加即时合并得分，depth 仍 1/2；100 局 d2 **11,656.88**（原 2,164.2；中位 16,192、max 2048、2048 到达率 1%、p95 470µs），报告 `evidence/tuned2-hell-d2-100.json`。自造 TDL 叶子、预测实际 spawner、depth3 等失败候选见 `docs/AI_TUNING.md`。

**第三轮 HellExactAdvisor（commit 4ba2f3b）**：按用户新目标实现 `src/ai/hell_exact_advisor.{h,cpp}`，按真实 `AdversarialSpawner::ChooseSpawn` 的确定性转移深搜而非全候选 minimax；20 局 d2/d3/d4/d5 均分 8,624.6 / 21,278 / 55,542.6 / 79,676.8；d5 100 局均分 **82,486.84**（中位 77,988、p10 31,812、p90 127,760、max 8192、2048/4096/8192=100/70/36%、平均 3,473.63 步、每步均值 2.258ms/p95 4.714ms、峰值 71.16MiB；`evidence/exact-hell-d5-100.json`）。路由：hell beginner/normal=Adversarial d1，standard=exact d4，strong/expert=exact d5。生成规则、`AdversarialSpawner`、`EvaluateBoard`、`core` 未动。Hard TDL 4p 仅单 seed 探针 272,492（120s/局、p95 38.57ms），未采用、未确认；后续继续 hard 自适应深度/真实 H2 复核。

**进度（2026-12-26）**：`src/core/deterministic_spawner.h` 接入 `Game`（hell 初始两格用标准 90/10、与同 seed std 开局相同；之后每步由注入的 `AdversarialSpawner` 决定，不耗 RNG）；`src/ai/adversarial_spawner.{h,cpp}` 枚举全部空格×{2,4}、最小化玩家即时最佳回应后的 `EvaluateBoard`，平局行优先/同格 2 先于 4；`src/ai/adversarial_advisor.{h,cpp}` 实现玩家 max / spawner min 的 minimax（depth1/2，不用 TDL/Policy 的随机期望，不调用 undo）；`src/ai/greedy_advisor` 仅作 hell 配对基线；CLI 支持 `--ai adversarial --ruleset hell-v1 --depth 1|2 --paired-greedy`。44 CTest 全过：100 随机板 spawner 对照暴力参考、hell/std 开局相同、推进/撤销重放、AI 合法/确定性/depth2、贪心基线合法性。

**100 局固定种子实测（Release d078276，seeds-v1-100，单线程）**：

| AI（hell-v1 同一 spawner） | 均分 | 最大方块 | 平均步数 | 每步均值 / p95 |
|---|---:|---:|---:|---:|
| AdversarialAdvisor depth1 | 1,216.68 | 256 | 110.96 | 2.32µs / 5µs |
| 贪心 immediate baseline | 866.84 | 128 | 92.48 | ~0.02µs / 0µs |
| AdversarialAdvisor depth2 | 2,164.2 | 512 | 174.81 | 107.58µs / 302µs |

- depth1 对贪心：配对差 349.84，95% CI [251.47, 448.21]，为正显著。
- depth2 对贪心：配对差 1,297.36，95% CI [1,112.35, 1,482.37]，为正显著；比 depth1 更强但耗时上升。
- 报告：`evidence/hell-adversarial-d1-greedy-100.json` / `...d2-greedy-100.json`。
- **未关闭**：AC-010/011 的 UI 端「人类始终可撤销」、UI 记录/展示与完整端到端证据要等 M6；当前 core 撤销与 AI 不调用 undo 已测。

1. `AdversarialSpawner`（确定性）：初始两格标准随机 90/10、均匀、seed；之后每次枚举全部 `(空 c, v∈{2,4})`，以第一方 `Evaluate` 算 `M(c,v)=max(玩家合法一步) Evaluate(下一状态)`，选最小；平局固定（行优先、同格 2 先于 4）；初始后不耗 RNG。
2. `Evaluate`（第一方、确定性）：先定义可解释的轻量 heuristic（empty/monotonicity/smoothness/corner/merge 等）；与 AI 共用；权重/S4 校准；禁止未声明状态。
3. `AdversarialAdvisor`（minimax/alpha-beta 可选）：玩家 max、spawner min；先 1 步回应深度，测延迟/强度再调；返回合法步；**不调用 undo**；不借用 TDL/PolicyExpectimax 随机期望。
4. 人类撤销：core 历史快照+RNG；UI 所有模式始终提供；AI/自动/benchmark 永不调用 undo。
5. 测试：枚举器与暴力参考一致；固定 seed+走子重放；初始两格分布标准；值可 2 或 4；平局确定；AI 不撤销；hell 记录独立。
6. **Done**：REQ-010/011 证据；固定种子 hell 对局可完成且相对 random/贪心基线有记录；性能可接受。

### M6 Windows 网页 UI 升级

**进度（2026-12-27，用户纠正后重做）**：删除自造 UI，改用用户旧项目原版网页 UI：`index.html`、`style.css`、`renderer.js`、`input.js`、`sound.js`、`celebration.js`、鼓声素材原样保留；只改 `main.js` 状态胶水、`transport.js`、`config.js`，没有把旧 `game.js` / `rng.js` 带入新前端（JS 规则回退已移除）。`src/core` 新增 `MoveTileTrace`，host `move` 返回与旧 `Game.step()` 同形状的 `step`（含 `moves/spawn/gained`），旧 `renderer.animateMove`/`animateUndo` 原样消费；`GameSession` 提取为共享 host/session。旧默认值保留：困难 + 最强、速度中等；最高分改用按 ruleset 的新 key，旧 `ai2048.best` 原样保留不混。

**前端修复切片（2026-12-27，0f11f05）**：按用户试玩反馈修三处接缝并保留旧视觉：三个下拉改为页面内深棕/青绿自定义菜单（原生 `<select>` 仍作值/状态持有者，change 监听不变）；大分数按容器宽度自动缩字号 + 移动端分数框宽度稳定，不再裁切/挤压；`Android` 壳层补 system bars / cutout inset padding 与深色图标。静音按钮在当前 build 实测可切换，音频节点探针证明静音时走子不创建节点、取消静音后创建；本轮未改静音逻辑，`-no-audio` 模拟器无法验证可听输出。KIT 全量（68 个首方文件 format/tidy、59/59 CTest × 2、4 负例）通过；Chrome CDP + Android API 35 模拟器真实触摸验证，详见 `docs/WEB_UI.md` / `docs/ANDROID.md` 与 `evidence/kit-check-ui-fix.log`。

**下拉真实鼠标修复（2026-12-27，2f7db56）**：用户实机反馈桌面三个下拉全部点不开。真实 Chrome 鼠标事件定位到旧滑动输入层把 `.ctl` 外层误当滑动区，`documentElement` 的 pointer capture 让 `pointerup/click` 落到 `HTML`；首轮 DOM `.click()` 回归没有覆盖真实指针。`input.js` 将 `.ctl` / `.ctl-menu` / `[role=button]` / `[role=listbox]` 排除出滑动与全局游戏键盘；下拉改为渐进增强（HTML 默认保留原生 select 可用，JS 菜单完整初始化后才隐藏 aria/tabindex 并写 `data-menu-ready`，CSS 只在该状态禁用原生 select，三个菜单 try/catch）；补齐 `aria-label` / `aria-controls` / option id / Tab 焦点回收。真实鼠标、键盘、阻断 `main.js` 的原生回退、真实拖拽走子、键盘走子、真实鼠标点 AI 按钮均通过；Android 覆盖安装后三个菜单真实触摸、WebView 鼠标指针、大分数/静音回归通过。日志 `evidence/ui-dropdown-root-cause.log`、`ui-dropdown-mouse-check.log`、`ui-input-regression.log`、`android-dropdown-touch.log`、`android-dropdown-mouse-check.log`、`android-ui-check-dropdown-fix.log`，详见 `docs/WEB_UI.md` / `docs/ANDROID.md`。

**前端工程化升级（2026-12-27，caae4bf）**：旧前端约 4,200 行、此前只有 Android 资源同步门禁，没有 JS 语法/单测。将自定义下拉整体抽到 `web/js/select-menu.js`，`main.js` 从约 1,082 行降到 949 行；`input.js` 导出滑动/键盘排除谓词，新增纯函数焦点边界测试。恢复并适配旧仓的 `dom-stub.mjs`、`input.test.mjs`、`main-structure.test.mjs`（同一 MIT 项目测试，不带回旧 JS 规则）。新增 `scripts/web-check.ps1` 并在 `kit-check.ps1` 中调用：Node 24.13.0 版本、8 个浏览器 JS 的 `node --check`、`bad_syntax.js` 负例、`tests/*.test.mjs` 三个测试文件。完整 KIT 通过（`evidence/kit-check-web-upgrade.log`）；拆分后用真实 Chrome 鼠标/键盘/原生回退和输入层回归，Android 覆盖安装后三个下拉真实触摸/鼠标指针/大分数/静音也全部通过。未改视觉、动画、音效、C++ 或依赖，详见 `docs/WEB_UI.md`。

- 初版验证（历史）：当时 KIT gate **54/54 CTest**、58 首方文件 format/tidy、4 负例 PASS；`MoveTraceTest` 验证轨迹重建/合并主吸收记录，`GameSessionTest` 验证四规则 AI 路由与 `step` 形状。首轮前端修复门禁见 `evidence/kit-check-ui-fix.log`，下拉修复门禁见 `evidence/kit-check-dropdown-fix.log`，当前最终门禁见 `evidence/kit-check-web-upgrade.log`。
- 真实无头 Chrome CDP 驱动**用户原版 UI**：默认困难+最强、键盘合法走子、撤销反向滑动路径、hard Policy AI 单步、hell 键盘走子+撤销+Adversarial AI、切换 normal 后 TDL2048+ expert AI 单步全部 PASS；日志 `evidence/web-ui-old-cdp-smoke.log`，初始截图 `evidence/web-ui-old-1280.png`。
- 启动器：已复制同一 `ai2048.ico`，创建桌面 `AI-2048-2.lnk`（指向新 `start-ai2048-2.bat`）；无浏览器模式实测 host 启动 + HTTP 资源 200；桌面旧 `AI-2048.lnk` 未动。
- 限制：断连会显示错误但当前需重新打开启动器/刷新页面重连（未做自动重连）；旧 `ai2048.best` 未迁移到新键（保留）；用户实机试玩/视觉细节验收尚未进行。详细见 `docs/WEB_UI.md`。

1. `src/protocol`: 传输无关 DTO + JSON codec（new_game/move/undo/state/ai_move/cancel_ai/list_rulesets）；版本化。
2. `src/host`: loopback HTTP 静态资源 + WebSocket；`GameSession` 单写者；AI 工作线程+state_seq 取消；错误映射；不暴露远程。
3. `web/`: 只负责显示/输入/动画/音效/settings；保留旧功能（键盘/触屏/撤销动画/最高分/音效/三组选项/AI 提示/自动演示）；无规则回退、无 JS 权重表。
4. 旧 UI 只读作对照；先整理功能对齐清单，再有 E2E（浏览器自动化/人工）；离线断网可玩；UI 不因 AI 卡住；人类撤销始终可用。
5. **Done**：REQ-006/AC-006 证据；Windows E2E 通过。

### M7 Android 升级

**进度（2026-12-27）**：`android/` 已实现并实际构建 debug APK（Gradle 8.11.1 + AGP 8.7.2 + NDK 29，离线成功）。`MainActivity` 用系统 `Activity`/WebView，自定义 `shouldInterceptRequest` 把 `assets/web/` 映射到本地 HTTPS 虚拟源；`NativeBridge` 只暴露 `send(requestJson)` + `__ai2048NativeOnMessage`；JNI `nativeCreate/nativeRequest/nativeDestroy` 用 shared_ptr 句柄表调用与桌面共用的 `GameSession::HandleBlocking`。`web/js/transport.js` 自动探测 `window.AI2048Native` 走 `NativeHostTransport`（无 AndroidX 依赖，无 JS 规则）。资源同步 `scripts/sync-web-assets.ps1` 递归复制 `web/` 11 个文件并生成 SHA256 清单，已纳入 KIT gate；已验证 `android-build.ps1` 可重建。

- 产物：`android/app/build/outputs/apk/debug/app-debug.apk`（2,098,437 B，SHA256 `1dcfa14b88dfd7dca12aa0c5304b80ae2a194594a9fdc5d5bf0ed477d563fa6c`，包名 `com.ai2048.workbench`、minSdk 24/target 35、arm64-v8a/armeabi-v7a/x86_64、debug v2 签名）；备份 `evidence/AI-2048-2-debug.apk`。
- 验证：`aapt2 dump badging`、`apksigner verify`、APK 内 11 个 web 资产与清单一致、JNI 三符号导出；Chrome 假桥注入 `AI2048Native.send` 验证旧 UI 的 NativeHostTransport 粘合（默认困难+最强、hard Policy、undo、hell adversarial AI）PASS；日志 `evidence/web-ui-native-bridge-glue-cdp.log`。**这是桌面模拟桥接，不是 Android 真机/模拟器运行证据。**
- 初版未完成（历史）：当时 `adb devices` 为空、没有 emulator/system image，故无 Android 运行期证据；已由下段补测，不再把这条当当前状态。TDL2048+ 权重/上游共享内存实现未带入 Android，标准模式当时明确 `ai_unavailable`（566a779 已改为通用 Policy 回退）；easy/hard/hell 第一方 AI 可用。

**Android 模拟器补测（2026-12-27，0f11f05）**：安装 Android Emulator 37.4.5 + API 35 default x86_64 系统镜像到 `D:\Codex Tools\Android`，创建 AVD `ai2048_test`（AVD 数据最终放在 `D:\Codex Tools\Android\avd`）。首轮 debug APK **2,169,301 B / SHA256 `3c4a807f…b2d397`**；在 Android 15 / API 35 / WebView 124 上实际 `adb install`、冷启动、离线加载本地资产、真实触摸下拉（选地狱写回）、大分数自适应（412 CSS px、24px、无裁切）、原生 AI 单步（`aiChannel=native`）全部通过；修复前状态栏压标题的截图与修复后截图对照在 `evidence/android-ui-before.png` / `android-ui-final.png`。静音真实触摸 + AudioContext 音频节点探针通过（静音走子 0 节点，取消静音 2 oscillator + 1 buffer，state=running）。仍缺：Android 真机、armeabi/arm64 实机运行、Android vs Windows 同种子逐局对拍、可听声音确认（模拟器 `-no-audio`）。日志 `evidence/kit-check-ui-fix.log`、`ui-fix-check.log`、`android-ui-check.log`、`android-audio-probe.log`。详见 `docs/ANDROID.md`。

**下拉真实鼠标修复补测（2026-12-27，2f7db56）**：同步资产后重建，该阶段 debug APK **2,169,301 B / SHA256 `f79d9ceea0f23e0f3a8fec4e43b9a68921382f4e939291dd2f382c8685db89ff`**，备份 `evidence/AI-2048-2-dropdown-fix-debug.apk`。`adb install -r` 从首轮 APK 覆盖安装后加载到新脚本（三控件有 `aria-controls`、选项有 id）：真实 `adb input tap` 逐个打开难度/强度/速度并选择/恢复，菜单期间 tile 不误动；WebView CDP 鼠标指针 press/release 也能开合且点外部关闭；大分数 24px 无裁切、真实触摸静音 false→true→false。日志 `evidence/android-dropdown-touch.log`、`android-dropdown-mouse-check.log`、`android-ui-check-dropdown-fix.log`，截图 `evidence/android-dropdown-open-after-fix.png`。详见 `docs/ANDROID.md`。

**前端工程化升级后的最终构建与回归（2026-12-27，caae4bf）**：同步 12 个 Web 资产后重建，最终 debug APK **2,169,375 B / SHA256 `301c46c6c52a60ff019516731d89663468d92134eca325d4e2e816dae433d6da`**，备份 `evidence/AI-2048-2-frontend-upgrade-debug.apk`。Android 原生 Java/C++/JNI 未改；`adb install -r` 覆盖安装后加载到拆分后的 `select-menu.js`，真实触摸三个下拉并选择/恢复、WebView 鼠标指针开合、大分数 24px 无裁切、静音 false→true→false 全部通过。日志 `evidence/android-dropdown-touch-web-upgrade.log`、`android-dropdown-mouse-web-upgrade.log`、`android-ui-check-web-upgrade.log`。详见 `docs/ANDROID.md`。

**Android 图标与 Android 11 启动崩溃修复（2026-12-28，c178ea5）**：用户真机反馈启动器图标不对且打开时报错退出。图标根因是 Manifest 指向新写的蓝色矢量图；已改回与旧版/桌面 `ai2048.ico` 同一套橙底“2048”的 mipmap + adaptive icon，图标生成脚本一并入仓。崩溃在 Android 11 / API 30 模拟器稳定复现：`MainActivity.applySystemBarStyle()` 在 `setContentView()` 前调用，Android 11 的 `PhoneWindow.getInsetsController()` 因 DecorView 未创建抛 NPE；先安装 content view 再设置系统栏后，API 30 启动无 FATAL、MainActivity 保持 resumed。API 34/35（WebView 113/124）完整 UI/下拉/AI/大分数通过；API 24/28 也启动，旧系统自带 WebView 因现代 CSS 不完整；同时移除 `??`/`?.` 与 `replaceChildren` 以消除 API 28 的 SyntaxError。新增 `tests/android-shell.test.mjs`（图标资源链 + API30 调用顺序回归）使 KIT Web 测试变为 4 个。最终 APK **2,170,251 B / SHA256 `599f1d534ada7d49eedafd6d1a3560783ca20b0062c05e72fb5a1b7f539b33c9`**，备份 `evidence/AI-2048-2-android-fix-debug.apk`。仍需用户在真机覆盖安装确认最终版本。

**Android AI 回退与性能修复（2026-12-28，566a779，第一阶段）**：用户反馈 Android 标准难度不可用、困难远慢于手动、地狱最高分固定 155640。根因与修复：(1) std-v1 只走 TDL，空权重返回 `ai_unavailable`；现无权重时标准/easy/hard 回退第一方 PolicyExpectimax（三个难度均为 1/2 层），有 TDL 权重仍走 TDL；(2) Gradle Debug 只有 `jni_bridge.cpp` 有 `-O2`，18 个首方引擎编译单元均为 `-O0`；现根 CMake 给 Android Debug 公共接口加 `-O2`；(3) 155640 不是固定种子或硬编码，是 HellExact d6 的分数簇——100 个基准种子中 36 局恰为 155640，桌面与 Android 各 12 个无 seed 新局得到 12 个不同 seed，最高分是 localStorage 历史记录。Android 14 模拟器实测：hard+expert 首步 933.6→5.9 ms、中局 326.9→4.9 ms（编译优化 + 回退 2 层）；hell+expert 60.4→20.1 ms；标准无权重 4–6 ms/步；自动演示在软件渲染模拟器仍约 3.2 步/秒，剩余耗时来自 WebView 绘制（桌面同前端约 99 步/秒）。最终 APK **1,856,315 B / SHA-256 `f9d6df99808d8937f3b55bcd140bc5ac53f0db4a2ed990142a9eac0efd6ee467`**，备份 `evidence/AI-2048-2-android-ai-fix-debug.apk`；KIT 59/59×2 全绿。详见 `docs/ANDROID.md`、`docs/AI_TUNING.md`、TEST-032 与 EVID-039..042。

**Android 压缩 TDL 权重打包（2026-12-28，975282d）**：用户反馈上一轮分数明显下降，原因一是临时把 hard+expert 回退 d3 降为 d2，二是 Android 一直用弱 Policy。已把 hard 最强回退恢复 d3；并按用户选择把 TDL 权重打包进 APK：`tools/quantize-tdl-weights.py` 将 805,306,497 B 原权重 4 个值表量化成 83,886,172 B 的 int8 block16 `AI2048Q2` 资产，JNI 通过 `AssetManager` 首次 AI 请求时懒加载并反量化（约 268 MB 内存，模拟器 0.8–1.1 秒）。100 局均分：标准 2p 380,151、简单 2p 411,120、困难 3p 189,152（桌面原权重 393k/449k/194k）；Android 标签 normal 2p/3p/4p、easy 1p/2p/2p、hard 1p/2p/3p；standard 2p seed 12345 整局 Android=桌面 333,968。最终 APK **69,228,515 B / SHA-256 `9e832e17047bde8efe078bf5150e55eac08d39aa66201d33eb128bea5c61e118`**，备份 `evidence/AI-2048-2-android-tdl-bundle-debug.apk`；KIT 59/59×2 全绿。详见 `docs/ANDROID.md`、`docs/AI_TUNING.md`、TEST-033 与 EVID-043..045。

**P0 设置/对局记忆、Android 后台自动演示、Windows GUI 启动器（2026-12-28，4ca59c2）**：用户要求先修复体验问题，并把 5×5/6×6 等玩法升级留作后续评审。已新增 `web/js/persistence.js`（`ai2048.settings.v1` / `ai2048.game.v1`，版本 1），对局只存种子/难度/有效移动序列，恢复由 C++ `restore_game` 重放；每次有效移动/撤销、页面隐藏和 `pagehide` 保存，游戏结束清当前槽，损坏/非法存档安全回退，AI 自动演示恢复后默认暂停。Android 新增 `AutoRunService` 前台服务（`PARTIAL_WAKE_LOCK`、通知、API34+ `specialUse`）和 `MainActivity.setAutoRunning`（`FLAG_KEEP_SCREEN_ON`），只有 AI 自动演示时启用；停止/销毁/任务移除会清理，force-stop 后只恢复存档。Windows 新增 Win32 GUI `AI-2048-2.exe`：单实例、隐藏 host、等待 loopback、打开默认浏览器、托盘打开/退出；桌面包 `v 0.1.1\desktop` 带完整权重并已更新真实桌面快捷方式。验证：KIT 69 个首方文件 format、两套 60/60 CTest、9 个 Web 脚本、5 个 Node 测试、13 个 Android Web 资产全过；最终 APK **69,228,589 B / SHA-256 `8917327dccda73efcf4711211ec0c5ad1216467be243c5742c2ae32d4550dbec`**，Android 11 API30/14 API34 上验证最终包启动、记忆/恢复、常亮、前台服务、Home/息屏后台继续；桌面真实快捷方式验证无控制台、完整权重、HTTP 200、单实例和托盘清理。日志 `kit-check-memory-desktop-final.log`、`android-assemble-persistence-final.log`、`android-api30-*.log`、`desktop-package-final.log`、`desktop-launcher-final.log`。第 4 点仅评审，见 `docs/UPGRADE_REVIEW.md`，未改 4×4 规则/权重；无真机/ARM 仍为未验证项。详见 TEST-034..036 与 EVID-046..050。

1. `android/`: WebView 加载同步后的 `web/` 资源；`NativeTransport` 经 JNI 调同一 core/AI/protocol；JNI 薄；资源同步脚本 + 哈希清单。
2. 构建 debug APK；离线测试、触屏/核心功能、JNI vs 桌面同种子对拍；真机/模拟器证据（无真机明确记录）。
3. **Done**：REQ-007/AC-007 证据。

### M8 S5 全量验证

**进度（2026-12-28，候选）**：已建 `docs/TEST_PLAN.md`（TEST-001..036，覆盖 AC-001..011）与 `docs/EVIDENCE_LEDGER.yaml`（50 条，状态如实含 PASS/NOT_RUN/NOT_AVAILABLE）。证据汇总：KIT 69 个首方文件 format、两套 60/60 CTest + 9 个 Web 脚本语法/5 个 Node 测试（含 Android shell/TDL 资产/启动顺序/优化选项/存档恢复回归）、TDL 100 局 paired（342da92）、Policy 100 局、hell 100 局、旧 UI Chrome CDP（真实鼠标/键盘/原生回退）、Android API 24/28/30/34/35 模拟器启动矩阵（API30 崩溃复现并修复，API34/35 完整 UI/真实触摸/原生 AI）、最终 APK 在 API30/34 的设置/对局恢复与后台保活、Android TDL 量化权重 100 局基准/路由标签/standard 2p 整局跨端对比、用户旧 UI 7 个资产 SHA256 逐一等于旧仓、Windows 无命令行桌面启动器/完整桌面包/真实快捷方式。第 4 点 5×5/6×6 等只做事先评审（`docs/UPGRADE_REVIEW.md`），未实现。**未通过/未做必须随 S5 一起呈现**：AC-003 的 1000 局/400k SHOULD 与 4-ply 性能未过；AC-007 已有模拟器运行证据（含 standard 2p 单局跨端对拍）但无用户真机最终复测/全矩阵对拍；AC-008 可选 EGTB NOT_RUN；用户试玩与 S5 确认未完成；HANDOFF/最终交付待 M9。**AI 不自行批准 S5**。

- 建 `docs/TEST_PLAN.md`（按模板）、`docs/EVIDENCE_LEDGER.yaml`（可选但建议）；覆盖 AC-001..011。
- 全量 KIT、所有单测/差分、固定种子回归、标准/hell 基准、UI/Android E2E；未跑/跳过显式写；不删/弱化测试。
- 红检：每个 bug 修复有先失败后通过的证据；跨模块/公共契约/核心流程改动跑全量。
- 用户确认 S5 后进 S6。

### M9 S6 交付

- 更新 `docs/HANDOFF.md`、许可证/第三方/权重哈希清单、版本/ruleset/种子说明、安装/启动/回滚说明、已知风险与未完成项；本地 Git 提交；不 push。
- 用户接受交付即完成。未达到 400k 等目标要如实记录，不包装。

## 4. 验收/测试映射（细节以 REQUIREMENTS 为准）

| AC | 核心测试/证据 | 目标里程碑 |
|---|---|---|
| AC-001 | KIT 正例+负例命令/日志 | M0（已通过） |
| AC-002 | 慢速参考对拍（65536 行 + 随机板 + 高位边界）、PRNG 固定种子、无效移动不耗 RNG | M1 |
| AC-003 | TDL 适配/legal move/权重 hash；标准固定种子 ≥100 局 >100k 且优于新核心基线；SHOULD 1000 局 ≥400k | M2/M3 |
| AC-004 | 复跑一致、元数据、分位/到达率/延迟/RSS | M1~M3 |
| AC-005 | H2/easy 公式/分布/A 语义/chance 一致/试玩 | M4 |
| AC-006 | 网页离线 E2E/旧功能清单/撤销始终可用 | M6 |
| AC-007 | APK/JNI/跨端同种子/设备证据 | M7 |
| AC-008 | 可选 EGTB 探针记录，不阻塞 | 可选（M5/M8 间限时） |
| AC-009 | 追踪矩阵/TEST_PLAN/HANDOFF/本地提交 | M8/M9 |
| AC-010 | hell 初始标准随机、最坏生成枚举一致、无额外 RNG、人类撤销/AI 不撤销、独立记录 | M5 |
| AC-011 | hell minimax 合法步/确定性/固定种子对局/基线对照/延迟 | M5 |

## 5. 小步迭代与提交节奏

- 每个切片一条本地提交（`git add/commit`），提交前：KIT 全绿 + 相关测试全绿 + `git diff` 审查；绝不 push/不建 remote。
- 切片建议顺序：M1a board/move/PRNG → M1b spawn/Game/undo → M2 TDL adapter → M3 bench CLI → M4 policy AI → M5 hell → M6 web → M7 android → M8/M9。
- 每切片结束：在 evidence 目录记录命令/输出/commit；更新 `AGENTS.md` 中当前事实/命令（改动前备份）。
- 大型实验/修改完成后按全局 AGENTS/项目计划保留本地提交；无 remote 只报告本地 commit。

## 6. 资源/许可/研究清单

- 已有研究缓存：`_tmp/AI-2048-2/research/`（TDL2048、EndgameTablebase、macroxue、nneonneo、ziap、2048-rl、evil-2048/c2048 资料等）；只做许可/事实核对，不执行未审核脚本。
- TDL2048+：MIT（代码+模型）；commit `a99f620…`；模型 `4x6patt.w.xz` 164,834,696 B（HTTP HEAD）；正式引入前重新核 SHA256 并保留 LICENSE。
- GPL（EGTB/macroxue）：绝不并入正式源码；EGTB 的只读上限探针是 REQ-008 可选、独立、非阻塞。
- Evil 参考（[c2048], evil-2048, HardMode-2048 等）：思想参考/许可清晰的独立实现；不复制代码入第一方，除非登记 MIT 许可与 commit。
- Python 只用于研究/工具（非产品运行时）；产品核心为 C++20。

## 7. 关键风险与应对（实施层）

| 风险 | 早期信号 | 应对 |
|---|---|---|
| Core 规则差分发现大量不匹配 | 65536 行/随机板有 diff | 停在 M1 修规则，不放行 AI/UI；保存失败样例 |
| TDL 在本机慢 | 10–30 局/10 步已超预算 | 调 depth/`BMI2=no`/线程；按批准目标记录例外，不自己降低用户标准 |
| TDL 适配坐标/旋转错 | 合法步被 core 拒或明显弱 | 用已知方向样例/随机合法步校验；第三方隔离，不改 core 迁就 |
| H2 概率实现/采样偏差 | 实测 cell 频率不匹配 | 重算整数权重/抽签序列；加固定样本；不改公式语义 |
| Hell minimax 分支爆炸/延迟高 | 单步思考超目标/卡 UI | 先浅层/剪枝/迭代加深；在 worker 跑；不能偷偷换成随机期望 |
| 网页/Android 范围膨胀 | E2E 清单掉项 | 冻结旧功能清单，按 M6/M7 验收；不顺手加需求 |

## 8. 近期可执行清单（接下来几步）

- [x] M0 KIT 落地并门禁通过（`7981f26`）
- [x] **M1a**：写 `src/core/board.h`、`rng.h`、`rules.h/.cpp` + 慢速参考 + 65536 行/随机差分测试（2026-12-26，KIT 全绿）
- [x] **M1b**：`spawn_policy` + `game`（初始两格/移动/生成/undo）+ 固定种子测试（2026-12-26，25 CTest 全过）
- [x] M1 完整 gate + 本地提交（2026-12-26）
- [ ] M2 TDL2048 适配：已落盘 + 20 局 2-ply 冒烟过；待 100 局/基线配对与 4-ply 性能 A/B
- [ ] M3 bench CLI（100 局决策/1000 局确认）
- [ ] M4 easy/hard H2 + PolicyExpectimax（实现/单测/100 局基准完成；待用户试玩验收）
- [x] M5 hell 生成 + minimax AI（核心/测试/100 局基准；UI 端撤销与记录待 M6）
- [x] M6 Windows 网页端（用户原版 UI/动画/音效保留，接新 C++ host；自动化 E2E 通过，待用户实机试玩反馈）
- [ ] M7 Android 升级（APK 构建/资源同步/模拟桥接/API 35 模拟器运行已完成；真机与 Android vs Windows 同种子对拍待补）
- [ ] M8 S5 全量验证（TEST_PLAN/ledger/证据候选已建；待用户确认 S5）
- [ ] M9 S6 交付（HANDOFF 待做）
