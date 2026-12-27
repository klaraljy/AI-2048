# Android 离线壳（M7）

## 设计

- `android/app/src/main/java/com/ai2048/workbench/MainActivity.java`：系统 `Activity` +
  WebView；不依赖 AndroidX/网络。`shouldInterceptRequest` 把
  `https://appassets.androidplatform.net/assets/web/...` 映射到 APK 的
  `assets/web/...`，页面用本地 HTTPS 虚拟源，localStorage/模块/音频正常。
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
  错误。easy/hard PolicyExpectimax 与 hell AdversarialAdvisor 为第一方 C++，
  离线可用。Android TDL 适配为 M7 未完成项。

## 构建

本机工具：

- Android SDK：`D:\Codex Tools\Android`（platform 35、build-tools 35.0.0、NDK
  `29.0.14206865`、CMake 3.31.6）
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

## 未完成/未验证（如实）

- `adb devices` 为空；本机没有安装 emulator / system image，且 CPU 虚拟化扩展
  未暴露。**没有 APK 在 Android 设备/模拟器上安装、启动、触屏或离线运行的证据**。
- 因而 AC-007 的 E4 运行期部分仍未关闭：JNI 实际调用、WebView 资源加载、JNI 与
  桌面同种子逐局对拍需要设备/模拟器后补跑。当前仅完成 E3 构建/静态/模拟桥接。
- 标准 TDL2048+ 在 Android 上仍不可用（权重/上游兼容性范围），已让 UI 显示明确错误。
- 不把模拟桥接日志当作 Android 运行证据；不伪报。
