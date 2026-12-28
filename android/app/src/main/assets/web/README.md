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
| `js/capabilities.js` | 读取原生 `getEdition()`；桌面/standard-ai/creative-noai 的能力类与查询参数回归入口 |
| `js/creative-engine.js` | 创造端纯 JS 规则：3/4/5/6 棋盘、合并/特殊块、生成/牌库、目标/限制、版本化状态 |
| `js/creative-solver.js` | 只服务 4×4 等值棋盘的 BFS 最短解/谜题生成/星级参考；有节点/深度预算 |
| `js/creative-storage.js` | 创造端独立 localStorage 键：设置、当前局、收藏、最佳记录 |
| `js/creative-main.js` | 创造工坊 UI 装配；不加载 standard transport/AI |
| `creative.html` / `css/creative.css` | 桃色 UI 创造工坊（3/4/5/6；无 AI 控件） |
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

## 2026-12-28：双模式与创造工坊

- **标准端不变**：`index.html` 的 4×4 页面仍由 `main.js` + `transport.js` 读取 C++ 状态，
  没有 JS 规则回退；只新增顶部模式导航、`capabilities.js` 以及 AI 控件的
  `data-ai-only` 标记。`?edition=creative-noai` / `standard-ai` 仅用于无原生桥的浏览器
  回归；Android 原生版本优先。
- **创造端独立**：`creative.html` + `js/creative-main.js` 只导入 `creative-engine.js`、
  `creative-solver.js`、`creative-storage.js`、`capabilities.js`、`sound.js`、
  `select-menu.js`，不导入 `transport.js`/`main.js`，不发送 `ai_move`，也不读取 TDL/
  量化权重。创造端规则与求解都在纯 JS 中，明确记录为不同于标准 C++ 4×4 core 的
  独立规则域；不得把该 JS 规则接回标准端。
- **创造端已实现（阶段 1）**：棋盘 3/4/5/6；经典/每日/障碍/斐波那契/双倍/旋转/限步/
  万能/冰冻/自制；墙、万能/冰冻块、等值/斐波那契合并；撤销/分数/合并次数/步数/三槽
  预告；编辑器/收藏（最多 8）/关卡码；4×4 BFS 谜题生成、最短解、难度/星级；生成
  实验室 2/4/8/16 权重、预设、独立随机/100 张均衡牌库与预告 1/3。
- **独立存储**：`ai2048.creative.settings.v1`、`ai2048.creative.game.v1`、
  `ai2048.creative.levels.v1`、`ai2048.creative.records.v1`、
  `ai2048.creative.recipes.v1`；保存版本、当前局、撤销
  历史、队列、牌库/RNG 和编辑器；坏 JSON/版本不符/尺寸不符安全回退；清空创造端数据
  不动标准端键。
- **阶段 2（候选实现）**：新增 `timed`/`endless`/`zen`/`survival` 四种回合模式与
  `tile`/`score`/`merges`/`survival`/`none` 目标类型；限时用 `performance.now` 增量
  累计，页面隐藏/暂停/达标时停表，恢复和“继续挑战”后续计；禅意无路可走自动清盘并
  保留累计分数/步数；生存每 20 个有效步提升一级 4/8/16 权重（最高 12 级），牌库模式
  升级时重建牌库；时间/步数/目标组合与旧存档兼容。
- **阶段 3（候选实现）**：配方码 `C1.` 只包含版本/归一化配置/公开种子；预设模板、
  保存/分享/导入/删除；自制/每日不冒充配方码。记录中心按完整规则 key 分模式聚合
  次数/胜率/最高分/最大数字/总步数/最快达标/最快用时，按 `ACHIEVEMENTS` 的分模式规则
  解锁 21 个成就；清空记录有独立确认。状态仍是候选，最终验收由用户确认，见
  `docs/CHANGE_REQUEST_001_CREATIVE_MODES.md`。

## 验证

- `scripts/web-smoke.ps1`：host WebSocket 协议冒烟。
- 浏览器自动化：用 Chrome CDP 驱动旧 UI 的键盘走子、撤销、AI 单步、难度切换、hell
  撤销与标准 TDL 权重 AI；结果记录在项目缓存 evidence。
- 页面为纯本地资源，无外部 CDN/网络请求；无 `game.js` 本地规则回退。
