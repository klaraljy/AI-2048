---
id: AI2048-2-TEST-PLAN
version: 0.8.0
status: Draft — S5 candidate, awaiting user approval; settings/game resume, Android background auto-play, and desktop launcher rows updated 2026-12-28
owner: klaraljy
stage: S5
last_verified: 2026-12-28
related: docs/REQUIREMENTS.md, docs/ARCHITECTURE.md, docs/IMPLEMENTATION_PLAN.md, docs/WEB_UI.md, docs/ANDROID.md
---

# Test Plan and Acceptance Record

## 1. Scope

- Functional requirements: REQ-001..REQ-007、REQ-009..REQ-011（REQ-008 是 COULD，单独记录）。
- Non-functional requirements: NFR-01..NFR-12 中已有证据的部分；离线/本地规则单一来源、
  确定性、资源/延迟、数据保护、文档可追。
- Out of scope: 未实现的 EGTB 表（REQ-008 可选）、Android 真机 adb 日志采集（本轮用
  API 24/28/30/34/35 x86_64 模拟器）、1000 局/400k SHOULD 冲刺、5/6-ply TDL。
- Out of scope (this change): 第 4 点玩法升级（5×5/6×6、自定义生成/目标等）只做了
  GPT 方案评审，未实现；见 `docs/UPGRADE_REVIEW.md`。桌面仍用默认浏览器承载，不做
  内嵌 Electron/Tauri 窗口。
- Risks: 无 Android 真机；模拟器以 `-no-audio` 运行（可听声音未验证），旧系统自带
  WebView 66/83 的 CSS 排版不完整，完整 UI 只在 API 34/35 的 WebView 113/124 验证；
  Android 已打包 8-bit 分块量化 TDL 权重（83,886,172 B raw，APK 约 69 MB，首次加载
  约 0.8–1.1 秒，约 268 MB 内存）；标准/简单/困难走 TDL；标准“最强”=4-ply，在 API34
  模拟器首步约 0.25–0.30 秒，慢于 easy/hard。只有加载失败才回退 Policy（hard 最强
  恢复 d3）。API34 验证，arm64/armeabi 真机、内存压力、UI 自动速度未测；用户实机试玩
  未做；UI 断连需手工重开；旧 `ai2048.best` 未迁移到新规则记录键。本轮最终 APK 的
  API 30/34 记忆/后台运行已验证，但仍无真机日志；只有一个活动存档槽，force-stop 后
  只恢复最后成功存档且 AI 暂停，不承诺后台继续；Android 后台依赖前台服务、通知权限
  与系统省电策略。旧 WebView（API 30 WebView 83）只完成运行语义验证，视觉布局不完整。

## 2. Environment

| Item | Value |
|---|---|
| OS/runtime | Windows 11 x64，Ryzen 5 5500U，15.34 GB RAM，CPU-only |
| Hardware/capacity | 本机；无 Android 真机；Android Emulator 37.4.5 + x86_64 系统镜像 API 24/28/30/34/35；保留 AVD `ai2048_test`（API35）与 `ai2048_api34`（API34）在 `D:\Codex Tools\Android\avd`，临时 API24/28/30 AVD 测后清理 |
| Dependencies/tools | CMake 3.31.6、Ninja 1.12.1、MinGW g++ 13.1.0、clang-format/tidy 19.1.0、GTest 1.17.0、Gradle 8.11.1/AGP 8.7.2/NDK 29、JDK 21、Chrome、Android Emulator 37.4.5、WebView 124.0.6367.219、Node.js 24.13.0（前端语法/单测门禁） |
| Test data | `benchmarks/seeds-v1-100.txt` SHA256 `f051bfe9de43f9a3f14f458c04339db1efe5bf3ccd4044b94a45f365ef7258c2`；1000 seed 文件存在但未跑确认 |
| Real samples | 权重 `4x6patt.w`（缓存，805,306,497 B，SHA256 `aa5f89ecadb9ff6d5a78db0e3c608826f275089ca6d8fdb71243a195b1fa08f1`）；旧仓库 UI 只读；Android 样本为 AVD `ai2048_test`（x86_64 模拟器，无真机） |
| Cleanup policy | 旧本地仓库只读；权重/日志/APK 备份留 `_tmp\AI-2048-2\evidence`；源码与文档推送到原 `klaraljy/AI-2048` GitHub 仓库（不新建仓库、不强推历史） |

## 3. Layers

| Layer | Scope | Command/Method | Owner |
|---|---|---|---|
| Unit | core 规则/PRNG/棋盘/Game/undo、AI、bench、protocol、session、move trace、设置/对局恢复 | CTest（KIT gate 内的 60 项，含 `RestoreGameReplaysSeedAndMoveHistory`） | AI |
| Frontend gate | 浏览器 JS 语法、设置/对局存档校验、下拉焦点边界、输入目标排除、DOM 结构一致性、Android 图标/启动顺序/后台保活 | `scripts/web-check.ps1`：`node --check`（9 个脚本）+ 5 个 Node 测试文件 + 1 个语法负例；由 KIT 调用 | AI |
| Contract | protocol JSON、WebSocket、JNI `send/response`、`step` 动画轨迹、UI 传输 | Protocol/GameSession tests + `scripts/web-smoke.ps1` + CDP | AI |
| Integration | Windows host + 用户原版 UI + TDL/Policy/Adversarial | Chrome CDP + host HTTP/WS smoke | AI |
| End-to-end | 浏览器按键/撤销/AI/难度/刷新恢复；Android APK 记忆/后台；Windows 无控制台启动器 | 真 Chrome CDP；Android API 24/28/30/34/35 模拟器启动，API30/34 复验最终 APK 记忆/后台，API34/35 完整 UI/触摸/native AI；真实桌面快捷方式进程/端口/托盘验证 | AI / 用户 |
| Real sample | 真实 TDL 权重、用户旧 UI 资产 | TDL 100 局基准 + 旧/新文件 hash 对比 | AI |
| Performance/security | 延迟/峰值内存/固定种子；loopback + 无 INTERNET 权限 | benchmark JSON；APK badging/permissions；静态审查 | AI |

## 4. Cases

| ID (TEST-###) | Requirement / Acceptance | Given | When | Then | Type | Result | Evidence (EVID-###) |
|---|---|---|---|---|---|---|---|
| TEST-001 | REQ-001 / AC-001 | 本机工具与干净工作树 | 运行 `scripts/kit-check.ps1 -Config both` | Debug/Release构建均成功、各 60 CTest、69 个首方文件 format（launcher 只跳过 tidy）、4 个 C++/CTest 负例、9 个 Web 脚本语法、1 个 Web 语法负例、5 个 Web 测试文件、13 个 Web 资产全部通过；代码 `4ca59c2` | E2 | PASS | EVID-001 / EVID-020 / EVID-025 / EVID-030 / EVID-034 / EVID-050 |
| TEST-002 | REQ-002 / AC-002 | 65536 行参考差分、RNG 黄金向量、Game/undo 重放、hell 确定性等 | CTest | 全过（60/60，含 `RestoreGameReplaysSeedAndMoveHistory`） | E2 | PASS | EVID-002 / EVID-020 |
| TEST-003 | REQ-003 / AC-003 | 真实 `4x6patt.w`，std-v1，100 seeds，单线程 | TDL paired benchmark | 均分 393,240.56；配对差 388,250，95% CI [364,451.5,412,048.5]（正显著） | E3 | PASS（MUST）；SHOULD 1000 局/400k 未跑 | EVID-003 |
| TEST-004 | REQ-004 / AC-004 | 同上 | JSON 报告 + 统计/延迟/工作集元数据 | seed hash/commit/ruleset/thread、均值/中位/分位/到达率/延迟/RSS 均在报告；复跑 threads=2 逐局一致 | E3 | PASS（100 局确认范围） | EVID-004 |
| TEST-005 | REQ-005 / AC-005 | easy/hard 规则，seeds-v1-100 | Policy 100 局 d1/d2 + chance/reference tests | 生成权重/位置/数值枚举由 core 提供，非 TDL 0.9/0.1；报告均分 easy d1 5281.16、hard d1 4118.76、d2 10593/8603.32 | E2/E3 | PASS（自动化）；用户试玩待做 | EVID-005 |
| TEST-006 | REQ-006 / AC-006 | 旧 UI 文件（只读旧仓）与当前 web/ | hash 对比 + Chrome CDP | 7 个旧资产 hash 完全相同；旧 UI 键盘/撤销/难度/AI 全部 CDP PASS；无 JS 规则回退 | E3 | PASS（自动化）；用户实机试玩待做 | EVID-006 |
| TEST-007 | REQ-007 / AC-007 | Android 工程、Gradle wrapper、NDK、TDL 权重资产 | `scripts/android-build.ps1 -TdlWeights ...` + `apksigner`/`aapt2`/`zipalign` + 检查 `compile_commands.json`/资产条目 | 离线构建成功；最终 APK 69,228,589 B、SHA256 `8917327dccda73efcf4711211ec0c5ad1216467be243c5742c2ae32d4550dbec`，v2 debug 签名，3 ABI，无 INTERNET；13 Web 资产 + `assets/weights/4x6patt-q8-b16.bin`（deflate 60,655,722 B）；首方引擎和 TDL bridge 均 `-O2` | E3 | PASS（构建/静态） | EVID-007 / EVID-024 / EVID-029 / EVID-033 / EVID-038 / EVID-039 / EVID-043 / EVID-047 |
| TEST-008 | REQ-007 / AC-007 | 模拟 `AI2048Native.send` 的 Chrome 页 | CDP 原生桥粘合 | native transport、hard Policy、undo、hell AI PASS；仅 JS 粘合不是设备运行 | E2 | PASS（模拟）；不代表 JNI 真机 | EVID-008 |
| TEST-009 | REQ-007 / AC-007 | API 35 x86_64 模拟器 | `adb install/launch`、离线、真实触摸、JNI/AI、insets；同种子对拍另见 TEST-010 | 安装/启动/离线/触摸/native AI 通过（历史 NOT_AVAILABLE 记录保留；无真机/对拍） | E4 | PASS（模拟器运行期；真机未测） | EVID-009 / EVID-022 |
| TEST-010 | REQ-007 / AC-007 | 同上；Android final APK + 桌面 host | Android vs Windows 同 seed 对局 | standard 2-ply seed 12345、打包权重：Android App 与桌面均 333,968 / 12,584 步；其他 ruleset/强度/种子全矩阵未跑 | E4 | PARTIAL（已做标准 2p 单局对拍） | EVID-010 / EVID-044 |
| TEST-011 | REQ-008 / AC-008（COULD） | 可选 EGTB | 隔离缓存探针 | 仅记录；不阻塞 | — | NOT_RUN（可选，未采购/未下载） | EVID-011 |
| TEST-012 | REQ-009 / AC-009 | S5 文档 | TEST_PLAN/ledger/证据索引 | TEST_PLAN 已建；HANDOFF 与最终交付待 M9 | E1 | PARTIAL | EVID-012 |
| TEST-013 | REQ-010 / AC-010 | hell 固定 seed，真实 GameSession | 研究/单元/基准 + CDP | 初始标准随机、候选枚举最小化、无额外 RNG、undo 恢复、UI hell 撤销、独立记录 key | E2/E3 | PASS（自动化）；用户试玩待做 | EVID-013 |
| TEST-014 | REQ-011 / AC-011 | hell 100 seeds，同一 spawner，单线程 | adversarial depth1/2 vs greedy | depth1 均分 1216.68 vs 866.84，差 349.84 CI [251.47,448.21]；depth2 2164.2 vs 866.84，差 1297.36 CI [1112.35,1482.37]；合法步/确定性测试通过 | E2/E3 | PASS（自动化） | EVID-014 |
| TEST-015 | REQ-003（SHOULD） | seeds-v1-1000 | TDL 1000 局确认 | 均分/到达率确认 | E3 | NOT_RUN（只跑了 100 局；1000 seed 文件尚未确认） | EVID-015 |
| TEST-016 | REQ-003（性能） | TDL 4-ply | 4-ply 5 局试跑 | 需在规定时间完成；早期试跑 >10 分钟被终止 | E3 | NOT_RUN（被终止，非成绩） | EVID-016 |
| TEST-017 | REQ-005（hard AI） | hard-mix-v1，TDL d4，seed 0 | 1 局探针 | 272,492，9,538 步，max 16384，每步 p95 38.57ms，局耗 120s；有提升迹象但太慢，未采用 | E3 | PROBE ONLY（不作为 100 局成绩） | EVID-017 |
| TEST-018 | REQ-011（hell AI） | 真实确定性 AdversarialSpawner，HellExactAdvisor d2–d5 | 20 局粗筛 | d2 8,624.6 / d3 21,278 / d4 55,542.6 / d5 79,676.8 | E3 | PASS（20 局） | EVID-018 |
| TEST-019 | REQ-011（hell AI） | HellExactAdvisor d5，100 seeds | 深搜确认 | 均分 82,486.84，中位77,988，max8192，2048/4096/8192=100/70/36%，p95 4.714ms | E3 | PASS（超过 30k/50k 阶段目标） | EVID-019 |
| TEST-020 | REQ-006/007（下拉菜单） | Chrome 与 Android 模拟器；三个 `.ctl` | 打开/选择/键盘/触外关闭 + 真实触摸难度→地狱 | Chrome 展开 4 项、深棕 10px 面板、选择写回 `hell` 并关闭；Android 真实触摸同样写回并关闭 | E3/E4 | PASS | EVID-021 / EVID-022 |
| TEST-021 | REQ-006/007（大分数） | 360px 移动视口与 Android 412 CSS px WebView | 注入 `526044`/`1260444` 并 resize | Chrome 24px/20px、Android 24px/24px，`scrollWidth==clientWidth`，无裁切 | E3/E4 | PASS | EVID-021 / EVID-022 |
| TEST-022 | REQ-006/007（静音） | Chrome 点击 + Android 真实触摸；AudioContext 节点计数探针 | 静音状态切换、走子音频调度 | `aria-pressed` false→true→false；静音走子节点增量 0，取消静音后 2 osc + 1 buffer、context running | E3/E4 | PASS（状态/调度；可听输出未验证） | EVID-021 / EVID-023 |
| TEST-023 | REQ-007 / AC-007 | Android API 35 模拟器，冷启动安装 | `adb install/launch` + 真实触摸 AI下一步 + 截图 | 离线本地资产加载、`aiChannel=native`、tile 2→3、错误条隐藏、状态栏不再遮挡 | E4 | PASS（仅模拟器） | EVID-022 / EVID-024 |
| TEST-024 | REQ-006 / AC-006（下拉真实鼠标） | 桌面 Chrome；首轮修复后用户反馈三个下拉都点不开 | CDP 真实鼠标 press/release/选择/点外；真实键盘 Enter/Arrow/Enter、Space/Escape；阻断 main.js 测原生回退 | 修复前 click 落到 HTML；修复后三个菜单真实鼠标均可开/选/关，键盘导航不误走子/AI，JS 未初始化时原生 select 仍可点可聚焦 | E3 | PASS | EVID-026 |
| TEST-025 | REQ-006 / AC-006（输入层回归） | 桌面 Chrome + host 数学权重正常 | 真实鼠标拖拽棋盘、body 焦点 ArrowLeft、真实鼠标点 AI下一步 | 走子 tile 2→3、键盘走子 2→3、AI 按钮 2→3 且 channel=websocket | E3 | PASS | EVID-027 |
| TEST-026 | REQ-007 / AC-007（Android 最终 APK） | API 35 x86_64 模拟器，覆盖安装 2f7db56 APK | 真实 adb 触摸三个下拉并选择；WebView CDP 鼠标指针开合；大分数/静音回归 | 三个控件加载新 JS；真实触摸与鼠标指针都正常；tile 不误动；大分数 24px 无裁切；mute false→true→false | E4 | PASS（模拟器；无真机/可听声音） | EVID-028 / EVID-029 |
| TEST-027 | REQ-001 / 前端工程质量 | 纯 Node 24.13.0，无 npm 依赖 | 运行 `scripts/web-check.ps1`（KIT 内调用） | 9 个 web/js 脚本 `node --check` 通过；坏语法负例被拒；android-shell/frontend-boundaries/input/main-structure/persistence 5 个测试文件通过 | E2 | PASS | EVID-030 / EVID-034 / EVID-046 |
| TEST-028 | REQ-006/007（重构后回归） | 桌面 Chrome + API 35 模拟器，覆盖安装 caae4bf APK | 真实鼠标/键盘/原生回退；输入层拖拽/键盘/AI 按钮；Android 真实触摸三下拉+WebView 鼠标指针+大分数/静音 | 下拉、键盘、走子、AI、大分数、静音全部保持；模块拆分未改变 UI/行为 | E3/E4 | PASS（Android 仅模拟器） | EVID-031 / EVID-032 / EVID-033 |
| TEST-029 | REQ-007（图标） | 桌面 `.ico`、旧项目 Android 资源、最终 APK | 对比图标生成脚本/各密度 PNG/adaptive XML；aapt2 badging；API35 launcher 截图 | Manifest 指向 `@mipmap/ic_launcher` + roundIcon；5 个密度 PNG/前景尺寸正确，与旧项目逐字节一致；桌面图标为橙底“2048”，不是蓝色占位矢量 | E3/E4 | PASS | EVID-035 / EVID-038 |
| TEST-030 | REQ-007 / AC-007（API30 启动崩溃） | Android 11 API30 x86_64 模拟器；修复前 301c APK 与修复后 599f APK | 覆盖安装后 `am start -W`、logcat、Activity 前台状态 | 修复前：`PhoneWindow.getInsetsController` NullPointerException，`applySystemBarStyle` 先于 `setContentView`；修复后：无 FATAL、MainActivity resumed；API28/34/35 也通过启动回归 | E4 | PASS（模拟器；真机待确认） | EVID-036 |
| TEST-031 | REQ-007 / AC-007（多版本 + 旧 WebView） | API24、28、30、34、35 x86_64 模拟器 | 启动矩阵；API28 WebView66 JS 解析；API34 WebView113 完整交互；API35 WebView124 完整回归 | API24/28/30 启动不崩但自带旧 WebView 的 CSS 排版不完整；移除 `??/?.` 与 `replaceChildren` 后 API28 不再 SyntaxError；API34/35 完整 UI、下拉、AI、大分数、静音通过 | E4 | PASS（模拟器；真机待确认） | EVID-037 |
| TEST-032 | REQ-005/REQ-007（无权重回退/种子口径） | 桌面无权重 host；Android 14 final APK 清数据；固定 seed 12345 与连续无 seed 新局 | 原生协议 `ai_move` 路由；`new_game` 连续 12 次；CTest | 桌面无权重 normal 三档分别 `policy-expectimax-1/2/2`；Android 有打包权重时标准/简单/困难走 TDL（见 TEST-033）；**hard 最强回退已恢复 d3**（CTest 断言 `policy-expectimax-3`）；桌面与 Android 各 12 个无 seed 新局得到 12 个不同 seed；清数据最高分 0 | E3/E4 | PASS（Android TDL 仅模拟器；回退棋力弱于 TDL） | EVID-040 / EVID-041 / EVID-044 |
| TEST-033 | REQ-003/REQ-007（Android TDL 分数）+ REQ-010/011 | 83,886,172 B `AI2048Q2` 量化权重；最终 APK；API34 x86_64 模拟器 | 桌面 seeds-v1-100 基准（standard/easy/hard）；Android 安装后路由标签、首加载、整局 standard 2-ply seed 12345 | 100 局均分 standard 380,151 / easy 411,120 / hard 189,152（桌面原权重 393k/449k/194k）；Android 标签 normal=2p/3p/4p、easy=1p/2p/2p、hard=1p/2p/3p；首加载约 0.8–1.1 秒；standard 2-ply seed 12345 全盘 333,968 = 桌面同打包资产；标准 4-ply 初盘约 0.25–0.30 秒 | E3/E4 | PASS（Android 仅 API34 模拟器；真机/ARM/内存压力未测；量化后非桌面原权重逐字节相同） | EVID-043 / EVID-044 |

| TEST-034 | REQ-006/REQ-007（设置与对局记忆） | 桌面 host + 真实 Chrome；Android 11 API30 与 Android 14 API34 最终 APK；纯 Node | 设置难度/强度/速度并有效走子/撤销；Chrome 刷新；`am force-stop` 后冷启动；运行 `node tests/persistence.test.mjs` 与 CTest `RestoreGameReplaysSeedAndMoveHistory` | 设置与对局按版本保存；C++ 重放种子/移动恢复分数和棋盘；桌面 seed 12345 easy/beginner/test score 2440 刷新后相同且 auto 暂停；Android 14 地狱设置 + 1 步、easy score 16 五步、自动演示中 23,188 分恢复；Android 11 easy score 20/8 步恢复；缺字段设置/非法移动存档被拒绝；C++ 非法序列被拒绝且不改当前对局；最终 APK 冷启动无 FATAL | E2/E4 | PASS（模拟器/桌面；无真机；损坏 JSON/版本不符的完整 UI 回退未单独测） | EVID-046 / EVID-048 |
| TEST-035 | REQ-007 / AC-007（Android 自动演示保活） | Android 14 API34（WebView 113）与 Android 11 API30（WebView 83）x86_64 模拟器；最终 APK；屏幕超时 10 秒 | 设置/强度/速度后点 AI 自动演示；查看 `dumpsys power`、`dumpsys activity services`、通知；Home 切后台、发送 `KEYCODE_SLEEP`；停止自动演示再查服务 | 自动演示时屏幕保持 Awake、`mHoldingDisplaySuspendBlocker=true`，`AutoRunService isForeground=true foregroundId=2048` 且通知文案正确；Android 14 Home 20 秒 score 1,440→22,624、息屏 20 秒 23,452→51,320；Android 11 Home 15 秒 3,916→4,520、息屏 15 秒 4,984→6,428，auto 保持 active；停止后服务消失；手动游玩不启动服务 | E4 | PASS（模拟器；无真机；force-stop 仅恢复存档且 auto 暂停） | EVID-048 |
| TEST-036 | REQ-006（Windows 独立启动体验） | 最终桌面包（完整 4x6patt.w）+ 真实桌面 `AI-2048-2.lnk` + Win32 环境 | 双击快捷方式；检查 launcher/host 进程、`MainWindowHandle`、`active-url.txt`、端口 HTTP、host 命令行、托盘关闭后的进程/端口清理；也测第二实例 | 快捷方式 TargetPath 为包内 GUI exe、Arguments 为空、图标取自 exe；启动器 `MainWindowHandle=0`，host 隐藏且使用完整权重；HTTP 200；第二实例不新增 launcher/host；退出后包内进程为 0、active-url 删除、端口停止 | E3/E4 | PASS（Windows 实机；仍使用默认浏览器承载） | EVID-049 |

## 5. Failure / Cancellation / Recovery

| Scenario | Input | Expected | Actual | Evidence |
|---|---|---|---|---|
| 非法方向 | 满/无合法方向 | 状态、RNG、分数不变 | `Game::ApplyMove` 无状态变化；core 单测覆盖 | CTest |
| 权重缺失/加载失败 | 桌面未传 `4x6patt.w`，或 Android APK 权重资产缺失/损坏 | 标准/easy/hard 回退第一方 PolicyExpectimax（不退回 JS），返回合法方向；棋力弱于 TDL | 标准 beginner/standard 返回 `policy-expectimax-1/2`；hard 最强回退 `policy-expectimax-3`（用户反馈后恢复）；桌面无权重 host 实测成功；Android 打包权重时走 TDL（TEST-033） | CTest / EVID-040 / EVID-041 / EVID-044 |
| AI 取消/状态改变 | 新局/走子/撤销跨 AI 请求 | 旧结果 `stale_ai` 且不改盘面 | host `generation`/`state_seq` 设计；旧 UI `stateEpoch` 保护；无独立端到端取消自动化 | 部分未测（NOT_RUN） |
| 断连 | host 关闭或 WS 断开 | 显示错误，可重新打开页面 | 旧 UI `#notice` 显示错误；无自动重连，未自动化 | 部分未测（NOT_RUN） |
| 撤销 | 所有四 ruleset，含 hell | 恢复精确前态，按钮可用 | Game/GameSession + CDP hell undo PASS | EVID-013 |
| 存档损坏/恢复失败 | 缺字段设置/非 UDLR moves 的 localStorage 存档；C++ 收到非法难度/种子/moves | 不恢复坏局面：前端清掉当前槽并开新局；C++ 错误不改当前对局 | Node 存档单测覆盖缺字段设置、非法移动和清空；CTest 验证非法序列返回 `bad_restore` 且 state 不变；浏览器“损坏 JSON/版本不符 localStorage 后 reload”的完整 UI 回退未单独 CDP | EVID-046 / 部分未测 |
| AI 自动演示中强杀/回收 | 自动演示进行中 `am force-stop` | 重启恢复到最后一次保存，AI 默认暂停；不承诺后台继续 | Android 14 自动演示中 score 23,188/1,125 步被杀，重启恢复 score 23,188、moves 1,124、auto 暂停；最终 API30/34 包另有恢复验证 | EVID-046 / EVID-048 |
| Android 真机缺失 | 无 Android 真机 adb 连接 | 如实记录，不伪报 | 用户报告了真机启动崩溃；已在 API30 模拟器复现同一 NPE 并修复，最终 APK 又在 API30/34 验证记忆恢复与后台服务；仍缺真机 logcat 与用户复测 | EVID-036 / EVID-037 / EVID-046 / EVID-048 |

## 6. Real Samples / Skips

| Sample | Purpose | Available | Result | Skip Reason/Risk |
|---|---|---|---|---|
| TDL `4x6patt.w` / 量化资产 | 真实标准 AI 基准与 Android 打包 | 是（缓存） | PASS（原始标准 100 局；量化标准/简单/困难各 100 局） | 原始权重不入 Git；Android 仅打包量化版本；真机未测 |
| 用户旧 UI 资产 | 设计/动画/音效保真 | 是（旧仓只读） | PASS（hash 对比 + CDP） | 无用户人工视觉验收 |
| Android APK | 离线运行 | 构建产物是 | E3 构建（最终 69,228,589 B / SHA256 `8917327d…dbec`，13 Web 资产）+ E4 API30 崩溃修复与记忆/后台、API34/35 完整 UI/真实触摸/原生 AI 与 API34 记忆/后台、旧 WebView 启动矩阵；TDL 量化权重 route/整局 standard 2p 对拍 | 没有真机 logcat/用户复测；仅 standard 2p seed12345 做跨端逐局对拍；旧 WebView 的 CSS 不完整；模拟器 `-no-audio` 未验证可听声音；APK 约 69 MB/内存约 268 MB；force-stop 只恢复存档并暂停 AI |
| Windows 桌面包 | 无命令行独立启动 | 最终目录 874,846,198 B，含完整权重 | E3 构建/打包 + E4 真实桌面快捷方式、隐藏 host、HTTP 200、单实例、托盘退出清理 | 仍由默认浏览器显示；未做安装器/签名；用户未做视觉/手感确认；874 MB 体积包含完整权重 |
| EGTB Standalone | 可选上限探针 | 否 | NOT_RUN | COULD 非阻塞，未下载/未审批 |

## 7. Red Checks

| Fix | Fails When Removed? | Evidence |
|---|---|---|
| 自造 UI 覆盖用户设计 | 被用户指出后废弃；旧文件 hash 与 CDP 证明已恢复 | EVID-006 |
| JS 规则回退 | 已删 `game.js`/`rng.js` 与新前端 import；协议测试无 local fallback | EVID-006/007 |
| 动画轨迹错误 | 若删 `MoveTileTrace`，动画测试/新 C++ 轨迹重建失败 | CTest `MoveTraceTest`、EVID-001 |
| 旧 TDL 适配/概率污染 | `Tdl2048Advisor` 仅 std；easy/hard 用 core weights；hell 独立 | EVID-003/005/014 |
| 大分数被裁切/挤压 | 去掉 `_fitScores` 或移动端分数框宽度稳定规则后，360px/Android 注入长分数会重新溢出 | EVID-021 / EVID-022 |
| 下拉菜单突兀 | 去掉自定义 `.ctl-menu` 后会回到不可控的原生弹窗，CDP/真实触摸菜单断言失败 | EVID-021 / EVID-022 |
| Android 状态栏遮挡 | 去掉 `rootView` insets padding 后，`android-ui-before.png` 即为回归现场 | EVID-022 |
| 静音绕过音频入口 | 静音时若仍创建 oscillator/buffer 节点，音频探针会记录非零增量 | EVID-023 |
| 桌面真实鼠标点不开下拉 | 若 `SWIPE_EXCLUDED` 漏掉 `.ctl`，documentElement 的 pointer capture 会让 click 落到 HTML；首轮 DOM `.click()` 测试无法发现 | EVID-026 / `ui-dropdown-root-cause.log` |
| 脚本失败时原生控件整体失效 | 若 CSS 无条件对 select 设 pointer-events:none、HTML 预设 aria-hidden/tabindex=-1，菜单初始化失败后鼠标/键盘/读屏全断 | EVID-026 |
| 下拉键盘操作误触游戏 | 若全局 keydown 不排除 `.ctl`/listbox/option 或 defaultPrevented，方向键/Space 同时走子或触发 AI | EVID-026 |
| 前端没有进入 KIT | 若 `web-check.ps1` 未接入 KIT、或 `node --check`/测试/负例被移除，前端语法与边界断言不再被门禁保护 | EVID-030 |
| Android 启动器图标被改错 | 若 `android:icon` 回到 `@drawable/...` 或不含旧版 mipmap/adaptive icon，`tests/android-shell.test.mjs` 会失败；API35 launcher 截图可见桌面同款橙底“2048” | EVID-035 |
| Android 11 启动崩溃 | 若 `applySystemBarStyle()` 回到 `setContentView()` 之前，API30 会重新出现 `PhoneWindow.getInsetsController` NPE；`android-shell.test.mjs` 检查调用顺序与唯一性 | EVID-036 / EVID-034 |
| 旧 WebView 解析失败 | 若前端重新使用 `??`、`?.` 或 `replaceChildren()`，API28 WebView66 会重新出现 `Unexpected token ?` | EVID-037 |
| Android AI 慢回退 | 若去掉 `ANDROID` + `CONFIG:Debug` 的 `-O2` 接口选项，只有 JNI 包装层有优化、引擎重新变 `-O0`；`android-shell.test.mjs` 检查该选项，`compile_commands.json` 为运行期构建证据 | EVID-039 / EVID-040 |
| 无权重 hard 最强分数退化 | 若把 hard+expert 回退重新压成 Policy d2，`GameSessionTest` 断言其标签必须为 `policy-expectimax-3` 会失败；临时 d2 曾让 hard 分数下降 | EVID-040 / CTest |
| Android 标准/简单/困难退化为弱 Policy | 若 JNI 不再传 AssetManager、NativeBridge 不再传非空权重标记、或 TDL bridge 未被 Android 构建/链接，`android-shell.test.mjs` 会检查静态链路并失败；缺少权重资产时 Android 才会回退 Policy | EVID-043 / EVID-044 / EVID-045 |
| 当前对局恢复丢失/错盘 | 若删除 `restore_game` 或前端对局存档写入/pop，`RestoreGameReplaysSeedAndMoveHistory`、persistence 测试或 Chrome/Android 重开恢复断言会失败；恢复只由 C++ core 重放，前端不另存棋盘 | EVID-046 / EVID-050 |
| Android 自动演示被省电杀掉 | 若去掉 `AutoRunService`、`PARTIAL_WAKE_LOCK`、`FLAG_KEEP_SCREEN_ON`、Manifest 权限或 NativeBridge 的 `setAutoRunning`，`android-shell.test.mjs` 静态断言失败；API30/34 运行期屏幕/息屏/后台分数增长也会失败 | EVID-048 / EVID-050 |
| Windows 启动重新出现命令行 | 若把 `ai2048_launcher` 从 WIN32 GUI 改回控制台，双击会重新弹出黑色窗口；当前用 WIN32 目标 + `MainWindowHandle=0` 运行取证保护，桌面打包/启动器本身未纳入 KIT 自动断言 | EVID-049 |

## 8. Acceptance

| Requirement | Result | Evidence Level | Residual Risk |
|---|---|---|---|
| REQ-001 / AC-001 | PASS | E2 | KIT 自测可被环境绕过；本地非受保护 CI；Web 门禁当前是零依赖语法+Node 测试，未引入 JS lint/格式化工具；launcher 仅 format，不参与 tidy |
| REQ-002 / AC-002 | PASS | E2 | 仍无大规模随机跨机复跑 |
| REQ-003 / AC-003 | PASS（MUST）；SHOULD NOT_RUN | E3 | 100 局均分 393k < SHOULD 400k；1000 局未跑；4-ply 性能未过 |
| REQ-004 / AC-004 | PASS（100 局） | E3 | 未做 1000 局；交互 AI p95 预算未重新冻结 |
| REQ-005 / AC-005 | PASS（自动化）；hard TDL 3p 194,382.08；hard 4p 单探针；用户试玩待做 | E3 | 用户实际 hand 体验未签收；hard 4p 未 100 局确认 |
| REQ-006 / AC-006 | PASS（自动化）；下拉已用桌面真实鼠标与键盘复验，前端已纳入 KIT 语法/Node 测试；设置/对局记忆与无命令行桌面启动已验证，用户试玩待做 | E3/E4 | 无用户实机视觉验收；无可听声音复验（模拟器无声）；断连不自动重连；桌面仍用默认浏览器、一个活动存档槽；多实例打开靠托盘/active-url，不合并浏览器标签 |
| REQ-007 / AC-007 | PARTIAL（E3 构建 + E4 多版本模拟器；API30 崩溃修复与最终 APK 记忆恢复、API34/35 完整 UI/真实触摸/原生 AI、API34 最终 APK 记忆恢复/后台自动演示通过；Android TDL 量化权重 standard/easy/hard 已接入并验证） | E3/E4 | 无用户真机 logcat/复测；旧 WebView 的 CSS 仍不完整；仅 standard 2p seed12345 做了跨端逐局对拍；`-no-audio` 未验证可听输出；APK 约 69MB、内存约 268MB、ARM/真机未测；标准 TDL 4-ply 较慢；后台依赖前台服务/通知权限与系统省电，force-stop 后只恢复存档并暂停 AI |
| REQ-008 / AC-008 | NOT_RUN（COULD） | E0 | 可选，不阻塞 |
| REQ-009 / AC-009 | PARTIAL | E1 | HANDOFF/最终交付未完成（M9）；GPT 第 4 点方案仅评审（`docs/UPGRADE_REVIEW.md`），未实施 |
| REQ-010 / AC-010 | PASS（自动化） | E2/E3 | 用户试玩待做 |
| REQ-011 / AC-011 | PASS（自动化）；hell exact d5 100 局 82,486.84（2048 到位率 100%）；指令算法从全候选 minimax 转为真实确定性生成器深搜，需用户试玩确认 | E3 | 用户试玩待做；与 S3 "minimax" 措辞的差异需在 S5 说明 |

## 9. Approval

| Role | Name | Date | Decision |
|---|---|---|---|
| Test | 待定 | — | S5 candidate; 未批准 |
| Designer | 待定 | — | 未批准 |
| Delivery | 待定 | — | 未批准 |

S5 举证已完成到本文件所列范围，但 **不自行批准 S5**：需要用户确认后进入 M9/S6。
