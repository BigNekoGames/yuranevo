// Same integral as the renderer: period (seconds per quarter) is linear in beats.
export function barLines(score) {
  const meters = score.meter || [[0, 4, 4]], lines = [];
  let i = 0;
  for (let t = 0; t < score.beats;) {
    while (meters[i + 1]?.[0] <= t) i++;
    lines.push(t);
    t += (4 * meters[i][1]) / meters[i][2];
  }
  return lines;
}

function convert(score, value, inverse) {
  let beat = 0, elapsed = 0, period = 60 / score.bpm;
  for (const [end, bpm, mode] of score.tempo || []) {
    const span = end - beat;
    const last = mode === 'step' ? period : 60 / bpm;
    const duration = span * (last + period) / 2;
    const slope = (last - period) / span;
    if (inverse && value < elapsed + duration) {
      const dy = value - elapsed;
      return beat + 2 * dy / (period + Math.sqrt(period * period + 2 * slope * dy));
    }
    if (!inverse && value < end) {
      const dx = value - beat;
      return elapsed + dx * (period + slope * dx / 2);
    }
    beat = end;
    elapsed += duration;
    period = 60 / bpm;
  }
  return inverse ? beat + (value - elapsed) / period : elapsed + (value - beat) * period;
}
export const secondsAt = (score, beat) => convert(score, beat, false);
export const beatAt = (score, seconds) => convert(score, seconds, true);
