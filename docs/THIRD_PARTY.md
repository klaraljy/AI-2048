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
| 项目内目录 | `third_party/tdl2048/`（上游文件未修改；不含 `.git`） |
| 集成方式 | `src/ai/tdl2048_upstream_bridge.cpp` 在独立 TU 中 `#include` 上游 `2048.cpp` 并将 `main` 宏改名；上游源码保持原样 |
| 编译定义 | `COMMIT_ID=a99f620`；上游文件该 TU 的 warning 已隔离（`-w`），桥接层由第一方 API/测试验证 |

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
- 旧仓库 `E:\DeepSeekProjects\AI-2048`：只读、不修改、不复制产品代码；不关联 remote。

## 记录规则

新增/升级任何依赖或权重前：
1. 记录 URL、固定 tag/commit、许可证、文件大小；
2. 下载后计算 SHA256（大权重至少核对官方 LFS/模型卡提供的 hash）；
3. 权重/大表只进 `E:\DeepSeekProjects\_tmp\AI-2048-2\`，不得提交；
4. 首次运行记录实际内存/速度；不把静态估值当实测。
