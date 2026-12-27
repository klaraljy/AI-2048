---
id: AI2048-2-TEST-PLAN
version: 0.1.0
status: Draft — S5 candidate, awaiting user approval; AI-tuning rows updated 2026-12-27
owner: klaraljy
stage: S5
last_verified: 2026-12-27
related: docs/REQUIREMENTS.md, docs/ARCHITECTURE.md, docs/IMPLEMENTATION_PLAN.md, docs/WEB_UI.md, docs/ANDROID.md
---

# Test Plan and Acceptance Record

## 1. Scope

- Functional requirements: REQ-001..REQ-007、REQ-009..REQ-011（REQ-008 是 COULD，单独记录）。
- Non-functional requirements: NFR-01..NFR-12 中已有证据的部分；离线/本地规则单一来源、
  确定性、资源/延迟、数据保护、文档可追。
- Out of scope: 未实现的 EGTB 表（REQ-008 可选）、未获得设备的 Android 运行期、
  1000 局/400k SHOULD 冲刺、5/6-ply TDL。
- Risks: Android 真机/模拟器不可得；TDL 4-ply 性能未达交互尝试；用户实机试玩未做；
  UI 断连需手工重开；旧 `ai2048.best` 未迁移到新规则记录键。

## 2. Environment

| Item | Value |
|---|---|
| OS/runtime | Windows 11 x64，Ryzen 5 5500U，15.34 GB RAM，CPU-only |
| Hardware/capacity | 本机；无 Android 真机/已安装 emulator/system image；`adb devices` 为空 |
| Dependencies/tools | CMake 3.31.6、Ninja 1.12.1、MinGW g++ 13.1.0、clang-format/tidy 19.1.0、GTest 1.17.0、Gradle 8.11.1/AGP 8.7.2/NDK 29、JDK 21、Chrome |
| Test data | `benchmarks/seeds-v1-100.txt` SHA256 `f051bfe9de43f9a3f14f458c04339db1efe5bf3ccd4044b94a45f365ef7258c2`；1000 seed 文件存在但未跑确认 |
| Real samples | 权重 `4x6patt.w`（缓存，805,306,497 B，SHA256 `aa5f89ecadb9ff6d5a78db0e3c608826f275089ca6d8fdb71243a195b1fa08f1`）；旧仓库 UI 只读；无 Android 样本设备 |
| Cleanup policy | 旧仓库只读；权重/日志/APK 备份留 `_tmp\AI-2048-2\evidence`；不推送远程 |

## 3. Layers

| Layer | Scope | Command/Method | Owner |
|---|---|---|---|
| Unit | core 规则/PRNG/棋盘/Game/undo、AI、bench、protocol、session、move trace | CTest（KIT gate 内的 54 项） | AI |
| Contract | protocol JSON、WebSocket、JNI `send/response`、`step` 动画轨迹、UI 传输 | Protocol/GameSession tests + `scripts/web-smoke.ps1` + CDP | AI |
| Integration | Windows host + 用户原版 UI + TDL/Policy/Adversarial | Chrome CDP + host HTTP/WS smoke | AI |
| End-to-end | 浏览器按键/撤销/AI/难度；Android APK | 真 Chrome CDP；Android 仅构建/静态/模拟桥接 | AI / 用户 |
| Real sample | 真实 TDL 权重、用户旧 UI 资产 | TDL 100 局基准 + 旧/新文件 hash 对比 | AI |
| Performance/security | 延迟/峰值内存/固定种子；loopback + 无 INTERNET 权限 | benchmark JSON；APK badging/permissions；静态审查 | AI |

## 4. Cases

| ID (TEST-###) | Requirement / Acceptance | Given | When | Then | Type | Result | Evidence (EVID-###) |
|---|---|---|---|---|---|---|---|
| TEST-001 | REQ-001 / AC-001 | 本机工具与干净工作树 | 运行 `scripts/kit-check.ps1 -Config both` | Debug/Release构建、54 CTest、format/tidy、4 个负例全过 | E2 | PASS | EVID-001 |
| TEST-002 | REQ-002 / AC-002 | 65536 行参考差分、RNG 黄金向量、Game/undo 重放、hell 确定性等 | CTest | 全过（54/54） | E2 | PASS | EVID-002 |
| TEST-003 | REQ-003 / AC-003 | 真实 `4x6patt.w`，std-v1，100 seeds，单线程 | TDL paired benchmark | 均分 393,240.56；配对差 388,250，95% CI [364,451.5,412,048.5]（正显著） | E3 | PASS（MUST）；SHOULD 1000 局/400k 未跑 | EVID-003 |
| TEST-004 | REQ-004 / AC-004 | 同上 | JSON 报告 + 统计/延迟/工作集元数据 | seed hash/commit/ruleset/thread、均值/中位/分位/到达率/延迟/RSS 均在报告；复跑 threads=2 逐局一致 | E3 | PASS（100 局确认范围） | EVID-004 |
| TEST-005 | REQ-005 / AC-005 | easy/hard 规则，seeds-v1-100 | Policy 100 局 d1/d2 + chance/reference tests | 生成权重/位置/数值枚举由 core 提供，非 TDL 0.9/0.1；报告均分 easy d1 5281.16、hard d1 4118.76、d2 10593/8603.32 | E2/E3 | PASS（自动化）；用户试玩待做 | EVID-005 |
| TEST-006 | REQ-006 / AC-006 | 旧 UI 文件（只读旧仓）与当前 web/ | hash 对比 + Chrome CDP | 7 个旧资产 hash 完全相同；旧 UI 键盘/撤销/难度/AI 全部 CDP PASS；无 JS 规则回退 | E3 | PASS（自动化）；用户实机试玩待做 | EVID-006 |
| TEST-007 | REQ-007 / AC-007 | Android 工程、Gradle wrapper、NDK | `scripts/android-build.ps1` | 离线构建成功；APK 2,098,437 B，v2 debug 签名，3 ABI，无 INTERNET，11 web 资产同步 | E3 | PASS（仅构建/静态） | EVID-007 |
| TEST-008 | REQ-007 / AC-007 | 模拟 `AI2048Native.send` 的 Chrome 页 | CDP 原生桥粘合 | native transport、hard Policy、undo、hell AI PASS；仅 JS 粘合不是设备运行 | E2 | PASS（模拟）；不代表 JNI 真机 | EVID-008 |
| TEST-009 | REQ-007 / AC-007 | 需要真机或模拟器 | `adb install/launch`、离线、触屏、JNI 与桌面同种子逐局 | 实际安装/启动/离线/触屏/对拍 | E4 | NOT_RUN：无设备、无 emulator/system image，dl.google.com 不可达 | EVID-009 |
| TEST-010 | REQ-007 / AC-007 | 同上 | Android vs Windows 同 seed 对局 | 同 ruleset/操作下同盘面/分数/终局 | E4 | NOT_RUN（依赖 TEST-009） | EVID-010 |
| TEST-011 | REQ-008 / AC-008（COULD） | 可选 EGTB | 隔离缓存探针 | 仅记录；不阻塞 | — | NOT_RUN（可选，未采购/未下载） | EVID-011 |
| TEST-012 | REQ-009 / AC-009 | S5 文档 | TEST_PLAN/ledger/证据索引 | TEST_PLAN 已建；HANDOFF 与最终交付待 M9 | E1 | PARTIAL | EVID-012 |
| TEST-013 | REQ-010 / AC-010 | hell 固定 seed，真实 GameSession | 研究/单元/基准 + CDP | 初始标准随机、候选枚举最小化、无额外 RNG、undo 恢复、UI hell 撤销、独立记录 key | E2/E3 | PASS（自动化）；用户试玩待做 | EVID-013 |
| TEST-014 | REQ-011 / AC-011 | hell 100 seeds，同一 spawner，单线程 | adversarial depth1/2 vs greedy | depth1 均分 1216.68 vs 866.84，差 349.84 CI [251.47,448.21]；depth2 2164.2 vs 866.84，差 1297.36 CI [1112.35,1482.37]；合法步/确定性测试通过 | E2/E3 | PASS（自动化） | EVID-014 |
| TEST-015 | REQ-003（SHOULD） | seeds-v1-1000 | TDL 1000 局确认 | 均分/到达率确认 | E3 | NOT_RUN（只跑了 100 局；1000 seed 文件尚未确认） | EVID-015 |
| TEST-016 | REQ-003（性能） | TDL 4-ply | 4-ply 5 局试跑 | 需在规定时间完成；早期试跑 >10 分钟被终止 | E3 | NOT_RUN（被终止，非成绩） | EVID-016 |
| TEST-017 | REQ-005（hard AI） | hard-mix-v1，TDL d4，seed 0 | 1 局探针 | 272,492，9,538 步，max 16384，每步 p95 38.57ms，局耗 120s；有提升迹象但太慢，未采用 | E3 | PROBE ONLY（不作为 100 局成绩） | EVID-017 |
| TEST-018 | REQ-011（hell AI） | 真实确定性 AdversarialSpawner，HellExactAdvisor d2–d5 | 20 局粗筛 | d2 8,624.6 / d3 21,278 / d4 55,542.6 / d5 79,676.8 | E3 | PASS（20 局） | EVID-018 |
| TEST-019 | REQ-011（hell AI） | HellExactAdvisor d5，100 seeds | 深搜确认 | 均分 82,486.84，中位77,988，max8192，2048/4096/8192=100/70/36%，p95 4.714ms | E3 | PASS（超过 30k/50k 阶段目标） | EVID-019 |

## 5. Failure / Cancellation / Recovery

| Scenario | Input | Expected | Actual | Evidence |
|---|---|---|---|---|
| 非法方向 | 满/无合法方向 | 状态、RNG、分数不变 | `Game::ApplyMove` 无状态变化；core 单测覆盖 | CTest |
| 缺权重 | 标准 AI 无 `4x6patt.w` | 明确 `ai_unavailable`，不回退 JS | `GameSessionTest.BlockingAiHandlesEveryRuleset...` 断言 | CTest |
| AI 取消/状态改变 | 新局/走子/撤销跨 AI 请求 | 旧结果 `stale_ai` 且不改盘面 | host `generation`/`state_seq` 设计；旧 UI `stateEpoch` 保护；无独立端到端取消自动化 | 部分未测（NOT_RUN） |
| 断连 | host 关闭或 WS 断开 | 显示错误，可重新打开页面 | 旧 UI `#notice` 显示错误；无自动重连，未自动化 | 部分未测（NOT_RUN） |
| 撤销 | 所有四 ruleset，含 hell | 恢复精确前态，按钮可用 | Game/GameSession + CDP hell undo PASS | EVID-013 |
| Android 设备缺失 | 无 adb 设备 | 如实记录，不伪报 | `adb devices` 空；无 emulator/system image | EVID-009 |

## 6. Real Samples / Skips

| Sample | Purpose | Available | Result | Skip Reason/Risk |
|---|---|---|---|---|
| TDL `4x6patt.w` | 真实标准 AI 基准 | 是（缓存） | PASS（100 seeds） | 权重未打包 Android；旧权重压缩下载曾中断 |
| 用户旧 UI 资产 | 设计/动画/音效保真 | 是（旧仓只读） | PASS（hash 对比 + CDP） | 无用户人工视觉验收 |
| Android APK | 离线运行 | 构建产物是 | 仅 E3 构建 | 没有真机/模拟器；E4 未验证 |
| EGTB Standalone | 可选上限探针 | 否 | NOT_RUN | COULD 非阻塞，未下载/未审批 |

## 7. Red Checks

| Fix | Fails When Removed? | Evidence |
|---|---|---|
| 自造 UI 覆盖用户设计 | 被用户指出后废弃；旧文件 hash 与 CDP 证明已恢复 | EVID-006 |
| JS 规则回退 | 已删 `game.js`/`rng.js` 与新前端 import；协议测试无 local fallback | EVID-006/007 |
| 动画轨迹错误 | 若删 `MoveTileTrace`，动画测试/新 C++ 轨迹重建失败 | CTest `MoveTraceTest`、EVID-001 |
| 旧 TDL 适配/概率污染 | `Tdl2048Advisor` 仅 std；easy/hard 用 core weights；hell 独立 | EVID-003/005/014 |

## 8. Acceptance

| Requirement | Result | Evidence Level | Residual Risk |
|---|---|---|---|
| REQ-001 / AC-001 | PASS | E2 | KIT 自测可被环境绕过；本地非受保护 CI |
| REQ-002 / AC-002 | PASS | E2 | 仍无大规模随机跨机复跑 |
| REQ-003 / AC-003 | PASS（MUST）；SHOULD NOT_RUN | E3 | 100 局均分 393k < SHOULD 400k；1000 局未跑；4-ply 性能未过 |
| REQ-004 / AC-004 | PASS（100 局） | E3 | 未做 1000 局；交互 AI p95 预算未重新冻结 |
| REQ-005 / AC-005 | PASS（自动化）；hard TDL 3p 194,382.08；hard 4p 单探针；用户试玩待做 | E3 | 用户实际 hand 体验未签收；hard 4p 未 100 局确认 |
| REQ-006 / AC-006 | PASS（自动化）；用户试玩待做 | E3 | 无用户实机视觉验收；断连不自动重连 |
| REQ-007 / AC-007 | PARTIAL（E3 构建） | E3 | 无设备/模拟器运行证据；JNI 真机对拍缺失；TDL 不在 APK |
| REQ-008 / AC-008 | NOT_RUN（COULD） | E0 | 可选，不阻塞 |
| REQ-009 / AC-009 | PARTIAL | E1 | HANDOFF/最终交付未完成（M9） |
| REQ-010 / AC-010 | PASS（自动化） | E2/E3 | 用户试玩待做 |
| REQ-011 / AC-011 | PASS（自动化）；hell exact d5 100 局 82,486.84（2048 到位率 100%）；指令算法从全候选 minimax 转为真实确定性生成器深搜，需用户试玩确认 | E3 | 用户试玩待做；与 S3 "minimax" 措辞的差异需在 S5 说明 |

## 9. Approval

| Role | Name | Date | Decision |
|---|---|---|---|
| Test | 待定 | — | S5 candidate; 未批准 |
| Designer | 待定 | — | 未批准 |
| Delivery | 待定 | — | 未批准 |

S5 举证已完成到本文件所列范围，但 **不自行批准 S5**：需要用户确认后进入 M9/S6。
