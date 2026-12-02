// PuzzleBlock_UpdateObjectStep keeps sliding an ice block across flat
// cells. Put A against the west wall as a stop for B, then push B north
// and west so B can hold the release switch while Django uses CD23.
export function* holdIcePlate(p) {
  const plate = () => p.observe().switches.find(s => s.id === 'D8E5');
  if (!plate()?.release) return false;
  for (const [block, direction, caption] of [
    [0x1894, 'west', 'Slide the first block west to make a stop'],
    [0x1895, 'north', 'Line up the second block with the switch'],
    [0x1895, 'west', 'Let the first block stop the second on the switch'],
  ]) {
    p.caption(caption);
    if (!(yield* p.pushBlock(block, direction))) return false;
    yield* p.wait(55);
  }
  const sw = plate();
  const holding = p.blocks().find(b => b.name === 0x1895 && b.kind === 0);
  return sw?.pressed && holding?.x === (sw.x >> 8) && holding.z === (sw.z >> 8);
}
