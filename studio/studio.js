import { tr, bindLanguage, displayCatalog } from './i18n.js';
import {
  $,
  el,
  clone,
  options,
  slider,
  button,
  status,
  round,
  clamp,
  request,
  saveJSON,
  canvasContext,
  pitchName,
  colors,
  Player,
  audition,
  download,
} from './api.js';
import { openRevision } from './revision.js';
import { barLines, secondsAt, beatAt } from './conductor.js';
import { Roll } from './roll.js';
import { soundPanel, motionPanel } from './patch.js';

import { browse, composer, rememberBrief, freshSeed, prepareTuning, applyTuning } from './library.js';
import { expressionEditor, adaptExpressions } from './expression.js';
import { effectPanel } from './effects.js';

const labels = {};
const patterns = {
  get hold() { return tr('和音'); },
  get comp() { return tr('ジャズ伴奏'); },
  get bossa() { return tr('ボサノバ'); },
  get waltz() { return tr('ワルツ'); },
  get arp() { return tr('分散和音'); },
  get ripple() { return tr('16分分散'); },
  get strum() { return tr('ストローク'); },
  get root() { return tr('ルート'); },
  get bass() { return tr('ベース'); },
  get walk() { return tr('ウォーキング'); },
  get power() { return tr('パワーコード'); },
  get stabs() { return tr('短い和音'); },
  get pedal() { return tr('刻みベース'); },
  get push() { return tr('先取りベース'); },
  get ostinato() { return tr('反復ベース'); },
  get four() { return tr('4つ打ち'); },
  get backbeat() { return tr('裏拍'); },
  get offbeat() { return tr('オフビート'); },
  get eighths() { return tr('8分刻み'); },
  get sixteenths() { return tr('16分刻み'); },
  get skip() { return tr('シンコペーション'); },
  get clave() { return tr('クラーベ'); },
  get swing_ride() { return tr('ライド'); },
  get brushes() { return tr('ブラシ'); },
};
const keyboard = 'awsedftgyhujkolp;';
let library,
  bank,
  score,
  expanded,
  index = 0,
  tab = 'notes',
  revision = 0,
  editable = null;
let selectedBeat = 0,
  octave = 3,
  stepInput = false,
  lastSaved = '',
  lastGood,
  busy = false;
let muted = new Set(),
  solo = new Set();
const undo = [],
  redo = [];
const player = new Player(showPosition);
const current = () => score.parts[index];
const expandedPart = () => expanded.score.parts[index];
const drum = (id) => bank.instruments.find((x) => x.id === id)?.drum;
const isMuted = (id) => muted.has(id) || (solo.size > 0 && !solo.has(id));
const snapshot = () => ({ score: clone(score), index });
const checkDirty = () => JSON.stringify(score) !== lastSaved || hasDraft();
const hasDraft = () => tab === 'json' && editable !== null && $('json').value !== editable;
const roll = new Roll({
  change: (notes) => adjustPart({ notes }, false),
  play: preview,
  expression: (i) => editExpression(i),
  curve: (n) => {
    const shape = n[5] ?? current().expression;
    return typeof shape === 'string' ? bank.expression.presets[shape] : shape;
  },
  seek: (beat) => seekBeat(beat),
  expand: () => expandPart(),
});

function showError(err) {
  status(err.message || String(err), 'bad');
}
function push(history, item) {
  history.push(item);
  if (history.length > 48) history.shift();
}
function updateHistory() {
  $('back').disabled = undo.length === 0;
  $('forward').disabled = redo.length === 0;
}
function resetPreview() {
  muted.clear();
  solo.clear();
  stepInput = false;
  selectedBeat = 0;
  $('record').classList.remove('active');
}

// Apply edits transactionally. The engine is also the authoritative parser
// for the UI, so invalid input never replaces the last playable score.
async function accept(next, opts = {}) {
  const tag = ++revision;
  if (player.playing) player.stop();
  const previous = lastGood;
  score = next.score;
  index = clamp(next.index, 0, score.parts.length - 1);
  busy = true;
  try {
    const result = opts.checked || (await request('arrange', score));
    if (tag !== revision) return false;
    expanded = result;
    if (opts.history !== false && previous) {
      push(undo, previous);
      redo.length = 0;
    }
    if (opts.reset) resetPreview();
    const ids = new Set(score.parts.map((p) => p.id));
    for (const collection of [muted, solo])
      for (const id of collection) if (!ids.has(id)) collection.delete(id);
    lastGood = snapshot();
    if (opts.save) lastSaved = JSON.stringify(score);
    if (opts.refresh !== false) show(!!opts.focus);
    else {
      updateHistory();
      overview();
      tracks();
    }
    status(opts.msg || tr('楽譜を確認しました　·　') + expanded.events + tr(' 音'));
    return true;
  } catch (err) {
    if (tag !== revision) return false;
    if (previous) {
      score = clone(previous.score);
      index = previous.index;
      if (tab !== 'json') show(false);
    }
    showError(err);
    return false;
  } finally {
    if (tag === revision) busy = false;
  }
}
function edit(fn, opts = {}) {
  if (hasDraft()) {
    status(tr('先に JSON を反映するか破棄してください。'), 'bad');
    return;
  }
  const next = snapshot();
  fn(next.score, next);
  return accept(next, opts);
}
function adjustPart(fields, rebuild = true) {
  return edit((s) => Object.assign(s.parts[index], fields), { refresh: rebuild });
}
function timeText(seconds) {
  const tenth = Math.floor(Math.max(0, seconds) * 10);
  return (
    Math.floor(tenth / 600) + ':' + String(Math.floor(tenth / 10) % 60).padStart(2, '0') + '.' + (tenth % 10)
  );
}
function showPosition(seconds) {
  if (!score || !expanded) return;
  const beat = Math.min(score.beats, beatAt(score, seconds));
  $('time').textContent = timeText(seconds);
  $('marker').style.left = Math.min(99.9, (100 * beat) / score.beats) + '%';
  roll.cursor(beat, player.playing || stepInput);
}
function seekBeat(at) {
  selectedBeat = clamp(at, 0, score.beats);
  player.seek(Math.min(expanded.seconds - 0.001, secondsAt(score, selectedBeat)));
  $('position').textContent = 'BEAT  ' + round(selectedBeat, 3);
}
function overview() {
  if (!expanded) return;
  const cv = $('map'),
    w = cv.clientWidth,
    h = cv.clientHeight;
  if (!w || !h) return;
  const c = canvasContext(cv, w, h);
  const volumes = new Float64Array(w);
  for (const p of expanded.score.parts) {
    if (isMuted(p.id)) continue;
    for (const [at, key, d, v] of p.notes) {
      const x = Math.floor((at * w) / score.beats),
        length = Math.max(1, Math.ceil((d * w) / score.beats));
      for (let i = 0; i < length && x + i < w; i++) volumes[x + i] += v * Math.exp((-2 * i) / length);
    }
  }
  const max = Math.max(...volumes, 1);
  c.fillStyle = '#303c42';
  for (const t of barLines(score)) c.fillRect(Math.floor((t * w) / score.beats), 0, 1, h);
  c.fillStyle = '#79d8b2';
  for (let x = 1; x < w; x += 3) {
    const amp = (h - 7) * Math.sqrt(volumes[x] / max);
    c.fillRect(x, Math.round((h - amp) / 2), 2, Math.max(1, amp));
  }
}
function tracks() {
  const list = $('parts'),
    rows = [];
  $('partCount').textContent = score.parts.length;
  score.parts.forEach((p, i) => {
    const box = el('div', 'track' + (i === index ? ' selected' : '') + (isMuted(p.id) ? ' dimmed' : ''));
    box.style.setProperty('--track', colors[i % colors.length]);
    const pick = button(p.id, () => select(i), 'identity');
    const preset = typeof p.patch === 'string' ? p.patch : p.patch?.preset;
    pick.append(
      el(
        'small',
        '',
        (bank.synth.info[preset]?.label_ja || labels[p.instrument]) +
          '  ·  ' +
          expanded.score.parts[i].notes.length +
          tr(' 音')
      )
    );
    pick.title = p.id + ' / ' + p.instrument;
    box.onclick = (e) => {
      if (e.target === box) select(i);
    };
    box.append(pick);
    for (const [name, set, title] of [
      ['M', muted, tr('消音')],
      ['S', solo, tr('ソロ')],
    ]) {
      const toggle = button(
        name,
        () => {
          if (set.has(p.id)) set.delete(p.id);
          else set.add(p.id);
          if (name === 'S' && set.has(p.id)) muted.delete(p.id);
          onMonitorChange();
        },
        'switch' + (set.has(p.id) ? ' on' : ''),
        title + tr('（試聴のみ）')
      );
      toggle.setAttribute('aria-pressed', set.has(p.id));
      box.append(toggle);
    }
    rows.push(box);
  });
  list.replaceChildren(...rows);
  $('remove').disabled = score.parts.length === 1;
  $('add').disabled = $('duplicate').disabled = score.parts.length >= 32;
}
function onMonitorChange() {
  tracks();
  overview();
  if (player.playing) {
    const wasAt = player.audio.currentTime;
    player.stop();
    player.seek(wasAt);
    listen();
  } else status(tr('M・S は試聴専用です。保存・書き出しには全パートを使います。'));
}
function select(i) {
  if (busy || hasDraft()) {
    status(tr('先に編集を確定してください。'), 'bad');
    return;
  }
  index = i;
  if (lastGood) lastGood.index = i;
  if (tab === 'json') tab = 'notes';
  show(true);
}
function show(focus) {
  const p = current(),
    flat = expandedPart(),
    isDrum = drum(p.instrument);
  document.documentElement.style.setProperty('--selected', colors[index % colors.length]);
  $('title').value = score.title || '';
  $('bpm').value = score.bpm;
  $('beats').value = score.beats;
  $('repeat').classList.toggle('active', !!score.loop);
  $('repeat').setAttribute('aria-pressed', !!score.loop);
  $('length').textContent = '/ ' + timeText(expanded.seconds);
  $('quality').textContent = expanded.sample_rate / 1000 + ' kHz  ·  24 bit  ·  STEREO';
  $('partId').value = p.id;
  $('sound').value = p.instrument;
  const tag = typeof p.patch === 'string' ? p.patch : p.patch?.preset;
  $('browse').title = (bank.synth.info[tag]?.label_ja || labels[p.instrument]) + tr('　/　音色を探す');
  $('partGesture').classList.toggle('active', !!p.expression && p.expression !== 'plain');
  $('chords').value = (score.chords || []).map(([t, ch]) => t + ' ' + ch).join(' | ');
  const choices = bank.patterns.filter((x) => (x.type === 'drums') === isDrum);
  options($('pattern'), [['', tr('手入力')], ...choices.map((x) => [x.id, patterns[x.id]])], p.pattern || '');
  $('register').hidden = !p.pattern || isDrum;
  $('octave').value = p.octave ?? (choices.find((x) => x.id === p.pattern)?.type === 'bass' ? 2 : 3);
  const volume = (key, title, min, max, step, suffix = '') => {
    const automated = !!p.automation?.[key]?.length;
    const control = slider(
      title + (automated ? ' *' : ''),
      flat[key],
      min,
      max,
      step,
      (v) => adjustPart({ [key]: v }, false),
      suffix
    );
    if (automated) {
      control.querySelector('input').disabled = true;
      control.title = tr('「音の変化」で設定中です。');
    }
    return control;
  };
  $('mixer').replaceChildren(
    volume('gain_db', tr('音量'), -60, 12, 0.5, ' dB'),
    volume('pan', tr('左右'), -1, 1, 0.01),
    volume('room', tr('残響'), 0, 1, 0.01),
    volume('delay', tr('遅延'), 0, 1, 0.01)
  );
  tracks();
  updateHistory();
  overview();
  showTab(focus);
  if (focus) $('parts').querySelector('.selected')?.scrollIntoView({ block: 'nearest', inline: 'nearest' });
  $('keyName').textContent = isDrum ? 'DRUM' : p.instrument;
  $('record').disabled = tab !== 'notes' || roll.locked;
  if ($('record').disabled) {
    stepInput = false;
    $('record').classList.remove('active');
  }
  if (!player.playing) seekBeat(Math.min(selectedBeat, score.beats));
}
function showTab(focus) {
  document.querySelectorAll('[data-tab]').forEach((b) => {
    const active = b.dataset.tab === tab;
    b.classList.toggle('current', active);
    $(b.dataset.tab + 'Tab').hidden = !active;
  });
  $('partSettings').hidden = tab === 'json';
  if (tab === 'notes')
    roll.set(
      score,
      current(),
      expandedPart(),
      colors[index % colors.length],
      drum(current().instrument),
      focus
    );
  else if (tab === 'sound')
    soundPanel(current(), expandedPart(), bank.synth, adjustPart, (name) => setInstrument('synth', name));
  else if (tab === 'fx') effectPanel(current(), expandedPart(), bank.inserts, adjustPart);
  else if (tab === 'motion') motionPanel(current(), expandedPart(), score, bank.synth, adjustPart);
  else {
    editable = JSON.stringify(score, null, 2);
    $('json').value = editable;
  }
}
function expandPart() {
  const part = clone(expandedPart());
  part.swing = 0;
  part.humanize_ms = 0;
  edit(
    (s) => {
      s.parts[index] = part;
    },
    { focus: true, msg: tr('選択中のパートを音符に展開しました。') }
  );
}
function nextId() {
  let n = 1;
  while (score.parts.some((p) => p.id === 'part' + n)) n++;
  return 'part' + n;
}
function addPart(copy) {
  const p = copy
    ? clone(current())
    : { instrument: 'piano', notes: [[0, 'C4', Math.min(1, score.beats), 0.75]] };
  p.id = nextId();
  edit(
    (s, next) => {
      s.parts.push(p);
      next.index = s.parts.length - 1;
    },
    { focus: true }
  );
}
function setInstrument(name, preset = 'fm_keys') {
  const opts = { focus: true };
  return edit((s) => {
    const p = s.parts[index],
      changed = drum(p.instrument) !== drum(name);
    p.instrument = name;
    if (drum(name)) delete p.program;
    if (name === 'synth') p.patch = preset;
    else {
      delete p.patch;
      if (p.automation) for (const k of ['cutoff', 'resonance', 'macro1', 'macro2']) delete p.automation[k];
    }
    if (changed) {
      delete p.octave;
      delete p.phrases;
      delete p.transpose;
      if (p.pattern) p.pattern = drum(name) ? 'four' : 'arp';
      else p.notes.forEach((n) => (n[1] = drum(name) ? 'x' : 'C4'));
      if (p.pattern && !drum(name)) s.chords ??= [[0, 'C']];
    }
    const dropped = adaptExpressions(bank, p);
    if (dropped || changed)
      opts.msg =
        tr('音色を変更しました。') +
        (changed ? tr('音符の種類を変更。') : '') +
        (dropped ? tr('非対応の表現を ') + dropped + tr(' 件調整。') : '') +
        tr('元に戻すには Ctrl+Z。');
  }, opts);
}
function editExpression(noteIndex = null) {
  if (busy || hasDraft()) return;
  const note = noteIndex === null ? null : current().notes[noteIndex];
  expressionEditor(bank, score, current(), note, (value) =>
    edit((s) => {
      const part = s.parts[index];
      if (noteIndex === null) {
        if (value === undefined || value === 'plain') delete part.expression;
        else part.expression = value;
      } else {
        const row = part.notes[noteIndex];
        if (value === undefined) row.splice(5);
        else {
          row[3] ??= 0.8;
          row[4] ??= 'normal';
          row[5] = value;
        }
      }
    })
  );
}
function setPattern(value) {
  if (!value) {
    expandPart();
    return;
  }
  edit(
    (s) => {
      const p = s.parts[index];
      delete p.notes;
      delete p.cycle;
      delete p.octave;
      delete p.phrases;
      p.pattern = value;
      if (!drum(p.instrument)) s.chords ??= [[0, 'Cmaj7']];
    },
    { focus: true }
  );
}

function preview(n, note = null) {
  if (!score || busy) return;
  const isDrum = drum(current().instrument);
  $('keyName').textContent = isDrum ? current().instrument : pitchName(n);
  audition(score, current(), n, isDrum, note);
}
function keypress(n, button) {
  if (!score || busy) return;
  button.classList.add('playing');
  setTimeout(() => button.classList.remove('playing'), 250);
  preview(n);
  if (stepInput && tab === 'notes') {
    if (selectedBeat >= score.beats) seekBeat(0);
    if (roll.insert(n, selectedBeat)) seekBeat(round(selectedBeat + roll.step, 8));
  }
}
function keyboardLayout() {
  const keys = $('keys');
  keys.replaceChildren();
  let white = 0;
  for (let i = 0; i <= 24; i++) {
    const n = (octave + 1) * 12 + i;
    const black = [1, 3, 6, 8, 10].includes(n % 12);
    const b = button((keyboard[i] || '').toUpperCase(), () => {}, black ? 'black' : '', pitchName(n));
    b.dataset.key = keyboard[i] || '';
    b.setAttribute('aria-label', pitchName(n));
    Object.assign(b.style, {
      left: ((white - (black ? 0.3 : 0)) * 100) / 15 + '%',
      width: ((black ? 0.6 : 1) * 100) / 15 + '%',
    });
    if (!black) white++;
    b.onpointerdown = (e) => {
      e.preventDefault();
      keypress(n, b);
    };
    b.onclick = (e) => {
      if (!e.detail) keypress(n, b);
    };
    keys.append(b);
  }
  $('registerName').textContent = 'C' + octave;
  $('up').disabled = octave >= 6;
  $('down').disabled = octave <= 1;
}
function listen() {
  if (!score || busy) return;
  if (selectedBeat >= score.beats) seekBeat(0);
  if (hasDraft()) {
    status(tr('JSON を反映してから再生してください。'), 'bad');
    return;
  }
  const copy = clone(score);
  copy.parts = copy.parts.filter((p) => !isMuted(p.id));
  if (!copy.parts.length) {
    player.stop();
    status(tr('全パートが消音されています。'), 'bad');
    return;
  }
  player.play(copy);
}
async function writeOutput(kind) {
  if (!kind || busy) return;
  $('export').value = '';
  if (hasDraft()) {
    status(tr('JSON を反映してから書き出してください。'), 'bad');
    return;
  }
  const name = score.title || 'score',
    input = clone(score);
  $('export').disabled = true;
  status(tr('全パートを書き出しています…'), 'busy');
  try {
    if (kind === 'arrange') saveJSON(expanded.score, name + '-arranged');
    else {
      const data = kind === 'render' ? await player.render(input) : await request(kind, input, true);
      download(
        data,
        name + { render: '.wav', midi: '.mid', midi_bends: '-bends.mid', stems: '-parts.zip' }[kind]
      );
    }
    status(tr('ダウンロードを開始しました。'));
  } catch (err) {
    showError(err);
  } finally {
    $('export').disabled = false;
  }
}
async function openJSON(text, fromFile) {
  try {
    if (fromFile) {
      const data = JSON.parse(text.replace(/^\uFEFF/, ''));
      // A bare version is a valid brief. A score always has both beats and parts.
      if (data && typeof data === 'object' && 'version' in data && !('parts' in data) && !('beats' in data)) {
        const result = await request('compose', text);
        tab = 'notes';
        const opened = await accept(
          { score: result.score, index: 0 },
          { focus: true, reset: true, msg: tr('作曲の指示から曲を再現しました。') }
        );
        if (opened) rememberBrief({ ...data, seed: result.score.seed });
        return;
      }
    }
    const checked = await request('arrange', text);
    const next = JSON.parse(text.replace(/^\uFEFF/, ''));
    if (fromFile) tab = 'notes';
    await accept(
      { score: next, index: fromFile ? 0 : index },
      { checked, save: fromFile, focus: true, reset: true }
    );
  } catch (err) {
    showError(err);
  }
}
function loadExample(name) {
  if (!name || !library.examples[name]) return;
  if (checkDirty() && !confirm(tr('編集中の楽譜をサンプルに切り替えますか？'))) return;
  tab = 'notes';
  $('examples').value = '';
  accept({ score: clone(library.examples[name]), index: 0 }, { save: true, reset: true, focus: true });
}
async function travel(history, other) {
  if (!history.length || busy || hasDraft()) return;
  const next = history.pop();
  push(other, snapshot());
  await accept(clone(next), { history: false, focus: true, reset: true });
}

function bind() {
  const requireReady = () => {
    if (busy || hasDraft()) {
      status(tr('先に編集を確定してください。'), 'bad');
      return false;
    }
    if (player.playing) player.stop();
    return true;
  };
  $('browse').onclick = () => {
    if (!requireReady()) return;
    browse(bank, score, current(), (id) =>
      bank.synth.info[id] ? setInstrument('synth', id) : setInstrument(id)
    );
  };
  $('revise').onclick = () => {
    if (!requireReady()) return;
    openRevision(score, index, selectedBeat, (next, target) => {
      tab = 'notes';
      return accept({ score: next, index: target }, { focus: true });
    });
  };
  $('compose').onclick = () => {
    if (!requireReady()) return;
    composer(bank, async (next) => {
      tab = 'notes';
      return accept(
        { score: next, index: 0 },
        { focus: true, reset: true, msg: tr('作曲しました。パートや音符を選んで編集できます。') }
      );
    });
  };
  $('partGesture').onclick = () => editExpression();
  $('listen').onclick = listen;
  $('settings').onclick = () => {
    $('seed').value = score.seed ?? 1;
    $('sampleRate').value = expanded.sample_rate;
    $('performance').value = score.performance || 'classic';
    $('performance').disabled = !bank.composer.performances;
    $('swing').value = score.swing ?? 0;
    $('jitter').value = score.humanize_ms ?? 0;
    $('tuning').value = score.a4 ?? 440;
    $('tail').value = expanded.score.tail;
    $('tail').disabled = !!score.loop;
    prepareTuning(score);
    $('fitMode').value = '';
    $('fitError').textContent = '';
    $('fitSeconds').value = round(expanded.seconds, 6);
    $('videoFrames').value = Math.max(1, Math.round(expanded.seconds * 24));
    $('videoFPS').value = '24';
    $('fitMode').onchange = () => {
      const mode = $('fitMode').value;
      $('durationField').hidden = mode !== 'seconds';
      $('fpsField').hidden = $('framesField').hidden = mode !== 'frames';
      $('fitSeconds').disabled = mode !== 'seconds';
      $('videoFrames').disabled = mode !== 'frames';
      $('fitError').textContent = '';
    };
    $('fitMode').onchange();
    $('preferences').showModal();
  };
  $('cancelSettings').onclick = () => $('preferences').close();
  $('editSettings').onsubmit = async (e) => {
    e.preventDefault();
    if (busy || hasDraft()) {
      $('fitError').textContent = tr('先に編集を確定してください。');
      return;
    }
    const next = snapshot();
    const s = next.score;
    if (['live', 'acoustic', 'expressive'].includes($('performance').value)) s.performance = $('performance').value;
    else delete s.performance;
    applyTuning(s);
    Object.assign(s, {
      seed: +$('seed').value,
      sample_rate: +$('sampleRate').value,
      swing: +$('swing').value,
      humanize_ms: +$('jitter').value,
      a4: +$('tuning').value,
      tail: +$('tail').value,
    });
    const mode = $('fitMode').value;
    const submit = e.submitter;
    if (submit) submit.disabled = true;
    try {
      if (mode) {
        const timing =
          mode === 'seconds'
            ? { seconds: $('fitSeconds').value }
            : { frames: $('videoFrames').value, fps: $('videoFPS').value };
        next.score = (await request('fit', { score: s, ...timing })).score;
      }
      if (!$('preferences').open) return;
      if (await accept(next)) $('preferences').close();
      else $('fitError').textContent = $('status').textContent;
    } catch (err) {
      $('fitError').textContent = err.message;
    } finally {
      if (submit) submit.disabled = false;
    }
  };
  $('repeat').onclick = () =>
    edit((s) => {
      s.loop = !s.loop;
      if (s.loop) delete s.tail;
    });
  $('bpm').onchange = (e) => edit((s) => (s.bpm = +e.target.value));
  $('beats').onchange = (e) => edit((s) => (s.beats = +e.target.value));
  $('title').onchange = (e) => edit((s) => (s.title = e.target.value));
  $('partId').onchange = (e) => adjustPart({ id: e.target.value });
  $('octave').onchange = (e) => adjustPart({ octave: +e.target.value });
  $('chords').onchange = (e) =>
    edit((s) => {
      const text = e.target.value.trim();
      if (!text) delete s.chords;
      else
        s.chords = text.split('|').map((row) => {
          const [t, ...chord] = row.trim().split(/\s+/);
          return [Number(t), chord.join(' ')];
        });
    });
  $('sound').onchange = (e) => setInstrument(e.target.value);
  $('pattern').onchange = (e) => setPattern(e.target.value);
  $('guide').onclick = () => $('help').showModal();
  $('examples').onchange = (e) => {
    const name = e.target.value;
    e.target.value = '';
    loadExample(name);
  };
  $('add').onclick = () => addPart(false);
  $('duplicate').onclick = () => addPart(true);
  $('remove').onclick = () => edit((s) => s.parts.splice(index, 1), { focus: true });
  $('unmute').onclick = () => {
    muted.clear();
    solo.clear();
    onMonitorChange();
  };
  $('back').onclick = () => travel(undo, redo);
  $('forward').onclick = () => travel(redo, undo);
  $('saveScore').onclick = () => {
    if (hasDraft()) {
      status(tr('JSON を反映してから保存してください。'), 'bad');
      return;
    }
    if (busy) return;
    saveJSON(score, score.title || 'score');
    lastSaved = JSON.stringify(score);
    status(tr('楽譜のダウンロードを開始しました。'));
  };
  $('export').onchange = (e) => writeOutput(e.target.value);
  $('new').onclick = async () => {
    if (checkDirty() && !confirm(tr('新しい曲に切り替えますか？'))) return;
    tab = 'notes';
    const seed = freshSeed();
    const opened = await accept(
      {
        score: {
          version: 1,
          title: 'Untitled',
          beats: 16,
          bpm: 110,
          seed,
          parts: [{ id: 'piano', instrument: 'piano', notes: [[0, 'C4', 0.75, 0.8]] }],
        },
        index: 0,
      },
      { focus: true, reset: true }
    );
    if (opened) rememberBrief({ style: 'silk', seed });
  };
  $('load').onclick = () => {
    if (!checkDirty() || confirm(tr('楽譜を開いて現在の編集を置き換えますか？'))) $('file').click();
  };
  $('file').onchange = async (e) => {
    const f = e.target.files[0];
    e.target.value = '';
    if (!f) return;
    if (f.size > 8 * 1024 * 1024) {
      showError(new Error(tr('8 MiB 以下の楽譜を選んでください。')));
      return;
    }
    if (!/\.midi?$/i.test(f.name)) {
      await openJSON(await f.text(), true);
      return;
    }
    try {
      const reply = await request('import', await f.arrayBuffer());
      tab = 'notes';
      const info = reply.midi;
      const message =
        tr('MIDI から ') +
        reply.events +
        tr(' 音を読み込みました。') +
        (info.skipped_notes ? tr(' 範囲外など ') + info.skipped_notes + tr(' 音を省略。') : '') +
        (info.tempo_events > 1 ? tr(' 再生時刻を保ち、テンポを統一しました。') : '') +
        (info.clipped_points ? tr(' 曲げ幅を ±1200 セントに制限しました。') : '');
      await accept({ score: reply.score, index: 0 }, { focus: true, reset: true, msg: message });
    } catch (err) {
      showError(err);
    }
  };
  $('apply').onclick = () => openJSON($('json').value, false);
  $('revert').onclick = () => {
    $('json').value = editable;
    status(tr('未反映の変更を破棄しました。'));
  };
  $('map').onclick = (e) => seekBeat(clamp(e.offsetX / $('map').clientWidth, 0, 0.9999) * score.beats);
  const overviewObserver = new ResizeObserver(overview);
  overviewObserver.observe($('map'));
  $('up').onclick = () => {
    octave = Math.min(6, octave + 1);
    keyboardLayout();
  };
  $('down').onclick = () => {
    octave = Math.max(1, octave - 1);
    keyboardLayout();
  };
  $('record').onclick = () => {
    stepInput = !stepInput;
    $('record').classList.toggle('active', stepInput);
    status(
      stepInput
        ? tr('鍵盤で音符を追加します。目盛りを押して入力位置を選べます。')
        : tr('ステップ入力を終了しました。')
    );
  };
  for (const b of document.querySelectorAll('[data-tab]'))
    b.onclick = () => {
      if (hasDraft()) {
        status(tr('先に JSON を反映するか破棄してください。'), 'bad');
        return;
      }
      if (tab !== b.dataset.tab) {
        tab = b.dataset.tab;
        show(true);
      }
    };
  document.addEventListener('keydown', (e) => {
    if (
      document.querySelector('dialog[open]') ||
      !score ||
      e.target.matches('input,select,textarea') ||
      e.repeat
    )
      return;
    if (e.ctrlKey || e.metaKey) {
      if (e.key.toLowerCase() === 'z') {
        e.preventDefault();
        $(e.shiftKey ? 'forward' : 'back').click();
      }
      if (e.key.toLowerCase() === 's') {
        e.preventDefault();
        $('saveScore').click();
      }
      return;
    }
    if (e.code === 'Space') {
      e.preventDefault();
      listen();
    }
    if (e.key === 'Delete' && tab === 'notes') roll.remove();
    const i = keyboard.indexOf(e.key.toLowerCase());
    if (i >= 0) {
      e.preventDefault();
      keypress((octave + 1) * 12 + i, $('keys').children[i]);
    }
  });
  window.addEventListener('beforeunload', (e) => {
    if (score && checkDirty()) {
      e.preventDefault();
      e.returnValue = true;
    }
  });
  $('close').onclick = async () => {
    if (!confirm(tr('Yuranevo を終了しますか？ 未保存の変更は失われます。'))) return;
    player.stop();
    await request('close', {});
    lastSaved = JSON.stringify(score);
    editable = null;
    const msg = el('h2', '', tr('Yuranevo を終了しました。このタブは閉じてください。'));
    msg.style.padding = '40px';
    overviewObserver.disconnect();
    document.body.replaceChildren(msg);
  };
}

async function main() {
  library = await (await fetch('/api/library')).json();
  function translateControls() {
    bank = displayCatalog(library.catalog);
    for (const s of bank.instruments) labels[s.id] = s.label_ja;
    options(
      $('sound'),
      bank.instruments.map((s) => [s.id, labels[s.id] || s.id]),
      score ? current().instrument : 'vibes'
    );
    if (!score) return;
    const draft = $('json').value;
    show(false);
    if (tab === 'json') $('json').value = draft;
    if (player.playing) $('listen').setAttribute('aria-label', tr('停止'));
    status(player.playing ? tr('再生中　·　スペースキーで停止') : tr('スペースキーで再生　·　鍵盤で試奏　·　サンプル曲から編成を選べます'));
  }
  bindLanguage(translateControls);
  $('version').textContent = 'v' + bank.engine;
  for (const [id, s] of Object.entries(library.examples)) $('examples').add(new Option(s.title, id));
  keyboardLayout();
  bind();
  await accept(
    { score: clone(library.examples.sketch), index: 0 },
    {
      history: false,
      save: true,
      focus: true,
      msg: tr('スペースキーで再生　·　鍵盤で試奏　·　サンプル曲から編成を選べます'),
    }
  );
}
main().catch(showError);
