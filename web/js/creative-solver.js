// 创造端的关卡校验/求解工具。
//
// 这里只有固定棋盘、无随机生成的 BFS：
//   - 4×4 等值合并、可带石块、无万能/冰冻等特殊块；
//   - 只返回搜索预算内的最短路线，找不到不代表无解；
//   - 它不是走棋 AI，不参与标准端，也不会被自动演示调用。

import { slideBoard } from './creative-engine.js';

const SOLVER_MERGE_CONFIG = { merge: 'equal', modifiers: { wild: false } };

function boardToNumeric(cells) {
  return cells.map((tile) => {
    if (tile === '#') return -1;
    if (!tile) return 0;
    return tile.value;
  });
}

function numericToCells(values, size) {
  let nextId = 0;
  return values.map((value) => {
    if (value < 0) return '#';
    if (value === 0) return null;
    nextId += 1;
    return { value, id: nextId, wild: false, frozen: false };
  });
}

function maxNumeric(values) {
  let best = 0;
  for (const value of values) {
    if (value > best) best = value;
  }
  return best;
}

function numericKey(values) {
  return values.join(',');
}

function movedNumeric(values, direction, size) {
  const result = slideBoard(
    numericToCells(values, size),
    size,
    direction,
    SOLVER_MERGE_CONFIG
  );
  if (!result.changed) return null;
  return boardToNumeric(result.cells);
}

/**
 * BFS 最短解。返回方向串（'0'左 '1'右 '2'上 '3'下）或 null。
 * 预算内 null 只表示“未找到”，不是“无解”。
 */
export function solvePuzzle(cells, goal, options) {
  const opts = options || {};
  const size = opts.size || Math.round(Math.sqrt(cells.length));
  if (size !== 4 || cells.length !== 16) return null;
  const maxStates = opts.maxStates === undefined ? 9000 : opts.maxStates;
  const maxDepth = opts.maxDepth === undefined ? 12 : opts.maxDepth;
  const start = boardToNumeric(cells);
  if (maxNumeric(start) >= goal) return '';

  const queue = [start];
  const paths = [''];
  const seen = new Set([numericKey(start)]);
  let head = 0;
  while (head < queue.length && head < maxStates) {
    const current = queue[head];
    const path = paths[head];
    head += 1;
    if (path.length >= maxDepth) continue;
    for (let direction = 0; direction < 4; direction += 1) {
      const next = movedNumeric(current, direction, size);
      if (next === null) continue;
      const key = numericKey(next);
      if (seen.has(key)) continue;
      const nextPath = path + String(direction);
      if (maxNumeric(next) >= goal) return nextPath;
      seen.add(key);
      queue.push(next);
      paths.push(nextPath);
    }
  }
  return null;
}

export function pathGrade(cells, path, size) {
  const boardSize = size || Math.round(Math.sqrt(cells.length));
  let current = boardToNumeric(cells);
  let weight = 0;
  for (let index = 0; index < path.length; index += 1) {
    let choices = 0;
    for (let direction = 0; direction < 4; direction += 1) {
      if (movedNumeric(current, direction, boardSize) !== null) choices += 1;
    }
    weight += choices;
    const next = movedNumeric(current, Number(path[index]), boardSize);
    if (next === null) break;
    current = next;
  }
  return path.length + weight / (path.length || 1);
}

export function difficultyName(grade) {
  if (grade < 4) return '简单';
  if (grade < 5.5) return '普通';
  if (grade < 7) return '困难';
  return '专家';
}

export function starRating(moves, optimalMoves, moveLimit) {
  if (optimalMoves > 0) {
    if (moves <= optimalMoves) return 3;
    if (moves <= optimalMoves + 1) return 2;
    return 1;
  }
  if (moveLimit > 0) {
    if (moves <= moveLimit * 0.5) return 3;
    if (moves <= moveLimit * 0.75) return 2;
  }
  return 1;
}

function shuffle(list, random) {
  for (let index = list.length - 1; index > 0; index -= 1) {
    const swapIndex = Math.floor(random() * (index + 1));
    const temporary = list[index];
    list[index] = list[swapIndex];
    list[swapIndex] = temporary;
  }
}

/**
 * 生成一个 4×4、等值合并、无特殊块、BFS 已验证有解的谜题。
 * 只把找到最短解的候选作为成功结果；随机源由调用方给出，便于测试复现。
 */
export function generatePuzzle(goal, wantMoves, random) {
  if ([16, 32, 64].indexOf(goal) === -1) return null;
  const randomSource = typeof random === 'function' ? random : Math.random;
  const size = 4;
  const base = goal / 8;
  let best = null;
  let bestGap = Number.POSITIVE_INFINITY;

  for (let attempt = 0; attempt < 32; attempt += 1) {
    let tiles = new Array(8).fill(base);
    for (let split = 0; split < 3; split += 1) {
      const ids = [];
      for (let index = 0; index < tiles.length; index += 1) {
        if (tiles[index] > 2) ids.push(index);
      }
      if (ids.length > 0 && randomSource() < 0.72) {
        const chosen = ids[Math.floor(randomSource() * ids.length)];
        const value = tiles.splice(chosen, 1)[0];
        tiles.push(value / 2, value / 2);
      }
    }
    const positions = [];
    for (let index = 0; index < size * size; index += 1) positions.push(index);
    shuffle(positions, randomSource);
    const values = new Array(size * size).fill(0);
    for (let index = 0; index < tiles.length; index += 1) {
      values[positions[index]] = tiles[index];
    }
    const free = positions.slice(tiles.length);
    if (free.length === 0) continue;
    values[free[0]] = -1;
    const cells = numericToCells(values, size);
    const path = solvePuzzle(cells, goal, { size, maxStates: 4800, maxDepth: 11 });
    if (path === null || path.length < 2) continue;
    const grade = pathGrade(cells, path, size);
    const gap = wantMoves > 0 ? Math.abs(path.length - wantMoves) : 0;
    if (
      best === null ||
      gap < bestGap ||
      (wantMoves === 0 && path.length > best.path.length)
    ) {
      best = { cells, path, grade };
      bestGap = gap;
    }
    if (wantMoves > 0 && path.length === wantMoves) break;
    if (wantMoves === 0 && path.length >= 6) break;
  }
  if (best === null) return null;
  return {
    cells: best.cells,
    path: best.path,
    grade: best.grade,
    difficulty: difficultyName(best.grade),
    moveLimit: best.path.length <= 6 ? 8 : best.path.length <= 8 ? 10 : 14,
    size,
  };
}

export { boardToNumeric, numericToCells };
