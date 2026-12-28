// 创造端独立存储：设置/对局/关卡/最佳成绩的版本化与隔离。

import { CreativeGame, createConfig } from '../web/js/creative-engine.js';
import {
  ACHIEVEMENTS,
  CREATIVE_GAME_KEY,
  CREATIVE_LEVELS_KEY,
  CREATIVE_RECIPES_KEY,
  CREATIVE_RECORDS_KEY,
  CREATIVE_SETTINGS_KEY,
  clearCreativeData,
  clearCreativeRecords,
  clearCreativeSave,
  createRecordKey,
  defaultCreativeSettings,
  getBestScore,
  loadCreativeCollection,
  loadCreativeRecipes,
  loadCreativeRecords,
  loadCreativeSave,
  loadCreativeSettings,
  noteBestScore,
  saveCreativeCollection,
  saveCreativeRecipes,
  saveCreativeRecords,
  saveCreativeSave,
  saveCreativeSettings,
  syncCreativeRun,
} from '../web/js/creative-storage.js';

let failures = 0;
function check(label, condition, detail = '') {
  if (condition) {
    console.log(`  ✓ ${label}`);
  } else {
    failures += 1;
    console.error(`  ✗ ${label}${detail ? `  —— ${detail}` : ''}`);
  }
}

class MemoryStorage {
  constructor() {
    this.data = new Map();
  }
  getItem(key) {
    return this.data.has(key) ? this.data.get(key) : null;
  }
  setItem(key, value) {
    this.data.set(key, String(value));
  }
  removeItem(key) {
    this.data.delete(key);
  }
}

console.log('creative storage 测试：');
const storage = new MemoryStorage();
const defaults = loadCreativeSettings(storage);
check(
  '默认设置：经典/4×4/2048/独立随机/三块预告',
    defaults.mode === 'classic' &&
    defaults.size === 4 &&
    defaults.goal === 2048 &&
    defaults.goalType === 'tile' &&
    defaults.spawnMode === 'weighted' &&
    defaults.preview === 3 &&
    defaults.moveLimit === 120 &&
    defaults.timeLimit === 120
);
const settings = defaultCreativeSettings();
settings.mode = 'fibonacci';
settings.size = 5;
settings.goal = 2584;
settings.equalWeights = [55, 25, 15, 5];
settings.fibWeights = [70, 20, 10, 0];
settings.spawnMode = 'bag';
settings.preview = 1;
settings.moveLimit = 80;
settings.timeLimit = 60;
settings.goalType = 'score';
settings.editTool = 'wall';
settings.genDiff = '5';
check('设置可保存', saveCreativeSettings(storage, settings));
const loadedSettings = loadCreativeSettings(storage);
check(
  '设置可恢复全部字段',
  loadedSettings.mode === 'fibonacci' &&
    loadedSettings.size === 5 &&
    loadedSettings.goal === 2584 &&
    loadedSettings.goalType === 'score' &&
    loadedSettings.equalWeights.join(',') === '55,25,15,5' &&
    loadedSettings.fibWeights.join(',') === '70,20,10,0' &&
    loadedSettings.spawnMode === 'bag' &&
    loadedSettings.preview === 1 &&
    loadedSettings.moveLimit === 80 &&
    loadedSettings.timeLimit === 60 &&
    loadedSettings.editTool === 'wall' &&
    loadedSettings.genDiff === '5'
);
storage.setItem(CREATIVE_SETTINGS_KEY, '{"version":1,"mode":"bad","size":9}');
check('坏设置回退默认', loadCreativeSettings(storage).mode === 'classic' && loadCreativeSettings(storage).size === 4);
storage.setItem(CREATIVE_SETTINGS_KEY, '{"version":1,"mode":"classic","equalWeights":[0,0,0,0]}');
check('全零权重设置被拒绝（保留默认权重）', loadCreativeSettings(storage).equalWeights.join(',') === '90,10,0,0');

const game = CreativeGame.newGame(createConfig('classic', { size: 3 }), { seed: 77 });
const moved = game.applyMove('left');
check('测试对局有可执行移动', moved.moved === true);
const gameSave = game.toSave();
check('创造端对局可写入独立键', saveCreativeSave(storage, gameSave) && storage.getItem(CREATIVE_GAME_KEY) !== null);
const readSave = loadCreativeSave(storage);
check('对局存档可读且带版本', readSave && readSave.version === 1 && readSave.seed === 77 && readSave.moves === game.moves);
check('创造端存档不改标准端键', storage.getItem('ai2048.game.v1') === null && storage.getItem('ai2048.settings.v1') === null);
check('清空当前创造对局', clearCreativeSave(storage) && loadCreativeSave(storage) === null);

const collection = {
  version: 1,
  levels: Array.from({ length: 10 }, (_, index) => ({
    name: '关卡 ' + index,
    code: '4.g.8.' + '0'.repeat(16),
    playCount: index,
    wins: index % 2,
    bestMoves: 0,
    bestStars: index % 4,
    optimalMoves: 0,
  })),
};
check('关卡收藏最多保存 8 个', saveCreativeCollection(storage, collection) && loadCreativeCollection(storage).levels.length === 8);
storage.setItem(CREATIVE_LEVELS_KEY, '{"version":1,"levels":[{"name":"好关","code":"4.g.8.0000000000000000","playCount":2,"wins":1,"bestMoves":4,"bestStars":2,"optimalMoves":4},{"bad":true}]}');
const loadedLevels = loadCreativeCollection(storage);
check('坏关卡条目被过滤', loadedLevels.levels.length === 1 && loadedLevels.levels[0].name === '好关' && loadedLevels.levels[0].bestMoves === 4);
storage.setItem(CREATIVE_LEVELS_KEY, '{bad json');
check('坏 JSON 收藏回退为空', loadCreativeCollection(storage).levels.length === 0);

const savedRecipes = {
  version: 1,
  recipes: Array.from({ length: 30 }, (_, index) => ({
    name: '配方 ' + index,
    code: 'C1.' + 'A'.repeat(40 + index),
  })),
};
check(
  '配方收藏最多保存 24 个',
  saveCreativeRecipes(storage, savedRecipes) && loadCreativeRecipes(storage).recipes.length === 24
);
storage.setItem(
  CREATIVE_RECIPES_KEY,
  '{"version":1,"recipes":[{"name":"好配方","code":"C1.eyJ2IjoxfQ"},{"name":"坏","code":"NOT-C1"},{"code":"C1.abc"}]}'
);
const loadedRecipes = loadCreativeRecipes(storage);
check(
  '坏配方条目被过滤且保留合法配方',
  loadedRecipes.recipes.length === 1 && loadedRecipes.recipes[0].name === '好配方'
);
storage.setItem(CREATIVE_RECIPES_KEY, '{bad json');
check('坏 JSON 配方收藏回退为空', loadCreativeRecipes(storage).recipes.length === 0);

const records = loadCreativeRecords(storage);
let recordState = noteBestScore(records, 'key-a', 100);
recordState = noteBestScore(recordState, 'key-b', 200);
recordState = noteBestScore(recordState, 'key-a', 50);
check('最佳成绩按 key 独立且只升不降', getBestScore(recordState, 'key-a') === 100 && getBestScore(recordState, 'key-b') === 200);
check('最佳成绩可持久化', saveCreativeRecords(storage, recordState) && getBestScore(loadCreativeRecords(storage), 'key-a') === 100);

let runStats = loadCreativeRecords(storage);
runStats = syncCreativeRun(runStats, 'key-a', 'token-1', {
  mode: 'classic',
  size: 4,
  goalType: 'tile',
  goalTarget: 2048,
  name: '经典测试',
  score: 100,
  moves: 1,
  maxTile: 4,
  won: false,
  elapsedMs: 0,
});
check(
  '同一局 token 首次同步记一次对局',
  runStats.entries['key-a'].plays === 1 &&
    runStats.entries['key-a'].bestScore === 100 &&
    runStats.entries['key-a'].maxTile === 4 &&
    runStats.entries['key-a'].totalMoves === 1
);
runStats = syncCreativeRun(runStats, 'key-a', 'token-1', {
  mode: 'classic',
  size: 4,
  goalType: 'tile',
  goalTarget: 2048,
  name: '经典测试',
  score: 200,
  moves: 2,
  maxTile: 8,
  won: false,
  elapsedMs: 0,
});
check(
  '同一局重复同步不重复计次且只升最佳',
  runStats.entries['key-a'].plays === 1 &&
    runStats.entries['key-a'].bestScore === 200 &&
    runStats.entries['key-a'].totalMoves === 2
);
runStats = syncCreativeRun(runStats, 'key-a', 'token-2', {
  mode: 'classic',
  size: 4,
  goalType: 'tile',
  goalTarget: 2048,
  name: '经典测试',
  score: 300,
  moves: 4,
  maxTile: 2048,
  won: true,
  elapsedMs: 0,
});
const classicStats = runStats.entries['key-a'];
check(
  '第二个 token 增加对局/胜利并记录最快达标步数',
  classicStats.plays === 2 && classicStats.wins === 1 && classicStats.bestMoves === 4 && classicStats.totalMoves === 6
);
check(
  '经典成就按本局数据解锁',
  classicStats.achievements.indexOf('classic_512') !== -1 &&
    classicStats.achievements.indexOf('classic_2048') !== -1
);
runStats = syncCreativeRun(runStats, 'key-a', 'token-2', {
  mode: 'classic',
  size: 4,
  goalType: 'tile',
  goalTarget: 2048,
  name: '经典测试',
  score: 300,
  moves: 4,
  maxTile: 2048,
  won: true,
  elapsedMs: 0,
});
check('同一局重复胜利不重复计数', runStats.entries['key-a'].wins === 1 && runStats.entries['key-a'].plays === 2);
runStats = syncCreativeRun(runStats, 'key-zen', 'token-3', {
  mode: 'zen',
  size: 4,
  goalType: 'none',
  goalTarget: 0,
  name: '禅意',
  score: 50,
  moves: 200,
  maxTile: 1024,
  won: false,
  elapsedMs: 0,
});
const zenStats = runStats.entries['key-zen'];
check(
  '禅意统计与成就独立于经典',
  zenStats.plays === 1 &&
    zenStats.achievements.indexOf('zen_200') !== -1 &&
    zenStats.achievements.indexOf('zen_1024') !== -1 &&
    zenStats.achievements.indexOf('classic_2048') === -1 &&
    classicStats.achievements.indexOf('zen_200') === -1
);
check('成就定义每条都有明确模式范围', ACHIEVEMENTS.every((item) => Array.isArray(item.modes) && item.modes.length > 0));
check(
  '记录、runs 与成就可持久化',
  saveCreativeRecords(storage, runStats) &&
    loadCreativeRecords(storage).entries['key-a'].wins === 1 &&
    loadCreativeRecords(storage).runs['token-2'].winCounted === true &&
    loadCreativeRecords(storage).entries['key-zen'].achievements.indexOf('zen_200') !== -1
);
check('清空记录只删记录键', clearCreativeRecords(storage) && loadCreativeRecords(storage).entries['key-a'] === undefined);

const classic = createConfig('classic', { size: 4 });
const classicKey = createRecordKey(classic, {});
const classic16 = createConfig('classic', { size: 4, spawn: { weights: [0, 0, 0, 100] } });
const dailyA = createConfig('daily');
const dailyKeyA = createRecordKey(dailyA, { dayKey: '20261227' });
const dailyKeyB = createRecordKey(dailyA, { dayKey: '20261228' });
check('规则 key 区分生成权重', classicKey !== createRecordKey(classic16, {}));
check('规则 key 区分每日日期', dailyKeyA !== dailyKeyB);
check('规则 key 区分棋盘尺寸', classicKey !== createRecordKey(createConfig('classic', { size: 5 }), {}));

const standardSettings = storage.getItem('ai2048.settings.v1');
storage.setItem('ai2048.settings.v1', 'standard-settings');
storage.setItem('ai2048.game.v1', 'standard-game');
storage.setItem(CREATIVE_SETTINGS_KEY, '{"version":1,"mode":"classic","difficulty":"x"}');
storage.setItem(CREATIVE_SETTINGS_KEY, '{"version":1,"mode":"classic","size":4,"goal":2048}');
check(
  '旧设置缺少 goalType/timeLimit 时补默认值',
  loadCreativeSettings(storage).goalType === 'tile' && loadCreativeSettings(storage).timeLimit === 120
);
storage.setItem(CREATIVE_RECORDS_KEY, '{"version":1,"entries":{"old-key":{"bestScore":777}}}');
const legacyRecords = loadCreativeRecords(storage);
check(
  '旧最佳成绩记录兼容新字段且保留原分数',
  legacyRecords.entries['old-key'].bestScore === 777 &&
    legacyRecords.entries['old-key'].plays === 0 &&
    legacyRecords.entries['old-key'].achievements.length === 0 &&
    legacyRecords.runs !== undefined
);
saveCreativeRecipes(storage, { version: 1, recipes: [{ name: '保留？', code: 'C1.abc' }] });
clearCreativeData(storage);
check(
  '清空创造端数据不动标准端键',
  storage.getItem('ai2048.settings.v1') === 'standard-settings' &&
    storage.getItem('ai2048.game.v1') === 'standard-game' &&
    storage.getItem(CREATIVE_SETTINGS_KEY) === null &&
    storage.getItem(CREATIVE_GAME_KEY) === null &&
    storage.getItem(CREATIVE_LEVELS_KEY) === null &&
    storage.getItem(CREATIVE_RECORDS_KEY) === null &&
    storage.getItem(CREATIVE_RECIPES_KEY) === null
);
check('标准端原始设置值未被改写', standardSettings === null);

console.log('');
if (failures > 0) {
  console.error(`creative storage 测试失败：${failures} 项`);
  process.exit(1);
}
console.log('creative storage 测试通过');
