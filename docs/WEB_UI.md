# Windows 网页端（M6）

## 设计来源

Windows 页面沿用用户在 `AI-2048` 中精心设计的同一套 UI：`index.html`、`style.css`、
`renderer.js`、`input.js`、`sound.js`、`celebration.js` 和用户提供的 `drum33.wav`。
旧仓库只读，不修改、不关联 remote。`web/js/game.js` 与 `rng.js` 的 JS 规则**没有进入
新前端**：页面只渲染 C++ `GameSession` 返回的 snapshot 和动画轨迹。

适配只发生在接缝：

- `web/js/main.js`：`game.step()` / `game.undo()` / `new Game()` 改成异步 host 请求；
  新开一局/撤销/AI 请求加 epoch 与输入锁，避免旧回包污染新状态。
- `web/js/transport.js`：同源 `ws(s)://<host>/ws` 的 JSON 协议客户端；旧的 JS
  LocalTransport 和旧 Android NativeTransport 分支已移除，连不上时明确报错、不回退。
- `web/js/config.js`：旧三档难度数据换成新 std-v1 / easy-v1 / hard-mix-v1 / hell-v1；
  AI 强度保留旧 UI 的「入门 / 中等 / 最强」标签和默认「最强」，映射到新 AI depth；
  速度四档（含测试档）沿用旧 UI。
- 为保持旧动画，C++ `core::MoveTileTrace` 输出与旧 `Game.step()` 同形状的轨迹：
  `moves[] = {fromRow, fromCol, toRow, toCol, exponent, merged}`；`GameSession` 的
  `move` result 包含 `step = {moved, spawned, spawn, moves, gained, overflow}`。
  `renderer.animateMove` 和 `renderer.animateUndo` 本身基本未改。
- 最高分按 ruleset 保存为 `ai2048.best.v2.<ruleset>`；旧 `ai2048.best` 原样保留，
  不混入新记录。默认仍是旧 UI 的「困难 + 最强」。
- `web/js/persistence.js` 负责设置和当前对局的版本化读写；对局只存种子与有效移动序列，
  恢复交给 C++ `GameSession` 重放，前端不保存第二份棋盘/分数真相。

## 启动

桌面快捷方式 **AI-2048-2** 现已指向 `E:\MyGithubProjects\AI-2048\v 0.1.1\desktop\AI-2048-2.exe`
（Win32 GUI 启动器，快捷方式图标取自 exe 内嵌图标），不再经过 `cmd.exe` 或批处理。
双击后：

1. 启动器取得单实例锁；已在运行时不新建 host，而是读取
   `%LOCALAPPDATA%\AI-2048-2\active-url.txt` 并用默认浏览器重新打开现有游戏；
2. 查找同目录的 `ai2048-host.exe`、`web/` 和 `weights/`；权重优先级为
   `AI2048_WEIGHTS` 环境变量（存在且有效时）、`weights/4x6patt.w`（完整权重）、
   `weights/4x6patt-q8-b16.bin`（紧凑权重）；
3. 用 `CREATE_NO_WINDOW` 隐藏启动 host，stdout/stderr 写到
   `%LOCALAPPDATA%\AI-2048-2\host.log`；默认端口 47800，被占用时尝试后续端口；
4. 等待本机 loopback 端口可用后，用默认浏览器打开游戏，并保留托盘图标。左键打开游戏，
   右键菜单可打开或退出；退出会结束隐藏 host 并删除 active-url。

命令行也可直接运行：

```powershell
# 最终桌面包（推荐实际使用；双击包内 AI-2048-2.exe 无命令行窗口）
& '.\scripts\desktop-package.ps1' -Output 'E:\MyGithubProjects\AI-2048\v 0.1.1\desktop' `
  -Weights 'E:\DeepSeekProjects\_tmp\AI-2048-2\downloads\4x6patt.w'

# 开发/排查：批处理或直接运行 host
& '.\start-ai2048-2.bat'
# 或
& '.\build\windows-release\ai2048-host.exe' --port 47800 --web-root '.\web' `
  --weights 'E:\DeepSeekProjects\_tmp\AI-2048-2\downloads\4x6patt.w'
```

脚本/快捷方式：

- `start-ai2048-2.bat`（纯 ASCII，CRLF）
- `tools/launch-ai2048-2.ps1`（`-NoBrowser` 可用于自动化）
- `tools/install-shortcut-ai2048-2.ps1`（默认指向 GUI exe，可 `-Launcher` 指定交付包；
  已生成桌面 `AI-2048-2.lnk`）
- 图标：`assets/icon/ai2048.ico`（与旧项目同 SHA256）

## 旧功能保留

4×4 对局、继续合 2048、方向键/WASD/hjkl、触屏滑动、撤销与旧 UI 的逐格反向滑动动画、
分数/最高分、音效（合成音效 + 鼓声）、规则弹窗、三组选项、AI 提示（「AI 走一步」）、
AI 自动演示与暂停、庆祝烟花、输入锁全部沿用用户设计。

所有模式（含 hell）都有撤销按钮。AI 永不调用 undo；新 AI 的通道为：

- 标准：TDL2048+ 4x6patt expectimax（入门/中等/最强 = 2/3/4 层）；桌面加载完整
  `4x6patt.w`，Android 从 APK 资产加载 8-bit 分块量化权重；只有加载失败或桌面未传
  `--weights` 时才回退第一方 PolicyExpectimax（入门 1 层，中等/最强 2 层）
- easy：有 `4x6patt.w` 时 TDL 1p/2p；hard：有 `4x6patt.w` 时 TDL 1p/2p/3p（最强
  档 3p）；Android 也使用压缩 TDL 权重；权重加载失败时回退第一方 PolicyExpectimax
  （真实 ruleset chance，depth1/2，hard 最强可到 3）
- hell：入门/普通用 AdversarialAdvisor depth1；中等/强/最强用 HellExactAdvisor
  对真实确定性 AdversarialSpawner 深搜（5/6 层）。生成规则与标准/公开成绩口径不变，
  详见 `docs/AI_TUNING.md`

引擎未连接、JNI/WebSocket 请求失败或 AI 返回错误时显示旧 `#notice` 错误条，不退回
JS 规则/AI；Android 权重在首次 AI 请求时懒加载（模拟器约 0.8–1.1 秒）；只有加载失败
或桌面未传权重时标准/简单/困难才自动回退 PolicyExpectimax（不是错误）。AI 计算
在 host/原生后台线程中进行，旧 UI 的思考状态不会阻塞浏览器事件；搜索期间旧按钮
状态由 `aiThinking`/`actionPending` 保护。

## M6 初版验证（2026-12-27，Release）

- KIT gate：58 个首方 C++ 文件 format/tidy、**54/54 CTest**、4 个负例自测 PASS；
  日志 `_tmp/AI-2048-2/evidence/kit-check-m6b.log`。
- C++ 新测试：`MoveTraceTest` 验证合并主/被吸收轨迹、随机棋盘重建结果与非法步空轨迹；
  `GameSessionTest` 验证 host 的 `move` 返回旧 `step` 形状及四 ruleset 的 AI 路由。
- **真实 Chrome + CDP 驱动旧 UI**：默认困难+最强、键盘走子、撤销、hard Policy AI 单步、
  切到 hell 键盘走子 + 撤销 + adversarial AI 单步、切到 normal 后 TDL2048+ 2/3/4-depth
  权重 AI 单步，全部 PASS；日志 `evidence/web-ui-old-cdp-smoke.log`。
- 旧 UI 初始截图：`evidence/web-ui-old-1280.png`。
- 启动器实测：无浏览器模式启动后 HTTP `/`、`/js/main.js` 均 200；桌面快捷方式
  `C:\Users\lenovo\Desktop\AI-2048-2.lnk` 已创建并回读验证。
- 协议冒烟 `scripts/web-smoke.ps1` 仍通过（host 单独运行时）。

## 2026-12-27 用户反馈前端修复

用户指出桌面/Android 下拉菜单突兀、Android 大分数被裁切/挤压，并反馈上次 Android
体验中音量按钮似乎无效。修复只动接缝与必要样式，旧 UI 的桃色背景、字体、布局、
方块动画、烟花、规则弹窗和音效素材均保留。

- **统一自定义下拉**：旧页面三个 `.ctl` 原本是包住原生 `<select>` 的 `<label>`，弹出的
  系统白色/蓝色菜单不受页面样式控制。现改为 `div.ctl[role=button][aria-haspopup=listbox]`
  （可键盘聚焦）；原生 `<select>` 仍在 DOM 里作为值与状态的唯一持有者。HTML 默认不隐藏、
  不禁用它；只有 `setupSelectMenu` 完整初始化后才设置 `tabindex=-1` / `aria-hidden=true` /
  `data-menu-ready=1`，CSS 也只在此时禁用原生 select，保证脚本失败时仍可操作。
  `main.js` 的 `setupSelectMenu` 用 `<option>` 生成 `.ctl-menu` 按钮列表：支持鼠标/
  触摸、Enter/Space 展开、上下键移动、Enter/Space 选中、Escape/Tab 关闭、点外部关闭；
  选中后写回 `select.value` 并派发原生 `change`，难度/强度/速度既有监听无需改动。
  样式沿用旧 UI 的 `--panel` 深棕与 `--accent` 青绿、10px 圆角、阴影；移动端选项触控
  行高至少 38px。
- **大分数自适应**：`renderer.js` 新增 `_fitScore/_fitScores`，仅在分数文本
  `scrollWidth` 超出 `.score-roll.clientWidth` 时把字号从 24px 逐级缩到最低 12px；
  `setScore`、`setBest`、`_rollNumber`（含 reduced-motion 分支）和 `relayout` 都会
  调用。窄屏媒体查询里 `.scores { flex: 1 1 0 }` 固定其可用宽度，避免缩放分值反过来
  改变分数框宽度造成反馈振荡。桌面/正常宽度保持原 24px 视觉。
- **静音按钮排查**：当前 build 的旧 UI 逻辑本身是完整的——`sound.js` 的 `play()`
  第一行是 `if (this.muted) return`，`toggleMute()` 同时写 localStorage 与
  `aria-pressed` 图标。Chrome 与 Android 真实触摸均能从 false→true→false；Android
  运行期音频节点探针还证明静音时走子不创建音频节点、取消静音后走子创建节点（详见
  `docs/ANDROID.md`）。因此本轮没有修改静音逻辑，也无法在当前 build 复现“按钮无效”；
  上次 APK 的具体旧版本未保留复现条件。
- **Android 顶栏遮挡**：模拟器暴露状态栏覆盖标题/最高分的问题，在 Android 壳层加
  system bars / cutout inset padding 与深色图标，详见 `docs/ANDROID.md`。
- 其余旧 UI 交互未重做；本轮审查与回归覆盖下拉、分数、音量、键盘/触控、AI 单步、
  Android 启动与离线资产。

### 首轮验证结果（0f11f05）

- KIT 全量门禁（2026-12-27，commit `0f11f05`）：`both` 配置构建/测试通过、Debug 与
  Release 各 **59/59 CTest**、68 个首方文件 format/tidy、4 个负例全部被拒，退出码 0；
  日志 `evidence/kit-check-ui-fix.log`。Android 资源同步检查也包含在门禁内。
- 真实 Chrome CDP（日志 `evidence/ui-fix-check.log`）：难度菜单展开为
  `hidden=false / open=true`，选项 标准/简单/困难/地狱，背景
  `rgb(80, 51, 45)`、圆角 10px；选中“地狱”后值变为 `hell` 且菜单关闭。静音状态
  false→true→false。360px 移动视口下注入 `526044` / `1260444` 后，分数 24px、
  最高分 20px，两者 `scrollWidth == clientWidth` 且无裁切；截图
  `evidence/mobile-ui-fix-360.png`。
- Android API 35 模拟器 + 真实 `adb input tap`：下拉、大分数、原生 AI、状态栏 inset
  与静音音频节点探针均通过；日志 `evidence/android-ui-check.log`、
  `evidence/android-audio-probe.log`，截图 `evidence/android-ui-final.png`、
  `evidence/android-ui-dropdown-open.png`。无窗口 `-no-audio` 模拟器**未做可听声音
  确认**。

### 真实鼠标回归后的补充修复（2f7db56）

用户实机反馈桌面三个下拉全部点不开。用真实 Chrome 鼠标事件（CDP
`Input.dispatchMouseEvent`）复现出的链路是：

1. 自定义菜单成功后，原生 `<select>` 是 `pointer-events:none`，鼠标按下实际命中
   外层 `.ctl`；
2. 旧版滑动输入层 `web/js/input.js` 的 `SWIPE_EXCLUDED` 只排除了 `button` /
   `select` 等内部元素，没有排除外层 `.ctl`；
3. `document` 的 pointerdown 处理器因此把指针捕获到 `documentElement`，
   `pointerup` / `click` 的 target 变成 `HTML`，菜单的 `click` 监听根本收不到事件。

首轮 Chrome 回归用 DOM `.click()`、Android 用触摸作为输入，因此漏掉了桌面真实鼠标
路径；这是上一轮验证的缺口，不是缓存或样式问题。修复前日志：
`evidence/ui-dropdown-root-cause.log`。

- **输入层规范化**：`SWIPE_EXCLUDED` 增加整个 `.ctl`、`.ctl-menu`、
  `[role="button"]`、`[role="listbox"]`；全局滑动不再碰下拉控件区域。键盘层同样忽略
  自定义下拉/选项里的按键，并跳过已 `defaultPrevented` 的事件，方向键、Space、Enter、
  Escape、R、U 等不会在操作菜单时同时走子、重开、撤销或触发 AI 单步。
- **渐进增强**：HTML 里的原生 `<select>` 不再预先写 `tabindex=-1` / `aria-hidden`；
  菜单节点、选项和监听器全部建立成功后，才隐藏原生控件并写 `data-menu-ready=1`。
  CSS 只对 `.ctl[data-menu-ready='1'] > select` 设 `pointer-events:none`。三个菜单各自
  `try/catch` 初始化，某一个失败不会中断 `boot()`，也不影响原生 select 的鼠标、键盘、
  读屏使用。
- **可访问性补齐**：外层按钮补 `aria-label` 与 `aria-controls`，选项有稳定 id 并在
  方向键导航时接收焦点，Tab/Escape 关闭后把焦点还给外层控件。
- **真实指针回归**：`evidence/ui-dropdown-mouse-check.log` 用真实鼠标逐个点开难度/
  强度/速度并选择、点外部关闭；用真实 Enter/ArrowDown/Enter 完成键盘选择，期间
  棋盘与分数不变；再用 Space/Escape 确认不会触发全局 AI 单步。阻断 `main.js` 模拟
  脚本未初始化时，三个原生 select 均为 `pointer-events:auto`、`tabIndex=0`、未
  `aria-hidden`，命中目标为 `<select>` 本身。桌面展开截图：
  `evidence/desktop-ui-dropdown-mouse-fixed.png`。
- **输入层不回退**：`evidence/ui-input-regression.log` 验证真实鼠标拖拽走子、焦点在
  body 时 ArrowLeft 走子、真实鼠标点“AI下一步”仍正常。
- **Android 同步回归**：最终 APK 覆盖安装到 API 35 模拟器后，真实 `adb input tap`
  能打开三个下拉并选择/恢复值，WebView 的鼠标指针事件也能开合菜单；大分数与静音
  回归通过。日志 `evidence/android-dropdown-touch.log`、
  `evidence/android-dropdown-mouse-check.log`、
  `evidence/android-ui-check-dropdown-fix.log`，截图
  `evidence/android-dropdown-open-after-fix.png`。
- KIT 全量门禁（commit `2f7db56`）：Debug/Release 各 **59/59 CTest**、68 个首方文件
  format/tidy、4 个负例全部被拒、Android 资源同步一致，退出码 0；日志
  `evidence/kit-check-dropdown-fix.log`。

### 前端工程化升级（2026-12-27，caae4bf）

按用户要求把旧前端纳入工程化护栏，**不重写框架、不改视觉、不改 C++**：

- **模块边界**：自定义下拉整体从 `main.js` 抽到 `web/js/select-menu.js`，main.js
  从 1082 行降到约 949 行；`setupSelectMenu` / `installSelectMenuDismiss` 与纯函数
  `nextOptionIndex` 有明确导出。`input.js` 导出 `isSwipeExcludedTarget` /
  `isKeyboardExcludedTarget`，把 pointer capture 和键盘排除判断集中到可测试函数。
  纯辅助函数没有浏览器依赖，可在 Node 里直接测。
- **恢复旧仓的可复用测试**：从只读旧仓 `E:\DeepSeekProjects\AI-2048\tests` 取回并
  适配 `dom-stub.mjs`、`input.test.mjs`、`main-structure.test.mjs`（同一用户 MIT
  项目的测试，不复制旧 `game.js` / `rng.js` 规则）。旧测试的输入锁、滑动、键位、
  DOM id 一致性、overlay 唯一写入、按钮 SVG 防覆盖、注释符配对等断言继续生效；
  另新增 `frontend-boundaries.test.mjs` 覆盖下拉焦点边界、滑动/键盘排除集合和
  点外关闭安装器。
- **前端进入 KIT**：新增 `scripts/web-check.ps1`，由 `scripts/kit-check.ps1` 调用：
  Node 24.13.0 版本检查 → 8 个浏览器 JS 的 `node --check` → 故意写坏的
  `tests/kit/negative/bad_syntax.js` 必须被拒 → `tests/*.test.mjs` 全部通过。
  不再只靠 Android 资源同步“顺带”覆盖前端；当前 4 个 Node 测试文件都纳入 KIT。
- **功能回归**：拆分模块后重新跑真实 Chrome 鼠标/键盘/原生回退与输入层走子/AI
  按钮回归（日志 `evidence/web-upgrade-dropdown-mouse.log`、
  `web-upgrade-input-regression.log`、`web-upgrade-ui-fix.log`），以及 Android
  覆盖安装后真实触摸三个下拉、WebView 鼠标指针、大分数/静音回归（日志
  `evidence/android-dropdown-touch-web-upgrade.log`、
  `android-dropdown-mouse-web-upgrade.log`、`android-ui-check-web-upgrade.log`）。
- **最终 KIT**（commit `caae4bf`）：Debug/Release 构建、两套 59/59 CTest、68 个首方
  C++ 文件 format/tidy、4 个 C++/CTest 负例、8 个 Web 脚本语法、1 个 Web 语法负例、
  4 个 Web 测试文件、Android 资产同步（12 个文件）全部通过；日志
  `evidence/kit-check-web-upgrade.log`。
- **本轮不做**：不迁移到 React/Vue/TypeScript，不重写 `main.js` 状态机，不改
  `style.css` 的视觉规则，不引入 ESLint/Prettier 的大规模格式化 diff。当前前端
  门禁是零依赖的语法检查 + Node 测试；样式/浏览器行为仍由 Chrome CDP 证据把关。
- **旧 WebView 语法兼容（2026-12-28）**：Android 9/11 自带的老 WebView 对
  `??` / `?.` / `Element.replaceChildren()` 不兼容；已改成语义等价的旧写法，
  API 28 不再出现 `SyntaxError: Unexpected token ?`。这只解决 JS 解析，旧 WebView
  对 `aspect-ratio` / flex `gap` 等现代 CSS 仍不完整；完整布局在 API 34/35 的
  WebView 113/124 上验证。新增的 `tests/android-shell.test.mjs` 归入第 4 个 Node
  测试文件，防止 Android 图标/API 30 启动崩溃回归。

## 2026-12-28 设置/对局记忆、后台自动演示与桌面启动器

代码提交 `4ca59c2`，与 Android 端共用同一套前端和存档协议：

- **设置记忆**：难度、强度、速度存 `ai2048.settings.v1`；三项下拉变更时保存，启动时按
  合法选项恢复。静音仍是独立的 `ai2048.muted`；最高分仍按难度保存，不混口径。
- **当前对局存档**：`ai2048.game.v1` 保存 `{version,seed,difficulty,moves,savedAt}`，
  `seed` 用十进制字符串避免 JS 安全整数丢精度，`moves` 只允许 `U/D/L/R` 且最多
  1,000,000 步。只保存有效移动；撤销时同步弹出最后一步；游戏结束清当前存档。启动/后台
  恢复时通过协议 `restore_game` 交给 C++ 以同一种子、规则、有效移动序列重建棋盘、分数、
  RNG、hell 确定性和撤销历史，前端不保存第二份棋盘状态。
- **安全回退**：恢复请求失败、存档损坏或选项不合法时清掉当前对局存档并开始新局，同时
  显示“上次对局存档无法恢复”；C++ 对非法难度/种子/移动序列返回
  `bad_difficulty`/`bad_seed`/`bad_restore`，且不替换已有对局。AI 自动演示恢复后默认暂停。
- **触发时机**：每次有效移动/撤销、页面隐藏（`visibilitychange`）和 `pagehide` 都尝试
  保存；`new_game` 清空移动历史。规则弹窗新增“存档与后台”说明。
- **验证**：`tests/persistence.test.mjs` 7 项通过；CTest
  `GameSessionTest.RestoreGameReplaysSeedAndMoveHistory` 验证有效移动重放、撤销恢复和
  非法序列拒绝。桌面 host + 真实 Chrome 设为 easy/beginner/test、seed 12345，自动演示到
  score 2440 后刷新页面，seed、设置、分数、tiles 全部恢复且 auto 为暂停。日志
  `evidence/desktop-persistence-before-reload.log` / `after-reload.log`。
- **Windows 启动器/交付包**：`src/desktop/launcher.cpp` 为 Win32 GUI 目标，CMake 产物
  `AI-2048-2.exe`；`scripts/desktop-package.ps1` 生成包含启动器、host、web、权重和
  README 的目录。最终包 874,846,198 B，使用完整 `weights/4x6patt.w`；从真实桌面快捷方式
  启动后 host 隐藏、无控制台窗口、HTTP `/` 返回 200、命令行确认使用完整权重；托盘退出后
  包内 launcher/host 全部结束、端口关闭、active-url 删除。日志
  `evidence/desktop-package-final.log`、`desktop-launcher-final.log`。
- **KIT**：`scripts/kit-check.ps1 -Config both` 退出码 0；69 个首方文件 format、两套
  60/60 CTest、4 个负例、9 个 Web 脚本语法、5 个 Node 测试文件、13 个 Android Web
  资产均通过；日志 `evidence/kit-check-memory-desktop-final.log`。

## 2026-12-28 阶段 1：标准端/创造工坊双模式

代码提交 `ce16c8a`。本节记录 CR-001 阶段 1，不表示阶段 2/3 已实现。

- **能力开关**：`web/js/capabilities.js` 读取 Android `AI2048Native.getEdition()`；
  桌面无原生桥默认 AI + 创造端都可用。原生 `standard-ai` 给 `<html>` 加 `no-creative`，
  只隐藏模式导航（主页仍保留标准 AI）；原生 `creative-noai` 加 `no-ai`，隐藏
  `data-ai-only` 的强度/速度/AI 操作/AI 下一步/快捷键说明，规则弹窗也按能力省略 AI 段。
  浏览器回归可用 `?edition=creative-noai|standard-ai`，但原生桥返回的版本优先，不能借
  查询参数绕过大包限制。`tests/capabilities.test.mjs` 覆盖。
- **标准端最小改动**：`index.html` 顶部增加一行 `.mode-nav`；“4×4 / 创造工坊”入口只在
  允许创造端时显示。标准 core/AI/transport 路径不变；`main.js` 仅在无 AI 时短路 AI
  快捷键/AI 操作。标准 AI 大包继续显示 AI、隐藏创造入口。
- **创造工坊文件**：`creative.html` + `css/creative.css` 复用标准桃色变量/按钮/棋盘
  方块外观；`creative-main.js` 装配 UI，`creative-engine.js` 是纯规则，`creative-solver.js`
  是 4×4 BFS，`creative-storage.js` 是独立版本化存储。创造端不 import `transport.js`、
  `main.js` 或任何 AI 模块；静态测试会拦截可选链/空值合并/`replaceChildren` 等旧
  WebView 不支持的语法。
- **阶段 1 可用玩法**：棋盘 3/4/5/6；经典、每日、障碍、斐波那契、双倍生成、旋转、
  限步、万能、冰冻、自制；墙、等值/斐波那契合并、万能/冰冻、双倍生成、旋转；撤销、
  分数/合并次数/步数、下一块 3 槽预告。编辑器可放数字/墙，至少两个数字才能开局；收藏
  最多 8 个、关卡码含尺寸/目标/步数/棋盘。4×4 BFS 仅做谜题生成、最短解与星级参考，
  有节点/深度预算；预算内未找到会提示“未找到≠无解”，不当作无解，也不调用走棋 AI。
- **生成实验室**：2/4/8/16 四路非负权重归一化（不可全零），预设；独立随机与 100 张
  均衡牌库；预告 1 或 3 槽。权重/牌库/队列/RNG 状态进入存档，撤销同步恢复。当前改动
  权重会立即刷新后续队列而不重启本局；新局使用新权重。这是阶段 1 的明确口径，测试
  日志见 `creative-lab-smoke.log`。
- **独立存储**：`ai2048.creative.settings.v1`、`ai2048.creative.game.v1`、
  `ai2048.creative.levels.v1`、`ai2048.creative.records.v1`。标准端键完全不读写；
  创造端设置/当前局带版本和长度校验，坏 JSON/坏数组回退安全默认，历史损坏降级为空；
  记录按模式/尺寸/权重/每日日期/关卡码等 key 分开。当前页面刷新可恢复；Android
  创造端强停/冷启动恢复未单独做本轮运行测试。
- **布局与输入**：真实 Chrome 在 412×915、360×800 下无横向溢出，按钮/下拉/棋盘可通过
  键盘与鼠标操作；Android API34 noAI 小包真实 `adb input swipe` 走子成功。500px 标准
  桌面页历史存在的 `.fx` 烟花画布横向溢出未在本轮修复（手机 412/360 不溢出）；这是
  已知边界，不虚报为已修。
- **验证与交付**：KIT 14 个浏览器脚本、9 个 Node 测试文件（创造引擎 79 项、存储 20 项、
  结构 93 项、能力 9 项、Android shell 24 项等）、20 个 Android Web 资产通过。新桌面包
  `v 0.2.0\desktop` 的 host + Chrome 已验证标准 TDL 一步（websocket）与创造页加载；
  启动器二进制与历史实测版本相同，但用户旧托盘实例仍在运行，新快捷方式点击/托盘切换
  未重跑（旧包保留，退出旧实例后启用）。Android 11 API30（WebView 83）上两包能力、
  标准 C++ 走子与创造引擎 `newGame→move` 成功且无 JS 异常；但旧 WebView 缺少
  `aspect-ratio`，棋盘高度 24 px、视觉布局不完整（见 `android-api30-noai-creative.png`）。

阶段 2/3 已在下方追加候选实现；API30 旧 WebView 完整布局与新包真机回归仍未完成，
见 CR-001 和 TEST_PLAN。

## 2026-12-28 阶段 2/3：更多回合、配方生态、统计与成就（候选）

- **目标与回合**：顶部目标下拉按模式提供合成/分数/合并次数/存活步数/不设目标；
  模式新增限时、无尽、禅意、生存。`timed` 默认 120 秒且无目标（可再选分数/合成等），
  `endless`/`zen` 不设目标，`survival` 默认存活 100 步。旧模式保持原有默认目标。
  目标类型和 `timeLimit` 已进入独立设置/存档，旧设置缺字段时补默认值。
- **限时语义**：引擎只通过 `advanceClock(deltaMs)` 累计时间，不用系统墙钟直接改规则；
  UI 用 `performance.now` 增量、250ms 间隔推进。**页面可见、未暂停、未结束时才计时**；
  切标签页/锁屏暂停，恢复后续计；达到目标时暂停计时，“继续挑战”后恢复；“时间到”后
  棋盘定格且结束浮层不提供撤销。时间随存档恢复（Chrome 刷新后 elapsedMs 连续、run token
  不变、统计 play 不重复）。对应引擎/存储测试与 Chrome 日志
  `stage2-timed-*.log`、`stage2-timer-*.log`。
- **禅意**：不设失败惩罚与限制；无合法移动时清空棋盘并按当前队列/权重补两格，累计
  分数、步数、合并数保留，`zenClears` 随历史/存档恢复。不是“永不结束的普通局”：
  清盘后从空盘续玩。
- **生存**：压力等级 = `min(12, floor(有效步数/20))`；当前权重
  `base + tier × [0,4,2,1]`，也就是 4/8/16 的压力逐步增加，不引入新块类型、不调用
  走棋 AI。牌库模式在升级时按新权重重建牌库；撤销连 `pressureTier`、牌库、队列和
  RNG 一起恢复。UI 显示“存活目标 · 压力等级”，升级时 notice 提示。
- **配方码**：`encodeRecipe(config,{seed})` 生成 `C1.` + base64url(UTF-8 JSON)，
  payload **只含** `v/config/seed`；不含标准/创造设置、历史、cells、成绩。解码严格检查
  长度（≤4096）、前缀、字符集、版本、顶层未知字段、种子范围、`normalizeConfig` 规则；
  自制关卡和每日挑战不提供配方码（分别使用关卡码/日期专属模式）。UI 有 10 个预设
  模板（分数冲刺、合并目标、限时、无尽、禅意、生存、3/4/5/6 尺寸等）、当前配方分享/
  保存、已保存配方（最多 24）/使用/分享码/删除、严格导入。模板与导入用配方内固定
  种子开新局；同一配方码重放开局一致。
- **记录中心**：`records.entries` 按 `createRecordKey` 精确键分开（模式、尺寸、合并、
  目标、权重/牌库/预告、修饰器、时限、墙体、每日日期、关卡码）。每项记录 `plays`、
  `wins`、`bestScore`、`maxTile`、`totalMoves`、`bestMoves`、`bestTimeMs`、元数据与
  `achievements`；`runs[token]` 去重同一局，重复同步/刷新不重复计局，胜利用局内
  `winCounted` 标记。UI 按模式分组卡片展示次数/胜率/最高分/最大数字/步数/最快成绩，
  并显示权重/牌库/预告/上限/关卡码摘要。成就定义 21 条，每条带明确 `modes`，经典、
  每日、障碍、斐波那契、双倍、旋转、限步、万能、冰冻、自制、限时、无尽、禅意、生存
  分别判定；清空记录与清空全部创造端数据均在测试中。
- **验收边界**：阶段 1–3 最终候选已完成全量 KIT、Android v0.3.0 API34 完整 UI/
  API30 运行语义、桌面 v0.3.0 直接 host 验证（`b469a56`）；用户分阶段验收尚未签署，
  新桌面 launcher 点击/托盘因用户 v0.2.0 实例运行未重跑。旧 WebView 完整布局、
  物理 Android 设备/ARM 仍未完成；应用无走棋 AI，BFS 仍只做 4×4 关卡校验。

## 已知边界

- 刷新网页/重启应用会恢复最近一次成功保存的设置与当前对局，不再强制开新局；只有一个
  活动存档槽，新开一局或游戏结束后当前槽会被替换/清空。进程被杀时最多丢失最后一次
  成功保存之后尚未落盘的输入。
- 断连时旧 `#notice` 显示明确错误；当前需要重新打开启动器/刷新页面重连，未做自动重连。
- 本轮下拉（含真实鼠标/键盘与原生回退）/大分数/Android 顶栏已自动验证，但仍需用户在自己设备上确认视觉与手感；
  可听声音未验证，静音逻辑本轮未复现问题也未改动。
- Windows 桌面端仍是“托盘启动器 + 默认浏览器”，不是内嵌 WebView 的独立窗口；关闭托盘
  退出会停止 host。Android 后台能力只在 Android 前台服务中提供。
- Android 已有多版本 x86_64 模拟器证据；还没有 Android 真机、arm64/armeabi 实机
  运行完成最终复测。
- 未改旧仓库 `E:\DeepSeekProjects\AI-2048` 的任何文件；旧仓库只读。
