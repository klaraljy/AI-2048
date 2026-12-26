(() => {
  'use strict';

  const $ = (id) => document.getElementById(id);
  const els = {
    score: $('score'),
    best: $('best'),
    bestLabel: $('bestLabel'),
    difficulty: $('difficulty'),
    strength: $('strength'),
    speed: $('speed'),
    sound: $('sound'),
    newGame: $('newGame'),
    board: $('board'),
    overlay: $('overlay'),
    overlayTitle: $('overlayTitle'),
    overlayText: $('overlayText'),
    overlayNew: $('overlayNew'),
    hint: $('hint'),
    auto: $('auto'),
    undo: $('undo'),
    hintBadge: $('hintBadge'),
    engineBadge: $('engineBadge'),
    status: $('status'),
  };

  const RULESET_LABELS = {
    'std-v1': '中等',
    'easy-v1': '简单',
    'hard-mix-v1': '困难',
    'hell-v1': '地狱',
  };
  const DIRECTION_ARROWS = { up: '↑', down: '↓', left: '←', right: '→' };
  const DIRECTION_LABELS = { up: '向上', down: '向下', left: '向左', right: '向右' };
  const SETTINGS_KEY = 'ai2048.settings.v1';
  const BEST_SCORES_KEY = 'ai2048.bests.v1';
  const DEFAULT_SETTINGS = {
    difficulty: 'normal',
    strength: 'normal',
    speed: '320',
    sound: true,
  };
  const VALID_DIFFICULTIES = new Set(['normal', 'easy', 'hard', 'hell']);
  const VALID_STRENGTHS = new Set(['normal', 'strong']);
  const VALID_SPEEDS = new Set(['120', '320', '650']);
  const BOARD_SIZE = 16;
  const TILE_POP_MS = 180;
  const BOARD_SHAKE_MS = 220;
  const UNDO_FLASH_MS = 300;

  const state = {
    socket: null,
    connected: false,
    connecting: false,
    reconnectTimer: null,
    snapshot: null,
    lastBoard: null,
    pending: new Map(),
    nextId: 1,
    moving: false,
    aiThinking: false,
    aiToken: 0,
    auto: false,
    autoGeneration: 0,
    autoTimer: null,
    hint: '',
  };

  let settings = loadSettings();
  let bests = loadBestScores();
  let audioContext = null;

  function loadSettings() {
    try {
      const raw = window.localStorage.getItem(SETTINGS_KEY);
      const parsed = raw ? JSON.parse(raw) : {};
      return {
        difficulty: VALID_DIFFICULTIES.has(parsed.difficulty)
          ? parsed.difficulty
          : DEFAULT_SETTINGS.difficulty,
        strength: VALID_STRENGTHS.has(parsed.strength)
          ? parsed.strength
          : DEFAULT_SETTINGS.strength,
        speed: VALID_SPEEDS.has(parsed.speed) ? parsed.speed : DEFAULT_SETTINGS.speed,
        sound: typeof parsed.sound === 'boolean' ? parsed.sound : DEFAULT_SETTINGS.sound,
      };
    } catch {
      return { ...DEFAULT_SETTINGS };
    }
  }

  function saveSettings() {
    try {
      window.localStorage.setItem(SETTINGS_KEY, JSON.stringify(settings));
    } catch {
      // Local storage can be unavailable in hardened browser profiles.
    }
  }

  function loadBestScores() {
    try {
      const raw = window.localStorage.getItem(BEST_SCORES_KEY);
      const parsed = raw ? JSON.parse(raw) : {};
      return parsed && typeof parsed === 'object' ? parsed : {};
    } catch {
      return {};
    }
  }

  function saveBestScores() {
    try {
      window.localStorage.setItem(BEST_SCORES_KEY, JSON.stringify(bests));
    } catch {
      // Keep the in-memory best score even when storage is unavailable.
    }
  }

  function bestFor(ruleset) {
    const value = Number(bests[ruleset] || 0);
    return Number.isFinite(value) ? value : 0;
  }

  function formatNumber(value) {
    return Number(value || 0).toLocaleString('zh-CN');
  }

  function applySettingsToControls() {
    els.difficulty.value = settings.difficulty;
    els.strength.value = settings.strength;
    els.speed.value = settings.speed;
    els.sound.checked = settings.sound;
  }

  function setStatus(message, kind = '') {
    els.status.textContent = message;
    els.status.classList.toggle('error', kind === 'error');
    els.status.classList.toggle('success', kind === 'success');
  }

  function setEngineBadge() {
    let text = '离线';
    let className = 'badge';
    if (state.aiThinking && state.connected) {
      text = 'AI 思考中…';
      className += ' thinking';
    } else if (state.connected) {
      text = '在线';
      className += ' online';
    } else if (state.connecting) {
      text = '连接中';
    }
    els.engineBadge.textContent = text;
    els.engineBadge.className = className;
  }

  function updateHintBadge() {
    if (state.hint) {
      els.hintBadge.textContent = `AI 建议：${DIRECTION_ARROWS[state.hint] || ''} ${state.hint}`;
      els.hintBadge.classList.add('active');
    } else {
      els.hintBadge.textContent = 'AI 建议会显示在这里';
      els.hintBadge.classList.remove('active');
    }
  }

  function updateControls() {
    const connected = state.connected;
    const snapshot = state.snapshot;
    const gameOver = !snapshot || snapshot.game_over;
    els.hint.disabled = !connected || gameOver || state.aiThinking || state.auto;
    els.auto.disabled = !connected || gameOver;
    els.undo.disabled = !connected || !snapshot || !snapshot.can_undo || state.moving;
    els.auto.textContent = state.auto ? '暂停自动演示' : 'AI 自动演示';
    setEngineBadge();
  }

  function updateOverlay() {
    const snapshot = state.snapshot;
    if (snapshot && snapshot.game_over) {
      els.overlayTitle.textContent = '这局结束了';
      els.overlayText.textContent =
        `本局 ${formatNumber(snapshot.score)} 分，最大方块 ${formatNumber(snapshot.max_tile)}。`;
      els.overlay.classList.remove('hidden');
    } else {
      els.overlay.classList.add('hidden');
    }
  }

  function updateHeader() {
    const snapshot = state.snapshot;
    if (!snapshot) {
      els.score.textContent = '0';
      els.best.textContent = '0';
      return;
    }
    const ruleset = snapshot.ruleset;
    let best = bestFor(ruleset);
    if (snapshot.score > best) {
      best = snapshot.score;
      bests[ruleset] = best;
      saveBestScores();
    }
    els.score.textContent = formatNumber(snapshot.score);
    els.best.textContent = formatNumber(best);
    els.bestLabel.textContent = `最高 · ${RULESET_LABELS[ruleset] || ruleset}`;
  }

  function tileClassName(exponent) {
    if (!exponent) {
      return 'tile empty';
    }
    return `tile v${Math.min(17, exponent)}`;
  }

  function renderBoard(previousBoard, board, mode = 'move') {
    els.board.classList.remove('undo-flash');
    const fragment = document.createDocumentFragment();
    for (let index = 0; index < BOARD_SIZE; index += 1) {
      const exponent = board[index];
      const cell = document.createElement('div');
      cell.className = 'cell';
      cell.setAttribute('role', 'gridcell');
      const tile = document.createElement('div');
      tile.className = tileClassName(exponent);
      if (exponent > 0) {
        tile.textContent = String(2 ** exponent);
        tile.setAttribute('aria-label', `${formatNumber(2 ** exponent)}`);
        if (mode === 'move' && previousBoard && previousBoard[index] !== exponent) {
          tile.classList.add(exponent > (previousBoard[index] || 0) ? 'merged' : 'new');
        }
      }
      cell.appendChild(tile);
      fragment.appendChild(cell);
    }
    els.board.replaceChildren(fragment);
    if (mode === 'undo') {
      els.board.classList.add('undo-flash');
      window.setTimeout(() => els.board.classList.remove('undo-flash'), UNDO_FLASH_MS);
    }
  }

  function applySnapshot(snapshot, mode = 'move') {
    const previousBoard = state.lastBoard;
    state.snapshot = snapshot;
    state.lastBoard = snapshot.board.slice();
    state.hint = '';
    renderBoard(previousBoard, snapshot.board, mode);
    updateHintBadge();
    updateHeader();
    updateControls();
    updateOverlay();
  }

  function playTone(frequency, duration = 0.07, type = 'sine', gainValue = 0.045) {
    if (!settings.sound) {
      return;
    }
    try {
      const AudioContextClass = window.AudioContext || window.webkitAudioContext;
      if (!AudioContextClass) {
        return;
      }
      if (!audioContext) {
        audioContext = new AudioContextClass();
      }
      if (audioContext.state === 'suspended') {
        void audioContext.resume();
      }
      const oscillator = audioContext.createOscillator();
      const gain = audioContext.createGain();
      oscillator.type = type;
      oscillator.frequency.value = frequency;
      const start = audioContext.currentTime;
      gain.gain.setValueAtTime(gainValue, start);
      gain.gain.exponentialRampToValueAtTime(0.0001, start + duration);
      oscillator.connect(gain);
      gain.connect(audioContext.destination);
      oscillator.start(start);
      oscillator.stop(start + duration);
    } catch {
      // Sound is an enhancement; never let an audio failure affect the game.
    }
  }

  function playMoveSound(scoreGained) {
    if (scoreGained > 0) {
      playTone(420, 0.07, 'triangle', 0.055);
      window.setTimeout(() => playTone(640, 0.085, 'triangle', 0.045), 55);
    } else {
      playTone(250, 0.045, 'sine', 0.028);
    }
  }

  function reportError(error, context) {
    if (error && error.code === 'stale_ai') {
      return;
    }
    const message = error && error.message ? error.message : String(error);
    setStatus(`${context}：${message}`, 'error');
  }

  function request(operation, payload = {}) {
    return new Promise((resolve, reject) => {
      const socket = state.socket;
      if (!socket || socket.readyState !== WebSocket.OPEN) {
        const error = new Error('尚未连接本地引擎');
        error.code = 'disconnected';
        reject(error);
        return;
      }
      const id = state.nextId;
      state.nextId += 1;
      state.pending.set(id, { resolve, reject, operation });
      try {
        socket.send(JSON.stringify({ id, op: operation, payload }));
      } catch (error) {
        state.pending.delete(id);
        reject(error);
      }
    });
  }

  function handleMessage(raw) {
    let message;
    try {
      message = JSON.parse(raw);
    } catch {
      setStatus('收到无法解析的引擎消息。', 'error');
      return;
    }
    const pending = state.pending.get(message.id);
    if (!pending) {
      return;
    }
    state.pending.delete(message.id);
    if (message.ok) {
      pending.resolve(message.result || {});
    } else {
      const error = new Error(message.error?.message || '引擎返回错误');
      error.code = message.error?.code || 'engine_error';
      pending.reject(error);
    }
  }

  function clearAutoTimer() {
    if (state.autoTimer !== null) {
      window.clearTimeout(state.autoTimer);
      state.autoTimer = null;
    }
  }

  function stopAuto(notifyHost = true) {
    const wasAuto = state.auto;
    state.auto = false;
    state.autoGeneration += 1;
    clearAutoTimer();
    state.aiToken += 1;
    state.aiThinking = false;
    updateControls();
    if (notifyHost && wasAuto && state.connected) {
      request('cancel_ai', {}).catch(() => {});
    }
  }

  function scheduleAuto(generation, delay = Number(settings.speed)) {
    clearAutoTimer();
    state.autoTimer = window.setTimeout(() => {
      state.autoTimer = null;
      void autoStep(generation);
    }, delay);
  }

  async function requestAiDirection() {
    if (state.aiThinking || !state.connected || !state.snapshot || state.snapshot.game_over) {
      return null;
    }
    const token = state.aiToken + 1;
    state.aiToken = token;
    state.aiThinking = true;
    updateControls();
    const expectedSeq = state.snapshot.state_seq;
    try {
      const result = await request('ai_move', { strength: els.strength.value });
      if (token !== state.aiToken || !state.snapshot || state.snapshot.state_seq !== expectedSeq) {
        return null;
      }
      return result.direction || null;
    } finally {
      if (token === state.aiToken) {
        state.aiThinking = false;
        updateControls();
      }
    }
  }

  async function autoStep(generation) {
    if (!state.auto || generation !== state.autoGeneration) {
      return;
    }
    const snapshot = state.snapshot;
    if (!snapshot || snapshot.game_over) {
      stopAuto(false);
      return;
    }
    if (state.aiThinking || state.moving) {
      scheduleAuto(generation, 80);
      return;
    }
    const expectedSeq = snapshot.state_seq;
    let direction = null;
    try {
      direction = await requestAiDirection();
    } catch (error) {
      if (error.code !== 'stale_ai') {
        reportError(error, '自动演示失败');
      }
      stopAuto(false);
      return;
    }
    if (
      !direction ||
      !state.auto ||
      generation !== state.autoGeneration ||
      !state.snapshot ||
      state.snapshot.state_seq !== expectedSeq
    ) {
      return;
    }
    state.hint = direction;
    updateHintBadge();
    const moved = await sendMove(direction, { fromAuto: true });
    if (!moved) {
      stopAuto(false);
      return;
    }
    if (state.auto && generation === state.autoGeneration) {
      scheduleAuto(generation);
    }
  }

  function toggleAuto() {
    if (state.auto) {
      stopAuto(true);
      setStatus('已暂停 AI 自动演示。');
      return;
    }
    if (!state.snapshot || state.snapshot.game_over || !state.connected) {
      return;
    }
    state.auto = true;
    state.autoGeneration += 1;
    state.hint = '';
    updateHintBadge();
    updateControls();
    const generation = state.autoGeneration;
    setStatus('AI 自动演示中；可随时暂停或手动操作。');
    scheduleAuto(generation, 0);
  }

  async function sendMove(direction, options = {}) {
    if (!options.fromAuto) {
      stopAuto(true);
    }
    if (!state.connected || !state.snapshot || state.snapshot.game_over || state.moving) {
      return false;
    }
    state.moving = true;
    state.hint = '';
    updateHintBadge();
    updateControls();
    let moved = false;
    try {
      const result = await request('move', { direction });
      moved = Boolean(result.moved);
      if (moved) {
        applySnapshot(result.snapshot, 'move');
        playMoveSound(result.score_gained);
        if (result.snapshot.game_over) {
          setStatus(`本局结束：${formatNumber(result.snapshot.score)} 分，最大方块 ${formatNumber(result.snapshot.max_tile)}。`);
        } else {
          setStatus(`已${DIRECTION_LABELS[direction] || '移动'}。`);
        }
      } else {
        els.board.classList.remove('shake');
        void els.board.offsetWidth;
        els.board.classList.add('shake');
        window.setTimeout(() => els.board.classList.remove('shake'), BOARD_SHAKE_MS);
        setStatus('这个方向走不动。');
      }
    } catch (error) {
      reportError(error, '移动失败');
    } finally {
      state.moving = false;
      updateControls();
    }
    return moved;
  }

  async function handleHint() {
    if (state.aiThinking || state.auto) {
      return;
    }
    state.hint = '';
    updateHintBadge();
    setStatus('AI 正在思考…');
    try {
      const direction = await requestAiDirection();
      if (!direction) {
        return;
      }
      state.hint = direction;
      updateHintBadge();
      setStatus(`AI 建议：${DIRECTION_ARROWS[direction]} ${DIRECTION_LABELS[direction]}`);
    } catch (error) {
      if (error.code !== 'stale_ai') {
        reportError(error, 'AI 提示失败');
      }
    }
  }

  async function handleUndo() {
    if (!state.snapshot || !state.snapshot.can_undo || state.moving) {
      return;
    }
    stopAuto(true);
    state.moving = true;
    state.hint = '';
    updateHintBadge();
    updateControls();
    try {
      const result = await request('undo', {});
      if (result.undone) {
        applySnapshot(result.snapshot, 'undo');
        playTone(310, 0.07, 'sine', 0.04);
        setStatus('已撤销一步。');
      } else {
        setStatus('没有可撤销的步骤。');
      }
    } catch (error) {
      reportError(error, '撤销失败');
    } finally {
      state.moving = false;
      updateControls();
    }
  }

  async function startNewGame() {
    stopAuto(false);
    state.moving = false;
    state.hint = '';
    updateHintBadge();
    setStatus('正在开始新的一局…');
    request('cancel_ai', {}).catch(() => {});
    try {
      const result = await request('new_game', { difficulty: els.difficulty.value });
      applySnapshot(result.snapshot, 'new');
      setStatus(`新的一局 · ${RULESET_LABELS[result.snapshot.ruleset] || result.snapshot.ruleset} · seed ${result.seed}`, 'success');
      updateControls();
    } catch (error) {
      reportError(error, '新游戏失败');
    }
  }

  function scheduleReconnect() {
    if (state.reconnectTimer !== null) {
      return;
    }
    state.reconnectTimer = window.setTimeout(() => {
      state.reconnectTimer = null;
      connectSocket();
    }, 1400);
  }

  function connectSocket() {
    if (state.socket) {
      return;
    }
    state.connecting = true;
    setEngineBadge();
    setStatus('正在连接本地引擎…');
    let socket;
    try {
      const protocol = window.location.protocol === 'https:' ? 'wss:' : 'ws:';
      socket = new WebSocket(`${protocol}//${window.location.host}/ws`);
    } catch (error) {
      state.connecting = false;
      reportError(error, '连接失败');
      setEngineBadge();
      scheduleReconnect();
      return;
    }
    state.socket = socket;
    socket.addEventListener('open', () => {
      if (state.socket !== socket) {
        return;
      }
      state.connecting = false;
      state.connected = true;
      setEngineBadge();
      setStatus('已连接本地引擎。', 'success');
      void startNewGame();
    });
    socket.addEventListener('message', (event) => handleMessage(event.data));
    socket.addEventListener('close', () => {
      if (state.socket !== socket) {
        return;
      }
      state.socket = null;
      state.connected = false;
      state.connecting = false;
      state.moving = false;
      state.aiThinking = false;
      state.aiToken += 1;
      stopAuto(false);
      for (const pending of state.pending.values()) {
        const error = new Error('与本地引擎的连接已断开');
        error.code = 'disconnected';
        pending.reject(error);
      }
      state.pending.clear();
      updateControls();
      setStatus('与本地引擎断开，正在自动重连…', 'error');
      scheduleReconnect();
    });
    socket.addEventListener('error', () => {
      if (state.socket === socket) {
        setStatus('本地引擎连接异常。', 'error');
      }
    });
  }

  function directionFromKey(event) {
    const key = event.key.toLowerCase();
    if (key === 'arrowup' || key === 'w' || key === 'k') {
      return 'up';
    }
    if (key === 'arrowdown' || key === 's' || key === 'j') {
      return 'down';
    }
    if (key === 'arrowleft' || key === 'a' || key === 'h') {
      return 'left';
    }
    if (key === 'arrowright' || key === 'd' || key === 'l') {
      return 'right';
    }
    return null;
  }

  function setupPointerSwipe() {
    let start = null;
    els.board.addEventListener('pointerdown', (event) => {
      if (event.pointerType === 'mouse' && event.button !== 0) {
        return;
      }
      start = { x: event.clientX, y: event.clientY, id: event.pointerId };
      try {
        els.board.setPointerCapture(event.pointerId);
      } catch {
        // Pointer capture is best-effort.
      }
    });
    els.board.addEventListener('pointerup', (event) => {
      if (!start || start.id !== event.pointerId) {
        return;
      }
      const dx = event.clientX - start.x;
      const dy = event.clientY - start.y;
      start = null;
      const threshold = 30;
      if (Math.max(Math.abs(dx), Math.abs(dy)) < threshold) {
        return;
      }
      if (Math.abs(dx) > Math.abs(dy)) {
        void sendMove(dx > 0 ? 'right' : 'left');
      } else {
        void sendMove(dy > 0 ? 'down' : 'up');
      }
    });
    els.board.addEventListener('pointercancel', () => {
      start = null;
    });
  }

  function setupEvents() {
    els.newGame.addEventListener('click', () => void startNewGame());
    els.overlayNew.addEventListener('click', () => void startNewGame());
    els.hint.addEventListener('click', () => void handleHint());
    els.auto.addEventListener('click', toggleAuto);
    els.undo.addEventListener('click', () => void handleUndo());
    els.difficulty.addEventListener('change', () => {
      settings.difficulty = els.difficulty.value;
      saveSettings();
      void startNewGame();
    });
    els.strength.addEventListener('change', () => {
      settings.strength = els.strength.value;
      saveSettings();
    });
    els.speed.addEventListener('change', () => {
      settings.speed = els.speed.value;
      saveSettings();
    });
    els.sound.addEventListener('change', () => {
      settings.sound = els.sound.checked;
      saveSettings();
      if (settings.sound) {
        playTone(560, 0.05, 'sine', 0.035);
      }
    });
    for (const button of document.querySelectorAll('.dpad-btn')) {
      button.addEventListener('click', () => void sendMove(button.dataset.dir));
    }
    window.addEventListener('keydown', (event) => {
      if (event.ctrlKey || event.metaKey || event.altKey) {
        return;
      }
      if (event.target instanceof Element && event.target.closest('select, input, textarea')) {
        return;
      }
      const direction = directionFromKey(event);
      if (!direction) {
        return;
      }
      event.preventDefault();
      if (!event.repeat) {
        void sendMove(direction);
      }
    });
    setupPointerSwipe();
  }

  function initialize() {
    applySettingsToControls();
    renderBoard(null, new Array(BOARD_SIZE).fill(0), 'init');
    updateHintBadge();
    setEngineBadge();
    setupEvents();
    connectSocket();
  }

  initialize();
})();
