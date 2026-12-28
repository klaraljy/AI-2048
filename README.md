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

- **核心与规则**：`src/core` 是唯一的 4×4 移动、合并、计分、随机生成和 hell 对抗生成
  实现；Windows host、CLI、基准、协议和 Android JNI 共用同一套 C++ 代码。
- **AI**：标准档使用 TDL2048+（桌面加载完整权重；Android APK 加载 8-bit 分块量化后的
  4x6patt 权重）；easy/hard 有 TDL 权重时按档位复用 TDL 搜索。只有权重加载失败（或
  桌面未传权重）时，标准/easy/hard 才回退第一方 PolicyExpectimax（标准/简单 1/2 层，
  困难最强 3 层），功能可用但棋力弱于 TDL；hell 使用第一方 AdversarialAdvisor /
  HellExactAdvisor，对真实确定性
  `AdversarialSpawner` 深搜。AI 调优结果、失败候选和当前路由见
  [docs/AI_TUNING.md](docs/AI_TUNING.md)。
- **地狱“最高分固定 155640”不是种子 bug**：每次新局 seed 都不同（桌面与 Android 各
  连续 12 局均为 12 个不同 seed），见 [docs/ANDROID.md](docs/ANDROID.md)；最高分是
  localStorage 按难度保存的历史最高，不会每局重置。HellExact d6 的分数高度集中，
  100 个基准种子中 36 局恰好是 155,640（最高簇 155,644），所以两端用同一 C++ AI
  时很容易都长期停在 155,640。详见 [docs/AI_TUNING.md](docs/AI_TUNING.md)。
- **网页端**：保留用户原版 UI 的桃色背景、字体、方块动画、烟花和音效；`web/js/` 是
  零依赖 ES Modules，只通过 host/协议读取 C++ 状态与动画轨迹，没有 JS 规则回退。
- **记忆与续玩**：难度/强度/速度保存在 `ai2048.settings.v1`；当前对局只保存种子、难度
  和有效移动序列到 `ai2048.game.v1`，重新打开时由 C++ `GameSession` 按 core 规则重放。
  每次有效移动/撤销、退到后台和关闭页面都会保存；刷新页面、重启应用或系统强制停止后
  接上最后一次成功保存的局面，AI 自动演示恢复后默认暂停。当前只有一个活动存档槽，
  已结束的对局会清除当前存档；最高分仍按难度独立保存。
- **Android**：系统 Activity + 本地资产 WebView + JNI，无 INTERNET 权限；共用
  `GameSession`。启动器图标与桌面/旧版使用同一套橙底“2048”设计；APK 打包
  83.9 MB 的 8-bit 分块量化 TDL 资产（压缩后 APK 约 69 MB），标准/简单/困难都走
  TDL；首次 AI 请求时加载（模拟器约 0.8–1.1 秒），内存约 268 MB。只有权重资产加载
  失败才回退 Policy。Android Debug 也会用 `-O2` 编译第一方引擎和 TDL bridge。
- **Android 后台自动演示**：AI 自动演示运行期间设置屏幕常亮并启动“AI 自动演示”前台
  服务通知 + partial wake lock；Home 切后台和息屏时继续走子。停止自动演示、任务被移除
  或应用被强制停止后不承诺继续运行；强杀后从最后成功存档恢复。Android 13+ 首次使用时
  动态请求通知权限。
- **Windows 桌面启动**：`AI-2048-2.exe` 是 Win32 GUI 启动器，不显示命令行窗口；隐藏
  启动 `ai2048-host.exe`，等待本机端口后用默认浏览器打开游戏，并留在托盘提供“打开/退出”。
  最终桌面包位于 `E:\MyGithubProjects\AI-2048\v 0.1.1\desktop`，含完整 805 MB 权重，
  桌面快捷方式已指向该启动器；仓库内 `start-ai2048-2.bat` 仅作开发/排查用。
- **工程门禁**：`scripts/kit-check.ps1 -Config both` 同时检查 C++ 格式/静态分析/构建/
  CTest，以及前端 JS 语法、Node 单测、语法负例和 Android Web 资产同步。

## 验证与证据

- 当前本地 KIT（代码提交 `4ca59c2`）：Debug/Release 各 **60/60 CTest**，69 个首方文件
  通过 clang-format，首方 C++ 的 clang-tidy 检查通过（Win32 启动器是唯一例外，只做格式
  检查，原因见脚本注释），4 个 C++/CTest 负例、9 个浏览器 JS 语法、1 个 JS 语法负例、
  5 个前端 Node 测试文件通过；
  Android Web 资产 13 个文件同步一致。日志
  `evidence/kit-check-memory-desktop-final.log`。
- Android TDL 量化权重：83,886,172 B 的 int8 block16 资产；标准/简单/困难 100 局均分
  分别 **380,151 / 411,120 / 189,152**（桌面原权重 393k / 449k / 194k）。Android
  standard 2-ply seed 12345 整局 **333,968**，与桌面同打包资产逐局一致。
- Android 最终 debug APK **69,228,589 B / SHA256 `8917327dccda73efcf4711211ec0c5ad1216467be243c5742c2ae32d4550dbec`**，
  权重压缩在 APK 内约 60.7 MB；备份在
  `E:\MyGithubProjects\AI-2048\v 0.1.1\AI-2048-2-ui-fix-debug.apk` 和
  `evidence/AI-2048-2-android-memory-service-debug.apk`。
- 存档/后台验证：Node 存档单测 7 项、C++ `RestoreGameReplaysSeedAndMoveHistory` 通过；
  桌面 Chrome 刷新和 Android 14/11 `am force-stop` 后，设置、种子、分数和棋盘从最后
  存档恢复。Android 14/11 自动演示期间屏幕超时不会熄屏，Home 与息屏后分数继续增长；
  停止后前台服务消失。Android 11 的最终 APK 还验证了无启动崩溃和 logcat 无 FATAL。
- Windows 最终桌面包 `E:\MyGithubProjects\AI-2048\v 0.1.1\desktop`（874,846,198 B）：
  `AI-2048-2.exe` 双击无控制台、单实例、隐藏 host、端口 47800 HTTP 200、托盘退出后
  host 和 active-url 清理干净；真实桌面 `AI-2048-2.lnk` 的 TargetPath 已指向包内
  `AI-2048-2.exe`、无参数、图标取自 exe 本身。日志
  `evidence/desktop-package-final.log`、`desktop-launcher-final.log`。
- 桌面/Android 交互由真实 Chrome 鼠标/键盘事件、真实 Android 模拟器 `adb input tap`
  和 WebView DevTools 验证；完整日志、测试截图与 APK 备份在项目缓存目录
  `E:\DeepSeekProjects\_tmp\AI-2048-2\evidence`（不入 Git）。README 的界面预览图在
  `docs/images/`。
- 测试清单与证据编号见 [docs/TEST_PLAN.md](docs/TEST_PLAN.md) 和
  [docs/EVIDENCE_LEDGER.yaml](docs/EVIDENCE_LEDGER.yaml)。
- **未完成/边界**：S4 实现进行中，S5 候选证据尚未批准；Android 已在 API 24/28/30/34/35
  x86_64 模拟器做启动/兼容回归（API 34/35 为完整 UI 交互验证），但还没有在用户真机上
  完成最终复测；系统 WebView 过旧时布局仍不完整，建议保持 Android System WebView 更新。
  最终 APK 在 API 30 上用 WebView 83 通过 DevTools 验证了 JS/引擎/存档和前台服务，但
  该旧 WebView 的完整视觉布局仍未验收。强杀只保证恢复到上次成功保存并暂停自动演示，
  不保证继续跑；Android 后台依赖前台服务，系统/厂商省电策略仍可能终止进程。
  Windows 桌面端目前仍是“托盘启动器 + 默认浏览器”，不是独立内嵌窗口；一个活动存档槽
  意味着新开一局会替换上一局。
  Android 的 TDL 使用量化权重，分数接近桌面但非逐局完全相等（100 局均分标准约
  380k、简单约 411k、困难约 189k）；APK 约 69 MB、内存约 268 MB，标准难度“最强”
  映射 TDL 4 层，在模拟器上首步约 0.25–0.30 秒，会慢于 2/3 层。标准 1000 局 400k 的
  SHOULD 仍未达成，hard 25 万目标未达。不要把未运行过的检查写成通过。

## 目录

| 路径 | 内容 |
|---|---|
| `src/core/`、`src/ai/`、`src/session/` | 规则核心、AI、共享对局会话 |
| `src/host/`、`src/protocol/`、`src/cli/`、`src/bench/` | 本地 WebSocket/HTTP host、协议、CLI、固定种子基准 |
| `web/` | 旧版 UI 适配的桌面/Android 共用前端，零依赖原生 HTML/CSS/JS |
| `android/` | WebView + JNI Android shell、Gradle 工程与同步后的 Web 资产 |
| `tests/` | 60 项 C++ 测试、前端 Node 测试与 KIT 负例 |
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
# 打开：E:\MyGithubProjects\AI-2048\v 0.1.1\desktop\AI-2048-2.exe
# 安装/更新快捷方式（指向带图标的 GUI exe）
& '.\tools\install-shortcut-ai2048-2.ps1' `
  -Launcher 'E:\MyGithubProjects\AI-2048\v 0.1.1\desktop\AI-2048-2.exe'

# 从源码构建交付包（可替换为 packed 权重）
& '.\scripts\desktop-package.ps1' -Output 'E:\MyGithubProjects\AI-2048\v 0.1.1\desktop' `
  -Weights 'E:\DeepSeekProjects\_tmp\AI-2048-2\downloads\4x6patt.w'

# 开发机直接启动 host + 默认浏览器（会打开命令行）
& '.\start-ai2048-2.bat'

# Android debug APK
& '.\scripts\android-build.ps1'
# 产物：android\app\build\outputs\apk\debug\app-debug.apk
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
- [UPGRADE_REVIEW.md](docs/UPGRADE_REVIEW.md)：GPT 升级方案评审（第 4 点只评审、未实施）
- [THIRD_PARTY.md](docs/THIRD_PARTY.md)：第三方代码/权重与许可证

## 许可证

本项目沿用原仓库的 **MIT License**，见 [LICENSE](LICENSE)。TDL2048+ 的独立许可证与
来源记录见 [third_party/tdl2048/](third_party/tdl2048/) 和
[docs/THIRD_PARTY.md](docs/THIRD_PARTY.md)。
