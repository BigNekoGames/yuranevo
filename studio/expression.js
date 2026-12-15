import { tr } from './i18n.js';
import {
  $,
  el,
  button,
  clone,
  choose,
  options,
  numeric,
  slider,
  round,
  clamp,
  canvasContext,
  audition,
} from './api.js';
import { heading } from './library.js';

const labels = {
  get press() { return tr('押し上げ'); },
  get scoop() { return tr('しゃくり'); },
  get fall() { return tr('語尾を下げる'); },
  get shake() { return tr('深いビブラート'); },
  get straight() { return tr('まっすぐ'); },
  get swell() { return tr('膨らませる'); },
  get taper() { return tr('弱めて終わる'); },
  get breathy() { return tr('息の混じる音'); },
  get flutter() { return tr('揺れる息'); },
  get ma() { return tr('マ'); },
  get sha() { return tr('シャ'); },
  get nei() { return tr('ネイ'); },
  get hu() { return tr('フ'); },
  get so() { return tr('ソ'); },
  get vowels() { return tr('母音の移り変わり'); },
};
const names = { get bend() { return tr('音程'); },
  get pressure() { return tr('強弱'); },
  get vibrato() { return tr('ビブラート'); },
  get breath() { return tr('息'); },
  get phones() { return tr('音節'); } };

function keysFor(bank, id) {
  return bank.instruments.find((s) => s.id === id).expression;
}

// Keep the pressure curve of a bowed or sung line when changing voices.
// Drop only unsupported controls. A per-note override never starts
// inheriting the part by accident.
export function adaptExpressions(bank, p) {
  const supported = keysFor(bank, p.instrument);
  let lost = 0;
  function adapt(value) {
    if (!value || value === 'plain') return value;
    const shape = typeof value === 'string' ? bank.expression.presets[value] : value;
    const kept = Object.entries(shape).filter(([k]) => supported.includes(k));
    if (kept.length === Object.keys(shape).length) return value;
    ++lost;
    return kept.length ? Object.fromEntries(kept) : 'plain';
  }
  if (p.expression) p.expression = adapt(p.expression);
  for (const n of p.notes || []) if (n.length === 6) n[5] = adapt(n[5]);
  return lost;
}

function graph(box, points, key, change) {
  const cv = el('canvas', 'gestureGraph');
  cv.setAttribute('aria-label', names[key] + tr('の変化。下の数値でも編集可能です。'));
  box.append(cv);
  const width = 680,
    height = 155,
    L = 59,
    R = 16,
    T = 13,
    B = 23;
  const bend = key === 'bend',
    limit = bend
      ? Math.min(1200, Math.max(200, ...points.map((p) => Math.ceil(Math.abs(p[1]) / 100) * 100)))
      : key === 'pressure'
        ? 2
        : 1;
  const low = bend ? -limit : 0;
  const x = (t) => L + (width - L - R) * t,
    y = (v) => T + ((height - T - B) * (limit - v)) / (limit - low);
  const c = canvasContext(cv, width, height);
  function draw() {
    c.clearRect(0, 0, width, height);
    c.font = '12px Consolas, monospace';
    c.lineWidth = 1;
    for (let i = 0; i <= 4; ++i) {
      const u = i / 4,
        v = low + u * (limit - low);
      c.fillStyle = '#9cabb6';
      c.textAlign = 'right';
      c.fillText(round(v, 2) + (bend ? ' ct' : ''), L - 9, y(v) + 4);
      c.textAlign = 'center';
      c.fillText(i * 25 + '%', x(u), height - 6);
      c.fillStyle = i === 2 ? '#42545a' : '#29343d';
      c.fillRect(L, y(v), width - L - R, 1);
      c.fillRect(x(u), T, 1, height - T - B);
    }
    if (!points.length) return;
    c.strokeStyle = '#7de0bd';
    c.lineWidth = 2;
    c.beginPath();
    c.moveTo(L, y(points[0][1]));
    points.forEach(([t, v], i) => {
      if (!i) c.lineTo(x(t), y(v));
      else {
        const [a, b] = points[i - 1];
        // Cubic Hermite with zero end slopes, as in the audio engine.
        c.bezierCurveTo(x(a + (t - a) / 3), y(b), x(a + (2 * (t - a)) / 3), y(v), x(t), y(v));
      }
    });
    c.lineTo(x(1), y(points.at(-1)[1]));
    c.stroke();
    for (const [t, v] of points) {
      c.beginPath();
      c.arc(x(t), y(v), 5, 0, Math.PI * 2);
      c.fillStyle = '#fff';
      c.fill();
    }
  }
  const coords = (e) => {
    const r = cv.getBoundingClientRect();
    const px = ((e.clientX - r.left) * width) / r.width,
      py = ((e.clientY - r.top) * height) / r.height;
    return [
      round(clamp((px - L) / (width - L - R), 0, 1), 3),
      round(clamp(limit - ((py - T) * (limit - low)) / (height - T - B), low, limit), bend ? 0 : 2),
    ];
  };
  let active = -1;
  cv.onpointerdown = (e) => {
    const [t, v] = coords(e);
    const index = points.findIndex(([a, b]) => Math.hypot(x(a) - x(t), y(b) - y(v)) < 13);
    if (index < 0) {
      if (points.length >= 32 || points.some((p) => Math.abs(p[0] - t) < 0.001)) return;
      points.push([t, v]);
      points.sort((a, b) => a[0] - b[0]);
      active = points.findIndex((p) => p[0] === t);
    } else active = index;
    cv.setPointerCapture(e.pointerId);
    draw();
  };
  cv.onpointermove = (e) => {
    if (active < 0) return;
    const [t, v] = coords(e);
    const a = active ? points[active - 1][0] + 0.001 : 0,
      b = active + 1 < points.length ? points[active + 1][0] - 0.001 : 1;
    if (a <= b) points[active][0] = clamp(t, a, b);
    points[active][1] = v;
    draw();
  };
  cv.onpointerup = cv.onpointercancel = () => {
    if (active >= 0) {
      active = -1;
      change();
    }
  };
  draw();
}

export function expressionEditor(bank, score, part, note, apply) {
  const panel = $('expressionPanel'),
    catalog = bank.expression;
  const supported = keysFor(bank, part.instrument);
  const presetNames = Object.keys(catalog.presets).filter((id) =>
    Object.keys(catalog.presets[id]).every((k) => supported.includes(k))
  );
  const original = note ? note[5] : part.expression;
  let mode = original == null ? 'inherit' : typeof original === 'string' ? original : 'custom';
  let draft = {};
  function resolve(value) {
    return typeof value === 'string' ? catalog.presets[value] || {} : value || {};
  }
  function reset() {
    const source = mode === 'inherit' ? (note ? part.expression : null) : mode === 'custom' ? original : mode;
    draft = clone(resolve(source));
  }
  reset();
  let key = Object.keys(draft)[0] || supported[0];
  heading(
    panel,
    'expressionTitle',
    note ? tr('この音の表現') : tr('パートの表現'),
    part.id + '  /  ' + part.instrument
  );
  const top = el('div', 'expressionTop'),
    tabs = el('div', 'chips'),
    editor = el('div', 'gestureBody'),
    footer = el('div', 'panelFoot');
  const presets = options(
    el('select'),
    [
      ['inherit', note ? tr('パートの設定を使う') : tr('標準のまま')],
      ...(note ? [['plain', tr('この音だけ標準に戻す')]] : [['plain', tr('標準に戻す')]]),
      ...presetNames.map((id) => [id, labels[id] + ' · ' + id]),
      ['custom', tr('カスタム')],
    ],
    mode
  );
  presets.id = 'gesturePreset';
  presets.setAttribute('aria-label', tr('表現のプリセット'));
  function value() {
    if (mode === 'inherit') return undefined;
    if (mode === 'custom') return Object.keys(draft).length ? clone(draft) : 'plain';
    return mode;
  }
  function change(refresh = true) {
    mode = 'custom';
    presets.value = mode;
    if (refresh) draw();
  }
  presets.onchange = () => {
    mode = presets.value;
    if (mode !== 'custom') {
      reset();
      key = Object.keys(draft)[0] || supported[0];
    }
    draw();
  };
  top.append(
    presets,
    el(
      'small',
      'quiet',
      note ? tr('この音の設定はパートの表現全体を上書きします。') : tr('個別の指定がない音符に適用します。')
    )
  );
  function preview() {
    const voice = clone(part);
    if (mode !== 'inherit' || !note) voice.expression = value();
    const pitch = note?.[1] ?? 62;
    audition(
      score,
      voice,
      pitch,
      !!bank.instruments.find((s) => s.id === voice.instrument).drum,
      note?.slice(0, 5)
    );
  }
  function draw() {
    tabs.replaceChildren(
      ...supported.map((name) => {
        const b = button(
          names[name] + (draft[name] ? ' •' : ''),
          () => {
            key = name;
            draw();
          },
          key === name ? 'selected' : ''
        );
        b.dataset.control = name;
        return b;
      })
    );
    editor.replaceChildren();
    const actions = el('div', 'gestureActions');
    const clear = button(tr('この項目を解除'), () => {
      delete draft[key];
      change();
    });
    clear.disabled = !draft[key];
    if (key === 'vibrato') {
      const v = draft.vibrato ?? { cents: 0, hz: 5.5, delay: 0.2 };
      const rack = el('div', 'controls');
      for (const [k, name, def, step] of [
        ['cents', tr('深さ（セント）'), 0, 1],
        ['hz', tr('速さ（Hz）'), 5.5, 0.1],
        ['delay', tr('開始位置'), 0.2, 0.01],
      ]) {
        rack.append(
          slider(name, v[k] ?? def, ...catalog.vibrato[k], step, (n) => {
            v[k] = n;
            draft.vibrato = v;
            change();
          })
        );
      }
      editor.append(rack, clear);
      return;
    }
    const points = draft[key] || [],
      phones = key === 'phones';
    function update() {
      if (!points.length) delete draft[key];
      else draft[key] = points;
      change();
    }
    if (!phones) graph(editor, points, key, update);
    const rows = el('div', 'pointRows');
    points.forEach((p, i) => {
      const r = el('div', 'pointRow');
      r.append(
        numeric(tr('位置 %'), round(p[0] * 100, 5), 0, 100, 0.1, (n) => {
          if (points.some((q, j) => j !== i && Math.abs(q[0] - n / 100) < 1e-9)) {
            draw();
            return;
          }
          p[0] = n / 100;
          points.sort((a, b) => a[0] - b[0]);
          update();
        })
      );
      const set = (v) => {
        p[1] = v;
        update();
      };
      r.append(
        phones
          ? choose(tr('音素'), catalog.phones, p[1], set)
          : numeric(
              key === 'bend' ? tr('セント') : tr('強さ'),
              p[1],
              ...(key === 'bend' ? catalog.bend_cents : catalog[key]),
              key === 'bend' ? 1 : 0.01,
              set
            )
      );
      r.append(
        button(
          '×',
          () => {
            points.splice(i, 1);
            update();
          },
          'icon',
          tr('制御点を削除')
        )
      );
      rows.append(r);
    });
    const add = button(tr('＋ 制御点'), () => {
      const gaps = [0, ...points.map((p) => p[0]), 1];
      let spot = 0,
        best = 0;
      for (let i = 1; i < gaps.length; ++i)
        if (gaps[i] - gaps[i - 1] > best) {
          best = gaps[i] - gaps[i - 1];
          spot = (gaps[i] + gaps[i - 1]) / 2;
        }
      if (!points.length || points[0][0] > 0) spot = 0;
      else if (points.at(-1)[0] < 1) spot = 1;
      points.push([spot, phones ? 'a' : key === 'pressure' ? 1 : 0]);
      points.sort((a, b) => a[0] - b[0]);
      update();
    });
    add.disabled = points.length >= catalog.max_points;
    actions.append(add, clear);
    editor.append(
      el(
        'p',
        'quiet',
        phones
          ? tr('発音の長さに対する位置と、母音や子音を指定します。')
          : tr('クリックで点を追加し、ドラッグで調整。位置 100% が音を離す時点です。')
      ),
      rows,
      actions
    );
  }
  const commit = button(
    tr('反映'),
    async () => {
      if (await apply(value())) panel.close();
    },
    'primary'
  );
  commit.id = 'applyGesture';
  footer.append(button(tr('試奏'), preview), commit);
  panel.append(top, tabs, editor, footer);
  draw();
  panel.showModal();
}
