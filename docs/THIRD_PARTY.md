---
id: AI2048-2-THIRD-PARTY
version: 0.1.0
status: Active
owner: klaraljy
stage: S4
last_verified: 2026-12-26
related: ADR-001-technology-stack.md, REQUIREMENTS.md, IMPLEMENTATION_PLAN.md
---

# 第三方与权重清单（S4）

本文件记录已实际引入的第三方源码/权重/测试依赖。未在表中的依赖不得擅自加入。

## TDL2048+（标准 AI 主线）

| 项 | 值 |
|---|---|
| 上游 | https://github.com/moporgic/TDL2048 |
| 引脚 commit | `a99f620aec0d30a75943a4c9646743f1f53b0197` |
| 源码归档 | `https://github.com/moporgic/TDL2048/archive/a99f620aec0d30a75943a4c9646743f1f53b0197.zip` |
| 归档 SHA256 | `4FCCDDFF7D627D176A4A3BDE55AA4C7D4808D87C4F7458D0C75A79CFCAC0911E` |
| 许可 | MIT，原文在 `third_party/tdl2048/LICENSE.md` |
| 项目内目录 | `third_party/tdl2048/`（不含 `.git`）；保留 MIT LICENSE.md |
| 集成方式 | `src/ai/tdl2048_upstream_bridge.cpp` 在独立 TU 中 `#include` 上游 `2048.cpp` 并将 `main` 宏改名；桥接层由第一方 API/测试验证 |
| 本地补丁 | **仅一处 Android/Clang 兼容补丁**：`2048.cpp` 的 `expectimax` 构造函数移除 `constexpr`（Android libc++ + Clang 严格要求 literal 类型）；其余逻辑保持上游 `a99f620` |
| 编译定义 | `COMMIT_ID=a99f620`；上游文件该 TU 的 warning 已隔离（`-w`）；Android 另加 `NOSHM`、`PREFER_GENERAL_INSTRUCTIONS` 和 `-Wno-invalid-specialization` |

### 权重 `4x6patt.w`

| 项 | 值 |
|---|---|
| 官方模型卡 | https://huggingface.co/moporgic/TDL2048 （MIT；模型卡声明 released models MIT） |
| 实际下载镜像（本次） | `https://hf-mirror.com/moporgic/TDL2048/resolve/main/4x6patt.w`（指向官方 HF Xet/CAS URL） |
| 文件大小 | **805,306,497 bytes**（约 768 MiB；不是压缩 `.xz` 的大小） |
| SHA256 | `aa5f89ecadb9ff6d5a78db0e3c608826f275089ca6d8fdb71243a195b1fa08f1` |
| 校验 | 与 HF API `tree/main` 返回的 LFS `oid` 完全一致（2026-12-26） |
| 缓存位置 | `E:\DeepSeekProjects\_tmp\AI-2048-2\downloads\4x6patt.w`（不入 Git） |
| 备注 | 官方 README 的 `.xz` 下载地址 HEAD 为 164,834,696 bytes；本次因速度改从官方模型卡镜像取未压缩 `.w` 并标 hash。早期研究报告的“约 256MiB”估值应以此实测大小修正。 |

### Android 打包的量化权重

| 项 | 值 |
|---|---|
| 来源 | 上述 `4x6patt.w` 的四个 2^24 值表（不包含 coherence 训练累加器） |
| 生成工具 | `tools/quantize-tdl-weights.py`（离线、需 numpy；block=16，float32 → int8 + 每块 float32 scale） |
| 打包资产 | `AI2048Q2` 格式，**83,886,172 bytes**；SHA256 `188c53b621070a4a405870d6f9540d7374482605498b21e6c9ffcf5a8ea20cce` |
| 资产位置 | 缓存 `E:\DeepSeekProjects\_tmp\AI-2048-2\downloads\4x6patt-q8-b16.bin`；构建时复制到 `android/app/src/main/assets/weights/`（gitignored） |
| 运行期 | APK 内 deflate 60,655,722 B；首次 AI 请求时流式读取并反量化为 4 张 float32 表，约 268 MB 常驻内存 |
| 质量 | 桌面 100 局（seeds-v1-100）：标准 2p 均分 380,151（原 393,240.56）、简单 2p 均分 411,120（原 449,015）、困难 3p 均分 189,152（原 194,382.08）；Android standard 2p seed 12345 整局 333,968 与桌面同资产一致 |
| 许可 | 原权重 MIT；量化文件为衍生物，许可说明随原权重保留 |

**许可约束**：TDL2048+ 源码及权重均为 MIT；按 `third_party/tdl2048/LICENSE.md` 保留版权/许可声明。不得把 GPL（EGTB/macroxue）或反射/无许可证代码引入版本化源码。

## GoogleTest

| 项 | 值 |
|---|---|
| 版本 | v1.17.0（官方 tag） |
| 来源 | `https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip` |
| SHA256 | `40d4ec942217dcc84a9ebe2a68584ada7d4a33a8ee958755763278ea1c5e18ff` |
| 许可 | BSD-3-Clause（由 FetchContent 的官方源码自带） |
| 引入方式 | CMake `FetchContent`，只在构建目录 `_deps/` 解压；不入 Git |

## 研究/参考（非产品依赖）

- Evil-2048 / c2048 / HardMode-2048 等：只作地狱模式/生成思路研究；未把其源码放入版本化项目。
- 2048EndgameTablebase：GPL-3.0；只允许隔离缓存里的可选上限探针（REQ-008），不进入正式源码。
- 旧仓库 `E:\DeepSeekProjects\AI-2048`（本用户项目，`main@575797a`，MIT）：**只读**，不修改、不关联 remote。
  用户明确纠正后，新项目 `web/` 重新采用旧仓库原版页面设计（`index.html`、`css/style.css`、
  `renderer.js`、`input.js`、`sound.js`、`celebration.js`、`assets/sounds/drum33.wav`）和
  同一图标 `ai2048.ico`；这些文件属于用户自己的设计，不是第三方依赖。新项目只改
  `main.js`/`transport.js`/`config.js` 的状态/AI 接缝，并删除了旧 `game.js`/`rng.js` 的
  JS 规则实现。旧文件与新文件 hash 对比见 `docs/TEST_PLAN.md` TEST-006。

## Gradle Wrapper（仅构建）

| 项 | 值 |
|---|---|
| 工具 | Gradle Wrapper 8.11.1（`android/gradlew*`、`gradle-wrapper.jar`） |
| 生成方式 | 由本机 Gradle 8.11.1 `wrapper` task 生成 |
| 许可 | Gradle / Gradle Wrapper 为 Apache-2.0（仅在构建期使用，不进入运行时逻辑） |
| 备注 | Android Gradle Plugin 8.7.2、NDK 29、CMake、JDK 21 由本机 `D:\Codex Tools` 提供，未复制入 Git |

## 记录规则

新增/升级任何依赖或权重前：
1. 记录 URL、固定 tag/commit、许可证、文件大小；
2. 下载后计算 SHA256（大权重至少核对官方 LFS/模型卡提供的 hash）；
3. 权重/大表只进 `E:\DeepSeekProjects\_tmp\AI-2048-2\`，不得提交；
4. 首次运行记录实际内存/速度；不把静态估值当实测。
