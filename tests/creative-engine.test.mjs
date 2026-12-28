// 创造端纯规则引擎/求解器的 Node 测试（不启动浏览器，不调用标准端 AI）。

import {
  CreativeGame,
  Rng,
  applyLevelCode,
  balancedBagCounts,
  buildBag,
  cloneCells,
  createConfig,
  decodeLevelCode,
  generateSeed,
  localDayKey,
  maxTileValue,
  normalizeConfig,
  rotateCells,
  seedToUint32,
  slideBoard,
  tileCount,
} from '../web/js/creative-engine.js';
import {
  difficultyName,
  generatePuzzle,
  pathGrade,
  solvePuzzle,
  starRating,
} from '../web/js/creative-solver.js';

let failures = 0;
function check(label, condition, detail = '') {
  if (condition) {
    console.log(`  ✓ ${label}`);
  } else {
    failures += 1;
    console.error(`  ✗ ${label}${detail ? `  —— ${detail}` : ''}`);
  }
}

function expectThrow(label, fn) {
  let threw = false;
  try {
    fn();
  } catch (error) {
    threw = true;
  }
  check(label, threw);
}

function makeCells(rows, size) {
  let id = 1000;
  const cells = [];
  for (let rowIndex = 0; rowIndex < size; rowIndex += 1) {
    const source = rows[rowIndex] || [];
    for (let column = 0; column < size; column += 1) {
      const value = column < source.length ? source[column] : null;
      if (value === null) cells.push(null);
      else if (value === '#') cells.push('#');
      else {
        id += 1;
        cells.push({ value, id, wild: false, frozen: false });
      }
    }
  }
  return cells;
}

function setBoard(game, rows) {
  game.cells = makeCells(rows, game.config.size);
  game.history = [];
  game.score = 0;
  game.moves = 0;
  game.merges = 0;
  game.combo = 0;
  game.won = false;
  game.over = false;
  game.paused = false;
  game.nextId = 9000;
  game.queue = [
    { value: 2, wild: false },
    { value: 4, wild: false },
    { value: 8, wild: false },
  ];
}

function forcedGame(config, rows) {
  const game = CreativeGame.newGame(config, { seed: 12345 });
  setBoard(game, rows);
  return game;
}

console.log('creative engine 测试：');

// 1. 配置/预设。
const classic = createConfig('classic');
check('经典预设：4×4、目标 2048、90/10/0/0', classic.size === 4 && classic.goal.target === 2048 && classic.spawn.weights.join(',') === '90,10,0,0');
check('经典预设没有额外修饰器', Object.values(classic.modifiers).every((value) => value === false));
const daily = createConfig('daily', { size: 6, goal: { target: 4096 }, spawn: { weights: [1, 2, 3, 4] } });
check('每日挑战锁定 4×4/2048/经典权重，忽略外部覆盖', daily.size === 4 && daily.goal.target === 2048 && daily.spawn.weights.join(',') === '90,10,0,0' && daily.merge === 'equal' && daily.walls.length === 0);
const fib = createConfig('fibonacci');
check('斐波那契预设合并规则和目标', fib.merge === 'fibonacci' && fib.goal.target === 2584);
const walls = createConfig('walls', { size: 5 });
check('障碍预设按棋盘生成墙体', walls.walls.join(',') === '6,12,18');
const limit = createConfig('limit');
check('限步预设默认 120 步', limit.limits.moves === 120);
const editor = createConfig('editor');
check('自制关卡预设不生成新块', editor.spawn.enabled === false && editor.merge === 'equal');
const quick = createConfig('classic', { size: 3 });
check('3×3 快速预设默认目标 512', quick.size === 3 && quick.goal.target === 512);
const sixteen = createConfig('classic', { spawn: { weights: [0, 0, 0, 100] } });
check('2/4/8/16 生成权重可保存', sixteen.spawn.weights.join(',') === '0,0,0,100');

expectThrow('全零权重被拒绝', () => createConfig('classic', { spawn: { weights: [0, 0, 0, 0] } }));
expectThrow('非法棋盘尺寸被拒绝', () => createConfig('classic', { size: 7 }));
expectThrow('重复墙体被拒绝', () => createConfig('classic', { walls: [1, 1] }));
expectThrow('版本不符配置被拒绝', () => normalizeConfig({ ...classic, version: 9 }));
expectThrow('负权重被拒绝', () => normalizeConfig({
  ...classic,
  spawn: { ...classic.spawn, weights: [-1, 10, 0, 0] },
}));

// 2. 随机/袋子/种子。
check(
  '均衡袋按权重分配 100 张卡片',
  balancedBagCounts([90, 10, 0, 0], 100).join(',') === '90,10,0,0' &&
    balancedBagCounts([55, 25, 15, 5], 100).join(',') === '55,25,15,5' &&
    balancedBagCounts([99, 1, 0, 0], 100).join(',') === '99,1,0,0'
);
const bag = buildBag(sixteen, new Rng(7));
check('袋子只有正权重数字', bag.length === 100 && bag.every((value) => value === 16));
check('RNG 同种子可复现', new Rng(12345).next() === new Rng(12345).next());
check('十进制种子转 uint32', seedToUint32('4294967295') === 4294967295 && seedToUint32('12') === 12);
check('日期键是本地 YYYYMMDD', localDayKey(new Date(2026, 11, 28)) === '20261228');
check('随机种子范围', Number.isInteger(generateSeed()) && generateSeed() >= 0);

// 3. 新局/初始生成。
const seededA = CreativeGame.newGame(classic, { seed: 321 });
const seededB = CreativeGame.newGame(classic, { seed: 321 });
check(
  '同种子初始棋盘/预告/RNG 一致',
  JSON.stringify(seededA.cells) === JSON.stringify(seededB.cells) &&
    JSON.stringify(seededA.queue) === JSON.stringify(seededB.queue) &&
    seededA.rng.getState() === seededB.rng.getState()
);
check('经典开局两块+三条预告', tileCount(seededA.cells) === 2 && seededA.queue.length === 3);
const only16 = CreativeGame.newGame(createConfig('classic', { size: 3, spawn: { weights: [0, 0, 0, 100] } }), { seed: 9 });
check('只在权重里选 16 时初始块全是 16', only16.cells.filter((tile) => tile && tile !== '#').every((tile) => tile.value === 16));

const emptyEditor = CreativeGame.newGame(editor, { seed: 11 });
check('自制关卡编辑态不生成块', emptyEditor.editing === true && tileCount(emptyEditor.cells) === 0);

// 4. 滑动/合并/障碍/冰/斐波那契/特殊块。
const slideLeft = slideBoard(makeCells([[2, 2, 4, 4]], 4), 4, 0, classic);
check('左滑合并 [2,2,4,4] → [4,8,0,0]', slideLeft.changed && slideLeft.cells.slice(0, 4).map((tile) => (tile ? tile.value : 0)).join(',') === '4,8,0,0');
check('合并得分与次数', slideLeft.gained === 12 && slideLeft.merges === 2);
const singleMerge = slideBoard(makeCells([[2, 2, 2, 2]], 4), 4, 0, classic);
check('同一步每个块最多合并一次', singleMerge.cells.slice(0, 4).map((tile) => (tile ? tile.value : 0)).join(',') === '4,4,0,0');
const slideRight = slideBoard(makeCells([[2, 2, null, 4]], 4), 4, 1, classic);
check('右滑方向正确', slideRight.cells.slice(0, 4).map((tile) => (tile ? tile.value : 0)).join(',') === '0,0,4,4');
const wallSlide = slideBoard(makeCells([[2, 2, '#', 2, 2]], 5), 5, 0, walls);
check('墙体阻断分段合并', wallSlide.cells.slice(0, 5).map((tile) => (tile === '#' ? '#' : tile ? tile.value : 0)).join(',') === '4,0,#,4,0');
const fibSlide = slideBoard(makeCells([[1, 2, 3, 5]], 4), 4, 0, fib);
check('斐波那契相邻数合并', fibSlide.cells.slice(0, 4).map((tile) => (tile ? tile.value : 0)).join(',') === '3,8,0,0' && fibSlide.gained === 11);
const iceBoard = makeCells([[2, 2, 4, 8]], 4);
iceBoard[2].frozen = true;
const iceSlide = slideBoard(iceBoard, 4, 0, classic);
check('冰冻块挡住本回合移动', iceSlide.cells.slice(0, 4).map((tile) => (tile ? tile.value : 0)).join(',') === '4,0,4,8');
const wildBoard = makeCells([[2, 4, 8, 16]], 4);
wildBoard[0].wild = true;
const wildSlide = slideBoard(wildBoard, 4, 0, createConfig('wild'));
check('万能块可和任意普通数字合并', wildSlide.cells[0].value === 8 && wildSlide.changed);
const wildWild = makeCells([[2, 2, 4, 8]], 4);
wildWild[0].wild = true;
wildWild[1].wild = true;
check('两个万能块合并为 4', slideBoard(wildWild, 4, 0, createConfig('wild')).cells[0].value === 4);
const rotated = rotateCells(makeCells([[1, 2, null, 3],[4, 5, null, 6],[null, null, null, null],[7, 8, null, 9]], 4), 4);
check('顺时针旋转 90°', rotated[0].value === 7 && rotated[3].value === 1 && rotated[12].value === 9);
const fiveByFive = slideBoard(makeCells([[2, 2, null, null, 2]], 5), 5, 0, createConfig('classic', { size: 5 }));
check('5×5 棋盘按 5 列滑动合并', fiveByFive.cells.slice(0, 5).map((tile) => (tile ? tile.value : 0)).join(',') === '4,2,0,0,0');
const rotateGame = forcedGame(createConfig('classic', { size: 4, modifiers: { rotate: true }, spawn: { enabled: false } }), [[null, 2, 4, null],[null, null, null, null],[null, null, null, null],[null, null, null, null]]);
const rotateMove = rotateGame.applyMove('left');
check(
  '旋转修饰器：先滑动再顺时针旋转',
  rotateMove.moved === true &&
    rotateGame.cells[3].value === 2 &&
    rotateGame.cells[7].value === 4 &&
    rotateGame.cells.filter((tile) => tile && tile !== '#').length === 2
);
const doubleGame = forcedGame(createConfig('classic', { size: 3, modifiers: { doubleSpawn: true }, spawn: { weights: [100, 0, 0, 0] } }), [[2, 2, null],[null, null, null],[null, null, null]]);
doubleGame.queue = [
  { value: 2, wild: false },
  { value: 2, wild: false },
  { value: 2, wild: false },
];
doubleGame.applyMove('left');
check('双倍生成：合并后补两块', doubleGame.cells.filter((tile) => tile && tile !== '#').length === 3);
const wildGame = CreativeGame.newGame(createConfig('classic', { size: 4, modifiers: { wild: true } }), { seed: 888 });
let sawWild = false;
for (let index = 0; index < 80; index += 1) {
  if (wildGame.drawRaw().wild) sawWild = true;
}
check('万能修饰器会以一定概率给出万能块', sawWild);

// 5. 冻结/解冻的游戏流程。
const iceGame = forcedGame(createConfig('classic', { size: 4, modifiers: { ice: true }, spawn: { enabled: false } }), [[2, null, 2, null],[null, null, null, null],[null, null, null, null],[null, null, null, null]]);
iceGame.cells[0].frozen = true;
const thawResult = iceGame.applyMove('left');
check('冰冻块阻挡本回合移动，但别段仍可移动', thawResult.moved === true && iceGame.cells[1].value === 2);
check('有效移动后所有旧冰冻状态清除', iceGame.cells.every((tile) => !tile || tile === '#' || tile.frozen === false));

// 6. 游戏目标/限制/继续/撤销。
const scoreGame = forcedGame(createConfig('classic', { size: 3, goal: { type: 'score', target: 4 }, spawn: { enabled: false } }), [[2, 2, null],[null, null, null],[null, null, null]]);
const scoreResult = scoreGame.applyMove(0);
check('分数目标达成触发胜利暂停', scoreResult.status === 'won' && scoreGame.paused && scoreGame.won && scoreGame.score === 4);
check('达标后可继续', scoreGame.continueGame() === true && scoreGame.paused === false);
const goalChange = forcedGame(createConfig('classic', { size: 3, goal: { target: 2048 }, spawn: { enabled: false } }), [[2, 2, null],[null, null, null],[null, null, null]]);
goalChange.applyMove(0);
check('修改目标数字会重置胜利状态并保留棋盘', goalChange.setGoalTarget(8) && goalChange.config.goal.target === 8 && goalChange.won === false && goalChange.paused === false && goalChange.getMaxTile() === 4);
const moveLimitGame = forcedGame(createConfig('classic', { size: 3, limits: { moves: 1 }, spawn: { enabled: false } }), [[2, 2, null],[null, null, null],[null, null, null]]);
const limitResult = moveLimitGame.applyMove(0);
check('步数限制到点结束（不是胜利）', limitResult.moved === true && limitResult.status === 'moves' && moveLimitGame.over);

const mergeLimitGame = forcedGame(createConfig('classic', { size: 3, goal: { type: 'merges', target: 1 }, spawn: { enabled: false } }), [[2, 2, null],[null, null, null],[null, null, null]]);
check('合并次数目标', mergeLimitGame.applyMove(0).status === 'won' && mergeLimitGame.merges === 1);
const survivalGame = forcedGame(createConfig('classic', { size: 3, goal: { type: 'survival', target: 1 }, spawn: { enabled: false } }), [[null, 2, 2],[null, null, null],[null, null, null]]);
const survivalResult = survivalGame.applyMove(0);
check('生存目标计有效步数', survivalResult.moved === true && survivalResult.status === 'won');
const undoGame = forcedGame(createConfig('classic', { size: 3, spawn: { enabled: false } }), [[2, 2, null],[null, null, null],[null, null, null]]);
const beforeUndo = JSON.stringify(undoGame.toSave());
const undoMove = undoGame.applyMove(0);
check('进行中的移动可撤销', undoMove.moved && undoGame.undo());
check('撤销恢复移动前精确状态', JSON.stringify(undoGame.toSave()) === beforeUndo && undoGame.getMaxTile() === 2 && undoGame.score === 0);
const repeatMove = undoGame.applyMove(0);
check('撤销后重新走子结果相同', repeatMove.moved && undoGame.getMaxTile() === 4 && undoGame.score === 4);

const dead = slideBoard(makeCells([[2, 4, 2],[4, 2, 4],[2, 4, 2]], 3), 3, 0, createConfig('classic', { size: 3 }));
check('无合法移动的棋盘确实无移动', dead.changed === false);
const deadGame = forcedGame(createConfig('classic', { size: 3 }), [[2, 4, 2],[4, 2, 4],[2, 4, 2]]);
const deadEnd = deadGame.checkEnd();
check('无合法移动判负', deadEnd.status === 'over' && deadGame.over);

// 7. 生成参数：预告、权重、均衡袋、16。
const previewGame = forcedGame(createConfig('classic', { size: 3, spawn: { preview: 1 } }), [[2, 2, null],[null, null, null],[null, null, null]]);
previewGame.setPreviewCount(1);
check('预告数量可设为 1', previewGame.config.spawn.preview === 1 && previewGame.queue.length === 3);
const weighted16 = forcedGame(createConfig('classic', { size: 3, spawn: { weights: [0, 0, 0, 100] } }), [[2, 2, null],[null, null, null],[null, null, null]]);
weighted16.queue = [weighted16.drawRaw(), weighted16.drawRaw(), weighted16.drawRaw()];
weighted16.applyMove(0);
check('新生成块遵守 16 权重', weighted16.cells.filter((tile) => tile && tile.value === 16).length >= 1);
const bagGame = CreativeGame.newGame(createConfig('classic', { size: 3, spawn: { mode: 'bag', weights: [100, 0, 0, 0] } }), { seed: 5 });
check('均衡牌库下所有开局/预告块来自袋中', bagGame.cells.filter((tile) => tile && tile !== '#').every((tile) => tile.value === 2) && bagGame.queue.every((item) => item.value === 2) && bagGame.bag.every((value) => value === 2));
const weightsGame = CreativeGame.newGame(classic, { seed: 44 });
weightsGame.setSpawnWeights([0, 0, 0, 100]);
check('修改生成权重后后续队列重抽为 16', weightsGame.queue.every((item) => item.value === 16));
weightsGame.setSpawnMode('bag');
check('切换成均衡牌库会重建袋子', weightsGame.bag.length === 97 && weightsGame.config.spawn.mode === 'bag' && weightsGame.bag.every((value) => value === 16));

// 8. 编辑器/关卡码/求解器。
const levelGame = CreativeGame.newGame(editor, { seed: 2 });
levelGame.editorWall(0);
levelGame.editorPlace(1, 4);
levelGame.editorPlace(2, 4);
levelGame.editorPlace(3, 16);
const levelCode = levelGame.levelCode();
check('编辑器可放数字/石块并生成关卡码', levelGame.getTileCount() === 3 && levelGame.cells[0] === '#' && levelCode.includes('x44g'));
const decodedLevel = decodeLevelCode(levelCode);
check('关卡码可逆（含 16 与石块）', decodedLevel.size === 4 && decodedLevel.goal === 2048 && decodedLevel.limit === 120 && decodedLevel.cells[0] === '#' && decodedLevel.cells[3].value === 16);
expectThrow('非法关卡码被拒绝', () => decodeLevelCode('4.zz.10.000'));
levelGame.setEditorMoveLimit(5);
check('编辑态可调整步数上限', levelGame.config.limits.moves === 5);
check('开始挑战后进入可玩状态并记住关卡码', levelGame.startEditorChallenge(2) && levelGame.editing === false && levelGame.activeCode.length > 0);
const editorMove = levelGame.applyMove(0);
check('自制关卡按等值合并并可走子', editorMove.moved === true && levelGame.moves === 1 && levelGame.getMaxTile() === 16);

// 9. 存读档：精确恢复、旧键兼容/坏档拒绝。
const saveGame = CreativeGame.newGame(classic, { seed: 2026 });
let saveDirection = null;
for (let direction = 0; direction < 4; direction += 1) {
  if (slideBoard(saveGame.cells, saveGame.config.size, direction, saveGame.config).changed) {
    saveDirection = direction;
    break;
  }
}
check('正常开局至少有一步可走', saveDirection !== null);
saveGame.applyMove(saveDirection);
const savedText = JSON.stringify(saveGame.toSave());
const loaded = CreativeGame.fromSave(JSON.parse(savedText));
check('读写档恢复棋盘/分数/预告/随机状态', JSON.stringify(loaded.toSave()) === savedText);
let nextDirection = null;
for (let direction = 0; direction < 4; direction += 1) {
  if (slideBoard(loaded.cells, loaded.config.size, direction, loaded.config).changed) {
    nextDirection = direction;
    break;
  }
}
if (nextDirection !== null) {
  saveGame.applyMove(nextDirection);
  loaded.applyMove(nextDirection);
}
check('读档后继续走子与未中断对局一致', nextDirection !== null && JSON.stringify(loaded.toSave()) === JSON.stringify(saveGame.toSave()));
const emptyEditorSave = CreativeGame.fromSave(JSON.parse(JSON.stringify(emptyEditor.toSave())));
check('空编辑器（0 分/0 步）也能读回', emptyEditorSave.editing === true && emptyEditorSave.getTileCount() === 0);
expectThrow('版本不符存档被拒绝', () => CreativeGame.fromSave({ ...JSON.parse(savedText), version: 9 }));
expectThrow('棋盘长度不符存档被拒绝', () => {
  const bad = JSON.parse(savedText);
  bad.cells.pop();
  CreativeGame.fromSave(bad);
});
expectThrow('负数分数存档被拒绝', () => {
  const bad = JSON.parse(savedText);
  bad.score = -1;
  CreativeGame.fromSave(bad);
});
const badHistory = JSON.parse(savedText);
badHistory.history = [{ cells: [] }, null];
check('坏历史记录不会阻止当前局恢复（撤销历史降级为空）', CreativeGame.fromSave(badHistory).history.length === 0);

// 10. BFS 关卡校验/星级。
check('BFS 找到一步合并到 4', solvePuzzle(makeCells([[null, null, 2, 2],[null, null, null, null],[null, null, null, null],[null, null, null, null]], 4), 4, { size: 4 }) === '0');
check('已经达到目标返回空路线', solvePuzzle(makeCells([[4, null, null, null],[null, null, null, null],[null, null, null, null],[null, null, null, null]], 4), 4, { size: 4 }) === '');
check('BFS 不用于不支持尺寸（返回未找到）', solvePuzzle(makeCells([[2, 2, null],[null, null, null],[null, null, null]], 3), 4) === null);
const random = (() => {
  const rng = new Rng(20261228);
  return () => rng.next();
})();
const puzzle = generatePuzzle(16, 3, random);
check('自动生成器只返回已验证 4×4 谜题', puzzle !== null && puzzle.size === 4 && puzzle.path.length >= 2);
if (puzzle) {
  let cells = puzzle.cells;
  for (const character of puzzle.path) {
    cells = slideBoard(cells, 4, Number(character), { merge: 'equal', modifiers: { wild: false } }).cells;
  }
  check('生成器给出的路线能实际到达目标', maxTileValue(cells) >= 16);
  check('难度/预算步数可显示', typeof puzzle.difficulty === 'string' && puzzle.moveLimit > 0);
  check('路线难度评分与星级函数可调用', pathGrade(puzzle.cells, puzzle.path, 4) >= puzzle.path.length && starRating(puzzle.path.length, puzzle.path.length, puzzle.moveLimit) === 3);
}
check('难度命名覆盖四档', difficultyName(3) === '简单' && difficultyName(4.5) === '普通' && difficultyName(6) === '困难' && difficultyName(8) === '专家');
check('星级按步数递减', starRating(10, 10, 12) === 3 && starRating(11, 10, 12) === 2 && starRating(12, 10, 12) === 1);

console.log('');
if (failures > 0) {
  console.error(`creative engine 测试失败：${failures} 项`);
  process.exit(1);
}
console.log('creative engine 测试通过');
