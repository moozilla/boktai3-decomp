import { waitForControl } from './muspell-lun.mjs';

// QuestBarrier_RequestBreakOnContact requires the explosion's 0x200 flag.
// Bomber's projectile creates that blast even with the energy-free Luna lens.
// Line it up from two cells east so the arc clears the wall's raised floor.
export function* openTrinityWall(p) {
  if (p.scene !== 3931 || p.story !== 97) return false;
  p.caption('Equip the Bomber with Luna to save energy');
  if (!(yield* p.equipLens(1)).done || !(yield* p.equipFrame(9)).done) return false;
  const aim = yield* p.navigate([1152, 640], { frames: 330, tolerance: 22, eventWait: 40 });
  if (!aim.reached) return false;
  p.caption('Lob one grenade from two tiles away');
  yield* p.chargeAndShoot({ x: 640, z: 640 }, 2, 140);
  if (!(yield* waitForControl(p)) || p.story < 98) return false;
  p.caption('Trinity can pass the broken wall');
  return true;
}
