// 创造工坊页面的静态结构/边界测试。
//
// 不启动浏览器：锁住 id 绑定、资源引用、旧 WebView 语法和“创造端不碰标准 AI”的边界。

import { existsSync, readFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const here = dirname(fileURLToPath(import.meta.url));
const ROOT = join(here, '..');
const WEB = join(ROOT, 'web');

let failures = 0;
function check(label, condition, detail = '') {
  if (condition) {
    console.log(`  ✓ ${label}`);
  } else {
    failures += 1;
    console.error(`  ✗ ${label}${detail ? `  —— ${detail}` : ''}`);
  }
}

const html = readFileSync(join(WEB, 'creative.html'), 'utf8');
const main = readFileSync(join(WEB, 'js', 'creative-main.js'), 'utf8');
const engine = readFileSync(join(WEB, 'js', 'creative-engine.js'), 'utf8');
const solver = readFileSync(join(WEB, 'js', 'creative-solver.js'), 'utf8');
const standard = readFileSync(join(WEB, 'index.html'), 'utf8');
const standardMain = readFileSync(join(WEB, 'js', 'main.js'), 'utf8');
const sharedCss = readFileSync(join(WEB, 'css', 'style.css'), 'utf8');
const creativeCss = readFileSync(join(WEB, 'css', 'creative.css'), 'utf8');
const storage = readFileSync(join(WEB, 'js', 'creative-storage.js'), 'utf8');

function withoutComments(code) {
  return code.replace(/\/\*[\s\S]*?\*\//g, '').replace(/\/\/.*$/gm, '');
}

console.log('creative structure 测试：');

const ids = new Set();
for (const match of html.matchAll(/id="([^"]+)"/g)) {
  const id = match[1];
  check('creative.html 没有重复 id：' + id, !ids.has(id));
  ids.add(id);
}
check('创造页面能解析出足够多的 id', ids.size > 40, `${ids.size} 个`);

const elMap = new Map();
for (const match of main.matchAll(/(\w+):\s*document\.getElementById\('([^']+)'\)/g)) {
  elMap.set(match[1], match[2]);
}
const missing = [...elMap.entries()].filter(([, id]) => !ids.has(id));
check(
  'creative-main.js 的每个 el.<name> 都在 creative.html 中存在',
  missing.length === 0,
  missing.map(([name, id]) => `el.${name} -> #${id}`).join(', ')
);
check(
  '关键交互元素都在页面中',
  ['mode', 'size', 'goal', 'lab-modal', 'editor-panel', 'overlay', 'input-modal', 'board', 'grid', 'tiles'].every(
    (id) => ids.has(id)
  )
);

for (const asset of ['./css/style.css', './css/creative.css', './js/creative-main.js']) {
  check('creative.html 引用的资源存在：' + asset, existsSync(join(WEB, asset.replace('./', ''))));
}

// 标准端导航到创造端；两个页面的模式入口互相对应。
check('标准页有创造工坊入口', standard.includes('href="./creative.html"') && standard.includes('创造工坊'));
check('创造页有返回 4×4 的入口', html.includes('href="./index.html"'));
check('标准页顶部模式导航只在允许创造端时显示', readFileSync(join(WEB, 'css', 'style.css'), 'utf8').includes('.no-creative .mode-nav'));

// 旧 WebView 语法约束（API 28/30 的 WebView 66/83）。
for (const [name, code] of [
  ['creative-main.js', main],
  ['creative-engine.js', engine],
  ['creative-solver.js', solver],
]) {
  const codeOnly = withoutComments(code);
  check(name + ' 不含可选链/空值合并/现代 DOM 简写', !/\?\./.test(codeOnly) && !/\?\?/.test(codeOnly) && !codeOnly.includes('replaceChildren'));
}

// 创造端不能碰标准端 AI/协议。注释里可以解释“没有 AI”，但代码不能引用 transport/ai_move/TDL。
check(
  'creative-main.js 不引用标准传输层或 ai_move',
  !withoutComments(main).includes("from './transport.js'") &&
    !withoutComments(main).includes('ai_move') &&
    !withoutComments(main).includes('bestMove(')
);
check(
  'creative-engine/solver 不引用 AI/TDL/协议',
  !withoutComments(engine).includes('tdl2048') &&
    !withoutComments(engine).includes('ai_move') &&
    !withoutComments(solver).includes('tdl2048') &&
    !withoutComments(solver).includes('ai_move') &&
    !withoutComments(engine).includes("from './transport.js'")
);
check('引擎只暴露 4×4 等值 BFS 的求解边界', solver.includes('if (size !== 4 || cells.length !== 16) return null;'));

// 目标/版本/错误标记。
check('引擎有存档版本与人数上限常量', engine.includes('CREATIVE_SAVE_VERSION = 1') && engine.includes('MAX_HISTORY = 24'));
check('引擎有非 AI 的 BFS 预算限制', solver.includes('maxStates') && solver.includes('maxDepth'));
check('创造端错误会显示在页面 notice，而不是静默失败', main.includes('showNotice(') && html.includes('id="notice"'));

// 关键可访问/交互标记。
check('模式选择保留自定义下拉的 role=button/aria 属性', /id="ctl-mode"[^>]*aria-haspopup="listbox"/.test(html));
check('棋盘可键盘聚焦', /id="board"[^>]*tabindex="0"/.test(html));
const buttonCount = (html.match(/<button\b/g) || []).length;
const typedButtonCount = (html.match(/<button\b[^>]*\btype="button"/g) || []).length;
check('页面按钮显式声明 type="button"', buttonCount > 0 && buttonCount === typedButtonCount, `${typedButtonCount}/${buttonCount}`);
check('创造页面不含 AI 控件 id', !ids.has('ai-auto') && !ids.has('ai-step') && !ids.has('ctl-strength'));

// 标准端的“标准/创造/无 AI”能力开关。
check(
  '标准端读取原生版本并安装 no-ai/no-creative 类',
  standardMain.includes('readCapabilities()') &&
    standardMain.includes('installCapabilityClasses(document, capabilities)')
);
check(
  '标准端所有 AI 控件都有 data-ai-only 标记',
  ['ctl-strength', 'ctl-speed', 'ai-auto', 'ai-step'].every((id) =>
    new RegExp('id="' + id + '"[^>]*data-ai-only').test(standard)
  )
);
check(
  '无 AI 标准页隐藏 AI 快捷键并对 AI 规则做了条件省略',
  standard.includes('data-ai-only') &&
    standardMain.includes('capabilities.ai ? () => void aiStep() : null') &&
    standardMain.includes("capabilities.ai\n    ? `") &&
    sharedCss.includes('.no-ai [data-ai-only]')
);
check(
  '标准端仍有难度选择与四档难度说明（无 AI 版保留玩法）',
  standard.includes('id="difficulty"') && standardMain.includes('const diffRows')
);

// CR-001 阶段 2/3 的新增界面、规则与边界。
check(
  '创造页包含限时/无尽/禅意/生存与额外目标/配方/记录界面',
  ['timed', 'endless', 'zen', 'survival'].every((mode) => new RegExp("\\n  '" + mode + "',").test(engine)) &&
    ['score', 'merges', 'survival', 'none'].every((type) => engine.includes("'" + type + "'")) &&
    ['time-row', 'time-limit', 'recipes-modal', 'recipe-templates', 'records-modal', 'achievements-list'].every((id) => ids.has(id))
);
check(
  '限时规则由引擎推进且只在页面可见/未暂停时由 UI 计时',
  engine.includes('advanceClock(deltaMs)') &&
    main.includes('game.advanceClock(delta)') &&
    main.includes('document.hidden') &&
    main.includes('setInterval(timerTick')
);
check(
  '目标类型与新回合配置进入设置/存档',
  storage.includes("goalType: 'tile'") &&
    storage.includes('timeLimit: 120') &&
    storage.includes('goalType: next.goalType') &&
    storage.includes('timeLimit: next.timeLimit')
);
check(
  '配方码只序列化版本/配置/种子并支持模板/收藏/导入',
  engine.includes("RECIPE_CODE_PREFIX = 'C1.'") &&
    engine.includes('createRecipeTemplates') &&
    storage.includes("CREATIVE_RECIPES_KEY = 'ai2048.creative.recipes.v1'") &&
    main.includes('decodeRecipe(code)') &&
    main.includes('encodeRecipe(game.config, { seed: game.seed })')
);
check(
  '统计中心按规则 key 记录、按模式展示且包含成就判定',
  storage.includes('export const ACHIEVEMENTS') &&
    storage.includes('syncCreativeRun') &&
    storage.includes('createRecordKey') &&
    main.includes('syncCreativeRun(records, key, currentRunToken') &&
    main.includes('recordsSummary') &&
    main.includes('achievementsList')
);
check(
  '新功能区使用桃色主题/可滚动弹窗且操作行可换行',
  creativeCss.includes('.creative-page .creative-actions') &&
    creativeCss.includes('flex-wrap: wrap') &&
    creativeCss.includes('.recipe-templates') &&
    creativeCss.includes('.record-card') &&
    creativeCss.includes('.achievement-item')
);

console.log('');
if (failures > 0) {
  console.error(`creative structure 测试失败：${failures} 项`);
  process.exit(1);
}
console.log('creative structure 测试通过');
