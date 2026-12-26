---
id: AI2048-2-CODING-STANDARDS
version: 0.2.0
status: Approved
owner: klaraljy
stage: S1-R
last_verified: 2026-12-26
related: TECH_RESEARCH.md, ADR/ADR-001-technology-stack.md
---

# AI-2048-2 编码规范

> 状态：**Approved（用户 2026-12-26 批准）**。规则有权威来源，不采用「AI 自己发明的风格」。
> 本文约定的是**目标规范**。实际 `.clang-format`、`.clang-tidy`、CMakePresets 等配置文件只在 S4 实现并实测；在那之前不宣称任何门禁已生效。
> 调研来源编号沿用 `TECH_RESEARCH.md` §3。

## 1. 选定的技术栈与版本

| 项 | 选择（精确 pin） | 说明 |
|---|---|---|
| 语言 | **C++20**，`-std=c++20`，不用编译器扩展 | Google C++ Style Guide 当前也以 C++20 为目标 [S-03]；GCC 13.1.0 支持该模式 [S-05] |
| 编译器 | **MinGW-w64 GCC 13.1.0**（x86_64-posix-seh） | 本机已验证可用的环境；不自动升级。上游已有 GCC 16.2/13.5，升级须另立变更 |
| 构建 | **CMake 3.31.6 + Ninja 1.12.1** | 使用 `CMakePresets.json`；不手工维护多套编译器路径 |
| 格式化 | **clang-format 19.1.0**（`D:\Codex Tools\LLVM\bin\clang-format.exe`） | 精确 pin，避免不同版本格式差异 |
| 静态分析 | **clang-tidy 19.1.0**（同上目录） | 与 clang-format 同版本；见 §3 |
| 单测 | **GoogleTest v1.17.0**（CTest 驱动） | v1.17.0 是旧项目在本机验证过的版本；上游最新 v1.18.0 暂不追赶 |
| 目标 OS | Windows 11 x64 优先 | 编译/运行路径以本机实测定稿；Linux 只作参考算法环境，不作为本机默认 |
| 依赖/上下文 | 标准库优先；不引入无许可或来源不明的代码 | 第三方代码隔离在 `third_party/`（计划名，S3 定稿） |

## 2. 采用的官方/权威规范

| 规范 | 版本/日期 | 来源 | 采用方式 |
|---|---|---|---|
| **C++ Core Guidelines** | living document，2026-12-26 查 | https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines（S-01） | **行为/资源安全/接口设计第一依据**：优先智能指针与 RAII，避免裸所有权、未初始化、手写 new/delete、隐式转换、魔法数字（算法处可显式命名常量或注释来源） |
| **Microsoft: Use the C++ Core Guidelines checkers** | 页面更新 2025-11-05 | https://learn.microsoft.com/en-us/cpp/code-quality/using-the-cpp-core-guidelines-checkers?view=msvc-180（S-02） | 参考其规则族（Arithmetic/Bounds/Class/Const/Lifetime/Owner/Raw/STL/Type/Style 等）和 `gsl::suppress` 的**有理由例外**做法；该检查器是 MSVC `/analyze` 生态，本机主线是 MinGW，故不声称它已在本机启用 |
| **Google C++ Style Guide** | 2026-12-26 查，明确目标 C++20 | https://google.github.io/styleguide/cppguide.html（S-03） | 格式、命名、注释、头文件顺序基线；clang-format `BasedOnStyle: Google` |
| **clang-format style options** | LLVM 文档，2026-12-26 查 | https://clang.llvm.org/docs/ClangFormatStyleOptions.html（S-06） | `.clang-format` 的配置项来源 |
| **clang-tidy** | LLVM 19.1.0 本地工具，文档 2026-12-26 查 | https://clang.llvm.org/extra/clang-tidy/（S-07） | `cppcoreguidelines-*`、`bugprone-*`、`clang-analyzer-*`、`performance-*`、`portability-*` 检查族 |
| **CMake presets** | CMake 4.5.2 文档（本机 3.31.6） | https://cmake.org/cmake/help/latest/manual/cmake-presets.7.html（S-08） | `CMakePresets.json` 的可复现配置入口（S4 实配） |

项目只吸收**可执行、可自动检查**的规则；本文不是对以上长文档的复制。具体偏离必须写明「违反了哪条、为什么、何时复核」。

## 3. 工具契约（计划在 S4 落实为真实配置文件）

| 关注点 | 工具 | 计划配置文件 | 计划命令（S4 实测后写入 AGENTS） | 必须通过 |
|---|---|---|---|---|
| 格式 | clang-format 19.1.0 | `.clang-format` | `clang-format --dry-run --Werror --style=file <第一方 .h/.cpp>` | 零 diff |
| Lint/静态分析 | clang-tidy 19.1.0 | `.clang-tidy` + 生成的 `compile_commands.json` | `run-clang-tidy` 或逐文件 `clang-tidy -p <build-dir> <file>` | 零新告警；例外白名单有记录 |
| 类型检查 | C++ 编译器（C++ 没有独立 type checker） | `CMakeLists.txt` | 构建即检查，`-Werror` 把告警变错误 | Release/Debug 均零告警 |
| 编译告警 | GCC 13.1.0 | `CMakeLists.txt`（第一方 target） | 第一方计划 `-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Werror` | 零告警；第三方隔离 target 规则另记 |
| 构建 | CMake 3.31.6 + Ninja 1.12.1 + GCC 13.1.0 | `CMakePresets.json` / `CMakeLists.txt` | 计划：`cmake --preset windows-release && cmake --build --preset windows-release` | 配置/构建成功；产物可运行 |
| 单元测试 | GoogleTest v1.17.0 + CTest | `tests/CMakeLists.txt`、`CMakePresets.json` | 计划：`ctest --preset windows-release --output-on-failure` | 测试数 > 0、0 失败、0 跳过（除非有记录豁免） |
| 规则对拍/回归 | 项目内 C++ 测试程序 | `tests/`、`benchmarks/`（待建） | 由 S4 的测试计划钉死命令 | 6.5 万行状态/固定种子回归必须过 |
| 集成/端到端 | 无头 CLI 基准程序 | `src/cli/`（计划名） | 固定种子跑批 + JSON/CSV 输出 | 同种子同配置结果逐局一致 |
| 依赖/安全 | CMake FetchContent（锁 tag+commit）+ 人工许可证清单 | `cmake/Dependencies.cmake`（计划名） | 下载后校验 SHA256；构建期离线可复现 | 无未登记依赖；许可/版本/来源可审计 |
| 本地 CI 门禁 | PowerShell/CMake 脚本（计划） | `scripts/`（计划名） | 一键 `format-check → configure/build → clang-tidy → test` | 全绿；无远程推送依赖 |

**说明**：

- 计划文件名/命令名在本阶段只是契约草案；S4 创建时以真实可用为准，并在项目 AGENTS 中写精确命令与工具绝对路径（CMake、clang-format、clang-tidy 不在 PATH）。
- 第三方算法（如 TDL2048）若保留上游源码，**不得**为了让它通过第一方风格而生硬重写或全局屏蔽警告：单独建第三方 target，限定包含路径、隔离编译选项、登记上游 commit/许可；第一方新增封装代码仍受全部门禁约束。
- 不对第一方默认加 `-ffast-math`、`-Ofast` 或 `-march=native`。需要特定指令集（如 AVX2）时只对独立优化 target/file 启用，并以基准结果为依据；**先测量再优化**。
- 不把 `-Wconversion` 等第一方告警全局关闭；个别数值/位运算热点若必须例外，写明规则、理由、到期日并尽量用局部注释。

### 3.1 计划中的 `.clang-format`（S4 建）

```yaml
BasedOnStyle: Google
Language: Cpp
Standard: c++20
ColumnLimit: 100
DerivePointerAlignment: false
PointerAlignment: Left
IncludeBlocks: Regroup
SortIncludes: CaseSensitive
```

这是格式选择，不是正确性的替代品；格式化只改空白/换行，禁止把格式化与行为改动混在同一提交。

### 3.2 计划中的 `.clang-tidy` 基线（S4 校准）

```yaml
Checks: >
  bugprone-*,
  clang-analyzer-*,
  cppcoreguidelines-*,
  performance-*,
  portability-*
WarningsAsErrors: '*'
HeaderFilterRegex: '^(src|include|tests)/'
FormatStyle: file
```

- 先用足够小的第一方示例 target 校准，确认零假阳性后再扩到全项目；不能把「检查没跑起来」当成通过。
- `clang-tidy` 对第三方源码/生成的巨大表数据文件不运行；它们在独立 `third_party/` target 内原样保留。
- 对热路径的 `reinterpret_cast`、位运算、显式窄化等若必须保留，使用指定检查名的局部 `NOLINT` + 理由，或设计层面封装；**禁止**不带检查名的整行 `// NOLINT` 或无理由全局禁用某规则族。

## 4. 代码组织与工程规则

### 4.1 模块边界（S3 架构将细化）

- `src/core`（计划名）：只含 4×4 规则、棋盘/移动/生成/计分；**不依赖 AI、UI、文件系统、网络、线程模型**。
- `src/ai`（计划名）：只依赖 core 的公开接口；不同算法是并列策略/适配器，不复制第二份游戏规则。
- `src/bench` / `src/cli`（计划名）：固定种子、统计、计时、报告；不放算法秘密。
- `tests/`：与 `src` 对应的单测 + 独立慢速参考实现对拍 + 固定种子回归。
- `third_party/`（计划名）：不改上游、不代表第一方风格；每个依赖有来源/版本/许可/校验。
- **依赖方向**：`core ← ai`，`core/ai ← bench/cli`；禁止反向 include，禁止 core 依赖上层。
- 规则是**单一事实源**：AI 搜索、前端、CLI、基准必须调用同一份 `Move`/生成实现；如性能需要查表也必须从这份规则派生并由对拍测试锁定。

### 4.2 命名与文件

- 文件名：`lower_snake_case`；C++ 源 `.cpp`、头 `.h`（相对 Google 的 `.cc` 采用 Windows/CMake 常用扩展，这是本项目明确约定）。测试可 `*_test.cpp`。
- 类型（class/struct/enum/using）：`PascalCase`；函数：`PascalCase`；变量/参数：`snake_case`；类数据成员：`snake_case_`；命名空间：小写。
- 编译期常量：`kPascalCase`；枚举值同常量风格（如 `Direction::kUp`），不用宏定义常量；宏仅用于 include guard/平台兼容并须 `#undef` 或全局唯一前缀。
- 标识符用英文 ASCII；注释解释 **why/不变式/前置条件**，不逐行复述代码；公共头文件的每个函数写清输入范围、返回值含义与失败方式。

### 4.3 错误、边界与数据

- 非法/越界必须显式返回或报错；**禁止静默 clamp/修正**。例如 4-bit 指数上限是设计边界，必须在 API、测试、报告里命名并检测，不能假装支持更大方块后悄悄截断。
- 对可能失败的解析/文件/外部输入返回显式错误；热路径不做异常控制流，异常只用于真正的异常情况。
- 不使用未初始化变量（Core Guidelines ES.20 等）；优先 RAII、`std::unique_ptr`/容器，禁止所有权不明的裸 `new/delete` 与长期裸指针。
- 数值代码的整数宽度/符号显式（`uint64_t`、`int32_t` 等）；混合有/无符号转换要么显式检查要么局部标注理由。
- 绝不把 `Math.random`、时间、线程调度或地址写进游戏规则/搜索决策；随机源由显式、可保存的 PRNG 状态提供。
- 不在日志/提交/权重元数据写密钥、个人路径或隐私数据；日志仅写最小诊断所需。

### 4.4 性能与可复现性

- 先正确后加速：先有独立慢速参考实现和对拍，再有位棋盘/查表/并行/内联等优化；优化不得改变判定口径。
- 不凭直觉并行：本机旧记录显示线程可能变慢；默认单线程确定性基准。并行必须保持每局种子结果与单线程逐局一致，并单独测墙钟/资源。
- 编译器选项分 profile；优化依据来自本机固定种子 A/B 与 profiler；不拿单局高分或极少样本下结论。
- 所有对外成绩必须带：commit、ruleset id、search 配置、种子集版本/哈希、线程数、构建类型、均值/中位/置信或样本量、峰值内存、每步延迟。缺任何一项只能称「开发观察」。
- 权重/大表/下载物放项目缓存 `E:\DeepSeekProjects\_tmp\AI-2048-2\` 或经批准的发布位置；不入 Git，不覆盖用户文件；登记来源 URL、commit/版本、许可证、SHA256。

### 4.5 测试布局

- 单测文件名与被测模块对应；默认 `tests/` 与 `src/` 镜像；测试必须可由 CTest 发现。
- 必须有的层次（S3/S4 细化）：规则单测（移动/合并/得分/终局/生成边界）；对拍测试（慢速数组规则 vs 位棋盘，含全部 65536 行状态）；随机种子回归（同种子逐局同分/同终局）；AI 输出合法性（所有返回方向在真实规则下合法）；基准统计自测（固定输入得到固定统计）。
- 任何 bug 修复必须先有能复现的红检，再改代码变绿；不删能力测试、不放宽断言、不把跳过当通过。
- 真实样本/时间敏感测试与快速单测分开；长跑批不在普通 `ctest` 默认里。

## 5. 执行与变更纪律

- **一次只改一个边界**：不把重构、格式化、行为改动混在一起；新功能/修复从最小垂直切片开始。
- **KIT 先行（用户 2026-12-26 强调）**：S4 的第一个可交付切片必须是可执行的工程护栏套件——真实的 `.clang-format`、`.clang-tidy`、`.editorconfig`（可选）、`CMakePresets.json`、零告警编译设置、GoogleTest/CTest 冒烟测试、一键本地门禁脚本及反例验证。**KIT 本体未落盘并实测前，不写第一方产品代码**；它必须能拒绝不合规的示例代码，而不只是存在一份 Markdown 规范。
- **代码评审/门禁顺序**：`format --dry-run` → configure/build（零告警）→ clang-tidy → unit/differential tests → 基准（影响性能时）。任何一步没跑都必须明确写「未运行」，不得写成通过。
- **例外**：任何关闭检查的 `NOLINT`、`#pragma`、`// clang-format off` 都要有相邻理由和复查日期；全局性例外需用户批准并记入 ADR/项目 AGENTS。
- **实验代码不得混入主线**：原型/探索脚本只留缓存或专门实验目录，不进 `src/`、不入库成为正式能力；要转正先按标准重写并补测试。
- **受控文件**：`AGENTS.md`、计划、需求、架构、规范等的修改按 PROJECT_STANDARD：用户批准、备份、报告 diff。
- **评审时间**：本规范在 S4 首轮实现后复评一次（工具配置真实生效性），之后至少每 3 个月或栈变更时复评。

## 6. 规范依据与偏差记录

- 行为规范：S-01（C++ Core Guidelines）+ S-02（Microsoft 规则族参考）。
- 格式/命名：S-03（Google C++ Style）+ S-06。
- 工具体系：S-07、S-08；版本依据：S-04、S-05、S-09。
- **已知偏差**：① Google 建议 `.cc`，本项目用 `.cpp`（Windows/CMake 约定）；② 不启用 MSVC `/analyze` 作为本地门禁（主线是 MinGW），改用 clang-tidy；③ 精确 pin 的本机工具不是上游最新版（见技术研究 §4）。这些都是明确选择的偏差，不是遗漏。

变更本规范须提交 diff 并等待用户确认；不得由 AI 自行把状态改为 Approved。
