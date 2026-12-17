import { tr } from './i18n.js';
// The catalogue is the single source of names and valid score fields.
// Dialogs work on private drafts. Only the Apply button can replace a score.
import { $, el, button, options, request, audition, saveJSON } from './api.js';

const families = {
  get keys() { return tr('鍵盤'); },
  get mallet() { return tr('打鍵・打弦'); },
  get plucked() { return tr('撥弦'); },
  get bass() { return tr('ベース'); },
  get bowed() { return tr('弓弦'); },
  get wind() { return tr('管・リード'); },
  get synth() { return tr('電子音'); },
  get voice() { return tr('合成声'); },
  get drums() { return tr('打楽器'); },
  get lead() { return tr('リード'); },
  get pad() { return tr('パッド'); },
  get pluck() { return tr('プラック'); },
  get bell() { return tr('ベル'); },
  get motion() { return tr('リズム変調'); },
  get choir() { return tr('合唱'); },
  get ensemble() { return tr('アンサンブル'); },
  get folk() { return tr('民族楽器風'); },
  get texture() { return tr('質感'); },
  get effect() { return tr('効果音'); },
  get scene() { return tr('環境音'); },
};
export const gestureLabels = {
  get enbai() { return tr('塩梅風'); },
  get suri() { return tr('すり上げ'); },
  get meend() { return tr('ミーンド風'); },
  get andolan() { return tr('アーンドーラン風'); },
  get mordent() { return tr('下モルデント'); },
  get upper_turn() { return tr('上からのターン'); },
  get reed_attack() { return tr('リードの発音'); },
  get plectrum() { return tr('撥の強調'); },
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
const names = {
  get ritsu() { return tr('律風'); },
  get kumoi() { return tr('雲井風'); },
  get bhairav() { return tr('バイラヴ風'); },
  get todi() { return tr('トーディー風'); },
  get hamsadhwani() { return tr('ハンサドワニ風'); },
  get rast() { return tr('ラースト風'); },
  get bayati() { return tr('バヤーティー風'); },
  get slendro() { return tr('スレンドロ風'); },
  get ryukyu() { return tr('琉球音階'); },
  get major() { return tr('長音階'); },
  get minor() { return tr('自然短音階'); },
  get harmonic_minor() { return tr('和声短音階'); },
  get melodic_minor() { return tr('旋律短音階・上行'); },
  get dorian() { return tr('ドリアン'); },
  get phrygian() { return tr('フリジアン'); },
  get lydian() { return tr('リディアン'); },
  get mixolydian() { return tr('ミクソリディアン'); },
  get pentatonic() { return tr('長調の五音'); },
  get minor_pentatonic() { return tr('短調の五音'); },
  get blues() { return tr('ブルース'); },
  get whole_tone() { return tr('全音音階'); },
  get octatonic() { return tr('八音音階'); },
  get lantern() { return tr('灯り'); },
  get dusk() { return tr('夕景'); },
  get oasis() { return tr('泉'); },
};
const notes = ['C', 'C#', 'D', 'Eb', 'E', 'F', 'F#', 'G', 'Ab', 'A', 'Bb', 'B'];

export function inventory(bank) {
  return [
    ...bank.instruments
      .filter((s) => s.id !== 'synth')
      .map((s) => ({ ...s, kind: s.drum ? 'drum' : 'instrument' })),
    ...Object.entries(bank.synth.info).map(([id, meta]) => ({ ...meta, id, kind: 'patch', drum: false })),
  ];
}
export function heading(panel, id, title, tag) {
  const row = el('div', 'panelHead');
  const h = el('h2', '', title);
  h.id = id;
  const left = el('div');
  left.append(el('small', 'eyebrow', tag), h);
  const close = button('×', () => panel.close(), 'icon', tr('閉じる'));
  close.setAttribute('aria-label', tr('閉じる'));
  row.append(left, close);
  panel.replaceChildren(row);
}
export function browse(bank, score, current, assign) {
  const panel = $('libraryPanel'),
    list = inventory(bank);
  heading(panel, 'libraryTitle', tr('音色を探す'), list.length + ' SOUNDS');
  const filters = el('div', 'soundFilters'),
    search = el('input'),
    results = el('div', 'soundResults');
  search.id = 'soundQuery';
  search.type = 'search';
  search.placeholder = tr('楽器名、ID、種類で検索');
  search.setAttribute('aria-label', tr('音色を検索'));
  const kind = options(
    el('select'),
    [
      ['', tr('すべての音源')],
      ['instrument', tr('固定楽器')],
      ['patch', tr('編集できるシンセ')],
      ['drum', tr('打楽器')],
    ],
    ''
  );
  kind.setAttribute('aria-label', tr('音源の種類'));
  const groups = [...new Set(list.map((s) => s.family))];
  const family = options(
    el('select'),
    [['', tr('すべての分類')], ...groups.map((k) => [k, families[k] || k])],
    ''
  );
  family.setAttribute('aria-label', tr('楽器の分類'));
  const count = el('small'),
    notice = el('div', 'quiet');
  let selected =
    typeof current.patch === 'string' ? current.patch : current.patch?.preset || current.instrument;
  const use = button(
    tr('この音色に変更'),
    async () => {
      use.disabled = true;
      try {
        const ok = await assign(selected);
        if (ok) panel.close();
        else notice.textContent = tr('変更できませんでした。楽譜の設定を確認してください。');
      } finally {
        use.disabled = false;
      }
    },
    'primary'
  );
  use.id = 'chooseSound';
  function highlight() {
    const voice = list.find((v) => v.id === selected);
    use.disabled = !voice;
    notice.textContent = voice ? voice.label_ja + '  /  ' + voice.id : tr('試奏する音色を選んでください');
    for (const b of results.children) b.setAttribute('aria-pressed', b.dataset.id === selected);
  }
  function draw() {
    const words = search.value.trim().toLowerCase().split(/\s+/);
    const rows = list.filter(
      (s) =>
        (!kind.value || kind.value === s.kind) &&
        (!family.value || s.family === family.value) &&
        words.every((w) =>
          [s.id, s.label_ja, s.family, families[s.family], s.kind].join(' ').toLowerCase().includes(w)
        )
    );
    count.textContent = rows.length + ' / ' + list.length;
    if (!rows.some((s) => s.id === selected)) selected = '';
    const buttons = rows.map((s) => {
      const b = button(
        '',
        () => {
          selected = s.id;
          highlight();
          const part = { id: 'preview', instrument: s.kind === 'patch' ? 'synth' : s.id };
          if (s.kind === 'patch') part.patch = s.id;
          audition(score, part, s.family === 'bass' ? 38 : 62, s.drum);
        },
        'voiceChoice',
        s.id + tr(' を試奏')
      );
      b.dataset.id = s.id;
      b.append(
        el('strong', '', s.label_ja),
        el('small', '', s.id),
        el('span', '', (s.kind === 'patch' ? 'SYN · ' : '') + (families[s.family] || s.family))
      );
      return b;
    });
    results.replaceChildren(...buttons);
    if (!rows.length) results.append(el('p', '', tr('一致する音色がありません。分類か検索語を変えてください。')));
    results.scrollTop = 0;
    highlight();
  }
  search.oninput = kind.onchange = family.onchange = draw;
  filters.append(search, kind, family, count);
  const footer = el('div', 'panelFoot');
  footer.append(notice, use);
  panel.append(
    filters,
    el('p', 'quiet', tr('クリックで1音試奏。打楽器と有音程楽器を切り替えると音符も変わります。')),
    results,
    footer
  );
  draw();
  panel.showModal();
  search.focus();
}

export function prepareTuning(score) {
  const choices = [
    ['equal', tr('十二平均律')],
    ['just', tr('純正律（固定）')],
    ['pythagorean', tr('ピタゴラス音律')],
    ['quarter_comma', tr('1/4コンマ中全音律')],
    ...['rast', 'bayati', 'slendro'].map(id => [id, names[id]]),
  ];
  if (score.tuning_cents) choices.push(['custom', tr('個別指定を維持')]);
  options($('temperament'), choices, score.temperament?.system ?? (score.tuning_cents ? 'custom' : 'equal'));
  const root = score.temperament?.root || 'C';
  options($('tuningRoot'), [...new Set([...notes, root])], root);
  $('temperament').onchange = () =>
    ($('tuningRoot').disabled = ['equal', 'custom'].includes($('temperament').value));
  $('temperament').onchange();
}
export function applyTuning(score) {
  const system = $('temperament').value;
  if (system === 'custom') return;
  delete score.tuning_cents;
  if (system === 'equal') delete score.temperament;
  else score.temperament = { system, root: $('tuningRoot').value };
}

function field(label, input) {
  const wrap = el('label', '', label);
  wrap.append(input);
  return wrap;
}
function number(id, value, min, max, step = 1) {
  return Object.assign(el('input'), { id, type: 'number', min, max, step, value, required: true });
}
export function freshSeed() {
  return crypto.getRandomValues(new Uint32Array(1))[0];
}
// Resolve the seed before preview. Saving and opening must replay that take.
let previousBrief = { version: 1, style: 'silk', key: 'D', bars: 8, seed: freshSeed() };
// Keep the last accepted instructions separately from edits to the score.
export function rememberBrief(brief) {
  previousBrief = { version: 1, style: 'chamber', key: 'D', bars: 8, seed: 1, ...brief };
}
function sectionText({ section, bars, key, energy }) {
  return section + ':' + bars + (key ? '@' + key : '') + (energy == null ? '' : '!' + energy);
}

function parseSections(text, allowed) {
  if (!text.trim()) return [];
  const result = [];
  for (const word of text.trim().split(/[\s,|]+/)) {
    const match = /^([a-z]+):([1-9]\d?)(?:@([A-G][b#]?))?(?:!((?:0|1)(?:\.\d+)?|\.\d+))?$/.exec(word);
    if (!match || !allowed.includes(match[1])) return null;
    const part = { section: match[1], bars: Number(match[2]) };
    if (match[3]) part.key = match[3];
    if (match[4]) {
      part.energy = Number(match[4]);
      if (part.energy > 1) return null;
    }
    result.push(part);
  }
  return result;
}

export function composer(bank, apply) {
  const panel = $('composePanel'),
    { styles, scales, sections = [], generators = [], arrangements = [] } = bank.composer;
  // A checkout may still have a v0.2 binary until the next local build.
  const supportsDevelopment = generators.includes('develop');
  const supportsTakes = generators.includes('develop03');
  const thermal = bank.composer.temperature;
  heading(panel, 'composeTitle', tr('自動作曲'), 'SKETCH');
  const fields = el('div', 'composeGrid'),
    brief = previousBrief;
  const style = options(
    el('select'),
    styles.map((s) => [s.id, s.label_ja]),
    brief.style
  );
  style.id = 'composeStyle';
  const choice = tr('スタイルに合わせる');
  const methodNames = {
    sectional: tr('区間ごとの展開'), sequence: tr('ゼクエンツ（反復進行）'),
    call_response: tr('掛け合い'), ostinato: tr('反復リフ'), variations: tr('主題と変奏'),
    canon: tr('追奏'), additive: tr('音を足して展開'), through: tr('通作')
  };
  const method = options(el('select'), [['', choice],
    ...(bank.composer.methods || []).map(id => [id, methodNames[id] || id])], brief.method || '');
  method.id = 'composeMethod';
  const performance = options(el('select'), [['', choice], ['classic', tr('従来音源')], ['live', tr('共鳴音源')],
    ['acoustic', tr('生楽器の響き')], ['expressive', tr('奏法と余韻')]],
    brief.performance || '');
  performance.id = 'composePerformance';
  const search = el('input');
  search.type = 'search';
  search.id = 'styleSearch';
  search.placeholder = tr('楽器名・スタイル名・ID');
  // Filter by the visible name or the stable CLI identifier. Keep the
  // selected style available until the user explicitly chooses another.
  search.oninput = () => {
    const term = search.value.toLowerCase().trim();
    const matches = styles.filter(s => s.id === style.value ||
      [s.label_ja, s.id, s.lead, s.harmony, s.bass, s.method, s.pattern, s.technique]
        .join(' ').toLowerCase().includes(term));
    options(style, matches.map(s => [s.id, s.label_ja]), style.value);
  };
  const root = options(el('select'), [...new Set([...notes, brief.key])], brief.key);
  const scale = options(
    el('select'),
    [['', tr('スタイルに合わせる')], ...Object.keys(scales).map((s) => [s, names[s] || s])],
    brief.scale || ''
  );
  const lead = options(
    el('select'),
    [
      ['', tr('スタイルに合わせる')],
      ...inventory(bank)
        .filter((s) => !s.drum)
        .map((s) => [s.id, s.label_ja + ' · ' + s.id]),
    ],
    brief.lead || ''
  );
  lead.id = 'composeLead';
  scale.id = 'composeScale';
  const gesture = el('select');
  gesture.id = 'composeGesture';
  const drone = options(el('select'), [['', tr('音階に合わせる')], ['on', tr('主音と五度を保つ')],
    ['off', tr('通常の和声')]], brief.drone == null ? '' : brief.drone ? 'on' : 'off');
  drone.id = 'composeDrone';
  const bars = number('composeBars', brief.bars, 2, 64),
    seed = number('composeSeed', brief.seed, 0, 4294967295);
  const tempo = number('composeTempo', brief.bpm || 110, 30, 300, 'any');
  const density = number('composeDensity', brief.density ?? 0.64, 0, 1, 'any');
  const swing = number('composeSwing', brief.swing ?? 0, 0, 1, 'any');
  const title = Object.assign(el('input'), {
    id: 'composeTitleText',
    value: brief.title ?? '',
    placeholder: tr('スタイル名を使う'),
  });
  const generator = options(
    el('select'),
    [['develop', tr('展開あり')],
     ...(supportsTakes ? [['develop03', tr('旧方式（0.3）')]] : []),
     ['classic', tr('旧方式（0.2）')]],
    supportsDevelopment ? brief.generator || 'develop' : 'classic'
  );
  generator.id = 'composeGenerator';
  generator.disabled = !supportsDevelopment;
  const arrangement = options(
    el('select'),
    [['adaptive', tr('区間に合わせる')], ['sparse', tr('少人数')], ['full', tr('厚め')], ['steady', tr('一定')]],
    brief.arrangement || 'adaptive'
  );
  arrangement.id = 'composeArrangement';
  const complexity = number('composeComplexity', brief.complexity ?? 0.52, 0, 1, 'any');
  const variation = number('composeVariation', brief.variation ?? 0.65, 0, 1, 'any');
  const structure = Object.assign(el('input'), {
    id: 'composeStructure',
    value: (brief.structure || []).map(sectionText).join(' '),
    placeholder: 'intro:2 theme:4 bridge:4@G reprise:4 outro:2',
  });
  const sectionField = field(tr('区間と小節数（任意）'), structure);
  sectionField.classList.add('sectionField');
  const form = Object.assign(el('input'), { id: 'composeForm', value: brief.form || '', placeholder: tr('自動選択'), maxLength: 32 });
  const progression = Object.assign(el('input'), {
    id: 'composeProgression',
    value: (brief.progression || []).join(' '),
    placeholder: tr('例　Dm7 G7 Cmaj7 A7'),
  });
  const motif = Object.assign(el('input'), {
    value: (brief.motif || []).join(' '),
    placeholder: tr('例　0 2 4 3 1'),
  });
  const repeat = Object.assign(el('input'), { type: 'checkbox', checked: !!brief.loop });
  const trio = options(el('select'), [
    ['', tr('自動選択')], ['0', tr('標準編成')],
    ['1', tr('別編成 1')], ['2', tr('別編成 2')],
  ], String(brief.ensemble ?? ''));
  trio.id = 'composeEnsemble';
  const ending = options(el('select'), [
    ['auto', tr('自動選択')], ['resolve', tr('主和音に戻る')], ['plagal', tr('変格終止')],
    ['hold', tr('長く伸ばす')], ['stop', tr('短く止める')], ['open', tr('余韻を残す')],
  ], brief.ending || 'auto');
  ending.id = 'composeEnding';
  const overrides = el('details', 'sectionField');
  overrides.open = !!brief.seeds;
  const pins = el('div', 'seedGrid');
  const domains = [
    ['melody', tr('旋律のシード')], ['harmony', tr('和声のシード')],
    ['rhythm', tr('リズムのシード')], ['arrangement', tr('編曲のシード')],
  ];
  const seedInputs = domains.map(([name, label]) => {
    const input = number('seed-' + name, brief.seeds?.[name] ?? '', 0, 4294967295);
    input.required = false;
    pins.append(field(label, input));
    return [name, input];
  });
  overrides.append(el('summary', '', tr('個別シード')), el('p', 'quiet', tr('空欄は共通のシードを使います。')), pins);
  const temperature = number('composeTemperature', brief.temperature ?? thermal?.default ?? 0.4, 0, 1, 'any');
  const custom = el('details', 'sectionField');
  custom.open = !!brief.temperatures;
  const levels = el('div', 'seedGrid');
  const heatLabels = [tr('旋律の温度'), tr('和声の温度'), tr('リズムの温度'), tr('編曲の温度')];
  const heatInputs = domains.map(([name], i) => {
    const input = number('temperature-' + name, brief.temperatures?.[name] ?? '', 0, 1, 'any');
    input.required = false;
    levels.append(field(heatLabels[i], input));
    return [name, input];
  });
  custom.append(el('summary', '', tr('個別の温度')), el('p', 'quiet', tr('空欄は共通の温度を使います。')), levels);
  const compareBy = options(el('select'), [
    ['all', tr('シードを変える')], ['temperature', tr('同じシードで温度を変える')],
  ], 'all');
  compareBy.id = 'compareBy';
  const tip = el('p', 'quiet sectionField');
  const notice = el('p', 'takeNotice');
  notice.id = 'takeNotice';
  notice.setAttribute('role', 'status');
  const takes = el('div', 'takeList');
  takes.id = 'compareTakes';
  const hint = el('p', 'quiet'),
    error = el('p', 'dialogError');
  error.setAttribute('role', 'alert');
  const updateStyle = (change) => {
    const item = styles.find((s) => s.id === style.value);
    const sound = lead.value || item.lead;
    const instrument = bank.instruments.find(s => s.id === (bank.synth.info[sound] ? 'synth' : sound));
    const valid = Object.entries(bank.expression.presets)
      .filter(([, curves]) => Object.keys(curves).every(k => instrument?.expression.includes(k)));
    const last = gesture.options.length ? gesture.value : brief.lead_gesture;
    options(gesture, [['', choice], ['plain', tr('装飾なし')],
      ...valid.map(([id]) => [id, gestureLabels[id] + ' · ' + id])],
      last === 'plain' || valid.some(([id]) => id === last) ? last : '');
    const defaults = bank.composer.scale_defaults?.[scale.value || item.scale];
    if (item.method) {
      method.options[0].textContent = choice + ' · ' + methodNames[item.method];
      performance.options[0].textContent = choice + ' · ' +
        (defaults ? tr('生楽器の響き') :
          item.performance === 'live' && generator.value === 'develop' ? tr('共鳴音源') : tr('従来音源'));
    }
    if (change) {
      tempo.value = item.bpm;
      swing.value = item.swing;
    }
    hint.textContent =
      tr('1小節 ') +
      item.beats_per_bar +
      tr(' 拍 ／ ') +
      (names[scale.value || item.scale] || item.scale) +
      ' ／ ' +
      tr('基本編成') + '　' + (lead.value || item.lead) +
      ' ＋ ' +
      item.harmony +
      ' ＋ ' +
      item.bass;
  };
  style.onchange = () => updateStyle(true);
  scale.onchange = lead.onchange = () => updateStyle(false);
  updateStyle(true);
  if (brief.bpm != null) tempo.value = brief.bpm;
  if (brief.swing != null) swing.value = brief.swing;
  fields.append(
    field(tr('スタイル検索'), search),
    field(tr('スタイル'), style),
    field(tr('作曲法'), method),
    field(tr('演奏音源'), performance),
    field(tr('主音'), root),
    field(tr('音階'), scale),
    field(tr('メロディーの音色'), lead),
    field(tr('旋律の奏法'), gesture),
    field(tr('伴奏の和声'), drone),
    field(tr('小節'), bars),
    field('BPM', tempo),
    field(tr('構成　1文字で2小節'), form),
    field(tr('音の密度　0〜1'), density),
    field(tr('シード'), seed),
    field(tr('コード　1小節ごと'), progression),
    field(tr('音型　音階の段数'), motif),
    field(tr('スウィング　0〜1'), swing),
    field(tr('曲名'), title),
    field(tr('ループ'), repeat),
    field(tr('生成方式'), generator),
    field(tr('和声の複雑さ　0〜1'), complexity),
    field(tr('旋律の変化　0〜1'), variation),
    field(tr('伴奏の編成'), arrangement),
    sectionField
  );
  if (supportsTakes) {
    fields.append(field(tr('楽器編成'), trio), field(tr('曲の終わり方'), ending));
    if (thermal) fields.append(field(tr('温度　0〜1'), temperature), tip, custom);
    fields.append(overrides);
    if (thermal) {
      const mode = field(tr('4案の比較方法'), compareBy);
      mode.classList.add('sectionField');
      fields.append(mode);
    }
  }
  const footer = el('div', 'panelFoot'),
    player = el('audio');
  player.controls = true;
  player.preload = 'none';
  player.hidden = true;
  const words = (s) => s.trim().split(/[\s,|]+/);
  const advice = el('p', 'quiet');
  advice.setAttribute('aria-live', 'polite');
  const available = el(
    'p',
    'quiet',
    tr('区間を入力すると小節数は合計値になります。使える区間　') + sections.join(', ')
  );
  if (arrangements.length)
    available.textContent += '　' + tr('例　theme:8 bridge:4@G!0.4 reprise:8　! は伴奏の強さ（0〜1）です。');
  function showNotice(bundle) {
    const codes = (bundle?.warnings || []).map(w => w.code);
    const messages = [];
    if (codes.includes('temperature_overridden') ||
        (!bundle && !temperature.disabled && heatInputs.every(([, input]) => input.value !== ''))) {
      messages.push(tr('個別温度が4項目とも固定されています。共通温度を使うには1項目以上を空欄にしてください。'));
    }
    if (codes.includes('duplicate_scores')) {
      messages.push(bundle.unique_scores === 1
        ? tr('全案が同じ楽譜です。固定した設定や作曲指示を見直してください。')
        : tr('同じ楽譜の候補があります。候補番号を確認してください。'));
    }
    if (codes.includes('same_notation'))
      messages.push(tr('違いはシードや音符の強弱だけです。音型やコード、リズムを変えてみてください。'));
    notice.hidden = !messages.length;
    notice.textContent = messages.join(' ');
  }
  let manualBars = bars.value;
  function updatePlan() {
    const classic = generator.value === 'classic';
    const modern = supportsTakes && generator.value === 'develop';
    method.disabled = !modern || !bank.composer.methods;
    performance.disabled = !bank.composer.performances;
    updateStyle(false);
    overrides.hidden = trio.disabled = !modern;
    custom.hidden = tip.hidden = temperature.disabled = compareBy.disabled = !modern || !thermal;
    for (const [, input] of heatInputs) input.disabled = temperature.disabled;
    if (compareBy.disabled) compareBy.value = 'all';
    showNotice();
    tip.textContent = tr('温度を上げるほど意外な選択が増えます。標準は0.4です。') +
      (compareBy.value === 'temperature' ? ' ' + tr('個別に指定した温度は固定されます。') : '');
    ending.disabled = !modern || repeat.checked;
    form.placeholder = modern ? tr('自動選択') : 'AABA';
    for (const [, input] of seedInputs) input.disabled = !modern;
    const fixed = !!progression.value.trim();
    const named = !classic && !!structure.value.trim();
    const plan = named ? parseSections(structure.value, sections) : [];
    const count = plan?.reduce((sum, item) => sum + item.bars, 0);
    structure.disabled = variation.disabled = available.hidden = classic;
    complexity.disabled = classic || fixed;
    arrangement.disabled = classic || !arrangements.length;
    if (!bars.disabled) manualBars = bars.value;
    bars.disabled = form.disabled = named;
    bars.value = named ? (count ?? '') : manualBars;
    let problem = '';
    if (!plan) problem = tr('区間は theme:8 bridge:4@G!0.4 reprise:8 のように指定します。');
    else if (arrangement.value === 'steady' && plan.some((s) => s.energy != null))
      problem = tr('区間の強さを指定する場合は「一定」以外の編成を選んでください。');
    else if (named && (count < 2 || count > 64)) problem = tr('合計は2〜64小節です。');
    else if (fixed && plan.some((s) => s.key)) problem = tr('区間で転調する場合はコードを空欄にしてください。');
    structure.setCustomValidity(problem);
    const cycle = fixed && words(progression.value).length < +bars.value;
    advice.textContent = problem || (cycle
      ? tr('指定したコードを先頭から繰り返します。自動で展開するにはコードを空欄にしてください。')
      : tr('コードと音型は空欄で自動生成します。'));
    return plan;
  }
  if (!supportsDevelopment) {
    generator.title = tr('新しい生成方式を使うには、GitHub Releases から対応する配布版を入手してください。');
    fields.append(el('p', 'quiet sectionField', generator.title));
  }
  updatePlan();
  function build() {
    const plan = updatePlan();
    for (const input of fields.querySelectorAll('input:enabled'))
      if (!input.reportValidity()) return null;
    const data = {
      version: 1,
      key: root.value,
      style: style.value,
      bars: +bars.value,
      bpm: +tempo.value,
      seed: +seed.value,
      density: +density.value,
      swing: +swing.value,
      loop: repeat.checked,
    };
    if (supportsDevelopment) data.generator = generator.value;
    if (!method.disabled && method.value) data.method = method.value;
    if (!performance.disabled && performance.value) data.performance = performance.value;
    if (!method.disabled && brief.grid && style.value === brief.style) data.grid = structuredClone(brief.grid);
    if (!arrangement.disabled) data.arrangement = arrangement.value;
    if (plan.length) data.structure = plan;
    else if (form.value.trim()) data.form = form.value.trim().toUpperCase();
    if (!trio.disabled && trio.value !== '') data.ensemble = Number(trio.value);
    if (!ending.disabled && ending.value !== 'auto') data.ending = ending.value;
    for (const [name, input] of seedInputs) {
      if (!input.disabled && input.value !== '') (data.seeds ??= {})[name] = Number(input.value);
    }
    if (!temperature.disabled) data.temperature = +temperature.value;
    for (const [name, input] of heatInputs) {
      if (!input.disabled && input.value !== '') (data.temperatures ??= {})[name] = Number(input.value);
    }
    if (!variation.disabled) data.variation = +variation.value;
    if (!complexity.disabled) data.complexity = +complexity.value;
    if (title.value || brief.title === '') data.title = title.value;
    if (scale.value) data.scale = scale.value;
    if (lead.value) data.lead = lead.value;
    if (gesture.value) data.lead_gesture = gesture.value;
    if (drone.value) data.drone = drone.value === 'on';
    if (brief.temperament) data.temperament = structuredClone(brief.temperament);
    if (brief.tuning_cents) data.tuning_cents = [...brief.tuning_cents];
    if (progression.value.trim()) data.progression = words(progression.value);
    if (motif.value.trim()) data.motif = words(motif.value).map(Number);
    return data;
  }
  let token = 0,
    url = '';
  function stop() {
    ++token;
    player.pause();
    player.hidden = true;
    if (url) URL.revokeObjectURL(url);
    url = '';
    error.textContent = '';
    preview.disabled = false;
    use.disabled = false;
  }
  function showTakes(bundle, active) {
    const selectedBrief = bundle.candidates[active - 1].brief;
    seed.value = selectedBrief.seed;
    if (!temperature.disabled) temperature.value = selectedBrief.temperature;
    takes.replaceChildren(
      el('b', '', tr('選択中の案との類似度')),
      el('p', 'quiet', tr('全体') + '  ·  ' + tr('旋律・リズム・和声・ドラムの順'))
    );
    showNotice(bundle);
    // A rounded percentage describes similarity, never exact equality.
    const percent = (value) => {
      if (value == null) return '–';
      if (value < 1 && value >= 0.995) return '>99%';
      return Math.round(value * 100) + '%';
    };
    for (const take of bundle.candidates) {
      const row = el('div', 'takeRow');
      const selected = take.index === active;
      const pick = button(selected ? tr('選択中') : tr('選択'), () => {
        stop();
        showTakes(bundle, take.index);
      }, selected ? 'accent' : '');
      pick.disabled = selected;
      const meta = el('div');
      const players = take.score.parts.slice(0, 3).map(p => p.patch || p.instrument);
      const info = bundle.vary === 'temperature'
        ? tr('温度') + ' ' + take.brief.temperature + '  ·  ' + tr('シード') + ' ' + take.brief.seed
        : tr('シード') + ' ' + take.brief.seed;
      meta.append(el('b', '', tr('候補') + ' ' + take.index + '  ·  ' + info),
                  el('div', 'quiet', players.join(' / ')));
      const group = bundle.duplicate_groups?.find(indices => indices.includes(take.index));
      if (group && group[0] !== take.index)
        meta.append(el('div', 'sameScore', tr('候補 {n} と同じ楽譜').replace('{n}', group[0])));
      let values = '—';
      if (!selected) {
        const pair = bundle.pairs.find(p => p.left === Math.min(active, take.index) &&
                                             p.right === Math.max(active, take.index));
        const s = pair.similarity;
        values = percent(s.overall) + '  ·  ' +
          [s.melody, s.rhythm, s.harmony, s.drums].map(percent).join(' / ');
      }
      row.append(meta, el('span', 'takeValues', values), pick);
      takes.append(row);
    }
    takes.append(el('p', 'quiet', tr('選んだ案を下のボタンで試聴・保存できます。')));
  }
  async function compareTakes() {
    const data = build();
    if (!data) return;
    stop();
    const tag = token;
    error.textContent = tr('案を作成中…');
    try {
      const sweep = !compareBy.disabled && compareBy.value === 'temperature';
      const bundle = await request(sweep ? 'temperatures' : 'candidates', data);
      if (tag !== token) return;
      error.textContent = '';
      showTakes(bundle, 1);
      (notice.hidden ? takes : notice).scrollIntoView({ block: 'start' });
    } catch (e) {
      if (tag === token) error.textContent = e.message;
    }
  }
  async function generate(action) {
    const data = build();
    if (!data) return;
    stop();
    const tag = token;
    preview.disabled = use.disabled = true;
    try {
      error.textContent = tr('フレーズを組み立てています…');
      const reply = await request('compose', data);
      if (tag !== token) return;
      error.textContent = '';
      if (action === 'save') {
        saveJSON(data, 'composition-brief');
        return;
      }
      if (action === 'apply') {
        if (await apply(reply.score)) {
          rememberBrief(data);
          panel.close();
        }
        return;
      }
      error.textContent = tr('試聴用の音声を準備しています…');
      const blob = await request('render', reply.score, true);
      if (tag !== token) return;
      player.src = url = URL.createObjectURL(blob);
      player.hidden = false;
      error.textContent = '';
      await player.play();
    } catch (e) {
      if (tag === token) error.textContent = e.message;
    } finally {
      if (tag === token) preview.disabled = use.disabled = false;
    }
  }
  const preview = button(tr('試聴'), () => generate('play')),
    use = button(tr('この曲を開く'), () => generate('apply'), 'primary');
  preview.id = 'previewBrief';
  use.id = 'applyBrief';
  if (supportsTakes) {
    const compare = button(tr('4案を比較'), compareTakes, 'accent');
    compare.id = 'makeTakes';
    footer.append(compare);
  }
  footer.append(
    button(tr('新しいシード'), () => {
      takes.replaceChildren();
      stop();
      seed.value = freshSeed();
      showNotice();
    }),
    button(tr('指示を保存'), () => generate('save')),
    preview,
    use
  );
  fields.oninput = (event) => {
    stop();
    takes.replaceChildren();
    if ([generator, structure, progression, bars, arrangement, repeat, compareBy].includes(event.target)) updatePlan();
    else showNotice();
  };
  panel.onclose = stop;
  panel.append(
    hint,
    fields,
    available,
    advice,
    notice,
    takes,
    error,
    player,
    footer
  );
  panel.showModal();
}
