// A project can carry a playable example. Index its buttons by calls to
// Input_UpdatePadStates so that a loading frame never consumes an input.
// The controller still feeds real GBA buttons at VBlank. If a game reads
// them twice before a frame, report a mismatch instead of hiding it.
export function recording(spec, keyMask) {
  if (!spec?.steps?.length) return null;
  const power = spec.stepsFrom === 'power-on';
  const length = spec.steps.reduce((sum, step) => sum + step.frames, 0);
  if (!Number.isInteger(length) || length <= 0 || length > 10800)
    throw new Error('Use at most three minutes of recorded inputs');
  const buttons = new Uint16Array(length);
  let offset = 0;
  for (const step of spec.steps) {
    const mask = keyMask(step.keys);
    if (!Number.isInteger(step.frames) || step.frames < 1 || mask > 1023)
      throw new Error('Invalid recorded input');
    buttons.fill(mask, offset, offset + step.frames);
    offset += step.frames;
  }
  let base = 0;
  const position = log => log.length - base;
  function arrive(log) {
    if (!power) base = log.length;
  }
  function start(log, until = length) {
    const begin = position(log);
    if (!Number.isInteger(until) || until <= begin || until > length || begin < 0)
      throw new Error('Choose a later point in this recording or retry the project');
    let last = begin, different = 0, first;
    function check() {
      while (last < position(log)) {
        if (buttons[last] !== log.pressed(base + last)) {
          if (first == null) first = last;
          different++;
        }
        last++;
      }
      return last >= until;
    }
    return {
      input: () => buttons[position(log)] ?? 0,
      get done() { return position(log) >= until; },
      get remaining() { return until - position(log); },
      check, result: () => ({ begin, until, position: position(log), different, first, length }),
    };
  }
  return { start, arrive, position, length, power, ready: spec.ready };
}
