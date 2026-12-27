// 前端边界逻辑的 Node 单测：不启动浏览器，锁住最容易回归的几类判断。
//
//   - 自定义下拉的方向键焦点下标（边界/空列表）
//   - 全局滑动的排除集合（必须包含整个 .ctl，而不只是内部 select）
//   - 全局键盘的排除集合（下拉控件内不能同时走子/重开/触发 AI）
//
// 运行： node tests\frontend-boundaries.test.mjs

import {
  isKeyboardExcludedTarget,
  isSwipeExcludedTarget,
} from '../web/js/input.js';
import { nextOptionIndex, installSelectMenuDismiss } from '../web/js/select-menu.js';

let failures = 0;
function check(label, condition, detail = '') {
  if (condition) {
    console.log(`  ✓ ${label}`);
  } else {
    failures += 1;
    console.error(`  ✗ ${label}${detail ? `  —— ${detail}` : ''}`);
  }
}

/** 只模拟本项目用到的选择器判定，不做通用 DOM 匹配。 */
function closestStub(flags = {}) {
  return {
    closest(selector) {
      const tokens = selector.split(',').map((token) => token.trim());
      const hit = tokens.some((token) => {
        if (token === 'button') return flags.button === true;
        if (token === 'select') return flags.select === true;
        if (token === 'input') return flags.input === true;
        if (token === '.ctl') return flags.ctl === true;
        if (token === '.ctl-menu') return flags.menu === true;
        if (token === '.modal') return flags.modal === true;
        if (token === '[role="button"]') return flags.roleButton === true;
        if (token === '[role="listbox"]') return flags.listbox === true;
        if (token === '[role="option"]') return flags.option === true;
        return false;
      });
      return hit ? this : null;
    },
  };
}

console.log('frontend boundaries 测试：');

// 1. 焦点下标：从当前选中项开始、首尾夹紧、空列表。
check('从外层控件向下进入选中的下一项', nextOptionIndex(-1, 2, 1, 4) === 3);
check('从外层控件向上进入选中的上一项', nextOptionIndex(-1, 2, -1, 4) === 1);
check('向下越界停在最后一项', nextOptionIndex(3, 0, 1, 4) === 3);
check('向上越界停在第一项', nextOptionIndex(0, 0, -1, 4) === 0);
check('空选项列表返回 -1', nextOptionIndex(-1, 0, 1, 0) === -1);
check('非法（过大）焦点下标被夹回最后一项', nextOptionIndex(99, 0, 1, 4) === 3);

// 2. 滑动排除：整个 .ctl 外层必须在名单里。
check('普通棋盘区域不排除', isSwipeExcludedTarget(closestStub()) === false);
check('按钮仍被排除', isSwipeExcludedTarget(closestStub({ button: true })) === true);
check('原生 select 仍被排除', isSwipeExcludedTarget(closestStub({ select: true })) === true);
check('自定义下拉菜单外层被排除', isSwipeExcludedTarget(closestStub({ ctl: true })) === true);
check('自定义菜单容器被排除', isSwipeExcludedTarget(closestStub({ menu: true })) === true);
check('role=button 被排除', isSwipeExcludedTarget(closestStub({ roleButton: true })) === true);
check(
  'closest 抛异常时退回不排除（不阻断页面）',
  isSwipeExcludedTarget({
    closest() {
      throw new Error('bad selector');
    },
  }) === false
);

// 3. 键盘排除：下拉内外层/菜单/选项/role=button/listbox 都不能触发全局游戏键。
check('body/棋盘键盘不被排除', isKeyboardExcludedTarget(closestStub()) === false);
check('自定义下拉外层键盘被排除', isKeyboardExcludedTarget(closestStub({ ctl: true })) === true);
check('菜单容器键盘被排除', isKeyboardExcludedTarget(closestStub({ menu: true })) === true);
check('role=button 键盘被排除', isKeyboardExcludedTarget(closestStub({ roleButton: true })) === true);
check('role=listbox 键盘被排除', isKeyboardExcludedTarget(closestStub({ listbox: true })) === true);
check('role=option 键盘被排除', isKeyboardExcludedTarget(closestStub({ option: true })) === true);
check(
  'closest 抛异常时键盘退回正常全局输入',
  isKeyboardExcludedTarget({
    closest() {
      throw new Error('bad selector');
    },
  }) === false
);

// 4. 模块边界：点外部关闭安装器可导入且对缺失 document 保持安全。
let registered = 0;
installSelectMenuDismiss({
  addEventListener(type, handler, options) {
    if (type === 'pointerdown' && typeof handler === 'function' && options && options.capture === true) {
      registered += 1;
    }
  },
});
check('下拉模块负责安装 document 捕获阶段的外部点击关闭', registered === 1, `registered=${registered}`);
installSelectMenuDismiss(undefined);
check('缺失 document 时安装器安全返回', true);

console.log('');
if (failures > 0) {
  console.error(`frontend boundaries 测试失败：${failures} 项`);
  process.exit(1);
}
console.log('frontend boundaries 测试通过');
