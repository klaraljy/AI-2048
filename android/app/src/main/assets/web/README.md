# 前端（Windows 浏览器 / 后续 Android WebView）

这套页面沿用用户在 `AI-2048` 中精心设计的 HTML/CSS/JS：布局、配色、方块持久
ID 的滑动/合并动画、`animateUndo` 反向滑动、庆祝烟花、WebAudio 合成音效和输入锁
均来自旧前端。新仓库只替换规则/AI 的状态与传输接缝，不重做视觉。

## 文件与分工

| 文件 | 职责 |
|---|---|
| `index.html` / `css/style.css` | 用户设计的页面结构与外观（保持） |
| `js/renderer.js` | 持久 DOM 方块的滑动、合并弹跳、反向撤销动画（保持） |
| `js/input.js` | 键盘 / 触屏滑动 / 查询式输入锁（保持） |
| `js/sound.js` | WebAudio 合成音效与用户提供的鼓声素材（保持） |
| `js/celebration.js` | 两侧烟花庆祝（保持） |
| `js/main.js` | 旧装配层；状态胶水改为接收 C++ snapshot 与 `step` 轨迹 |
| `js/transport.js` | 同源 WebSocket 协议；只连 `ai2048-host`，无 JS 规则回退 |
| `js/config.js` | 四档难度与三档 AI 强度的数据（保留旧控件与默认值） |
| `js/persistence.js` | 设置与当前对局存档（种子 + 有效移动序列，恢复时由 C++ 重放） |

旧 `game.js` 和 `rng.js` 的 JS 规则实现没有进入新前端：棋盘、生成、计分、撤销与
AI 全部由 C++ `GameSession` 产生。页面里的 `game` 只是当前 snapshot 的只读视图。

## 运行

使用项目根目录的 `AI-2048-2` 启动器（桌面快捷方式）或：

```powershell
& '.\build\windows-release\ai2048-host.exe' --port 47800 --web-root '.\web' `
  --weights 'E:\DeepSeekProjects\_tmp\AI-2048-2\downloads\4x6patt.w'
```

打开 `http://127.0.0.1:47800/`。标准模式在桌面需要加载 `4x6patt.w` 才能使用
TDL2048+；Android APK 从本地资产加载 8-bit 分块量化后的 4x6patt 权重，首次 AI 请求
时懒加载。只有权重加载失败（或桌面未传权重）时，标准/简单/困难才回退第一方
PolicyExpectimax（严格枚举当前 ruleset 生成权重；标准/简单 1/2 层，困难最强 3 层；
棋力弱于 TDL2048+）。简单/困难有 TDL 权重时
复用 TDL2048+ expectimax（标准概率模型，跨规则；困难最强档为 3-ply）。地狱入门/普通
使用独立 AdversarialAdvisor minimax，中等/最强使用 HellExactAdvisor 按实际确定性
AdversarialSpawner 深搜 5/6 步；生成规则仍使用冻结的第一方简单评估，AI 叶子使用
另调的强评估。

## 状态接缝

- `new_game` 返回 `snapshot`（16 格指数、分数、`can_undo`、`max_tile` 等）。
- `move` 返回 `snapshot` 和与旧 `Game.step()` 同形状的 `step`：
  `moves`（每块 `from/to/exponent/merged`）、`spawn`、`gained`、`overflow`。
  `renderer.animateMove(step, beforeBoard, score, best)` 原样消费它。
- `undo` 返回恢复后的 `snapshot`，`renderer.animateUndo` 继续做反向滑动。
- 难度由 host 创建；AI 请求 `ai_move` 按当前 UI 强度选择新 AI 的 depth。
- AI 异步搜索期间输入锁/按钮会禁用；`stateEpoch` 防止新开一局后被旧回包覆盖。
- 最高分使用按 ruleset 分开的 `ai2048.best.v2.<ruleset>`；旧 `ai2048.best` 保留
  不动、不混入新记录。旧默认值保持：困难 + 最强、速度中等。
- 设置保存在 `ai2048.settings.v1`；当前对局保存在 `ai2048.game.v1`（种子、难度、有效移动
  字符串，版本 1），每次有效移动/撤销后写入，重新打开时交给 C++ 引擎重放恢复。AI 自动
  演示重启后默认暂停。
- 桌面/Android 的 AI 自动演示会通知原生壳：Android 设置屏幕常亮并启动前台服务通知，
  切后台/息屏时继续运行；手动游玩不启动后台服务。强制停止应用后靠上面的存档恢复。

## 验证

- `scripts/web-smoke.ps1`：host WebSocket 协议冒烟。
- 浏览器自动化：用 Chrome CDP 驱动旧 UI 的键盘走子、撤销、AI 单步、难度切换、hell
  撤销与标准 TDL 权重 AI；结果记录在项目缓存 evidence。
- 页面为纯本地资源，无外部 CDN/网络请求；无 `game.js` 本地规则回退。
