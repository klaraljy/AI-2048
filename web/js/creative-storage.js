// 创造端独立的本地存储。
//
// 标准端的 ai2048.settings.v1 / ai2048.game.v1 / ai2048.best.v2.* 完全不动；
// 创造端使用自己的键和版本，避免升级时串档/覆盖。

import {
  BOARD_SIZES,
  CREATIVE_SAVE_VERSION,
  DEFAULT_WEIGHTS,
  GOAL_TYPES,
  MODE_IDS,
  RECIPE_CODE_MAX_LENGTH,
  RECIPE_CODE_PREFIX,
  SPAWN_PRESETS,
} from './creative-engine.js';

export const CREATIVE_SETTINGS_KEY = 'ai2048.creative.settings.v1';
export const CREATIVE_GAME_KEY = 'ai2048.creative.game.v1';
export const CREATIVE_LEVELS_KEY = 'ai2048.creative.levels.v1';
export const CREATIVE_RECORDS_KEY = 'ai2048.creative.records.v1';
export const CREATIVE_RECIPES_KEY = 'ai2048.creative.recipes.v1';
export const CREATIVE_STORAGE_VERSION = 1;
export const RECIPE_LIMIT = 24;
export const RECORD_RUN_LIMIT = 200;

function readJson(storage, key) {
  try {
    const raw = storage.getItem(key);
    if (raw === null || raw === undefined) return null;
    return JSON.parse(raw);
  } catch (error) {
    return null;
  }
}

function writeJson(storage, key, value) {
  try {
    storage.setItem(key, JSON.stringify(value));
    return true;
  } catch (error) {
    return false;
  }
}

function removeKey(storage, key) {
  try {
    storage.removeItem(key);
    return true;
  } catch (error) {
    return false;
  }
}

function validWeights(value) {
  if (!Array.isArray(value) || value.length !== 4) return false;
  let total = 0;
  for (const weight of value) {
    if (typeof weight !== 'number' || !Number.isFinite(weight) || weight < 0) return false;
    total += weight;
  }
  return total > 0;
}

export function defaultCreativeSettings() {
  return {
    mode: 'classic',
    size: 4,
    goal: 2048,
    goalType: 'tile',
    spawnMode: 'weighted',
    preview: 3,
    equalWeights: DEFAULT_WEIGHTS.slice(),
    fibWeights: DEFAULT_WEIGHTS.slice(),
    moveLimit: 120,
    timeLimit: 120,
    editTool: '2',
    genDiff: '0',
  };
}

export function loadCreativeSettings(storage) {
  const defaults = defaultCreativeSettings();
  const raw = readJson(storage, CREATIVE_SETTINGS_KEY);
  if (!raw || raw.version !== CREATIVE_STORAGE_VERSION) return defaults;
  if (MODE_IDS.indexOf(raw.mode) !== -1) defaults.mode = raw.mode;
  if (BOARD_SIZES.indexOf(raw.size) !== -1) defaults.size = raw.size;
  if (GOAL_TYPES.indexOf(raw.goalType) !== -1) defaults.goalType = raw.goalType;
  if (typeof raw.goal === 'number' && Number.isFinite(raw.goal) && raw.goal >= 0) {
    defaults.goal = raw.goal;
  }
  if (raw.spawnMode === 'weighted' || raw.spawnMode === 'bag') defaults.spawnMode = raw.spawnMode;
  if (raw.preview === 1 || raw.preview === 3) defaults.preview = raw.preview;
  if (validWeights(raw.equalWeights)) defaults.equalWeights = raw.equalWeights.slice();
  if (validWeights(raw.fibWeights)) defaults.fibWeights = raw.fibWeights.slice();
  if (Number.isInteger(raw.moveLimit) && raw.moveLimit > 0 && raw.moveLimit <= 99999) {
    defaults.moveLimit = raw.moveLimit;
  }
  if (typeof raw.timeLimit === 'number' && Number.isFinite(raw.timeLimit) && raw.timeLimit > 0 && raw.timeLimit <= 86400) {
    defaults.timeLimit = raw.timeLimit;
  }
  if (['2', '4', '8', '16', 'wall', 'erase'].indexOf(raw.editTool) !== -1) {
    defaults.editTool = raw.editTool;
  }
  if (['0', '3', '4', '5', '6'].indexOf(raw.genDiff) !== -1) defaults.genDiff = raw.genDiff;
  return defaults;
}

export function saveCreativeSettings(storage, settings) {
  const next = settings || {};
  return writeJson(storage, CREATIVE_SETTINGS_KEY, {
    version: CREATIVE_STORAGE_VERSION,
    mode: next.mode,
    size: next.size,
    goal: next.goal,
    goalType: next.goalType,
    spawnMode: next.spawnMode,
    preview: next.preview,
    equalWeights: Array.isArray(next.equalWeights)
      ? next.equalWeights.slice()
      : DEFAULT_WEIGHTS.slice(),
    fibWeights: Array.isArray(next.fibWeights)
      ? next.fibWeights.slice()
      : DEFAULT_WEIGHTS.slice(),
    moveLimit: next.moveLimit,
    timeLimit: next.timeLimit,
    editTool: next.editTool,
    genDiff: next.genDiff,
  });
}

export function loadCreativeSave(storage) {
  const raw = readJson(storage, CREATIVE_GAME_KEY);
  if (!raw || raw.version !== CREATIVE_SAVE_VERSION || !raw.config) return null;
  return raw;
}

export function saveCreativeSave(storage, saved) {
  return writeJson(storage, CREATIVE_GAME_KEY, saved);
}

export function clearCreativeSave(storage) {
  return removeKey(storage, CREATIVE_GAME_KEY);
}

function emptyCollection() {
  return { version: CREATIVE_STORAGE_VERSION, levels: [] };
}

export function loadCreativeCollection(storage) {
  const collection = emptyCollection();
  const raw = readJson(storage, CREATIVE_LEVELS_KEY);
  if (!raw || raw.version !== CREATIVE_STORAGE_VERSION || !Array.isArray(raw.levels)) {
    return collection;
  }
  for (const level of raw.levels) {
    if (
      level &&
      typeof level.name === 'string' &&
      typeof level.code === 'string' &&
      level.code.length > 0 &&
      level.code.length <= 256
    ) {
      collection.levels.push({
        name: level.name.slice(0, 20),
        code: level.code,
        playCount: Number.isInteger(level.playCount) && level.playCount >= 0 ? level.playCount : 0,
        wins: Number.isInteger(level.wins) && level.wins >= 0 ? level.wins : 0,
        bestMoves: Number.isInteger(level.bestMoves) && level.bestMoves > 0 ? level.bestMoves : 0,
        bestStars: Number.isInteger(level.bestStars) && level.bestStars >= 0 && level.bestStars <= 3 ? level.bestStars : 0,
        optimalMoves: Number.isInteger(level.optimalMoves) && level.optimalMoves >= 0 ? level.optimalMoves : 0,
      });
    }
  }
  collection.levels = collection.levels.slice(0, 8);
  return collection;
}

export function saveCreativeCollection(storage, collection) {
  return writeJson(storage, CREATIVE_LEVELS_KEY, {
    version: CREATIVE_STORAGE_VERSION,
    levels: (collection && collection.levels ? collection.levels : []).slice(0, 8),
  });
}

function emptyRecipes() {
  return { version: CREATIVE_STORAGE_VERSION, recipes: [] };
}

export function loadCreativeRecipes(storage) {
  const recipes = emptyRecipes();
  const raw = readJson(storage, CREATIVE_RECIPES_KEY);
  if (!raw || raw.version !== CREATIVE_STORAGE_VERSION || !Array.isArray(raw.recipes)) {
    return recipes;
  }
  for (const recipe of raw.recipes) {
    if (
      recipe &&
      typeof recipe.name === 'string' &&
      typeof recipe.code === 'string' &&
      recipe.code.length > 0 &&
      recipe.code.length <= RECIPE_CODE_MAX_LENGTH &&
      recipe.code.indexOf(RECIPE_CODE_PREFIX) === 0
    ) {
      recipes.recipes.push({
        name: recipe.name.replace(/[<>]/g, '').trim().slice(0, 24) || '未命名配方',
        code: recipe.code,
      });
    }
  }
  recipes.recipes = recipes.recipes.slice(0, RECIPE_LIMIT);
  return recipes;
}

export function saveCreativeRecipes(storage, recipes) {
  return writeJson(storage, CREATIVE_RECIPES_KEY, {
    version: CREATIVE_STORAGE_VERSION,
    recipes: (recipes && recipes.recipes ? recipes.recipes : []).slice(0, RECIPE_LIMIT),
  });
}

function emptyRecords() {
  return { version: CREATIVE_STORAGE_VERSION, entries: {}, runs: {} };
}

export const ACHIEVEMENTS = [
  { id: 'classic_512', label: '经典 · 512', desc: '经典模式中合成 512', modes: ['classic'], test: (state) => state.maxTile >= 512 },
  { id: 'classic_2048', label: '经典 · 2048', desc: '经典模式中合成 2048', modes: ['classic'], test: (state) => state.maxTile >= 2048 },
  { id: 'classic_score_goal', label: '经典 · 分数目标', desc: '经典模式完成分数目标', modes: ['classic'], test: (state) => state.goalType === 'score' && state.won },
  { id: 'classic_merge_goal', label: '经典 · 合并目标', desc: '经典模式完成合并次数目标', modes: ['classic'], test: (state) => state.goalType === 'merges' && state.won },
  { id: 'daily_goal', label: '每日 · 达标', desc: '完成当日每日挑战目标', modes: ['daily'], test: (state) => state.won },
  { id: 'walls_512', label: '障碍 · 512', desc: '障碍迷宫模式中合成 512', modes: ['walls'], test: (state) => state.maxTile >= 512 },
  { id: 'fibonacci_2584', label: '斐波那契 · 2584', desc: '斐波那契模式中合成 2584', modes: ['fibonacci'], test: (state) => state.maxTile >= 2584 },
  { id: 'double_1024', label: '双倍 · 1024', desc: '双倍生成模式中合成 1024', modes: ['double'], test: (state) => state.maxTile >= 1024 },
  { id: 'rotate_1024', label: '旋转 · 1024', desc: '旋转棋盘中合成 1024', modes: ['rotate'], test: (state) => state.maxTile >= 1024 },
  { id: 'limit_goal', label: '限步 · 达标', desc: '限步挑战中完成目标', modes: ['limit'], test: (state) => state.won },
  { id: 'wild_512', label: '万能 · 512', desc: '万能数字模式中合成 512', modes: ['wild'], test: (state) => state.maxTile >= 512 },
  { id: 'ice_512', label: '冰冻 · 512', desc: '冰冻方块模式中合成 512', modes: ['ice'], test: (state) => state.maxTile >= 512 },
  { id: 'editor_clear', label: '自制 · 通关', desc: '完成一张自制关卡', modes: ['editor'], test: (state) => state.won },
  { id: 'timed_5000', label: '限时 · 5000 分', desc: '限时挑战中获得 5000 分', modes: ['timed'], test: (state) => state.score >= 5000 },
  { id: 'timed_goal', label: '限时 · 达标', desc: '在限时挑战中完成目标', modes: ['timed'], test: (state) => state.goalType !== 'none' && state.won },
  { id: 'endless_100', label: '无尽 · 100 步', desc: '无尽模式中走满 100 个有效移动', modes: ['endless'], test: (state) => state.moves >= 100 },
  { id: 'endless_2048', label: '无尽 · 2048', desc: '无尽模式中合成 2048', modes: ['endless'], test: (state) => state.maxTile >= 2048 },
  { id: 'zen_200', label: '禅意 · 200 步', desc: '禅意模式中走满 200 个有效移动', modes: ['zen'], test: (state) => state.moves >= 200 },
  { id: 'zen_1024', label: '禅意 · 1024', desc: '禅意模式中合成 1024', modes: ['zen'], test: (state) => state.maxTile >= 1024 },
  { id: 'survival_100', label: '生存 · 100 步', desc: '生存模式中存活 100 步', modes: ['survival'], test: (state) => state.moves >= 100 },
  { id: 'survival_goal', label: '生存 · 达标', desc: '完成生存目标', modes: ['survival'], test: (state) => state.won },
];

const ACHIEVEMENT_IDS = ACHIEVEMENTS.map((achievement) => achievement.id);

function emptyRecordEntry() {
  return {
    bestScore: 0,
    maxTile: 0,
    plays: 0,
    wins: 0,
    totalMoves: 0,
    bestMoves: 0,
    bestTimeMs: 0,
    achievements: [],
    mode: '',
    size: 0,
    merge: '',
    goalType: '',
    goalTarget: 0,
    spawnMode: '',
    weights: [],
    preview: 0,
    limitMoves: 0,
    limitSeconds: 0,
    wallCount: 0,
    label: '',
    activeCode: '',
  };
}

function sanitizeAchievements(value) {
  if (!Array.isArray(value)) return [];
  const seen = new Set();
  const result = [];
  for (const id of value) {
    if (ACHIEVEMENT_IDS.indexOf(id) !== -1 && !seen.has(id)) {
      seen.add(id);
      result.push(id);
    }
  }
  return result;
}

function sanitizeRecordEntry(raw) {
  const entry = emptyRecordEntry();
  if (!raw || typeof raw !== 'object') return entry;
  const numeric = ['bestScore', 'maxTile', 'wins', 'totalMoves', 'bestMoves', 'bestTimeMs'];
  for (const field of numeric) {
    if (typeof raw[field] === 'number' && Number.isFinite(raw[field]) && raw[field] >= 0) {
      entry[field] = raw[field];
    }
  }
  if (Number.isInteger(raw.plays) && raw.plays >= 0) entry.plays = raw.plays;
  entry.achievements = sanitizeAchievements(raw.achievements);
  if (MODE_IDS.indexOf(raw.mode) !== -1) entry.mode = raw.mode;
  if (BOARD_SIZES.indexOf(raw.size) !== -1) entry.size = raw.size;
  if (raw.merge === 'equal' || raw.merge === 'fibonacci') entry.merge = raw.merge;
  if (GOAL_TYPES.indexOf(raw.goalType) !== -1) entry.goalType = raw.goalType;
  if (typeof raw.goalTarget === 'number' && Number.isFinite(raw.goalTarget) && raw.goalTarget >= 0) {
    entry.goalTarget = raw.goalTarget;
  }
  if (raw.spawnMode === 'weighted' || raw.spawnMode === 'bag') entry.spawnMode = raw.spawnMode;
  if (Array.isArray(raw.weights) && raw.weights.length === 4 && validWeights(raw.weights)) {
    entry.weights = raw.weights.slice();
  }
  if (raw.preview === 1 || raw.preview === 3) entry.preview = raw.preview;
  if (Number.isInteger(raw.limitMoves) && raw.limitMoves >= 0) entry.limitMoves = raw.limitMoves;
  if (typeof raw.limitSeconds === 'number' && Number.isFinite(raw.limitSeconds) && raw.limitSeconds >= 0) {
    entry.limitSeconds = raw.limitSeconds;
  }
  if (Number.isInteger(raw.wallCount) && raw.wallCount >= 0) entry.wallCount = raw.wallCount;
  if (typeof raw.label === 'string') entry.label = raw.label.slice(0, 60);
  if (typeof raw.activeCode === 'string') entry.activeCode = raw.activeCode.slice(0, 256);
  return entry;
}

export function loadCreativeRecords(storage) {
  const records = emptyRecords();
  records.runs = {};
  const raw = readJson(storage, CREATIVE_RECORDS_KEY);
  if (!raw || raw.version !== CREATIVE_STORAGE_VERSION || !raw.entries || typeof raw.entries !== 'object') {
    return records;
  }
  for (const key of Object.keys(raw.entries)) {
    const entry = sanitizeRecordEntry(raw.entries[key]);
    records.entries[key] = entry;
  }
  if (raw.runs && typeof raw.runs === 'object' && !Array.isArray(raw.runs)) {
    const tokens = Object.keys(raw.runs).slice(-RECORD_RUN_LIMIT);
    for (const token of tokens) {
      const run = raw.runs[token];
      if (
        run &&
        typeof run === 'object' &&
        typeof run.key === 'string' &&
        typeof run.winCounted === 'boolean' &&
        Number.isInteger(run.lastMoves) &&
        run.lastMoves >= 0 &&
        token.length > 0 &&
        token.length <= 80
      ) {
        records.runs[token] = {
          key: run.key,
          lastMoves: run.lastMoves,
          winCounted: run.winCounted,
        };
      }
    }
  }
  return records;
}

export function saveCreativeRecords(storage, records) {
  return writeJson(storage, CREATIVE_RECORDS_KEY, {
    version: CREATIVE_STORAGE_VERSION,
    entries: records && records.entries ? records.entries : {},
    runs: records && records.runs ? records.runs : {},
  });
}

export function createRecordKey(config, context) {
  const ctx = context || {};
  const parts = [
    config.mode,
    String(config.size),
    config.merge,
    config.goal.type + ':' + String(config.goal.target),
    config.spawn.mode + ':' + String(config.spawn.preview) + ':' + config.spawn.weights.join('/'),
    [
      config.modifiers.doubleSpawn ? 'double' : '',
      config.modifiers.rotate ? 'rotate' : '',
      config.modifiers.wild ? 'wild' : '',
      config.modifiers.ice ? 'ice' : '',
    ].join(','),
    'limit:' + String(config.limits.moves) + ':' + String(config.limits.seconds),
    'walls:' + config.walls.join(','),
  ];
  if (config.mode === 'daily') parts.push('day:' + (ctx.dayKey || ''));
  if (config.mode === 'editor') parts.push('code:' + (ctx.activeCode || ''));
  return parts.join('|');
}

export function getBestScore(records, key) {
  if (!records || !records.entries || !records.entries[key]) return 0;
  return records.entries[key].bestScore || 0;
}

export function noteBestScore(records, key, score) {
  const next = records || emptyRecords();
  if (!next.entries) next.entries = {};
  const current = next.entries[key] || emptyRecordEntry();
  if (score > current.bestScore) current.bestScore = score;
  next.entries[key] = current;
  return next;
}

export function syncCreativeRun(records, key, token, state) {
  const next = records || emptyRecords();
  if (!next.entries) next.entries = {};
  if (!next.runs) next.runs = {};
  if (
    typeof key !== 'string' ||
    key.length === 0 ||
    typeof token !== 'string' ||
    token.length === 0 ||
    token.length > 80 ||
    !state ||
    typeof state !== 'object'
  ) {
    return next;
  }
  let entry = next.entries[key];
  if (!entry || typeof entry !== 'object') {
    entry = emptyRecordEntry();
  } else {
    entry = sanitizeRecordEntry(entry);
  }
  next.entries[key] = entry;
  if (MODE_IDS.indexOf(state.mode) !== -1) entry.mode = state.mode;
  if (BOARD_SIZES.indexOf(state.size) !== -1) entry.size = state.size;
  if (state.merge === 'equal' || state.merge === 'fibonacci') entry.merge = state.merge;
  if (GOAL_TYPES.indexOf(state.goalType) !== -1) entry.goalType = state.goalType;
  if (typeof state.goalTarget === 'number' && Number.isFinite(state.goalTarget) && state.goalTarget >= 0) {
    entry.goalTarget = state.goalTarget;
  }
  if (state.spawnMode === 'weighted' || state.spawnMode === 'bag') entry.spawnMode = state.spawnMode;
  if (Array.isArray(state.weights) && state.weights.length === 4 && validWeights(state.weights)) {
    entry.weights = state.weights.slice();
  }
  if (state.preview === 1 || state.preview === 3) entry.preview = state.preview;
  if (Number.isInteger(state.limitMoves) && state.limitMoves >= 0) entry.limitMoves = state.limitMoves;
  if (
    typeof state.limitSeconds === 'number' &&
    Number.isFinite(state.limitSeconds) &&
    state.limitSeconds >= 0
  ) {
    entry.limitSeconds = state.limitSeconds;
  }
  if (Number.isInteger(state.wallCount) && state.wallCount >= 0) entry.wallCount = state.wallCount;
  if (typeof state.name === 'string') entry.label = state.name.slice(0, 60);
  if (typeof state.activeCode === 'string') entry.activeCode = state.activeCode.slice(0, 256);

  let run = next.runs[token];
  if (!run || run.key !== key) {
    run = { key, lastMoves: 0, winCounted: false };
    next.runs[token] = run;
    entry.plays += 1;
  }
  const score = Number.isFinite(state.score) && state.score >= 0 ? state.score : 0;
  const moves = Number.isInteger(state.moves) && state.moves >= 0 ? state.moves : 0;
  const maxTile = Number.isFinite(state.maxTile) && state.maxTile >= 0 ? state.maxTile : 0;
  if (score > entry.bestScore) entry.bestScore = score;
  if (maxTile > entry.maxTile) entry.maxTile = maxTile;
  entry.totalMoves = Math.max(0, entry.totalMoves + (moves - run.lastMoves));
  run.lastMoves = moves;
  if (state.won === true && !run.winCounted) {
    entry.wins += 1;
    run.winCounted = true;
    if (entry.bestMoves === 0 || moves < entry.bestMoves) entry.bestMoves = moves;
    const elapsed = Number.isFinite(state.elapsedMs) && state.elapsedMs > 0 ? state.elapsedMs : 0;
    if (elapsed > 0 && (entry.bestTimeMs === 0 || elapsed < entry.bestTimeMs)) {
      entry.bestTimeMs = elapsed;
    }
  }
  for (const achievement of ACHIEVEMENTS) {
    if (
      achievement.modes.indexOf(state.mode) !== -1 &&
      entry.achievements.indexOf(achievement.id) === -1 &&
      achievement.test(state)
    ) {
      entry.achievements.push(achievement.id);
    }
  }
  const tokens = Object.keys(next.runs);
  while (tokens.length > RECORD_RUN_LIMIT) {
    delete next.runs[tokens.shift()];
  }
  return next;
}

export function clearCreativeRecords(storage) {
  return removeKey(storage, CREATIVE_RECORDS_KEY);
}

export function clearCreativeData(storage) {
  return (
    clearCreativeSave(storage) &&
    removeKey(storage, CREATIVE_SETTINGS_KEY) &&
    removeKey(storage, CREATIVE_LEVELS_KEY) &&
    removeKey(storage, CREATIVE_RECORDS_KEY) &&
    removeKey(storage, CREATIVE_RECIPES_KEY)
  );
}

export { SPAWN_PRESETS };
