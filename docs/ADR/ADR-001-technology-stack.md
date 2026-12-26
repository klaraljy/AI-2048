---
id: AI2048-2-ADR-001
version: 0.2.2
status: Approved
owner: klaraljy
stage: S1-R
last_verified: 2026-12-26
related: ../TECH_RESEARCH.md, ../CODING_STANDARDS.md
superseded_by:
---

# ADR-001: C++20 原生核心 + TDL2048+（MIT）作为首个生产级 AI 候选

- **状态**：Accepted（用户 2026-12-26 批准；frontmatter status: Approved）
- **日期**：2026-12-26
- **决策所有者**：用户（klaraljy）
- **相关需求/流程**：S1-R 技术选型；验收需求在 S2/S3 定义。依据与完整来源见 [TECH_RESEARCH.md](../TECH_RESEARCH.md)。

## Context

`E:\DeepSeekProjects\AI-2048-2` 是新空目录；旧仓库 AI-2048 保持只读，不搬其代码。目标是把 2048 AI 做强：在标准 2048 规则下与参考实现比较，在 Ryzen 5 5500U / 15.34GB 总内存 / 无独显 / E: 空闲约 42GB 的 Windows 11 机器上尽量接近可达上限；困难模式是自有变体，单独评测。用户偏好 C++，要求真实权威规范与工具门禁，不接收随意实验代码。旧项目没有仓库级自动检查；新项目需要可复现的构建、测试、基准与许可记录。

约束要点：

- 不能修改旧项目；新项目不自动关联远端 Git。
- 执行顺序先建立引擎/AI/基准，再接 Windows 网页 UI 与 Android 升级；网页与 Android 是既有资产，保留在项目范围内，不删除、不永久后置。
- 公开的 772,353 分完整表基方案依赖 8GB 内存/10GB 磁盘起步及长时间生成的大表；本机不能满足数百 GB/TB 的完整表。
- 无 GPU；不能用需要 GPU 训练/推理的路线。
- 目标仓库许可证尚未由用户选；GPL-3.0 与 MIT 的后果不同。

## Options

### A. 语言/运行栈

| 选项 | 优点 | 缺点 | 结论 |
|---|---|---|---|
| **A1 C++20 原生（GCC 13.1.0 MinGW + CMake + Ninja）** | 强开源算法都主要用 C++；本机工具已装；热循环可控；与旧项目经验连续 | 需自己建立自动化测试/ lint；模板/构建复杂度较高 | **采用** |
| A2 C++20→WASM | 可把同一核心带进浏览器；便于 UI | 需 Emscripten（未装）；WASM 性能/内存受浏览器限制；对单机 AI 上限无帮助 | 后续可选部署目标，不进首版主线 |
| A3 TypeScript/Web | UI/跨平台方便 | 计算慢；强算法仍需 C++/WASM；上限低 | 不做核心；以后可做 UI/协议层 |
| A4 Godot/GDScript | 游戏 UI 快 | GDScript 不适合搜索热循环；要 C++ GDExtension 或再移植；多一个引擎依赖 | 拒绝 |
| A5 C#/.NET | 工具与维护好 | 强实现是 C++，需要重写/互操作；热路径/内存控制不如 C++ 直接 | 拒绝为主力 |

加权比较见 [TECH_RESEARCH.md §5](../TECH_RESEARCH.md#5-技术栈路线比较)：C++20 原生 4.63，高于 C++/WASM 3.88、TS 3.35、C# 3.28、Godot 2.60（1–5 工程判断，不是 benchmark）。

计分口径与上表同源：`加权平均 = Σ(权重×评分) / 100`（7 项权重合计 100），先精确乘加后按 half-up 四舍五入两位；精确分子分别为 C++20 原生 **462.5**、C++/WASM **387.5**、TS **335.0**、Godot **260.0**、C# **327.5**。**Godot = 260/100 = 2.60 是精确值，复核无误**；完整逐项算式见 TECH_RESEARCH §5「核算依据」。

### B. AI 算法/引擎路线

| 选项 | 优点 | 缺点 | 结论 |
|---|---|---|---|
| **B1 TDL2048+ 4x6patt 预训练 n-tuple + tile-downgrading Expectimax（MIT）** | 1–6-ply 官方成绩 412k–625k，覆盖目标；权重约 165MB 下载/约 256MiB 静态内存推算；C++，官方测试过 MinGW/Windows；代码+模型 MIT | 无自动化测试/CI；研究风格代码；本机 Ryzen 5500U 吞吐未知；0.9/0.1 概率写死，不适配困难模式 | **首选第一版 AI** |
| B2 2048EndgameTablebase 完整版（GPL-3.0） | 当前公开上限最高：772,353 均分、32k 86.1%、65k 8.4%；活跃维护 | Basic 8GB/10GB；完整强表需数百 GB/TB 与数小时～数天；C++ core 包装为 Python/nanobind 扩展 + Vue；GPL-3.0；集成成本高 | **仅上限探针**；不进入首版依赖 |
| B3 EGTB Standalone（GPL-3.0, WASM） | 资源体积约 3MB 级、内置 2.5MB 蒸馏表；自报 32,768 到达率 80% | 无平均分/样本量/运行时内存数据；WASM/JS 非原生 C++ 接口；GPL | S4 限时探针，不阻塞第一版 |
| B4 macroxue 小表（GPL-3.0） | 647,347 均分 / 32k 72.1% / 1,000 局（depth8） | 需 5GB 空闲内存/3GB 磁盘，当前空闲 6.52GB 边缘；Linux/POSIX-only；最后推送 2023；GPL | 拒绝为主力；可作文献 |
| B5 nneonneo 经典（MIT） | 经典、轻量、MIT、仍维护、Windows 构建说明 | 官方无完整成绩表；清单报 32k 36%（未验证），上限较低 | 后备基线/交叉验证 |
| B6 ziap（Zig/WASM, MIT） | 新、活跃、资源小；2^21 预算 540,135 均分 | Zig 0.16 未安装；与 C++ 主线异构；12 核成绩不直接等于本机 | 拒绝为主力；可作浏览器后选 |
| B7 Python/JS 教学实现、Transformer/RL、MCTS/minimax 等 | 可读性/研究价值 | 速度/上限/环境/许可至少一项不达标（reflex 无许可证；2048-rl 需 42GB 表/1.09GB 权重与 Python；Tarmk 仅 20 局且 Python 慢） | 仅参考；不作主力 |

算法加权比较见 [TECH_RESEARCH.md §6.4](../TECH_RESEARCH.md#64-加权比较算法)：TDL2048+ 4.40，高于 nneonneo 4.10、ziap 3.73、EGTB Standalone 3.68、EGTB 完整版 3.50、macroxue 小表 3.13（1–5 工程判断，非实测）。

## Decision

1. **语言**：新项目使用 **C++20**，首版原生 Windows 可执行/库；使用 GCC 13.1.0 MinGW-w64、CMake 3.31.6、Ninja 1.12.1；格式化/静态分析统一 clang-format/clang-tidy **19.1.0**；单测 GoogleTest **v1.17.0**。不安装/升级全局工具；升级需另批。
2. **编码规范**：采用 [CODING_STANDARDS.md](../CODING_STANDARDS.md)。行为依据 ISO C++ Core Guidelines，规则族参考 Microsoft Learn Core Check；格式/命名依据 Google C++ Style + clang-format `Google`（100 列、C++20）。S4 才创建并实测真实配置；本 ADR 批准不等于配置文件存在。
3. **第一版 AI 路线**：先接入 **TDL2048+ 4x6patt 预训练权重（MIT）**，采样 tile-downgrading + expectimax；从 2-ply→4-ply 逐级在本机用固定种子实测，是否升 5/6-ply 由实测时间/收益决定。第三方代码隔离、锁 commit、保留 MIT 文本；优先通过封装适配新核心，不直接把研究代码混入 `src/`。
4. **评测规则**：标准 2048（原版 90% 生成 2 / 10% 生成 4、空格均匀、4×4、无 undo、无提示）是对外基准；中等档=标准；简单/困难为独立 ruleset，永不与标准公开数字混排。AI chance 节点必须按当前 ruleset 的真实分布；若标准训练的 AI 用于困难模式，报告须注明跨分布且不得宣称标准同口径。
5. **上限探针（不阻塞首版）**：S4 在缓存/隔离目录中限时验证 2048EndgameTablebase 的官方 Standalone（必要时 Basic 小表）；记录固定种子分数范围、每步延迟、峰值内存。只有同时满足「本机实测明显强于 TDL」「资源/时间可接受」「用户明确接受 GPL-3.0」才另开 ADR 考虑升级为主力。
6. **拒绝**：首版不采用 macroxue 大/小表作为依赖（资源/许可/移植），不采用 ziap 作为核心（Zig 工具链），不使用无许可证的 reflex-2048 代码，不用 Python/JS/PyTorch 作为首版核心运行时。
7. **Git**：首版本地仓库，**不关联旧远程、不推送**；具体初始化/提交在后续阶段获授权后做。
8. **范围补充（用户 2026-12-26）**：Windows 网页 UI、Android/JNI/UI 保留并按新规范升级；困难模式允许重新设计状态生成（重点是生成规则），S3 定义规则与验收，不再要求 1:1 旧权重。

## Consequences

### 正面

- 对 16GB 纯 CPU 笔记本最现实的强路线：无需生成大表即可用 MIT 预训练权重；多档搜索深度可按本机速度调节。
- 许可证简单（MIT 代码+权重），第一方代码规则与工具链规范清晰，可继续对外发布。
- 标准规则与自有变体物理隔离，避免旧项目文档冲突/成绩混比。
- 保留 EGTB 上限探针，不把「极限」目标排除，但不会让它拖死第一版。

### 负面/成本

- TDL2048 代码是研究写法、无 CI/自动化测试、无干净库 API；需要新写适配层、基准与差异测试，工作量不可低估。
- 公开 6-ply 成绩仅 100 局，方差与样本可信度有限；本机实测可能远慢于公开 Xeon/高端 Ryzen；必须重新锁定目标。
- 第一版达不到 EGTB 的 772k 上限；EGTB 若被批准为第二阶段，会引入 GPL-3.0 与大量集成工作。
- 困难模式的加权落点与标准 AI 的 chance 模型不兼容，需要单独立项适配/重训；首版可能只保证标准模式强。

### 风险与缓解

| 风险 | 缓解 |
|---|---|
| TDL 在 5500U 上太慢/`BMI2` 慢 | 实测 `-d 2p/4p`、默认 vs `BMI2=no`；不达标就回退 nneonneo 或考虑 EGTB Standalone |
| 研究代码难维护 | 第三方隔离、锁 commit、保留许可；第一方仅写小适配器；加对拍/固定种子回归；不盲改上游核心 |
| 资源上限误判 | 只用本机实测数据对外；内存/时间/磁盘预算写成可测门禁 |
| GPL 许可污染 | 第一版不把 GPL 代码写入项目；任何 GPL 引入先征得用户同意并重评项目许可 |
| 旧文档冲突/成绩不可比 | 以标准 2048 规则为唯一对外口径；困难模式独立 ruleset id；禁止混合统计 |

## Verification

本 ADR 是技术选型决定，不是完成声明。验证安排（S4 执行、S5 证据化）：

1. 在本机从官方 tag/commit 构建 TDL2048+ 并加载 `4x6patt.w`（记录 SHA256）；核对无损压缩后的权重与 MIT 文本。
2. 固定种子、标准规则、单线程，先 10–30 局冒烟再 100 局决策；记录分数、最大方块、到达率、每步延迟、峰值 RSS、可复现哈希；同种子对照使用**新核心 std-v1 第一方基线**（旧引擎 normal 是 15% 非标准，不相容；旧 7 万分仅历史，不记录为新基线；2026-12-26 用户确认）。
3. 对第一方规则做慢速参考实现差分测试 + 全部 65536 行状态测试；**新 normal 按原版 90/10（不是旧「中等」的 15%）**，核对差异并写清。
4. easy/hard 按 S3 已确认的 H2/easy-v1 独立 ruleset 测试；hell 按 REQ-010/011 的确定性最坏生成+minimax AI 单独验证；各档成绩不混。
5. EGTB Standalone 只做隔离探针，记录是否 GPL 路径值得进入下一 ADR。
6. 若本机 TDL 实测不达约定目标或集成成本超预算，按「回退 nneonneo 或重启 ADR」处理，不硬撑。

## Supersedes / Superseded By

- Supersedes：无（首个 ADR）
- Superseded by：无

## Approval

- 2026-12-26：用户明确批准 C++20 原生 + TDL2048+（MIT）第一主线、第一版 MIT-only（EGTB 仅临时上限探针）、工具链与编码规范。
- 同日补充：网页 UI、Android 保留并按新规范升级；困难模式状态生成允许重新设计。
- 2026-12-26 S3 口径同步：用户确认标准基线改用新核心 `std-v1` 第一方基线（旧 7 万分不记录）；确认 H2/easy 新规则及地狱模式/对抗 AI，详见 `REQUIREMENTS.md` v0.2.0 与 `PROJECT_PLAN.md` v0.3.0。
