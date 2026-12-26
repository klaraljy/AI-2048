# Windows 网页端（M6）

## 运行

在项目根先构建 Release，再启动本地 host：

```powershell
& '.\build\windows-release\ai2048-host.exe' `
  --port 47800 --web-root '.\web' `
  --weights 'E:\DeepSeekProjects\_tmp\AI-2048-2\downloads\4x6patt.w'
```

浏览器打开 `http://127.0.0.1:47800/`。host 只绑定 loopback；不提供向公网监听的选项。`--weights` 可省略，此时仍可玩全部难度与使用 easy/hard/hell 的第一方 AI，但标准模式的 TDL2048+ AI 会返回明确的 `ai_unavailable` 错误。

## 结构与信任边界

- `src/protocol/`：WS 请求 JSON 解析、snapshot/响应 DTO 序列化；所有规则/分数/生成结果由 `core` 产生。
- `src/host/main.cpp`：Windows Winsock 本地 HTTP 静态文件服务 + RFC 6455 WebSocket（握手、掩码帧、ping/pong/close）；默认每连接线程，避免浏览器并行空闲连接阻塞。
- `web/`：无第三方运行时依赖的 HTML/CSS/JS；只通过 WS 发命令和渲染 snapshot，不在浏览器里实现第二套规则。
- host `Session` 为所有连接共享：`new_game`/`move`/`undo`/`state`/`list_rulesets`/`ai_move`/`cancel_ai`。
- `ai_move` 在线程中计算；状态变化或 `cancel_ai` 会让旧结果以 `stale_ai` 失败，不阻塞后续 move/undo。
- `ai_move` 的档位：标准为 TDL2048+ 2-ply（强 4-ply）；easy/hard 为 PolicyExpectimax depth1（强 depth2）；hell 为 AdversarialAdvisor depth1（强 depth2）。

## 页面能力

- 四档规则：normal / easy / hard / hell；难度切换会开新局，成绩按 ruleset 分开保存。
- 分数、最高分、音效开关、AI 强度、AI 自动演示速度、设置全部保存在 localStorage。
- 方向键、WASD、hjkl、触屏滑动和屏幕方向键；2048 之后继续合并，不自动停止。
- **所有模式（含 hell）都有撤销按钮**，是否可用只看该局是否有历史；AI 从不调用 undo。
- AI 提示、自动演示（可暂停/停止）、新游戏、断线自动重连与结构化错误提示。
- 撤销有明确的视觉反馈；合并/新方块有 pop 动效。

## WebSocket 协议

客户端发送：

```json
{"id":1,"op":"move","payload":{"direction":"left"}}
```

host 回复 `{ "id":1, "ok":true, "result":{...} }`，失败为 `{ "id":1, "ok":false, "error":{"code":"...","message":"..."} }`。

操作：

- `new_game {difficulty?: "normal"|"easy"|"hard"|"hell", seed?: "<u64 string>"}`
- `move {direction: "up"|"down"|"left"|"right"}`
- `undo`, `state`, `list_rulesets`, `cancel_ai`
- `ai_move {strength?: "normal"|"strong"}`（异步回复，带 `direction`/`state_seq`/`ai`）

snapshot 字段：`board`（16 个指数）、`score`、`step_count`、`state_seq`、`ruleset`、`game_over`、`can_undo`、`max_tile`、`legal_directions`。

## 验证（2026-12-26/27，Release）

- KIT gate：54 个首方文件 format、48/48 CTest、clang-tidy、4 个负例全 PASS；日志 `kit-check-m6.log`。
- `scripts/web-smoke.ps1`（host 单独运行后）：WS 握手、四规则列表、标准/简单/地狱新局、合法 move、state_seq、undo 恢复原棋盘、easy Policy AI、hell Adversarial AI、hell 撤销、坏难度错误，全部 PASS。
- 真实 TDL 权重经 host：`ai_move` 返回 `tdl2048+2p`，合法落子，撤销正常（临时 TDL smoke，日志 `host-tdl-websocket-smoke.log`）。
- 无头 Chrome + CDP：页面加载、WS 连接、方向按钮、撤销、AI 提示（normal TDL 与 hell）、难度切换全部 PASS；截图 `web-ui-1280.png`。

## 目前边界

- 刷新/重启网页会开新局；最高分与设置会保留，**当前不保存进行中的棋盘**。
- 撤销动画目前是闪烁/缩放反馈，不是旧 UI 的逐格反向滑动；移动/合并/新块有 CSS pop 动效。
- UI 暂未提供 seed 输入框（协议与 CLI 支持固定 seed；`new_game` 可显式传 `seed`）。
- 用户实际浏览器试玩/视觉细节验收尚未进行；M7 Android 端、M8 S5 取证、M9 S6 交付仍未开始。
