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
- `NativeBridge.java`：注入 `window.AI2048Native`，唯一 JS 接口是
  `send(requestJson)`；每条请求在后台线程调 JNI，回包回到
  `window.__ai2048NativeOnMessage(raw)`。不把规则或 AI 写进 Java。
- `android/app/src/main/cpp/jni_bridge.cpp`：薄 JNI。`nativeCreate` 用句柄表持有
  `std::shared_ptr<GameSession>`，`nativeRequest` 解析同一份协议 JSON 后调用
  `GameSession::HandleBlocking`，`nativeDestroy` 移除句柄；运行中的请求仍持有
  shared_ptr，Activity 销毁不会悬空。
- `GameSession` 与 Windows host 共用（`src/session`、`src/core`、`src/ai`、
  `src/protocol`）；Android 侧不复制规则/AI/协议解析。
- `web/js/transport.js` 自动探测 `window.AI2048Native`，存在时用
  `NativeHostTransport`；请求/响应 JSON 与桌面 WebSocket 完全相同。无原生桥时走
  同源 WebSocket；失败显示错误、不做 JS 规则回退。
- TDL2048+ 权重 `4x6patt.w` **未打进 APK**（805 MB，且上游共享内存实现不适合
  Android libc++）；Android 标准模式请求 TDL AI 会得到明确的 `ai_unavailable`
  错误。easy/hard 无权重时回退第一方 PolicyExpectimax，hell 使用第一方
  AdversarialAdvisor / HellExactAdvisor（真实确定性生成器），离线可用。Android
  TDL 适配仍是 M7 未完成项。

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
& '.\scripts\android-build.ps1'            # 默认 offline debug；-Online 可联网解析
# 产物：android\app\build\outputs\apk\debug\app-debug.apk
```

`android/app/build.gradle` 固定 `applicationId com.ai2048.workbench`、minSdk 24、
targetSdk 35、三个 ABI（arm64-v8a / armeabi-v7a / x86_64）；`aapt2` 用 SDK 的
build-tools 35 本地二进制（`android.aapt2FromMavenOverride`）。CMake 以同一仓库
根 `CMakeLists.txt` 为子目录，设置 `AI2048_BUILD_DESKTOP_TOOLS=OFF`、`BUILD_TESTING=OFF`，
只构建 `ai2048_jni`。

资源同步：`scripts/sync-web-assets.ps1` 递归复制 `web/` 下全部文件到
`android/app/src/main/assets/web/`，删除生成目录里的旧文件，并写
`assets/web-manifest.json`（每文件 SHA256/字节数）。`-Check` 用于 KIT gate 防漂移。

## 构建验证（2026-12-27）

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

### 前端工程化升级后的最终构建（caae4bf）

- `sync-web-assets.ps1` 同步 **12 个** web 资产（新增 `js/select-menu.js`）；
  `android-build.ps1` **BUILD SUCCESSFUL**（Gradle 8.11.1 / AGP 8.7.2，offline
  debug）。本轮 Android 原生 Java/C++/JNI 未改，只更新同步后的 Web 资源。
- 最终 APK：`android/app/build/outputs/apk/debug/app-debug.apk`，**2,169,375 B**，
  SHA-256 `301c46c6c52a60ff019516731d89663468d92134eca325d4e2e816dae433d6da`；
  备份到 `evidence/AI-2048-2-frontend-upgrade-debug.apk`（更早的 APK 备份保留）。
- `apksigner verify --verbose --print-certs`：**Verifies**，v2 debug 签名
  （`CN=Android Debug`）；包名/版本/ABI 不变。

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

## 未完成/未验证（如实）

- 没有 Android 真机；只在 API 35 x86_64 **模拟器**上验证。arm64-v8a/armeabi-v7a
  已编译进 APK 但未实机运行；API 24–29 的 legacy inset 分支只通过编译，未运行测试。
- AC-007 的设备运行期已补到：安装/启动/离线资产/真实触摸/原生 AI/edge-to-edge；
  **Android vs Windows 同种子逐局对拍仍未运行**（TEST-010），真机差异也未验证。
- 无窗口 `-no-audio` 模拟器无法验证实际可听声音；静音状态与音频节点调度已验证，
  仍建议在真机上用耳朵确认音量/鼓声输出。
- 标准 TDL2048+ 在 Android 上仍不可用（权重/上游兼容性范围），已让 UI 显示明确错误。
- 不把桌面 Chrome 的模拟桥接日志当作 Android 运行证据；本轮另有上面的真实
  emulator 日志与截图。
