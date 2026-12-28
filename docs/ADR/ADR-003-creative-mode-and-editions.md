---
id: AI2048-2-ADR-003
version: 0.1.0
status: Draft — implementation decision for CR-001; final acceptance pending
owner: klaraljy
stage: S4
last_verified: 2026-12-28
related: ../CHANGE_REQUEST_001_CREATIVE_MODES.md, ADR-002-architecture.md, ../ARCHITECTURE.md
---

# ADR-003：标准端/创造端边界与 Android 双版本

## 1. 背景

- 现有标准端由 C++20 固定 4×4 core、AI advisor 和 `GameSession` 提供规则/AI，Web 只负责
  显示与输入。
- 用户要求保留并冻结现有 4×4 AI，把后续开发转向玩法；新玩法不得依赖新 AI。
- `E:\AI\GPT\2048\13KB\8` 的 v8 提供了一套可运行的纯 JS、多棋盘/多规则、无走棋 AI 的
  玩法原型，包含编辑器与 BFS 关卡校验。
- 现有项目的 `AGENTS.md` 要求标准规则只由 core 实现、Web 不得复制规则回退；该不变量
  继续适用于标准端。创造端是用户明确要求的新规则域，不参与标准端的规则/AI 路径。

## 2. 决策

1. **标准端完全不动 AI 主体。** 保留 `src/core`、`src/ai`、`src/session` 的 4×4 规则和
   四档难度/现有 AI 路由。除为无 AI 构建做条件编译、增加能力查询及无关 bug 修复外，
   不为 5×5/6×6/特殊玩法改 C++ AI。
2. **创造端是独立的纯 JS 规则模块 + 独立桃色 UI。** 标准端仍只用 C++ 引擎；创造端不
   发 `ai_move`、不加载 TDL/Policy/Adversarial 决策器。它沿用当前 UI 的色板、字体、
   控件和交互习惯，但不强行套用固定 4×4 renderer。
3. **BFS 只作为关卡作者工具。** 自动生成 4×4 谜题、可解性校验、最短解/路线参考与星级
   属于离线校验；UI 必须用“校验/求解参考”而不是“AI 对弈”来命名。预算内未找到路线
   必须提示“未找到≠无解”。
4. **标准端和创造端各自拥有存储。** 标准端继续使用
   `ai2048.settings.v1`、`ai2048.game.v1`、`ai2048.best.v2.*` 等旧键；创造端使用独立的
   版本化键（具体键在实现时固定并记录）。升级不清旧键、不混排行榜。
5. **桌面端通过模式入口组合，不增加第二个 host。** 一个 `ai2048-host.exe` 同时服务两个
   静态页面/资源；一个启动器、一个快捷方式、一个端口。根页面默认标准端，顶部模式导航
   切换；Android AI 大包按能力标志隐藏创造入口。
6. **Android 使用两个 Gradle 产品风味，共享源码但真实裁剪能力：**
   - `ai`：现有包名 `com.ai2048.workbench`，开启 AI，使用 TDL 量化权重；继续作为 AI 标准端。
   - `noai`：独立包名/应用名/图标，关闭 AI 原生构建；包含去掉 AI 的标准 4×4 玩法和创造端；
     不打包 TDL/量化权重。两包可并存，数据互不覆盖。
   - 能力通过 `NativeBridge.getEdition()`/构建常量暴露给前端；UI 不只靠“隐藏按钮”假装无 AI。
7. **无 AI 构建保留 hell 规则必需的生成器。** `AdversarialSpawner` 与它使用的局面评估是
   hell-v1 的**生成规则**，不是走棋建议；`ai` 库拆成规则必需段和决策段，后者在 noai 中
   不编译/不链接。`GameSession` 在无 AI 构建中拒绝 `ai_move` 并返回 `ai_unavailable`。
8. **原参考文件只读。** 不把 v8 的 13KB HTML 直接作为标准端页面或 iframe；它只作为规则
   算法/玩法清单参考。需要移植的代码按项目模块重写并纳入 Node 测试。

## 3. 被否决的方案

| 方案 | 否决原因 |
|---|---|
| 把当前 C++ core 泛化到 3/4/5/6 并继续用 4×4 AI 服务新玩法 | 直接违反“AI 只负责 4×4”；会牵动高风险 core/AI 回归，且用户已冻结 AI 开发 |
| 把 v8 HTML 原样 iframe 嵌入桌面/Android | 不符合“用当前桃色 UI 重做”；两套 UI/输入/存档难统一；13KB 原型为单文件竞技取舍，不是本项目工程边界 |
| 只隐藏 AI 按钮但仍保留 TDL/量化权重和决策器在无 AI 包 | 不满足无 AI 小包；体积和“无 AI 算法”目标都落空 |
| 为 Android 单独复制一套 Web 文件/规则 | 违反 Web/Android 同源资产规则，容易漂移；应采用构建变体 + 运行时能力 |
| 用 Electron/Tauri 重新包桌面/Android | 不解决玩法问题，增加依赖和体积；桌面现有隐藏 host+默认浏览器已满足用户的桌面启动要求 |

## 4. 影响

- 标准端仍由 C++ 规则单一来源，现有 60 CTest、AI 路由、存档键与用户数据保持。
- 创造端引擎需独立测试：棋盘/合并/生成/特殊块/目标/有限搜索/存读档，测试不得调用
  标准端的 AI 测试或把 JS 规则混入标准端。
- Web/Android 资产继续同源；`web/` 新增创造端静态资源，Android 两个 flavor 都能读取，
  但 AI 大包不显示创造入口。
- 无 AI APK 可能仍含 hell 规则的 spawner/evaluation 代码；这是规则必需，不是走棋 AI。
  项目文档和 APK 检查必须把两者说清楚。
- 阶段 1 的改动面较大：Web 新模块/UI、Android CMake/Gradle/Java、测试与构建脚本。每个
  边界单独提交，阶段结束做全量 KIT 和真实运行回归。

## 5. 后续

- 阶段 2/3 的玩法只会增加创造端配置/UI/存储，不会为这些规则新增 C++ AI。
- 若未来需要 7×7/8×8、额外特殊块或自定义合并规则，按 CR 新增条目重新评审，不自动
  扩展本 ADR 范围。
- 用户最终确认后，才把本 ADR 与 CR-001 的状态改为正式 Approved；当前不得自批准。

## 6. 截至阶段 1 的落地核对（2026-12-28）

- 标准端：`AI2048_ENABLE_AI` 默认开启，标准桌面/Android AI 大包行为保持；CMake/Gradle
  `noai` 变体真正关闭 TDL bridge 与走棋决策库，`GameSession` 的 AI 入口返回
  `ai_unavailable`；hell 规则必需的 `AdversarialSpawner`/评估仍保留。两 flavor 包名
  与数据目录隔离，可并存。
- 创造端：独立 `creative-engine.js`/`creative-solver.js`/`creative-storage.js` 与
  `creative-main.js`/`creative.html`/`creative.css`；标准端与桌面只新增模式导航和
  `capabilities.js`，不把 JS 规则接回标准端。
- 桌面：同目录单 host 服务 `index.html` 与 `creative.html`；新交付候选为
  `v 0.2.0\desktop`，旧 `v 0.1.1` 原样保留。实际启动器二进制与既有 EVID-049 相同。
- Android：v0.3.0 最终 AI 大包与无 AI 小包均完成构建、APK 资产/权限/符号检查、Android 14
  API34 模拟器安装启动与核心交互；另在 Android 11 API30（WebView 83）完成两包启动、
  能力与标准/创造走子语义验证，但旧 WebView 不支持 `aspect-ratio`，视觉布局不完整；
  尚无 Android 8/API24、真机/ARM 运行证据。
- 边界：阶段 1 完成 CR 的 v8 玩法基线、生成实验室和编辑器/关卡工具；阶段 2/3 候选
  实现补上分数/合并/限时/无尽/禅意/生存目标与回合、配方码/模板/导入严格校验、
  分模式统计与 21 条成就（`b469a56`）。用户验收未签署；新桌面 launcher 点击/托盘
  因用户 v0.2.0 实例运行未重跑；API30 仅运行语义；真机/ARM 未测。本 ADR 的状态不因
  实现完成而自动 Approved。
