// 版本能力检测：Android 两个 flavor 和桌面页面的显示边界。

import {
  EDITION_CREATIVE_NOAI,
  EDITION_DESKTOP,
  EDITION_STANDARD_AI,
  installCapabilityClasses,
  readCapabilities,
} from '../web/js/capabilities.js';

let failures = 0;
function check(label, condition, detail = '') {
  if (condition) {
    console.log(`  ✓ ${label}`);
  } else {
    failures += 1;
    console.error(`  ✗ ${label}${detail ? `  —— ${detail}` : ''}`);
  }
}

function fakeWindow(edition, throws) {
  return {
    AI2048Native: {
      getEdition() {
        if (throws) throw new Error('broken bridge');
        return edition;
      },
    },
  };
}

console.log('capabilities 测试：');
const desktop = readCapabilities();
check('无原生桥时默认桌面：AI 与创造端都可用', desktop.edition === EDITION_DESKTOP && desktop.ai && desktop.creative);
const ai = readCapabilities(fakeWindow(EDITION_STANDARD_AI));
check('standard-ai：有 AI、无创造入口', ai.edition === EDITION_STANDARD_AI && ai.ai && !ai.creative);
const noai = readCapabilities(fakeWindow(EDITION_CREATIVE_NOAI));
check('creative-noai：无 AI、有创造端', noai.edition === EDITION_CREATIVE_NOAI && !noai.ai && noai.creative);
const unknown = readCapabilities(fakeWindow('something-else'));
check('未知版本不越权：退回桌面', unknown.edition === EDITION_DESKTOP && unknown.ai && unknown.creative);
const broken = readCapabilities(fakeWindow('standard-ai', true));
check('桥异常时页面仍可打开', broken.edition === EDITION_DESKTOP && broken.ai && broken.creative);

const queryNoai = readCapabilities({ location: { search: '?edition=creative-noai' } });
check('无桥时允许用查询参数做浏览器回归', queryNoai.edition === EDITION_CREATIVE_NOAI && !queryNoai.ai);
const queryWithBridge = readCapabilities({
  location: { search: '?edition=creative-noai' },
  AI2048Native: { getEdition: () => EDITION_STANDARD_AI },
});
check('原生桥优先于查询参数，不能绕过 AI 大包版本', queryWithBridge.edition === EDITION_STANDARD_AI);

const classes = new Set();
installCapabilityClasses(
  {
    documentElement: {
      classList: {
        toggle(name, force) {
          if (force) classes.add(name);
          else classes.delete(name);
        },
      },
    },
  },
  { ai: false, creative: true }
);
check('安装无 AI 类', classes.has('no-ai') && !classes.has('no-creative'));
installCapabilityClasses(
  {
    documentElement: {
      classList: {
        toggle(name, force) {
          if (force) classes.add(name);
          else classes.delete(name);
        },
      },
    },
  },
  { ai: true, creative: false }
);
check('安装无创造端类', !classes.has('no-ai') && classes.has('no-creative'));

console.log('');
if (failures > 0) {
  console.error(`capabilities 测试失败：${failures} 项`);
  process.exit(1);
}
console.log('capabilities 测试通过');
