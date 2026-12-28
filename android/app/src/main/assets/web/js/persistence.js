// 设置与当前对局的本地持久化。
//
// 这里只负责“读写和校验数据形状”，不碰 DOM、不碰引擎。对局本身只存种子和有效移动
// 序列；恢复时由 C++ 引擎按同一份 core 规则重放，因此棋盘、分数、随机数状态和可撤销
// 历史都由引擎重建，不会出现“前端存的棋盘和引擎不一致”的第二份真相。

export const SETTINGS_KEY = 'ai2048.settings.v1';
export const GAME_KEY = 'ai2048.game.v1';
export const SAVE_VERSION = 1;

const DIRECTIONS = {
  up: 'U',
  down: 'D',
  left: 'L',
  right: 'R',
};

function readJson(storage, key) {
  try {
    const raw = storage.getItem(key);
    if (raw === null || raw === undefined) return null;
    const value = JSON.parse(raw);
    return value && typeof value === 'object' ? value : null;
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

function nonEmptyString(value) {
  return typeof value === 'string' && value.length > 0;
}

/** 恢复设置；只返回形状正确的字段，是否属于当前合法选项由 main.js 再校验。 */
export function loadSettings(storage) {
  if (!storage) return null;
  const value = readJson(storage, SETTINGS_KEY);
  if (!value || value.version !== SAVE_VERSION) return null;
  if (
    !nonEmptyString(value.difficulty) ||
    !nonEmptyString(value.strength) ||
    !nonEmptyString(value.speed)
  ) {
    return null;
  }
  return {
    difficulty: value.difficulty,
    strength: value.strength,
    speed: value.speed,
  };
}

export function saveSettings(storage, settings) {
  if (!storage) return false;
  return writeJson(storage, SETTINGS_KEY, {
    version: SAVE_VERSION,
    difficulty: settings.difficulty,
    strength: settings.strength,
    speed: settings.speed,
  });
}

/** 当前对局存档；seed 用十进制字符串保存，避免超过 JS 安全整数范围。 */
export function loadGameSave(storage) {
  if (!storage) return null;
  const value = readJson(storage, GAME_KEY);
  if (!value || value.version !== SAVE_VERSION) return null;
  const seed = typeof value.seed === 'number' ? String(value.seed) : value.seed;
  if (typeof seed !== 'string' || !/^[0-9]+$/.test(seed)) return null;
  if (!nonEmptyString(value.difficulty)) return null;
  if (typeof value.moves !== 'string' || !/^[UDLR]*$/.test(value.moves)) return null;
  if (value.moves.length > 1000000) return null;
  return {
    seed,
    difficulty: value.difficulty,
    moves: value.moves,
    savedAt: typeof value.savedAt === 'number' ? value.savedAt : 0,
  };
}

export function saveGameSave(storage, game) {
  if (!storage || !game || !nonEmptyString(game.difficulty) || typeof game.moves !== 'string') {
    return false;
  }
  const seed = typeof game.seed === 'number' ? String(game.seed) : game.seed;
  if (typeof seed !== 'string' || !/^[0-9]+$/.test(seed)) return false;
  if (!/^[UDLR]*$/.test(game.moves)) return false;
  return writeJson(storage, GAME_KEY, {
    version: SAVE_VERSION,
    seed,
    difficulty: game.difficulty,
    moves: game.moves,
    savedAt: Date.now(),
  });
}

export function clearGameSave(storage) {
  if (!storage) return false;
  try {
    storage.removeItem(GAME_KEY);
    return true;
  } catch (error) {
    return false;
  }
}

export function directionToSave(direction) {
  const value = DIRECTIONS[direction];
  return typeof value === 'string' ? value : '';
}

export function appendSavedMove(moves, direction) {
  const value = directionToSave(direction);
  return value ? moves + value : moves;
}

export function popSavedMove(moves) {
  return moves.length > 0 ? moves.slice(0, -1) : moves;
}
