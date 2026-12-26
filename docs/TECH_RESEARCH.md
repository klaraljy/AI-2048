---
id: AI2048-2-TECH-RESEARCH
version: 0.2.1
status: Approved
owner: klaraljy
stage: S1-R
last_verified: 2026-12-26
related: CODING_STANDARDS.md, ADR/ADR-001-technology-stack.md
---

# AI-2048-2 技术研究与选型

> 状态：**Approved（用户 2026-12-26 明确批准技术栈与编码规范）**。
> 调研日期：2026-12-26；同日的 S1 补充答复（网页/Android 保留升级、困难模式重新设计）已并入。所有网络来源均为当日读取；上游成绩是上游自报，**不是**本机复现结果。
> 证据标记：A 官方一手；B 官方仓库/维护者；C 论文或可复现基准；D 社区/清单自述。
> 未在本机运行过的结论均标为「静态/未验证」。

## 1. 目标与约束

### 1.1 用户已确认（2026-12-26 S1 回答）

- 目标是让 AI-2048 的**算法明显更强**；旧项目 AI-2048 保持原样、只读，不要求继续维护。
- 在 `E:\DeepSeekProjects\AI-2048-2` **新仓库起步**；偏好 C++，但不预设只能 C++。
- 机器是纯 CPU 轻薄本；希望尽量利用现有 16GB 内存，做到这台机器上「极限」的水平；有预训练模型/预计算表就可以接受，但必须适配硬件。
- 标准规则用于与参考算法比较；旧项目有简单/中等/困难三档，**中等即标准模式**，困难是用户自定义变体，需单独看分数，不能和标准公开成绩混比。
- 可以搜索、下载开源项目来研究，优先 C++；新代码要遵守真实、权威的规范，禁止没有规范的实验代码。
- Git 可建本地仓库，**不关联旧仓库、不推远程**。
- 旧网页 UI 与 Android 已有较好基础，属于保留范围，需按新规范升级，不删除、不永久后置。
- 旧困难模式的状态生成设计有问题，允许重新设计；重点是生成状态，不要求 1:1 复刻旧落点权重。

### 1.2 待确认的假设与目标口径

以下不是用户逐条批准的数字，暂列为候选验收口径，需在 S2 前确认：

- 「达到清单水平」暂解释为：标准规则下先稳定超过 10 万分，争取 1000 局均分 40 万+，并尽量接近本机可达上限。
- 建议执行顺序是**先建立可测核心 + AI + 固定种子基准，再接 Windows 网页与 Android 升级**；二者都保留在项目交付范围内，不是砍掉或永久后置（路线图见 S2 `PROJECT_PLAN.md`）。
- 旧算法的约 7 万分是旧文档中的 3 局小样本，**不是**已复验基线；仅作量级参考。
- 参考资料中的「查表 5GB 内、首次生成 10 分钟内」是清单建议，**不是**已确认硬约束；官方资料显示真正的 SOTA 表远超此门槛（见 §6）。

### 1.3 目标平台（S0 只读快照）

| 项 | 事实 | 影响 |
|---|---|---|
| OS | Windows 11 家庭中文版 10.0.22631，x64 | 主战场；优先原生 Windows 可执行文件 |
| CPU | AMD Ryzen 5 5500U，6 核 12 线程，Zen 2，2.1GHz 基准 | 无 AVX-512；旧项目记录称 AVX2 可用、PEXT 偏慢；单线程吞吐要实测 |
| 内存 | 总 15.34 GB；S0 时点空闲 6.52 GB | 8GB 档只有清理后台后才能跑；大于 8GB 的表不考虑 |
| GPU | AMD Radeon 集成显卡 | 无独立 GPU 训练/推理；方案必须纯 CPU |
| 磁盘 | E: 空闲 42.1 GB | 10GB 级可试；数百 GB/TB 级表直接排除 |
| 已装工具 | g++ 13.1.0、CMake 3.31.6、Ninja 1.12.1、Ninja 在 PATH、clang-format/clang-tidy 19.1.0、Git 2.55.0、Node 24.13.0 | 可零安装起步；CMake/clang 工具不在 PATH，使用绝对路径或项目脚本 |

## 2. S1 访谈摘要

```text
confirmed:
  - 新仓库 AI-2048-2 从零起步；旧仓库 AI-2048 只读不改；不关联远程。
  - 算法强度优先；C++ 优先；可重写游戏核心；标准规则用于对外比较。
  - 中等=标准 2048；简单/困难是自有规则变体，必须单列评测。
  - CPU-only；内存上限按整机 16GB 物理内存考虑；接受预训练权重/表。
  - 新代码必须有正式规范与工具门禁，不接受随意实验代码。
  - 网页 UI 与 Android 保留并升级到新规范；不是砍掉或永久后置。
  - 困难模式状态生成允许重新设计，不要求 1:1 复刻旧权重。

assumptions:
  - 执行顺序先核心/AI/基准，再 Windows 网页与 Android；二者仍是正式范围。
  - 方向目标：先稳定 >10 万分，争取标准规则 1000 局均分 40 万+，再逼近本机极限。
  - 许可证暂未定；优先选宽松许可，GPL-3.0 路线须用户明确接受。

open:
  - 验收局数、耗时预算、目标数字的最终确认。
  - 网页与 Android 的详细功能对齐清单及先后顺序（S2/S3 细化）。
  - 重新设计的困难模式生成规则（S3 定义，用户确认）。
```

## 3. 证据来源

| ID | 来源 | 发布者 | URL | 检查/版本 | 级别 | 用于 |
|---|---|---|---|---|---|---|
| S-01 | C++ Core Guidelines | Standard C++ Foundation / isocpp | https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines | 2026-12-26，活文档 | A | 编码/行为规范主依据 |
| S-02 | Use the C++ Core Guidelines checkers | Microsoft Learn | https://learn.microsoft.com/en-us/cpp/code-quality/using-the-cpp-core-guidelines-checkers?view=msvc-180 | 页面更新 2025-11-05 | A | 规则族、MSVC 检查器边界 |
| S-03 | Google C++ Style Guide | Google | https://google.github.io/styleguide/cppguide.html | 2026-12-26，目标 C++20 | A | 格式/命名/布局基线 |
| S-04 | GCC Releases | GNU Project | https://gcc.gnu.org/releases.html | 页面最后修改 2026-09-11 | A | GCC 版本/维护分支 |
| S-05 | C++ Standards Support in GCC | GNU Project | https://gcc.gnu.org/projects/cxx-status.html | 2026-12-26 | A | C++20 支持与版本事实 |
| S-06 | ClangFormat Style Options | LLVM | https://clang.llvm.org/docs/ClangFormatStyleOptions.html | 2026-12-26 | A | `.clang-format` 配置依据 |
| S-07 | Clang-Tidy / checks list | LLVM | https://clang.llvm.org/extra/clang-tidy/ | 2026-12-26 | A | `cppcoreguidelines-*` 等检查 |
| S-08 | cmake-presets(7) | Kitware | https://cmake.org/cmake/help/latest/manual/cmake-presets.7.html | CMake 4.5.2 文档，2026-12-26 | A | 可复现构建预设 |
| S-09 | GitHub Releases API（CMake/LLVM/GoogleTest/Ninja） | GitHub 项目官方发布 | https://api.github.com/repos/Kitware/CMake/releases/latest 等 | 2026-12-26 | B | 当前上游发布版本 |
| S-10 | 2048 原版 `js/game_manager.js`（commit 478b6ec…） | Gabriele Cirulli | https://github.com/gabrielecirulli/2048 | commit 478b6ec，MIT | A | 标准生成 90% 2 / 10% 4 |
| S-11 | 2048EndgameTablebase README、help、LICENSE、源码 | game-difficulty | https://github.com/game-difficulty/2048EndgameTablebase | HEAD 2af7d0437bad30d78f3b343314b0ea133f0f4540；pushed 2026-10-17 | B | 表基 SOTA、资源、GPL-3.0 |
| S-12 | macroxue/2048-ai README、源码 | macroxue | https://github.com/macroxue/2048-ai | HEAD fee3359d06cda82cb20a36ce312b06209ca1baad；pushed 2023-08-01 | B | 小表/大表、Linux/POSIX、GPL-3.0 |
| S-13 | moporgic/TDL2048 README、源码 | moporgic | https://github.com/moporgic/TDL2048 | HEAD a99f620aec0d30a75943a4c9646743f1f53b0197；pushed 2025-09-29 | B | n-tuple+TD、MIT、Windows/MinGW |
| S-14 | TDL2048 模型卡 / 项目页 | moporgic | https://huggingface.co/moporgic/TDL2048 · https://moporgic.info/2048 | 2026-12-26；模型 MIT | B | 预训练权重、许可、结果表 |
| S-15 | nneonneo/2048-ai README、LICENSE | nneonneo | https://github.com/nneonneo/2048-ai | HEAD 41e298f4571a9505e421e3a19af7a1cb372a368c；pushed 2026-03-18 | B | 经典 expectimax 基线、MIT |
| S-16 | ziap/2048-ai README | ziap | https://github.com/ziap/2048-ai | HEAD 307b3fa056dcc37217ba176119274033a4c7a5a4；pushed 2026-12-11 | B | Zig/WASM 并行、预算搜索 |
| S-17 | lucian-devops/2048-ai-solver README | lucian-devops | https://github.com/lucian-devops/2048-ai-solver | HEAD 72844c31aba4414550d3138698df9c21ea7a74ff | B | 轻量 JS expectimax 对照 |
| S-18 | LoganBradley787/2048-rl README | LoganBradley787 | https://github.com/LoganBradley787/2048-rl | HEAD 0ea8b0795e1a4af61723f6d7e9b06e2e5074b8bb；pushed 2026-12-04 | B | 新发现的 n-tuple/残局表 RL 路线 |
| S-19 | a3ro-dev/reflex-2048 README | a3ro-dev | https://github.com/a3ro-dev/reflex-2048 | HEAD 095fc8aa7fd51b3db86f2f6671d9e0f8f4002b6f；无许可证文件 | B | 蒸馏 Transformer 对照（不可复用） |
| S-20 | Tarmk/2048-Solver README | Tarmk | https://github.com/Tarmk/2048-Solver | HEAD 793ce461b42a563182151bc18b13da37deaf183e | B | 多算法教学对照 |
| S-21 | walle-liao/2048-expectimax-endgame-drills README | walle-liao | https://github.com/walle-liao/2048-expectimax-endgame-drills | HEAD 790fd821742ec5951853ca5ef678b8944ac4db9c；MIT | B | 12 个残局回归样本 |
| S-22 | qpwoeirut/2048-solver README | qpwoeirut | https://github.com/qpwoeirut/2048-solver | HEAD 0685052cc30f9c3a7edab1e0190e69a5953a24cd | B | 策略横向对比，不作为主力 |
| S-23 | MakotoArai-CN/2048-ai-solver README | MakotoArai-CN | https://github.com/MakotoArai-CN/2048-ai-solver | HEAD 62d902031b611b5508be4fba958e6fe7f25fa3b5 | B | 只是 ziap 的脚本封装 |
| S-24 | 2048_AI_开源项目与网站清单 .txt/.xlsx | 用户提供，整理日期 2026-12-16 | `F:\元宝下载\AI_2048\`（本地资料） | 2026-12-16 | D | 候选发现线索，不作为事实依据 |
| S-25 | Optimistic Temporal Difference Learning for 2048（arXiv:2111.11090） | Guei, Chen, Wu | https://arxiv.org/abs/2111.11090 | 提交 2021-11-22 | C | n-tuple/TD 方法背景 |

说明：S-24 中的成绩、资源需求、许可证多为转述，已尽量回到官方仓库核对；凡官方没有的，本文件按「未验证清单自述」处理。

## 4. 版本与支持核验

### 4.1 推荐/保留的工具链

| 技术 | 本机已装（精确 pin） | 上游最新（2026-12-26 核验） | 支持/风险判断 | 依据 |
|---|---|---|---|---|
| C++ 标准 | `-std=c++20`（GCC 13.1.0 支持） | C++23/C++26 已有新版，但 GCC 的 C++26 为实验性 | 选 C++20：成熟、Google 指南当前也以 C++20 为目标；候选源码的基线为 C++17/C++14/C++11，用 C++20 编译仍需 S4 实测 | S-03、S-05 |
| GCC / MinGW-w64 | **13.1.0**（2023-04-26 发布） | 最新稳定 **16.2**（2026-08-07）；13 分支仍有 **13.5**（2026-09-11） | 13.1.0 版本老但 C++20 支持可用；建议先 pin 13.1.0 保证复现；发布前评估升级到 13.5/16.x，升级需另行批准 | S-04、S-05 |
| CMake | **3.31.6** | **4.5.2**（2026-12-18） | 用已装的 3.31.6（支持 CMakePresets，3.19 起引入）；不自动升级 | S-08、S-09 |
| Ninja | **1.12.1** | 1.13.2（2025-11-20） | 固定 1.12.1；作为生成器使用 | S-09、本机 `--version` |
| clang-format / clang-tidy | **19.1.0**（`D:\Codex Tools\LLVM\bin`；另有旧 clang-format 18.1.8） | LLVM **23.1.8**（2026-12-15） | 两者统一 pin 19.1.0，避免格式/检查版本漂移；与旧项目 18.1.8 的兼容性未验证 | S-06、S-07、S-09 |
| GoogleTest | 计划 pin **v1.17.0**（旧项目在此机验证过） | **v1.18.0**（2026-08-10） | 保守用 v1.17.0；S4 再验证 FetchContent 构建 | S-09 |

**版本策略**：本机工具链不升级/不覆盖；任何升级都写入独立变更并重新基准。上游最新版本只作为「存在更新」的事实，不自动追随。GCC/CMake 没有在已查页面给出固定 EOL 日期，故不编造 EOL；发布前重新核对安全更新。

### 4.2 算法仓库快照

| 仓库 | HEAD（2026-12-26） | 最后推送 | 许可证 | 维护观察 |
|---|---|---|---|---|
| game-difficulty/2048EndgameTablebase | `2af7d0437bad30d78f3b343314b0ea133f0f4540` | 2026-10-17 | **GPL-3.0** | 活跃，README/帮助文档与 2026 实测报告同步更新；无 `.github` CI |
| macroxue/2048-ai | `fee3359d06cda82cb20a36ce312b06209ca1baad` | 2023-08-01 | **GPL-3.0** | 成熟但久未更新；Linux/POSIX 依赖 |
| moporgic/TDL2048 | `a99f620aec0d30a75943a4c9646743f1f53b0197` | 2025-09-29 | **MIT**（代码+发布模型） | 中型研究代码，无自动化测试/CI |
| nneonneo/2048-ai | `41e298f4571a9505e421e3a19af7a1cb372a368c` | 2026-03-18 | **MIT** | 经典参考实现，仍维护 |
| ziap/2048-ai | `307b3fa056dcc37217ba176119274033a4c7a5a4` | 2026-12-11 | **MIT** | 活跃；Zig 0.16.0 |
| a3ro-dev/reflex-2048 | `095fc8aa7fd51b3db86f2f6671d9e0f8f4002b6f` | 2026-12-13 | **无许可证文件**（GitHub license API 404） | 不能合法搬运代码，只能当文献 |
| LoganBradley787/2048-rl | `0ea8b0795e1a4af61723f6d7e9b06e2e5074b8bb` | 2026-12-04 | MIT | 新发现；体积/环境门槛高 |

Star 数不是质量证明；这里只看官方结果、维护状态、许可证与可移植性。

## 5. 技术栈路线比较

权重与评分是**工程判断**（1–5，5 最好），不是基准测量。权重针对本项目「在 16GB 纯 CPU Windows 笔记本上把 2048 AI 做强」。

| 准则 | 权重 | C++20 原生（GCC/CMake） | C++20→WASM | TypeScript/Web | Godot/GDScript | C#/.NET |
|---|---:|---:|---:|---:|---:|---:|
| AI 计算与内存效率 | 25 | 5 | 3.5 | 2 | 1.5 | 3.5 |
| 复用强开源 C++ 算法 | 20 | 5 | 4.5 | 1.5 | 1 | 1.5 |
| Windows 工具链就绪 | 15 | 5 | 2.5 | 4.5 | 3 | 4 |
| 规范/工具/维护生态 | 15 | 4.5 | 4 | 4.5 | 3.5 | 4.5 |
| 浏览器/UI 交付 | 10 | 2.5 | 5 | 5 | 4.5 | 3 |
| 用户现有 C++ 基础与迭代速度 | 10 | 4.5 | 4 | 4.5 | 3 | 3 |
| 依赖简单性 | 5 | 5 | 4.5 | 5 | 3 | 4.5 |
| **加权和 Σ(权重×评分)** | **100** | **462.5** | **387.5** | **335.0** | **260.0** | **327.5** |
| **加权平均 = 加权和 ÷ 100（四舍五入到 2 位）** | — | **4.63** | **3.88** | **3.35** | **2.60** | **3.28** |

**核算依据（2026-12-26 复核）**：公式为加权算术平均 `总分 = Σ(权重_i × 评分_i) / Σ权重_i`，本表 `Σ权重_i = 100`；小数先按精确值乘加，最后四舍五入到 2 位（half-up，而非 .NET `Math.Round` 默认的银行家舍入）。逐列精确分子：

- **C++20 原生**：`25×5 + 20×5 + 15×5 + 15×4.5 + 10×2.5 + 10×4.5 + 5×5 = 462.5`，`462.5/100 = 4.625 → 4.63`
- **C++20→WASM**：`25×3.5 + 20×4.5 + 15×2.5 + 15×4 + 10×5 + 10×4 + 5×4.5 = 387.5`，`387.5/100 = 3.875 → 3.88`
- **TypeScript/Web**：`25×2 + 20×1.5 + 15×4.5 + 15×4.5 + 10×5 + 10×4.5 + 5×5 = 335`，`335/100 = 3.35`
- **Godot/GDScript**：`25×1.5 + 20×1 + 15×4 + 15×3.5 + 10×4.5 + 10×3 + 5×3 = 260`，`260/100 = 2.60`（**精确值，原数正确，无需更正**）
- **C#/.NET**：`25×3.5 + 20×1.5 + 15×4 + 15×4.5 + 10×3 + 10×3 + 5×4.5 = 327.5`，`327.5/100 = 3.275 → 3.28`

若用银行家舍入（to-even），4.625→4.62、3.275→3.27；本表统一用 half-up 四舍五入。无论哪种舍入，排序均为 C++20 原生 > C++/WASM > TypeScript/Web > C#/.NET > Godot/GDScript，推荐不变。ADR 中的 2.60 与此同源（同一组权重/评分）。

**结论**：选 **C++20 原生核心**。C++→WASM 保留为以后浏览器部署的可选编译目标，不作为首个实现主线；TypeScript 只在以后做 UI/协议层；Godot/GDScript 与 C#/.NET 对纯 CPU 热循环和算法复用均无优势，且会把 C++ 算法再移植一遍。

## 6. 算法研究

### 6.1 标准规则口径（已确认原则）

原版 2048（MIT，commit `478b6ec`）[S-10] 的生成逻辑明确是：`Math.random() < 0.9 ? 2 : 4`，位置为均匀随机空格。旧项目自己的文档对难度有冲突，S1 用户回答已给出裁决方向：**中等档即标准模式**。

**S2 前只读补查（2026-12-26）**：旧源码 `engine/src/core/game.h:36-39` 实际写着 `kFourSpawnEasy=100`（10%）、`kFourSpawnNormal=150`（**15%**）、`kFourSpawnHard=200`（20%）；即旧「中等」也**不是原版 90/10**。旧 README/AGENTS 对难度是否改变生成规则又互相矛盾，旧 `game.h` 的注释与常量也有过期值（如注释写 hard 加权占比 0.75、常量实为 880/1000）。新项目以用户确认的「中等=标准模式」为准，将 normal 修回**原版 90% 2 / 10% 4、空格均匀**；旧分数不能直接当作标准 2048 基线。

已确认/执行口径如下：

- 对外比较与公开成绩对标只用 **标准 2048**：4×4、标准计分、每步 90% 生成 2 / 10% 生成 4、空格均匀、无 undo、无提示、单线程计时；初始两格与终局判定按标准规则。
- **简单/困难是本项目变体**：可以测，但必须单列「ruleset id」；不能把困难模式的分数/到达率与 772,353 等公开数字并列比较。
- 任何算子/AI 的 chance 节点必须使用**当前 ruleset 的真实生成分布**。若 AI 仍按 90/10 均匀位置算期望，它只是在「按标准规则训练/搜索后去玩困难规则」，属于跨分布观察，不能宣称同规则最优。
- 旧项目回归对比（旧 AI vs 新 AI）必须同 ruleset、同种子；标准 vs 困难永不混表。

### 6.2 主要路线

1. **Expectimax + 手写启发式**：4 方向取 max，chance 节点枚举空格×{2,4} 并按概率加权；用空格/单调性/平滑度/角落等评估。无 min 节点，不能用 alpha-beta，只能做概率阈值剪枝。代表：nneonneo、ziap、lucian、Tarmk。优点是依赖少、易验证；上限受搜索深度与评估函数限制。
2. **n-tuple 网络 + TD 学习 + Expectimax（推荐主线）**：在叶子用线性 n-tuple 价值网络替代手写评分，预训练权重由 TD/OTD+TC 学得；搜索时叠加 tile-downgrading。TDL2048+ 官方公布的成绩：1-ply 412,785（1,000,000 局）、2-ply 513,301（100,000 局）、3-ply 563,316（10,000 局）、4-ply 586,720（1,000 局）、5-ply 608,679（100 局）、6-ply 625,377（100 局）；32768 到达率从 30.16% 升至 72.00%，极大样本下 65536 约 0.02% [S-13、S-14]。官方成绩表旁未重复网络结构，默认网络为 4x6patt；S4 必须以实际命令复现确认。权重 MIT，预训练 `4x6patt.w.xz` HTTP HEAD 为 164,834,696 字节 [S-14]。
3. **残局预计算查找表 / Tablebase + Dispatcher**：把特定阵型到目标或死局的残局用 DP 反向算最优成功率，运行时识别阵型查表，查不到回退 expectimax。2048EndgameTablebase 官方自称 1200 局、深度 1~9、无 undo 均分 **772,353**，32768/65536 到达率 **86.1%/8.4%**，并另给出 1500 局在线报告均分 785,398（该报告混合多个 AI 配置与不同可用表，不能当单一固定桌面基准）[S-11]。它的 Standalone（把 L3f 蒸馏成 2.5MB、全部静态资源约 3MB）自称 32768 到达率 **80%**，但没有公开平均分、未给样本量，且「3MB」是下载体积不是实测进程内存 [S-11]。
4. **其他路线**：minimax 把随机当对手，表现弱于 expectimax；MCTS/纯 DQN/LLM 蒸馏在清单与公开实现中均无证据超过上述路线；本机无 GPU，且 reflex-2048 无许可证，直接排除。论文 [S-25] 与 TDL2048 官方资料支持 n-tuple/TD 路线。

### 6.3 强候选的公开成绩与资源（上游自报，未在本机复现）

| 方案 | 方法 / 关键配置 | 标准规则公开成绩 | 资源要求 | 许可证 / 平台 | 结论 |
|---|---|---|---|---|---|
| **TDL2048+（预训练 n-tuple + DG）** | 预训练 n-tuple + tile-downgrading expectimax | 4-ply 586,720 / 32768 62.0% / 1000 局；5-ply 608,679 / 67.4% / 100 局；6-ply 625,377 / 72.0% / 100 局；大样本 65536 0.02% | 默认 4x6patt 权重下载 164,834,696 B；源码 `numeric=float`、4×16^6 个权重≈256 MiB（静态推算，未运行量测）；TT 可选（必须显式给容量，如 `-c 1G`） | **MIT**（代码+权重）；C++，官方测试过 Windows/MinGW | **首选可实现路线** |
| 2048EndgameTablebase 完整版 | expectimax + 残局表 + dispatcher | 772,353 均分；32768 86.1%；65536 8.4%；1200 局，自适应深度 1~9 | **Basic 8GB RAM / 10GB 磁盘**；Mega 32–128GB+ / 1TB+ SSD；`help` 示例：t_512 2.5GB、L3_512_0 2GB、free10_1024 2TB；free12-4096 在 9950X/128GB 上约 24 天 | **GPL-3.0**；C++17 core 但是 Python/nanobind 扩展 + Vue 前端，多语言大仓库 | 上限路线；完整 SOTA 在本机不现实，可做限时探针 |
| EGTB Standalone | 同一套搜索 + 2.5MB 蒸馏 L3f 表，WASM | 自报 32768 到达率 80%；无均分、无样本量 | 静态资源：ai_core.wasm 2,858,453 B + JS/worker；运行时 RAM **未测量**；非完整 772k 配置 | GPL-3.0；预构建 WASM/JS，构建需 Emscripten | 轻量高潜力探针；不是完整 C++ 库 |
| macroxue 小表 | expectimax + 小查找表 | depth8 647,347 / 32768 72.1% / 65536 2.8% / 1000 局；depth4 527,424 / 55.3%；官方测速：Xeon 2.3GHz 上 depth8 15 moves/s、1300 s/局 | **5GB 空闲内存 / 3GB 空闲磁盘（SSD 优先）**；首次小表生成 4–8 分钟 | GPL-3.0；**Linux + G++**，源码用 POSIX mmap/pthread | 资源边界偏紧、移植成本高，非首选 |
| macroxue 大表 | 大查找表 | depth8 711,769 / 80.5% / 3.5% / 1000 局 | 27GB 内存 / 18GB 磁盘；首次大表 ≥25 分钟 | GPL-3.0；Linux | 直接排除（内存不够） |
| nneonneo/2048-ai | 经典 Expectimax + 手写启发式 | 官方 README 无 32768 统计；清单称 100 局 32768 36%、均分中位 387,222（D 级，未核验） | 极小；无权重文件 | MIT；C++，提供 MinGW/Visual Studio 构建说明 | 经典基线/对照，不作主力 |
| ziap/2048-ai | Zig/WASM 并行 expectimax，预算搜索 | README：2^21 预算 540,135 均分 / 32768 53.5% / 65536 0.1% / 1000 局（12 核）；单线程 26.5 moves/s（Ryzen 5600G） | 无权重；内存受限 BFS | MIT；Zig 0.16.0 未安装 | 语言替换成本高，非主力；可作浏览器后选 |
| lucian-devops JS 求解器 | JS Expectimax + corner-snake | 250 局：2048 ~93%、4096 ~64%、8192 ~11%；约 2ms/步 | 单文件，极小 | MIT；Node/浏览器 | 只作轻量 UI 备选 |
| Tarmk Python | Python Expectimax/Minimax/MCTS | 20 局：Expectimax 中位 133,922、最高 16384 仅 1 局；Minimax 中位 18,966；MCTS 中位 36,138 | 桌面 CPU 可跑但 Python 慢 | MIT；Python 3.10+ | 教学/对照，不用于性能目标 |
| reflex-2048 | 14.5M Transformer，无搜索 | 10,000 局均分 164,395；32768 3.9%；65536 0% | 需 PyTorch + 约 14.5M 参数模型；CPU 约 9.1ms/步（Intel 8 线程） | **无 LICENSE（不可复用）** | 直接排除代码搬运 |
| LoganBradley/2048-rl | 自写 C 引擎 + n-tuple TD + 残局表 | v2 depth3+DG：589,335±12,170 均分 / 32768 62.5% / 1000 局；v3 20,000 局 574,188±2,986 / 65536 1.5% | 权重 1.09GB（解包）；v3 复验需约 42GB 表、约 1.5h；Python+uv+C，macOS/Linux | MIT | 新发现但环境/磁盘门槛高，非首选 |

### 6.4 加权比较（算法）

权重：标准上限 30%、本机 16GB/CPU 可行性 25%、Windows C++20 集成维护 20%、许可证/维护 15%、证据可复现 10%。评分为相对本项目的工程判断（1–5），不是客观绝对分。

| 候选 | 上限 30% | 本机可行 25% | 集成 20% | 许可/维护 15% | 证据 10% | 加权（/5） |
|---|---:|---:|---:|---:|---:|---:|
| **TDL2048+** | 4.5 | 4.5 | 4.5 | 4.5 | 3.5 | **4.40** |
| nneonneo 经典（对照/后备） | 3.0 | 5.0 | 4.5 | 5.0 | 3.0 | 4.10 |
| ziap（Zig/WASM） | 4.0 | 4.5 | 1.5 | 5.0 | 3.5 | 3.73 |
| EGTB Standalone | 4.5 | 4.5 | 2.5 | 3.0 | 2.5 | 3.68 |
| EGTB 完整版 | 5.0 | 3.0 | 2.0 | 3.0 | 4.0 | 3.50 |
| macroxue 小表 | 4.5 | 2.5 | 1.5 | 3.0 | 4.0 | 3.13 |

解释：

- **TDL2048+ 第一**：MIT、C++、Windows/MinGW 有官方测试记录、无需预生成表、预训练权重约 165MB；官方即使 1–4-ply 也覆盖 41 万–58 万区间，存在按本机速度降级的空间。风险是无 CI/自动测试、代码为研究写法、在 Ryzen 5500U 上的真实速度未知。
- **EGTB 上限最高但综合代价高**：完整 772k 依赖数百 GB 级表与长时间计算，本机 42GB 空闲磁盘/16GB 内存无法复刻完整 SOTA；GPL-3.0 会影响整个项目发布许可；原生核心是 Python 扩展而非干净静态库。Standalone 是值得先跑的「上限探针」，但缺少均分与内存实测。
- **macroxue**：5GB 内存需求在本机空闲 6.52GB 时是边缘状态，且源码 POSIX-only、需要移植；不作为首选。
- **nneonneo**：稳定、轻量、MIT，适合当第二意见/回退，上限低于 TDL/EGTB。

### 6.5 本机可行性判断（静态，尚未实测）

1. **TDL2048+**：4x6patt 预训练权重压缩文件约 157 MiB（164,834,696 B）；权重为 float32，约 268 MB（约 256 MiB）加搜索缓存和程序开销。若 TT 留空或给 ≤1GB，16GB 物理内存足够；S1 没有运行其程序。官方推荐 BMI2/AVX2 高效机器，并特别提醒 Ryzen 3000 系可能因 PEXT 慢需 `BMI2=no`；本机 5500U 是 Zen 2，必须先 A/B 实测默认 vs `BMI2=no`，**不能凭报告假定**。
2. **EGTB**：`8GB RAM/10GB 磁盘` 是 Basic 要求；整机 15.34GB 只在关闭其他大程序后可行（S0 空闲 6.52GB 不够）。完整强成绩所需的表样例：free10_1024 约 2TB、LL_4096_0 约 1.1TB、free12-4096 一台 9950X/128GB 跑了约 24 天；这些超过 E: 空闲 42.1GB。只可尝试小表（t_512、L3_512_0 各约 2–2.5GB）或预构建 Standalone（资源体积约 2.7MB wasm；运行时内存未知）。
3. **困难模式兼容性**：TDL2048 搜索中 0.9/0.1 概率写死（`2048.cpp:1646-1647`），EGTB 的 `AIPlayer` 只有 `update_spawn_rate` 调 4 方块总概率、位置仍均匀（`worker.js:324-327`、`AIPlayer.cpp:507-511`），且残局表按标准生成分布预先算出。**旧项目的「困难」加权落点分布不是这两个引擎的原生能力**；要得到可信困难模式成绩，必须显式参数化 chance 分布并可能重新训练/重算表，不能把标准权重直接当作困难模式最优策略。
4. 旧项目 AGENTS 记录：这台笔记本多用线程常反而变慢；TDL 官方也建议 Ryzen 3000 系关闭 BMI2、避免 `-march=native`。本机评测默认 **单线程固定种子**，线程开关只作为受控实验，不写入首版默认。

## 7. 编码规范与工程工具（摘要；细则见 CODING_STANDARDS.md）

- **行为规范**：ISO C++ Core Guidelines [S-01] 为第一依据；Microsoft Learn 的 C++ Core Guidelines checkers [S-02] 作为规则族参考。微软检查器本身是 MSVC `/analyze` 生态，而本机主线是 MinGW；日常用 clang-tidy 覆盖其可对应的规则族，不宣称 Microsoft 检查器已在本机运行。
- **格式/命名**：Google C++ Style Guide（目标 C++20）[S-03] + clang-format 19.1.0 [S-06]，计划 `.clang-format` 以 `Google` 为基、列宽 100、`Standard: c++20`。
- **静态检查**：clang-tidy 19.1.0 [S-07] 计划启用 `bugprone-*`、`clang-analyzer-*`、`cppcoreguidelines-*`、`performance-*`、`portability-*`；对第三方/位运算热路径的例外必须逐条写明原因与到期日，不能全局静默关闭。
- **构建**：CMake 3.31.6 + CMakePresets + Ninja 1.12.1 + GCC 13.1.0；`-std=c++20`；第一方代码 warnings-as-errors；不使用 `-ffast-math` 作为默认；不凭感觉加 `-march=native`。
- **测试**：GoogleTest v1.17.0 单测 + CTest；另设规则对拍（慢速独立规则实现）、6.5 万行状态全量对拍、固定种子回归、基准统计/资源采样。第三方源码与其重量级权重不混入第一方 `src/`，须有来源/commit/许可/校验清单。
- **工程工具配置**：S1-R 只写本三份文档，**.clang-format / .clang-tidy / CMakePresets.json 等实际配置文件将在 S4 按批准后的规范创建并实测**；未创建前不宣称门禁已生效。

## 8. 推荐方案

### 8.1 推荐（提交用户批准）

**第一条可落地主线：C++20 原生核心 + TDL2048+（MIT）预训练 4x6patt n-tuple + tile-downgrading Expectimax。**

- 语言/构建：C++20、GCC 13.1.0 MinGW-w64、CMake 3.31.6、Ninja 1.12.1、clang-format/clang-tidy 19.1.0、GoogleTest v1.17.0。
- AI：优先接入 TDL2048+ 的预训练 `4x6patt.w`（MIT），从 2-ply→4-ply 逐级实测；是否上 5/6-ply 或更大网络只由本机固定种子基准与耗时决定。
- 规则：新写干净 4×4 核心（不复制旧仓库）；标准规则作为对外基准；简单/困难独立 ruleset 和独立报告。
- 范围：Windows 网页 UI 与 Android 是既有资产，须按新规范升级并保留在交付范围内；执行顺序先核心→AI→基准→网页→Android（S2 计划细化）。
- 评测：固定种子、标准生成、无 undo，局数分级（10–30 局冒烟，100 局决策，≥1000 局对外宣称）；同时记录均分、中位数、分位数、2048/4096/8192/16384/32768/65536 到达率、平均步数、每步延迟分布、峰值工作集与可复现哈希。
- 许可证：默认保持 MIT 友好；引用/搬运 TDL2048 代码或权重要保留 MIT 版权与许可文本、记录 commit 与 SHA256。

### 8.2 第二轨（限时探针，不阻塞第一版）

**2048EndgameTablebase 只作「上限探针」**：先用官方预构建 Standalone/WASM 或 Basic 小表，在隔离缓存中按其官方文档跑一小批固定种子与内存观测；只有同时满足「明显优于 TDL 实测」「内存/时间可接受」「用户接受 GPL-3.0 影响」才另开 ADR 考虑作为第二阶段主力。完整 772k 需要的大表不在本机承诺范围内。

### 8.3 备选与拒绝

- **后备**：nneonneo/2048-ai（MIT，轻量）用于交叉验证/回退；若 TDL 在本机慢到不可接受，可先用它做基线。
- **只作资料/回归夹具**：Tarmk 的速度对照、walle-liao 的 12 个残局、原版 2048 规则源码。
- **拒绝为主力**：macroxue（GPL + Linux-only + 5GB/27GB 门槛）、EGTB 完整版（本机资源/许可/集成）、ziap（Zig 工具链不匹配）、lucian/JS（上限低）、Tarmk（Python 慢）、reflex（无许可证）、纯 minimax/MCTS/DQN/LLM。

### 8.4 风险与回退

| 风险 | 影响 | 缓解 | 何时改变推荐 |
|---|---|---|---|
| TDL 在 Ryzen 5 5500U 上太慢 / BMI2 拖慢 | 达不到 40 万+ 或 1000 局耗时不可接受 | 先跑 `-d 2p`→`4p`，A/B `BMI2=no`，固定种子小批量实测；必要时降级 nneonneo | 100 局在同预算下明显低于预期且无可行优化 |
| TDL 代码无 CI/测试、研究风格重 | 集成 bug 风险 | 不直接改其核心；用独立参考规则/固定种子对拍；把第三方隔离并锁 commit | 集成成本超过重写或出现不可定位 bug |
| 上游成绩是自报、硬件不同 | 目标误判 | 只公开本机实测；公开数字仅作目标参考 | 本机实测与公开差距过大 |
| GPL-3.0 污染/许可不明 | 不能发布或必须 GPL | 第一版只用 MIT TDL 权重；GPL 代码不入项目；reflex 不使用 | 用户明确接受 GPL 并批准第二阶段 |
| 困难模式概率分布不匹配 | 标准 AI 在困难模式表现被误读 | 分离 ruleset；参数化 chance；不将标准/困难数字混比 | S4 发现困难模式必须重训/重算表且成本高 |
| 工具链版本老旧/格式漂移 | 不可复现 | 精确 pin（g++13.1.0、CMake3.31.6、clang 19.1.0）；升级另设 ADR | 安全/兼容需要升级 |

**置信度**：中。理由：三个主候选都有官方仓库/文档与公开结果，但均未在本机复现；TDL 的本地速度与最终阈值需 S4 实测后锁定。**下一步第一件事**：用户批准本 S1-R 方案与规范后，进入 S2；S4 的第一项实验是用固定种子对 TDL2048+ 4x6patt 在本机跑 2/4-ply 的小批量基线，并记录真实吞吐/内存。

## 9. 待确认问题

| # | 问题 | 影响 | 建议/默认 |
|---|---|---|---|
| O-1 | 是否接受 GPL-3.0（EGTB/macroxue）代码进入项目或仅作外部基准？ | 决定能否深度整合 772k 路线与最终项目许可 | **已决 2026-12-26**：第一版 MIT-only；EGTB 只作临时上限探针；GPL 代码进入正式项目须再次批准 |
| O-2 | 验收数字与局数：是否批准 10 万→40 万+→本机极限的分阶段目标？用 1000 局作为对外口径？ | 决定 S2 计划中的验收门 | 先用 100 局决策、1000 局确认；10–30 局只做冒烟 |
| O-3 | 是否要求保留旧网页/Android/JNI/UI？还是先只做引擎+AI+基准？ | 决定首版范围与工作量 | **已决 2026-12-26**：保留并按新规范升级；计划先核心，后网页/Android，但不是永久后置 |
| O-4 | 困难模式的落点权重是否必须与旧项目逐位一致？ | 决定规则复刻与 AI chance 适配 | **已决 2026-12-26**：允许重新设计状态生成；S3 定义新规则并单独评测 |
| O-5 | 能否接受 TDL 权重约 165MB 下载及本机缓存、以及一次 1000 局可能数小时？ | 决定可接受实验规模 | 权重只入缓存/登记 SHA256；先小批量测真实速度 |

## 10. 决策记录

- 对应 ADR：`docs/ADR/ADR-001-technology-stack.md`
- 用户审批：**Approved**
- 审批日期：2026-12-26
- 审批决定：批准 C++20 原生 + TDL2048+（MIT）第一主线、第一版 MIT-only（EGTB 仅临时上限探针）、工具链与编码规范；同消息补充：网页 UI / Android 保留并按新规范升级，困难模式状态生成允许重新设计。
