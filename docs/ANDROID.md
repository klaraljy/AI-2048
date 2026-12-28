# Android 离线壳（M7）

## 设计

- `android/app/src/main/java/com/ai2048/workbench/MainActivity.java`：系统 `Activity` +
  WebView；不依赖 AndroidX/网络。`shouldInterceptRequest` 把
  `https://appassets.androidplatform.net/assets/web/...` 映射到 APK 的
  `assets/web/...`，页面用本地 HTTPS 虚拟源，localStorage/模块/音频正常。
- Android 壳不再直接把 WebView 设为内容视图：`MainActivity` 用桃色 `FrameLayout`
  `rootView` 包住 WebView，在 `OnApplyWindowInsetsListener` 中把 system bars / display
  cutout 的 inset 应用为 padding，并把状态栏、导航栏图标设为深色。这样 targetSdk 35
  的 edge-to-edge 下标题、最高分和控件不会被状态栏或刘海覆盖；API < 30 使用 legacy
  inset 与 light-bar flags。WebView 本身仍占满系统栏之间的内容区。
- `NativeBridge.java`：注入 `window.AI2048Native`；JS 接口是
  `send(requestJson)`、`setAutoRunning(running)` 与 `getEdition()`。`send` 在后台线程调
  JNI，回包回到 `window.__ai2048NativeOnMessage(raw)`；`setAutoRunning` 只控制 Android
  屏幕常亮和前台保活服务；`getEdition` 返回 `BuildConfig.EDITION`（`standard-ai` 或
  `creative-noai`），供 `capabilities.js` 隐藏跨端不提供的控件。不把规则或 AI 写进 Java。
- `android/app/src/main/cpp/jni_bridge.cpp`：薄 JNI。`nativeCreate` 用句柄表持有
  `std::shared_ptr<GameSession>`，`nativeRequest` 解析同一份协议 JSON 后调用
  `GameSession::HandleBlocking`，`nativeDestroy` 移除句柄；运行中的请求仍持有
  shared_ptr，Activity 销毁不会悬空。
- `GameSession` 与 Windows host 共用（`src/session`、`src/core`、`src/ai`、
  `src/protocol`）；Android 侧不复制规则/AI/协议解析。
- `web/js/transport.js` 自动探测 `window.AI2048Native`，存在时用
  `NativeHostTransport`；请求/响应 JSON 与桌面 WebSocket 完全相同。无原生桥时走
  同源 WebSocket；失败显示错误、不做 JS 规则回退。
- TDL2048+ 权重不以 805 MB 训练文件形式进 APK，而是使用用户批准的 **8-bit 分块量化
  权重资产**（4 个 4x6patt 值表，block=16，raw 83,886,172 B，SHA256
  `188c53b621070a4a405870d6f9540d7374482605498b21e6c9ffcf5a8ea20cce`）。它在首次
  标准/简单/困难 AI 请求时通过 `AAssetManager` 从 APK 懒加载，反量化为 float32
  值表后复用同一套 TDL2048+ expectimax；只有资产加载失败才回退 PolicyExpectimax。
  hell 使用第一方 AdversarialAdvisor / HellExactAdvisor（真实确定性生成器），
  离线可用。APK 约 69 MB，运行期权重约 268 MB；首次加载约 0.8–1.1 秒（模拟器）。
- `NativeBridge` 构造时把 `Activity.getAssets()` 交给 JNI（`nativeCreate` 新签名），
  `Tdl2048Advisor` 在 Android 上调用 `LoadAndroidAssetWeights`；`GameSession` 的
  weight 标记为非空 `android-asset:weights/4x6patt-q8-b16.bin`，所以标准/简单/困难
  走 TDL 路由。权重不是静默跳过。资产由 `scripts/android-build.ps1 -TdlWeights`
  复制到 `android/app/src/ai/assets/weights/`，该目录在 `.gitignore` 中；`noai`
  flavor 不包含该目录，`BuildConfig.AI_ENABLED=false` 时 NativeBridge 传空权重标记给
  会话（`AI2048_ENABLE_AI=OFF`，AI 请求被 stub 为 `ai_unavailable`）。
- **Android Debug 原生优化**：Gradle 的 Debug 变体默认只传 `-g` 而不传优化选项；
  以前只有 `jni_bridge.cpp` 单独带 `-O2`，核心/AI/会话仍是 `-O0`。根
  `CMakeLists.txt` 现在为 `ANDROID` + `CONFIG:Debug` 的公共接口目标
  `ai2048_compile_options` 加 `-O2`，覆盖核心、AI、session 和协议，同时保留 `-g`
  与断言。KIT 的 `tests/android-shell.test.mjs` 增加静态回归防退回到无优化构建。
- **设置/对局记忆**：`web/js/persistence.js` 保存设置 `ai2048.settings.v1` 和当前对局
  `ai2048.game.v1`（种子、难度、有效移动 `U/D/L/R`）。每次有效移动/撤销、页面隐藏和
  `pagehide` 保存；启动时调用协议 `restore_game`，由共享 C++ `GameSession` 按同一种子
  和规则重放，恢复棋盘、分数、RNG、hell 确定性和撤销历史。前端不存第二份棋盘。最多
  重放 1,000,000 步；非法难度/种子/移动序列返回 `bad_difficulty`/`bad_seed`/
  `bad_restore`，且不替换当前对局。损坏存档由前端清掉并安全开新局；AI 自动演示恢复后
  默认暂停。当前只有一个活动存档槽，游戏结束清当前槽，最高分仍按难度分开保存。
- **AI 自动演示保活**：只有用户点击 AI 自动演示时，`MainActivity.setAutoRunning(true)`
  才加 `FLAG_KEEP_SCREEN_ON`，并启动 `AutoRunService` 前台服务（通知渠道
  `ai2048_auto`、通知 ID 2048、`PARTIAL_WAKE_LOCK`，API 34+ 类型 `specialUse`）。
  Home 切后台、锁屏/息屏期间 JS 走子继续；停止自动演示时清除 flag 并停服务，服务
  `onDestroy` 释放 wake lock，`onTaskRemoved` 也会停止。Android 13+ 首次使用动态请求
  `POST_NOTIFICATIONS`；手动游玩不启动后台服务。应用被 force-stop 或进程被回收时
  后台任务不会继续，只能由上面的存档在下次启动恢复。

## 构建

本机工具：

- Android SDK：`D:\Codex Tools\Android`（platform 35、build-tools 35.0.0、NDK
  `29.0.14206865`、CMake 3.31.6、Emulator 37.4.5）
- 系统镜像：`D:\Codex Tools\Android\system-images\android-35\default\x86_64`；
  AVD `ai2048_test`（API 35，x86_64）数据位于
  `D:\Codex Tools\Android\avd\ai2048_test.avd`，由默认 AVD 目录下的
  `C:\Users\lenovo\.android\avd\ai2048_test.ini` 指向；这是本次运行测试新建的
  AVD，2026-12-27 从默认 C 盘位置迁到 D 盘，避免把约 3.3 GB 运行数据留在 C 盘；
  迁移后已用 `-list-avds` 和一次冷启动验证可识别/可启动（日志
  `evidence/android-emulator-after-move.log`）。
- `adb`：`D:\Codex Tools\Android\platform-tools\adb.exe`
- 本次下载记录：官方 `dl.google.com` 直连不可达，Emulator 与 API 35 系统镜像从
  腾讯镜像 `https://mirrors.cloud.tencent.com/AndroidSDK/` 取得；离线安装后补齐
  `emulator/package.xml`，使 `avdmanager` 能识别本地包。
- JDK：`D:\Codex Tools\jdk-21`
- Gradle：wrapper 固定 8.11.1（`android/gradlew.bat`，本机发行包已在
  `D:\Codex Tools\gradle-home` 缓存）
- `android/local.properties` 是机器路径、已忽略；重建时按本机填写

```powershell
& '.\scripts\sync-web-assets.ps1'          # 仅复制 web/，写清单
& '.\scripts\android-build.ps1' -Flavor noai   # 无 AI 小包，不打包权重
& '.\scripts\android-build.ps1' -Flavor ai `
  -TdlWeights '.\4x6patt-q8-b16.bin'            # AI 大包，打包压缩 TDL 权重
# 默认 offline debug；-Online 可联网解析。-Flavor all 一次构建两包。
# 产物：
#   android\app\build\outputs\apk\ai\debug\app-ai-debug.apk
#   android\app\build\outputs\apk\noai\debug\app-noai-debug.apk
```

`android/app/build.gradle` 使用 `flavorDimensions 'edition'`，minSdk 24、targetSdk 35、
三个 ABI（arm64-v8a / armeabi-v7a / x86_64）；`aapt2` 用 SDK 的 build-tools 35 本地
二进制（`android.aapt2FromMavenOverride`）。

| flavor | 包名 / 标签 | 原生 | 资源与入口 |
|---|---|---|---|
| `ai` | `com.ai2048.workbench` / `AI-2048-2` | `AI2048_ENABLE_AI=ON`；构建 TDL bridge 与全部 AI advisor；`BuildConfig.AI_ENABLED=true`、`EDITION=standard-ai` | `src/ai/assets/weights/4x6patt-q8-b16.bin`；UI 隐藏创造入口；保留标准 AI 与后台自动演示 |
| `noai` | `com.ai2048.workbench.noai` / `AI-2048-2 玩法版` | `AI2048_ENABLE_AI=OFF`；只编译 `adversarial_spawner.cpp` + `board_evaluation.cpp`（hell 规则必需），无 TDL/Policy/Adversarial 走棋决策器；`AI_ENABLED=false`、`EDITION=creative-noai` | 无权重；独立青绿色图标 `src/noai/res`；`src/noai/AndroidManifest.xml` 移除通知/前台服务/唤醒权限与 `.AutoRunService`；标准端隐藏 AI 控件、保留四档难度；显示创造工坊 |

CMake 以同一仓库根 `CMakeLists.txt` 为子目录，设置
`AI2048_BUILD_DESKTOP_TOOLS=OFF`、`BUILD_TESTING=OFF`，构建 `ai2048_jni` 与其链接的
第一方引擎库；Android Debug 的第一方引擎带 `-O2`。`GameSession` 用
`#if AI2048_ENABLE_AI` 编译 AI 路径；关闭时 `ai_move` 返回 `ai_unavailable`，标准端
人类走子与 hell 规则仍可用。
离线生成量化权重：`python tools/quantize-tdl-weights.py <4x6patt.w> <packed.bin>`；
AI flavor 构建时复制到 `android/app/src/ai/assets/weights/4x6patt-q8-b16.bin`
（gitignored，`src/main` 下旧路径已删除）。该目录不存在/缺权重时 AI flavor 构建只产生
回退 Policy 的 APK，需明确知道分数会下降；noai 有意不打包权重、不因缺权重报错。

资源同步：`scripts/sync-web-assets.ps1` 递归复制 `web/` 下全部文件到
`android/app/src/main/assets/web/`，删除生成目录里的旧文件，并写
`assets/web-manifest.json`（每文件 SHA256/字节数）。`-Check` 用于 KIT gate 防漂移。

## 2026-12-28 CR-001 阶段 1–3 最终候选 v0.3.0

代码提交 `b469a56`。下表两包是包含阶段 1–3 网页资产的最新候选；下方“阶段 1 历史”
与旧单包章节保留作追溯，不应再把它们当作当前交付。

| 项目 | AI 大包 | 无 AI 小包 |
|---|---|---|
| 构建命令 | `android-build.ps1 -Flavor ai -TdlWeights <q8.bin>` | `android-build.ps1 -Flavor noai` |
| APK | 67,132,646 B | 1,440,567 B |
| SHA-256 | `847542458dc960bd002bfc7917505bf60e8cbe3c382487e2e81df06544624cda` | `c2c74bed4dfa15c95c06a1c1d4ebf75e0fb62f730e411d946d6f9a1f65886bc6` |
| 包名/标签 | `com.ai2048.workbench` / `AI-2048-2` | `com.ai2048.workbench.noai` / `AI-2048-2 玩法版` |
| 资产 | 1 个 83,886,172 B 量化权重（APK 内 deflate 60,655,722 B）+ 20 个 Web 资产 | 0 权重 + 20 个 Web 资产 |
| 权限 | POST_NOTIFICATIONS、FOREGROUND_SERVICE、FOREGROUND_SERVICE_SPECIAL_USE、WAKE_LOCK | **0 个**（无 INTERNET） |
| 签名/ABI | v2 debug，arm64-v8a/armeabi-v7a/x86_64 | 同左 |

- **API34 实测**（Android 14 x86_64，两包覆盖安装且并存）：AI 旧 seed 12345 保留、
  `getEdition=standard-ai`、模式导航隐藏、AI 控件显示、native AI 一步
  `[2,2,4]→[2,2,4,4]`；noAI 创造页显示 6 个操作、14 种模式、10 个配方模板、21 条
  成就，限时模式 120s 计时实际推进，标准端无 AI 控件；两包均无 FATAL。
- **API30 实测**（Android 11 x86_64，WebView 83.0.4103.120）：两包启动/能力正确；
  noAI 创造页 6 操作/14 模式/10 模板/21 成就均渲染，限时 elapsed 推进、C1. 导出成功，
  recipes/records modal 可打开，无 FATAL/SyntaxError/TypeError；AI 包仍
  `standard-ai`/隐藏创造入口。旧 WebView 的棋盘容器仍为 24 px 高（不支持
  `aspect-ratio`），视觉布局不完整的既有边界未改变；完整 UI 以 API34 为准。
- **静态检查**：`aapt2`/`apksigner` 通过，v2 debug，三 ABI、无 INTERNET；noAI zip
  0 权重、20 Web 资产、0 权限；x86_64 so 仅有 `ai_unavailable` 标记，无 TDL/Policy/
  Adversarial 等决策字符串；AI 包 1 权重（60,655,722 B deflate）+ 20 Web 资产。
- **日志**：`android-assemble-phase3-final.log`、`android-phase3-two-apks-verify.log`、
  `android-phase3-ai-final.log`、`android-phase3-noai-standard.log`、
  `android-phase3-noai-creative.log`、`android-phase3-noai-symbols.log`、
  `android-phase3-api30-noai-standard.log`、`android-phase3-api30-noai-creative.log`、
  `android-phase3-api30-ai-standard.log`、截图 `android-phase3-noai-creative.png`。
- **交付副本**：`E:\MyGithubProjects\AI-2048\v 0.3.0\AI-2048-2-ai-debug.apk`、
  `AI-2048-2-noai-play-debug.apk`；evidence 备份
  `AI-2048-2-android-ai-phase3-debug.apk` / `AI-2048-2-android-noai-phase3-debug.apk`。
- **未做/边界**：Android 8/API24、arm64/armeabi 真机/实体手机未运行；API30 只验
  运行语义，完整布局不成立；无 AI 小包仍编译 AutoRunService 类但 manifest 移除服务和
  权限，界面不调用；hell 规则必需的 spawner/评估保留，不是走棋 AI。

## 2026-12-28 CR-001 阶段 1：双 flavor 构建与验证（历史）

代码提交 `ce16c8a`。下面两包是阶段 1 最终候选；历史章节记录的是 v0.1.1 的旧单包，
不应再把 `apk/debug/app-debug.apk` 当作当前交付。

| 项目 | AI 大包 | 无 AI 小包 |
|---|---|---|
| 构建命令 | `android-build.ps1 -Flavor ai -TdlWeights <q8.bin>` | `android-build.ps1 -Flavor noai` |
| APK | 67,111,448 B | 1,419,369 B |
| SHA-256 | `2843402402a7e4d14ac01da385161a0214fce9c7c8b369587e0295ace588fdfe` | `52ca25d4bcf1f0728cb304a5f3016e9928f62425433fb6a6ea455a94a4449bd3` |
| 包名/标签 | `com.ai2048.workbench` / `AI-2048-2` | `com.ai2048.workbench.noai` / `AI-2048-2 玩法版` |
| 资产 | 1 个 83,886,172 B 量化权重（APK 内 deflate 60,655,722 B）+ 20 个 Web 资产 | 0 权重 + 20 个 Web 资产 |
| 权限 | POST_NOTIFICATIONS、FOREGROUND_SERVICE、FOREGROUND_SERVICE_SPECIAL_USE、WAKE_LOCK（自动演示需要） | **0 个**（manifest merge 结果无 requested permission；无 INTERNET） |
| 签名/ABI | v2 debug，arm64-v8a/armeabi-v7a/x86_64 | 同左 |

- **API34 实测**（Android 14 x86_64 模拟器，两包 `adb install -r` 并存，旧数据保留）：
  - AI：`getEdition=standard-ai`、`no-creative=true`、`no-ai=false`、模式导航
    `display:none`、AI 控件可见；seed 12345 保留，native AI 一步使方块
    `[2,2,4]→[2,2,4,4]`、`aiChannel=native`、无错误提示/FATAL。
  - noAI：`getEdition=creative-noai`、`no-ai=true`、模式导航可见、AI 操作/强度控件
    `display:none`，难度仍为 `hell`、seed 12345 保留；标准端手动/hell 走子成功；点
    “创造工坊”加载 `creative.html`；`adb input swipe` 在创造棋盘上把步数 0→1；
    412 CSS px 视口棋盘 380×380，`scrollWidth==innerWidth`。
- **静态检查**：`aapt2 dump badging`、`apksigner verify --verbose`、zip 条目清点；
  noAI 的 x86_64 `libai2048_jni.so` 无 `Tdl2048`/`PolicyExpectimax`/`Adversarial`/
  `HellExact` 等决策符号与 `4x6patt` 字符串，只有规则必需的 spawner/评估以及
  `ai_unavailable` stub。AI 包 x86_64 so 含 TDL 决策符号。
- **日志**：`android-assemble-ai-final.log`、`android-assemble-noai-clean.log`、
  `android-final-two-apks-verify.log`、`android-ai-flavor-final-verification.log`、
  `android-noai-final-verification.log`、`android-noai-creative-before/after-swipe.log`、
  `android-dual-final-coexistence.log`、`android-noai-creative.png`。
- **Android 11 API30 旧 WebView 83.0.4103.120 运行语义**：新建 `ai2048_api30` AVD，
  两包均能安装启动；AI 包能力为 `standard-ai`/隐藏创造入口，noAI 包为
  `creative-noai`/显示创造入口且隐藏 AI；noAI 标准模式用 seed 12345 手动走子成功、
  创造引擎 `newGame→move` 成功，无 FATAL/SyntaxError/TypeError。**排版不完整**：旧
  WebView 不支持 `aspect-ratio`，`board-wrap` 高度计算为 24 px，棋盘不可见；截图
  `android-api30-noai-creative.png`。这与项目既有“旧 WebView CSS 布局不完整”边界一致，
  不是新的 JS 语法错误；完整 UI 仍以 API34 WebView 113 为准。
- **交付副本**：`E:\MyGithubProjects\AI-2048\v 0.2.0\AI-2048-2-ai-debug.apk`、
  `AI-2048-2-noai-play-debug.apk`；备份在 evidence 的
  `AI-2048-2-android-ai-creative-debug.apk` / `AI-2048-2-android-noai-creative-debug.apk`。
- **未做/边界**：API34 完成完整 UI/交互；API30 只完成新双包运行语义（布局不完整）；
  Android 8/API24、arm64/armeabi 真机与实体手机未运行。无 AI 小包仍编译
  `AutoRunService.java` 类（共享 Java 源），但 manifest 移除了服务声明与相关权限，
  界面也不会调用；hell 规则必需的 `AdversarialSpawner`/局面评估保留，这不是走棋 AI。
  新建 `AutoRunService` 的编译类留在 dex 属于已知精简边界，不能宣称 APK 内完全不存在
  该类。

## 构建验证（2026-12-27，历史）

### M7 初版构建（历史记录）

- `android-build.ps1` **BUILD SUCCESSFUL**（Gradle 8.11.1、AGP 8.7.2、offline）。
  APK 已复制到 `E:\DeepSeekProjects\_tmp\AI-2048-2\evidence\AI-2048-2-debug.apk`。
- APK：2,098,437 B，SHA256
  `1dcfa14b88dfd7dca12aa0c5304b80ae2a194594a9fdc5d5bf0ed477d563fa6c`，
  applicationId `com.ai2048.workbench`、versionName `0.1.0`、debuggable、
  minSdk 24 / targetSdk 35，arm64-v8a/armeabi-v7a/x86_64 三个 `.so`。
- `apksigner verify`：v2 签名通过（debug 证书）；manifest 没有 INTERNET 权限。
- APK 内 `assets/web/` 与 `web/` 同步清单一致（11 个文件，旧 UI 的 CSS/JS/音效）。
- APK 内导出符号确认：`Java_com_ai2048_workbench_NativeBridge_nativeCreate`、
  `_nativeRequest`、`_nativeDestroy`。
- **浏览器侧原生桥接的粘合测试**（不是 Android 真机）：Chrome 注入一个
  `AI2048Native.send` 假桥，将同协议请求转发给 host 并回调
  `__ai2048NativeOnMessage`；旧 UI 默认困难+最强、hard Policy AI 单步、撤销、
  hell adversarial AI 单步全部 PASS。日志 `evidence/web-ui-native-bridge-glue-cdp.log`。

### 首轮前端修复构建（0f11f05，历史）

- 资源同步：`sync-web-assets.ps1` 同步 11 个 web 资产并写 manifest；
  `android-build.ps1` **BUILD SUCCESSFUL**（Gradle 8.11.1 / AGP 8.7.2，offline，
  debug）。
- APK：`android/app/build/outputs/apk/debug/app-debug.apk`，**2,169,301 B**，
  SHA-256 `3c4a807fd4e102c745b81620753df2a81b9d24eeb1d40d04f05da70d37b2d397`；
  备份到 `evidence/AI-2048-2-ui-fix-debug.apk`（旧版
  `evidence/AI-2048-2-debug.apk` 原样保留）。
- `apksigner verify --verbose --print-certs`：**Verifies**，仅 v2 debug 签名
  （`CN=Android Debug`）；`aapt2 dump badging`：`com.ai2048.workbench` 0.1.0、
  targetSdk 35、ABI `arm64-v8a/armeabi-v7a/x86_64`，无 `uses-permission`（因此无
  INTERNET 权限）。
- 构建告警修正：Android NDK clang 的 `-Werror` 对 bench-only 实验类
  `HardHybridAdvisor` / `TdlAdaptiveAdvisor` 报未使用字段/常量。只给
  `config_`、`kDirections` 加 `[[maybe_unused]]`，不改变生产 AI 路由或行为。

### 下拉点击修复构建（2f7db56，历史）

- `sync-web-assets.ps1` 同步更新后的 11 个 web 资产；`android-build.ps1` 再次
  **BUILD SUCCESSFUL**（Gradle 8.11.1 / AGP 8.7.2，offline debug）。本轮只改共用
  HTML/CSS/JS 与同步资产，Android 原生 Java/C++ 未改。
- 最终 APK：`android/app/build/outputs/apk/debug/app-debug.apk`，**2,169,301 B**，
  SHA-256 `f79d9ceea0f23e0f3a8fec4e43b9a68921382f4e939291dd2f382c8685db89ff`；
  备份到 `evidence/AI-2048-2-dropdown-fix-debug.apk`（首轮
  `evidence/AI-2048-2-ui-fix-debug.apk` 与更早的 APK 备份均保留）。
- `apksigner verify --verbose --print-certs`：**Verifies**，v2 debug 签名
  （`CN=Android Debug`）；包名、版本、ABI 与首轮一致。

### 前端工程化升级构建（caae4bf，历史）

- `sync-web-assets.ps1` 同步 **12 个** web 资产（新增 `js/select-menu.js`）；
  `android-build.ps1` **BUILD SUCCESSFUL**（Gradle 8.11.1 / AGP 8.7.2，offline
  debug）。本轮 Android 原生 Java/C++/JNI 未改，只更新同步后的 Web 资源。
- 最终 APK：`android/app/build/outputs/apk/debug/app-debug.apk`，**2,169,375 B**，
  SHA-256 `301c46c6c52a60ff019516731d89663468d92134eca325d4e2e816dae433d6da`；
  备份到 `evidence/AI-2048-2-frontend-upgrade-debug.apk`（更早的 APK 备份保留）。
- `apksigner verify --verbose --print-certs`：**Verifies**，v2 debug 签名
  （`CN=Android Debug`）；包名/版本/ABI 不变。

### Android 图标与启动崩溃修复后的最终构建（c178ea5，2026-12-28）

- **图标根因**：APK 的 `android:icon` 曾指向新建的 `res/drawable/ic_launcher.xml`
  （蓝色几何矢量图），与旧项目/桌面 `assets/icon/ai2048.ico` 的橙底“2048”设计不一致。
  现已改回 `@mipmap/ic_launcher` + `android:roundIcon="@mipmap/ic_launcher"`，恢复
  5 个密度的 `ic_launcher.png` / `ic_launcher_foreground.png`、adaptive icon XML 与
  `ic_launcher_background` 颜色；重新生成的图标与旧仓库资源逐字节一致。占位蓝色矢量
  已删除，图标生成脚本 `tools/make-icon.ps1` / `tools/make-android-icon.ps1` 已带回仓库。
- 构建：`sync-web-assets.ps1` 同步 12 个 Web 资产后，`android-build.ps1`
  **BUILD SUCCESSFUL**。最终 APK：`android/app/build/outputs/apk/debug/app-debug.apk`，
  **2,170,251 B**，SHA-256
  `599f1d534ada7d49eedafd6d1a3560783ca20b0062c05e72fb5a1b7f539b33c9`；备份到
  `evidence/AI-2048-2-android-fix-debug.apk`（更早的 APK 备份保留）。
- `apksigner verify`：**Verifies**，v2 debug 签名；`aapt2 dump badging` 的
  application-icon 已为 `res/mipmap-anydpi-v26/ic_launcher.xml`，三个 ABI 和
  INTERNET 权限状态不变；`zipalign -c -P 16 -v 4` 通过（原生库 16 KB 对齐）。

### Android AI 回退与 Debug 引擎优化（2026-12-28，第一阶段）

> 注：本节是第一阶段记录。随后用户反馈分数下降，已把 hard 最强无权重回退恢复为
> Policy d3，并在最终版本中把 Android 标准/简单/困难改为打包 TDL 量化权重；最终
> 结果见下一节。下表中的“临时 d2”数字仅保留历史对照，不是当前路由。

- **标准难度不可用的根因**：`GameSession::ComputeAi` 对 `std-v1` 只尝试
  `Tdl2048Advisor::Create`，创建失败一律返回 `ai_unavailable`；Android 的
  `NativeBridge` 以空权重路径创建 session，因此标准难度任何强度都不可用。现改为与
  easy/hard 一致的第一方回退：标准/简单/困难无权重时使用 PolicyExpectimax（三个
  难度均为 1/2 层；回退不再使用 3 层，以保证手机交互速度）；有 TDL 权重（桌面
  `--weights`）时仍走原来的
  TDL 2/3/4p 路由。回退棋力弱于 TDL，规则/种子/最高分口径不变。
- **困难极慢的根因**：Gradle Debug 变体只传 `-g`，`compile_commands.json` 显示
  `policy_expectimax_advisor.cpp`、`hell_exact_advisor.cpp`、`game_session.cpp`、
  `core/*.cpp` 等 18 个首方引擎编译单元全部没有优化；只有 `jni_bridge.cpp` 带
  `-O2`。已在根 `CMakeLists.txt` 给 `ANDROID` + `CONFIG:Debug` 的
  `ai2048_compile_options` 接口加 `-O2`，所有引擎库继承，保留 `-g` 与断言。
  `tests/android-shell.test.mjs` 加静态回归；最终 `compile_commands.json` 中 18 个
  引擎单元全部为 `-g ... -O2`。注意 Android Debug APK 不是 System WebView 的 JS
  慢，也不是手机 CPU 单独造成。
- **Android 14 API34 x86_64 模拟器实测**（同一 AVD、同一 seed 12345、WebView
  DevTools 原生协议计时；修复前日志 `android-ai-bench-*-before-opt.log`，最终
  `android-ai-bench-*-final2.log`）：

  | 对局/强度 | 位置 | 修复前 | 第一阶段 APK |
  |---|---|---:|---:|
  | hard + 最强（修复前 Policy d3 → 最终回退 d2） | score 0，14 空格 | 933.6 ms | **5.9 ms** |
  | hard + 最强（修复前 Policy d3 → 最终回退 d2） | score 2004，7 空格 | 326.9 ms | **4.9 ms** |
  | hard + 中等（Policy d2） | score 0 | 15.1 ms | **5.0 ms** |
  | hell + 最强（HellExact d6） | score 0 | 60.4 ms | **20.1 ms** |
  | hell + 最强（HellExact d6） | score 2072，6 空格 | 57.8 ms | **18.6 ms** |
  | normal + 中等（无权重回退） | score 0 / 2004 / 6008 | `ai_unavailable` | **4.5 / 4.8 / 4.0 ms** |

  `normal` 三档回退均返回 `policy-expectimax-1/2`；`expert` 与 `standard` 同为 2 层。
  回退层数调整见上一节：无 TDL 权重时三个难度统一只用 1/2 层，桌面有 TDL 权重的
  hard 最强仍为 TDL 3p（194k 基线不变）。真实 UI 复验：标准难度 + 中等强度 +
  seed 12345，tile `2,4` → `2,2,4`、notice 隐藏、channel=native；hard+最强首步
  UI 也完整走子，日志 `android-final2-standard-ui.log`、
  `android-final2-hard-expert-ui.log`。
- **自动演示的剩余耗时不在 AI**：最终 hard+最强 + 测试档在 API34 软件渲染模拟器上
  约 3.2 步/秒（AI 回调标识全为 `policy-expectimax-2`，单步 AI 5.9 ms），而同一套
  前端 + host 在桌面 Chrome 上约 **99 步/秒**；在模拟器里把 `#tiles` 层
  `display:none` 后升到约 7.85 步/秒。说明剩余耗时来自 Android 模拟器的
  WebView/软件渲染，不是 AI 搜索或 JS 规则；真机未验证。日志
  `android-final-hard-expert-auto-test2.log`、`desktop-final-hard-expert-auto-test.log`、
  `android-final-auto-render-hidden.log`。
- **第一阶段构建**：`sync-web-assets.ps1` 同步 12 个资产后，`android-build.ps1`
  **BUILD SUCCESSFUL**（offline，44s）。APK
  `android/app/build/outputs/apk/debug/app-debug.apk`，**1,856,315 B**，SHA-256
  `f9d6df99808d8937f3b55bcd140bc5ac53f0db4a2ed990142a9eac0efd6ee467`；备份
  `evidence/AI-2048-2-android-ai-fix-debug.apk`。`apksigner verify`：**Verifies**，
  v2 debug 签名；3 ABI、无 INTERNET、12 个 web 资产同步、16 KB 对齐通过。

### Android 压缩 TDL 权重打包（2026-12-28，最终）

- **用户批准**：标准/简单/困难需要达到桌面级分数；把 TDL 权重打包进 APK（约 69 MB），
  而不是继续使用弱 Policy 回退。**hard 最强无权重回退恢复为 Policy d3**（撤销临时
  d2 降级）；标准/简单回退仍为 1/2 层。
- **权重资产**：`tools/quantize-tdl-weights.py` 把 805,306,497 B 原始
  `4x6patt.w` 的 4 个值表按 block=16 量化为 int8，得到 83,886,172 B 的
  `AI2048Q2` 打包资产，SHA256
  `188c53b621070a4a405870d6f9540d7374482605498b21e6c9ffcf5a8ea20cce`。APK 内该资产
  压缩后 60,655,722 B；`scripts/android-build.ps1 -TdlWeights` 把它复制到
  `android/app/src/main/assets/weights/4x6patt-q8-b16.bin`（gitignored）。
- **加载与编译**：JNI 接收 `AssetManager`；`LoadAndroidAssetWeights` 流式读取资产，
  按 block scale 反量化为 float32 值表并构造 4x6patt 特征。首次 AI 请求在原生工作
  线程懒加载（API34 模拟器约 0.8–1.1 秒）；常驻权重约 268 MB。Android 下
  `ai2048_tdl2048_bridge` 也构建并链接，Debug 加 `-O2`；编译定义
  `NOSHM`/`PREFER_GENERAL_INSTRUCTIONS`，并放宽 libc++ 的 `-Wno-invalid-specialization`。
  上游仅一处 `constexpr` 构造改为非 constexpr 以通过 Android Clang（MIT 原文件，
  详见 `docs/THIRD_PARTY.md`）。
- **量化权重 100 局基准（桌面 CLI 直接加载打包资产，seeds-v1-100）**：
  - 标准 2-ply：均分 **380,151**（原 805MB 权重 393,240.56），中位 377,866；
  - 简单 2-ply：均分 **411,120**（原权重 449,015），中位 388,292；
  - 困难 3-ply：均分 **189,152**（原权重 194,382.08），中位 171,456；
  - 这些已覆盖用户要求的“标准 30 多万、简单 40 多万”；困难仍是 TDL 3p 量级
    （250k 目标历史上就未达成）。
- **Android 14 API34 实测**：路由标签 normal=2p/3p/4p、easy=1p/2p/2p、
  hard=1p/2p/3p；首次 TDL 请求含加载约 0.8–1.1 秒，之后 1–3p 约 3–8 ms/步。
  standard 2-ply 全程 seed 12345 通过 App/JNI 得到 **333,968**，与桌面加载同一打包
  资产的 **333,968** 完全一致；标签仅 `tdl2048+2p`。standard 3-ply 首步约 7 ms，
  4-ply 首步约 0.25–0.30 秒（初盘 14 空格；之后约 20–31 ms）。日志
  `evidence/android-tdl-route-labels.log`、
  `evidence/android-tdl-final-fullgame-seed12345.log`（最终 APK 复跑，333,968）、
  `evidence/android-tdl-normal-bench-opt.log`、`evidence/tdl-packed-q8b16-*-100.json`。
- **最终构建**：`sync-web-assets.ps1` 同步 12 个 Web 资产后，
  `android-build.ps1 -TdlWeights <packed.bin>` **BUILD SUCCESSFUL**（offline debug）。
  APK `android/app/build/outputs/apk/debug/app-debug.apk`，**69,228,515 B**，SHA-256
  `9e832e17047bde8efe078bf5150e55eac08d39aa66201d33eb128bea5c61e118`；备份
  `evidence/AI-2048-2-android-tdl-bundle-debug.apk`。`apksigner verify`：**Verifies**，
  v2 debug 签名；3 ABI、无 INTERNET、12 个 Web 资产同步；APK 内
  `assets/weights/4x6patt-q8-b16.bin` 为 deflate 压缩条目（60,655,722 B）。

### 设置/对局记忆、后台自动演示与最终 APK（2026-12-28，4ca59c2）

- **最终构建**：`scripts/sync-web-assets.ps1` 同步 **13** 个 Web 资产后，
  `android-build.ps1 -TdlWeights <packed.bin>` **BUILD SUCCESSFUL**（offline debug，日志
  `evidence/android-assemble-persistence-final.log`）。最终 APK
  `android/app/build/outputs/apk/debug/app-debug.apk`，**69,228,589 B**，SHA-256
  `8917327dccda73efcf4711211ec0c5ad1216467be243c5742c2ae32d4550dbec`；备份
  `E:\MyGithubProjects\AI-2048\v 0.1.1\AI-2048-2-ui-fix-debug.apk` 和
  `evidence/AI-2048-2-android-memory-service-debug.apk`。与上一轮 TDL 包相比只新增
  设置/对局记忆、Android 后台保活、规则弹窗说明和相应测试，4×4 规则/权重/路由未改。
  `apksigner verify` 为 Verifies（v2 debug、1 个签名者）；APK 内 13 个 Web 资产条目、
  权重条目压缩后 60,655,722 B；取证日志 `evidence/android-final-apk-verify.log`。
- **Android 14（API 34，WebView 113）**：
  - 最终 APK 覆盖安装后 `am force-stop` 再冷启动，恢复 seed `12345`、难度 `hell`、
    强度 `standard`、速度 `fast`、分数和 tiles，AI auto 为暂停；日志
    `evidence/android-final-apk-restore.log`。
  - 最终包设 easy/beginner/test、seed 12345、自动演示：屏幕超时设为 10 秒，12 秒后
    `mWakefulness=Awake`、`mHoldingDisplaySuspendBlocker=true`，`AutoRunService`
    `isForeground=true foregroundId=2048`，通知文本为“AI 自动演示运行中，点击返回游戏”；
    停止后服务消失；日志 `android-final-service-start.log`/`after12s.log`。
  - 同一轮（相同存档/服务代码、最终文案之前的构建）的扩展测试：设置 easy/beginner/test
    与 seed 12345，force-stop 后分数 16、tiles/5 步存档恢复；地狱设置和一步存档恢复；
    自动演示中分数 23,188 / 1,125 步被 force-stop 后恢复为 23,188 / 1,124 步、auto
    暂停。Home 后台 20 秒 score 1,440→22,624；息屏 20 秒 score 23,452→51,320。
    日志 `android-persistence-*.log`、`android-service-*.log`、`android-sleep-*.log`。
- **Android 11（API 30，WebView 83）**：
  - 最终 APK 可安装/冷启动，`MainActivity` 保持 resumed，无 `FATAL EXCEPTION`；日志
    `evidence/android-api30-final-start.log` 和 `android-api30-final-logcat.log`。
  - 设置 easy/beginner/test、seed 12345，手动走到 score 20（tiles 含 8）后
    `am force-stop` 再启动，设置、种子、分数与 tiles 一致，auto 暂停；日志
    `android-api30-persistence-before-restart.log`/`after-restart.log`。
  - AI 自动演示时前台服务通知存在，屏幕超时 10 秒后 19 秒仍为 Awake、score 3,916；
    Home 后台 15 秒后回到前台 score 4,520 / 373 步且 auto 仍 active；息屏 15 秒后
    score 4,984→6,428；停止自动演示后服务消失。日志
    `android-api30-service-start.log`、`android-api30-keepawake.log`、
    `android-api30-background-after.log`、`android-api30-sleep-before.log`/`after.log`。
  - API 30 老 WebView 的现代 CSS 渲染仍不完整；以上通过 WebView DevTools 读取 DOM/JS 状态
    和系统 `dumpsys` 取证，证明启动、记忆/恢复、保活与后台继续运行，不代表完整视觉验收。
- **KIT（最终）**：`scripts/kit-check.ps1 -Config both` 退出码 0；69 个首方文件 format、
  两套 60/60 CTest、4 个负例、9 个 Web 脚本语法、5 个 Node 测试文件、13 个 Web 资产同步
  全部通过；日志 `evidence/kit-check-memory-desktop-final.log`。

## Android 模拟器运行期验证（API 35，2026-12-27）

- 环境：Android Emulator 37.4.5 + WHPX 加速；AVD `ai2048_test`（Android 15 / API
  35，x86_64，无窗口，`-gpu swiftshader_indirect -no-audio`）；1080×2400 /
  density 420；WebView `124.0.6367.219`。启动命令：

  ```powershell
  $env:ANDROID_SDK_ROOT = 'D:\Codex Tools\Android'
  & 'D:\Codex Tools\Android\emulator\emulator.exe' -avd ai2048_test `
    -no-window -no-audio -no-boot-anim -no-snapshot `
    -gpu swiftshader_indirect -memory 2048
  ```

  结束用 `adb emu kill`。
- 安装/启动/离线：`adb install -r app-debug.apk` → `Success`；`am start -n
  com.ai2048.workbench/.MainActivity` 后页面从
  `https://appassets.androidplatform.net/assets/web/index.html` 加载，`window.AI2048`
  存在、`aiChannel()` 为 `native`、错误条隐藏、初始两格正常渲染。
- Edge-to-edge/刘海：修复前截图 `evidence/android-ui-before.png` 中状态栏时间/图标
  压住标题与最高分框；加入 insets padding 后 `evidence/android-ui-fixed.png` /
  `android-ui-final.png` 中桃色状态栏与游戏内容分区清楚，标题、最高分、两行控件和
  棋盘完整可见。最终干净启动截图：`evidence/android-ui-final.png`。
- 自定义下拉：用 `adb shell input tap` 真实触摸难度控件后，WebView DOM 报告
  `#ctl-difficulty .ctl-menu hidden=false`、`ctl open`，4 个选项且当前“困难”选中；
  再真实触摸“地狱”后 `difficulty.value=hell` 且菜单 `hidden=true`。展开截图：
  `evidence/android-ui-dropdown-open.png`（深棕面板、青绿选中高亮）。
- 大分数：通过 WebView DevTools 注入超长分数 `526044` / 最高分 `1260444` 并触发
  resize 后，WebView 实际视口 412 CSS px 下两数均为 24px 字号，
  `scrollWidth == clientWidth == 112`，`scoreClipped=false`、`bestClipped=false`；
  日志 `evidence/android-ui-check.log`。
- 原生 AI：真实触摸“AI下一步”，tile 数 2→3、无 notice 错误、`aiChannel=native`。
- 静音：真实触摸音量按钮，`aria-pressed` false→true→false；运行期对
  `AudioContext.prototype.createOscillator/createBufferSource` 注入计数探针后，静音时
  真实触摸“AI下一步”tile 2→3 但音频节点增量为 0；取消静音后再次触摸“AI下一步”，
  tile 3→4，创建 2 个 oscillator + 1 个 buffer source，`AudioContext.state=running`。
  日志 `evidence/android-audio-probe.log`。模拟器以 `-no-audio` 启动，**没有用人耳
  确认扬声器输出**；上述是实际 WebView 运行期调度证据。

### 下拉真实鼠标修复后的补充回归（2f7db56）

- `adb install -r` 覆盖安装首轮 APK（**Success**）后冷启动，加载到新脚本
  （三个控件均有 `aria-controls`、选项有稳定 id）。`adb shell input tap` 逐个真实
  触摸难度/强度/速度：菜单展开、选项列表与原生 `<select>` 一致，选择后值写回并关闭；
  难度选“地狱”后 `value=hell` 且开始新局，强度/速度选择后恢复原值。触摸菜单期间
  tile 数保持 2，不触发走子。日志 `evidence/android-dropdown-touch.log`，展开截图
  `evidence/android-dropdown-open-after-fix.png`。
- 在 WebView DevTools 中对难度控件派发鼠标指针 press/release：菜单正常打开，点标题
  外部正常关闭，无运行时异常；证明此前只在桌面真实鼠标暴露的 pointer capture 路径
  在 Android WebView 也已修复。日志 `evidence/android-dropdown-mouse-check.log`。
- 覆盖安装后复跑大分数/静音：412 CSS px 视口下 `526044` / `1260444` 仍 24px 无裁切；
  真实触摸音量按钮 `aria-pressed` false→true→false。日志
  `evidence/android-ui-check-dropdown-fix.log`。

### 前端工程化升级后的补充回归（caae4bf）

- `adb install -r` 覆盖安装 2f7db56 APK，冷启动后加载到拆分后的前端：三个控件均
  `data-menu-ready=1`，有 `aria-label` / `aria-controls`。真实 `adb shell input tap`
  逐项打开难度/强度/速度并选择/恢复，菜单展开期间 tile 数保持 2；难度选“地狱”
  写回并开始新局。WebView DevTools 鼠标指针 press/release 同样能开合、点外关闭。
  日志 `evidence/android-dropdown-touch-web-upgrade.log`、
  `android-dropdown-mouse-web-upgrade.log`。
- 大分数与静音复跑：412 CSS px 下 `526044` / `1260444` 均 24px、无裁切；真实触摸
  静音按钮 `aria-pressed` false→true→false。日志
  `evidence/android-ui-check-web-upgrade.log`。
- Android 端仍只有 API 35 x86_64 模拟器证据，无真机；无窗口 `-no-audio` 仍无法
  验证可听声音。上述限制与 2f7db56 阶段相同。

### Android 11 启动崩溃复现与修复（2026-12-28，c178ea5）

- **用户真机反馈**：安装后启动器图标不对，且打开时手机出现错误弹窗后退出。状态栏
  图标修复见上节；崩溃在 Android 11 / API 30 x86_64 模拟器上稳定复现：旧 APK
  （`301c46c6…33d6da`）启动直接 `FATAL EXCEPTION`：
  `java.lang.NullPointerException: Attempt to invoke ... DecorView.getWindowInsetsController()
  on a null object reference`，栈落在
  `PhoneWindow.getInsetsController` → `MainActivity.applySystemBarStyle`（原第 130 行）
  ← `MainActivity.onCreate`（原第 72 行）。日志
  `evidence/android-api30-launch.log`。
- **根因**：`MainActivity.onCreate()` 在调用 `setContentView(rootView)` 之前就执行
  `applySystemBarStyle()`。Android 11 的 `PhoneWindow.getInsetsController()` 在
  DecorView 尚未创建时会直接 NPE；API 28 走 legacy 分支不调用它，API 34/35 该行为
  已不触发，所以之前的 API 35 模拟器测试没有发现。日志确认这是应用自身代码缺陷，
  不是手机型号问题。
- **修复**：先 `setContentView(rootView)` 安装 DecorView，再 `applySystemBarStyle()`，
  最后 `requestApplyInsets()`；`NativeBridge` 构造与错误回退仍在独立 try/catch 内。
  `AppTheme` 的 window/status/navigation 颜色改回原版桃色 `#CF8571` 并启用深色状态栏
  图标，避免旧版 Android 的非 edge-to-edge 状态栏变成深色。`tests/android-shell.test.mjs`
  新增静态回归：检查 setContentView 先于 applySystemBarStyle 且只调用一次，并检查
  launcher icon 资源链与各密度尺寸；KIT 的 Web 测试从 3 个增加到 4 个。
- **修复后验证**（同一 API 30 AVD、覆盖安装）：
  - `am start -W` 返回 Activity 为 `MainActivity`，最终 `ResumedActivity` 仍是它；
    logcat 无 `FATAL EXCEPTION` / `AndroidRuntime.*FATAL`，日志
    `evidence/android-api30-after-crashfix.log`，截图 `android-api30-fixed.png`。
  - Android 7（API 24）和 Android 9（API 28）也能启动，不再因缺失 DecorView 崩溃；
    旧系统自带的 WebView 版本很老（API 28 为 66，API 30 为 83），缺少现代 CSS
    `aspect-ratio` / flex gap 等，页面布局不完整，需更新系统 WebView；这不是本次
    新增的启动崩溃。API 30 的旧 APK 崩溃、修复后不崩溃的对照已保留日志。
  - Android 14（API 34，WebView 113）和 Android 15（API 35，WebView 124）上完整
    渲染。API 34 截图 `evidence/android-api34-final.png`；API 34 验证了下拉菜单、
    DevTools 鼠标指针、大分数自适应、真实触摸“AI下一步”tile 2→3 且
    `aiChannel=native`，日志 `android-api34-dropdown-mouse.log`、
    `android-api34-ui-check.log`；API 35 日志 `android-api35-after-crashfix.log`、
    `android-api35-ui-check-final.log`。启动器图标截图
    `evidence/android-api35-launcher-apps.png` 显示为橙底“2048”。
- **旧 WebView 语法补丁**：API 28 的 WebView 66 曾对 `??` / `?.` 报
  `SyntaxError: Unexpected token ?`。已将前端 4 处可选链/空值合并和
  `replaceChildren()` 改成旧语法兼容写法；当前 API 28 不再报 SyntaxError。旧 WebView
  仍受现代 CSS 限制，完整 UI 需要较新的系统 WebView（实测 API 34/35 可用）。

## 未完成/未验证（如实）

- 没有在用户真机上采集到 `adb logcat`；用户报告的启动崩溃已在 Android 11（API 30）
  模拟器复现并修复，最终 APK 又在 API 30/34 验证了启动、记忆/恢复与后台服务，但仍需
  用户在真机覆盖安装确认。arm64-v8a/armeabi-v7a 已编译进 APK 但未实机运行；没有做
  Android 真机与 Windows 的同种子逐局对拍。
- AC-007 的设备运行期已补到：安装/启动/离线资产/真实触摸/原生 AI/edge-to-edge；
  已做 standard 2-ply seed 12345 的 Android App 打包权重 vs 桌面同打包资产逐局对拍
  （**333,968 = 333,968**）；其他 ruleset/强度/种子的系统对拍仍未大规模运行，真机
  差异也未验证。
- Android 模拟器启动矩阵：API 24、28、30、34、35；完整 UI/交互验证在 API 34（WebView
  113）和 API 35（WebView 124）。最终 APK 的 API 30 记忆/后台验证通过 DevTools 读取运行
  状态完成；API 24/28/30 的旧系统 WebView 页面仍无法完整排版，真机上应使用较新的 Android
  System WebView。这不影响已修复的 API 30 启动崩溃和新功能运行语义。
- **记忆/后台的边界**：只有一个活动存档槽，新局会替换旧局、结束的局会清当前存档；
  Android 13+ 通知权限被拒时前台服务仍运行，但通知可能只在系统任务管理器/通知设置中
  可见。后台依赖前台服务，系统/厂商强省电策略、用户从最近任务划掉（`onTaskRemoved`）
  或 force-stop 会停止运行；这些情况只保证下次启动恢复到上次成功保存且 AI 暂停。
  API 30/34 的自动演示验证是 x86_64 软件渲染模拟器，真机耗电、发热、厂商后台策略和
  ARM 性能未验证。
- 无窗口 `-no-audio` 模拟器无法验证实际可听声音；静音状态与音频节点调度已验证，
  仍建议在真机上用耳朵确认音量/鼓声输出。
- Android TDL 已可用，但使用的是 **8-bit 分块量化权重**（83,886,172 B raw / APK 内
  60,655,722 B 压缩资产，加载后约 268 MB 内存）；APK 约 69 MB。已验收仅 API34
  x86_64 模拟器上的标签、计时和 standard 2-ply 整局对拍；arm64-v8a/armeabi-v7a
  真机性能、内存压力、首次加载体验和所有模式的完整分数仍未实机验证。标准“最强”
  = TDL 4-ply，模拟器初盘约 0.25–0.30 秒/步，比 easy/hard 慢。
- 不把桌面 Chrome 的模拟桥接日志当作 Android 运行证据；本轮另有上面的真实
  emulator 日志与截图。
