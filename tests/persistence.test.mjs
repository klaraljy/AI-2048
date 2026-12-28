// 设置/当前对局存档的纯 Node 测试（不依赖浏览器 localStorage）。

import {
  SETTINGS_KEY,
  GAME_KEY,
  loadSettings,
  saveSettings,
  loadGameSave,
  saveGameSave,
  clearGameSave,
  appendSavedMove,
  popSavedMove,
} from '../web/js/persistence.js';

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

console.log('persistence 测试：');
const storage = new MemoryStorage();
check('只读空存储时没有设置', loadSettings(storage) === null);
check(
  '设置可以保存并恢复',
  saveSettings(storage, { difficulty: 'hell', strength: 'expert', speed: 'fast' }) &&
    JSON.stringify(loadSettings(storage)) ===
      JSON.stringify({ difficulty: 'hell', strength: 'expert', speed: 'fast' })
);
storage.setItem(SETTINGS_KEY, '{"version":1,"difficulty":"hell"}');
check('缺字段的设置被拒绝', loadSettings(storage) === null);

check(
  '对局种子和移动序列可以保存并恢复',
  saveGameSave(storage, {
    seed: '18446744073709551615',
    difficulty: 'hell',
    moves: 'UDLR',
  }) &&
    JSON.stringify(
      (() => {
        const save = loadGameSave(storage);
        return save && { seed: save.seed, difficulty: save.difficulty, moves: save.moves };
      })()
    ) === JSON.stringify({ seed: '18446744073709551615', difficulty: 'hell', moves: 'UDLR' })
);
storage.setItem(GAME_KEY, '{"version":1,"seed":"123","difficulty":"hell","moves":"U?R"}');
check('非法移动字符的存档被拒绝', loadGameSave(storage) === null);
storage.setItem(GAME_KEY, '{"version":1,"seed":"123","difficulty":"hell","moves":"UDLR"}');
check('清空当前对局后不再恢复', clearGameSave(storage) && loadGameSave(storage) === null);
check(
  '方向字符追加与撤销',
  appendSavedMove('U', 'left') === 'UL' && popSavedMove('UL') === 'U'
);

console.log('');
if (failures > 0) {
  console.error(`persistence 测试失败：${failures} 项`);
  process.exit(1);
}
console.log('persistence 测试通过');
