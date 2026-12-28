// 运行版本的“能力”描述：决定页面上显示标准端、创造端还是无 AI 标准端。
//
// Android 通过 NativeBridge.getEdition() 告诉页面当前安装的是哪个 flavor；
// 桌面/浏览器默认同时提供标准端和创造端。`?edition=...` 只在没有原生桥时用于
// 浏览器回归（例如验证无 AI 标准页不显示 AI 控件），不会改变后端能力。

export const EDITION_DESKTOP = 'desktop';
export const EDITION_STANDARD_AI = 'standard-ai';
export const EDITION_CREATIVE_NOAI = 'creative-noai';

function isKnownEdition(value) {
  return (
    value === EDITION_DESKTOP ||
    value === EDITION_STANDARD_AI ||
    value === EDITION_CREATIVE_NOAI
  );
}

export function readCapabilities(win) {
  const target = win || (typeof window !== 'undefined' ? window : null);
  let edition = EDITION_DESKTOP;
  if (target) {
    const bridge = target.AI2048Native;
    if (bridge && typeof bridge.getEdition === 'function') {
      try {
        const value = bridge.getEdition();
        if (isKnownEdition(value)) edition = value;
      } catch (error) {
        // A broken bridge must not take down the game page.
      }
    } else if (target.location && target.location.search) {
      try {
        const requested = new URLSearchParams(target.location.search).get('edition');
        if (isKnownEdition(requested)) edition = requested;
      } catch (error) {
        // URLSearchParams unavailable or malformed query: keep desktop defaults.
      }
    }
  }
  return {
    edition,
    ai: edition !== EDITION_CREATIVE_NOAI,
    creative: edition !== EDITION_STANDARD_AI,
  };
}

export function installCapabilityClasses(doc, capabilities) {
  if (!doc || !doc.documentElement) return;
  doc.documentElement.classList.toggle('no-ai', !capabilities.ai);
  doc.documentElement.classList.toggle('no-creative', !capabilities.creative);
}
