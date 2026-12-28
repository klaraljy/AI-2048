// 创造端的纯规则引擎（不碰 DOM、不依赖标准端 C++ 引擎/AI）。
//
// 设计边界见 docs/ADR/ADR-003-creative-mode-and-editions.md：
//   - 标准端 4×4 仍由 C++ core 负责，AI 也仍只在标准端。
//   - 这里只实现玩法规则：3/4/5/6 棋盘、合并、生成、特殊块、目标/限制和有限搜索。
//   - 本文件不调用任何 TDL / Policy / Adversarial 走棋 AI；BFS 求解器在 creative-solver.js，
//     只给关卡编辑器/星级做“校验参考”。
//
// 兼容性提醒：Android 9/11 的旧 WebView 不支持可选链、空值合并、replaceChildren 等，
// 本项目仍要求 ES2017 写法；本文件避免这些语法。

export const CREATIVE_SAVE_VERSION = 1;
export const CREATIVE_CONFIG_VERSION = 1;
export const BOARD_SIZES = [3, 4, 5, 6];
export const EQUAL_SPAWN_VALUES = [2, 4, 8, 16];
export const FIB_SPAWN_VALUES = [1, 2, 3, 5];
export const DEFAULT_WEIGHTS = [90, 10, 0, 0];
export const GOAL_VALUES = [16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 8192];
export const MAX_HISTORY = 24;
export const WILD_CHANCE = 0.16;
export const ICE_CHANCE = 0.18;

export const FIB_SEQUENCE = [
  1, 2, 3, 5, 8, 13, 21, 34, 55, 89, 144, 233, 377, 610, 987, 1597, 2584, 4181, 6765,
  10946,
];

export const MODE_IDS = [
  'classic',
  'daily',
  'walls',
  'fibonacci',
  'double',
  'rotate',
  'limit',
  'wild',
  'ice',
  'editor',
];

export const MODE_LABELS = {
  classic: '经典 2048',
  daily: '每日挑战',
  walls: '障碍迷宫',
  fibonacci: '斐波那契 2584',
  double: '双倍生成',
  rotate: '旋转棋盘',
  limit: '限步挑战',
  wild: '万能数字',
  ice: '冰冻方块',
  editor: '自制关卡',
};

export const MODE_NOTES = {
  classic: '相同数字合并，每步生成一块。',
  daily: '本地日期决定种子；同一天重开是同一挑战。',
  walls: '石块阻断移动与生成，路线被分成多个区段。',
  fibonacci: '相邻斐波那契数合并：1+1=2、1+2=3、2+3=5……',
  double: '每次有效移动后生成两块。',
  rotate: '每次有效移动后，棋盘顺时针旋转 90°。',
  limit: '在限定步数内合成目标；只统计有效移动。',
  wild: '新块有概率变成紫色万能块，可与任意数字合并。',
  ice: '部分新块冻结一回合，阻挡移动；下一次有效移动后解冻。',
  editor: '布置数字、石块、目标和步数，再开始挑战。',
};

export const SPAWN_PRESETS = [
  { id: 'classic', label: '经典 90/10', weights: [90, 10, 0, 0] },
  { id: 'advanced', label: '进阶 75/20/5', weights: [75, 20, 5, 0] },
  { id: 'high', label: '高数字 55/25/15/5', weights: [55, 25, 15, 5] },
  { id: 'chaos', label: '混沌 60/25/15', weights: [60, 25, 15, 0] },
  { id: 'extreme', label: '极限 40/30/20/10', weights: [40, 30, 20, 10] },
  { id: 'balanced', label: '均衡 1:1:1:1', weights: [25, 25, 25, 25] },
];

const GOAL_TYPES = ['tile', 'score', 'merges', 'survival', 'none'];
const DIRECTIONS = {
  left: 0,
  right: 1,
  up: 2,
  down: 3,
};

function isFiniteNumber(value) {
  return typeof value === 'number' && Number.isFinite(value);
}

function isPositiveInteger(value) {
  return isFiniteNumber(value) && Number.isInteger(value) && value > 0;
}

function isNonNegativeInteger(value) {
  return isFiniteNumber(value) && Number.isInteger(value) && value >= 0;
}

function isNullOrPositiveInteger(value) {
  return value === null || isPositiveInteger(value);
}

function isNullOrPositiveNumber(value) {
  return value === null || (isFiniteNumber(value) && value > 0);
}

export function localDayKey(date) {
  const value = date || new Date();
  const year = value.getFullYear();
  const month = String(value.getMonth() + 1).padStart(2, '0');
  const day = String(value.getDate()).padStart(2, '0');
  return String(year) + month + day;
}

export function generateSeed() {
  if (typeof crypto !== 'undefined' && typeof crypto.getRandomValues === 'function') {
    const buffer = new Uint32Array(1);
    crypto.getRandomValues(buffer);
    return buffer[0] >>> 0;
  }
  return Math.floor(Math.random() * 4294967296) >>> 0;
}

export function seedToUint32(value) {
  if (typeof value === 'number' && Number.isFinite(value)) {
    return Math.floor(Math.abs(value)) >>> 0;
  }
  if (typeof value === 'string' && /^[0-9]+$/.test(value)) {
    let result = 0;
    for (let index = 0; index < value.length; index += 1) {
      result = (Math.imul(result, 10) + (value.charCodeAt(index) - 48)) >>> 0;
    }
    return result;
  }
  return null;
}

export function wallsFor(size) {
  if (size === 3) return [4];
  if (size === 4) return [5, 10];
  if (size === 5) return [6, 12, 18];
  if (size === 6) return [7, 14, 21, 28];
  return [];
}

export function spawnValues(config) {
  return config.merge === 'fibonacci' ? FIB_SPAWN_VALUES : EQUAL_SPAWN_VALUES;
}

export class Rng {
  constructor(seed) {
    this.state = (Number(seed) || 0) >>> 0;
  }

  next() {
    this.state = (this.state + 0x6d2b79f5) >>> 0;
    let value = this.state;
    value = Math.imul(value ^ (value >>> 15), value | 1);
    value ^= value + Math.imul(value ^ (value >>> 7), value | 61);
    return ((value ^ (value >>> 14)) >>> 0) / 4294967296;
  }

  int(max) {
    if (!(max > 0)) return 0;
    return Math.floor(this.next() * max);
  }

  getState() {
    return this.state >>> 0;
  }

  setState(value) {
    this.state = (Number(value) || 0) >>> 0;
  }
}

export function validateConfig(config) {
  const errors = [];
  if (!config || typeof config !== 'object') {
    return ['config must be an object'];
  }
  if (config.version !== CREATIVE_CONFIG_VERSION) {
    errors.push('config.version must be 1');
  }
  if (MODE_IDS.indexOf(config.mode) === -1) {
    errors.push('unknown mode');
  }
  if (BOARD_SIZES.indexOf(config.size) === -1) {
    errors.push('size must be 3, 4, 5, or 6');
  }
  if (config.merge !== 'equal' && config.merge !== 'fibonacci') {
    errors.push('merge must be equal or fibonacci');
  }
  if (typeof config.name !== 'string') {
    errors.push('name must be a string');
  }
  if (!config.goal || typeof config.goal !== 'object') {
    errors.push('goal is required');
  } else {
    if (GOAL_TYPES.indexOf(config.goal.type) === -1) {
      errors.push('unknown goal type');
    }
    if (
      config.goal.type === 'none'
        ? !isFiniteNumber(config.goal.target) || config.goal.target < 0
        : !isFiniteNumber(config.goal.target) || !(config.goal.target > 0)
    ) {
      errors.push('goal target is invalid');
    }
  }
  if (!config.spawn || typeof config.spawn !== 'object') {
    errors.push('spawn is required');
  } else {
    if (config.spawn.mode !== 'weighted' && config.spawn.mode !== 'bag') {
      errors.push('spawn mode must be weighted or bag');
    }
    if (!isNullOrPositiveInteger(config.spawn.preview) || (config.spawn.preview !== 1 && config.spawn.preview !== 3)) {
      errors.push('spawn preview must be 1 or 3');
    }
    if (typeof config.spawn.enabled !== 'boolean') {
      errors.push('spawn.enabled must be a boolean');
    }
    if (!Array.isArray(config.spawn.weights) || config.spawn.weights.length !== 4) {
      errors.push('spawn.weights must have 4 entries');
    } else {
      let total = 0;
      for (const weight of config.spawn.weights) {
        if (!isFiniteNumber(weight) || weight < 0) {
          errors.push('spawn weights must be finite non-negative numbers');
          break;
        }
        total += weight;
      }
      if (!(total > 0)) errors.push('spawn weights must not all be zero');
    }
  }
  if (!config.modifiers || typeof config.modifiers !== 'object') {
    errors.push('modifiers are required');
  } else {
    for (const key of ['doubleSpawn', 'rotate', 'wild', 'ice']) {
      if (typeof config.modifiers[key] !== 'boolean') {
        errors.push('modifiers.' + key + ' must be a boolean');
      }
    }
  }
  if (!config.limits || typeof config.limits !== 'object') {
    errors.push('limits are required');
  } else {
    if (!isNullOrPositiveInteger(config.limits.moves)) {
      errors.push('limits.moves must be null or a positive integer');
    }
    if (!isNullOrPositiveNumber(config.limits.seconds)) {
      errors.push('limits.seconds must be null or a positive number');
    }
  }
  if (!Array.isArray(config.walls)) {
    errors.push('walls must be an array');
  } else {
    const cellCount = BOARD_SIZES.indexOf(config.size) === -1 ? 0 : config.size * config.size;
    const seen = new Set();
    for (const wall of config.walls) {
      if (!Number.isInteger(wall) || wall < 0 || wall >= cellCount || seen.has(wall)) {
        errors.push('walls contains an invalid or duplicate cell');
        break;
      }
      seen.add(wall);
    }
  }
  return errors;
}

export function normalizeConfig(config) {
  const errors = validateConfig(config);
  if (errors.length > 0) {
    throw new Error('invalid creative config: ' + errors.join('; '));
  }
  return {
    version: CREATIVE_CONFIG_VERSION,
    mode: config.mode,
    name: config.name || '',
    size: config.size,
    merge: config.merge,
    goal: {
      type: config.goal.type,
      target: config.goal.target,
    },
    spawn: {
      mode: config.spawn.mode,
      weights: config.spawn.weights.slice(),
      preview: config.spawn.preview,
      enabled: config.spawn.enabled,
    },
    modifiers: {
      doubleSpawn: config.modifiers.doubleSpawn,
      rotate: config.modifiers.rotate,
      wild: config.modifiers.wild,
      ice: config.modifiers.ice,
    },
    limits: {
      moves: config.limits.moves,
      seconds: config.limits.seconds,
    },
    walls: config.walls.slice().sort((a, b) => a - b),
  };
}

export function createConfig(modeId, overrides) {
  const mode = MODE_IDS.indexOf(modeId) === -1 ? 'classic' : modeId;
  const options = overrides || {};
  const requestedSize = options.size === undefined ? 4 : Number(options.size);
  const size = BOARD_SIZES.indexOf(requestedSize) === -1 ? 4 : requestedSize;
  const defaults = {
    version: CREATIVE_CONFIG_VERSION,
    mode,
    name: typeof options.name === 'string' ? options.name : '',
    size,
    merge: 'equal',
    goal: {
      type: 'tile',
      target: size === 3 ? 512 : 2048,
    },
    spawn: {
      mode: 'weighted',
      weights: DEFAULT_WEIGHTS.slice(),
      preview: 3,
      enabled: true,
    },
    modifiers: {
      doubleSpawn: false,
      rotate: false,
      wild: false,
      ice: false,
    },
    limits: {
      moves: null,
      seconds: null,
    },
    walls: [],
  };
  if (mode === 'fibonacci') {
    defaults.merge = 'fibonacci';
    defaults.goal.target = 2584;
  } else if (mode === 'walls') {
    defaults.walls = wallsFor(size);
  } else if (mode === 'double') {
    defaults.modifiers.doubleSpawn = true;
  } else if (mode === 'rotate') {
    defaults.modifiers.rotate = true;
  } else if (mode === 'limit') {
    defaults.limits.moves = 120;
  } else if (mode === 'wild') {
    defaults.modifiers.wild = true;
  } else if (mode === 'ice') {
    defaults.modifiers.ice = true;
  } else if (mode === 'editor') {
    defaults.spawn.enabled = false;
    defaults.limits.moves = 120;
  }

  if (mode === 'daily') {
    defaults.size = 4;
    defaults.merge = 'equal';
    defaults.goal = { type: 'tile', target: 2048 };
    defaults.spawn = { mode: 'weighted', weights: DEFAULT_WEIGHTS.slice(), preview: 3, enabled: true };
    defaults.modifiers = { doubleSpawn: false, rotate: false, wild: false, ice: false };
    defaults.limits = { moves: null, seconds: null };
    defaults.walls = [];
    return normalizeConfig(defaults);
  }

  if (options.merge === 'equal' || options.merge === 'fibonacci') {
    defaults.merge = options.merge;
  }
  if (mode === 'editor') defaults.merge = 'equal';
  if (mode === 'fibonacci') defaults.merge = 'fibonacci';
  defaults.size = size;
  if (options.size !== undefined) {
    const nextSize = Number(options.size);
    if (BOARD_SIZES.indexOf(nextSize) === -1) {
      throw new Error('invalid board size');
    }
    defaults.size = nextSize;
    if (mode === 'walls' && options.walls === undefined) {
      defaults.walls = wallsFor(nextSize);
    }
  }
  if (options.goal) {
    if (options.goal.type !== undefined) defaults.goal.type = options.goal.type;
    if (options.goal.target !== undefined) defaults.goal.target = Number(options.goal.target);
  }
  if (options.spawn) {
    if (options.spawn.mode === 'weighted' || options.spawn.mode === 'bag') {
      defaults.spawn.mode = options.spawn.mode;
    }
    if (Array.isArray(options.spawn.weights)) {
      defaults.spawn.weights = options.spawn.weights.map(Number);
    }
    if (options.spawn.preview !== undefined) defaults.spawn.preview = Number(options.spawn.preview);
    if (options.spawn.enabled !== undefined) defaults.spawn.enabled = options.spawn.enabled !== false;
  }
  if (options.modifiers) {
    for (const key of ['doubleSpawn', 'rotate', 'wild', 'ice']) {
      if (options.modifiers[key] !== undefined) {
        defaults.modifiers[key] = options.modifiers[key] === true;
      }
    }
  }
  if (options.limits) {
    if (options.limits.moves !== undefined) defaults.limits.moves = options.limits.moves;
    if (options.limits.seconds !== undefined) defaults.limits.seconds = options.limits.seconds;
  }
  if (Array.isArray(options.walls)) {
    defaults.walls = options.walls.slice();
  }
  if (mode === 'editor') {
    defaults.merge = 'equal';
    defaults.spawn.enabled = false;
  }
  return normalizeConfig(defaults);
}

export function cloneTile(tile) {
  if (tile === null || tile === undefined) return null;
  if (tile === '#') return '#';
  return {
    value: tile.value,
    id: tile.id,
    wild: tile.wild === true,
    frozen: tile.frozen === true,
  };
}

export function cloneCells(cells) {
  return cells.map((tile) => cloneTile(tile));
}

export function tileCount(cells) {
  let count = 0;
  for (const tile of cells) {
    if (tile && tile !== '#') count += 1;
  }
  return count;
}

export function maxTileValue(cells) {
  let best = 0;
  for (const tile of cells) {
    if (tile && tile !== '#') best = Math.max(best, tile.value);
  }
  return best;
}

function parseDirection(direction) {
  if (typeof direction === 'number') {
    return Number.isInteger(direction) && direction >= 0 && direction <= 3 ? direction : null;
  }
  if (typeof direction === 'string' && DIRECTIONS[direction] !== undefined) {
    return DIRECTIONS[direction];
  }
  return null;
}

export function lineIndex(direction, line, position, size) {
  if (direction === 0) return line * size + position;
  if (direction === 1) return line * size + size - 1 - position;
  if (direction === 2) return position * size + line;
  return (size - 1 - position) * size + line;
}

export function rotateIndex(index, size) {
  const row = Math.floor(index / size);
  const column = index % size;
  return column * size + size - 1 - row;
}

export function rotateCells(cells, size) {
  const rotated = new Array(size * size);
  for (let row = 0; row < size; row += 1) {
    for (let column = 0; column < size; column += 1) {
      rotated[column * size + size - 1 - row] = cells[row * size + column];
    }
  }
  return rotated;
}

export function isMergeable(first, second, config) {
  if (config.modifiers.wild && (first.wild || second.wild)) return true;
  if (config.merge === 'fibonacci') {
    const firstIndex = FIB_SEQUENCE.indexOf(first.value);
    const secondIndex = FIB_SEQUENCE.indexOf(second.value);
    return firstIndex >= 0 && secondIndex >= 0 && Math.abs(firstIndex - secondIndex) === 1;
  }
  return first.value === second.value;
}

export function mergedValue(first, second) {
  if (first.wild || second.wild) {
    if (first.wild && second.wild) return 4;
    return (first.wild ? second.value : first.value) * 2;
  }
  return first.value + second.value;
}

export function slideBoard(source, size, direction, config) {
  const output = source.map((tile) => (tile === '#' || (tile && tile.frozen) ? tile : null));
  let gained = 0;
  let mergeCount = 0;
  const joined = [];
  const ghosts = [];

  for (let line = 0; line < size; line += 1) {
    let segment = [];
    const flush = () => {
      const items = [];
      for (const index of segment) {
        const tile = source[index];
        if (tile && tile !== '#') items.push({ index, tile });
      }
      const placed = [];
      for (let position = 0; position < items.length; position += 1) {
        const current = items[position];
        if (
          position + 1 < items.length &&
          isMergeable(current.tile, items[position + 1].tile, config)
        ) {
          const next = items[position + 1];
          position += 1;
          const value = mergedValue(current.tile, next.tile);
          placed.push({
            tile: { value, id: current.tile.id, wild: false, frozen: false },
          });
          ghosts.push({ id: next.tile.id, to: segment[placed.length - 1] });
          joined.push(current.tile.id);
          gained += value;
          mergeCount += 1;
        } else {
          placed.push({ tile: current.tile });
        }
      }
      for (let position = 0; position < placed.length; position += 1) {
        output[segment[position]] = placed[position].tile;
      }
      segment = [];
    };
    for (let position = 0; position < size; position += 1) {
      const index = lineIndex(direction, line, position, size);
      const tile = source[index];
      if (tile === '#' || (tile && tile.frozen)) {
        flush();
        output[index] = tile;
      } else {
        segment.push(index);
      }
    }
    flush();
  }

  let changed = false;
  for (let index = 0; index < source.length; index += 1) {
    if (output[index] !== source[index]) {
      changed = true;
      break;
    }
  }
  return {
    cells: output,
    gained,
    merges: mergeCount,
    joined,
    ghosts,
    changed,
  };
}

function validateCells(rawCells, size, strict) {
  const cellCount = size * size;
  if (!Array.isArray(rawCells) || rawCells.length !== cellCount) {
    throw new Error('cells length does not match board size');
  }
  const cells = [];
  for (const raw of rawCells) {
    if (raw === null) {
      cells.push(null);
    } else if (raw === '#') {
      cells.push('#');
    } else if (
      raw &&
      typeof raw === 'object' &&
      isPositiveInteger(raw.value) &&
      Number.isInteger(raw.id) &&
      raw.id >= 0
    ) {
      cells.push({
        value: raw.value,
        id: raw.id,
        wild: raw.wild === true,
        frozen: raw.frozen === true,
      });
    } else if (strict) {
      throw new Error('invalid tile in cells');
    } else {
      throw new Error('invalid tile in cells');
    }
  }
  return cells;
}

function cloneSpawnItem(item) {
  return { value: item.value, wild: item.wild === true };
}

function validateQueue(rawQueue, size) {
  if (!Array.isArray(rawQueue) || rawQueue.length !== 3) {
    throw new Error('queue must have 3 items');
  }
  return rawQueue.map((item) => {
    if (!item || typeof item !== 'object' || !isPositiveInteger(item.value)) {
      throw new Error('invalid queue item');
    }
    return { value: item.value, wild: item.wild === true };
  });
}

export function balancedBagCounts(weights, bagSize) {
  const total = weights.reduce((sum, value) => sum + value, 0);
  const size = bagSize || 100;
  if (!(total > 0)) throw new Error('spawn weights must not all be zero');
  const counts = weights.map((weight) => (weight > 0 ? 0 : 0));
  const positive = [];
  for (let index = 0; index < weights.length; index += 1) {
    if (weights[index] > 0) positive.push(index);
  }
  const exact = weights.map((weight) => (weight / total) * size);
  for (const index of positive) counts[index] = Math.floor(exact[index]);
  let remaining = size - counts.reduce((sum, value) => sum + value, 0);
  const byRemainder = positive.slice().sort((a, b) => {
    const diff = exact[b] - Math.floor(exact[b]) - (exact[a] - Math.floor(exact[a]));
    return diff === 0 ? a - b : diff;
  });
  let cursor = 0;
  while (remaining > 0) {
    counts[byRemainder[cursor % byRemainder.length]] += 1;
    remaining -= 1;
    cursor += 1;
  }
  for (const index of positive) {
    if (counts[index] > 0) continue;
    let donor = positive[0];
    for (const candidate of positive) {
      if (counts[candidate] > counts[donor]) donor = candidate;
    }
    counts[donor] -= 1;
    counts[index] += 1;
  }
  return counts;
}

function shuffleInPlace(values, rng) {
  for (let index = values.length - 1; index > 0; index -= 1) {
    const swapIndex = rng.int(index + 1);
    const temporary = values[index];
    values[index] = values[swapIndex];
    values[swapIndex] = temporary;
  }
}

export function buildBag(config, rng, bagSize) {
  const values = spawnValues(config);
  const counts = balancedBagCounts(config.spawn.weights, bagSize);
  const bag = [];
  for (let index = 0; index < counts.length; index += 1) {
    for (let count = 0; count < counts[index]; count += 1) bag.push(values[index]);
  }
  shuffleInPlace(bag, rng);
  return bag;
}

export class CreativeGame {
  constructor(config, seed, options) {
    const opts = options || {};
    this.config = normalizeConfig(config);
    this.seed = typeof seed === 'number' ? seed >>> 0 : generateSeed();
    this.dayKey = typeof opts.dayKey === 'string' ? opts.dayKey : '';
    this.rng = new Rng(this.seed);
    this.cells = [];
    this.score = 0;
    this.moves = 0;
    this.merges = 0;
    this.combo = 0;
    this.won = false;
    this.over = false;
    this.paused = false;
    this.nextId = 0;
    this.queue = [];
    this.bag = [];
    this.history = [];
    this.editing = this.config.mode === 'editor';
    this.activeCode = '';
    this.optimalMoves = 0;
    this.elapsedMs = 0;
    if (!opts.skipInitialize) this.initialize();
  }

  static newGame(config, options) {
    const opts = options || {};
    const seed = opts.seed === undefined ? generateSeed() : seedToUint32(opts.seed);
    if (seed === null) throw new Error('seed must be an unsigned integer');
    return new CreativeGame(config, seed, { dayKey: opts.dayKey || '' });
  }

  static fromSave(saved) {
    if (!saved || typeof saved !== 'object' || saved.version !== CREATIVE_SAVE_VERSION) {
      throw new Error('unsupported creative save version');
    }
    const config = normalizeConfig(saved.config);
    const seed = seedToUint32(saved.seed);
    if (seed === null) throw new Error('invalid save seed');
    const game = new CreativeGame(config, seed, {
      dayKey: typeof saved.dayKey === 'string' ? saved.dayKey : '',
      skipInitialize: true,
    });
    game.cells = validateCells(saved.cells, config.size, true);
    if (!isFiniteNumber(saved.score) || saved.score < 0) {
      throw new Error('invalid save score');
    }
    if (!isNonNegativeInteger(saved.moves)) {
      throw new Error('invalid save moves');
    }
    if (!isNonNegativeInteger(saved.merges)) {
      throw new Error('invalid save merges');
    }
    for (const key of ['won', 'over', 'paused', 'editing']) {
      if (typeof saved[key] !== 'boolean') throw new Error('invalid save flag: ' + key);
    }
    if (!isNonNegativeInteger(saved.nextId)) {
      throw new Error('invalid save nextId');
    }
    game.score = saved.score;
    game.moves = saved.moves;
    game.merges = saved.merges;
    game.combo = isFiniteNumber(saved.combo) && saved.combo >= 0 ? saved.combo : 0;
    game.won = saved.won;
    game.over = saved.over;
    game.paused = saved.paused;
    game.editing = saved.editing;
    game.nextId = saved.nextId;
    game.queue = validateQueue(saved.queue, config.size);
    if (!Array.isArray(saved.bag)) throw new Error('invalid save bag');
    game.bag = saved.bag.slice();
    if (!Number.isInteger(saved.rngState) || saved.rngState < 0) {
      throw new Error('invalid save RNG state');
    }
    game.rng.setState(saved.rngState);
    game.activeCode = typeof saved.activeCode === 'string' ? saved.activeCode : '';
    game.optimalMoves = isNonNegativeInteger(saved.optimalMoves) ? saved.optimalMoves : 0;
    game.elapsedMs = isFiniteNumber(saved.elapsedMs) && saved.elapsedMs >= 0 ? saved.elapsedMs : 0;
    game.history = [];
    if (Array.isArray(saved.history)) {
      for (const rawSnapshot of saved.history.slice(-MAX_HISTORY)) {
        const snapshot = CreativeGame._sanitizeSnapshot(rawSnapshot, config.size);
        if (snapshot) game.history.push(snapshot);
      }
    }
    return game;
  }

  static _sanitizeSnapshot(raw, size) {
    if (!raw || typeof raw !== 'object') return null;
    let cells;
    let queue;
    try {
      cells = validateCells(raw.cells, size, true);
      queue = validateQueue(raw.queue, size);
    } catch (error) {
      return null;
    }
    if (
      !isFiniteNumber(raw.score) ||
      raw.score < 0 ||
      !isNonNegativeInteger(raw.moves) ||
      !isNonNegativeInteger(raw.merges) ||
      !isNonNegativeInteger(raw.nextId) ||
      !Number.isInteger(raw.rngState) ||
      raw.rngState < 0 ||
      !Array.isArray(raw.bag) ||
      typeof raw.won !== 'boolean' ||
      typeof raw.over !== 'boolean' ||
      typeof raw.paused !== 'boolean'
    ) {
      return null;
    }
    return {
      cells,
      score: raw.score,
      moves: raw.moves,
      merges: raw.merges,
      combo: isFiniteNumber(raw.combo) && raw.combo >= 0 ? raw.combo : 0,
      won: raw.won,
      over: raw.over,
      paused: raw.paused,
      nextId: raw.nextId,
      queue,
      bag: raw.bag.slice(),
      rngState: raw.rngState,
    };
  }

  initialize() {
    const size = this.config.size;
    this.cells = new Array(size * size).fill(null);
    for (const wall of this.config.walls) this.cells[wall] = '#';
    this.bag = this.config.spawn.mode === 'bag' ? buildBag(this.config, this.rng) : [];
    this.queue = [];
    if (this.config.mode !== 'editor') {
      for (let index = 0; index < 2; index += 1) {
        this.spawnTile(this.drawRaw(), false);
      }
    }
    for (let index = 0; index < 3; index += 1) this.queue.push(this.drawRaw());
  }

  ensureBag() {
    if (this.bag.length === 0) this.bag = buildBag(this.config, this.rng);
  }

  drawRaw() {
    const values = spawnValues(this.config);
    let value;
    if (this.config.spawn.mode === 'bag') {
      this.ensureBag();
      value = this.bag.pop();
    } else {
      const weights = this.config.spawn.weights;
      const total = weights.reduce((sum, weight) => sum + weight, 0);
      let threshold = this.rng.next() * total;
      value = values[0];
      for (let index = 0; index < weights.length; index += 1) {
        threshold -= weights[index];
        if (threshold < 0) {
          value = values[index];
          break;
        }
      }
    }
    const wild = this.config.modifiers.wild && this.rng.next() < WILD_CHANCE;
    return { value: wild ? 2 : value, wild };
  }

  spawnTile(item, freeze) {
    const empties = [];
    for (let index = 0; index < this.cells.length; index += 1) {
      if (this.cells[index] === null) empties.push(index);
    }
    if (empties.length === 0) return null;
    const index = empties[this.rng.int(empties.length)];
    const tile = {
      value: item.value,
      id: ++this.nextId,
      wild: item.wild === true,
      frozen: false,
    };
    if (freeze && this.config.modifiers.ice && this.rng.next() < ICE_CHANCE) {
      tile.frozen = true;
    }
    this.cells[index] = tile;
    return { index, tileId: tile.id };
  }

  spawnNext(freeze) {
    const item = this.queue.length > 0 ? this.queue.shift() : this.drawRaw();
    const spawned = this.spawnTile(item, freeze);
    this.queue.push(this.drawRaw());
    return spawned;
  }

  hasFrozenTile() {
    for (const tile of this.cells) {
      if (tile && tile !== '#' && tile.frozen) return true;
    }
    return false;
  }

  thawFrozen() {
    for (let index = 0; index < this.cells.length; index += 1) {
      const tile = this.cells[index];
      if (tile && tile !== '#' && tile.frozen) {
        this.cells[index] = {
          value: tile.value,
          id: tile.id,
          wild: tile.wild,
          frozen: false,
        };
      }
    }
  }

  hasLegalMoves() {
    if (this.editing) return false;
    for (let direction = 0; direction < 4; direction += 1) {
      if (slideBoard(this.cells, this.config.size, direction, this.config).changed) {
        return true;
      }
    }
    return false;
  }

  _snapshot() {
    return {
      cells: cloneCells(this.cells),
      score: this.score,
      moves: this.moves,
      merges: this.merges,
      combo: this.combo,
      won: this.won,
      over: this.over,
      paused: this.paused,
      nextId: this.nextId,
      queue: this.queue.map(cloneSpawnItem),
      bag: this.bag.slice(),
      rngState: this.rng.getState(),
    };
  }

  _pushHistory() {
    this.history.push(this._snapshot());
    if (this.history.length > MAX_HISTORY) this.history.shift();
  }

  getMaxTile() {
    return maxTileValue(this.cells);
  }

  getTileCount() {
    return tileCount(this.cells);
  }

  checkEnd() {
    const goal = this.config.goal;
    if (!this.won) {
      let achieved = false;
      if (goal.type === 'tile') achieved = this.getMaxTile() >= goal.target;
      else if (goal.type === 'score') achieved = this.score >= goal.target;
      else if (goal.type === 'merges') achieved = this.merges >= goal.target;
      else if (goal.type === 'survival') achieved = this.moves >= goal.target;
      if (achieved) {
        this.won = true;
        this.paused = true;
        return { status: 'won', thawed: false };
      }
    }
    if (this.config.limits.moves !== null && this.moves >= this.config.limits.moves) {
      this.over = true;
      return { status: 'moves', thawed: false };
    }
    if (
      this.config.limits.seconds !== null &&
      this.elapsedMs >= this.config.limits.seconds * 1000
    ) {
      this.over = true;
      return { status: 'time', thawed: false };
    }
    if (!this.hasLegalMoves()) {
      if (this.hasFrozenTile()) {
        this.thawFrozen();
        if (this.hasLegalMoves()) {
          return { status: 'thawed', thawed: true };
        }
      }
      this.over = true;
      return { status: 'over', thawed: false };
    }
    return { status: 'continue', thawed: false };
  }

  applyMove(direction) {
    const parsed = parseDirection(direction);
    if (
      parsed === null ||
      this.over ||
      this.paused ||
      this.editing ||
      this.config.mode === 'editor' && this.editing
    ) {
      return {
        moved: false,
        gained: 0,
        merges: 0,
        ghosts: [],
        joined: [],
        born: [],
        status: 'blocked',
        thawed: false,
      };
    }
    const slide = slideBoard(this.cells, this.config.size, parsed, this.config);
    if (!slide.changed) {
      return {
        moved: false,
        gained: 0,
        merges: 0,
        ghosts: [],
        joined: [],
        born: [],
        status: 'continue',
        thawed: false,
      };
    }
    this._pushHistory();
    let nextCells = slide.cells;
    let ghosts = slide.ghosts;
    if (this.config.modifiers.rotate) {
      nextCells = rotateCells(nextCells, this.config.size);
      ghosts = ghosts.map((ghost) => ({
        id: ghost.id,
        to: rotateIndex(ghost.to, this.config.size),
      }));
    }
    this.cells = nextCells;
    if (slide.merges > 0) this.combo += 1;
    else this.combo = 0;
    const bonus = Math.max(0, this.combo - 1) * 20;
    this.score += slide.gained + bonus;
    this.moves += 1;
    this.merges += slide.merges;
    this.thawFrozen();

    const born = [];
    if (this.config.spawn.enabled) {
      const count = this.config.modifiers.doubleSpawn ? 2 : 1;
      for (let index = 0; index < count; index += 1) {
        const spawned = this.spawnNext(true);
        if (spawned) born.push(spawned);
      }
    }
    const ending = this.checkEnd();
    return {
      moved: true,
      gained: slide.gained + bonus,
      merges: slide.merges,
      ghosts,
      joined: slide.joined,
      born,
      status: ending.status,
      thawed: ending.thawed,
    };
  }

  continueGame() {
    if (!this.won || this.over) return false;
    this.paused = false;
    return true;
  }

  setGoalTarget(target) {
    if (!(Number.isFinite(target) && target > 0)) return false;
    this.config = normalizeConfig({
      ...this.config,
      goal: { ...this.config.goal, target: Number(target) },
    });
    this.won = false;
    this.paused = false;
    if (this.editing) {
      this.activeCode = '';
      this.optimalMoves = 0;
    }
    return true;
  }

  undo() {
    if (this.history.length === 0) return false;
    const snapshot = this.history.pop();
    this.cells = cloneCells(snapshot.cells);
    this.score = snapshot.score;
    this.moves = snapshot.moves;
    this.merges = snapshot.merges;
    this.combo = snapshot.combo;
    this.won = snapshot.won;
    this.over = snapshot.over;
    this.paused = snapshot.paused;
    this.nextId = snapshot.nextId;
    this.queue = snapshot.queue.map(cloneSpawnItem);
    this.bag = snapshot.bag.slice();
    this.rng.setState(snapshot.rngState);
    return true;
  }

  setSpawnWeights(weights) {
    const next = normalizeConfig({
      ...this.config,
      spawn: { ...this.config.spawn, weights: weights.map(Number) },
    });
    this.config = next;
    this.bag = this.config.spawn.mode === 'bag' ? [] : [];
    this.queue = [];
    for (let index = 0; index < 3; index += 1) this.queue.push(this.drawRaw());
  }

  setSpawnMode(mode) {
    if (mode !== 'weighted' && mode !== 'bag') return;
    this.config = normalizeConfig({
      ...this.config,
      spawn: { ...this.config.spawn, mode },
    });
    this.bag = [];
    this.queue = [];
    for (let index = 0; index < 3; index += 1) this.queue.push(this.drawRaw());
  }

  setPreviewCount(count) {
    if (count !== 1 && count !== 3) return;
    this.config = normalizeConfig({
      ...this.config,
      spawn: { ...this.config.spawn, preview: count },
    });
  }

  _editorGuard(index) {
    return (
      this.editing &&
      this.config.mode === 'editor' &&
      Number.isInteger(index) &&
      index >= 0 &&
      index < this.cells.length
    );
  }

  editorPlace(index, value) {
    if (!this._editorGuard(index)) return false;
    if ([2, 4, 8, 16].indexOf(value) === -1) return false;
    this.cells[index] = {
      value,
      id: ++this.nextId,
      wild: false,
      frozen: false,
    };
    this.activeCode = '';
    this.optimalMoves = 0;
    return true;
  }

  editorWall(index) {
    if (!this._editorGuard(index)) return false;
    this.cells[index] = '#';
    this.activeCode = '';
    this.optimalMoves = 0;
    return true;
  }

  editorErase(index) {
    if (!this._editorGuard(index)) return false;
    this.cells[index] = null;
    this.activeCode = '';
    this.optimalMoves = 0;
    return true;
  }

  startEditorChallenge(optimalMoves) {
    if (!this.editing || this.config.mode !== 'editor') return false;
    if (this.getTileCount() < 2) return false;
    this.editing = false;
    this.score = 0;
    this.moves = 0;
    this.merges = 0;
    this.combo = 0;
    this.won = false;
    this.over = false;
    this.paused = false;
    this.history = [];
    this.activeCode = this.levelCode();
    this.optimalMoves = isPositiveInteger(optimalMoves) ? optimalMoves : 0;
    return true;
  }

  stopEditorChallenge() {
    if (this.config.mode !== 'editor' || this.editing) return false;
    this.editing = true;
    this.activeCode = '';
    this.optimalMoves = 0;
    this.history = [];
    this.won = false;
    this.over = false;
    this.paused = false;
    this.score = 0;
    this.moves = 0;
    this.merges = 0;
    this.combo = 0;
    return true;
  }

  loadEditorLevel(level) {
    if (!level || !Array.isArray(level.cells)) return false;
    const config = createConfig('editor', {
      size: level.size,
      goal: { type: 'tile', target: level.goal },
      limits: { moves: level.limit },
    });
    const cells = applyLevelCode(level.cells);
    if (cells.length !== config.size * config.size) return false;
    let maxId = 0;
    for (const tile of cells) {
      if (tile && tile !== '#') maxId = Math.max(maxId, tile.id);
    }
    this.config = config;
    this.cells = cells;
    this.nextId = maxId;
    this.bag = [];
    this.score = 0;
    this.moves = 0;
    this.merges = 0;
    this.combo = 0;
    this.won = false;
    this.over = false;
    this.paused = false;
    this.editing = true;
    this.history = [];
    this.dayKey = '';
    this.activeCode = typeof level.code === 'string' ? level.code : this.levelCode();
    this.optimalMoves = isNonNegativeInteger(level.optimalMoves) ? level.optimalMoves : 0;
    this.elapsedMs = 0;
    return true;
  }

  levelCode() {
    if (this.config.mode !== 'editor') return '';
    const cells = this.cells
      .map((tile) => {
        if (tile === null) return '0';
        if (tile === '#') return 'x';
        return tile.value.toString(36);
      })
      .join('');
    const limit = this.config.limits.moves === null ? 0 : this.config.limits.moves;
    return (
      String(this.config.size) +
      '.' +
      this.config.goal.target.toString(36) +
      '.' +
      String(limit) +
      '.' +
      cells
    );
  }

  setEditorMoveLimit(moves) {
    if (!isPositiveInteger(moves) || moves > 99999) return false;
    this.config = normalizeConfig({
      ...this.config,
      limits: { ...this.config.limits, moves },
    });
    return true;
  }

  toSave() {
    return {
      version: CREATIVE_SAVE_VERSION,
      config: normalizeConfig(this.config),
      seed: this.seed,
      dayKey: this.dayKey,
      rngState: this.rng.getState(),
      cells: cloneCells(this.cells),
      score: this.score,
      moves: this.moves,
      merges: this.merges,
      combo: this.combo,
      won: this.won,
      over: this.over,
      paused: this.paused,
      nextId: this.nextId,
      queue: this.queue.map(cloneSpawnItem),
      bag: this.bag.slice(),
      history: this.history.map((snapshot) => ({
        cells: cloneCells(snapshot.cells),
        score: snapshot.score,
        moves: snapshot.moves,
        merges: snapshot.merges,
        combo: snapshot.combo,
        won: snapshot.won,
        over: snapshot.over,
        paused: snapshot.paused,
        nextId: snapshot.nextId,
        queue: snapshot.queue.map(cloneSpawnItem),
        bag: snapshot.bag.slice(),
        rngState: snapshot.rngState,
      })),
      editing: this.editing,
      activeCode: this.activeCode,
      optimalMoves: this.optimalMoves,
      elapsedMs: this.elapsedMs,
    };
  }
}

export function decodeLevelCode(code) {
  if (typeof code !== 'string') throw new Error('level code must be text');
  const trimmed = code.trim();
  if (trimmed.length === 0 || trimmed.length > 256) throw new Error('level code is empty or too long');
  const parts = trimmed.split('.');
  if (parts.length !== 4) throw new Error('level code must have four parts');
  const size = Number(parts[0]);
  if (BOARD_SIZES.indexOf(size) === -1) throw new Error('level board size is invalid');
  const goal = parseInt(parts[1], 36);
  if (!isPositiveInteger(goal)) throw new Error('level goal is invalid');
  const limit = Number(parts[2]);
  if (!isPositiveInteger(limit) || limit > 99999) throw new Error('level move limit is invalid');
  const rawCells = parts[3];
  if (rawCells.length !== size * size) throw new Error('level cell count is invalid');
  const cells = [];
  for (const character of rawCells) {
    if (character === '0') cells.push(null);
    else if (character === 'x') cells.push('#');
    else {
      const value = parseInt(character, 36);
      if (!isPositiveInteger(value) || [2, 4, 8, 16, 32].indexOf(value) === -1) {
        throw new Error('level tile value is invalid');
      }
      cells.push({ value, id: 0, wild: false, frozen: false });
    }
  }
  return { size, goal, limit, cells };
}

export function applyLevelCode(cells) {
  let nextId = 0;
  return cells.map((tile) => {
    if (tile === null || tile === '#') return tile;
    nextId += 1;
    return { value: tile.value, id: nextId, wild: false, frozen: false };
  });
}
