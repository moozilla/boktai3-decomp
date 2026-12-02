// The toggle crate runs GCL 3927 and pauses the two fire indicators. The
// Muspell heads can still animate, so give their corridor a wide berth.
// Lun_HandlePlayerContact applies status near its high chase position.
// The chase rotates outside its route and keeps up with straight walking.
// Cross behind the nearest Lun and use the shoulder around each bend.
const outbound = [
  [1408, 2432], [1664, 2432], [1920, 2432], [1920, 2176],
  [2176, 2176], [2270, 1920], [2265, 1677], [2150, 1608],
  [1920, 1664], [1920, 1408], [1920, 1152], [2176, 1152],
  [2432, 1152], [2688, 1152], [2944, 1152], [2944, 896], [2944, 640],
];
const inbound = [
  [2944, 896], [2944, 1195], [2688, 1195], [2432, 1195], [2176, 1195],
  [1978, 1195], [1978, 1408], [1978, 1648], [2180, 1648], [2265, 1677],
  [2270, 1920], [2176, 2176], [1920, 2176], [1920, 2432], [1664, 2432],
  [1408, 2432], [1408, 2176],
];

export function* waitForControl(p) {
  for (let i = 0; i < 350; i++) {
    const { dialogue, player } = p.observe();
    if (dialogue.open) yield* p.tap('a', 12);
    else if (i > 1 && player && !(player.flags & 0x40000)) return true;
    else yield* p.wait(14);
  }
  return false;
}

function* crossLane(p, points) {
  for (const [x, z] of points) {
    if (!(yield* p.walkTo(x, z, { tolerance: 24, frames: 35 }))) return false;
  }
  return true;
}

export function* collectBomber(p) {
  const toggle = () => p.u16(p.u32('gGameVariables') + 0x2b8);
  const haveBomber = () => p.observe().bags.frames.includes(9);
  if (p.scene !== 3923 || haveBomber() || toggle()) return false;
  p.caption('Stop the fire at the switch crate');
  if (!(yield* p.walkTo(1440, 2176, { tolerance: 16, frames: 86 }))) return false;
  yield* p.strike({ x: 1664, z: 2176 });
  yield* p.wait(37);
  if (toggle() !== 1) return false;
  p.caption('Loop south of the crate as the Lun give chase');
  if (!(yield* crossLane(p, outbound))) return false;
  p.caption('Pick up the Bomber, then watch the Lun drift north');
  yield* p.interact({ x: 2944, z: 640 });
  if (!(yield* waitForControl(p)) || !haveBomber()) return false;
  yield* p.wait(47);
  p.caption('Take the outside of the bends on the way out');
  if (!(yield* crossLane(p, inbound))) return false;
  yield* p.walkTo(400, 2176, { tolerance: 24, frames: 120 });
  return (yield* p.until(() => p.scene === 3917, 180)) && haveBomber();
}
