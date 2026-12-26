---
id: AI2048-2-PROJECT-PLAN
version: 0.3.0
status: Approved
owner: klaraljy
stage: S2
last_verified: 2026-12-26
related: ../AGENTS.md, TECH_RESEARCH.md, CODING_STANDARDS.md, ADR/ADR-001-technology-stack.md
---

# AI-2048-2 项目计划（S2/S3 范围修订版，Approved）

> **Approved（用户 2026-12-26 确认并指示开始 S3；S3 同日获认可后进入 S4）**。本文件定义做什么、边界与验收；不把未验证数字当既成事实。S4 首切片为 KIT。
> **v0.2.0 复核修订（2026-12-26）**：统一计划级 REQ/AC/TASK 编号；新增 REQ-008/AC-008 作为**可选、非阻塞**的 EGTB 上限探针，不再与 TDL 主线共用 REQ-003/AC-004；TASK-010 改为 REQ-009/AC-009。
> **v0.3.0 范围修订（用户 2026-12-26 确认）**：H2 hard（45% 贴最高可贴方块 / 30% 堵行列 / 25% 均匀，p4=0.20）、easy-v1（p4=0.05 均匀）、normal 标准 90/10；新增**地狱模式 hell-v1**（确定性最坏落点+最坏数值、初始两格标准随机+seed、人类撤销始终可用、AI 不用撤销）及 **hell 专用对抗 AI**（minimax，不用 TDL 随机期望）；新增 REQ-010/AC-010/TASK-011 与 REQ-011/AC-011/TASK-012。

## 1. Basics

| 项 | 值 |
|---|---|
| Project | AI-2048-2 |
| Path | `E:\DeepSeekProjects\AI-2048-2` |
| Version/status | 0.3.0 / **Approved**（2026-12-26） |
| Users | 用户本人（玩家、项目所有者、验收人）；AI 作为实现/验证助手 |
| Acceptance owner | 用户（klaraljy） |
| Target machine | Windows 11 x64；AMD Ryzen 5 5500U（6C/12T）；15.34GB 总内存；CPU-only；E: 约 42GB 空闲（S0 快照） |
| Prior project | `E:\DeepSeekProjects\AI-2048`（commit `575797a`，MIT，**只读参考，不修改、不关联远程**） |
| Approved S1-R | C++20 原生 + TDL2048+（MIT）第一主线；第一版 MIT-only，EGTB 仅临时上限探针；规范见 `CODING_STANDARDS.md` |

## 2. Goal

- **O-1 游戏规则正确且可验证**：新写一套干净、可单测、确定性的 4×4 2048 核心；**中等（normal）= 原版标准 2048**（90% 生成 2 / 10% 生成 4、空格均匀、无 undo/提示参与基准）。
- **O-2 把 AI 做强**：接入 TDL2048+（MIT）预训练 4x6patt n-tuple + tile-downgrading Expectimax，在本机标准规则固定种子基准上显著超过**新核心 std-v1 第一方基线**（旧 15% normal 分数仅历史、不记录为新基线），先 10 万分级，争取 1000 局均分 40 万+，并逼近本机可达极限。
- **O-3 保留并升级可玩前端**：旧 Windows 网页 UI 与 Android 应用是用户认可的既有资产；保留其玩法/动画/音效/离线能力，按新规范升级并共用新引擎与 AI，不删除、不永久后置。
- **O-4 重做困难模式的状态生成**：旧困难模式规则/注释/常量矛盾且偏置方式有争议；在 S3 明确设计、可测、可复现的状态生成模型（easy/hard 是独立 ruleset，不与标准混比），并让 AI 的 chance 节点使用同一分布。
- **O-5 工程护栏（KIT）先行**：真实落盘 formatter/linter/编译告警/构建预设/测试/本地门禁，使其能阻止旧式/实验性代码进入主线；具体见 `CODING_STANDARDS.md`。
- **O-6 地狱模式与对抗 AI**：新增第 4 档 `hell-v1`——初始两格标准随机（seed），此后每步确定性选择「最坏落点+最坏数值」；人类撤销始终可用、AI 不使用撤销；AI 主线另加地狱专用 minimax 对抗 AI（不套用 TDL 随机期望），把算法难度与可玩性做高。

## 3. Non-Goals

- **NG-1** 不修改旧仓库 `E:\DeepSeekProjects\AI-2048`，不复制整套旧代码/旧注释/旧实验脚本进新仓库。
- **NG-2** 不实现完整 2048EndgameTablebase 大表路线（772k 上限需数百 GB/TB 表）；不把 GPL-3.0 代码并入正式项目（除非用户另行明确批准）。
- **NG-3** 不做 GPU 训练/推理、不引入 LLM/云端服务、不做在线排行榜/账号系统。
- **NG-4** 不做已批准的 normal/easy/hard/hell 四档之外的新游戏变体（如 5×5、8×8）；不做 iOS 首版。
- **NG-5** 首版不做无依据的 UI 视觉重设计；以保留旧交互/视觉资产并按新规范实现为主。
- **NG-6** 不自动推送远程、不创建 GitHub 远程、不改全局 AGENTS/技能/工具链安装。
- **NG-7** 困难/简单/地狱模式不进入标准规则的公开成绩对比，不把旧困难分当标准分。

## 4. Users and Scenarios

| 用户 | 场景 | 主要风险 |
|---|---|---|
| 用户（玩家） | Windows 浏览器/桌面窗口离线玩：键盘/触屏、撤销动画、音效、最高分；切难度与 AI 强度 | 旧 UI 升级后功能退化；困难模式手感仍像「作弊」 |
| 用户（AI 使用者） | 看 AI 自动演示、让 AI 提示/接管；在网页或 Android 上离线使用 | 强 AI 思考卡 UI；不同端规则/结果不一致 |
| 用户（评测者） | 在 Windows 本机跑固定种子基准，比较标准规则成绩与本机极限 | 样本过小、配置/规则混杂、结果不可复现 |
| 用户（验收人） | 按计划检查 KIT、规则、AI 分数、UI/Android 与文档 | 范围膨胀、证据不足、旧文档口径污染 |

## 5. Scope

### In Scope

1. **工程护栏 KIT**：`.clang-format`、`.clang-tidy`、`.editorconfig`（可选）、`CMakePresets.json`、CMake 编译告警/选项、GoogleTest + CTest、本地检查脚本、反例验证与示例 target。
2. **C++20 核心**：4×4 位棋盘、移动/合并/计分/生成、确定性 PRNG、终局判定、版本/ruleset id；慢速参考实现用于差分对拍。
3. **标准基准**：固定种子集、无 undo、无提示；评分/到达率/步数/延迟/峰值内存/可复现哈希；同种子基线使用**新核心 std-v1 上的第一方基线 AI**（旧引擎 15% normal 不是标准，只作历史量级参考）。
4. **AI 主线**：TDL2048+（MIT）4x6patt 预训练权重、tile-downgrading、2-ply→4-ply（必要时再评估 5/6-ply）；许可证/权重哈希/隔离封装。
5. **上限探针（可选、非阻塞，REQ-008/AC-008）**：2048EndgameTablebase 官方 Standalone（必要时 Basic 小表），限时、隔离缓存、不进正式项目代码；结果不影响 TDL 主线验收。
6. **难度模式重设计**：normal=原版 90/10；easy=5% 出 4、均匀；hard=H2 三意图混合（45% 贴最高可贴方块+30% 堵行列+25% 均匀、p4=0.20）；统计测试与 AI chance 模型一致性。
7. **Windows 网页 UI 升级**：保留旧功能（4×4 玩法、继续合 2048、方向键/WASD/hjkl、触屏滑动、撤销动画、得分/最高分本地保存、音效、难度/AI 强度/AI 速度档、自动演示）。
8. **Android 升级**：离线可玩 APK、WebView 前端 + 新 C++ 引擎/JNI；与 Windows 共用规则/AI 语义（不复制第二套规则）。
9. **验证与交付**：单测/差分/固定种子回归/UI 端到端；test plan、handoff、本地 Git 提交（不推送）。
10. **地狱模式 `hell-v1`（REQ-010/AC-010）**：标准 4×4/计分规则；初始两格标准随机 90/10（seed）；每次合法走子后由确定性 `AdversarialSpawner` 枚举全部空格×{2,4}，选「玩家最优应对后评估最差」的落点+数值；无额外随机；人类撤销始终可用，AI 不使用撤销；独立最高分/记录，不与标准混比。
11. **地狱专用 AI（REQ-011/AC-011）**：第一方 `AdversarialAdvisor`（minimax/max-min，可加 alpha-beta），玩家 max、确定性 spawner min；独立于 TDL/PolicyExpectimax 的随机期望；在固定种子 hell 上返回合法方向、完成对局、记录相对基线提升与延迟。

### Out of Scope

- 对旧仓库的任何写入、格式化或重构；复制旧仓库全部代码；把旧 15% 出 4 的 normal 当作标准。
- 完整 EGTB 大表、Mega tables、需要 32GB+ 内存/1TB+ 磁盘的方案。
- 服务器后端、云同步、账号、联网对战、广告/支付、iOS。
- 没有许可证的代码（如 reflex-2048）或未经批准的 GPL 代码进入正式源码。
- 未列入本计划的 5×5/8×8 等变体和新模式。

## 6. Success Criteria

| ID | Criterion | Measure / Evidence | 状态 |
|---|---|---|---|
| SC-01 | **KIT 生效** | S4 首先创建真实工具配置与本地门禁；用故意不合规示例证明 format/lint/warnings 失败，再对骨架全绿；命令、版本、输出留档 | 必需 |
| SC-02 | **标准规则正确** | 新 normal 符合原版 90/10、均匀空格、4×4；全部 65536 行状态差分通过；固定种子可复现；normal/easy/hard 有独立 ruleset id | 必需 |
| SC-03 | **AI 显著更强** | 标准规则、固定种子、无 undo、单线程：新 AI 平均分显著超过**新核心 std-v1 第一方基线**（旧 15% normal 只作历史、不记录）；阶段目标先稳定 >100,000，争取 1000 局均分 ≥400,000，并继续逼近本机极限 | 必需（最低门槛）；400k+ 为 SHOULD 冲刺 |
| SC-04 | **基准可信** | 每个对外结果带 commit/ruleset/搜索配置/种子哈希/线程数/构建类型；报告均分、中位、分位、2048–65536 到达率、步数、每步延迟、峰值 RSS；同配置多次运行逐局一致 | 必需 |
| SC-05 | **本机资源与交互** | 默认交互 AI 在这台 16GB 机器上可长期使用（暂定目标：峰值工作集 ≤4GB、p95 每步 ≤1s）；强档不阻塞 UI；实测后冻结最终阈值 | 暂定，S3/S4 校准 |
| SC-06 | **Windows 网页不退化** | 离线可玩；旧功能清单逐项通过；AI 由新引擎驱动；规则/撤销/音效/存档/三组选项与触摸输入测试通过 | 必需；S3 给清单 |
| SC-07 | **Android 不退化** | APK 可构建、安装、离线运行；WebView UI + JNI 调用新引擎；与桌面同源结果；真机/模拟器证据（设备不可用则记录例外） | 必需；设备条件待确认 |
| SC-08 | **难度重设计可接受** | 简单/困难生成规则文档化、概率可测、种子可复现；与 normal 隔离；AI 世界模型与实际生成一致；用户对困难手感/难度验收 | 必需；S3 定义细则 |
| SC-09 | **交付完整** | 需求→任务→测试→证据可追；TEST_PLAN/HANDOFF 更新；本地 Git 提交且无缓存/权重误入库；未完成/风险明确 | 必需 |
| SC-10 | **地狱模式 `hell-v1` 正确** | 初始两格标准随机+seed；之后确定性最坏落点+最坏数值（枚举所有空格×{2,4}，最小化玩家最优回应评估）；无额外 RNG；相同 seed+走子可复现；人类撤销在所有模式始终可用、AI 不调用撤销；独立记录 | 必需 |
| SC-11 | **地狱 AI 可用且有据** | 单独 `AdversarialAdvisor`（minimax）；返回合法方向；固定种子 hell 对局完成；相对随机/贪心基线的坚持步数/最大方块有记录；延迟不阻塞 UI；不冒用 TDL 强度 | 必需 |

**REQ/AC 对应（S3 必须沿用）**：SC-01→REQ-001/AC-001；SC-02→REQ-002/AC-002；SC-03→REQ-003/AC-003；SC-04、SC-05→REQ-004/AC-004；SC-06→REQ-006/AC-006；SC-07→REQ-007/AC-007；SC-08→REQ-005/AC-005；SC-09→REQ-009/AC-009；SC-10→REQ-010/AC-010；SC-11→REQ-011/AC-011。

**可选验收（不计入必需 SC）**：`OPT-01` EGTB 上限探针（REQ-008/AC-008，COULD）——在用户批准的时间/磁盘预算内，仅在隔离缓存运行官方 Standalone 或 Basic 小表，记录固定种子结果、延迟与峰值内存；允许结论为「不采纳/无法运行」，只需记录事实；**不得阻塞 SC-01~SC-09 的 TDL 主线验收**。

## 7. Stages

| Stage | Output | Done When | User Approval |
|---|---|---|---|
| S0 | 只读检查报告 | 空项目/旧仓库/参考资料已报告（2026-12-26） | 已确认 |
| S1 | 访谈答案 confirmed/assumptions/open | 目标/用户/非目标/成功标准已答（2026-12-26） | 已完成 |
| S1-R | 技术研究 + 编码规范 + ADR-001 | 2026-12-26 用户批准 C++20 原生 + TDL2048+（MIT）、MIT-only 第一版与 EGTB 探针、工具链/规范 | **Approved 2026-12-26** |
| S2 | 本计划 + `AGENTS.md`（Draft） | 用户批准计划与项目 AGENTS | **Approved 2026-12-26** |
| S3 | `REQUIREMENTS.md`、`ARCHITECTURE.md`、`ADR-002-architecture.md` | 用户确认范围/架构/难度重设计规格 | **Approved 2026-12-26** |
| S4 | KIT → 核心/AI/基准最小切片 → H2 难度 + hell 生成/AI → 网页 → Android | 每切片测试通过、标准成绩可复现 | **进行中（首个切片 KIT）** |
| S5 | 验证证据 | 定向 + 全量门禁通过或记录例外 | 待 S4 |
| S6 | 交付包 + HANDOFF | 用户接受交付 | 待 S5 |

> S4 的首个实现切片是 KIT，不是产品功能；在 KIT 可用前不写第一方产品代码。S4 内按「核心/AI/基准 → 难度 → 网页 → Android」推进，Web/Android 不永久后置。
> S4 中 hell 的确定性生成器与 minimax AI 作为独立切片：先核心规则→hell 生成器→hell 对抗 AI，不阻塞 TDL 标准主线；但其结果仍是必需验收 SC-10/SC-11。

## 8. Requirement / Acceptance / Task Traceability（计划级；S3 必须沿用编号）

### 8.1 计划级 REQ/AC 映射

| REQ | 优先级 | AC | 标题 | 验收要旨 | 任务 |
|---|---|---|---|---|---|
| REQ-001 | MUST | AC-001 | 工程护栏 KIT | 真实配置/门禁落盘，反例被拒绝，骨架通过 | TASK-001 |
| REQ-002 | MUST | AC-002 | 标准规则核心正确且确定 | normal 原版 90/10、均匀、4×4；全 65536 行差分；固定种子可复现 | TASK-002、TASK-003 |
| REQ-003 | MUST | AC-003 | TDL2048+ 第一主线强度 | MIT 预训练适配正确；固定种子标准基准显著超过旧基线，达到约定目标 | TASK-004 |
| REQ-004 | MUST | AC-004 | 基准可信与资源预算 | 结果元数据齐全；统计/延迟/内存可复现；资源目标 S4 实测冻结 | TASK-005 |
| REQ-005 | MUST | AC-005 | 困难/简单状态生成重设计 | 显式、可测、可复现；独立 ruleset id；chance 世界模型一致；用户验收 | TASK-006 |
| REQ-006 | MUST | AC-006 | Windows 网页 UI 升级 | 离线可玩、旧功能清单逐项通过、新引擎驱动 | TASK-007 |
| REQ-007 | MUST | AC-007 | Android 升级 | APK 构建/安装/离线；JNI 共用新引擎；与桌面同源 | TASK-008 |
| REQ-008 | **COULD（可选、非阻塞）** | AC-008 | EGTB 上限探针 | 隔离缓存、限时预算、记录结果；可不采纳/失败；**不得与 REQ-003 共用验收** | TASK-009 |
| REQ-009 | MUST | AC-009 | 文档、证据与交付 | REQ→AC→TASK→TEST 可追；TEST_PLAN/HANDOFF/本地 Git 提交 | TASK-010 |
| REQ-010 | MUST | AC-010 | 地狱模式 `hell-v1` 状态生成 | 初始两格标准随机；之后确定性地狱出块（最坏落点+最坏数值）；人类撤销始终可用；AI 不撤销；独立记录 | TASK-011 |
| REQ-011 | MUST | AC-011 | 地狱专用对抗 AI（minimax） | 独立 `AdversarialAdvisor`；合法步/可复现/完成对局；相对随机/贪心底线有记录；不套用 TDL 随机期望 | TASK-012 |

> 优先级含义：MUST 是主干完成条件；COULD 是可做可不做的上限实验。AC-008 单独验收，不进入 SC-01~SC-11 的必需通过集合。S3 的 REQUIREMENTS 与后续 TEST_PLAN 必须沿用 `REQ-001..011`、`AC-001..011`、`TASK-001..012`，不得另起编号或把 EGTB 并入 TDL 验收。REQ-010/011 为 2026-12-26 用户确认新增的地狱模式/地狱 AI，属 MUST。

### 8.2 Task Traceability

| TASK | REQ | AC | Description |
|---|---|---|---|
| TASK-001 | REQ-001 | AC-001 | KIT 落盘：clang-format/clang-tidy/CMakePresets/警告/测试/门禁 + 反例验证 |
| TASK-002 | REQ-002 | AC-002 | C++20 核心规则、位棋盘、确定性 PRNG、ruleset id |
| TASK-003 | REQ-002 | AC-002 | 慢速参考实现、全 65536 行差分、固定种子/边界单测 |
| TASK-004 | REQ-003 | AC-003 | TDL2048+ 4x6patt 预训练权重接入、MIT 记录、SHA256、适配层与强度验证 |
| TASK-005 | REQ-004 | AC-004 | 固定种子基准、统计/延迟/内存采样、新核心标准基线 AI/获许可参考做同种子对照 |
| TASK-006 | REQ-005 | AC-005 | easy/hard 状态生成重设计、chance 模型一致性、分布测试 |
| TASK-007 | REQ-006 | AC-006 | Windows 网页 UI 按新规范升级、功能回归与端到端 |
| TASK-008 | REQ-007 | AC-007 | Android WebView/JNI 升级、APK、离线与桌面同源验证 |
| TASK-009 | REQ-008 | AC-008 | EGTB Standalone 可选上限探针（隔离/限时；不并入正式源码；单独验收） |
| TASK-010 | REQ-009 | AC-009 | 需求/架构/测试/证据/HANDOFF、本地 Git 提交与交付 |
| TASK-011 | REQ-010 | AC-010 | hell-v1：初始标准随机、确定性对抗生成（最坏落点+最坏数值）、人类撤销始终可用/AI 不撤销、独立记录 |
| TASK-012 | REQ-011 | AC-011 | Hell 专用 `AdversarialAdvisor`（minimax/alpha-beta 可选）：合法步、固定种子对局、基线对照与性能记录 |

## 9. Risks

| Risk | Impact | Mitigation | Owner |
|---|---|---|---|
| 旧文档/代码冲突：旧 normal 实际 P(4)=15%，不是标准；旧 hard 注释/常量/文档多处漂移 | 错比成绩、错迁规则 | 以用户口径+原版规则为准；normal 修回 90/10；新 ruleset id；旧分只作历史参考；S3 固化规则契约 | 用户/AI |
| TDL 在本机 Ryzen 5500U 太慢或 BMI2 慢 | 40 万+ 或 1000 局耗时不可接受 | S4 先小批量测 2/4-ply；A/B `BMI2=no`；必要时降级 nneonneo 或评估 EGTB Standalone | AI |
| TDL 研究代码无测试/CI、API 不干净 | 集成 bug、维护风险 | 隔离第三方 target；锁 commit；MIT 记录；新写适配器与差分/固定种子测试 | AI |
| 难度重设计变得「刻意整人」或太简单 | 用户不接受；AI 分布不匹配 | S3 先定义透明概率模型与测量；hard 单独规则；用户试玩；不给 normal 加偏置 | 用户/AI |
| 地狱模式对抗搜索（minimax）评估不准/太慢或过强导致不可玩 | 地狱体验差、AI 思考卡 UI | 先以确定性最坏落点+最坏数值生成器为准；浅层 1 步回应对手（参考 Evil 2048）；S4 校准评估/深度；不允许回退到 TDL 随机期望 | 用户/AI |
| 人类撤销与「纯记录」冲突 | 用户明确要求撤销必须始终可用，不能禁用 | 保留所有模式人类撤销；AI 不得调用撤销；如需纯记录只做附加信息，不删撤销 | AI |
| Web/Android 范围膨胀或 UI 退化 | 进度拖延、旧功能丢失 | S3 冻结旧功能对齐清单；Web 先于 Android；保留旧 UI 作为只读参照；逐项验收 | AI |
| 内存/磁盘边界误判 | OOM、磁盘满、卡机 | 默认 AI 不走大表；KIT/基准记录峰值 RSS；大表测试需批准且只进缓存；EGTB 仅限时探针 | AI |
| GPL 污染 | 发布许可问题 | 第一版仅 MIT TDL 代码/权重；EGTB 只作隔离探针；GPL 入正式项目需用户再次批准 | 用户/AI |
| 工具链旧版本/配置假阳性 | 门禁无效或误伤研究代码 | 精确 pin；KIT 用反例验证；第三方隔离；升级另设 ADR | AI |
| 基线、证据或范围自欺 | 重复旧项目「无标准、小样本」问题 | 每项交付有测试/证据；未运行显式写未运行；不虚构分数；S5/S6 复核 | AI |

## 10. Irreversible Actions

| Action | Allowed When | Confirmed By | Rollback |
|---|---|---|---|
| 修改/覆盖旧仓库 `AI-2048` | **不允许**（只读） | 用户 2026-12-26 | 不适用；保持原状 |
| 删除/移动/覆盖新项目已有内容 | 仅用户明确要求且先备份/列 diff | 用户 | 备份恢复/Git 历史 |
| 安装或升级全局工具 | 默认不做；需用户明确批准，优先 `D:\Codex Tools` | 用户 | 保留旧版本；不覆盖 |
| 下载大权重/大表（>1GB 或长时生成） | 先用小规模测速；用户批准预算 | 用户 | 缓存保留/可重下（记录 URL/哈希） |
| 初始化本地 Git、提交 | 按用户指示可建本地仓库；不推送 | 用户 2026-12-26（不远程） | 本地 reflog/备份；不重写历史 |
| push/发布/改远程/改权限 | **不做**（超出本期范围） | 另行明确批准 | 不适用 |

## 11. Open Questions

| Question | Blocks Stage | 状态/建议 |
|---|---|---|
| 是否正式接受 SC-03 的数字目标（>10 万、1000 局均分 ≥40 万+）与 100 局决策/1000 局确认的样本口径？ | S2/S3 | 待确认；本计划暂按此目标 |
| 网页与 Android 的先后/功能清单：先 Windows 网页再 Android 是否可接受？Android 最低版本/真机可用性？ | S3 | 待确认；建议先 Web 后 Android |
| H2/easy 参数与 hell 规则（确定性最坏落点+最坏数值、初始两格标准随机、撤销始终可用、地狱 AI 纳入） | S3 | **已确认 2026-12-26**；待最终 S3 确认 |
| 是否接受默认交互 AI 目标（峰值 ≤4GB、p95 ≤1s）与强档无硬延迟限制？ | S3/S4 | 待确认；S4 实测后冻结 |
| 首版是否要求交付可安装 Android APK 与 Windows 启动器/快捷方式？ | S3/S6 | 待确认；旧项目有这两者，倾向保留 |

## 12. Approval

| Version | Date | Decision |
|---|---|---|
| S1-R v0.2.1（技术研究/规范/ADR-001） | 2026-12-26 | **Approved**：v0.2.0 已获用户批准；v0.2.1 按用户要求补充 §5 加权核算依据，不改变推荐与结论 |
| S2 v0.1.0（本计划 + AGENTS） | 2026-12-26 | Draft 呈交；用户复核指出加权核算与编号问题 |
| S2 v0.2.0（本计划 + AGENTS 同步修订） | 2026-12-26 | **Approved**：用户回复「可以，开始S3」；确认计划与项目 AGENTS，并指示开始 S3（需求/架构/ADR-002） |
| S3 范围修订 v0.3.0（本计划 + AGENTS 同步） | 2026-12-26 | **Approved（范围增补）**：用户确认 H2/easy 5%、新增 hell 模式（最坏落点+最坏数值，初始两格标准随机，人类撤销始终可用、AI 不用撤销）并纳入地狱专用 minimax AI；REQ-010/AC-010、REQ-011/AC-011、TASK-011/012 加入 |
| S3 v0.2.0（REQUIREMENTS/ARCHITECTURE/ADR-002） | 2026-12-26 | **Approved**：用户回复「OK，我认可」；S3 三份文档通过，进入 S4（KIT 先行） |
