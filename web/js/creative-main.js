// 创造工坊页面装配：当前桃色 UI + 无走棋 AI 的玩法规则。
//
// 标准端规则仍只走 C++ GameSession（index.html/main.js）；本文件只读写创造端自己的
// localStorage 键。这里没有 ai_move、没有 TDL 权重，也不加载任何 AI advisor。

import {
  BOARD_SIZES,
  CreativeGame,
  EQUAL_SPAWN_VALUES,
  FIB_SEQUENCE,
  FIB_SPAWN_VALUES,
  GOAL_TYPES,
  GOAL_VALUES,
  MERGE_GOALS,
  MODE_IDS,
  MODE_LABELS,
  MODE_NOTES,
  Rng,
  SCORE_GOALS,
  SPAWN_PRESETS,
  SURVIVAL_GOALS,
  TIME_LIMITS,
  createConfig,
  createRecipeTemplates,
  decodeRecipe,
  decodeLevelCode,
  encodeRecipe,
  generateSeed,
  localDayKey,
  seedToUint32,
} from './creative-engine.js';
import {
  generatePuzzle,
  solvePuzzle,
  starRating,
} from './creative-solver.js';
import { readCapabilities, installCapabilityClasses } from './capabilities.js';
import { installSelectMenuDismiss, setupSelectMenu } from './select-menu.js';
import { Sound } from './sound.js';
import {
  ACHIEVEMENTS,
  clearCreativeRecords,
  clearCreativeSave,
  createRecordKey,
  getBestScore,
  loadCreativeCollection,
  loadCreativeRecipes,
  loadCreativeRecords,
  loadCreativeSave,
  loadCreativeSettings,
  saveCreativeCollection,
  saveCreativeRecipes,
  saveCreativeSave,
  saveCreativeRecords,
  saveCreativeSettings,
  syncCreativeRun,
} from './creative-storage.js';

const MODE_SHORT_LABELS = {
  classic: '经典',
  daily: '每日',
  walls: '障碍',
  fibonacci: '斐波那契',
  double: '双倍',
  rotate: '旋转',
  limit: '限步',
  wild: '万能',
  ice: '冰冻',
  editor: '自制',
  timed: '限时',
  endless: '无尽',
  zen: '禅意',
  survival: '生存',
};

const DIRECTION_KEYS = {
  ArrowLeft: 0,
  ArrowRight: 1,
  ArrowUp: 2,
  ArrowDown: 3,
  a: 0,
  A: 0,
  d: 1,
  D: 1,
  w: 2,
  W: 2,
  s: 3,
  S: 3,
};

const ARROWS = ['←', '→', '↑', '↓'];
const TILE_PALETTE = [
  ['#fef0de', '#434b54'],
  ['#fee8ca', '#434b54'],
  ['#fdc573', '#434b54'],
  ['#ffab5c', '#fefcf7'],
  ['#fe8b54', '#fefcf7'],
  ['#fe6e55', '#fefcf7'],
  ['#c1c37b', '#fefcf7'],
  ['#8cc290', '#434b54'],
  ['#53beac', '#434b54'],
  ['#04b7d6', '#fefcf7'],
  ['#03b2f5', '#fefcf7'],
  ['#424c54', '#fefcf7'],
  ['#414b53', '#fefcf7'],
];
const DEEP_TILE = ['#3b444c', '#fefcf7'];
const WILD_TILE = ['#b78ad5', '#fefcf7'];

const capabilities = readCapabilities();
installCapabilityClasses(document, capabilities);

const el = {
  score: document.getElementById('score'),
  best: document.getElementById('best'),
  bestBox: document.getElementById('best-box'),
  mode: document.getElementById('mode'),
  size: document.getElementById('size'),
  goal: document.getElementById('goal'),
  ctlMode: document.getElementById('ctl-mode'),
  ctlSize: document.getElementById('ctl-size'),
  ctlGoal: document.getElementById('ctl-goal'),
  rules: document.getElementById('rules'),
  newGame: document.getElementById('new-game'),
  undo: document.getElementById('undo'),
  labOpen: document.getElementById('lab-open'),
  recipesOpen: document.getElementById('recipes-open'),
  statsOpen: document.getElementById('stats-open'),
  mute: document.getElementById('mute'),
  ruleSummary: document.getElementById('rule-summary'),
  stepSummary: document.getElementById('step-summary'),
  queue: document.getElementById('queue'),
  q0: document.getElementById('q0'),
  q1: document.getElementById('q1'),
  q2: document.getElementById('q2'),
  moves: document.getElementById('moves'),
  merges: document.getElementById('merges'),
  maxTile: document.getElementById('max-tile'),
  limitRow: document.getElementById('limit-row'),
  limitSteps: document.getElementById('limit-steps'),
  timeRow: document.getElementById('time-row'),
  timeLimit: document.getElementById('time-limit'),
  editorPanel: document.getElementById('editor-panel'),
  editorInfo: document.getElementById('editor-info'),
  editTool: document.getElementById('edit-tool'),
  editPlay: document.getElementById('edit-play'),
  genPuzzle: document.getElementById('gen-puzzle'),
  genDiff: document.getElementById('gen-diff'),
  findPath: document.getElementById('find-path'),
  copyCode: document.getElementById('copy-code'),
  importCode: document.getElementById('import-code'),
  levelList: document.getElementById('level-list'),
  saveLevel: document.getElementById('save-level'),
  openLevel: document.getElementById('open-level'),
  deleteLevel: document.getElementById('delete-level'),
  board: document.getElementById('board'),
  grid: document.getElementById('grid'),
  tiles: document.getElementById('tiles'),
  overlay: document.getElementById('overlay'),
  overlayTitle: document.getElementById('overlay-title'),
  overlayText: document.getElementById('overlay-text'),
  overlayContinue: document.getElementById('overlay-continue'),
  overlayUndo: document.getElementById('overlay-undo'),
  overlayRestart: document.getElementById('overlay-restart'),
  notice: document.getElementById('notice'),
  rulesModal: document.getElementById('rules-modal'),
  rulesBody: document.getElementById('rules-body'),
  rulesClose: document.getElementById('rules-close'),
  labModal: document.getElementById('lab-modal'),
  labClose: document.getElementById('lab-close'),
  labNote: document.getElementById('lab-note'),
  labPresets: document.getElementById('lab-presets'),
  labWeights: document.getElementById('lab-weights'),
  spawnMode: document.getElementById('spawn-mode'),
  previewCount: document.getElementById('preview-count'),
  bagNote: document.getElementById('bag-note'),
  recipesModal: document.getElementById('recipes-modal'),
  recipesClose: document.getElementById('recipes-close'),
  recipeTemplates: document.getElementById('recipe-templates'),
  recipeList: document.getElementById('recipe-list'),
  recipeCopy: document.getElementById('recipe-copy'),
  recipeSave: document.getElementById('recipe-save'),
  recipeImport: document.getElementById('recipe-import'),
  recipeUse: document.getElementById('recipe-use'),
  recipeShare: document.getElementById('recipe-share'),
  recipeDelete: document.getElementById('recipe-delete'),
  recipeNote: document.getElementById('recipe-note'),
  recordsModal: document.getElementById('records-modal'),
  recordsClose: document.getElementById('records-close'),
  recordsSummary: document.getElementById('records-summary'),
  achievementsList: document.getElementById('achievements-list'),
  recordsClear: document.getElementById('records-clear'),
  inputModal: document.getElementById('input-modal'),
  inputTitle: document.getElementById('input-title'),
  inputHelp: document.getElementById('input-help'),
  inputValue: document.getElementById('input-value'),
  inputCancel: document.getElementById('input-cancel'),
  inputConfirm: document.getElementById('input-confirm'),
};

let settings = loadCreativeSettings(localStorage);
let game = null;
let collection = loadCreativeCollection(localStorage);
let records = loadCreativeRecords(localStorage);
let recipes = loadCreativeRecipes(localStorage);
const sound = new Sound();
let gridState = { key: '', cells: [] };
let tileNodes = new Map();
let lastEndStatus = '';
let editorOptimalMoves = 0;
let editorRouteText = '';
let inputModalState = null;
let noticeTimer = null;
let weightInputs = [];
let weightOutputs = [];
let weightLabels = [];
let presetButtons = [];
let currentRunToken = '';
let timerLast = 0;
let timerDisplaySecond = -1;
const recipeTemplates = createRecipeTemplates();

function escapeHtml(value) {
  return String(value)
    .replace(/&/g, '&amp;')
    .replace(/</g, '&lt;')
    .replace(/>/g, '&gt;')
    .replace(/"/g, '&quot;');
}

function fillSelect(select, options, selectedValue) {
  select.innerHTML = '';
  for (const option of options) {
    const node = document.createElement('option');
    node.value = String(option.value);
    node.textContent = option.label;
    if (String(option.value) === String(selectedValue)) node.selected = true;
    select.appendChild(node);
  }
}

function showNotice(text) {
  if (noticeTimer !== null) {
    clearTimeout(noticeTimer);
    noticeTimer = null;
  }
  el.notice.textContent = String(text);
  el.notice.classList.remove('hidden');
  noticeTimer = setTimeout(() => {
    el.notice.classList.add('hidden');
    noticeTimer = null;
  }, 4200);
}

function hideNotice() {
  el.notice.classList.add('hidden');
}

function isModalShown(modal) {
  return Boolean(modal && modal.classList.contains('show'));
}

function anyModalShown() {
  return (
    isModalShown(el.rulesModal) ||
    isModalShown(el.labModal) ||
    isModalShown(el.recipesModal) ||
    isModalShown(el.recordsModal) ||
    isModalShown(el.inputModal)
  );
}

function monotonicNow() {
  return typeof performance !== 'undefined' && typeof performance.now === 'function'
    ? performance.now()
    : Date.now();
}

function makeRunToken() {
  return String(Date.now()) + '-' + Math.floor(Math.random() * 4294967296).toString(36);
}

function formatClock(ms) {
  const totalSeconds = Math.max(0, Math.ceil(ms / 1000));
  const minutes = Math.floor(totalSeconds / 60);
  const seconds = totalSeconds % 60;
  return String(minutes).padStart(2, '0') + ':' + String(seconds).padStart(2, '0');
}

function updateMuteUi() {
  el.mute.setAttribute('aria-pressed', sound.muted ? 'true' : 'false');
  el.mute.title = sound.muted ? '音效已关（M）' : '音效开（M）';
}

function toggleMute() {
  const muted = sound.toggleMuted();
  updateMuteUi();
  if (!muted) sound.unlock();
}

function modeMerge(mode) {
  return mode === 'fibonacci' ? 'fibonacci' : 'equal';
}

function currentWeights() {
  const merge = modeMerge(settings.mode);
  return (merge === 'fibonacci' ? settings.fibWeights : settings.equalWeights).slice();
}

function goalOptionValue(type, target) {
  return type === 'tile' ? String(target) : type + ':' + String(target);
}

function goalOptionLabel(type, target) {
  if (type === 'tile') return '合成 ' + target;
  if (type === 'score') return '分数 ' + target;
  if (type === 'merges') return '合并 ' + target + ' 次';
  if (type === 'survival') return '存活 ' + target + ' 步';
  return '不设目标 ∞';
}

function allowedGoalTypesFor(mode) {
  if (mode === 'daily' || mode === 'fibonacci' || mode === 'editor') return ['tile'];
  if (mode === 'endless' || mode === 'zen') return ['none'];
  return ['tile', 'score', 'merges', 'survival', 'none'];
}

function defaultGoalForMode(mode, size) {
  if (mode === 'daily') return { type: 'tile', target: 2048 };
  if (mode === 'fibonacci') return { type: 'tile', target: 2584 };
  if (mode === 'survival') return { type: 'survival', target: 100 };
  if (mode === 'endless' || mode === 'zen' || mode === 'timed') return { type: 'none', target: 0 };
  if (mode === 'editor') {
    return {
      type: 'tile',
      target: GOAL_VALUES.indexOf(settings.goal) !== -1 ? settings.goal : size === 3 ? 512 : 2048,
    };
  }
  return { type: 'tile', target: size === 3 ? 512 : 2048 };
}

function clampStoredGoal() {
  const allowed = allowedGoalTypesFor(settings.mode);
  if (GOAL_TYPES.indexOf(settings.goalType) === -1 || allowed.indexOf(settings.goalType) === -1) {
    const fallback = defaultGoalForMode(settings.mode, settings.size);
    settings.goalType = fallback.type;
    settings.goal = fallback.target;
  }
  if (settings.goalType === 'none') {
    settings.goal = 0;
    return;
  }
  settings.goal = Number(settings.goal);
  if (!Number.isFinite(settings.goal) || settings.goal <= 0) {
    const fallback = defaultGoalForMode(settings.mode, settings.size);
    settings.goalType = fallback.type;
    settings.goal = fallback.target;
  }
}

function buildConfigFromSettings() {
  const mode = settings.mode;
  const size = mode === 'daily' ? 4 : settings.size;
  const merge = modeMerge(mode);
  const weights = currentWeights();
  let goalType = settings.goalType;
  let goalTarget = settings.goal;
  if (mode === 'daily') {
    goalType = 'tile';
    goalTarget = 2048;
  } else if (mode === 'fibonacci') {
    goalType = 'tile';
    goalTarget = 2584;
  } else if (mode === 'endless' || mode === 'zen' || mode === 'timed') {
    if (mode !== 'timed' || allowedGoalTypesFor(mode).indexOf(goalType) === -1) {
      goalType = 'none';
      goalTarget = 0;
    }
  } else if (mode === 'survival' && allowedGoalTypesFor(mode).indexOf(goalType) === -1) {
    goalType = 'survival';
    goalTarget = 100;
  }
  if (goalType === 'none') goalTarget = 0;
  const overrides = {
    size,
    merge,
    goal: { type: goalType, target: goalTarget },
    spawn: {
      mode: settings.spawnMode,
      weights,
      preview: settings.preview,
      enabled: mode !== 'editor',
    },
    limits: {
      moves: mode === 'limit' || mode === 'editor' ? settings.moveLimit : null,
      seconds: mode === 'timed' ? settings.timeLimit : null,
    },
  };
  return createConfig(mode, overrides);
}

function syncSettingsFromGame(loadedGame) {
  if (!loadedGame) return;
  const config = loadedGame.config;
  settings.mode = config.mode;
  if (config.mode === 'daily') {
    settings.size = 4;
    settings.goalType = 'tile';
    settings.goal = 2048;
  } else {
    settings.size = config.size;
    if (config.mode === 'editor' || config.mode === 'fibonacci') {
      settings.goalType = 'tile';
      settings.goal = config.goal.target;
    } else {
      settings.goalType = config.goal.type;
      settings.goal = config.goal.target;
    }
    if (config.mode !== 'editor') {
      if (config.merge === 'fibonacci') {
        settings.fibWeights = config.spawn.weights.slice();
      } else {
        settings.equalWeights = config.spawn.weights.slice();
      }
      settings.spawnMode = config.spawn.mode;
      settings.preview = config.spawn.preview;
    }
    if (
      (config.mode === 'limit' || config.mode === 'editor') &&
      Number.isInteger(config.limits.moves) &&
      config.limits.moves > 0
    ) {
      settings.moveLimit = config.limits.moves;
    }
    if (config.limits.seconds !== null) settings.timeLimit = config.limits.seconds;
  }
  clampStoredGoal();
}

function saveSettings() {
  saveCreativeSettings(localStorage, settings);
}

function saveGame() {
  if (!game) return;
  const saved = game.toSave();
  saved.runToken = currentRunToken;
  saveCreativeSave(localStorage, saved);
}

function currentRecordKey() {
  if (!game) return '';
  return createRecordKey(game.config, {
    dayKey: game.dayKey,
    activeCode: game.activeCode,
  });
}

function updateBestScore() {
  recordCurrentRun();
}

function recordCurrentRun() {
  if (!game) return;
  if (game.config.mode === 'editor' && game.editing) return;
  if (!currentRunToken) currentRunToken = makeRunToken();
  const key = currentRecordKey();
  if (!key) return;
  records = syncCreativeRun(records, key, currentRunToken, {
    mode: game.config.mode,
    size: game.config.size,
    goalType: game.config.goal.type,
    goalTarget: game.config.goal.target,
    merge: game.config.merge,
    spawnMode: game.config.spawn.mode,
    weights: game.config.spawn.weights,
    preview: game.config.spawn.preview,
    limitMoves: game.config.limits.moves || 0,
    limitSeconds: game.config.limits.seconds || 0,
    wallCount: game.config.walls.length,
    name: game.config.name,
    activeCode: game.activeCode,
    score: game.score,
    moves: game.moves,
    maxTile: game.getMaxTile(),
    won: game.won,
    elapsedMs: game.elapsedMs,
  });
  saveCreativeRecords(localStorage, records);
}

function readBestForCurrent() {
  if (!game) return 0;
  if (game.config.mode === 'editor' && game.editing) return 0;
  return getBestScore(records, currentRecordKey());
}

function tileColor(value, merge, wild) {
  if (wild) return { background: WILD_TILE[0], color: WILD_TILE[1] };
  let index;
  if (merge === 'fibonacci') {
    index = FIB_SEQUENCE.indexOf(value);
  } else {
    index = Math.round(Math.log(value) / Math.log(2)) - 1;
  }
  if (!Number.isFinite(index) || index < 0) return { background: DEEP_TILE[0], color: DEEP_TILE[1] };
  if (index >= TILE_PALETTE.length) return { background: DEEP_TILE[0], color: DEEP_TILE[1] };
  return { background: TILE_PALETTE[index][0], color: TILE_PALETTE[index][1] };
}

function gapForSize(size) {
  if (size >= 6) return 6;
  if (size === 5) return 8;
  return 12;
}

function resetTiles() {
  tileNodes.clear();
  el.tiles.innerHTML = '';
}

function resetBoardView() {
  gridState.key = '';
  gridState.cells = [];
  resetTiles();
}

function ensureGrid() {
  if (!game) return false;
  const size = game.config.size;
  const walls = game.cells
    .map((tile) => (tile === '#' ? '1' : '0'))
    .join('');
  const key = String(size) + '|' + walls;
  if (gridState.key === key) return false;
  gridState.key = key;
  el.board.style.setProperty('--gap', String(gapForSize(size)) + 'px');
  el.grid.style.gridTemplateColumns = 'repeat(' + size + ', minmax(0, 1fr))';
  el.grid.style.gridTemplateRows = 'repeat(' + size + ', minmax(0, 1fr))';
  let markup = '';
  for (let index = 0; index < size * size; index += 1) {
    markup +=
      '<div class="grid-cell' +
      (game.cells[index] === '#' ? ' wall' : '') +
      '" data-index="' +
      index +
      '"></div>';
  }
  el.grid.innerHTML = markup;
  gridState.cells = Array.from(el.grid.children);
  resetTiles();
  return true;
}

function tileText(tile) {
  return tile.wild ? '★' : String(tile.value);
}

function applyTileAppearance(node, tile, merge) {
  const colors = tileColor(tile.value, merge, tile.wild);
  const classes = ['tile'];
  if (tile.wild) classes.push('t-wild');
  if (tile.frozen) classes.push('t-frozen');
  node.className = classes.join(' ');
  node.dataset.value = tile.wild ? '*' : String(tile.value);
  node.textContent = tileText(tile);
  node.style.background = colors.background;
  node.style.color = colors.color;
}

function layoutTile(node, tile, cell, cellWidth, cellHeight) {
  const text = tileText(tile);
  const length = text.length;
  let factor = 0.4;
  if (length === 3) factor = 0.33;
  else if (length === 4) factor = 0.27;
  else if (length === 5) factor = 0.22;
  else if (length >= 6) factor = 0.19;
  const fontSize = Math.max(10, Math.floor(Math.min(cellWidth, cellHeight) * factor));
  const x = cell.offsetLeft;
  const y = cell.offsetTop;
  const transform = 'translate3d(' + x + 'px, ' + y + 'px, 0)';
  node.style.width = cellWidth + 'px';
  node.style.height = cellHeight + 'px';
  node.style.fontSize = fontSize + 'px';
  node.style.setProperty('--tile-pos', transform);
  node.style.transform = transform;
  node.style.opacity = '1';
}

function animateTileClass(node, name) {
  node.classList.remove(name);
  void node.offsetWidth;
  node.classList.add(name);
  setTimeout(() => {
    node.classList.remove(name);
  }, 160);
}

/**
 * opts: { instant, ghosts, joined, born }。
 * 砖块节点按 tile.id 复用；被吸收的 ghost 用同一节点滑到目标后淡出。
 */
function renderBoard(opts) {
  if (!game) return;
  const options = opts || {};
  const rebuilt = ensureGrid();
  const instant = options.instant === true || rebuilt;
  if (instant) resetTiles();
  if (gridState.cells.length === 0) return;
  const cellWidth = gridState.cells[0].offsetWidth;
  const cellHeight = gridState.cells[0].offsetHeight;
  if (!cellWidth || !cellHeight) return;
  const merge = game.config.merge;
  const ghosts = options.ghosts || [];
  const joined = options.joined || [];
  const born = options.born || [];
  const ghostMap = new Map();
  for (const ghost of ghosts) ghostMap.set(ghost.id, ghost);
  const live = new Set();
  const newNodes = [];
  for (let index = 0; index < game.cells.length; index += 1) {
    const tile = game.cells[index];
    if (!tile || tile === '#') continue;
    live.add(tile.id);
    let node = tileNodes.get(tile.id);
    const isNew = !node;
    if (!node) {
      node = document.createElement('div');
      node.className = 'tile';
      el.tiles.appendChild(node);
      tileNodes.set(tile.id, node);
    }
    applyTileAppearance(node, tile, merge);
    layoutTile(node, tile, gridState.cells[index], cellWidth, cellHeight);
    if (!instant && isNew) newNodes.push(node);
    if (!instant && joined.indexOf(tile.id) !== -1) animateTileClass(node, 'merged');
  }
  if (!instant) {
    for (const node of newNodes) animateTileClass(node, 'new');
  }
  for (const [id, node] of Array.from(tileNodes.entries())) {
    if (live.has(id)) continue;
    const ghost = ghostMap.get(id);
    if (ghost && gridState.cells[ghost.to]) {
      const target = gridState.cells[ghost.to];
      const transform = 'translate3d(' + target.offsetLeft + 'px, ' + target.offsetTop + 'px, 0)';
      node.style.setProperty('--tile-pos', transform);
      node.style.transform = transform;
      node.style.opacity = '0';
      setTimeout(() => {
        if (node.parentNode) node.parentNode.removeChild(node);
        if (tileNodes.get(id) === node) tileNodes.delete(id);
      }, 220);
    } else {
      if (node.parentNode) node.parentNode.removeChild(node);
      tileNodes.delete(id);
    }
  }
}

function layoutBoardInstant() {
  if (game) renderBoard({ instant: true });
}

function updateQueue() {
  if (!game) return;
  el.q0.hidden = false;
  el.q1.hidden = game.config.spawn.preview < 2;
  el.q2.hidden = game.config.spawn.preview < 3;
  const nodes = [el.q0, el.q1, el.q2];
  for (let index = 0; index < nodes.length; index += 1) {
    const item = game.queue[index];
    if (!item) continue;
    nodes[index].textContent = item.wild ? '★' : String(item.value);
    const colors = tileColor(item.value, game.config.merge, item.wild);
    nodes[index].style.background = colors.background;
    nodes[index].style.color = colors.color;
    nodes[index].classList.toggle('wild', item.wild === true);
  }
}

function stepSummary() {
  if (!game) return '';
  const config = game.config;
  if (config.mode === 'editor') {
    if (game.editing) return '编辑中';
    const limit = config.limits.moves === null ? 0 : config.limits.moves;
    return '挑战中 · 剩余 ' + Math.max(0, limit - game.moves) + ' 步';
  }
  if (config.limits.seconds !== null) {
    return '剩余 ' + formatClock(game.remainingMs());
  }
  if (config.limits.moves !== null) {
    return '剩余 ' + Math.max(0, config.limits.moves - game.moves) + ' 步';
  }
  const goal = config.goal;
  if (config.mode === 'survival') {
    const targetText = goal.type === 'survival' ? '存活 ' + goal.target + ' 步' : goalOptionLabel(goal.type, goal.target);
    return targetText + ' · 压力 ' + (game.pressureTier + 1);
  }
  if (goal.type === 'score') return '目标 ' + goal.target + ' 分';
  if (goal.type === 'merges') return '目标 ' + goal.target + ' 次合并';
  if (goal.type === 'survival') return '存活 ' + goal.target + ' 步';
  if (goal.type === 'none') {
    if (config.mode === 'endless') return '无尽模式';
    if (config.mode === 'zen') return '无失败 · 自动清盘';
    if (config.mode === 'timed') return '限时高分';
    return '不设目标';
  }
  if (config.mode === 'daily') return '每日种子 ' + game.dayKey;
  if (config.modifiers.doubleSpawn) return '每步生成 ×2';
  if (config.modifiers.rotate) return '每步旋转';
  if (config.modifiers.wild) return '万能数字';
  if (config.modifiers.ice) return '冰冻方块';
  if (config.merge === 'fibonacci') return '合成数列';
  if (config.walls.length > 0) return '固定石块';
  return '目标 ' + goal.target;
}

function ruleSummary() {
  if (!game) return '';
  if (game.config.mode === 'editor') {
    return game.editing
      ? '自制关卡：选择工具并点击棋盘布置。'
      : '自制关卡：在限定步数内挑战棋盘。';
  }
  return MODE_NOTES[game.config.mode] || '';
}

function updateHud() {
  if (!game) return;
  el.score.textContent = String(game.score);
  el.best.textContent = String(Math.max(readBestForCurrent(), game.score));
  el.moves.textContent = String(game.moves);
  el.merges.textContent = String(game.merges);
  el.maxTile.textContent = String(game.getMaxTile());
  el.ruleSummary.textContent = ruleSummary();
  el.stepSummary.textContent = stepSummary();
  el.queue.hidden = game.config.mode === 'editor';
  updateQueue();
  const bestBefore = getBestScore(records, currentRecordKey());
  el.bestBox.classList.toggle('beaten', game.score > 0 && game.score > bestBefore);
}

function lockControl(control, select, locked) {
  control.classList.toggle('is-locked', locked);
  control.tabIndex = locked ? -1 : 0;
  control.setAttribute('aria-disabled', locked ? 'true' : 'false');
  select.disabled = locked;
}

function refreshGoalSelect() {
  const mode = settings.mode;
  const allowed = allowedGoalTypesFor(mode);
  if (allowed.indexOf(settings.goalType) === -1) {
    const fallback = defaultGoalForMode(mode, settings.size);
    settings.goalType = fallback.type;
    settings.goal = fallback.target;
  }
  const options = [];
  for (const type of allowed) {
    let targets;
    if (type === 'tile') {
      if (mode === 'daily') targets = [2048];
      else if (mode === 'fibonacci') targets = [2584];
      else targets = GOAL_VALUES.slice();
    } else if (type === 'score') targets = SCORE_GOALS.slice();
    else if (type === 'merges') targets = MERGE_GOALS.slice();
    else if (type === 'survival') targets = SURVIVAL_GOALS.slice();
    else targets = [0];
    if (type === settings.goalType && targets.indexOf(settings.goal) === -1) {
      targets.push(settings.goal);
      if (type === 'tile') targets.sort((a, b) => a - b);
    }
    for (const target of targets) {
      options.push({
        value: goalOptionValue(type, target),
        label: goalOptionLabel(type, target),
      });
    }
  }
  const target = goalOptionValue(settings.goalType, settings.goal);
  fillSelect(
    el.goal,
    options,
    target
  );
}

function ensureLimitOption(value) {
  const text = String(value);
  for (const option of el.limitSteps.options) {
    if (option.value === text) return;
  }
  const option = document.createElement('option');
  option.value = text;
  option.textContent = text + ' 步';
  el.limitSteps.appendChild(option);
}

function ensureTimeOption(value) {
  const text = String(value);
  for (const option of el.timeLimit.options) {
    if (option.value === text) return;
  }
  const option = document.createElement('option');
  option.value = text;
  option.textContent = text + ' 秒';
  el.timeLimit.appendChild(option);
}

function updateRuleUi() {
  if (!game) return;
  const mode = settings.mode;
  el.mode.value = mode;
  el.size.value = String(mode === 'daily' ? 4 : settings.size);
  refreshGoalSelect();
  lockControl(el.ctlSize, el.size, mode === 'daily');
  const goalLocked =
    mode === 'daily' ||
    mode === 'fibonacci' ||
    mode === 'endless' ||
    mode === 'zen' ||
    (mode === 'editor' && game.config.mode === 'editor' && !game.editing);
  lockControl(el.ctlGoal, el.goal, goalLocked);
  el.limitRow.hidden = !(mode === 'limit' || mode === 'editor');
  el.timeRow.hidden = mode !== 'timed';
  el.editorPanel.hidden = mode !== 'editor';
  el.labOpen.disabled = mode === 'daily' || mode === 'editor';
  const limit =
    game.config.limits.moves !== null ? game.config.limits.moves : settings.moveLimit;
  ensureLimitOption(limit);
  el.limitSteps.value = String(limit);
  const timeLimit = game.config.limits.seconds !== null ? game.config.limits.seconds : settings.timeLimit;
  ensureTimeOption(timeLimit);
  el.timeLimit.value = String(timeLimit);
  el.editTool.value = settings.editTool;
  el.genDiff.value = settings.genDiff;
  el.editPlay.textContent = game.editing ? '开始挑战 ▶' : '返回编辑 ✎';
  document.querySelector('.app.creative').classList.toggle('is-editing', game.editing);
  updateEditorInfo();
}

function updateEditorInfo() {
  if (!game || game.config.mode !== 'editor') {
    el.editorInfo.textContent = '';
    return;
  }
  if (game.editing) {
    let text = '在棋盘上摆放数字、石块；至少两个数字才能开始。';
    if (editorOptimalMoves > 0) text += ' 已找到最短解 ' + editorOptimalMoves + ' 步。';
    if (editorRouteText) text += ' 路线：' + editorRouteText;
    el.editorInfo.textContent = text;
  } else {
    const limit = game.config.limits.moves === null ? 0 : game.config.limits.moves;
    let text = '挑战中 · 剩余 ' + Math.max(0, limit - game.moves) + ' 步';
    if (game.optimalMoves > 0) text += ' · 最短解 ' + game.optimalMoves + ' 步';
    if (editorRouteText) text += ' · ' + editorRouteText;
    el.editorInfo.textContent = text;
  }
}

function hideOverlay() {
  el.overlay.classList.remove('show');
}

function showOverlay(title, text, canContinue, allowUndo) {
  el.overlayTitle.textContent = title;
  el.overlayText.textContent = text;
  el.overlayContinue.hidden = !canContinue;
  el.overlayUndo.hidden = allowUndo === false || !game || game.history.length === 0;
  el.overlay.classList.add('show');
}

function winOverlayText() {
  if (!game) return '';
  const goal = game.config.goal;
  let text = '';
  if (goal.type === 'tile') text = '已合成目标 ' + goal.target + '。';
  else if (goal.type === 'score') text = '已达到目标 ' + goal.target + ' 分。';
  else if (goal.type === 'merges') text = '已完成 ' + goal.target + ' 次合并。';
  else if (goal.type === 'survival') text = '已撑过 ' + goal.target + ' 步。';
  if (game.config.limits.seconds !== null) text += ' 用时 ' + formatClock(game.elapsedMs) + '。';
  if (game.config.mode === 'editor' && game.activeCode) {
    const limit = game.config.limits.moves === null ? 0 : game.config.limits.moves;
    const stars = starRating(game.moves, game.optimalMoves, limit);
    text += ' 本局 ' + game.moves + ' 步';
    if (game.optimalMoves > 0) text += ' · 最短解 ' + game.optimalMoves + ' 步';
    text += ' · ' + '★'.repeat(stars);
  }
  return text;
}

function refreshOverlay() {
  if (!game || game.editing) {
    hideOverlay();
    return;
  }
  const canContinue = game.paused && game.won && !game.over;
  if (canContinue) {
    showOverlay('目标达成', winOverlayText(), true);
    return;
  }
  if (!game.over) {
    hideOverlay();
    return;
  }
  if (lastEndStatus === 'moves') {
    showOverlay('挑战结束', '步数用完了。调整策略再试一次。', false);
  } else if (lastEndStatus === 'time') {
    showOverlay('时间到', '时间用完了。调整策略再试一次。', false, false);
  } else {
    showOverlay('棋盘已满', '没有可移动的方向了。撤销一步或重新挑战。', false);
  }
}

function refreshButtons() {
  if (!game) return;
  el.undo.disabled = game.history.length === 0;
}

function refreshAll(options) {
  if (!game) return;
  refreshButtons();
  updateRuleUi();
  updateHud();
  renderBoard({ instant: options && options.instant === true });
  refreshOverlay();
}

function findLevelIndex(code) {
  for (let index = 0; index < collection.levels.length; index += 1) {
    if (collection.levels[index].code === code) return index;
  }
  return -1;
}

function refreshLevelList() {
  const previous = el.levelList.value;
  el.levelList.innerHTML = '';
  const placeholder = document.createElement('option');
  placeholder.value = '';
  placeholder.textContent = '我的关卡 ' + collection.levels.length + '/8';
  el.levelList.appendChild(placeholder);
  for (let index = 0; index < collection.levels.length; index += 1) {
    const level = collection.levels[index];
    const option = document.createElement('option');
    option.value = String(index);
    let label = level.name;
    if (level.bestStars > 0) label += ' ' + '★'.repeat(level.bestStars);
    if (level.bestMoves > 0) label += ' · ' + level.bestMoves + '步';
    if (level.playCount > 0) label += ' · ' + level.wins + '/' + level.playCount;
    option.textContent = label;
    el.levelList.appendChild(option);
  }
  el.levelList.value = previous;
  if (el.levelList.value !== previous) el.levelList.value = '';
}

function recordEditorPlay(code) {
  const index = findLevelIndex(code);
  if (index < 0) return;
  collection.levels[index].playCount += 1;
  saveCreativeCollection(localStorage, collection);
  refreshLevelList();
}

function recordEditorWin(code) {
  if (!game || !code) return;
  const index = findLevelIndex(code);
  if (index < 0) return;
  const level = collection.levels[index];
  const limit = game.config.limits.moves === null ? 0 : game.config.limits.moves;
  const stars = starRating(game.moves, game.optimalMoves, limit);
  level.wins += 1;
  level.bestMoves = level.bestMoves === 0 ? game.moves : Math.min(level.bestMoves, game.moves);
  level.bestStars = Math.max(level.bestStars, stars);
  if (game.optimalMoves > 0) level.optimalMoves = game.optimalMoves;
  saveCreativeCollection(localStorage, collection);
  refreshLevelList();
}

function currentEditorCode() {
  if (!game || game.config.mode !== 'editor') return '';
  if (game.editing) return game.levelCode();
  if (game.activeCode) return game.activeCode;
  return game.levelCode();
}

function timerTick() {
  const now = monotonicNow();
  if (!game) {
    timerLast = now;
    return;
  }
  if (
    document.hidden ||
    game.over ||
    game.paused ||
    game.editing ||
    game.config.limits.seconds === null
  ) {
    timerLast = now;
    return;
  }
  const delta = timerLast > 0 ? now - timerLast : 0;
  timerLast = now;
  if (!(delta > 0)) return;
  const result = game.advanceClock(delta);
  if (result.expired) {
    lastEndStatus = 'time';
    timerDisplaySecond = 0;
    updateBestScore();
    refreshButtons();
    updateHud();
    refreshOverlay();
    saveGame();
    showNotice('时间到。');
    return;
  }
  const remaining = game.remainingMs();
  const second = remaining === null ? null : Math.ceil(remaining / 1000);
  if (second !== timerDisplaySecond) {
    timerDisplaySecond = second;
    el.stepSummary.textContent = stepSummary();
  }
}

function handleMoveResult(result) {
  if (!game) return;
  if (result.status === 'won' && game.config.mode === 'editor') {
    recordEditorWin(game.activeCode);
  }
  if (result.status === 'won') {
    lastEndStatus = 'won';
  } else if (result.status === 'moves' || result.status === 'time' || result.status === 'over') {
    lastEndStatus = result.status;
  } else if (result.status === 'zen-cleared') {
    lastEndStatus = '';
    showNotice('禅意模式：无路可走，已自动清盘，累计分数与步数保留。');
  } else {
    lastEndStatus = '';
    if (result.status === 'thawed') showNotice('冰冻方块已自动解冻。');
  }
  if (result.pressureUp) {
    showNotice('生存压力升级：等级 ' + (game.pressureTier + 1) + '，4/8/16 生成权重上升。');
  }
  updateBestScore();
  refreshButtons();
  updateHud();
  renderBoard(result);
  updateEditorInfo();
  refreshOverlay();
  saveGame();
}

function applyDirection(direction) {
  if (!game) return false;
  const result = game.applyMove(direction);
  if (!result.moved) return false;
  if (result.merges > 0) {
    sound.play('merge', 1 + Math.min(0.75, Math.log(game.getMaxTile() + 1) / 16));
  } else {
    sound.play('slide');
  }
  if (result.born.length > 0) sound.play('spawn');
  handleMoveResult(result);
  return true;
}

function undoMove() {
  if (!game || !game.undo()) return;
  hideOverlay();
  lastEndStatus = '';
  editorRouteText = '';
  resetBoardView();
  sound.play('undo');
  timerLast = monotonicNow();
  updateBestScore();
  refreshAll({ instant: true });
  saveGame();
}

function continueAfterWin() {
  if (!game || !game.continueGame()) return;
  lastEndStatus = '';
  timerLast = monotonicNow();
  hideOverlay();
  refreshAll({ instant: false });
  saveGame();
}

function startNewGame(options) {
  const opts = options || {};
  const config = buildConfigFromSettings();
  const dayKey = config.mode === 'daily' ? localDayKey() : '';
  const seed = config.mode === 'daily' ? seedToUint32(dayKey) : undefined;
  game = CreativeGame.newGame(config, { seed, dayKey });
  currentRunToken = makeRunToken();
  timerLast = monotonicNow();
  timerDisplaySecond = -1;
  editorOptimalMoves = 0;
  editorRouteText = '';
  lastEndStatus = '';
  hideOverlay();
  syncSettingsFromGame(game);
  saveSettings();
  resetBoardView();
  updateBestScore();
  refreshAll({ instant: true });
  saveGame();
  if (opts.notice) showNotice(opts.notice);
}

function deriveEndStatus() {
  if (!game || !game.over) return '';
  if (
    game.config.limits.seconds !== null &&
    game.elapsedMs >= game.config.limits.seconds * 1000
  ) {
    return 'time';
  }
  if (
    game.config.limits.moves !== null &&
    game.moves >= game.config.limits.moves
  ) {
    return 'moves';
  }
  return 'over';
}

function restoreSavedGame() {
  const raw = loadCreativeSave(localStorage);
  if (!raw) return false;
  if (raw.config && raw.config.mode === 'daily' && raw.dayKey !== localDayKey()) {
    clearCreativeSave(localStorage);
    return false;
  }
  try {
    const loaded = CreativeGame.fromSave(raw);
    game = loaded;
    currentRunToken =
      typeof raw.runToken === 'string' && raw.runToken.length > 0 && raw.runToken.length <= 80
        ? raw.runToken
        : makeRunToken();
    timerLast = monotonicNow();
    timerDisplaySecond = -1;
    syncSettingsFromGame(game);
    editorOptimalMoves = game.config.mode === 'editor' ? game.optimalMoves : 0;
    editorRouteText = '';
    lastEndStatus = game.over ? deriveEndStatus() : game.paused ? 'won' : '';
    hideOverlay();
    saveSettings();
    resetBoardView();
    updateBestScore();
    refreshAll({ instant: true });
    showNotice('已恢复上次创造工坊进度。');
    return true;
  } catch (error) {
    clearCreativeSave(localStorage);
    return false;
  }
}

function setMode(nextMode) {
  if (MODE_IDS.indexOf(nextMode) === -1) return;
  settings.mode = nextMode;
  if (nextMode === 'daily') settings.size = 4;
  const size = nextMode === 'daily' ? 4 : settings.size;
  if (nextMode === 'daily') {
    settings.goalType = 'tile';
    settings.goal = 2048;
  } else if (nextMode === 'fibonacci') {
    settings.goalType = 'tile';
    settings.goal = 2584;
  } else if (nextMode === 'editor') {
    if (settings.goalType !== 'tile' || GOAL_VALUES.indexOf(settings.goal) === -1) {
      settings.goalType = 'tile';
      settings.goal = size === 3 ? 512 : 2048;
    }
  } else if (nextMode === 'endless' || nextMode === 'zen' || nextMode === 'timed') {
    settings.goalType = 'none';
    settings.goal = 0;
  } else if (nextMode === 'survival') {
    settings.goalType = 'survival';
    settings.goal = 100;
  } else {
    if (settings.goalType === 'survival' || settings.goalType === 'none') {
      settings.goalType = 'tile';
      settings.goal = size === 3 ? 512 : 2048;
    }
    if (settings.goalType === 'tile' && GOAL_VALUES.indexOf(settings.goal) === -1) {
      settings.goal = size === 3 ? 512 : 2048;
    }
  }
  clampStoredGoal();
  saveSettings();
  startNewGame();
}

function setBoardSize(nextSize) {
  if (settings.mode === 'daily') return;
  const size = Number(nextSize);
  if (BOARD_SIZES.indexOf(size) === -1) return;
  settings.size = size;
  if (
    size === 3 &&
    settings.mode !== 'editor' &&
    settings.mode !== 'fibonacci' &&
    settings.goalType === 'tile' &&
    [128, 256, 512].indexOf(settings.goal) === -1
  ) {
    settings.goal = 512;
  }
  clampStoredGoal();
  saveSettings();
  startNewGame();
}

function setGoal(nextGoal) {
  if (settings.mode === 'daily' || settings.mode === 'fibonacci') return;
  if (settings.mode === 'endless' || settings.mode === 'zen') return;
  if (settings.mode === 'editor' && game && !game.editing) return;
  const raw = String(nextGoal);
  let type;
  let target;
  if (raw.indexOf(':') !== -1) {
    const parts = raw.split(':');
    type = parts[0];
    target = Number(parts[1]);
  } else {
    type = settings.mode === 'survival' ? 'survival' : 'tile';
    target = Number(raw);
  }
  if (allowedGoalTypesFor(settings.mode).indexOf(type) === -1) return;
  if (type === 'none') target = 0;
  if (type !== 'none' && (!Number.isFinite(target) || target <= 0)) return;
  settings.goalType = type;
  settings.goal = target;
  saveSettings();
  if (game) {
    if (!game.setGoal(type, target)) return;
    if (settings.mode === 'editor' && game.editing) {
      editorOptimalMoves = 0;
      editorRouteText = '';
    }
    timerLast = monotonicNow();
    if (!game.over) lastEndStatus = '';
    updateBestScore();
    saveGame();
    updateRuleUi();
    updateHud();
    refreshOverlay();
  } else {
    startNewGame();
  }
}

function setTimeLimit(nextLimit) {
  const limit = Number(nextLimit);
  if (!Number.isFinite(limit) || limit <= 0) return;
  settings.timeLimit = limit;
  saveSettings();
  if (settings.mode === 'timed') {
    startNewGame();
    return;
  }
  if (game && game.config.limits.seconds !== null) {
    startNewGame();
  }
}

function setMoveLimit(nextLimit) {
  const limit = Number(nextLimit);
  if (!Number.isInteger(limit) || limit <= 0) return;
  settings.moveLimit = limit;
  saveSettings();
  if (settings.mode === 'limit') {
    startNewGame();
    return;
  }
  if (settings.mode === 'editor' && game) {
    game.setEditorMoveLimit(limit);
    saveGame();
    updateRuleUi();
    updateHud();
    refreshOverlay();
  }
}

function updateWeightOutputs(weights) {
  const total = weights.reduce((sum, value) => sum + value, 0) || 1;
  for (let index = 0; index < weightOutputs.length; index += 1) {
    weightOutputs[index].textContent = ((weights[index] / total) * 100).toFixed(1) + '%';
  }
}

function buildWeightRows() {
  el.labWeights.innerHTML = '';
  weightInputs = [];
  weightOutputs = [];
  weightLabels = [];
  for (let index = 0; index < 4; index += 1) {
    const row = document.createElement('div');
    row.className = 'lab-weight-row';
    const label = document.createElement('span');
    label.className = 'weight-label';
    const input = document.createElement('input');
    input.type = 'range';
    input.min = '0';
    input.max = '100';
    input.step = '1';
    input.id = 'weight-' + index;
    input.addEventListener('input', () => {
      handleWeightInput(index, Number(input.value));
    });
    const output = document.createElement('output');
    output.id = 'weight-output-' + index;
    row.appendChild(label);
    row.appendChild(input);
    row.appendChild(output);
    el.labWeights.appendChild(row);
    weightLabels.push(label);
    weightInputs.push(input);
    weightOutputs.push(output);
  }
}

function buildPresetButtons() {
  el.labPresets.innerHTML = '';
  presetButtons = [];
  for (const preset of SPAWN_PRESETS) {
    const button = document.createElement('button');
    button.type = 'button';
    button.textContent = preset.label;
    button.addEventListener('click', () => {
      if (settings.mode === 'daily' || settings.mode === 'editor') return;
      applyGeneratedWeights(preset.weights.slice());
    });
    el.labPresets.appendChild(button);
    presetButtons.push({ button, preset });
  }
}

function applyGeneratedWeights(weights) {
  if (settings.mode === 'daily' || settings.mode === 'editor') return;
  if (settings.mode === 'fibonacci') settings.fibWeights = weights.slice();
  else settings.equalWeights = weights.slice();
  saveSettings();
  if (game) {
    game.setSpawnWeights(weights);
    saveGame();
    updateBestScore();
    updateHud();
  }
  updateLabUi();
  el.rulesBody.innerHTML = rulesHtml();
}

function handleWeightInput(index, value) {
  if (settings.mode === 'daily' || settings.mode === 'editor') return;
  const weights = currentWeights();
  weights[index] = Math.max(0, Math.min(100, Math.round(value)));
  if (weights.reduce((sum, item) => sum + item, 0) <= 0) weights[index] = 1;
  applyGeneratedWeights(weights);
}

function updateLabUi() {
  if (!game) return;
  const values = modeMerge(settings.mode) === 'fibonacci' ? FIB_SPAWN_VALUES : EQUAL_SPAWN_VALUES;
  const weights = currentWeights();
  const valuesLabel = ['数字 ', '数字 ', '数字 ', '数字 '];
  for (let index = 0; index < 4; index += 1) {
    if (!weightInputs[index]) continue;
    weightLabels[index].textContent = valuesLabel[index] + values[index];
    weightInputs[index].value = String(weights[index]);
    weightOutputs[index].textContent = '';
  }
  updateWeightOutputs(weights);
  el.spawnMode.value = settings.spawnMode;
  el.previewCount.value = String(settings.preview);
  const total = weights.reduce((sum, value) => sum + value, 0) || 1;
  const bagBase =
    settings.spawnMode === 'bag'
      ? '均衡牌库：按当前权重的比例预先组成 100 张牌并逐张抽取；撤销/恢复会连牌库和随机状态一起恢复。'
      : '独立随机：每次按权重抽一块。权重不必凑成 100，显示值为归一化百分比。';
  el.bagNote.textContent =
    bagBase +
    (settings.mode === 'survival'
      ? ' 生存压力每 20 步额外增加 4/8/16 的生成权重（最高 12 级）；牌库模式在升级时按新权重重建牌库。'
      : '');
  el.labNote.textContent =
    '当前用 ' + values.join(' / ') + ' 作为候选。权重至少保留一种；全部为 0 会被拒绝。';
  for (const entry of presetButtons) {
    let same = true;
    for (let index = 0; index < 4; index += 1) {
      if (entry.preset.weights[index] !== weights[index]) same = false;
    }
    entry.button.classList.toggle('active', same);
  }
  for (let index = 0; index < 4; index += 1) {
    if (weightInputs[index]) weightInputs[index].disabled = false;
  }
  const fixed = settings.mode === 'daily' || settings.mode === 'editor';
  for (let index = 0; index < 4; index += 1) {
    if (weightInputs[index]) weightInputs[index].disabled = fixed;
  }
  el.spawnMode.disabled = fixed;
  el.previewCount.disabled = fixed;
}

function openLab() {
  if (settings.mode === 'daily' || settings.mode === 'editor') {
    showNotice('当前玩法不使用可调的生成规则。');
    return;
  }
  updateLabUi();
  el.labModal.classList.add('show');
}

function closeLab() {
  el.labModal.classList.remove('show');
}

function buildRulesHtml() {
  const modeRows = MODE_IDS.map(
    (mode) =>
      '<tr><td>' +
      escapeHtml(MODE_LABELS[mode]) +
      '</td><td>' +
      escapeHtml(MODE_NOTES[mode]) +
      '</td></tr>'
  ).join('');
  let current = '';
  if (game) {
    const config = game.config;
    current =
      '<h3>当前局面</h3><ul>' +
      '<li>玩法：' +
      escapeHtml(MODE_LABELS[config.mode]) +
      '，棋盘 ' +
      config.size +
      '×' +
      config.size +
      '，目标 ' +
      goalOptionLabel(config.goal.type, config.goal.target) +
      (config.limits.seconds !== null ? '，时间上限 ' + config.limits.seconds + ' 秒' : '') +
      (config.limits.moves !== null ? '，步数上限 ' + config.limits.moves : '') +
      (config.mode === 'survival' ? '，压力等级 ' + (game.pressureTier + 1) : '') +
      '。</li>' +
      '<li>生成候选：' +
      (config.merge === 'fibonacci'
        ? FIB_SPAWN_VALUES.join(' / ')
        : EQUAL_SPAWN_VALUES.join(' / ')) +
      '；当前权重 ' +
      config.spawn.weights.join(' / ') +
      '（' +
      (config.spawn.mode === 'bag' ? '均衡牌库' : '独立随机') +
      '），预告 ' +
      config.spawn.preview +
      ' 块。</li>' +
      '<li>目标后可以继续挑战；有效移动才会保存/计数。</li></ul>';
  }
  return (
    '<h3>这是玩法工坊</h3>' +
    '<ul>' +
    '<li>支持 3×3、4×4、5×5、6×6。方向键 / WASD / 触屏滑动 / 棋盘按钮走子；U 撤回，R 重开，M 音量。</li>' +
    '<li><strong>创造端不提供走棋 AI</strong>：没有提示、自动演示、TDL/Policy 决策器，也不会访问 4×4 标准端的 AI。</li>' +
    '<li>“最短路线/生成谜题”使用离线 BFS 校验：只支持 4×4 等值合并并带石块的静态棋盘；预算内找不到不等于无解。</li>' +
    '<li>斐波那契用相邻两项合并；万能块可与任意普通数字合并；冰冻块阻挡一回合，下一次有效移动后解冻。</li>' +
    '<li>权重非负并自动归一化，不能全为 0。均衡牌库按权重组成 100 张牌，随机顺序由本局种子决定。</li>' +
    '<li>限时只在页面可见、未暂停且未结束时计时；切后台或锁屏暂停，恢复后继续。达到目标时计时暂停，选择继续后才恢复。</li>' +
    '<li>禅意模式无失败：无路可走时自动清盘，累计分数和步数保留。生存模式每 20 个有效移动升一级压力（最高 12 级），4/8/16 生成权重逐级上升。</li>' +
    '</ul>' +
    current +
    '<h3>全部玩法</h3>' +
    '<table class="rule-table"><tr><th>玩法</th><th>规则</th></tr>' +
    modeRows +
    '</table>' +
    '<p class="rule-note">标准端 4×4 的 C++ 规则与现有 AI 完全独立；创造端只保存自己的存档键。</p>'
  );
}

function rulesHtml() {
  return buildRulesHtml();
}

function showRules() {
  el.rulesBody.innerHTML = rulesHtml();
  el.rulesModal.classList.add('show');
}

function hideRules() {
  el.rulesModal.classList.remove('show');
}

function closeInputModal() {
  el.inputModal.classList.remove('show');
  inputModalState = null;
}

function openInputModal(options) {
  inputModalState = options || {};
  el.inputTitle.textContent = inputModalState.title || '输入';
  el.inputHelp.textContent = inputModalState.help || '';
  el.inputValue.value = inputModalState.value || '';
  el.inputValue.rows = inputModalState.rows || 3;
  const showInput = inputModalState.showInput !== false;
  el.inputValue.hidden = !showInput;
  el.inputConfirm.textContent = inputModalState.confirmLabel || '确定';
  el.inputCancel.textContent = inputModalState.cancelLabel || '取消';
  el.inputModal.classList.add('show');
  setTimeout(() => {
    if (showInput) {
      el.inputValue.focus();
      if (typeof el.inputValue.select === 'function') el.inputValue.select();
    } else {
      el.inputConfirm.focus();
    }
  }, 0);
}

function confirmInputModal() {
  if (!inputModalState) return;
  const state = inputModalState;
  let result = true;
  try {
    result = state.onConfirm ? state.onConfirm(el.inputValue.value) : true;
  } catch (error) {
    showNotice('输入处理失败：' + (error && error.message ? error.message : String(error)));
    result = false;
  }
  if (result !== false) closeInputModal();
}

function copyText(text) {
  try {
    if (navigator.clipboard && typeof navigator.clipboard.writeText === 'function') {
      navigator.clipboard.writeText(text).then(
        () => showNotice('已复制到剪贴板。'),
        () => {
          if (legacyCopy(text)) showNotice('已复制到剪贴板。');
          else showNotice('浏览器不允许自动复制，请手动选中文本。');
        }
      );
      return;
    }
  } catch (error) {
    // fall through to textarea selection
  }
  if (legacyCopy(text)) showNotice('已复制到剪贴板。');
  else showNotice('浏览器不允许自动复制，请手动选中文本。');
}

function legacyCopy(text) {
  const area = document.createElement('textarea');
  area.value = text;
  area.setAttribute('readonly', '');
  area.style.position = 'fixed';
  area.style.left = '-1000px';
  area.style.top = '0';
  document.body.appendChild(area);
  area.focus();
  area.select();
  let ok = false;
  try {
    ok = document.execCommand('copy');
  } catch (error) {
    ok = false;
  }
  document.body.removeChild(area);
  return ok;
}

function computeEditorOptimal() {
  if (!game || game.config.mode !== 'editor') return 0;
  if (game.config.size !== 4) return 0;
  const path = solvePuzzle(game.cells, game.config.goal.target, {
    size: 4,
    maxStates: 14000,
    maxDepth: 14,
  });
  return path === null ? 0 : path.length;
}

function startOrStopEditorChallenge() {
  if (!game || game.config.mode !== 'editor') return;
  if (game.editing) {
    if (game.getTileCount() < 2) {
      showNotice('请至少放置两个数字方块再开始挑战。');
      return;
    }
    editorOptimalMoves = computeEditorOptimal();
    editorRouteText = '';
    if (!game.startEditorChallenge(editorOptimalMoves)) return;
    currentRunToken = makeRunToken();
    timerLast = monotonicNow();
    lastEndStatus = '';
    hideOverlay();
    recordEditorPlay(game.activeCode);
    updateBestScore();
    refreshAll({ instant: true });
    saveGame();
    showNotice(
      editorOptimalMoves > 0
        ? '关卡开始！已找到最短解 ' + editorOptimalMoves + ' 步。'
        : '关卡开始！当前棋盘在搜索预算内未找到完整最短解。'
    );
  } else {
    game.stopEditorChallenge();
    currentRunToken = '';
    editorOptimalMoves = 0;
    editorRouteText = '';
    lastEndStatus = '';
    hideOverlay();
    refreshAll({ instant: true });
    saveGame();
    showNotice('已返回编辑模式，棋盘保留。');
  }
}

function editorCellFromEvent(event) {
  const target = event.target;
  if (!target || typeof target.closest !== 'function') return null;
  const cell = target.closest('.grid-cell');
  if (!cell) return null;
  return Number(cell.dataset.index);
}

function handleGridClick(event) {
  if (!game || game.config.mode !== 'editor' || !game.editing) return;
  const index = editorCellFromEvent(event);
  if (!Number.isInteger(index) || index < 0) return;
  const tool = el.editTool.value;
  let changed = false;
  if (tool === 'wall') changed = game.editorWall(index);
  else if (tool === 'erase') changed = game.editorErase(index);
  else changed = game.editorPlace(index, Number(tool));
  if (!changed) return;
  editorOptimalMoves = 0;
  editorRouteText = '';
  renderBoard({ instant: true });
  updateHud();
  updateEditorInfo();
  saveGame();
}

function generateEditorPuzzle() {
  if (!game || game.config.mode !== 'editor') return;
  const target = [16, 32, 64].indexOf(game.config.goal.target) !== -1
    ? game.config.goal.target
    : 32;
  const wantMoves = Number(el.genDiff.value) || 0;
  const randomRng = new Rng(generateSeed());
  const puzzle = generatePuzzle(target, wantMoves, () => randomRng.next());
  if (!puzzle) {
    showNotice('本次搜索没有找到已验证谜题，请再试一次。');
    return;
  }
  game.loadEditorLevel({
    size: 4,
    goal: target,
    limit: puzzle.moveLimit,
    cells: puzzle.cells,
    code: '',
    optimalMoves: puzzle.path.length,
  });
  settings.mode = 'editor';
  settings.size = 4;
  settings.goal = target;
  settings.moveLimit = puzzle.moveLimit;
  saveSettings();
  editorOptimalMoves = puzzle.path.length;
  editorRouteText = '';
  hideOverlay();
  resetBoardView();
  refreshAll({ instant: true });
  saveGame();
  showNotice(
    '谜题生成成功！已验证最短解 ' +
      puzzle.path.length +
      ' 步（' +
      puzzle.difficulty +
      '，预算内搜索）。'
  );
}

function findEditorPath() {
  if (!game || game.config.mode !== 'editor') {
    showNotice('“最短路线”只在自制关卡中使用。');
    return;
  }
  if (game.config.size !== 4) {
    showNotice('最短路线当前只支持 4×4 静态棋盘；其他尺寸未作精确求解。');
    return;
  }
  const path = solvePuzzle(game.cells, game.config.goal.target, {
    size: 4,
    maxStates: 14000,
    maxDepth: 14,
  });
  if (path === null) {
    showNotice('搜索预算内未找到路线；这不等于一定无解。');
    return;
  }
  const route = Array.from(path)
    .map((character) => ARROWS[Number(character)])
    .join(' ');
  editorRouteText = route;
  if (game.editing) editorOptimalMoves = path.length;
  updateEditorInfo();
  saveGame();
  showNotice('最短路线（' + path.length + ' 步）：' + route);
}

function loadLevelCode(code, notice) {
  let decoded;
  try {
    decoded = decodeLevelCode(code);
  } catch (error) {
    showNotice('关卡码无效：' + (error && error.message ? error.message : String(error)));
    return false;
  }
  if (!game || game.config.mode !== 'editor') {
    settings.mode = 'editor';
    settings.size = decoded.size;
    settings.goal = decoded.goal;
    settings.moveLimit = decoded.limit;
    saveSettings();
    startNewGame();
  }
  if (
    !game.loadEditorLevel({
      size: decoded.size,
      goal: decoded.goal,
      limit: decoded.limit,
      cells: decoded.cells,
      code,
      optimalMoves: 0,
    })
  ) {
    showNotice('关卡码中的棋盘无法载入。');
    return false;
  }
  settings.mode = 'editor';
  settings.size = decoded.size;
  settings.goal = decoded.goal;
  settings.moveLimit = decoded.limit;
  saveSettings();
  editorOptimalMoves = computeEditorOptimal();
  game.optimalMoves = editorOptimalMoves;
  editorRouteText = '';
  lastEndStatus = '';
  hideOverlay();
  resetBoardView();
  refreshAll({ instant: true });
  saveGame();
  if (notice) showNotice(notice);
  return true;
}

function currentCodeForSharing() {
  if (!game || game.config.mode !== 'editor') return '';
  return currentEditorCode();
}

function openCodeModal() {
  const code = currentCodeForSharing();
  if (!code) {
    showNotice('当前没有可分享的关卡码。');
    return;
  }
  openInputModal({
    title: '关卡码',
    help: '复制这段关卡码发给朋友；导入只接受本项目的关卡码。',
    value: code,
    rows: 3,
    confirmLabel: '复制',
    onConfirm: (value) => {
      copyText(value.trim());
      return true;
    },
  });
}

function importCodeModal() {
  openInputModal({
    title: '导入关卡码',
    help: '粘贴关卡码。尺寸、目标、步数上限和数字/石块会一起恢复。',
    value: '',
    rows: 3,
    confirmLabel: '导入',
    onConfirm: (value) => {
      const ok = loadLevelCode(value.trim(), '关卡码已导入。');
      return ok !== false;
    },
  });
}

function saveLevelModal() {
  const code = currentCodeForSharing();
  if (!code) {
    showNotice('当前没有可收藏的关卡。');
    return;
  }
  const existingIndex = findLevelIndex(code);
  const suggested =
    existingIndex >= 0 ? collection.levels[existingIndex].name : '我的挑战';
  openInputModal({
    title: '收藏关卡',
    help: '给关卡起个名字（最多 20 个字符）。最多收藏 8 个。',
    value: suggested,
    rows: 1,
    confirmLabel: '收藏',
    onConfirm: (value) => {
      const name = value.replace(/[<>]/g, '').trim().slice(0, 20) || '我的挑战';
      let index = findLevelIndex(code);
      if (index >= 0) {
        collection.levels[index].name = name;
      } else {
        collection.levels.unshift({
          name,
          code,
          playCount: 0,
          wins: 0,
          bestMoves: 0,
          bestStars: 0,
          optimalMoves: editorOptimalMoves,
        });
        collection.levels = collection.levels.slice(0, 8);
        index = 0;
      }
      saveCreativeCollection(localStorage, collection);
      refreshLevelList();
      el.levelList.value = String(index);
      showNotice('已收藏：' + name);
      return true;
    },
  });
}

function openSelectedLevel() {
  const raw = el.levelList.value;
  if (raw === '') {
    showNotice('请先选择一张收藏关卡。');
    return;
  }
  const index = Number(raw);
  const level = collection.levels[index];
  if (!level) {
    showNotice('关卡不存在。');
    return;
  }
  loadLevelCode(level.code, '已打开关卡：' + level.name);
}

function deleteSelectedLevel() {
  const raw = el.levelList.value;
  if (raw === '') {
    showNotice('请先选择要删除的关卡。');
    return;
  }
  const index = Number(raw);
  const level = collection.levels[index];
  if (!level) return;
  openInputModal({
    title: '删除关卡',
    help: '确定删除“' + level.name + '”吗？只删除收藏记录，不删除当前棋盘。',
    value: '',
    showInput: false,
    confirmLabel: '删除',
    cancelLabel: '保留',
    onConfirm: () => {
      collection.levels.splice(index, 1);
      saveCreativeCollection(localStorage, collection);
      refreshLevelList();
      showNotice('已删除收藏关卡。');
      return true;
    },
  });
}

function refreshRecipeList() {
  const previous = el.recipeList.value;
  el.recipeList.innerHTML = '';
  const placeholder = document.createElement('option');
  placeholder.value = '';
  placeholder.textContent = '已保存配方 ' + recipes.recipes.length + '/24';
  el.recipeList.appendChild(placeholder);
  for (let index = 0; index < recipes.recipes.length; index += 1) {
    const item = recipes.recipes[index];
    const option = document.createElement('option');
    option.value = String(index);
    option.textContent = item.name;
    el.recipeList.appendChild(option);
  }
  el.recipeList.value = previous;
  if (el.recipeList.value !== previous) el.recipeList.value = '';
}

function buildRecipeTemplateButtons() {
  el.recipeTemplates.innerHTML = '';
  for (const template of recipeTemplates) {
    const button = document.createElement('button');
    button.type = 'button';
    button.textContent = template.label;
    button.addEventListener('click', () => {
      if (applyRecipeCode(template.code, '已载入模板：' + template.label)) closeRecipes();
    });
    el.recipeTemplates.appendChild(button);
  }
}

function encodeCurrentRecipe() {
  if (!game) return '';
  if (game.config.mode === 'editor') {
    showNotice('自制关卡请使用“关卡码”分享固定棋盘。');
    return '';
  }
  if (game.config.mode === 'daily') {
    showNotice('每日挑战按日期生成，不作为配方码分享；请使用其它玩法。');
    return '';
  }
  if (game.editing) return '';
  try {
    return encodeRecipe(game.config, { seed: game.seed });
  } catch (error) {
    showNotice('当前配方无法分享：' + (error && error.message ? error.message : String(error)));
    return '';
  }
}

function applyRecipeCode(code, noticeText) {
  let recipe;
  try {
    recipe = decodeRecipe(code);
  } catch (error) {
    showNotice('配方码无效：' + (error && error.message ? error.message : String(error)));
    return false;
  }
  game = CreativeGame.newGame(recipe.config, { seed: recipe.seed });
  currentRunToken = makeRunToken();
  timerLast = monotonicNow();
  timerDisplaySecond = -1;
  editorOptimalMoves = 0;
  editorRouteText = '';
  lastEndStatus = '';
  hideOverlay();
  syncSettingsFromGame(game);
  saveSettings();
  resetBoardView();
  updateBestScore();
  refreshAll({ instant: true });
  saveGame();
  if (noticeText) showNotice(noticeText);
  return true;
}

function openRecipes() {
  refreshRecipeList();
  el.recipeNote.textContent =
    '模板与导入会以配方内的固定种子开新局。自制关卡用“关卡码”，每日挑战按日期生成；二者不走配方码。';
  el.recipesModal.classList.add('show');
}

function closeRecipes() {
  el.recipesModal.classList.remove('show');
}

function copyCurrentRecipe() {
  const code = encodeCurrentRecipe();
  if (!code) return;
  openInputModal({
    title: '配方分享码',
    help: '配方码只包含规则配置与公开种子，不含设置、存档或历史。复制后可发给朋友。',
    value: code,
    rows: 5,
    confirmLabel: '复制',
    onConfirm: (value) => {
      copyText(value.trim());
      return true;
    },
  });
}

function importRecipeModal() {
  openInputModal({
    title: '导入配方码',
    help: '粘贴以 C1. 开头的配方码。规则配置与公开种子会一起载入并开新局。',
    value: '',
    rows: 5,
    confirmLabel: '导入',
    onConfirm: (value) => {
      const ok = applyRecipeCode(value.trim(), '配方已导入并按固定种子开局。');
      if (ok) closeRecipes();
      return ok;
    },
  });
}

function saveCurrentRecipeModal() {
  const code = encodeCurrentRecipe();
  if (!code) return;
  const suggested = game.config.name || MODE_LABELS[game.config.mode] || '我的配方';
  openInputModal({
    title: '保存配方',
    help: '给配方起个名字（最多 24 个字符）。最多保存 24 个，同一配方再次保存会更新名称。',
    value: suggested,
    rows: 1,
    confirmLabel: '保存',
    onConfirm: (value) => {
      const name = value.replace(/[<>]/g, '').trim().slice(0, 24) || '我的配方';
      let existing = -1;
      for (let index = 0; index < recipes.recipes.length; index += 1) {
        if (recipes.recipes[index].code === code) existing = index;
      }
      if (existing >= 0) {
        recipes.recipes[existing].name = name;
      } else {
        recipes.recipes.unshift({ name, code });
        recipes.recipes = recipes.recipes.slice(0, 24);
        existing = 0;
      }
      saveCreativeRecipes(localStorage, recipes);
      refreshRecipeList();
      el.recipeList.value = String(existing);
      showNotice('已保存配方：' + name);
      return true;
    },
  });
}

function selectedRecipe() {
  const raw = el.recipeList.value;
  if (raw === '') {
    showNotice('请先选择一个已保存配方。');
    return null;
  }
  const recipe = recipes.recipes[Number(raw)];
  if (!recipe) {
    showNotice('配方不存在。');
    return null;
  }
  return recipe;
}

function useSelectedRecipe() {
  const recipe = selectedRecipe();
  if (!recipe) return;
  if (applyRecipeCode(recipe.code, '已载入配方：' + recipe.name)) closeRecipes();
}

function shareSelectedRecipe() {
  const recipe = selectedRecipe();
  if (!recipe) return;
  openInputModal({
    title: '配方分享码',
    help: '复制这段配方码。',
    value: recipe.code,
    rows: 5,
    confirmLabel: '复制',
    onConfirm: (value) => {
      copyText(value.trim());
      return true;
    },
  });
}

function deleteSelectedRecipe() {
  const raw = el.recipeList.value;
  if (raw === '') {
    showNotice('请先选择要删除的配方。');
    return;
  }
  const index = Number(raw);
  const recipe = recipes.recipes[index];
  if (!recipe) return;
  openInputModal({
    title: '删除配方',
    help: '确定删除“' + recipe.name + '”吗？只删除保存的配方，不影响当前棋盘。',
    value: '',
    showInput: false,
    confirmLabel: '删除',
    cancelLabel: '保留',
    onConfirm: () => {
      recipes.recipes.splice(index, 1);
      saveCreativeRecipes(localStorage, recipes);
      refreshRecipeList();
      showNotice('已删除保存的配方。');
      return true;
    },
  });
}

function achievementById(id) {
  for (const achievement of ACHIEVEMENTS) {
    if (achievement.id === id) return achievement;
  }
  return null;
}

function renderRecordsModal() {
  const keys = Object.keys(records.entries || {});
  const unlocked = new Set();
  for (const key of keys) {
    const entry = records.entries[key];
    for (const id of entry.achievements || []) unlocked.add(id);
  }
  if (keys.length === 0) {
    el.recordsSummary.innerHTML =
      '<p class="rule-note records-empty">还没有创造端对局记录。完成一步或开始一局后再回来查看。</p>';
  } else {
    let html = '';
    for (const mode of MODE_IDS) {
      const group = [];
      for (const key of keys) {
        const entry = records.entries[key];
        if (entry.mode === mode) group.push({ key, entry });
      }
      if (group.length === 0) continue;
      group.sort((a, b) => (b.entry.bestScore || 0) - (a.entry.bestScore || 0));
      html += '<h3>' + escapeHtml(MODE_LABELS[mode] || mode) + '</h3><div class="record-group">';
      for (const item of group) {
        const entry = item.entry;
        const name = entry.label ? '「' + escapeHtml(entry.label) + '」 ' : '';
        const sizeText = entry.size ? entry.size + '×' + entry.size : '';
        const goalText = entry.goalType
          ? goalOptionLabel(entry.goalType, entry.goalTarget)
          : '旧记录';
        const detail = [];
        if (entry.weights.length === 4) {
          detail.push(
            (entry.spawnMode === 'bag' ? '牌库' : '随机') +
              ' ' +
              entry.weights.join('/') +
              (entry.preview ? ' · 预告 ' + entry.preview : '')
          );
        }
        if (entry.limitMoves > 0) detail.push('步数上限 ' + entry.limitMoves);
        if (entry.limitSeconds > 0) detail.push('时间上限 ' + entry.limitSeconds + ' 秒');
        if (entry.wallCount > 0) detail.push('石块 ' + entry.wallCount);
        if (entry.activeCode) {
          detail.push('关卡码 ' + entry.activeCode.slice(0, 18) + (entry.activeCode.length > 18 ? '…' : ''));
        }
        const winRate =
          entry.goalType === 'none' || entry.goalType === ''
            ? '—'
            : entry.plays > 0
              ? Math.round((entry.wins / entry.plays) * 100) + '%'
              : '—';
        let badges = '';
        for (const id of entry.achievements || []) {
          const achievement = achievementById(id);
          if (achievement) badges += '<span class="achievement unlocked">' + escapeHtml(achievement.label) + '</span>';
        }
        html +=
          '<div class="record-card">' +
          '<div class="record-title">' +
          name +
          escapeHtml(sizeText) +
          ' · ' +
          escapeHtml(goalText) +
          '</div>' +
          (detail.length > 0 ? '<div class="record-detail">' + escapeHtml(detail.join(' · ')) + '</div>' : '') +
          '<div class="record-stats">' +
          '<span>次数 <b>' +
          entry.plays +
          '</b></span>' +
          '<span>胜利 <b>' +
          entry.wins +
          '</b></span>' +
          '<span>胜率 <b>' +
          winRate +
          '</b></span>' +
          '<span>最高分 <b>' +
          entry.bestScore +
          '</b></span>' +
          '<span>最大数字 <b>' +
          entry.maxTile +
          '</b></span>' +
          '<span>总步数 <b>' +
          entry.totalMoves +
          '</b></span>' +
          (entry.bestMoves > 0 ? '<span>最快达标 <b>' + entry.bestMoves + ' 步</b></span>' : '') +
          (entry.bestTimeMs > 0 ? '<span>最快用时 <b>' + formatClock(entry.bestTimeMs) + '</b></span>' : '') +
          '</div>' +
          (badges ? '<div class="record-achievements">' + badges + '</div>' : '') +
          '</div>';
      }
      html += '</div>';
    }
    el.recordsSummary.innerHTML = html || '<p class="rule-note records-empty">暂无可归类记录。</p>';
  }
  let achievementHtml = '';
  for (const achievement of ACHIEVEMENTS) {
    const isUnlocked = unlocked.has(achievement.id);
    achievementHtml +=
      '<div class="achievement-item' +
      (isUnlocked ? ' unlocked' : '') +
      '"><strong>' +
      escapeHtml(achievement.label) +
      '</strong><span>' +
      escapeHtml(achievement.desc) +
      '</span><em>' +
      (isUnlocked ? '已解锁' : '未解锁') +
      '</em></div>';
  }
  el.achievementsList.innerHTML = achievementHtml;
}

function openRecords() {
  renderRecordsModal();
  el.recordsModal.classList.add('show');
}

function closeRecords() {
  el.recordsModal.classList.remove('show');
}

function clearRecordsModal() {
  openInputModal({
    title: '清空创造端记录',
    help: '确定清空创造端的统计、最佳成绩与成就吗？不会影响标准端或当前棋盘，也不会删除关卡和配方收藏。',
    value: '',
    showInput: false,
    confirmLabel: '清空',
    cancelLabel: '取消',
    onConfirm: () => {
      clearCreativeRecords(localStorage);
      records = loadCreativeRecords(localStorage);
      renderRecordsModal();
      showNotice('已清空创造端记录。');
      return true;
    },
  });
}

function closeTopModal() {
  if (isModalShown(el.inputModal)) {
    closeInputModal();
    return true;
  }
  if (isModalShown(el.recipesModal)) {
    closeRecipes();
    return true;
  }
  if (isModalShown(el.recordsModal)) {
    closeRecords();
    return true;
  }
  if (isModalShown(el.labModal)) {
    closeLab();
    return true;
  }
  if (isModalShown(el.rulesModal)) {
    hideRules();
    return true;
  }
  return false;
}

function pointerIgnore(event) {
  const target = event.target;
  if (!target || typeof target.closest !== 'function') return false;
  return Boolean(target.closest('button') || target.closest('.modal'));
}

let pointerStart = null;

function onBoardPointerDown(event) {
  if (pointerIgnore(event)) return;
  if (anyModalShown() || !game || game.editing) return;
  pointerStart = {
    id: event.pointerId,
    x: event.clientX,
    y: event.clientY,
  };
}

function onBoardPointerUp(event) {
  if (!pointerStart || pointerStart.id !== event.pointerId) return;
  const start = pointerStart;
  pointerStart = null;
  if (!game || game.editing || anyModalShown()) return;
  const dx = event.clientX - start.x;
  const dy = event.clientY - start.y;
  if (Math.max(Math.abs(dx), Math.abs(dy)) < 20) return;
  let direction;
  if (Math.abs(dx) > Math.abs(dy)) direction = dx < 0 ? 0 : 1;
  else direction = dy < 0 ? 2 : 3;
  applyDirection(direction);
}

function onBoardPointerCancel() {
  pointerStart = null;
}

function isEditableTarget(target) {
  if (!target) return false;
  if (target.isContentEditable) return true;
  const tag = target.tagName;
  if (tag === 'INPUT' || tag === 'TEXTAREA' || tag === 'SELECT') return true;
  if (typeof target.closest === 'function' && target.closest('.ctl')) return true;
  return false;
}

function onDocumentKeyDown(event) {
  if (event.key === 'Escape' && closeTopModal()) {
    event.preventDefault();
    return;
  }
  if (anyModalShown() || isEditableTarget(event.target)) return;
  const direction = DIRECTION_KEYS[event.key];
  if (direction !== undefined) {
    event.preventDefault();
    applyDirection(direction);
    return;
  }
  if (event.key === 'u' || event.key === 'U' || event.key === 'Backspace') {
    event.preventDefault();
    undoMove();
  } else if (event.key === 'r' || event.key === 'R') {
    event.preventDefault();
    startNewGame();
  } else if (event.key === 'm' || event.key === 'M') {
    event.preventDefault();
    toggleMute();
  }
}

function onVisibilityChange() {
  timerLast = monotonicNow();
  if (document.hidden) {
    saveGame();
    saveSettings();
  } else if (game) {
    layoutBoardInstant();
  }
}

function bindEvents() {
  el.mode.addEventListener('change', () => setMode(el.mode.value));
  el.size.addEventListener('change', () => setBoardSize(el.size.value));
  el.goal.addEventListener('change', () => setGoal(el.goal.value));
  el.limitSteps.addEventListener('change', () => setMoveLimit(el.limitSteps.value));
  el.timeLimit.addEventListener('change', () => setTimeLimit(el.timeLimit.value));
  el.newGame.addEventListener('click', () => startNewGame());
  el.undo.addEventListener('click', () => undoMove());
  el.rules.addEventListener('click', () => showRules());
  el.rulesClose.addEventListener('click', () => hideRules());
  el.labOpen.addEventListener('click', () => openLab());
  el.labClose.addEventListener('click', () => closeLab());
  el.recipesOpen.addEventListener('click', () => openRecipes());
  el.recipesClose.addEventListener('click', () => closeRecipes());
  el.recipeCopy.addEventListener('click', () => copyCurrentRecipe());
  el.recipeImport.addEventListener('click', () => importRecipeModal());
  el.recipeSave.addEventListener('click', () => saveCurrentRecipeModal());
  el.recipeUse.addEventListener('click', () => useSelectedRecipe());
  el.recipeShare.addEventListener('click', () => shareSelectedRecipe());
  el.recipeDelete.addEventListener('click', () => deleteSelectedRecipe());
  el.statsOpen.addEventListener('click', () => openRecords());
  el.recordsClose.addEventListener('click', () => closeRecords());
  el.recordsClear.addEventListener('click', () => clearRecordsModal());
  el.mute.addEventListener('click', () => toggleMute());
  el.spawnMode.addEventListener('change', () => {
    if (settings.mode === 'daily' || settings.mode === 'editor') {
      updateLabUi();
      return;
    }
    settings.spawnMode = el.spawnMode.value === 'bag' ? 'bag' : 'weighted';
    if (game) {
      game.setSpawnMode(settings.spawnMode);
      saveGame();
    }
    saveSettings();
    updateBestScore();
    updateHud();
    updateLabUi();
    saveGame();
  });
  el.previewCount.addEventListener('change', () => {
    if (settings.mode === 'daily' || settings.mode === 'editor') {
      updateLabUi();
      return;
    }
    settings.preview = Number(el.previewCount.value) === 1 ? 1 : 3;
    if (game) game.setPreviewCount(settings.preview);
    saveSettings();
    updateHud();
    updateRuleUi();
    saveGame();
  });
  el.editTool.addEventListener('change', () => {
    settings.editTool = el.editTool.value;
    saveSettings();
  });
  el.genDiff.addEventListener('change', () => {
    settings.genDiff = el.genDiff.value;
    saveSettings();
  });
  el.editPlay.addEventListener('click', () => startOrStopEditorChallenge());
  el.genPuzzle.addEventListener('click', () => generateEditorPuzzle());
  el.findPath.addEventListener('click', () => findEditorPath());
  el.copyCode.addEventListener('click', () => openCodeModal());
  el.importCode.addEventListener('click', () => importCodeModal());
  el.saveLevel.addEventListener('click', () => saveLevelModal());
  el.openLevel.addEventListener('click', () => openSelectedLevel());
  el.deleteLevel.addEventListener('click', () => deleteSelectedLevel());
  el.overlayContinue.addEventListener('click', () => continueAfterWin());
  el.overlayUndo.addEventListener('click', () => undoMove());
  el.overlayRestart.addEventListener('click', () => startNewGame());
  el.inputCancel.addEventListener('click', () => closeInputModal());
  el.inputConfirm.addEventListener('click', () => confirmInputModal());
  el.grid.addEventListener('click', (event) => handleGridClick(event));
  el.board.addEventListener('pointerdown', onBoardPointerDown);
  el.board.addEventListener('pointerup', onBoardPointerUp);
  el.board.addEventListener('pointercancel', onBoardPointerCancel);
  document.addEventListener('keydown', onDocumentKeyDown);
  document.addEventListener('pointerdown', () => sound.unlock(), { capture: true });
  document.addEventListener('keydown', () => sound.unlock(), { capture: true });
  document.addEventListener('visibilitychange', onVisibilityChange);
  window.addEventListener('pagehide', () => {
    saveGame();
    saveSettings();
  });
  window.addEventListener('resize', () => layoutBoardInstant());
  window.addEventListener('orientationchange', () =>
    setTimeout(() => layoutBoardInstant(), 120)
  );
  el.inputModal.addEventListener('click', (event) => {
    if (event.target === el.inputModal) closeInputModal();
  });
  el.labModal.addEventListener('click', (event) => {
    if (event.target === el.labModal) closeLab();
  });
  el.recipesModal.addEventListener('click', (event) => {
    if (event.target === el.recipesModal) closeRecipes();
  });
  el.recordsModal.addEventListener('click', (event) => {
    if (event.target === el.recordsModal) closeRecords();
  });
  el.rulesModal.addEventListener('click', (event) => {
    if (event.target === el.rulesModal) hideRules();
  });
}

function initUi() {
  fillSelect(
    el.mode,
    MODE_IDS.map((mode) => ({
      value: mode,
      label: MODE_SHORT_LABELS[mode] || MODE_LABELS[mode],
    })),
    settings.mode
  );
  fillSelect(
    el.size,
    BOARD_SIZES.map((size) => ({ value: String(size), label: size + '×' + size })),
    String(settings.mode === 'daily' ? 4 : settings.size)
  );
  refreshGoalSelect();
  try {
    setupSelectMenu(el.mode);
    setupSelectMenu(el.size);
    setupSelectMenu(el.goal);
  } catch (error) {
    // 原生 select 仍可用；不因为装饰性菜单初始化失败而打断游戏。
  }
  installSelectMenuDismiss(document);
  buildWeightRows();
  buildPresetButtons();
  buildRecipeTemplateButtons();
  refreshRecipeList();
  refreshLevelList();
  updateMuteUi();
  bindEvents();
}

function boot() {
  if (!capabilities.creative) {
    window.location.replace('./index.html');
    return;
  }
  initUi();
  if (!restoreSavedGame()) {
    startNewGame();
  }
  timerLast = monotonicNow();
  setInterval(timerTick, 250);
  window.AI2048Creative = {
    newGame: (options) => {
      startNewGame(options || {});
      return game ? game.seed : null;
    },
    currentSeed: () => (game ? game.seed : null),
    move: (direction) => applyDirection(direction),
    undo: () => {
      undoMove();
      return game ? game.history.length : 0;
    },
    getState: () =>
      game
        ? {
            config: game.config,
            seed: game.seed,
            dayKey: game.dayKey,
            score: game.score,
            moves: game.moves,
            merges: game.merges,
            won: game.won,
            over: game.over,
            paused: game.paused,
            editing: game.editing,
            elapsedMs: game.elapsedMs,
            pressureTier: game.pressureTier,
            zenClears: game.zenClears,
            runToken: currentRunToken,
            cells: game.cells,
            queue: game.queue,
            historyLength: game.history.length,
          }
        : null,
    setMode: (mode) => setMode(mode),
    setBoardSize: (size) => setBoardSize(size),
    setGoal: (goal) => setGoal(goal),
    setTimeLimit: (limit) => setTimeLimit(limit),
    exportRecipe: () => encodeCurrentRecipe(),
    importRecipe: (code) => applyRecipeCode(code, '配方已导入。'),
    records: () => records,
    savedRecipes: () => recipes,
    importLevel: (code) => loadLevelCode(code, '关卡码已导入。'),
    generatePuzzle: (target, wantMoves) => generatePuzzle(target, wantMoves, Math.random),
  };
}

void boot();
