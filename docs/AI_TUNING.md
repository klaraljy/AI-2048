---
id: AI2048-2-AI-TUNING
version: 0.1.0
status: Active — S4 tuning record (user-directed)
owner: klaraljy
stage: S4
last_verified: 2026-12-27
related: docs/WEB_UI.md, docs/TEST_PLAN.md, docs/IMPLEMENTATION_PLAN.md
---

# S4 AI 调优记录（2026-12-27，用户反馈后）

## 触发与阅读

用户实机反馈：标准模式能到 30 万分以上，但 hard 约 1 万分、hell 约 3 千分，“没有
2048 的走子思路”。先只读检查了：

- 标准主线：`Tdl2048Advisor → tdl2048_bridge → 上游 4x6patt expectimax`；标准模式的
  强度来自预训练 pattern 叶子 + 上游搜索。
- `PolicyExpectimaxAdvisor`：chance 节点真实枚举 `ComputeSpawnWeights`，但叶子
  `EvaluateBoard` 只有空位 ×120、指数和 ×15、平滑差 ×8、角 +30；无单调性/snake/
  merge 结构，深度只到 2；hard d2 初版均分 8,603.32、easy d2 10,593。
- `AdversarialAdvisor`：同一简化叶子、只到 depth2；hell d2 初版均分 2,164.2。
- `AdversarialSpawner`：生成规则同样调用 `EvaluateBoard`（旧简化公式）。
- 旧项目 `engine/src/ai/evaluate.{h,cpp}` 的调参记录（monotonicity 600、merge 750、
  snake 15、四角自动模板、empty_late 等）作为第一方评估的特征参考；旧权重只作起点，
  不直接假定适用于新 hard/hell 规则。
- 公开经验：nneonneo 的 expectimax + 空格/角边奖励；JSTAGE 的评估函数与搜索对比；
  Evil-2048 的玩家/恶作剧生成器共用启发式并以 minimax 选择恶意落点。仅作算法参考，
  未复制它们的产品代码。

## 前人经验重点（2026-12-27 第二轮调研）

- [nneonneo/2048-ai](https://github.com/nneonneo/2048-ai) 与 [作者对 expectimax 的解释](https://stackoverflow.com/a/22498940/1204143)：玩家 max、出块按 90/10 求期望；
  高效位棋盘 + 空格/大牌靠边角评估；搜索速度本身就是强度的一部分。
- [JSTAGE《Design of Evaluation Functions and Performance Comparison of Search Algorithms in the Game "2048"》](https://www.jstage.jst.go.jp/article/adadapic/2026/0/2026_38/_pdf/-char/en)：比较多种搜索算法与评估函数，单调性、空格、平滑度等是核心评估项；加深搜索能提高高牌到达率。
- [Evil-2048（MichaelKim）](https://github.com/MichaelKim/evil-2048/tree/4863359c20e82e55d415d3c252706a60bc235dd5)：恶意落点用 minimax，玩家/生成器共用同一个启发式；作者提到 AI 按“evil tiles”
  假设时反而略强，说明“按最坏出块评估”本身是有效思路。
- [SerenityOS 2048 Evil AI PR](https://github.com/SerenityOS/serenity/pull/7146)：恶意生成器选最差位置/数值，玩家得分可作次级比较；
  说明 evil 规则可以由一个确定性的固定生成器实现。
- n-tuple / TD 路线（[ootomonaiso/ai2048](https://github.com/ootomonaiso/ai2048) 等）：价值函数来自模式查表；叶子评估质量决定浅层搜索上限。
- 旧项目搜索经验：相同评估下旧规则 depth4/6/8 的 100 局均分约 17,644 / 30,715 / 39,455；
  置换表、迭代加深、自适应深度值得借鉴。旧搜索注释特别指出 **expectimax 没有 min 节点，不能直接套 alpha-beta**；
  hell 的玩家 max / spawner min 才是可剪枝的确定性对抗树（若保留全候选 minimax）。
- 对本项目的落点：①叶子评估（单调性/snake/merge/空位/角）已证明是最大杠杆；
  ②真实 hell 生成器是确定性策略而不是随机机会节点，预测实际 `AdversarialSpawner::ChooseSpawn`
  的深度搜索值得优先实测；③TDL 4x6patt 很强但只在标准概率下训练，用于 hard 属于跨分布复用；
  ④任何深度都必须用固定深度/节点预算，不能以墙钟决定走子。

## 发现与采用的路线

### 0. 2026-12-27 用户反馈“地狱实际只有 3 万”的复盘（不是规则/UI bug）

用户确认是地狱 + 最强 + 点 `AI操作` 自动走完整局后得到的约 3 万结果。复核发现：

- 100 局 exact d5 不是平滑分布，而是 **9 个离散分数簇**：低分簇
  31,812×13、31,816×10、36,412×7（合计 **30/100**）；中分簇 77,192×5、
  77,988×21、79,884×8（34/100）；高分簇 127,684×1、127,760×30、127,764×5
  （36/100）。确定性生成器 + 对称开局让很多 seed 收敛到同一轨迹，所以
  **30% 的 seed 确实只能到 3–3.6 万**； mean 82,486.84 被 36% 的 12.7 万簇拉高，
  中位数的 77,988 也没揭示低分簇概率。之前只报均分/中位：“平均 8 万”对
  单局预期有误导，这是**报告口径问题**，不是分数造假。
- 20 个新的大随机 64-bit seed 实测：mean 81,661.2、median 77,988；低分簇 5/20、
  中分簇 9/20、高分簇 6/20 —— 低分簇仍是约 25%，所以 7 局里遇到 5 次 3 万
  是可能的不幸采样，不是运行异常。
- **实际旧 UI 全自动两局**：
  - 随机 seed，默认动画速度最快的测试档：最终 77,988（58s）
  - 固定 seed 12345，默认“中”速度（真实 210ms 左右动画/步）：最终 **31,812**（466s）
  - CLI 同 seed d5 也是 **31,812**；说明 UI/动画/自动循环没有偷分或提前终止，
    低分是 exact d5 在该 seed 上的真实结果。
- 结论：规则、生成器、UI 没有 bug；问题在 **AI 的低分吸引子**与**调优指标只看
  mean/median**。后续主指标增加“低分簇占比 / 最差簇 / 最小可达分数”，优化顺序
  改为先让低分簇 escaping，再提高均值/高分簇。

### 0b. 地狱升级：depth6 首试（低分簇 escapement）

把 `HellExactAdvisor` 上限从 5 扩到 7（CLI d6 可测），先在确定的低分簇 5 个 seed
（0,4,13,31,36；d5 全为 31,812）测 d6：

| seed | d5 | d6 |
|---:|---:|---:|
| 0 | 31,812 | 55,752 |
| 4 | 31,812 | 79,384 |
| 13 | 31,812 | 79,384 |
| 31 | 31,812 | 55,752 |
| 36 | 31,812 | 55,752 |

低分簇 5 局由 31,812 → 均分 **65,204.8**（最低 55,752，最高 max_tile 4096），全部
脱离 3 万簇。再测中高分簇 5 个 seed（1,2,5,8,9）：d5 均分 88,541.6 → d6
**106,080**（个别有回退，如 seed2 77,988→60,352；seed1/5 127,760/77,192→155,640）。
这 10 个 seed 合计 d5 mean 60,176.8 → d6 85,642.4（+42.3%）；d6 每步 p95 约
14.6–15.8ms（单线程小样本，仍远低于 1s）。

**d6 100 局确认（`--threads 4` 并行跑分，commit 前工作树；`exact-hell-d6-100-threads4.json`）**：
均分 **103,394.44**（d5 82,486.84，+25.3%）、中位 79,386、p10 **59,884.8**（d5 31,812，
提升 88%）、p90 155,640、max 8192；2048/4096/8192 到达率 **100% / 100% / 38%**
（d5 100/70/36%）；平均 4,256.72 步；每步均值 9.21ms / p95 21.135ms（4 线程下测得，
单线程小样本 p95 14.6–15.8ms）；峰值 71.9 MiB。原先 30% 的 30–36k 低分簇不再出现，
新的最低簇为 55,752–60,352（约 23%），中间 79k 簇约 38%，高 155.6k 簇约 38%。
**生产路由更新：hell standard=exact d5，strong/expert=exact d6；入门/普通仍 minimax d1。**
深度6是当前新的最强默认；d5 保留为中等档，超时/缺权重不降级。

标准主线不修改。hard/easy 的原始 chance 枚举是正确的，但浅层手工叶子不足以支撑
H2/4 方块的分布；先做了强第一方评估，再测了 TDL 的预训练 pattern 搜索。

### 1. 强第一方评估（保留为回退与 hell 专用）

新增 `src/ai/strong_board_evaluation.{h,cpp}`，把旧的简化 `EvaluateBoard` **保留**
（baseline、greedy、hell 生成规则的冻结评估）。新评估含：空格/残局空位、按指数加权
的单调性、log 平滑度、相邻等值对、四角自动锚定的实际牌值 snake、角控制。
两个 profile 独立调参：

- `kStochasticWeights`：monotonicity 1200、snake 25、merge 750、empty 400/late 700、
  corner 2200、corner_control 100。
- `kAdversarialWeights`：monotonicity 1200、snake 15、merge 750（其余同上）；
  `AdversarialAdvisor` 还加入即时合并得分 `move.score_gained`。

20 局坐标扫描（固定 seeds-v1-100 前 20；不是最终验收）：

| 候选 | hard d2 均分 | hell d2 均分 |
|---|---:|---:|
| mono 600、snake 15 / merge 750（起点） | 20,384 | 6,938 |
| mono 900 | 24,728.8 | 8,678 |
| mono 1200 | 25,397.8 | 11,005.2 |
| mono 1800 | 23,230.2 | 7,727.4 |
| mono 1200 + snake 25 | 27,941.6 | 6,911.8 |
| mono 1200 + merge 1100（snake 15） | 26,090 | 4,725.4 |

结论：hard/easy 与 hell 的最佳权重不同，因此拆成两个 profile；不把 hell 的权重变化
写回 `AdversarialSpawner`，否则会改变 hell 出块规则。

第一方强评估 100 局（d2）：hard 25,540.96、easy 47,547.08、hell（无 score term）
10,962.4，报告 `evidence/tuned1-{hard,easy,hell}-d2-100.json`。加入即时合并得分后，
hell 用最终 profile 的 100 局为 **11,656.88**（中位 16,192、p10 6,428、p90 16,196、
max 2048、2048 到达率 1%、平均 638.82 步、每步均值 186.26µs / p95 470µs），报告
`evidence/hell-adversarial-tuned-d2-100-final.json`（commit 141a17f）。

### 2. TDL 预训练 expectimax 跨规则复用到 hard/easy（最终桌面主路线）

用户明确允许各模式采用不同算法、融合调优。把已有 TDL2048+ 4x6patt 搜索直接放到
easy/hard 的棋盘与生成规则上测（不修改上游代码）得到：

| 规则（TDL 2p） | 100 局均分 | 中位 | p10 / p90 | 最大块 | 2048 到达率 | 更高级到达率 | 平均步数 | 每步均值 / p95 | 峰值工作集 |
|---|---:|---:|---|---:|---:|---|---:|---|---:|
| hard-mix-v1 | **134,710** | 130,692 | 39,623.6 / 224,710 | 16,384 | 98% | 4096 89%、8192 68%、16384 13% | 5,165.37 | 26.18µs / 53µs | 328.75 MiB |
| easy-v1 | **449,014.72** | 469,878 | 343,106 / 574,946 | 32,768 | 100% | 4096 100%、8192 100%、16384 97%、32768 51% | 16,790.8 | 27.72µs / 54µs | 337.71 MiB |

报告：`evidence/tune-tdl-hard-d2-100.json`、`evidence/tune-tdl-easy-d2-100.json`。
TDL depth1（20 局）也强：hard 74,308、easy 351,628；所以 UI 的入门/中等档
（beginner/normal）仍可映射 TDL 1-ply。

**必须如实标注的取舍**：TDL 的 chance 模型是上游标准的 0.9/0.1 均匀分布，**不等于**
easy-v1 的 5% 出 4 或 hard-v1 的 H2 位置权重。这是用户指示下的跨分布复用/不同算法
组合，不是“使用真实 hard chance 的 PolicyExpectimax”。`GameSession` 在 hard/easy
且权重存在时优先 TDL（`tdl2048+1p/2p`）；Android 使用打包量化权重，同样走 TDL。
只有权重加载失败（或桌面未传 `--weights`）才回退第一方强 PolicyExpectimax
（`policy-expectimax-1/2/3`，严格枚举真实生成权重）。标准模式有 TDL 权重时维持
TDL 2/3/4p；Android 量化权重或桌面完整权重均可用，失败时才回退 Policy depth1/2。

**hard 深度 3**：hard TDL 3-ply 全部 100 局（clean commit 141a17f）均分 **194,382.08**（中位 170,906、p10
75,688.4、p90 324,953.6、max 16384；2048/4096/8192/16384 到达率
100%/96%/86%/35%；平均 7,192 步；每步均值 376.8µs / p95 888µs / p99 1,240µs；
峰值约 330.3 MiB），报告 `evidence/tdl-hard-d3-100-final.json`。20 局对照 2-ply 为
188,830 vs 121,488；easy 3-ply 在前 5 个 seed 还略低于 2-ply（392,344 vs 410,212）
且慢约 20 倍，所以只给 hard 的「最强」档使用 3-ply，easy 保持 2-ply，标准模式路由
完全不动。hard 最强档 3-ply 的最终 p95 0.888ms，仍远低于交互阻塞阈值。

最终 clean report：easy 2-ply `tdl-easy-d2-100-final.json` 均分 449,015、p95 30µs；
hell `hell-adversarial-tuned-d2-100-final.json` 均分 11,656.9、p95 433µs（均在 commit
141a17f，见 `evidence/`）。

### 3. hell：保留独立 minimax，不用 TDL

- 实测 TDL 2p 在 hell-v1 20 局仅 2,511.8 分、max 256，明显差于第一方 minimax；
  因此不让 TDL 作为 hell 主路线。
- 调整 `AdversarialAdvisor` 使用 `EvaluateAdversarialBoard` + 即时合并得分，
  depth1/2（UI beginner/normal 用 1，standard/strong/expert 用 2）。加入 score term 后
  20 局 12,002.2；最终 100 局 **11,656.88**（`hell-adversarial-tuned-d2-100-final.json`），较原版
  2,164.2 提高约 5.4 倍；最高块 2048，2048 到达率 1%。
- 尝试过把对手节点当成实际 `AdversarialSpawner` 的确定性选择（预测实际落点）：
  20 局仅 8,624.6，低于 minimax 的 12,002.2，已撤销该原型，不放入产品。
- 尝试过 depth3：同 5 个 seed 下 hard 34,509.6 vs depth2 32,068.8、easy 57,385.6
  vs 37,844、hell 6,130.4 vs depth2 13,557.6；且每步延迟高数十倍，因此不设为默认。
  CLI/Advisor 仍支持 1..3 供后续实验；桌面 UI 映射仍只用 1/2。
- hell 生成规则未改：`AdversarialSpawner` 仍用冻结的 `EvaluateBoard`；改变的只是
  `AdversarialAdvisor` 的叶子和即时得分。用户在 2026-12-27 明确允许不同算法/权重
  混合，不再把“两者必须共用同一个 Evaluate”作为本轮硬约束；S5 文档需记录这一
  与 S3 原措辞的差异，供用户确认。

### 4. 2026-12-27 第三轮：HellExactAdvisor（真实确定性生成器深搜）

按新目标实现 `src/ai/hell_exact_advisor.{h,cpp}`：对玩家每个方向走一步后，调用原样的
`AdversarialSpawner::ChooseSpawn` 得到实际唯一落点，再继续下一玩家步；不再像 minimax
那样把全部空格×2/4 都当作对手任选。生成规则未改，`EvaluateBoard`/`AdversarialSpawner`
未改。CLI 新 `--ai exact --ruleset hell-v1 --depth N`；20 局粗筛：

| 精确生成器玩家步深度 | 20 局均分 | 中位 | max | 每步均值 / p95 | 耗时 |
|---:|---:|---:|---:|---|---:|
| 2 | 8,624.6 | 3,300 | 1024 | 72.8µs / 140µs | 0.8s |
| 3 | 21,278 | 21,116 | 2048 | 272.5µs / 538µs | 5.8s |
| 4 | 55,542.6 | 54,476 | 4096 | 688.5µs / 1,376µs | 33.2s |
| 5 | **79,676.8** | 77,988 | 8192 | 2.31ms / 4.81ms | 157.0s |

**100 局确认（d5）**：均分 **82,486.84**、中位 77,988、p10 31,812、p90 127,760、
max 8192；2048/4096/8192 到达率 **100% / 70% / 36%**；平均 3,473.63 步；每步均值
2.258ms / p95 4.714ms / p99 6.353ms；峰值 71.16 MiB；报告
`evidence/exact-hell-d5-100.json`。相对旧 minimax d2 的 11,656.88 提升约 **7.1 倍**，
已超过 30k 与 50k 两档目标；这是**按当前真实确定性生成器规则**得到的，不是改规则或
改了计算概率。d4 20 局也已超过 30k；生产路由：hell `beginner/normal` 保留
Adversarial minimax d1，`standard` 用 exact d4，`strong/expert` 用 exact d5（默认最强
即 exact d5）。

**hard 4p 单局探针**：同一 seed 0，TDL 4p 为 272,492（9,538 步，max 16384，每步均值
12.35ms / p95 38.57ms，单局耗时约 120s；对比 d3 同 seed 154,952）。4p 有提升迹象，
但 100 局约需 3.3 小时，暂不作为生产默认、也不声称达标；后续继续评估 hard 的自适应
深度 / TDL 候选 + 真实 H2 复核，未确认前保持 hard 最强 TDL 3p 的 194,382.08。

**hard 4p 20 局确认（2026-12-27，commit 前工作树，`tdl-hard-d4-20.json`）**：均分
**217,924**（同前 20 seeds 的 d3 188,830，仅 +15.4%，目标 250,000 未达）、中位 208,152、
p10 123,591、p90 292,922、max 16384、平均 7,968.1 步、每步均值 13.33ms/p95 39.87ms；
20 局耗时 2,127.05s（约 35.5 分钟）、峰值 325.4 MiB。因为未达到既定 25 万门槛且 100 局
将约需数小时，**不把 hard 4p 设为生产默认**；hard 最强保持 TDL 3p 194,382.08。

**hard 自适应深度首试（失败）**：新增 bench-only `TdlAdaptiveAdvisor`（`--ai tdl-adaptive`，
空位 ≤8 时从 3p 升到 4p，否则 3p）；同一前 5 seed 均分 **147,627.2**（3p 同 5 seed 为
176,618.4；反而更低），每步 p95 42.5ms，5 局耗时 412.2s，阈值触发范围太宽；已停止
继续扫阈值，未接入生产路由。hard 仍保持 TDL 3p（100 局 194,382.08），4p 仍仅有
单 seed 探针，尚未达到 250k 目标。

**TDL 缓存大小探针（失败并回退）**：上游默认转置缓存仅 1 个 block。试过在
`LoadWeights` 后设 128 MiB / 16 MiB 表并在每次 `PickMove` 前清空：
seed 0 的 d4 均变为 282,088（基准缓存 1 为 272,492），16 MiB 时单局 64s（仍约
1.8 小时/100 局），128 MiB 时 220s；更糟的是 16 MiB 下 d3 20 局超过 300s（未设缓存
时约 55s），因为每步清空大表成本过高。已把该改动回退，bridge 保持原样；不采用。

**TDL 持久大缓存探针（失败并回退）**：进一步试了不清空、跨查询保留的 64 MiB / 128 MiB
缓存。seed 0 的 hard d4 均分 282,088，64 MiB 时单局约 39.7s、128 MiB 约 41.2s
（仍约 1.1 小时/100 局）；而 hard d3 20 局在 persistent 128 MiB 下均分 176,527，
低于默认 bridge 的 188,830（同为前 20 seed），且跨查询缓存会引入历史依赖，不能保证
提示查询不污染后续走子。该改动已完全回退，生产 hard 仍为 TDL 3p 194,382.08。

**TDL 价值差选择性深搜首试（过慢，已回退）**：用 `MoveValues` 统计 3 个 hard seed 的
TDL d3 前二价值差：中位 129.4、p25 34.3、≤10 的步占 9.4%。实现 bench-only
`TdlGapAdvisor`：前二合法方向价值差 ≤10 才调用 d4，否则 d3；20 局运行超过 300 秒
仍未完成（d4 单次代价过高，即使约 9% 的步也承担不起），因此未得到成绩、已撤销
原型并回退，未接入生产。hard 仍 TDL 3p 194,382.08。

**hard 混合候选重排首试（失败）**：新增 bench-only `HardHybridAdvisor`（`--ai hard-hybrid
--hybrid-k K`）：让 TDL d3 只提出前 K 个合法方向，再用真实 hard chance 的第一方
`PolicyExpectimaxAdvisor` depth2 对这 K 个方向评分重排。`K=2` 20 局均分 **41,269.8**
（max 4096、2048/4096 到达率未提升、每步均值 590µs/p95 1.36ms），远低于 TDL d3
同样 20 局的 **188,830**；原因是弱 Policy 分数覆盖了 TDL 的强排序。未采用、未接入
生产路由；hard 仍 TDL 3p 194,382.08（100 局）。保留 bench hook 供后续加权融合思路。

### 0c. 地狱 depth7 + 本次搜索缓存（进行中）

`HellExactAdvisor` 现在每次 `Suggest` 内使用搜索上下文缓存：生成器选择按盘面缓存、
`AfterActualSpawn`/`PlayerValue` 按 (盘面, 剩余玩家步) 缓存，缓存不跨请求，保持
确定性。先用 d6 low5 验证：分数与无缓存完全一致（65,204.8，逐 seed 同），耗时
100.3s vs 101.1s（缓存收益有限，但保留用于 d7）。

d7 low5（原低分簇 seed 0,4,13,31,36，单线程）：均分 **102,120**（d6 同 5 seed
65,204.8）、中位 78,704、p10 59,856、p90 156,092、max 8192；每步均值 20.4ms /
p95 42.4ms；5 局 430.2s，峰值 72.96 MiB。低分簇继续明显提升。

但 **d7 20 局粗筛（前 20 seeds，`--threads 4` 并行）没有达标**：均分 108,324.8
（d6 同前 20 为 104,898.6，仅 +3.3%）、中位 115,922、p10 59,852（低于目标 65,000，
且略低于 d6 100 局 p10 59,884.8）、p90 156,092、max 8192；4 线程下每步 p95 58.6ms。
分数簇显示 d7 把 9/20 拉低到 59,852–59,856（d6 同前 20 约 6/20 在 55–60k），
同时 10/20 到 153–156k；平均只小幅提高、低分尾部并未消失。按目标门槛未跑 100 局，
**不把 d7 写入生产**；生产维持 d6（standard d5 / expert d6），缓存代码保留（d6 low5
分数与无缓存一致；d7 探索用，未改变 d6 结果）。

## 失败/已撤销的候选

- `PolicyExpectimax` 叶子直接换成 TDL pattern（`method::common` 以及正确 specialized
  `4x6patt` 估算器都试过）：hard 20 局约 3.5k–4.6k，明显差于强第一方叶；已撤销
  该桥接入口和 CLI `--leaf`。
- TDL 标准搜索用于 hell：2.5k；不改用。
- 预测实际 hell spawner 的贪心确定性模型：8.6k；比 best-case minimax 差，已撤销。
- depth3：hard/easy 少量 seed 有小幅/中等提升但代价高，hell 反而退步；不默认启用。
- merge 1100/1000、snake 35 等单点扫描：hard 或 hell 至少一侧回退，未采用。

## 当前生产路由（桌面 / Android）

| 难度 | UI 强度 -> 引擎 | 权重备注 |
|---|---|---|
| normal（标准） | TDL 2/3/4p；桌面完整权重/Android 量化权重；加载失败回退 Policy depth1/2 | TDL 为主线；Android 用压缩权重，失败才用 Policy |
| easy | TDL 1p（入门/普通）/ TDL 2p（中等/强/最强）；加载失败回退 Policy depth1/2 | 桌面完整权重/Android 量化权重；加载失败回退第一方 Policy（真实 chance） |
| hard | TDL 1p/2p/3p；桌面完整权重/Android 量化权重；加载失败回退 Policy depth1/2/3 | 有 TDL 时最强档用 3p；加载失败时最强回退 3 层（用户反馈分数优先，已恢复） |
| hell | Adversarial depth1（入门/普通）；HellExactAdvisor 真实生成器深搜 depth5（中等）/ depth6（强/最强） | 不需权重；生成规则不变；强评估 + 得分项；入门/普通保留 minimax 安全回退 |

本文件记录的是本轮调优，**不自行批准 S5**；最终 100 局报告、KIT 日志与用户试玩确认
在后续提交/文档补齐。已同步更新旧 UI 的规则说明文本（不改布局/动画/音效）。

## Android 回退与“最高分固定 155640”排查（2026-12-28）

- **不是种子/随机数 bug**：桌面无权重 host 连续 12 次 `new_game`（difficulty=hell、
  不带 seed）得到 12 个不同 seed，初始 2/4 组合也不同；Android 14 模拟器清数据后
  连续 12 次新局同样 12 个不同 seed，且启动时 `localStorage={}`、最高分 0。
  显式 `new_game(seed=12345)` 两次才得到同一个 seed 与相同开局，这是测试用的
  可复现入口；普通新局不传固定 seed。日志 `evidence/seed-probe-desktop-noweights.log`、
  `evidence/seed-probe-android-final2.log`。
- **155,640 是 d6 AI 的高分簇**：`exact-hell-d6-100-threads4.json` 的 100 局里，
  36 局收束到 **155,640**、2 局 155,644；其余为 55,752–79,896 等离散簇；
  平均步数约 4,257，最高簇约 6,093 步。两端共用同一 C++ `HellExactAdvisor` d6，
  所以桌面与 Android 用同一 AI 自动演示时都会经常到达这个最高簇。
- **最高分显示不会每局变化**：它由 `localStorage` 的 `ai2048.best.v2.<difficulty>`
  持久化，只有当前局严格超过时才写入；新局分数从 0 开始，历史最高保留。因此
  155,640 会一直显示到出现更高分（例如 155,644 的少数 seed）。这与种子随机不矛盾。
- **Android 引擎优化历史与回退修正**：Debug APK 曾只有 JNI 包装层 `-O2`，核心/AI/
  session 在 `-O0`；修复后第一方引擎和 TDL bridge 均为 Debug `-O2`。为了提速曾把
  hard+expert 无权重回退从 Policy 3 层降到 2 层；用户反馈分数下降后已恢复 3 层
  （标准/简单回退仍为 1/2 层）。现在 Android 标准/简单/困难直接走 TDL，Policy 回退
  只在权重加载失败时使用。历史 API 34 同 seed 计时保留：`-O0` hard+expert d3
  933.6/326.9 ms；`-O2` d3 113.1/45.5 ms；临时 d2 试验 5.9/4.9 ms（已撤销）；
  `-O2` hell+expert 20.1/18.6 ms。日志
  `evidence/android-ai-bench-*-before-opt.log`、`*-final2.log`。软件渲染模拟器上旧
  Policy 回退自动演示约 3.2 步/秒（AI 回调为 `policy-expectimax-2`），桌面同前端约
  99 步/秒；该剩余耗时来自 WebView 绘制而非 AI，真机未验证。
- **桌面路由回归**：带 `4x6patt.w` 的 host 对 normal 三档仍返回
  `tdl2048+2p/3p/4p`（`evidence/desktop-weighted-standard-route.log`）；不传权重时返回
  `policy-expectimax-1/2/2`（`evidence/desktop-noweights-standard-fallback.log`）。

## Android 压缩 TDL 权重接入（2026-12-28，用户批准打包）

- **资产**：把 805,306,497 B 的原始 `4x6patt.w` 的 4 个值表按每 16 个 float32 一块
  量化为 int8，生成 83,886,172 B 的 `AI2048Q2` 资产（SHA256
  `188c53b621070a4a405870d6f9540d7374482605498b21e6c9ffcf5a8ea20cce`）；离线生成脚本
  `tools/quantize-tdl-weights.py`。APK 内该资产 deflate 后 60,655,722 B。
- **100 局基准（桌面 CLI 直接加载打包资产，与原权重同种子集对比）**：
  - 标准 2-ply：均分 **380,151**（原权重 393,240.56），中位 377,866，max_tile 32768。
  - 简单 2-ply：均分 **411,120**（原权重 449,015），中位 388,292，max_tile 32768。
  - 困难 3-ply：均分 **189,152**（原权重 194,382.08），中位 171,456，max_tile 16384。
  - 说明：这是同一 TDL 算法在量化权重上的分数，Android 与桌面同权重逐局一致；
    标准/简单/困难都达到或接近桌面量级，量化带来的均分损失约 2–8%（不同模式/种子）。
- **Android 14 API34 x86_64 实测**：TDL 路由标签 normal=2p/3p/4p，easy=1p/2p/2p，
  hard=1p/2p/3p；首次权重懒加载约 0.8–1.1 秒。标准 2-ply 全盘 seed 12345 通过
  Android WebView + JNI 得到 **333,968**，与桌面加载同一打包资产的 **333,968** 一致；
  labels 只有 `tdl2048+2p`。标准 3-ply 首步约 7 ms，4-ply 首步约 0.25–0.30 秒
  （初盘 14 空格，之后约 20–31 ms）；easy/hard 1–3-ply 首步约 3–8 ms（低于 4.5 ms
  的 JNI/WebView 往返下限噪声）。日志
  `evidence/tdl-packed-q8b16-*-100.json`、`android-tdl-normal-bench-opt.log`、
  `android-tdl-route-labels.log`、`android-tdl-final-fullgame-seed12345.log`
  （最终 APK 复跑，333,968）。
- **实现要点**：Android 从 APK 资产流式读取 `AI2048Q2`，按 block scale 反量化为
  float32 值表，复用同一套 TDL expectimax；首次 AI 请求在原生工作线程加载，约
  268 MB 常驻内存。Android 构建需 `-TdlWeights <packed.bin>`；权重资产不入 Git。
  TDL bridge 在 Android Debug 下加 `-O2`，并启用 `NOSHM` /
  `PREFER_GENERAL_INSTRUCTIONS`；上游仅有一处 `constexpr` 构造改为非 constexpr
  以兼容 Android libc++/Clang（MIT，见 `docs/THIRD_PARTY.md`）。
