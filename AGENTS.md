---
id: AI2048-2-AGENTS
version: 0.18.0
status: Approved
owner: klaraljy
stage: S4
last_verified: 2026-12-26
related: docs/PROJECT_PLAN.md, docs/TECH_RESEARCH.md, docs/CODING_STANDARDS.md, docs/ADR/ADR-001-technology-stack.md
---

# AI-2048-2 Project AGENTS

> **Approved（用户 2026-12-26 确认并指示开始 S3）**。受控文件：只有用户可批准其变更；AI 不得自行改内容或状态。改动前备份并报告 diff。
> 本文件只写项目特有的事实、命令、约束；全局规则仍适用。

## 1. Purpose

- **一句话目标**：把 AI-2048-2 做成规范、可测、可复现的 C++20 2048 AI 工作台——标准规则下把 AI 做强（第一版用 TDL2048+ MIT 路线），并保留、升级 Windows 网页 UI 与 Android 体验。
- **非目标**：不改旧仓库；不复制旧代码大礼包；不做完整 EGTB 大表；不做 GPU/LLM/在线对战；不把困难/简单/地狱规则分数与标准公开成绩混比。详见 [PROJECT_PLAN.md](docs/PROJECT_PLAN.md)。
- **用户 / 验收人**：klaraljy（用户本人）；该机器为 Ryzen 5 5500U / 15.34GB 总内存 / 纯 CPU / Windows 11。

## 2. Current Facts

- **阶段**：S2、S3 已获批；**S4 实现至 M7 + 桌面 AI 调优（hell exact d6 已 103,394.44）；S5 候选证据已建（未批准）**。M1~M5 核心、M6 用户原版 UI、M7 Android APK 构建已落盘（59/59 CTest、KIT 全绿）；`docs/TEST_PLAN.md`（TEST-001..016）与 `docs/EVIDENCE_LEDGER.yaml` 已建但需按 AI 调优结果重审。**当前优先级（用户 2026-12-27 明确）**：暂停 Android 测试/APK，先把桌面 hell 算法调好并经用户试玩；**未完成**：Android 真机/模拟器运行与对拍（AC-007）、1000 局 400k SHOULD（1000 局已跑均分 386,174）、hard 目标 25 万未达（保留 TDL 3p）、用户试玩与 S5 确认、M9 HANDOFF/交付。
- **计划编号约定（v0.3.0）**：S3 必须沿用 `PROJECT_PLAN.md` 的 `REQ-001..011` / `AC-001..011` / `TASK-001..012`；其中 **REQ-008/AC-008 是可选、非阻塞的 EGTB 上限探针（COULD）**；**REQ-010/AC-010 = hell-v1、REQ-011/AC-011 = hell 专用 minimax AI（均 MUST，2026-12-26 用户确认新增）**；TASK-010 → REQ-009/AC-009、TASK-011 → REQ-010/AC-010、TASK-012 → REQ-011/AC-011。
- **Version**：0.18.0（S3 Approved + M1~M7 + S5 候选 + 桌面 AI 调优 + HellExactAdvisor d6，2026-12-27）。
- **Git**：本地 `main` 仓库，无 remote（**不关联旧仓库、不推送远程**）；KIT 基线提交 `7981f26`，当前 HEAD 用 `git log -1` 查看。
- **旧仓库**：`E:\DeepSeekProjects\AI-2048`，`main@575797a`，MIT，**只读**参考；不可修改、不可格式化、不可删除。
- **当前已存在内容**：`docs/`（含实施计划、`AI_TUNING.md`、`WEB_UI.md`、`ANDROID.md`、`TEST_PLAN.md`、`EVIDENCE_LEDGER.yaml`、`THIRD_PARTY.md`）、KIT 配置/脚本、`src/core/`（含 `DeterministicSpawner` hook、`MoveTileTrace`）、`src/ai/`（新增 `strong_board_evaluation`、`hell_exact_advisor`）、`src/bench/`、`src/cli/`、`src/protocol/`、`src/host/`、`src/session/`（共享 `GameSession`）、`web/`（用户原版 UI 适配）、`android/`（WebView+JNI shell、可离线构建 debug APK）、`scripts/web-smoke.ps1`、`scripts/sync-web-assets.ps1`、`scripts/android-build.ps1`、`assets/icon/ai2048.ico`、`start-ai2048-2.bat`、`tools/launch-ai2048-2.ps1`、`tools/install-shortcut-ai2048-2.ps1`、`tests/`（59 CTest）、`third_party/tdl2048/`、`benchmarks/seeds-v1-{100,1000}.txt`、`build/`（已忽略）。权重 `4x6patt.w` 只在缓存，不入 Git。
- **当前 baseline 事实**：旧 AI 文档约 7 万分只作历史、不记录为新基线；旧 normal 是 15% 生成 4，不是标准规则。标准 TDL 2-ply paired 100 局（Release 342da92）：均分 393,240.56、32768 到达率 31%、配对差 388,250，95% CI [364,451.5, 412,048.5] 显著；threads 2 逐局同单线程。M4 Policy 100 局：easy d1 5,281.16 / hard d1 4,118.76 / easy d2 10,593 / hard d2 8,603.32。**M5 hell（Release d078276，seeds-v1-100，单线程）**：AdversarialAdvisor depth1 均分 1,216.68、最大 256、110.96 步，对贪心 866.84/128/92.48，配对差 349.84 CI [251.47, 448.21] 显著；depth2 均分 2,164.2、最大 512、174.81 步，对同一贪心配对差 1,297.36 CI [1,112.35, 1,482.37] 显著；depth1 每步均值 2.32µs、depth2 107.58µs。这些不混标准表。400k SHOULD、1000 局确认、4-ply 基准未达成（4-ply 5 局超 10 分钟终止）。报告在 `_tmp\AI-2048-2\evidence\`。旧 Android 无真机验收记录。
- **AI 调优（2026-12-27，用户实机反馈后）**：标准不动。easy/hard 桌面有 `4x6patt.w` 时优先跨规则复用 TDL2048+ expectimax（标准上游 chance 0.9/0.1，**不等于** easy/hard 生成概率；用户明确允许不同算法/融合）；**hard 最强档 3p 100 局均分 194,382.08**（2048/4096/8192/16384 到达率 100/96/86/35%，p95 888µs，commit 141a17f，`evidence/tdl-hard-d3-100-final.json`）；easy 2p 100 局 449,015（p95 30µs，`tdl-easy-d2-100-final.json`）；hard 2p 100 局 134,710。缺权重回退第一方强 Policy（hard/expert 3p 可用）。**hell 生成规则未改**：`AdversarialSpawner`/`EvaluateBoard`/`spawn_policy`/`core` 未动。**HellExactAdvisor**（4ba2f3b 起，1bd5254 升 d6）：按真实确定性 `AdversarialSpawner::ChooseSpawn` 深搜；d5 100 局 82,486.84（p1031,812）呈三峰分布——30% seed 落 31–36k 低分簇；**用户实际 UI 中速完整一局 seed12345 = 31,812，与 CLI 一致（不是 UI/规则 bug）**；d6 100 局（`exact-hell-d6-100-threads4.json`）均分 **103,394.44**、中位79,386、p10 **59,884.8**、max8192、2048/4096 到达率 **100/100%**、平均4,256.72步、每步均值9.21ms/p95 21.135ms（4线程）/单线程小样本p95约15ms。**路由：beginner/normal=Adversarial d1；standard=exact d5；strong/expert=exact d6**；exact bench max depth7。**仍未达**：hard 25万目标（保留 TDL3p；4p/缓存/自适应/混合重排/选择性深搜均失败或过慢）；400k SHOULD（1000 局确认均分 386,174.448 <400k；4-ply 标准 5 局超10分钟终止）。失败/已撤销候选与取舍见 `docs/AI_TUNING.md`。
- **已知文档冲突/陷阱**：旧 README/AGENTS 对难度的描述互相矛盾；旧 `engine/src/core/game.h:36-39` 的 `kFourSpawnNormal=150`（15%）；旧 hard 的权重常量与注释有漂移。新项目的 normal 必须是原版 90% 2 / 10% 4。
- **当前功能**：C++ core（四规则、固定种子 Game/undo、hell 确定性 spawner hook、走子动画轨迹 `MoveTileTrace`）+ TDL/Policy/Adversarial/HellExact AI + `ai2048-cli bench` + `ai2048-host` + 用户原版 UI 接入新 C++ host（默认旧 UI 困难+最强；桌面快捷方式 **AI-2048-2**，同旧图标）。**桌面路由**：标准 TDL 2/3/4p（原样）；easy TDL 1/2p，hard TDL 1p/2p/3p（最强 3p），有 `--weights` 时；无权重回退第一方强 Policy。hell：beginner/normal=Adversarial minimax d1（强评估+得分项），standard=HellExactAdvisor d5，strong/expert=HellExactAdvisor d6（真实确定性 `AdversarialSpawner` 深搜）；生成规则不动。Android `android/`：系统 Activity+WebView 本地资产 + `NativeBridge.send` + shared `GameSession::HandleBlocking`；debug APK 可构建，三 ABI，无 INTERNET 权限，资源同步清单 + KIT check；标准 TDL 权重未打包（明确 `ai_unavailable`），easy/hard 在 Android 无权重时回退第一方强 Policy，hell 独立 AI 可用。**Android 尚未在真机/模拟器运行**（adb 空，无 emulator/system image）；AC-007 运行期/对拍未关。**用户要求先调桌面 AI，Android 暂停**。

## 3. Technology Stack（已批准，S1-R）

- **语言/标准**：C++20（`-std=c++20`，不用编译器扩展）。
- **编译器**：MinGW-w64 g++ **13.1.0**（x86_64-posix-seh）。
- **构建**：CMake **3.31.6**（`CMakePresets.json`）+ Ninja **1.12.1**。
- **格式/静态分析**：clang-format / clang-tidy **19.1.0**（`D:\Codex Tools\LLVM\bin\`；不在 PATH）。
- **测试**：GoogleTest **v1.17.0** + CTest。
- **AI 主线**：TDL2048+（MIT，锁 commit `a99f620…`）预训练 `4x6patt.w` + tile-downgrading Expectimax；先 2-ply→4-ply，5/6-ply 由实测决定。
- **难度与对抗 AI**：normal `std-v1`（90/10 均匀）；easy `easy-v1`（5% 出 4、均匀）；hard `hard-mix-v1`（H2：45% 贴最高可贴方块+30% 堵行列+25% 均匀，p4=20%）；hell `hell-v1`（初始两格标准随机，之后确定性最坏落点+最坏数值）用独立 `AdversarialAdvisor`（minimax，非 TDL/expectimax）。
- **AI 探针（可选、非阻塞，REQ-008/AC-008）**：2048EndgameTablebase Standalone（GPL-3.0），只在缓存隔离验证，不把其代码放入正式源码；结果不影响 TDL 主线验收。
- **UI/Android**：均在范围内、保留并升级；最终栈由 S3 `ADR-002-architecture.md` 定（旧实现为原生 HTML/CSS/JS + Android WebView/JNI，仅作候选/只读参考）。
- **依赖政策**：MIT/宽松优先；每个第三方记 URL、commit/tag、许可证、SHA256、改动；无许可证的代码不用；GPL 入正式项目须用户再次批准；大权重不入 Git。
- **完整依据**：[TECH_RESEARCH.md](docs/TECH_RESEARCH.md)、[CODING_STANDARDS.md](docs/CODING_STANDARDS.md)、[ADR-001](docs/ADR/ADR-001-technology-stack.md)。

## 4. Directories

现在已有 `docs/`、根 `AGENTS.md`、KIT 配置/脚本、`src/kit/`、`tests/kit/` 与 `build/`（已忽略）；以下带「计划」的是产品模块目录，尚未创建：

- `docs/`：研究/规范/计划/后续需求架构测试等；已有：本计划、[TECH_RESEARCH.md](docs/TECH_RESEARCH.md)、[CODING_STANDARDS.md](docs/CODING_STANDARDS.md)、[ADR-001](docs/ADR/ADR-001-technology-stack.md)。
- `src/core/`（已有）：4×4 规则、16×uint8 指数棋盘、PRNG、计分/终局、SpawnPolicy、Game/undo；不依赖 AI/UI/网络/线程。
- `src/ai/`（已有）：`MoveAdvisor`、TDL2048+ 桥接/适配、共享评估、one-ply baseline、PolicyExpectimaxAdvisor、`AdversarialSpawner`/`AdversarialAdvisor`、greedy 基线；只依赖 core 公开接口。
- `src/bench/`、`src/cli/`（已有）：固定种子跑批、统计/配对 CI、计时、JSON 报告、`ai2048-cli`。
- `src/protocol/`、`src/host/`（已有）：JSON 请求/snapshot 协议；本地 HTTP/WS host、共享 `Session`、异步 AI worker、错误映射。
- `tests/`（已有）：GTest 单测、慢速参考对拍、固定种子回归、动画轨迹、强评估、HellExact、bench/policy/hell/protocol/session 测试共 59 个 CTest。
- `third_party/tdl2048/`（已有）：锁定 MIT 上游源码/许可；不按第一方风格改写；GTest 只在构建 `_deps` 中。
- `web/`（已有）：用户原版页面（布局、渲染/动画、输入、音效、庆祝烟花保持），经 `transport.js` 接新 host（桌面 WS / Android 原生桥同协议）；无 JS 规则回退。
- `android/`（已有）：系统 Activity+WebView 本地资产、`NativeBridge.java`、`jni_bridge.cpp`、Gradle wrapper、资源同步生成目录；APK 可构建，真机/模拟器运行待补。
- `benchmarks/`（已有 seeds-v1-100/1000）、`scripts/`（已有门禁脚本与 `web-smoke.ps1`）、`tools/`（启动器/快捷方式脚本）、`assets/icon/`（用户原图标）、`docs/ADR/`（已有 ADR-001/002）。
- **禁止写入**：旧仓库 `E:\DeepSeekProjects\AI-2048` 整棵树；任何未批准的 GPL/无许可证源码进入正式 `src/`；把缓存/权重/大表提交进 Git。

### 测试/缓存与工具位置

- 项目缓存：`E:\DeepSeekProjects\_tmp\AI-2048-2\`（当前研究快照在 `research\`；仅本目录/本项目使用）。
- 工具：`D:\Codex Tools`（CMake、Ninja、LLVM/clang 19.1.0、MinGW 等已装；不覆盖、不升级、不新建全局工具）。
- 不使用 `_tmp` 根、其它项目缓存、源码目录或 C 盘放缓存；不把缓存提交 Git。

## 5. Commands

**KIT 已真实落盘并在 2026-12-27 通过**（Debug+Release 构建、当前 `ctest` **59/59**、68 个首方文件 clang-format/clang-tidy、4 个负例自测全 PASS；退出码 0；日志 `kit-check-hell-d6.log`）。以下为已验证命令（在项目根执行）：

```text
Full KIT gate:    & '.\scripts\kit-check.ps1' -Config both
Configure:        & 'D:\Codex Tools\CMake\cmake-3.31.6-windows-x86_64\bin\cmake.exe' --preset windows-release
Build:            & 'D:\Codex Tools\CMake\cmake-3.31.6-windows-x86_64\bin\cmake.exe' --build --preset windows-release
Full test:        & 'D:\Codex Tools\CMake\cmake-3.31.6-windows-x86_64\bin\ctest.exe' --preset windows-release --no-tests=error
Targeted test:    & 'D:\Codex Tools\CMake\cmake-3.31.6-windows-x86_64\bin\ctest.exe' --preset windows-release -R <regex> --no-tests=error
Format/check:     & 'D:\Codex Tools\LLVM\bin\clang-format.exe' --dry-run --Werror --style=file <first-party file>
Static analysis:  & 'D:\Codex Tools\LLVM\bin\clang-tidy.exe' -p build\windows-release --quiet --extra-arg-before=--driver-mode=g++ --extra-arg-before=--target=x86_64-w64-mingw32 <file>
CLI version:      & '.\build\windows-release\ai2048-cli.exe' version
Bench baseline:   & '.\build\windows-release\ai2048-cli.exe' bench --ai baseline --seeds '.\benchmarks\seeds-v1-100.txt' --out 'E:\DeepSeekProjects\_tmp\AI-2048-2\bench-output\baseline.json'
Bench TDL paired: & '.\build\windows-release\ai2048-cli.exe' bench --ai tdl --weights 'E:\DeepSeekProjects\_tmp\AI-2048-2\downloads\4x6patt.w' --seeds '.\benchmarks\seeds-v1-100.txt' --out 'E:\DeepSeekProjects\_tmp\AI-2048-2\evidence\tdl-vs-baseline-100.json' --paired-baseline
Bench policy easy: & '.\build\windows-release\ai2048-cli.exe' bench --ai policy --ruleset easy-v1 --depth 1 --seeds '.\benchmarks\seeds-v1-100.txt' --out 'E:\DeepSeekProjects\_tmp\AI-2048-2\evidence\policy-easy-v1-d1-100.json'
Bench policy hard: & '.\build\windows-release\ai2048-cli.exe' bench --ai policy --ruleset hard-mix-v1 --depth 2 --seeds '.\benchmarks\seeds-v1-100.txt' --out 'E:\DeepSeekProjects\_tmp\AI-2048-2\evidence\policy-hard-mix-v1-d2-100.json'
Bench hell paired: & '.\build\windows-release\ai2048-cli.exe' bench --ai adversarial --ruleset hell-v1 --depth 2 --paired-greedy --seeds '.\benchmarks\seeds-v1-100.txt' --out 'E:\DeepSeekProjects\_tmp\AI-2048-2\evidence\hell-adversarial-d2-greedy-100.json'
Web host:         & '.\build\windows-release\ai2048-host.exe' --port 47800 --web-root '.\web' --weights 'E:\DeepSeekProjects\_tmp\AI-2048-2\downloads\4x6patt.w'
Web E2E smoke:    (host 运行时) & '.\scripts\web-smoke.ps1' -Port 47800
Launcher:         & '.\start-ai2048-2.bat'   （桌面快捷方式 AI-2048-2；同一 ai2048.ico）
Android sync:     & '.\scripts\sync-web-assets.ps1'   （-Check 只校验；KIT gate 已包含）
Android APK:      & '.\scripts\android-build.ps1'       （offline debug；产物 android\app\build\outputs\apk\debug\app-debug.apk）
Package/deliver:  (S6 定)
基准：            above `ai2048-cli bench`; reports to a new path per run (atomic replace)
TDL weight smoke: & '.\build\windows-release\ai2048_tdl_weight_smoke.exe' 'E:\DeepSeekProjects\_tmp\AI-2048-2\downloads\4x6patt.w' 2 20
```

> 权重冒烟不在 CTest（805MB 权重只在缓存，不进仓库）；KIT 只负责编译/静态检查它。2-ply 冒烟实测日志：`evidence\tdl-smoke-2p-100games.log`；`tdl-smoke-4p-5games.log` 是被终止的 4-ply 性能探针，不是可用成绩。

> KIT 说明：clang-tidy 19.1.0 是 MSVC 构建；需 `--extra-arg-before=--driver-mode=g++ --extra-arg-before=--target=x86_64-w64-mingw32` 才能解析 MinGW GCC 13.1.0 的 compile_commands。GTest v1.17.0 由 CMake FetchContent 从官方 tag 下载并校验 SHA256 `40d4ec942217dcc84a9ebe2a68584ada7d4a33a8ee958755763278ea1c5e18ff`。负例文件在 `tests/kit/negative/`，不得加入正常构建；门禁自测必须保持“它们全部被拒绝”。

> 工具绝对路径见 `CODING_STANDARDS.md` §1/§3。命令必须放进 `CMakePresets.json` 或 `scripts/`，不靠临时 PATH 拼凑。

## 6. Architecture Invariants

- **单一规则源**：core 是唯一 4×4 规则/移动/生成/计分实现；AI、benchmark、Web、Android/JNI 全部调用它，绝不复制第二套走子/生成逻辑。
- **规则口径**：normal=`std-v1` 原版标准 2048（90/10 均匀）；easy=`easy-v1`（5% 出 4、均匀）；hard=`hard-mix-v1`（H2 三意图混合）；hell=`hell-v1`（初始标准随机，之后确定性最坏落点+最坏数值）；四档独立 ruleset id，不与 normal/公开成绩混。详见 `docs/REQUIREMENTS.md` §3.1/§3.3。
- **人类撤销/AI 边界**：人类在所有模式（含 hell）始终可用撤销；AI/自动演示/搜索/基准绝不调用 undo；标准对外基准的「无 undo」仅是评测协议，不是 UI 禁用。
- **AI 世界模型一致**：chance 节点必须使用当前 ruleset 的真实位置/数值分布；标准训练的 AI 用于 hard 必须标记跨分布；不得用标准表/权重假装 hard 最优。
- **边界显式**：棋盘位宽/最大指数等边界有命名常量与检测，禁止静默 clamp/截断；返回值携带失败/溢出信息。
- **确定性**：无效移动不消耗 PRNG；同种子、同 ruleset、同配置逐局一致；线程/并行不得改变逐局结果；禁止规则/搜索使用墙钟、地址、未播种随机。
- **分层**：`core ← ai`，`core/ai ← bench/cli`；core 不依赖上层/UI/文件系统/网络/线程。
- **Web/Android 同源**：桌面与 Android 的规则/AI 结果同源；协议/JNI 只做参数翻译，不含第二套算法。
- **失败/取消/恢复**：测试/构建/基准失败时保留现场与日志；不破坏已有文档/旧数据；用户最高分/设置属于用户数据，升级须保留/迁移方案。
- **不可逆操作**：旧仓库只读；禁止未批准删除/覆盖/移动；工具不升级/不覆盖；大表/大权重需批准并只进缓存；不推送远程。

## 7. Project Red Lines

1. 旧仓库 `E:\DeepSeekProjects\AI-2048` **只读**；不复制整套旧代码/旧实验代码进入新项目；新仓库不关联旧仓库远程、不 push。
2. **KIT 先行**：S4 首个切片是真实工程护栏（`.clang-format`、`.clang-tidy`、`CMakePresets.json`、警告/测试/门禁脚本 + 反例验证）；**未落盘并实测前不写第一方产品代码**，不接受只写 Markdown 的“假门禁”。
3. **阶段门**：S2/S3 已批准；S4 进行中（KIT 已通过门禁）。后续按切片实现/验证；不自行把 Draft 改 Approved。用户可随时叫停（停/收工/先别动）。
4. **许可**：第一版仅 MIT TDL2048+；GPL（EGTB/macroxue）只可临时探针，入正式项目须用户再次批准；无许可证源码不得使用。
5. **不混口径**：旧 normal 的 15% 出 4 不是标准；新 normal 必须 90/10。标准/简单/困难分数、种子、ruleset 不混表；单局最高分不当平均分。
6. **不虚构**：不猜运行期行为；没跑过的检查写未运行；不删/弱化测试；修复先有红检；不伪造成绩/版本/许可。
7. **数据保护**：不提交缓存/权重/大表/私密信息；不删用户非空目录；不覆盖已有文件；大下载/大表先问预算。
8. **不造旧代码**：第一方代码必须过格式/静态分析/零告警/测试；例外必须具体、有理由和到期日；第三方隔离不当第一方风格样板。

## 8. Verification

- **小改动**：格式检查 + clang-tidy + 受影响目录构建（零告警）+ 定向单测；规则/契约改动加对应差分/固定种子回归。
- **大改动（跨模块/公共契约/核心流程/依赖/发布）**：全量 KIT 门禁 + 全部单测 + 全 65536 行差分 + 固定种子回归 + 标准基准（若影响 AI）+ UI/Android 回归（若影响对应端）。
- **红检**：bug 修复先写能失败的测试，修复后变绿；性能/难度改动用固定种子 A/B，而不是猜。
- **跳过/未运行**：必须写明命令、原因、影响与补跑计划；测试数 0/全跳过不算通过。
- **不得删/弱化**：规则全行差分、固定种子确定性、chance 模型/实际生成一致性、AI 输出合法性、撤销/存档/离线等能力测试。
- **证据**：成绩必须附 commit、ruleset、搜索配置、种子集版本/哈希、线程数、构建类型、均值/中位/分位、2048–65536 到达率、步数、每步延迟、峰值工作集。证据级别按 PROJECT_STANDARD（E1 静态≠运行期）。

## 9. Documentation Map

- 项目计划：[docs/PROJECT_PLAN.md](docs/PROJECT_PLAN.md)（Approved，v0.3.0）
- 详细实施长计划：[docs/IMPLEMENTATION_PLAN.md](docs/IMPLEMENTATION_PLAN.md)（S4 Active）
- Windows 网页运行/协议/验证：[docs/WEB_UI.md](docs/WEB_UI.md)
- 桌面 AI 调优记录/取舍/失败候选：[docs/AI_TUNING.md](docs/AI_TUNING.md)
- Android 构建/JNI/模拟桥接/未验证项：[docs/ANDROID.md](docs/ANDROID.md)
- 第三方/权重清单：[docs/THIRD_PARTY.md](docs/THIRD_PARTY.md)（S4 Active）
- 技术研究：[docs/TECH_RESEARCH.md](docs/TECH_RESEARCH.md)（Approved）
- 编码规范：[docs/CODING_STANDARDS.md](docs/CODING_STANDARDS.md)（Approved）
- ADR-001 技术栈：[docs/ADR/ADR-001-technology-stack.md](docs/ADR/ADR-001-technology-stack.md)（Approved）
- 正式需求：[docs/REQUIREMENTS.md](docs/REQUIREMENTS.md)（S3 Approved）
- 架构：[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)（S3 Approved）
- ADR-002 架构与难度状态生成：[docs/ADR/ADR-002-architecture.md](docs/ADR/ADR-002-architecture.md)（S3 Approved）
- S5 候选测试计划：[docs/TEST_PLAN.md](docs/TEST_PLAN.md)
- S5 候选证据台账：[docs/EVIDENCE_LEDGER.yaml](docs/EVIDENCE_LEDGER.yaml)（含 NOT_RUN/NOT_AVAILABLE；不是全部 PASS）
- 后续（S6）：`docs/HANDOFF.md`（未创建，待 M9/用户确认 S5）
- 旧项目只读历史：`E:\DeepSeekProjects\AI-2048\README.md`、`AGENTS.md`、`docs/brief.md`、`docs/lessons-learned.md`（只作历史，不能当新规则）

## 10. Delivery

- **Package/install path**：尚未有；S3 定 Windows 启动器/构建产物与 Android APK 布局，S6 验证。
- **Version rules**：应用版本、ruleset id、权重/表版本、种子集版本分开记录；任何规则改动提升 ruleset id 并重建种子/归档旧成绩。具体方案 S3。
- **Hashes/signing/SBOM**：权重/下载物登记 URL、commit、许可证、SHA256；发布物哈希与许可证清单在 S6；Android 签名方案待 S3。
- **Rollback**：本地 Git 历史 + 交付备份；旧仓库/HANDOFF 保留。未获授权不推送。
- **User data protection**：最高分、设置、存档、撤销记录等升级时保留/迁移，不静默清空；删除须用户明确批准。

## 11. Experience and Decisions

- 项目经验/事故记录位置：尚未建立（拟 `docs/incidents/`；S4 前不声称存在）。
- 旧项目 lessons 只读参考，不是本项目规则。出现新教训先记录 Incident，再按 PROJECT_STANDARD 经验晋升规则（用户确认后）。
- 本文件的变更：用户批准、改前备份、改后报告 diff；旧规则不静默删除，标 `superseded` 并链接替换。

## 12. Open Questions

- 见 [PROJECT_PLAN.md §11 Open Questions](docs/PROJECT_PLAN.md#11-open-questions) 与 [REQUIREMENTS.md §6 Open Questions](docs/REQUIREMENTS.md#6-open-questions)：验收数字/样本口径、Web 与 Android 顺序与设备、hell AI 调优、交互性能预算、APK/启动器交付范围。
- S3 已批准，S4 进行中；上述未决项按 S4 计划处理/实测冻结，需变更已批准范围时先经用户确认。
