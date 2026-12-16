import { barLines } from './conductor.js';
import { tr } from './i18n.js';
import {
  $,
  button,
  choose,
  clamp,
  clone,
  el,
  midi,
  numeric,
  pitchName,
  round,
  canvasContext,
  status,
} from './api.js';

const LEFT = 51,
  TOP = 24;
const dark = (n) => [1, 3, 6, 8, 10].includes(n % 12);
const articulations = () => [
  ['normal', tr('標準')],
  ['short', tr('短く')],
  ['accent', tr('強調')],
  ['mute', tr('ミュート')],
  ['tenuto', tr('保持')],
];

// Only the visible rows and beats are painted. The scroll space represents
// the full score even when it is much larger than the browser canvas limit.
export class Roll {
  constructor(callbacks) {
    this.cb = callbacks;
    this.canvas = $('roll');
    this.scroll = $('rollScroll');
    this.zoom = 1;
    this.selected = -1;
    this.position = 0;
    this.scroll.onscroll = () => this.paint();
    this.canvas.onpointerdown = (e) => this.down(e);
    this.canvas.onpointermove = (e) => this.move(e);
    this.canvas.onpointerup = (e) => this.up(e);
    this.canvas.onpointercancel = () => {
      if (this.drag) this.notes = this.drag.original;
      this.drag = null;
      this.paint();
    };
    this.canvas.oncontextmenu = (e) => e.preventDefault();
    $('zoomIn').onclick = () => this.scale(1.4);
    $('zoomOut').onclick = () => this.scale(1 / 1.4);
    $('grid').onchange = () => this.paint();
    new ResizeObserver(() => this.resize()).observe(this.scroll);
  }
  get step() {
    return +$('grid').value;
  }
  set(score, part, flat, color, drum, reset = false) {
    this.score = score;
    this.color = color;
    this.drum = drum;
    this.part = part;
    this.locked = !!(part.pattern || part.cycle || part.start || part.end || part.transpose);
    this.notes = clone(this.locked ? flat.notes : part.notes);
    if (reset || this.selected >= this.notes.length) this.selected = -1;
    if (reset) this.zoom = 1;
    this.resize();
    if (reset) this.center();
    this.controls();
  }
  center() {
    if (!this.notes || !this.scroll.clientHeight) return;
    const pitches = this.notes.map((note) => midi(note[1]));
    const middle = pitches.length ? (Math.max(...pitches) + Math.min(...pitches)) / 2 : 60;
    this.scroll.scrollTop = this.drum
      ? 0
      : (108 - middle + 0.5) * this.h - (this.scroll.clientHeight - TOP) / 2;
    this.scroll.scrollLeft = 0;
    this.paint();
  }
  resize() {
    if (!this.notes || !this.scroll.clientWidth) return;
    const w = this.scroll.clientWidth,
      h = this.scroll.clientHeight;
    const middleRow = this.h ? (this.scroll.scrollTop + (this.viewHeight - TOP) / 2) / this.h : null;
    const firstBeat = this.w ? this.scroll.scrollLeft / this.w : 0;
    this.w = Math.max(10, ((w - LEFT - 3) / Math.min(this.score.beats, 16)) * this.zoom);
    this.h = this.drum ? Math.max(36, h - TOP - 3) : clamp(Math.round((h - TOP) / 17), 14, 24);
    Object.assign($('rollSpace').style, {
      width: Math.max(w, Math.ceil(LEFT + this.score.beats * this.w)) + 'px',
      height: Math.max(h, TOP + (this.drum ? 1 : 88) * this.h) + 'px',
    });
    Object.assign(this.canvas.style, { width: w + 'px', height: h + 'px' });
    this.ctx = canvasContext(this.canvas, w, h);
    if (middleRow !== null && !this.drum) this.scroll.scrollTop = middleRow * this.h - (h - TOP) / 2;
    this.viewHeight = h;
    this.scroll.scrollLeft = firstBeat * this.w;
    this.paint();
    this.cursor(this.position);
  }
  scale(multiplier) {
    const x = this.scroll.scrollLeft / this.w;
    this.zoom = clamp(this.zoom * multiplier, 0.4, 5);
    this.resize();
    this.scroll.scrollLeft = x * this.w;
  }
  cursor(beat, follow = false) {
    this.position = beat;
    const x = LEFT + beat * (this.w || 1);
    $('cursor').style.left = x + 'px';
    if (follow && this.scroll.clientWidth && !this.drag) {
      const right = this.scroll.scrollLeft + this.scroll.clientWidth;
      if (x >= right - 2 || x < this.scroll.scrollLeft + LEFT)
        this.scroll.scrollLeft = Math.max(0, x - LEFT - 8);
    }
  }
  row(n) {
    return this.drum ? 0 : 108 - n;
  }
  paint() {
    if (!this.notes || !this.ctx || !this.scroll.clientWidth) return;
    const c = this.ctx,
      w = this.scroll.clientWidth,
      h = this.scroll.clientHeight;
    const sx = this.scroll.scrollLeft,
      sy = this.scroll.scrollTop,
      row = this.h;
    c.clearRect(0, 0, w, h);
    c.font = '11px Consolas,monospace';
    const rect = (x, y, a, b, color) => {
      c.fillStyle = color;
      c.fillRect(x, y, a, b);
    };
    const caption = (text, x, y, color) => {
      c.fillStyle = color;
      c.fillText(text, x, y);
    };
    for (let k = 0; k < (this.drum ? 1 : 88); k++) {
      const n = this.drum ? 60 : 108 - k,
        y = TOP + k * row - sy;
      if (y + row <= TOP || y > h) continue;
      rect(0, y, w, row - 1, dark(n) ? '#171c21' : '#1e252b');
      rect(0, y, LEFT - 1, row - 1, dark(n) ? '#20262c' : '#303740');
      if (this.drum || row >= 14 || n % 12 === 0)
        caption(this.drum ? 'HIT' : pitchName(n), 9, y + row / 2 + 4, n % 12 === 0 ? '#fff' : '#b7c1ca');
    }
    rect(0, 0, w, TOP, '#14191e');
    const a = Math.max(0, Math.floor(sx / this.w)),
      b = Math.min(this.score.beats, Math.ceil((sx + w) / this.w));
    const step = this.step;
    const bars = new Set(barLines(this.score));
    for (let k = a; k <= b; k++) {
      let x = Math.round(LEFT + k * this.w - sx);
      if (x >= LEFT) {
        rect(x, TOP, 1, h, bars.has(k) ? '#505b65' : '#363f49');
        if (k < this.score.beats && (this.w > 26 || bars.has(k)))
          caption(k + '', x + 5, 16, bars.has(k) ? '#f0f2f3' : '#9aa6af');
      }
      if (step * this.w >= 7)
        for (let j = 1; j < Math.round(1 / step); j++) {
          const xx = Math.round(x + j * step * this.w);
          if (xx >= LEFT) rect(xx, TOP, 1, h, '#2a3138');
        }
    }
    for (const at of bars) {
      if (at < a || at > b || Number.isInteger(at)) continue;
      const x = Math.round(LEFT + at * this.w - sx);
      if (x >= LEFT) rect(x, TOP, 1, h, '#505b65');
    }
    caption('BEAT', 8, 16, '#8c99a5');
    c.save();
    c.beginPath();
    c.rect(LEFT, TOP, w - LEFT, h - TOP);
    c.clip();
    this.notes.forEach(([at, pitch, dur, vel = 0.8], i) => {
      const x = LEFT + at * this.w - sx,
        y = TOP + this.row(midi(pitch)) * row - sy;
      const width = Math.max(3, dur * this.w - 1.7);
      if (x + width < LEFT || x > w || y + row < TOP || y > h) return;
      c.globalAlpha = 0.45 + vel * 0.55;
      c.fillStyle = this.color;
      c.beginPath();
      c.roundRect(x + 1, y + 1, width, row - 2, Math.min(4, row / 5));
      c.fill();
      c.globalAlpha = 1;
      if (i === this.selected) {
        c.strokeStyle = '#fff';
        c.lineWidth = 1.6;
        c.stroke();
      }
      if (width > 31 && row > 13)
        caption(this.drum ? 'x' : pitchName(midi(pitch)), x + 6, y + row / 2 + 3.5, '#12252a');
      const shape = this.cb.curve(this.notes[i]);
      if (shape && width > 14) {
        const points = shape.bend || shape.pressure || shape.breath;
        if (points?.length && width > 33) {
          const max = Math.max(1, ...points.map((p) => Math.abs(p[1])));
          c.beginPath();
          const start = width > 68 ? 34 : 4;
          for (const [t, v] of points)
            c.lineTo(x + start + (width - start - 5) * t, y + row * 0.56 - (v / max) * row * 0.3);
          c.lineWidth = 1.3;
          c.strokeStyle = '#152333a0';
          c.stroke();
        } else rect(x + width - 9, y + 4, 3, 3, '#172933c0');
      }
      if (width > 16) rect(x + width - 3, y + 4, 1, row - 8, '#17293370');
    });
    c.restore();
  }
  point(e) {
    const box = this.canvas.getBoundingClientRect();
    const x = e.clientX - box.left,
      y = e.clientY - box.top;
    const beat = clamp((x - LEFT + this.scroll.scrollLeft) / this.w, 0, this.score.beats);
    const pitch = this.drum
      ? 60
      : clamp(108 - Math.floor((y - TOP + this.scroll.scrollTop) / this.h), 21, 108);
    return { x, y, beat, pitch };
  }
  hit(point) {
    for (let i = this.notes.length - 1; i >= 0; i--) {
      const [t, n, d] = this.notes[i];
      if (midi(n) === point.pitch && point.beat >= t && point.beat < t + Math.max(d, 3 / this.w)) return i;
    }
    return -1;
  }
  snap(x) {
    return round(Math.round(x / this.step) * this.step, 8);
  }
  down(e) {
    if (this.drag || !this.notes || e.button === 1) return;
    this.scroll.focus({ preventScroll: true });
    const p = this.point(e);
    if (p.y < TOP) {
      this.cb.seek(this.snap(p.beat));
      return;
    }
    if (p.x < LEFT) {
      this.cb.play(p.pitch);
      return;
    }
    const i = this.hit(p);
    if (this.locked) {
      if (i >= 0) this.cb.play(p.pitch, this.notes[i]);
      status(tr('自動演奏の音符を編集するには「音符に展開」を押します。'));
      return;
    }
    this.selected = i;
    if (e.button === 2) {
      this.remove();
      return;
    }
    const original = clone(this.notes);
    if (i < 0) {
      const at = round(Math.floor(p.beat / this.step) * this.step, 8);
      if (at >= this.score.beats) return;
      this.notes.push([
        at,
        this.drum ? 'x' : pitchName(p.pitch),
        Math.min(this.step, this.score.beats - at),
        0.78,
      ]);
      this.selected = this.notes.length - 1;
    }
    const row = this.notes[this.selected];
    this.drag = {
      p,
      original,
      row: clone(row),
      resize: i < 0 || (row[0] + row[2] - p.beat) * this.w < Math.min(10, row[2] * this.w * 0.38),
      changed: i < 0,
    };
    this.canvas.setPointerCapture(e.pointerId);
    this.cb.play(p.pitch, row);
    this.paint();
    this.controls();
  }
  move(e) {
    if (!this.drag) return;
    const p = this.point(e),
      { row, resize } = this.drag;
    const note = this.notes[this.selected];
    const dt = this.snap(p.beat - this.drag.p.beat);
    if (!dt && !this.drag.changed && p.pitch === this.drag.p.pitch) return;
    if (resize) note[2] = Math.min(this.score.beats - row[0], Math.max(this.step * 0.5, row[2] + dt));
    else {
      note[0] = clamp(round(row[0] + dt, 8), 0, this.score.beats - row[2]);
      if (!this.drum) note[1] = pitchName(p.pitch);
    }
    this.drag.changed = true;
    this.paint();
  }
  up() {
    if (!this.drag) return;
    const changed = this.drag.changed;
    this.drag = null;
    if (changed) this.commit();
    else this.controls();
  }
  commit() {
    this.cb.change(clone(this.notes));
    this.paint();
    this.controls();
  }
  remove() {
    if (this.selected < 0 || this.locked) return;
    if (this.notes.length === 1) {
      status(tr('最後の1音は移動するか、パートごと削除してください。'), 'bad');
      return;
    }
    this.notes.splice(this.selected, 1);
    this.selected = -1;
    this.commit();
  }
  insert(n, at) {
    if (this.locked || at >= this.score.beats) return false;
    const duration = Math.min(this.step * 0.91, this.score.beats - at);
    this.notes.push([at, this.drum ? 'x' : pitchName(n), round(duration, 8), 0.78]);
    this.selected = this.notes.length - 1;
    this.commit();
    return true;
  }
  controls() {
    const box = $('eventBar');
    if (this.locked) {
      box.replaceChildren(
        el('strong', '', this.notes.length + tr(' 音')),
        el('span', '', tr('自動演奏・繰り返しを個別に編集')),
        button(tr('音符に展開'), this.cb.expand, 'primary')
      );
      return;
    }
    if (this.selected < 0) {
      box.replaceChildren(
        el('strong', '', this.notes.length + tr(' 音')),
        el('span', '', tr('クリックで追加　·　ドラッグで移動　·　右端で長さを変更　·　右クリックで削除'))
      );
      return;
    }
    const n = this.notes[this.selected];
    if (!n) return;
    const set = (i, value) => {
      n[i] = value;
      this.commit();
    };
    const fields = [numeric(tr('開始'), round(n[0]), 0, this.score.beats - n[2], 0.01, (v) => set(0, v))];
    if (!this.drum)
      fields.push(numeric(tr('音高'), midi(n[1]), 21, 108, 1, (v) => set(1, pitchName(Math.round(v)))));
    fields.push(
      numeric(tr('長さ'), round(n[2]), 0.001, this.score.beats - n[0], 0.01, (v) => set(2, v)),
      numeric(tr('強さ'), n[3] ?? 0.8, 0.01, 1, 0.01, (v) => set(3, v)),
      choose(tr('奏法'), articulations(), n[4] || 'normal', (v) => {
        n[3] ??= 0.8;
        set(4, v);
      }),
      button(n[5] ? tr('表現 •') : tr('表現'), () => this.cb.expression(this.selected), 'accent', tr('この音だけの表現')),
      button(tr('削除'), () => this.remove())
    );
    box.replaceChildren(...fields);
  }
}
