# AI-2048

> 原 `klaraljy/AI-2048` 项目的升级版。旧版 v0.1.1 的代码、README 与 CHANGELOG 保留在
> Git 历史中（例如提交 `575797a`），这里的 `main` 是 AI-2048-2 升级线。

2048 的 C++20 AI 实验工作台，同时提供保留原版视觉设计的 Windows 桌面页和 Android
离线应用。项目关心的是**可复现的算法改进**：固定种子集、固定规则集、可比较的指标和
可重复的工程门禁，而不是只展示某一局的最高分。

## 我的最高分

> 玩家实机记录截图，仅用于展示成绩与界面；算法强弱仍以固定种子基准和证据台账为准。

<table>
  <tr>
    <td align="center">
      <img src="docs/images/high-score-easy-526044.jpg" width="400" alt="简单模式历史最高分 526,044 的实机截图"><br>
      <sub>我的最高分：<strong>526,044</strong>（截图当前难度：简单）</sub>
    </td>
    <td align="center">
      <img src="docs/images/high-score-hell-155640.jpg" width="400" alt="地狱模式历史最高分 155,640 的实机截图"><br>
      <sub>地狱模式最高：<strong>155,640</strong></sub>
    </td>
  </tr>
</table>

## 界面预览

<table>
  <tr>
    <td align="center">
      <img src="docs/images/desktop-ui.png" width="600" alt="Windows 桌面端：桃色背景、分数框和自定义下拉菜单"><br>
      <sub>Windows 桌面端（真实鼠标展开难度菜单）</sub>
    </td>
    <td align="center">
      <img src="docs/images/android-ui.png" width="260" alt="Android 端：WebView 中的同一套界面与下拉菜单"><br>
      <sub>Android API 35 模拟器（真实触摸展开）</sub>
    </td>
  </tr>
</table>

## 当前版本

> **2026-12-28 新方向：CR-001 阶段 1–3 实现候选（待用户分阶段验收）**。标准端冻结在现有 4×4 + AI；
> 新增独立桃色 UI 的“创造工坊”，基线为 v8 全部玩法，并加入 2/4/8/16 生成权重、
> 均衡牌库、3/4/5/6 棋盘、编辑器/关卡码/4×4 BFS 谜题生成与星级；阶段 2/3 又加入
> 分数/合并/限时/无尽/禅意/生存目标与回合、配方码/模板/严格导入、分模式统计与成就。
> 创造端不调用、不打包任何走棋 AI。Windows 同一包包含两端；Android 保留 AI 大包，新增可并存的
> 无 AI 小包。完整需求和阶段边界记录在
> [docs/CHANGE_REQUEST_001_CREATIVE_MODES.md](docs/CHANGE_REQUEST_001_CREATIVE_MODES.md)
> 与 [docs/ADR/ADR-003-creative-mode-and-editions.md](docs/ADR/ADR-003-creative-mode-and-editions.md)，
> 当前为 Draft，仍待用户分阶段验收；阶段结果与限制见 CR-001 第 10 节。

- **标准端核心与规则**：`src/core` 仍是唯一 4×4 移动、合并、计分、随机生成和 hell 对抗
  生成实现；Windows host、CLI、基准、协议和 Android AI 包共用同一套 C++ 代码。创造
  工坊是独立的纯 JS 规则域（`web/js/creative-*.js`），不回接标准端，也不改 4×4 AI。
- **AI**：标准档使用 TDL2048+（桌面加载完整权重；Android AI 包加载 8-bit 分块量化后的
  4x6patt 权重）；easy/hard 有 TDL 权重时按档位复用 TDL 搜索。只有权重加载失败（或
  桌面未传权重）时，标准/easy/hard 才回退第一方 PolicyExpectimax（标准/简单 1/2 层，
  困难最强 3 层），功能可用但棋力弱于 TDL；hell 使用第一方 AdversarialAdvisor /
  HellExactAdvisor，对真实确定性 `AdversarialSpawner` 深搜。AI 调优结果、失败候选和
  当前路由见 [docs/AI_TUNING.md](docs/AI_TUNING.md)。**本轮未训练/升级 AI**。
- **地狱“最高分固定 155640”不是种子 bug**：每次新局 seed 都不同（桌面与 Android 各
  连续 12 局均为 12 个不同 seed），见 [docs/ANDROID.md](docs/ANDROID.md)；最高分是
  localStorage 按难度保存的历史最高，不会每局重置。HellExact d6 的分数高度集中，
  100 个基准种子中 36 局恰好是 155,640（最高簇 155,644），所以两端用同一 C++ AI
  时很容易都长期停在 155,640。详见 [docs/AI_TUNING.md](docs/AI_TUNING.md)。
- **网页端/双模式**：标准页保留用户原版 UI 的桃色背景、字体、方块动画、烟花和音效；
  顶部新增“4×4 / 创造工坊”模式导航，由 `web/js/capabilities.js` 按桌面/Android
  flavor 显示。创造页复用桃色色板，提供经典、每日、障碍、斐波那契、双倍、旋转、
  限步、万能、冰冻、自制等 v8 模式，以及限时、无尽、禅意、生存；目标可选合成、
  分数、合并次数、存活步数或不设目标。还有生成实验室、编辑器、收藏、关卡码、
  BFS 谜题生成/最短解/星级、10 个配方模板/配方码/收藏、按模式统计和 21 条成就；
  **没有 AI 按钮、提示或自动演示**。桌面与 Android 创造页共用同一
  份纯 JS 资产。
- **标准端记忆与续玩**：难度/强度/速度保存在 `ai2048.settings.v1`；当前对局只保存种子、
  难度和有效移动序列到 `ai2048.game.v1`，由 C++ `GameSession` 重放。创造端使用独立的
  `ai2048.creative.settings.v1`、`game.v1`、`levels.v1`、`records.v1`、`recipes.v1` 键，保存设置、
  当前局、撤销历史、队列/牌库/随机状态和编辑器状态；刷新/隐藏会保存，坏档安全回退，
  不改写标准端旧键。
- **Android AI 大包**：`com.ai2048.workbench`，标签“AI-2048-2”，标准/四档难度/现有 AI
  与后台自动演示保持；按用户要求不显示创造入口（Web 资产随共享包存在，但不可从 UI
  进入）。系统 Activity + 本地资产 WebView + JNI，共用 `GameSession`，无 INTERNET。
  83.9 MB 的 8-bit 分块量化 TDL 资产（APK 约 67 MB），标准/简单/困难走 TDL，首次加载
  约 0.8–1.1 秒，内存约 268 MB。Android Debug 也用 `-O2` 编译第一方引擎与 TDL bridge。
- **Android 无 AI 小包**：`com.ai2048.workbench.noai`，标签“AI-2048-2 玩法版”，独立
  青绿色图标，可与 AI 包并存。包含当前 4×4 标准玩法（四档难度仍在、手动/撤销/分数/
  存档保留）+ 创造工坊；隐藏 AI 控件，原生层 `AI2048_ENABLE_AI=OFF`，不打包 TDL/量化
  权重、不链接走棋决策库；仅保留 hell 规则必需的 spawner/评估，AI 请求返回
  `ai_unavailable`。移除后台服务的通知/前台服务/唤醒权限和 AutoRunService。
- **Windows 桌面启动**：`AI-2048-2.exe` 是 Win32 GUI 启动器，不显示命令行窗口；隐藏
  启动 `ai2048-host.exe`，等待本机端口后用默认浏览器打开游戏，并留在托盘提供“打开/退出”。
  最新候选包位于 `E:\MyGithubProjects\AI-2048\v 0.3.0\desktop`，含完整 805 MB 权重、旧标准
  页与创造页；桌面快捷方式已指向新包。**用户 v0.2.0 托盘实例仍在运行**，启动器为全局
  单实例，请先从旧托盘退出后再双击新快捷方式；旧包完整保留可回滚。
- **工程门禁**：`scripts/kit-check.ps1 -Config both` 同时检查 C++ 格式/静态分析/构建/
  CTest，以及前端 JS 语法、Node 单测、语法负例和 Android Web 资产同步。当前 69 个首方
  文件、Debug/Release 各 60/60 CTest、14 个浏览器脚本、9 个前端测试文件、20 个 Android
  Web 资产。

## 验证与证据

- 当前本地 KIT（CR-001 阶段 1–3 最终候选代码 `b469a56`）：Debug/Release 各 **60/60 CTest**，69 个
  首方文件通过 clang-format，首方 C++ clang-tidy 通过（Win32 启动器只跳过 tidy），
  4 个 C++/CTest 负例、14 个浏览器 JS 语法、1 个 JS 语法负例、9 个前端 Node 测试文件
  通过；Android Web 资产 20 个同步一致。日志
  `evidence/kit-check-creative-phase3-final.log`（当前证据在项目缓存 `_tmp/AI-2048-2/evidence`）。
- 创造工坊专项：`creative-engine.test.mjs` 121 项、`creative-storage.test.mjs` 34 项、
  `creative-structure.test.mjs` 121 项、`capabilities.test.mjs` 9 项、扩展后的
  `android-shell.test.mjs` 24 项检查全部通过；Chrome 真实页面跑通模式切换、编辑/收藏/
  关卡码、BFS 谜题生成、2/4/8/16 权重/均衡牌库/预告、刷新恢复和 412/360 px 手机宽度；
  也跑通新目标、限时计时/隐藏暂停/达标暂停/继续/超时、生存压力、禅意自动清盘、配方码
  模板/保存/导入/坏码拒绝、分模式记录与成就、清空记录。
  日志 `evidence/phase3-*.log`、`stage2-*.log`、`stage3-*.log`。
- **Android v0.3.0 最终候选**（API34 x86_64 完整 UI + API30 WebView 83 运行语义，旧数据 seed 12345 保留）：
  - AI 大包 **67,132,646 B / SHA256 `847542458dc960bd002bfc7917505bf60e8cbe3c382487e2e81df06544624cda`**：
    1 个权重、20 个 Web 资产；`getEdition=standard-ai`、模式导航隐藏、AI 控件显示，
    API34 native AI 一步实际走子，旧 seed 保留。
  - 无 AI 小包 **1,440,567 B / SHA256 `c2c74bed4dfa15c95c06a1c1d4ebf75e0fb62f730e411d946d6f9a1f65886bc6`**：
    0 权重、20 个 Web 资产、0 敏感权限；`getEdition=creative-noai`、无 AI 控件、四档
    难度仍在。API34 创造页有 6 个操作/14 模式/10 配方模板/21 成就，限时计时实际推进；
    API30 上同样的新模式/计时/配方模板/记录界面可运行，无 JS 错误，但旧 WebView 不支持
    `aspect-ratio`，棋盘容器仍只有 24 px 高（既有布局限制）。两包包名不同、可同时安装；
    noAI 的 `libai2048_jni.so` 无 TDL/Policy/Adversarial 决策符号，仅保留规则必需
    spawner/评估和 `ai_unavailable` stub。
  交付副本在 `v 0.3.0\AI-2048-2-ai-debug.apk` 与 `v 0.3.0\AI-2048-2-noai-play-debug.apk`，
  备份在 evidence；两包均为 v2 debug 签名、三 ABI、无 INTERNET。
- **Windows v0.3.0 候选**：`v 0.3.0\desktop` 共 875,036,700 B；快捷方式
  `AI-2048-2.lnk` 已指向新包。直接从新包启动 host + Chrome 验证标准页 TDL/websocket
  一步走子（seed 12345）和创造页新功能（6 操作/10 模板/限时计时/21 成就）；启动器
  `a308231e…` 与 host `791bd687…` 均与既有运行证据一致。因用户 v0.2.0 实例仍在运行，
  **新快捷方式点击/托盘切换尚未重跑**，需旧托盘退出后补验。
- Android TDL 量化权重历史基准：83,886,172 B 的 int8 block16 资产；标准/简单/困难
  100 局均分分别 **380,151 / 411,120 / 189,152**（桌面原权重 393k / 449k / 194k）。
  Android standard 2-ply seed 12345 整局 **333,968**，与桌面同打包资产逐局一致；本轮
  未改 AI 或量化资产。
- 标准端存档/后台历史验证：Node 存档单测 7 项、C++ `RestoreGameReplaysSeedAndMoveHistory` 通过；
  桌面 Chrome 刷新和 Android 14/11 `am force-stop` 后，设置、种子、分数和棋盘从最后
  存档恢复。Android 14/11 自动演示期间屏幕超时不会熄屏，Home 与息屏后分数继续增长；
  停止后前台服务消失。Android 11 的最终 APK 还验证了无启动崩溃和 logcat 无 FATAL。
- 历史 Windows 桌面包 `v 0.1.1\desktop`（874,846,198 B）曾完成启动器/托盘退出/单实例
  实测；新候选启动器二进制与其 SHA-256 相同，历史日志
  `evidence/desktop-package-final.log`、`desktop-launcher-final.log`。新包 host/页面/快捷
  方式目标验证日志为 `desktop-package-phase3-*.log`、`desktop-shortcut-phase3.log`、
  `desktop-package-phase1-*.log`、`desktop-shortcut-phase1.log`。
- 桌面/Android 交互由真实 Chrome 鼠标/键盘事件、真实 Android 模拟器 `adb input tap`
  和 WebView DevTools 验证；完整日志、测试截图与 APK 备份在项目缓存目录
  `E:\DeepSeekProjects\_tmp\AI-2048-2\evidence`（不入 Git）。README 的界面预览图在
  `docs/images/`。
- 测试清单与证据编号见 [docs/TEST_PLAN.md](docs/TEST_PLAN.md) 和
  [docs/EVIDENCE_LEDGER.yaml](docs/EVIDENCE_LEDGER.yaml)。
- **未完成/边界（必须随阶段 1–3 候选一起看）**：S4/S5 旧范围与 CR-001 均未获
  用户最终验收。阶段 1–3 的功能与候选验证已完成（详见 CR-001 第 10 节），但阶段
  验收仍待用户确认。Android 新 AI/noAI 包在
  API34 x86_64 模拟器完成完整 UI/交互；另在 API30（WebView 83）完成启动/能力/标准
  与创造走子的运行语义验证，但旧 WebView 不支持 `aspect-ratio`，棋盘容器仅 24 px 高、
  视觉布局不完整（历史已知旧 WebView CSS 限制，建议更新系统 WebView）。尚无 Android
  8/API24、arm64/armeabi 真机或实体手机证据。Windows 桌面仍是“托盘启动器 + 默认浏览器”，不是独立内嵌窗口；用户
  v0.2.0 托盘未退出时新快捷方式会先打开旧实例；标准端一个活动存档槽意味着新开一局
  会替换上一局。Android 后台自动演示依赖前台服务、通知权限与系统省电策略，force-stop
  后只恢复最后成功存档并暂停；标准 TDL 量化权重分数接近桌面但非逐局完全相等，
  APK 约 67 MB、内存约 268 MB，标准“最强”=4-ply、首步约 0.25–0.30 秒；1000 局
  400k SHOULD 与 hard 25 万目标仍未达成。不要把未运行过的检查写成通过。

## 目录

| 路径 | 内容 |
|---|---|
| `src/core/`、`src/ai/`、`src/session/` | 规则核心、AI、共享对局会话 |
| `src/host/`、`src/protocol/`、`src/cli/`、`src/bench/` | 本地 WebSocket/HTTP host、协议、CLI、固定种子基准 |
| `web/` | 标准 4×4 UI + 独立桃色创造工坊（纯 JS 无走棋 AI）；桌面/Android 共用，零依赖原生 HTML/CSS/JS |
| `android/` | WebView + JNI Android shell、Gradle `ai`/`noai` 双 flavor、同步后的 Web 资产与 noAI 资源 |
| `tests/` | 60 项 C++ 测试、9 个前端 Node 测试文件（含创造引擎/存储/结构/能力/Android 双 flavor）与 KIT 负例 |
| `scripts/` | KIT、前端检查、Web 资产同步、Android 构建、桌面交付打包 |
| `docs/` | 计划、架构、测试、AI 调优、Android/Web UI、证据账本 |
| `third_party/tdl2048/` | 锁定的 TDL2048+ MIT 上游代码与许可证；权重不入库 |

## 构建与运行

本机工具和缓存路径按项目约定固定（工具在 `D:\Codex Tools`，项目缓存/权重在
`E:\DeepSeekProjects\_tmp\AI-2048-2`），完整命令见 [AGENTS.md](AGENTS.md) 与
[docs/CODING_STANDARDS.md](docs/CODING_STANDARDS.md)。权重 `4x6patt.w` 和构建产物不入库。

```powershell
# 全量工程门禁（C++ + 前端 + Android 资产同步）
& '.\scripts\kit-check.ps1' -Config both

# Windows 桌面（推荐）：双击交付包中的 AI-2048-2.exe
# 阶段 1–3 候选：E:\MyGithubProjects\AI-2048\v 0.3.0\desktop\AI-2048-2.exe
# 先退出仍在托盘的旧 v0.2.0 实例；启动器全局单实例
# 安装/更新快捷方式（指向带图标的 GUI exe）
& '.\tools\install-shortcut-ai2048-2.ps1' `
  -Launcher 'E:\MyGithubProjects\AI-2048\v 0.3.0\desktop\AI-2048-2.exe'

# 从源码构建交付包（可替换为 packed 权重）
& '.\scripts\desktop-package.ps1' -Output 'E:\MyGithubProjects\AI-2048\v 0.3.0\desktop' `
  -Weights 'E:\DeepSeekProjects\_tmp\AI-2048-2\downloads\4x6patt.w'

# 开发机直接启动 host + 默认浏览器（会打开命令行）
& '.\start-ai2048-2.bat'

# Android AI 大包 / 无 AI 小包（可分别或 -Flavor all）
& '.\scripts\android-build.ps1' -Flavor noai
& '.\scripts\android-build.ps1' -Flavor ai `
  -TdlWeights 'E:\DeepSeekProjects\_tmp\AI-2048-2\downloads\4x6patt-q8-b16.bin'
# 产物：android\app\build\outputs\apk\ai\debug\app-ai-debug.apk
#       android\app\build\outputs\apk\noai\debug\app-noai-debug.apk
```

Windows 页面设计、启动器和已知限制见 [docs/WEB_UI.md](docs/WEB_UI.md)；Android
构建、模拟器与未验证项见 [docs/ANDROID.md](docs/ANDROID.md)。

## 文档索引

- [PROJECT_PLAN.md](docs/PROJECT_PLAN.md)：目标、范围与里程碑
- [REQUIREMENTS.md](docs/REQUIREMENTS.md)：需求与验收标准
- [ARCHITECTURE.md](docs/ARCHITECTURE.md)：单一规则源与模块边界
- [IMPLEMENTATION_PLAN.md](docs/IMPLEMENTATION_PLAN.md)：当前阶段与各切片进度
- [TEST_PLAN.md](docs/TEST_PLAN.md)：测试案例与验收证据
- [EVIDENCE_LEDGER.yaml](docs/EVIDENCE_LEDGER.yaml)：证据状态台账
- [AI_TUNING.md](docs/AI_TUNING.md)：AI 调优记录与失败候选
- [WEB_UI.md](docs/WEB_UI.md)：旧版 UI 保留、交互修复与前端工程化
- [ANDROID.md](docs/ANDROID.md)：Android 构建、模拟器验证与限制
- [CHANGE_REQUEST_001_CREATIVE_MODES.md](docs/CHANGE_REQUEST_001_CREATIVE_MODES.md)：CR-001 标准端冻结/创造工坊/双 Android flavor 的需求与阶段记录（Draft）
- [ADR-003-creative-mode-and-editions.md](docs/ADR/ADR-003-creative-mode-and-editions.md)：创造端边界、双存储与双版本决策（Draft）
- [UPGRADE_REVIEW.md](docs/UPGRADE_REVIEW.md)：GPT 升级方案历史评审（已被 CR-001 新方向取代）
- [THIRD_PARTY.md](docs/THIRD_PARTY.md)：第三方代码/权重与许可证

## 许可证

本项目沿用原仓库的 **MIT License**，见 [LICENSE](LICENSE)。TDL2048+ 的独立许可证与
来源记录见 [third_party/tdl2048/](third_party/tdl2048/) 和
[docs/THIRD_PARTY.md](docs/THIRD_PARTY.md)。
