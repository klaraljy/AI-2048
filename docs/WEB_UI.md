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

## 启动

桌面已有 **AI-2048-2** 快捷方式，图标与旧的 `AI-2048` 使用同一个 `ai2048.ico`，
只改名称和目标。双击后启动器会：

1. 启动 `build/windows-release/ai2048-host.exe`（默认端口 47800，占用时自动换端口）；
2. 使用 `--web-root web --weights 4x6patt.w`（权重默认取项目缓存，可通过
   `AI2048_WEIGHTS` 覆盖）；
3. 打开默认浏览器到本机 URL。

命令行也可直接运行：

```powershell
& '.\start-ai2048-2.bat'
# 或
& '.\build\windows-release\ai2048-host.exe' --port 47800 --web-root '.\web' `
  --weights 'E:\DeepSeekProjects\_tmp\AI-2048-2\downloads\4x6patt.w'
```

脚本/快捷方式：

- `start-ai2048-2.bat`（纯 ASCII，CRLF）
- `tools/launch-ai2048-2.ps1`（`-NoBrowser` 可用于自动化）
- `tools/install-shortcut-ai2048-2.ps1`（已生成桌面 `AI-2048-2.lnk`）
- 图标：`assets/icon/ai2048.ico`（与旧项目同 SHA256）

## 旧功能保留

4×4 对局、继续合 2048、方向键/WASD/hjkl、触屏滑动、撤销与旧 UI 的逐格反向滑动动画、
分数/最高分、音效（合成音效 + 鼓声）、规则弹窗、三组选项、AI 提示（「AI 走一步」）、
AI 自动演示与暂停、庆祝烟花、输入锁全部沿用用户设计。

所有模式（含 hell）都有撤销按钮。AI 永不调用 undo；新 AI 的通道为：

- 标准：TDL2048+ 4x6patt expectimax（入门/中等/最强 = 2/3/4 层；需要权重）
- easy / hard：第一方 PolicyExpectimax（真实 ruleset 权重，depth1/2）
- hell：第一方 AdversarialAdvisor minimax（depth1/2，非随机期望）

缺权重或引擎不可用时显示旧 `#notice` 错误条，不退回 JS 规则/AI；AI 计算在 host
线程中进行，旧 UI 的思考状态不会阻塞浏览器事件；搜索期间旧按钮状态由 `aiThinking`/
`actionPending` 保护。

## 验证（2026-12-27，Release）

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

## 已知边界

- 刷新网页会开新局；最高分和设置沿用旧 UI 行为（最高分按 ruleset 新 key 保存）。
- 断连时旧 `#notice` 显示明确错误；当前需要重新打开启动器/刷新页面重连，未做自动重连。
- 用户实机试玩/视觉细节验收尚未进行；Android 的 WebView/JNI 同步仍按 M7 待做
  （M7 WIP 的旧同步脚本在恢复 Android 时需改为递归同步新 `web/` 的 css/js/assets）。
- 未改旧仓库 `E:\DeepSeekProjects\AI-2048` 的任何文件；旧仓库只读。
