import { button, clone, el, options, request } from './api.js';
import { barLines, secondsAt } from './conductor.js';
import { tr } from './i18n.js';

const actions = [
  ['regenerate', '部分再生成', 'Regenerate'],
  ['harmonize', '自動和声付け', 'Harmonize'],
  ['reharmonize', 'リハーモナイズ', 'Reharmonize'],
  ['invert', '反転', 'Invert'],
  ['augment', '拡大 ×2', 'Augment ×2'],
  ['diminish', '縮小 ×½', 'Diminish ×½'],
  ['imitate', '模倣', 'Imitate'],
  ['counter', '対旋律', 'Countermelody'],
  ['reprise', '主題の再現', 'Reprise'],
  ['timing', 'テンポ・拍子', 'Tempo & meter'],
  ['search', '過去曲を検索', 'Search scores'],
];
const messages = {
  wide_leap: ['大きな跳躍', 'Wide leap'],
  repeated_bar: ['同じ小節の反復', 'Repeated bars'],
  register_overlap: ['音域の重なり', 'Register overlap'],
};

// A proposal stays in this dialog until the owner accepts it.
// A fresh generation token invalidates old previews after any input change.
export function openRevision(score, index, position, apply) {
  const en = document.documentElement.lang === 'en';
  const text = (ja, english) => en ? english : ja;
  const panel = el('dialog', 'workDialog revision');
  panel.id = 'revisionPanel';
  const head = el('div', 'panelHead');
  const title = el('div');
  title.append(el('div', 'eyebrow', 'YURANEVO   /   05'), el('h2', '', tr('部分編集')));
  const close = button('×', () => panel.close(), 'plain');
  close.setAttribute('aria-label', text('閉じる', 'Close'));
  head.append(title, close);
  const lines = barLines(score), count = lines.length;
  lines.push(score.beats);
  const nextLine = lines.findIndex(b => b > position);
  const start = nextLine < 1 ? count : nextLine;
  const inputs = el('div', 'revFields');
  const number = (value, min, max, step = 1) =>
    Object.assign(el('input'), { type: 'number', required: true, value, min, max, step });
  function field(parent, id, name, input) {
    const label = el('label', '', name);
    input.id = id;
    label.append(input);
    parent.append(label);
    return input;
  }
  const action = field(inputs, 'revAction', text('編集方法', 'Action'),
    options(el('select'), actions.map(([k, ja, english]) => [k, text(ja, english)]), 'regenerate'));
  const first = field(inputs, 'revFirst', text('開始小節', 'First bar'), number(start, 1, count));
  const last = field(inputs, 'revLast', text('終了小節', 'Last bar'), number(Math.min(count, start + 1), 1, count));
  const barStrip = el('div', 'barStrip');
  const details = el('div', 'revDetails');
  const caption = el('p', 'quiet');
  const output = el('div', 'revOutput');
  output.setAttribute('role', 'status');
  const error = el('div', 'dialogError');
  const audio = el('audio');
  audio.hidden = true;
  audio.controls = true;
  const foot = el('div', 'panelFoot');
  const diagnose = button(text('診断', 'Diagnose'), () => run(true));
  const build = button('', () => run(false), 'accent');
  const before = button(text('A  変更前', 'A  Original'), () => listen(false));
  const after = button(text('B  変更後', 'B  Revised'), () => listen(true));
  const commit = button(text('適用', 'Apply'), async () => {
    if (!proposal) return;
    stop();
    commit.disabled = true;
    const target = proposal.revision?.changed_parts[0];
    const i = proposal.score.parts.findIndex(p => p.id === target);
    if (await apply(proposal.score, i < 0 ? index : i)) panel.close();
    else commit.disabled = false;
  }, 'primary');
  foot.append(diagnose, build, before, after, commit);
  panel.append(head, inputs, barStrip, details, caption, output, error, audio, foot);
  let proposal, controls, token = 0, endTime = 0;
  const urls = new Map();
  function stop() {
    token++;
    audio.pause();
    audio.hidden = true;
    audio.removeAttribute('src');
    audio.load();
    before.classList.remove('accent');
    after.classList.remove('accent');
  }
  function reset() {
    stop();
    proposal = null;
    for (const url of urls.values()) URL.revokeObjectURL(url);
    urls.clear();
    after.disabled = commit.disabled = true;
    output.replaceChildren();
    error.textContent = '';
    const low = +first.value, high = +last.value;
    barStrip.replaceChildren();
    const begin = Math.max(1, Math.min(count - 15, low - 4));
    for (let i = begin; i <= Math.min(count, begin + 15); i++) {
      const b = button(String(i), e => {
        if (e.shiftKey) {
          last.value = Math.max(+first.value, i);
          first.value = Math.min(+first.value, i);
        } else first.value = last.value = i;
        reset();
      });
      b.setAttribute('aria-pressed', String(low <= i && i <= high));
      barStrip.append(b);
    }
  }
  function configure() {
    details.replaceChildren();
    const type = action.value, parts = score.parts.map(p => p.id);
    build.textContent = type === 'search' ? text('検索', 'Search') : text('案を作る', 'Create take');
    caption.textContent = text('小節をクリック、Shiftでもう一端を指定。適用後も元に戻せます。',
      'Click a bar, then Shift-click the other end. You can undo after applying.');
    controls = {};
    const put = (key, label, input) => controls[key] = field(details, 'rev-' + key, label, input);
    if (type === 'regenerate') {
      const group = el('div', 'revTracks');
      group.append(el('small', '', text('変更するパートのみ選択', 'Select only parts to change')));
      parts.forEach((id, i) => {
        const box = Object.assign(el('input'), { type: 'checkbox', checked: i === index, value: id });
        const label = el('label');
        label.append(box, document.createTextNode(id));
        group.append(label);
      });
      details.append(group);
      put('density', text('音の密度', 'Density'), number(.7, 0, 1, .05));
      put('seed', text('編集用シード', 'Edit seed'), number(((score.seed ?? 1) + 1) >>> 0, 0, 4294967295));
      return;
    }
    if (type === 'timing') {
      put('bpm', text('開始 BPM', 'Initial BPM'), number(score.bpm, 30, 300, 'any'));
      put('end', text('終点 BPM', 'Target BPM'), number(Math.max(30, Math.round(score.bpm * .8)),30,300,'any'));
      const ramp = button(text('選択範囲に変化を追加', 'Ramp over selection'), () => {
        try {
          const [a, b] = beats();
          const map = JSON.parse(controls.tempo.value);
          const prior = map.filter(row => row[0] < a);
          const bpm = map.find(row => row[0] === a)?.[1] ?? prior.at(-1)?.[1] ?? +controls.bpm.value;
          if (a) prior.push([a, bpm]);
          controls.tempo.value = JSON.stringify([...prior, [b,+controls.end.value], ...map.filter(row => row[0] > b)]);
          reset();
        } catch (e) { error.textContent = e.message; }
      });
      details.append(ramp);
      for (const k of ['tempo','meter']) {
        const input = Object.assign(el('textarea'), {rows:2, value:JSON.stringify(score[k] || [])});
        put(k, k === 'tempo' ? text('テンポ [拍, BPM]', 'Tempo [beat, BPM]') :
          text('拍子 [拍, 分子, 分母]', 'Meter [beat, numerator, denominator]'), input);
      }
      caption.textContent = text('曲全体の設定です。位置は0から始まる四分音符の拍数。拍子変更で既存の音符は移動しません。',
        'Whole score. Positions are quarter notes from zero. Meter changes keep note positions.');
      return;
    }
    put('source', text('旋律パート', 'Melody part'), options(el('select'), parts, parts[index]));
    if (type === 'search') {
      put('library', text('比較する楽譜', 'Score files'), Object.assign(el('input'),
        { type:'file', accept:'.json', multiple:true, required:true }));
    } else if (type.endsWith('harmonize')) {
      put('key', text('主音', 'Key'), options(el('select'), 'C Db D Eb E F F# G Ab A Bb B'.split(' '), 'C'));
      put('mode', text('調性', 'Mode'), options(el('select'), [['major',text('長調','Major')],['minor',text('短調','Minor')]], 'major'));
      put('color', text('和音', 'Voicings'), options(el('select'), [['plain',text('基本','Plain')],['jazz',text('ジャズ','Jazz')]], 'plain'));
    } else {
      put('from', text('主題の開始小節', 'Source first bar'), number(1,1,count));
      put('to', text('主題の終了小節', 'Source last bar'), number(Math.min(2,count),1,count));
      if (type !== 'counter') put('semitones', text('移調（半音）','Transpose'), number(type === 'imitate' ? -12 : 0,-48,48));
    }
  }

  function beats() {
    if (!first.checkValidity() || !last.checkValidity() || +first.value > +last.value)
      throw Error(text('小節の範囲を確認してください。', 'Check the first and last bar.'));
    return [lines[+first.value - 1], lines[+last.value]];
  }
  async function run(check) {
    reset();
    const tag = token, type = action.value;
    try {
      if (check) {
        const report = await request('diagnose', score);
        if (tag !== token) return;
        output.textContent = text('確認ポイント ', 'Listening suggestions · ') + report.total;
        for (const item of report.findings) {
          const bars = item.bar + (item.last_bar ? '–' + item.last_bar : '');
          const label = bars + '  ·  ' + item.part + (item.other ? ' / ' + item.other : '') +
            '  ·  ' + text(...messages[item.code]);
          output.append(button(label, () => {
            first.value = item.bar;
            last.value = item.last_bar || item.bar;
            reset();
          }));
        }
        return;
      }
      beats();
      for (const element of Object.values(controls)) if (!element.reportValidity()) return;
      const data = { score, action:type, bars:[+first.value, +last.value] };
      if (type === 'timing') {
        const next = clone(score);
        next.bpm = +controls.bpm.value;
        for (const key of ['tempo','meter']) {
          const map = JSON.parse(controls[key].value);
          if (!Array.isArray(map)) throw Error(text('配列を指定してください。', 'Expected an array.'));
          if (map.length) next[key] = map;
          else delete next[key];
        }
        const meta = await request('validate', next);
        if (tag !== token) return;
        proposal = { score:next };
        output.textContent = meta.seconds.toFixed(2) + ' s';
      } else if (type === 'search') {
        const files = Array.from(controls.library.files);
        if (files.length > 64 || files.reduce((n,file) => n + file.size, 0) > 8388608)
          throw Error(text('64曲・8 MiBまでです。', 'Use up to 64 scores and 8 MiB.'));
        const library = await Promise.all(files.map(async file => JSON.parse(await file.text())));
        const result = await request('search', {score, library, bars:data.bars, source:controls.source.value});
        if (tag !== token) return;
        output.textContent = result.matches.map(m => files[m.library_index].name + '  ·  ' + m.part +
          '  ·  ' + text('小節 ', 'Bar ') + m.bar + '  ·  ' + (100*m.similarity).toFixed(1) + '%').join('\n') ||
          text('該当なし', 'No matches');
        return;
      } else {
        if (type === 'regenerate') {
          data.parts = [...details.querySelectorAll(':checked')].map(n => n.value);
          if (!data.parts.length) throw Error(text('パートを選択してください。', 'Select a part.'));
        }
        if (controls.from) data.source_bars = [+controls.from.value, +controls.to.value];
        for (const [key, node] of Object.entries(controls))
          if (!['from','to'].includes(key)) data[key] = node.type === 'number' ? +node.value : node.value;
        const result = await request('revise', data);
        if (tag !== token) return;
        proposal = result;
        output.textContent = result.revision.changed_parts.join('  ·  ') +
          (result.chords ? '\n' + result.chords.map(c => c[1]).join('   ') : '') +
          (result.omitted_gestures ? '\n' + text('移し先で省いた奏法 ', 'Omitted gestures · ') +
            result.omitted_gestures.join(', ') : '');
      }
      after.disabled = commit.disabled = false;
    } catch (e) { if (tag === token) error.textContent = e.message; }
  }
  async function listen(revised) {
    stop();
    const tag = token, selected = revised ? proposal.score : score;
    const b = revised ? after : before;
    b.classList.add('accent');
    try {
      const [a, end] = beats();
      error.textContent = text('音声を準備中…', 'Rendering…');
      if (!urls.has(revised)) {
        const blob = await request('render', selected, true);
        if (tag !== token) return;
        urls.set(revised, URL.createObjectURL(blob));
      }
      error.textContent = '';
      audio.src = urls.get(revised);
      audio.hidden = false;
      endTime = secondsAt(selected, end);
      audio.currentTime = secondsAt(selected, a);
      await audio.play();
    } catch (e) { if (tag === token) error.textContent = e.message; }
  }
  audio.ontimeupdate = () => { if (audio.currentTime >= endTime) audio.pause(); };
  action.onchange = () => { configure(); reset(); };
  inputs.oninput = details.oninput = reset;
  panel.onclose = () => { reset(); panel.remove(); };
  document.body.append(panel);
  configure();
  reset();
  panel.showModal();
}
