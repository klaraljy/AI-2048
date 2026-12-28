// AI-2048-2 传输层。
//
// 旧版 UI 的渲染、动画、音效与输入代码保持不变；本文件只替换“怎么连引擎”：
// 页面与本地 ai2048-host 通过同源 WebSocket 通信，所有规则/走子/生成/撤销/AI
// 都在 C++ 的 GameSession 中完成。这里不保留旧 JS 规则，也不做本地降级。

const DEFAULT_AI_TIMEOUT_MS = 120000;

export class HostTransport {
  constructor(url, timeoutMs = DEFAULT_AI_TIMEOUT_MS) {
    this.url = url;
    this.timeoutMs = timeoutMs;
    this.name = 'websocket';
    this.description = `C++ 引擎（${url}）`;
    this.socket = null;
    this.nextId = 1;
    this.pending = new Map();
    this.config = null;
    this.onDisconnect = null;
  }

  static defaultUrl() {
    const protocol = window.location.protocol === 'https:' ? 'wss:' : 'ws:';
    return `${protocol}//${window.location.host}/ws`;
  }

  connect() {
    return new Promise((resolve, reject) => {
      let settled = false;
      const timer = setTimeout(() => {
        if (settled) return;
        settled = true;
        reject(new Error(`连接 ${this.url} 超时`));
      }, 2500);

      let socket;
      try {
        socket = new WebSocket(this.url);
      } catch (error) {
        clearTimeout(timer);
        settled = true;
        reject(error);
        return;
      }

      socket.addEventListener('open', () => {
        if (settled) return;
        settled = true;
        clearTimeout(timer);
        this.socket = socket;
        resolve();
      });

      socket.addEventListener('error', () => {
        if (settled) return;
        settled = true;
        clearTimeout(timer);
        reject(new Error(`无法连接 ${this.url}`));
      });

      socket.addEventListener('message', (event) => {
        let envelope;
        try {
          envelope = JSON.parse(event.data);
        } catch {
          return;
        }
        const handlers = this.pending.get(envelope.id);
        if (!handlers) return;
        this.pending.delete(envelope.id);
        if (envelope.ok) {
          handlers.resolve(envelope.result || {});
        } else {
          const info = envelope.error || {};
          const error = new Error(info.message || '引擎返回错误');
          error.code = info.code || 'engine_error';
          handlers.reject(error);
        }
      });

      socket.addEventListener('close', () => {
        if (this.socket === socket) this.socket = null;
        for (const [, handlers] of this.pending) {
          handlers.reject(new Error('与引擎的连接已断开'));
        }
        this.pending.clear();
        if (typeof this.onDisconnect === 'function') {
          try {
            this.onDisconnect();
          } catch {
            // 通知错误不覆盖原来的断开原因。
          }
        }
      });
    });
  }

  setRequestTimeout(ms) {
    if (Number.isFinite(ms) && ms > 0) {
      this.timeoutMs = Math.max(ms, DEFAULT_AI_TIMEOUT_MS);
    }
  }

  _post(op, payload = {}) {
    if (!this.socket || this.socket.readyState !== WebSocket.OPEN) {
      return Promise.reject(new Error('与引擎的连接不可用'));
    }
    return new Promise((resolve, reject) => {
      const id = this.nextId++;
      const timer = setTimeout(() => {
        if (!this.pending.has(id)) return;
        this.pending.delete(id);
        reject(new Error('引擎响应超时'));
      }, this.timeoutMs);
      this.pending.set(id, {
        resolve: (value) => {
          clearTimeout(timer);
          resolve(value);
        },
        reject: (error) => {
          clearTimeout(timer);
          reject(error);
        },
      });
      this.socket.send(JSON.stringify({ id, op, payload }));
    });
  }

  // 旧 UI 在“AI 强度”变化时会调用 configure。真正的强度随每次 ai_move 一起发送；
  // 这里只记住 UI 选择并兼容旧调用。难度由 new_game 决定，绝不发送给 AI 当概率。
  async configure(config) {
    this.config = config || {};
  }

  strength() {
    if (this.config && typeof this.config.strength === 'string') {
      return this.config.strength;
    }
    return 'normal';
  }

  async newGame({ seed, difficulty }) {
    const payload = { difficulty };
    if (seed !== undefined && seed !== null) payload.seed = String(seed);
    return this._post('new_game', payload);
  }

  async restoreGame({ seed, difficulty, moves }) {
    return this._post('restore_game', {
      seed: String(seed),
      difficulty,
      moves: String(moves),
    });
  }

  async move(direction) {
    return this._post('move', { direction });
  }

  async undo() {
    return this._post('undo', {});
  }

  async bestMove() {
    const result = await this._post('ai_move', { strength: this.strength() });
    return { move: result.direction || null, debugInfo: result };
  }

  destroy() {
    if (this.socket) {
      try {
        this.socket.close();
      } catch {
        // 已经断开就无所谓。
      }
      this.socket = null;
    }
  }
}

// Android APK 的 JNI 桥。请求/响应 JSON 与桌面 WebSocket 完全相同，只换发送方式；
// 同一个 C++ GameSession 处理全部规则、生成与 AI。
export class NativeHostTransport {
  constructor(timeoutMs = DEFAULT_AI_TIMEOUT_MS) {
    this.timeoutMs = timeoutMs;
    this.name = 'native';
    this.description = 'Android JNI（同一个 C++ GameSession）';
    this.nextId = 1;
    this.pending = new Map();
    this.config = null;
  }

  connect() {
    return Promise.resolve();
  }

  setRequestTimeout(ms) {
    if (Number.isFinite(ms) && ms > 0) {
      this.timeoutMs = Math.max(ms, DEFAULT_AI_TIMEOUT_MS);
    }
  }

  _post(op, payload = {}) {
    const bridge = window.AI2048Native;
    if (!bridge || typeof bridge.send !== 'function') {
      return Promise.reject(new Error('原生引擎不可用'));
    }
    return new Promise((resolve, reject) => {
      const id = this.nextId++;
      const timer = setTimeout(() => {
        if (!this.pending.has(id)) return;
        this.pending.delete(id);
        reject(new Error('引擎响应超时'));
      }, this.timeoutMs);
      this.pending.set(id, {
        resolve: (value) => {
          clearTimeout(timer);
          resolve(value);
        },
        reject: (error) => {
          clearTimeout(timer);
          reject(error);
        },
      });
      try {
        bridge.send(JSON.stringify({ id, op, payload }));
      } catch (error) {
        clearTimeout(timer);
        this.pending.delete(id);
        reject(error);
      }
    });
  }

  handleResponse(raw) {
    let envelope;
    try {
      envelope = JSON.parse(raw);
    } catch {
      return;
    }
    const handlers = this.pending.get(envelope.id);
    if (!handlers) return;
    this.pending.delete(envelope.id);
    if (envelope.ok) {
      handlers.resolve(envelope.result || {});
    } else {
      const info = envelope.error || {};
      const error = new Error(info.message || '引擎返回错误');
      error.code = info.code || 'engine_error';
      handlers.reject(error);
    }
  }

  async configure(config) {
    this.config = config || {};
  }

  strength() {
    if (this.config && typeof this.config.strength === 'string') {
      return this.config.strength;
    }
    return 'normal';
  }

  async newGame({ seed, difficulty }) {
    const payload = { difficulty };
    if (seed !== undefined && seed !== null) payload.seed = String(seed);
    return this._post('new_game', payload);
  }

  async restoreGame({ seed, difficulty, moves }) {
    return this._post('restore_game', {
      seed: String(seed),
      difficulty,
      moves: String(moves),
    });
  }

  async move(direction) {
    return this._post('move', { direction });
  }

  async undo() {
    return this._post('undo', {});
  }

  async bestMove() {
    const result = await this._post('ai_move', { strength: this.strength() });
    return { move: result.direction || null, debugInfo: result };
  }

  destroy() {
    this.pending.clear();
  }
}

/**
 * 页面只连接同一个 host。连不上时直接报错，不创建本地 JS 规则/AI 回退。
 * 返回形状保留旧 main.js 的调用约定，方便把 UI 改动限制在状态胶水层。
 */
export async function createTransport({ engineUrl = null, requestTimeoutMs } = {}) {
  const bridge = window.AI2048Native;
  if (bridge && typeof bridge.send === 'function') {
    const native = new NativeHostTransport(requestTimeoutMs || DEFAULT_AI_TIMEOUT_MS);
    window.__ai2048NativeOnMessage = (raw) => native.handleResponse(raw);
    await native.connect();
    return { transport: native, degraded: false, reason: null, source: 'native' };
  }
  const url = engineUrl || HostTransport.defaultUrl();
  const transport = new HostTransport(url, requestTimeoutMs || DEFAULT_AI_TIMEOUT_MS);
  try {
    await transport.connect();
  } catch (error) {
    transport.destroy();
    throw error;
  }
  return { transport, degraded: false, reason: null, source: 'websocket' };
}
