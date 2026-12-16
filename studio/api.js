import { tr } from './i18n.js';
// All sound, including keyboard previews, comes from the same executable.
export const $ = (id) => document.getElementById(id);
export const clone = (obj) => structuredClone(obj);
export const clamp = (x, a, b) => Math.max(a, Math.min(b, x));
export const round = (x, precision = 4) => Number(x.toFixed(precision));
export const pitchName = (n) =>
  ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B'][n % 12] + (Math.floor(n / 12) - 1);
export function midi(v) {
  if (typeof v === 'number') return v;
  if (v === 'x') return 60;
  const m = /^([A-G])([#b]?)([0-8])$/.exec(v);
  return m
    ? 12 * (+m[3] + 1) +
        [0, 2, 4, 5, 7, 9, 11]['CDEFGAB'.indexOf(m[1])] +
        (m[2] === '#' ? 1 : m[2] === 'b' ? -1 : 0)
    : 60;
}
export const colors = [
  '#89e7bf',
  '#f6bf77',
  '#a8b1ff',
  '#f8988b',
  '#86cff0',
  '#d2a0ee',
  '#cbd98d',
  '#ef92c3',
];

export function status(msg, style = '') {
  $('status').className = style;
  $('status').textContent = msg;
}
export async function request(command, body, audio = false) {
  const response = await fetch('/api/' + command, {
    method: 'POST',
    headers: {
      'Content-Type': command === 'import' ? 'audio/midi' : 'application/json',
      'X-Studio-Key': document.querySelector('[name=studio-key]').content,
    },
    body: typeof body === 'string' || body instanceof ArrayBuffer ? body : JSON.stringify(body),
  });
  if (!response.ok) {
    const result = await response.json();
    const e = result.error;
    const where = e.path || (e.byte != null ? 'byte ' + e.byte : e.code);
    throw new Error(where + '  ·  ' + e.message);
  }
  return audio ? response.blob() : response.json();
}
export function download(blob, name) {
  const a = document.createElement('a');
  a.href = URL.createObjectURL(blob);
  a.download = name.replace(/[<>:"/\\|?*\x00-\x1f]/g, '_');
  a.click();
  setTimeout(() => URL.revokeObjectURL(a.href), 60000);
}
export function saveJSON(obj, name) {
  download(new Blob([JSON.stringify(obj, null, 2) + '\n'], { type: 'application/json' }), name + '.json');
}
export function el(tag, cls = '', text = '') {
  const node = document.createElement(tag);
  if (cls) node.className = cls;
  if (text !== '') node.textContent = text;
  return node;
}
export function button(label, run, cls = '', title = '') {
  const b = el('button', cls, label);
  b.onclick = run;
  if (title) b.title = title;
  return b;
}
export function options(select, pairs, value) {
  const entries = pairs.map((p) => (typeof p === 'string' ? new Option(p, p) : new Option(p[1], p[0])));
  select.replaceChildren(...entries);
  select.value = value;
  return select;
}
export function choose(label, pairs, value, action) {
  const wrapper = el('label', '', label);
  const sel = options(el('select'), pairs, value);
  sel.onchange = () => action(sel.value);
  wrapper.append(sel);
  return wrapper;
}
export function numeric(label, value, min, max, step, change) {
  const wrapper = el('label', '', label),
    field = el('input');
  Object.assign(field, { type: 'number', min, max, step, value });
  field.onchange = () => {
    if (!field.value || !Number.isFinite(field.valueAsNumber)) {
      field.value = value;
      return;
    }
    change(clamp(field.valueAsNumber, min, max));
  };
  wrapper.append(field);
  return wrapper;
}
export function slider(label, value, min, max, step, change, suffix = '', live = null) {
  const wrapper = el('label', 'knob'),
    title = el('span', '', label);
  const output = el('output'),
    field = el('input');
  Object.assign(field, { type: 'range', min, max, step, value });
  field.setAttribute('aria-label', label);
  const display = () => {
    output.textContent = round(+field.value, 3) + suffix;
  };
  field.oninput = () => {
    display();
    if (live) live(+field.value);
  };
  field.onchange = () => change(+field.value);
  display();
  title.append(output);
  wrapper.append(title, field);
  return wrapper;
}
export function canvasContext(canvas, w, h) {
  const dpr = Math.min(devicePixelRatio || 1, 2);
  canvas.width = Math.round(w * dpr);
  canvas.height = Math.round(h * dpr);
  const ctx = canvas.getContext('2d');
  ctx.scale(dpr, dpr);
  return ctx;
}

let context = null;
export function unlock() {
  context ??= new AudioContext({ latencyHint: 'interactive' });
  if (context.state === 'suspended') context.resume();
  return context;
}

const notes = new Map();
let lastVoice = null,
  auditionId = 0;
export async function audition(score, part, n, drum, note = null) {
  const token = ++auditionId;
  const ac = unlock();
  const timbre = {
    id: part.id,
    instrument: part.instrument,
    room: part.room ?? 0.11,
    velocity: part.velocity ?? 1,
    tone: part.tone ?? 0.5,
    width: part.width ?? 0.75,
    notes: [[0, drum ? 'x' : n, 1.65, note?.[3] ?? 0.78, note?.[4] ?? 'normal']],
    expression: note?.[5] ?? part.expression,
    inserts: part.inserts,
  };
  if (part.patch) timbre.patch = part.patch;
  const spec = {
    version: 1,
    beats: 1.75,
    bpm: 120,
    seed: score.seed ?? 1,
    tail: 0.95,
    parts: [timbre],
    performance: score.performance,
    tuning_cents: score.tuning_cents,
    temperament: score.temperament,
    a4: score.a4,
  };
  const key = JSON.stringify(spec);
  if (!notes.has(key)) {
    if (notes.size >= 32) notes.delete(notes.keys().next().value);
    notes.set(
      key,
      request('key', spec, true)
        .then((b) => b.arrayBuffer())
        .then((b) => ac.decodeAudioData(b))
    );
  }
  try {
    const buf = await notes.get(key);
    if (token !== auditionId) return;
    const source = ac.createBufferSource(),
      gain = ac.createGain();
    source.buffer = buf;
    source.connect(gain).connect(ac.destination);
    gain.gain.value = 0.49;
    if (lastVoice) lastVoice.gain.setTargetAtTime(0, ac.currentTime, 0.068);
    lastVoice = gain;
    source.start();
  } catch (err) {
    notes.delete(key);
    status(err.message, 'bad');
  }
}

export class Player {
  constructor(draw) {
    this.draw = draw;
    this.cacheKey = '';
    this.blob = null;
    this.audio = new Audio();
    this.token = 0;
    this.startAt = 0;
    this.playing = false;
    this.audio.onended = () => {
      this.stop();
      status(tr('再生しました'));
    };
    this.audio.onplay = () => this.tick();
  }
  tick() {
    if (!this.playing) return;
    this.draw(this.audio.currentTime);
    requestAnimationFrame(() => this.tick());
  }
  seek(seconds) {
    this.startAt = Math.max(0, seconds);
    if (this.playing && this.audio.readyState) this.audio.currentTime = this.startAt;
    this.draw(this.startAt);
  }
  stop(reset = true) {
    ++this.token;
    this.audio.pause();
    this.playing = false;
    $('listen').querySelector('use').setAttribute('href', '#play');
    $('listen').setAttribute('aria-label', tr('再生'));
    if (reset) this.startAt = 0;
    this.draw(this.startAt);
  }
  async render(score) {
    const key = JSON.stringify(score);
    if (key === this.cacheKey && this.blob) return this.blob;
    const out = await request('render', key, true);
    this.cacheKey = key;
    this.blob = out;
    return out;
  }
  async play(score) {
    if (this.playing) {
      this.stop();
      status(tr('停止しました'));
      return;
    }
    const token = ++this.token;
    this.playing = true;
    $('listen').querySelector('use').setAttribute('href', '#stop');
    $('listen').setAttribute('aria-label', tr('停止'));
    status(tr('音を合成しています…'), 'busy');
    try {
      const data = await this.render(score);
      if (token !== this.token) return;
      if (this.url) URL.revokeObjectURL(this.url);
      this.url = URL.createObjectURL(data);
      this.audio.src = this.url;
      this.audio.loop = !!score.loop;
      this.audio.currentTime = this.startAt;
      await this.audio.play();
      if (token === this.token) status(tr('再生中　·　スペースキーで停止'));
    } catch (err) {
      if (token === this.token) {
        this.stop();
        status(err.message, 'bad');
      }
    }
  }
}
