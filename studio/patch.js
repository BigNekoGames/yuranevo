import { tr } from './i18n.js';
import {
  $,
  el,
  clone,
  button,
  options,
  choose,
  numeric,
  slider,
  round,
  clamp,
  canvasContext,
  status,
  saveJSON,
} from './api.js';

function group(parent, name, wide = false) {
  const section = el('section', wide ? 'wide' : '');
  const title = el('div', 'sectionTitle');
  title.append(el('h3', '', name));
  section.append(title);
  parent.append(section);
  return section;
}
function controls(parent, ...fields) {
  const area = el('div', 'controls');
  area.append(...fields);
  parent.append(area);
}
function graph(canvas, shape) {
  const w = canvas.clientWidth,
    h = canvas.clientHeight;
  if (!w || !h) return;
  const c = canvasContext(canvas, w, h);
  c.strokeStyle = '#29353a';
  for (let i = 1; i < 8; i++) {
    c.beginPath();
    c.moveTo((w * i) / 8, 0);
    c.lineTo((w * i) / 8, h);
    c.stroke();
  }
  const { attack: a, decay: d, sustain: s, release: r } = shape;
  const scale = (w - 12) / Math.max(0.01, a + d + 0.45 + r);
  const pts = [
    [6, h - 7],
    [6 + a * scale, 8],
    [6 + (a + d) * scale, h - 7 - (h - 15) * s],
    [6 + (a + d + 0.45) * scale, h - 7 - (h - 15) * s],
    [w - 6, h - 7],
  ];
  c.beginPath();
  for (const [x, y] of pts) c.lineTo(x, y);
  c.strokeStyle = '#90e8c1';
  c.lineWidth = 1.8;
  c.stroke();
  c.fillStyle = '#87e6bf22';
  c.closePath();
  c.fill();
  for (const [x, y] of pts) {
    c.fillStyle = '#a7edd1';
    c.fillRect(x - 2, y - 2, 4, 4);
  }
}

export function soundPanel(part, flat, bank, change, switchPatch) {
  const panel = $('soundTab'),
    rack = el('div', 'rack');
  const header = el('div', 'sectionTitle');
  header.append(el('h3', '', part.instrument === 'synth' ? tr('シンセサイザー') : tr('楽器の表情')));
  const presets = Object.keys(bank.presets);
  const picker = options(
    el('select'),
    [
      ['', part.instrument === 'synth' ? tr('カスタム') : tr('シンセに切り替え')],
      ...presets.map((id) => [id, bank.info[id].label_ja + '  ·  ' + id]),
    ],
    typeof part.patch === 'string' ? part.patch : ''
  );
  picker.setAttribute('aria-label', tr('シンセのプリセット'));
  picker.onchange = () => {
    if (picker.value) switchPatch(picker.value);
  };
  if (part.instrument === 'synth' || flat.notes[0][1] !== 'x') header.append(picker);
  panel.replaceChildren(header, rack);
  const common = group(rack, tr('ミックスと音色'), true);
  const general = (k, label, def, min, max) =>
    slider(label, part[k] ?? def, min, max, 0.01, (n) => change({ [k]: n }));
  controls(
    common,
    general('tone', tr('明るさ'), 0.5, 0, 1),
    general('width', tr('左右の広がり'), 0.75, 0, 1),
    general('room', tr('残響'), flat.room, 0, 1),
    general('delay', tr('ディレイ'), 0, 0, 1),
    general('velocity', tr('強さの倍率'), 1, 0.01, 2)
  );
  if (part.instrument !== 'synth') {
    const info = el(
      'p',
      'helper',
      tr('下の鍵盤で試奏できます。時間変化やパート間のバランスは、曲を再生して確認してください。')
    );
    common.append(info);
    if (flat.notes[0][1] !== 'x') {
      const explain = group(rack, tr('好きな音から始める'), true);
      explain.append(
        el(
          'p',
          'helper',
          tr('上のリストからシンセ音色を選ぶと、発振器、フィルター、エンベロープ、変調を個別に調整できます。元の音に戻すには Ctrl+Z を使います。')
        )
      );
    }
    return;
  }
  let patch = clone(flat.patch);
  const commit = (rebuild = false) => {
    picker.value = '';
    change({ patch: clone(patch), ...(flat.program != null ? { program: flat.program } : {}) }, rebuild);
  };
  const field = (obj, k, title, min, max, step = 0.01, suffix = '', draw = null) =>
    slider(
      title,
      obj[k],
      min,
      max,
      step,
      (v) => {
        obj[k] = v;
        commit();
        if (draw) draw();
      },
      suffix,
      draw ? (v) => draw(k, v) : null
    );
  const pick = (obj, k, title, items) =>
    choose(title, items, obj[k], (v) => {
      obj[k] = v;
      commit();
    });
  const add = (box, label, run) => box.firstChild.append(button(label, run));
  const drop = button(tr('読み込む'), () => file.click());
  const file = el('input');
  file.type = 'file';
  file.accept = '.json';
  file.hidden = true;
  file.onchange = async () => {
    try {
      if (!file.files[0]) return;
      const p = JSON.parse(await file.files[0].text());
      change({ patch: p.patch ?? p }, true);
    } catch (e) {
      status(e.message, 'bad');
    }
  };
  header.append(
    file,
    drop,
    button(tr('音色を保存'), () => saveJSON(patch, part.id + '-patch'))
  );

  const master = group(rack, tr('ボイス'), true);
  controls(
    master,
    field(patch, 'unison', tr('ユニゾン'), 1, 7, 1),
    field(patch, 'detune', tr('ずれ'), 0, 60, 1, ' ct'),
    field(patch, 'spread', tr('広がり'), 0, 1),
    field(patch, 'fm', 'FM', 0, 6),
    field(patch, 'ring', tr('リング変調'), 0, 1),
    field(patch, 'morph', tr('波形モーフ'), 0, 1),
    field(patch, 'noise', tr('ノイズ'), 0, 1),
    field(patch, 'drive', tr('ドライブ'), 0, 1),
    field(patch, 'glide_ms', tr('滑らかさ'), 0, 2000, 1, ' ms'),
    field(patch, 'chorus', tr('コーラス'), 0, 1),
    field(patch, 'macro1', tr('マクロ 1'), 0, 1),
    field(patch, 'macro2', tr('マクロ 2'), 0, 1)
  );
  master.append(
    el(
      'p',
      'helper',
      tr('波形モーフは 0 で A、1 で B。FM とリング変調には発振器 2 を使います。音量を 0 にしても変調は有効です。')
    )
  );
  const oscBox = group(rack, tr('発振器　OSC'), true);
  if (patch.osc.length < 3)
    add(oscBox, tr('＋ 発振器'), () => {
      patch.osc.push({
        wave: 'sine',
        wave_to: 'sine',
        level: 0.4,
        semi: 0,
        cents: 4,
        pan: 0,
        pulse: 0.5,
        phase: -1,
      });
      commit(true);
    });
  patch.osc.forEach((o, i) => {
    const row = el('div', 'strip');
    const remove = button(
      '×',
      () => {
        patch.osc.splice(i, 1);
        commit(true);
      },
      '',
      tr('発振器を削除')
    );
    remove.disabled = patch.osc.length === 1;
    row.append(
      pick(o, 'wave', tr('波形 ') + (i + 1) + ' A', bank.waves),
      pick(o, 'wave_to', tr('波形 B'), bank.waves),
      field(o, 'level', tr('音量'), 0, 1),
      field(o, 'semi', tr('半音'), -36, 36, 1),
      field(o, 'cents', tr('セント'), -100, 100, 1),
      field(o, 'pulse', tr('パルス幅'), 0.05, 0.95),
      field(o, 'pan', tr('左右'), -1, 1),
      field(o, 'phase', tr('初期位相'), -1, 1),
      remove
    );
    oscBox.append(row);
  });
  const filter = group(rack, tr('フィルター'), true),
    f = patch.filter;
  controls(
    filter,
    pick(f, 'mode', tr('種類'), bank.filters),
    field(f, 'cutoff', tr('周波数'), 30, 20000, 1, ' Hz'),
    field(f, 'resonance', tr('共鳴'), 0, 0.98),
    field(f, 'env', tr('変化幅'), -8, 8, 0.05),
    field(f, 'key', tr('音高追従'), -1, 1),
    field(f, 'velocity', tr('強弱追従'), -4, 4, 0.05)
  );
  filter.append(
    el(
      'p',
      'helper',
      tr('vowel はマクロ 1 で「あ・え・い・お・う」と変化します。FM では発振器 2 が発振器 1 を変調します。')
    )
  );
  for (const [key, title] of [
    ['amp', tr('音量')],
    ['env', tr('フィルター')],
  ]) {
    const block = group(rack, title + '　ADSR'),
      e = patch[key];
    const cv = el('canvas');
    block.append(cv);
    const update = (k, val) => graph(cv, k ? { ...e, [k]: val } : e);
    controls(
      block,
      field(e, 'attack', tr('立上り'), 0, 10, 0.001, ' s', update),
      field(e, 'decay', tr('減衰'), 0, 10, 0.001, ' s', update),
      field(e, 'sustain', tr('保持'), 0, 1, 0.01, '', update),
      field(e, 'release', tr('余韻'), 0, 8, 0.001, ' s', update)
    );
    update();
  }
  for (const k of ['lfo1', 'lfo2']) {
    const block = group(rack, k.toUpperCase() + tr('　周期変調')),
      l = patch[k];
    controls(
      block,
      pick(l, 'shape', tr('波形'), bank.lfo_shapes),
      field(l, 'hz', tr('速さ'), 0.01, 40, 0.01, ' Hz'),
      field(l, 'beats', tr('同期拍数'), 0, 64, 0.125),
      field(l, 'phase', tr('初期位相'), 0, 1),
      field(l, 'delay', tr('立上り'), 0, 8, 0.01, ' s')
    );
    block.append(el('p', 'helper', tr('同期拍数を 0 にすると Hz を使います。')));
  }
  const matrix = group(rack, tr('モジュレーション　変調元 → 変調先'), true);
  if (patch.routes.length < 16)
    add(matrix, tr('＋ 経路'), () => {
      patch.routes.push({ from: 'lfo1', to: 'pitch', amount: 0.1 });
      commit(true);
    });
  patch.routes.forEach((r, i) => {
    const row = el('div', 'strip route');
    row.append(
      pick(r, 'from', tr('変調元'), bank.sources),
      pick(r, 'to', tr('変調先'), bank.targets),
      numeric(tr('量'), r.amount, -48, 48, 0.01, (v) => {
        r.amount = v;
        commit();
      }),
      button(
        '×',
        () => {
          patch.routes.splice(i, 1);
          commit(true);
        },
        '',
        tr('経路を削除')
      )
    );
    matrix.append(row);
  });
}

let current = 'gain_db';
export function motionPanel(part, flat, score, bank, change) {
  const area = $('motionTab'),
    title = el('div', 'sectionTitle'),
    box = el('div', 'module');
  const allowed = Object.keys(bank.automation).filter(
    (k) => part.instrument === 'synth' || ['gain_db', 'pan', 'room', 'delay'].includes(k)
  );
  if (!allowed.includes(current)) current = 'gain_db';
  const sel = options(el('select'), allowed, current);
  sel.setAttribute('aria-label', tr('時間変化の対象'));
  sel.onchange = () => {
    current = sel.value;
    motionPanel(part, flat, score, bank, change);
  };
  const [min, max] = bank.automation[current];
  const curves = clone(part.automation || {}),
    points = curves[current] || [];
  const fallback = flat[current] ?? flat.patch?.filter[current] ?? flat.patch?.[current] ?? min;
  const log = current === 'cutoff',
    step = log ? 1 : 0.01;
  const normalize = (v) => (log ? Math.log(v / min) / Math.log(max / min) : (v - min) / (max - min));
  const value = (y) => (log ? min * (max / min) ** y : min + y * (max - min));
  const commit = () => {
    if (points.length) curves[current] = points.sort((a, b) => a[0] - b[0]);
    else delete curves[current];
    change({ automation: curves }, true);
  };
  title.append(
    el('h3', '', tr('拍に沿ったパラメーター変化')),
    sel,
    button(tr('クリア'), () => {
      points.length = 0;
      commit();
    })
  );
  const cv = el('canvas');
  cv.id = 'curve';
  box.append(cv);
  box.append(
    el(
      'p',
      'helper',
      tr('グラフをクリックして点を追加。各点の間は滑らかに変化します。設定中はこのパラメーターの固定値より優先されます。')
    )
  );
  area.replaceChildren(title, box);
  const w = cv.clientWidth,
    h = cv.clientHeight,
    c = canvasContext(cv, w, h);
  const x = (t) => 8 + ((w - 16) * t) / score.beats,
    y = (v) => h - 8 - (h - 16) * normalize(v);
  for (let i = 0; i <= 8; i++) {
    c.fillStyle = '#30383d';
    c.fillRect(x((i * score.beats) / 8), 5, 1, h - 10);
  }
  const def = points.length
    ? points
    : [
        [0, fallback],
        [score.beats, fallback],
      ];
  c.lineWidth = 2;
  c.strokeStyle = '#90e8c1';
  c.beginPath();
  let left = def[0][1],
    right = def.at(-1)[1];
  if (score.loop && points.length > 1) {
    const span = score.beats - points.at(-1)[0] + points[0][0];
    if (span > 0)
      left = right = value(
        normalize(right) + ((normalize(left) - normalize(right)) * (score.beats - points.at(-1)[0])) / span
      );
  }
  c.moveTo(x(0), y(left));
  def.forEach(([t, v]) => c.lineTo(x(t), y(v)));
  c.lineTo(x(score.beats), y(right));
  c.stroke();
  points.forEach(([t, v]) => {
    c.fillStyle = '#f6bf77';
    c.beginPath();
    c.arc(x(t), y(v), 4, 0, 2 * Math.PI);
    c.fill();
  });
  cv.onclick = (e) => {
    const beat = clamp(round(((e.offsetX - 8) / (w - 16)) * score.beats, 2), 0, score.beats);
    const val = round(value(clamp((h - 8 - e.offsetY) / (h - 16), 0, 1)), log ? 0 : 2);
    const existing = points.find((p) => p[0] === beat);
    if (existing) existing[1] = val;
    else points.push([beat, val]);
    commit();
  };
  points.forEach((p, i) => {
    const row = el('div', 'row'),
      range = el('input');
    Object.assign(range, { type: 'range', min, max, step, value: p[1] });
    range.setAttribute('aria-label', tr('値 ') + (i + 1));
    range.onchange = () => {
      p[1] = +range.value;
      commit();
    };
    row.append(
      numeric(tr('拍'), p[0], 0, score.beats, 0.01, (v) => {
        p[0] = v;
        commit();
      }),
      numeric(tr('値'), p[1], min, max, step, (v) => {
        p[1] = v;
        commit();
      }),
      range,
      button(
        '×',
        () => {
          points.splice(i, 1);
          commit();
        },
        '',
        tr('点を削除')
      )
    );
    box.append(row);
  });
}
