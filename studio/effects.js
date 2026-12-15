import { tr } from './i18n.js';
import { $, el, button, slider, clone, options } from './api.js';

const labels = {
  get mix() { return tr('効果量'); },
  get hz() { return tr('周波数 Hz'); },
  get rate_hz() { return tr('速さ Hz'); },
  get depth() { return tr('深さ'); },
  get q() { return 'Q'; },
  get db() { return tr('増減 dB'); },
  get threshold_db() { return tr('しきい値 dB'); },
  get ratio() { return tr('比率'); },
  get attack_ms() { return tr('アタック ms'); },
  get release_ms() { return tr('リリース ms'); },
  get makeup_db() { return tr('補正 dB'); },
  get drive_db() { return tr('ドライブ dB'); },
  get tone_hz() { return tr('明るさ Hz'); },
  get bits() { return tr('ビット'); },
  get hold() { return tr('保持サンプル'); },
  get feedback() { return tr('帰還'); },
  get delay_ms() { return tr('遅延 ms'); },
  get split_hz() { return tr('分割 Hz'); },
};

export function effectPanel(part, flat, bank, change) {
  const panel = $('fxTab'),
    list = clone(flat.inserts ?? []);
  const row = el('div', 'sectionTitle'),
    addType = options(
      el('select'),
      Object.entries(bank).map(([id, spec]) => [id, spec.label_ja]),
      'eq'
    );
  const update = (rebuild = true) => change({ inserts: clone(list) }, rebuild);
  const add = button(
    tr('＋ 追加'),
    () => {
      list.push({ type: addType.value });
      update();
    },
    'primary'
  );
  add.disabled = list.length >= 6;
  add.id = 'insertAdd';
  addType.id = 'insertType';
  addType.setAttribute('aria-label', tr('エフェクトの種類'));
  row.append(el('h3', '', part.id + '　' + list.length + ' / 6'), addType, add);
  const rack = el('div', 'rack');
  panel.replaceChildren(
    row,
    el(
      'p',
      'helper',
      tr('上から順に音を加工し、パートの残響と遅延に送ります。効果量を 0 にすると元の音と比較できます。')
    ),
    rack
  );
  list.forEach((fx, i) => {
    const spec = bank[fx.type];
    const card = el('section', 'wide effectCard'),
      head = el('div', 'sectionTitle'),
      controls = el('div', 'controls');
    card.dataset.fx = fx.type;
    function move(by) {
      list.splice(i + by, 0, list.splice(i, 1)[0]);
      update();
    }
    const up = button('↑', () => move(-1), '', tr('前の段へ')),
      down = button('↓', () => move(1), '', tr('後の段へ'));
    up.disabled = i === 0;
    down.disabled = i + 1 === list.length;
    head.append(
      el('h3', '', i + 1 + '　' + spec.label_ja),
      up,
      down,
      button(tr('削除'), () => {
        list.splice(i, 1);
        update();
      })
    );
    for (const name of ['mix', ...Object.keys(spec.controls).filter((k) => k !== 'mix')]) {
      const [lo, hi] = spec.controls[name];
      const step = spec.integers.includes(name) || hi >= 1000 ? 1 : hi >= 100 ? 0.1 : 0.01;
      controls.append(
        slider(labels[name] || name, fx[name], lo, hi, step, (v) => {
          fx[name] = v;
          update(false);
        })
      );
    }
    card.append(head, controls);
    rack.append(card);
  });
}
