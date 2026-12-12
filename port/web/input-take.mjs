// The port gives the game one button mask per VBlank. Keep the actual masks
// since the checkpoint (separate from the input-read log used with mGBA).
// The head is immutable. A bookmark keeps its original suffix even after a
// rewind and another take of the same length with different controls.
export function createTake(limit = 3600) {
  let head = null;
  function append(buttons, solar) {
    if (head?.invalid) return;
    const length = (head?.length || 0) + 1;
    if (length > limit) return invalidate('Control history is full');
    const extend = head && head.buttons === buttons && head.solar === solar;
    head = { buttons, solar, length, frames: extend ? head.frames + 1 : 1, prev: extend ? head.prev : head };
  }
  function invalidate(reason) { head = { invalid: reason }; }
  function replay(frames) {
    if (head?.invalid) throw new Error(head.invalid + '. Replay the entrance instead.');
    if ((head?.length || 0) !== frames) throw new Error('No complete recording back to this entrance.');
    const holds = [];
    for (let node = head; node; node = node.prev)
      holds.push({ frames: node.frames, buttons: node.buttons, solar: node.solar });
    return holds.reverse();
  }
  function tail(frames) {
    if (!Number.isInteger(frames) || frames <= 0 || !head || head.invalid || frames > head.length)
      throw new Error('No complete recording of this text. Apply for the next lookup.');
    const holds = [];
    for (let node = head; frames > 0; node = node.prev) {
      const n = Math.min(frames, node.frames);
      holds.push({ frames: n, buttons: node.buttons, solar: node.solar });
      frames -= n;
    }
    return holds.reverse();
  }
  // Stop inside a past input sequence, or extend beyond it using no
  // buttons and the last recorded light level. The original stays intact.
  function until(frames, duration) {
    if (!Number.isInteger(duration) || duration <= 0) throw new Error('Expected a positive duration');
    const steps = tail(frames), result = [];
    for (const step of steps) {
      const n = Math.min(step.frames, duration);
      result.push({ ...step, frames: n });
      duration -= n;
      if (!duration) break;
    }
    if (duration) result.push({ frames: duration, solar: steps.at(-1).solar, buttons: 0 });
    return result;
  }
  return { append, invalidate, replay, tail, until, snapshot: () => head,
    restore(record) { head = record; },
    available: frames => frames > 0 && frames === head?.length };
}
