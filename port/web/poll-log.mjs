// The two engines can present different numbers of VBlanks between input
// reads. Record what Input_UpdatePadStates actually sees, on that clock.
// Layout matches tools/studio/play/compare.py. Snapshots share the append-only
// chunks. Restoring a partial chunk forks only its writable suffix.
export const ROW_BYTES = 40;
const CHUNK = 256;
const LIMIT = 10800;

export function createPollLog(g, control) {
  const ram = (p, size) => p >= 0x02000000 && p + size <= 0x02040000 ||
    p >= 0x03000000 && p + size <= 0x03008000;
  let chunks = [], length = 0, current;
  function append() {
    if (length > LIMIT) return;
    if (length === LIMIT) { length++; return; }
    if (length % CHUNK === 0) {
      current = new DataView(new ArrayBuffer(CHUNK * ROW_BYTES));
      chunks.push(current);
    }
    const row = length++ % CHUNK * ROW_BYTES;
    current.setUint16(row, (~g.u16(0x04000130)) & 1023, true);
    current.setUint8(row + 2, Atomics.load(control, 3));
    const gs = g.u32(0x02000710);
    const player = g.u32(0x02000580);
    const hasState = ram(gs, 0x5a8);
    const hasPlayer = ram(player, 0x36);
    current.setUint32(row + 4, hasState ? g.u32(gs + 0x5a4) : 0, true);
    current.setUint16(row + 8, hasState ? g.u16(gs + 0x28) : 0, true);
    for (let axis = 0; axis < 3; axis++)
      current.setInt16(row + 10 + 2 * axis, hasPlayer ? g.s16(player + 0x30 + axis * 2) : 0, true);
    // Include the checks in tools/autopilot/lib/tick-samples.mjs.
    // Player life and the copy in the game state can differ for a tick.
    current.setUint16(row + 16, ram(player, 0x426) ? g.u16(player + 0x424) : 0, true);
    current.setUint16(row + 18, ram(player, 0x42a) ? g.u16(player + 0x428) : 0, true);
    const hud = g.u32(0x02000214);
    current.setUint32(row + 20, ram(hud, 0xa58) ? g.u32(hud + 0xa50) : 0, true);
    current.setUint32(row + 24, ram(hud, 0xa58) ? g.u32(hud + 0xa54) : 0, true);
    current.setUint8(row + 28, ram(hud, 0x1415) ? g.u8(hud + 0x1414) : 0);
    for (let i = 0; i < 3; ++i)
      current.setUint16(row + 29 + 2 * i, g.u16(0x03005260 + i * 2), true);
    current.setUint32(row + 35, g.u32(0x03005308), true);
  }
  g.on('Input_UpdatePadStates', append);
  function snapshot() { return { length, chunks: chunks.slice() }; }
  function restore(saved) {
    length = saved.length;
    chunks = saved.chunks.slice();
    if (length % CHUNK && length <= LIMIT) {
      current = new DataView(chunks.at(-1).buffer.slice(0));
      chunks[chunks.length - 1] = current;
    }
  }
  function encode() {
    if (!length) throw new Error('Wait until the game reads its first input');
    if (length > LIMIT) throw new Error('Compare the first three minutes of play from a checkpoint. Rewind or load another save.');
    let data = '';
    for (const [i, view] of chunks.entries()) {
      const rows = Math.min(length - i * CHUNK, CHUNK);
      data += String.fromCharCode(...new Uint8Array(view.buffer, 0, rows * ROW_BYTES));
    }
    return btoa(data);
  }
  function pressed(index) {
    if (!Number.isInteger(index) || index < 0 || index >= length || index >= LIMIT) return undefined;
    return chunks[Math.floor(index / CHUNK)].getUint16(index % CHUNK * ROW_BYTES, true);
  }
  function solar(index) {
    if (!Number.isInteger(index) || index < 0 || index >= length || index >= LIMIT) return undefined;
    return chunks[Math.floor(index / CHUNK)].getUint8(index % CHUNK * ROW_BYTES + 2);
  }
  return { snapshot, restore, encode, pressed, solar, get length() { return length; } };
}
