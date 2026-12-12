// The port gives the game one button mask per VBlank. Keep the actual masks
// since the checkpoint (separate from the input-read log used with mGBA).
// The head is immutable. A bookmark keeps its original suffix even after a
// rewind and another take of the same length with different controls.
export function createTake(limit = 3600) {
  let head = null;
  function append(buttons, solar) {
    if (head?.invalid) return;
    const length = (head?.length || 0) + 1;
    if (length > limit) return invalidate('More than one minute of controls');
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
  return { append, invalidate, replay, snapshot: () => head,
    restore(record) { head = record; },
    available: frames => frames > 0 && frames === head?.length };
}
