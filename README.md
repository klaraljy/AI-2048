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
- **Android**：系统 Activity + 本地资产 WebView + JNI，无 INTERNET 权限；共用
  `GameSession`。启动器图标与桌面/旧版使用同一套橙底“2048”设计；APK 打包
  83.9 MB 的 8-bit 分块量化 TDL 资产（压缩后 APK 约 69 MB），标准/简单/困难都走
  TDL；首次 AI 请求时加载（模拟器约 0.8–1.1 秒），内存约 268 MB。只有权重资产加载
  失败才回退 Policy。Android Debug 也会用 `-O2` 编译第一方引擎和 TDL bridge。
- **工程门禁**：`scripts/kit-check.ps1 -Config both` 同时检查 C++ 格式/静态分析/构建/
  CTest，以及前端 JS 语法、Node 单测、语法负例和 Android Web 资产同步。

## 验证与证据

- 当前本地 KIT：Debug/Release 各 **59/59 CTest**，68 个首方 C++ 文件通过
  clang-format/clang-tidy，4 个 C++/CTest 负例、8 个浏览器 JS 语法、1 个 JS 语法负例、
  4 个前端 Node 测试文件通过；Android Web 资产 12 个文件同步一致。
- Android TDL 量化权重：83,886,172 B 的 int8 block16 资产；标准/简单/困难 100 局均分
  分别 **380,151 / 411,120 / 189,152**（桌面原权重 393k / 449k / 194k）。Android
  standard 2-ply seed 12345 整局 **333,968**，与桌面同打包资产逐局一致；APK
  **69,228,515 B / SHA256 `9e832e17…e118`**，权重压缩在 APK 内约 60.7 MB。
- 桌面/Android 交互由真实 Chrome 鼠标/键盘事件、真实 Android 模拟器 `adb input tap`
  和 WebView DevTools 验证；完整日志、测试截图与 APK 备份在项目缓存目录
  `E:\DeepSeekProjects\_tmp\AI-2048-2\evidence`（不入 Git）。README 的界面预览图在
  `docs/images/`。
- 测试清单与证据编号见 [docs/TEST_PLAN.md](docs/TEST_PLAN.md) 和
  [docs/EVIDENCE_LEDGER.yaml](docs/EVIDENCE_LEDGER.yaml)。
- **未完成/边界**：S4 实现进行中，S5 候选证据尚未批准；Android 已在 API 24/28/30/34/35
  x86_64 模拟器做启动/兼容回归（API 34/35 为完整 UI 交互验证），但还没有在用户真机上
  完成最终复测；系统 WebView 过旧时布局仍不完整，建议保持 Android System WebView 更新。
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
| `tests/` | 59 项 C++ 测试、前端 Node 测试与 KIT 负例 |
| `scripts/` | KIT、前端检查、Web 资产同步、Android 构建 |
| `docs/` | 计划、架构、测试、AI 调优、Android/Web UI、证据账本 |
| `third_party/tdl2048/` | 锁定的 TDL2048+ MIT 上游代码与许可证；权重不入库 |

## 构建与运行

本机工具和缓存路径按项目约定固定（工具在 `D:\Codex Tools`，项目缓存/权重在
`E:\DeepSeekProjects\_tmp\AI-2048-2`），完整命令见 [AGENTS.md](AGENTS.md) 与
[docs/CODING_STANDARDS.md](docs/CODING_STANDARDS.md)。权重 `4x6patt.w` 和构建产物不入库。

```powershell
# 全量工程门禁（C++ + 前端 + Android 资产同步）
& '.\scripts\kit-check.ps1' -Config both

# Windows 桌面页：需先有 build\windows-release\ai2048-host.exe 与本地权重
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
- [THIRD_PARTY.md](docs/THIRD_PARTY.md)：第三方代码/权重与许可证

## 许可证

本项目沿用原仓库的 **MIT License**，见 [LICENSE](LICENSE)。TDL2048+ 的独立许可证与
来源记录见 [third_party/tdl2048/](third_party/tdl2048/) 和
[docs/THIRD_PARTY.md](docs/THIRD_PARTY.md)。
