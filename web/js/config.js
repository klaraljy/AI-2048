// AI-2048-2 的强度、速度、难度选项。
//
// 旧 UI 的外观、动画、音效、下拉框和默认值保持不变；这里只把数据接到新 C++ AI：
//   - 标准难度：TDL2048+（depth 为 TDL 搜索层数）；桌面加载完整 4x6patt.w，Android 从
//     APK 加载 8-bit 分块量化权重；只有加载失败才回退第一方 PolicyExpectimax（1/2 层）
//   - easy/hard：有 TDL 权重时跨规则复用 TDL2048+ expectimax（简单 1/2 层，
//     困难最强 3 层）；加载失败时回退第一方 PolicyExpectimax（简单 1/2，困难最强 3 玩家步）
//   - hell：入门/普通用第一方 AdversarialAdvisor minimax；中等/最强按真实
//     确定性 AdversarialSpawner 深搜（4/5 步）
// 难度是规则的一部分，由 host 的 new_game 决定；这里只是界面选项。

export const STRENGTH = {
  beginner: {
    label: '入门',
    depth: 2,
    strength: 'beginner',
    note: '标准为 TDL2048+ 2-ply；简单/困难为 TDL 1-ply；权重加载失败时回退 Policy depth1；地狱入门为 minimax depth1',
  },
  standard: {
    label: '中等',
    depth: 3,
    strength: 'standard',
    note: '标准为 TDL2048+ 3-ply；简单/困难为 TDL 2-ply；权重加载失败时回退 Policy depth2；地狱为精确生成器深搜 depth5',
  },
  expert: {
    label: '最强',
    depth: 4,
    strength: 'expert',
    note: '标准为 TDL2048+ 4-ply；简单为 TDL 2-ply、困难为 TDL 3-ply；权重加载失败时标准/简单回退 Policy depth2、困难回退 depth3；地狱为精确生成器深搜 depth6',
  },
};

export function strengthOptions() {
  return Object.entries(STRENGTH).map(([value, spec]) => ({
    value,
    label: spec.label,
    note: spec.note,
    spec,
  }));
}

export function strengthsDetail() {
  return Object.entries(STRENGTH).map(([value, spec]) => ({
    value,
    label: spec.label,
    depth: spec.depth,
    strength: spec.strength,
    note: spec.note,
  }));
}

// 自动演示速度：沿用旧 UI 的四个档位，包括“测试”档跳过方块动画。
export const SPEED = {
  slow: { label: '慢', intervalMs: 160, instant: false },
  medium: { label: '中', intervalMs: 80, instant: false },
  fast: { label: '快', intervalMs: 30, instant: false },
  test: { label: '测试', intervalMs: 0, instant: true, yieldFrame: true },
};

export function speedOptions() {
  return Object.entries(SPEED).map(([value, spec]) => ({
    value,
    label: spec.label,
    spec,
  }));
}

export function speedNotes() {
  return Object.entries(SPEED).map(([value, spec]) => ({
    label: spec.label,
    intervalMs: spec.intervalMs,
    note: describeSpeed(value),
  }));
}

function describeSpeed(value) {
  if (value === 'slow') return '看它怎么想';
  if (value === 'fast') return '快速演示（仍有动画）';
  if (value === 'test') return '除去动画，只为尽快跑出结果';
  return '正常观看';
}

export function toEngineConfig(spec, difficulty = 'hard') {
  return {
    strength: spec.strength,
    depth: spec.depth,
    difficulty,
  };
}

export function requestTimeoutMs() {
  // 新 AI 的深度档可能比旧引擎更久；由 transport 保底为两分钟，前端不抢先超时。
  return 120000;
}

export function specFor(value) {
  return Object.prototype.hasOwnProperty.call(STRENGTH, value) ? STRENGTH[value] : STRENGTH.standard;
}

export const DIFFICULTY_EASY = 'easy';
export const DIFFICULTY_NORMAL = 'normal';
export const DIFFICULTY_HARD = 'hard';
export const DIFFICULTY_HELL = 'hell';

export const DIFFICULTY = {
  normal: {
    label: '标准',
    note: '原版 2048：90% 生成 2、10% 生成 4，全盘均匀',
  },
  easy: {
    label: '简单',
    note: '5% 生成 4，全盘均匀',
  },
  hard: {
    label: '困难',
    note: 'H2 混合：45% 贴近最高可贴方块、30% 堵行列、25% 均匀；出 4 概率 20%',
  },
  hell: {
    label: '地狱',
    note: '初始两格标准随机；之后每步由确定性对手选最坏落点与数值；没有额外随机',
  },
};

// 保留旧 UI 的默认：难度选困难，AI 强度选最强。
export const DEFAULT_DIFFICULTY = DIFFICULTY_HARD;
export const DEFAULT_STRENGTH = 'expert';

export function difficultyOptions() {
  return Object.entries(DIFFICULTY).map(([value, spec]) => ({
    value,
    label: spec.label,
    note: spec.note,
  }));
}

export function difficultyLabel(value) {
  const spec = Object.prototype.hasOwnProperty.call(DIFFICULTY, value) ? DIFFICULTY[value] : null;
  return (spec && spec.label) || DIFFICULTY[DIFFICULTY_NORMAL].label;
}
