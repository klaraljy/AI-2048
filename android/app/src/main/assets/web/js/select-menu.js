// 自定义下拉菜单：保留旧 UI 的深棕/青绿样式，同时让原生 <select> 继续作为
// 值和状态的唯一持有者。菜单、键盘和无障碍逻辑集中在这里，main.js 只负责装配。

const selectMenus = [];

/**
 * 计算方向上/下移动后应聚焦的选项下标。
 *
 * @param {number} currentIndex 当前聚焦项；-1 表示焦点还在外层控件上
 * @param {number} selectedIndex 当前已选中的项
 * @param {number} step +1 向下，-1 向上
 * @param {number} optionCount 选项总数
 * @returns {number} 下一个下标；没有选项时返回 -1
 */
export function nextOptionIndex(currentIndex, selectedIndex, step, optionCount) {
  if (optionCount <= 0) return -1;
  const base = currentIndex < 0 ? Math.max(selectedIndex, 0) : currentIndex;
  return Math.min(Math.max(base + step, 0), optionCount - 1);
}

/** Close any open custom select menu (optionally except one controller). */
export function closeSelectMenus(except) {
  for (const entry of selectMenus) {
    if (entry.control !== except) entry.close();
  }
}

/**
 * Replace the platform select popup with a small menu that uses the same dark panel and
 * accent colors as the game. The native <select> stays in the DOM as the value/state holder,
 * so existing change handlers and `el.*.value` reads continue to work unchanged.
 */
export function setupSelectMenu(select) {
  const control = select ? select.closest('.ctl') : null;
  if (!control || control.dataset.menuReady === '1') return;
  const menu = document.createElement('div');
  menu.className = 'ctl-menu';
  menu.id = `${select.id}-menu`;
  menu.hidden = true;
  menu.setAttribute('role', 'listbox');
  menu.setAttribute('aria-label', select.getAttribute('aria-label') || '选项');
  if (!control.hasAttribute('aria-label')) {
    control.setAttribute('aria-label', select.getAttribute('aria-label') || '选项');
  }
  control.setAttribute('aria-controls', menu.id);
  control.appendChild(menu);
  let buttons = [];

  const close = () => {
    menu.hidden = true;
    control.classList.remove('open');
    control.setAttribute('aria-expanded', 'false');
  };

  const choose = (index) => {
    const option = select.options[index];
    if (!option) return;
    close();
    if (select.value !== option.value) {
      select.value = option.value;
      select.dispatchEvent(new Event('change', { bubbles: true }));
    }
    control.focus({ preventScroll: true });
  };

  const rebuild = () => {
    while (menu.firstChild) menu.removeChild(menu.firstChild);
    buttons = [];
    Array.from(select.options).forEach((option, index) => {
      const button = document.createElement('button');
      button.type = 'button';
      button.className = 'ctl-option';
      button.id = `${menu.id}-option-${index}`;
      button.tabIndex = -1;
      button.setAttribute('role', 'option');
      button.setAttribute('aria-selected', String(index === select.selectedIndex));
      button.textContent = option.textContent;
      button.addEventListener('click', (event) => {
        event.preventDefault();
        event.stopPropagation();
        choose(index);
      });
      menu.appendChild(button);
      buttons.push(button);
    });
  };

  const moveFocus = (step) => {
    const current = buttons.indexOf(document.activeElement);
    const next = nextOptionIndex(current, select.selectedIndex, step, buttons.length);
    if (next >= 0) buttons[next].focus({ preventScroll: true });
  };

  const open = () => {
    closeSelectMenus(control);
    rebuild();
    menu.hidden = false;
    control.classList.add('open');
    control.setAttribute('aria-expanded', 'true');
    const selected = buttons[Math.max(select.selectedIndex, 0)];
    if (selected) selected.focus({ preventScroll: true });
  };

  control.addEventListener('click', (event) => {
    event.preventDefault();
    event.stopPropagation();
    if (menu.hidden) open();
    else close();
  });
  control.addEventListener('keydown', (event) => {
    if (event.key === 'Escape' && !menu.hidden) {
      event.preventDefault();
      close();
      return;
    }
    if (event.key === 'ArrowDown' || event.key === 'ArrowUp') {
      event.preventDefault();
      if (menu.hidden) open();
      else moveFocus(event.key === 'ArrowDown' ? 1 : -1);
      return;
    }
    if ((event.key === 'Enter' || event.key === ' ') && menu.hidden) {
      event.preventDefault();
      open();
    }
  });
  menu.addEventListener('keydown', (event) => {
    if (event.key === 'Escape') {
      event.preventDefault();
      event.stopPropagation();
      close();
      control.focus({ preventScroll: true });
    } else if (event.key === 'ArrowDown' || event.key === 'ArrowUp') {
      event.preventDefault();
      event.stopPropagation();
      moveFocus(event.key === 'ArrowDown' ? 1 : -1);
    } else if (event.key === 'Enter' || event.key === ' ') {
      event.preventDefault();
      event.stopPropagation();
      choose(buttons.indexOf(document.activeElement));
    } else if (event.key === 'Tab') {
      close();
      control.focus({ preventScroll: true });
    }
  });
  selectMenus.push({ control, close });
  // Set last: if any initialization above throws, the native select stays clickable.
  select.tabIndex = -1;
  select.setAttribute('aria-hidden', 'true');
  control.dataset.menuReady = '1';
}

/** 点菜单外部时关闭所有下拉。只在浏览器里调用一次。 */
export function installSelectMenuDismiss(ownerDocument) {
  if (!ownerDocument || typeof ownerDocument.addEventListener !== 'function') return;
  ownerDocument.addEventListener(
    'pointerdown',
    (event) => {
      const target = event.target;
      if (!target || typeof target.closest !== 'function' || !target.closest('.ctl')) {
        closeSelectMenus();
      }
    },
    { capture: true }
  );
}
