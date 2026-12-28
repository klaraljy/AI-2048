// 创造端独立的本地存储。
//
// 标准端的 ai2048.settings.v1 / ai2048.game.v1 / ai2048.best.v2.* 完全不动；
// 创造端使用自己的键和版本，避免升级时串档/覆盖。

import {
  BOARD_SIZES,
  CREATIVE_SAVE_VERSION,
  DEFAULT_WEIGHTS,
  MODE_IDS,
  SPAWN_PRESETS,
} from './creative-engine.js';

export const CREATIVE_SETTINGS_KEY = 'ai2048.creative.settings.v1';
export const CREATIVE_GAME_KEY = 'ai2048.creative.game.v1';
export const CREATIVE_LEVELS_KEY = 'ai2048.creative.levels.v1';
export const CREATIVE_RECORDS_KEY = 'ai2048.creative.records.v1';
export const CREATIVE_STORAGE_VERSION = 1;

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
    spawnMode: 'weighted',
    preview: 3,
    equalWeights: DEFAULT_WEIGHTS.slice(),
    fibWeights: DEFAULT_WEIGHTS.slice(),
    moveLimit: 120,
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
  if (typeof raw.goal === 'number' && Number.isFinite(raw.goal) && raw.goal > 0) {
    defaults.goal = raw.goal;
  }
  if (raw.spawnMode === 'weighted' || raw.spawnMode === 'bag') defaults.spawnMode = raw.spawnMode;
  if (raw.preview === 1 || raw.preview === 3) defaults.preview = raw.preview;
  if (validWeights(raw.equalWeights)) defaults.equalWeights = raw.equalWeights.slice();
  if (validWeights(raw.fibWeights)) defaults.fibWeights = raw.fibWeights.slice();
  if (Number.isInteger(raw.moveLimit) && raw.moveLimit > 0 && raw.moveLimit <= 99999) {
    defaults.moveLimit = raw.moveLimit;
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
    spawnMode: next.spawnMode,
    preview: next.preview,
    equalWeights: Array.isArray(next.equalWeights)
      ? next.equalWeights.slice()
      : DEFAULT_WEIGHTS.slice(),
    fibWeights: Array.isArray(next.fibWeights)
      ? next.fibWeights.slice()
      : DEFAULT_WEIGHTS.slice(),
    moveLimit: next.moveLimit,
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

function emptyRecords() {
  return { version: CREATIVE_STORAGE_VERSION, entries: {} };
}

export function loadCreativeRecords(storage) {
  const records = emptyRecords();
  const raw = readJson(storage, CREATIVE_RECORDS_KEY);
  if (!raw || raw.version !== CREATIVE_STORAGE_VERSION || !raw.entries || typeof raw.entries !== 'object') {
    return records;
  }
  for (const key of Object.keys(raw.entries)) {
    const entry = raw.entries[key];
    if (!entry || typeof entry !== 'object') continue;
    records.entries[key] = {
      bestScore: Number.isFinite(entry.bestScore) && entry.bestScore >= 0 ? entry.bestScore : 0,
    };
  }
  return records;
}

export function saveCreativeRecords(storage, records) {
  return writeJson(storage, CREATIVE_RECORDS_KEY, {
    version: CREATIVE_STORAGE_VERSION,
    entries: records && records.entries ? records.entries : {},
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
  const current = next.entries[key] || { bestScore: 0 };
  if (score > current.bestScore) next.entries[key] = { bestScore: score };
  return next;
}

export function clearCreativeData(storage) {
  return (
    clearCreativeSave(storage) &&
    removeKey(storage, CREATIVE_SETTINGS_KEY) &&
    removeKey(storage, CREATIVE_LEVELS_KEY) &&
    removeKey(storage, CREATIVE_RECORDS_KEY)
  );
}

export { SPAWN_PRESETS };
