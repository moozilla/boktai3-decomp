// GCL 3951 places a variant-1 fireball on switch 4D9D in scene 3955.
// IceBoulder_ApplyContactDamage requires reaction flag 8 and takes 200 HP.
// Player_GetAttackAttributeFlags(3) supplies that bit for the Frost lens.
// Approach on the west lane at the same height and shoot across the tile.
export function* clearSwitchFireball(p) {
  const target = () => p.observe().boulders.find(b => b.variant === 1 && b.life > 0 && b.x === 896 && b.z === 896);
  if (p.scene !== 3955 || !target()) return false;
  const equipped = yield* p.quickChange({ gun: true, lens: 3 });
  if (!equipped.done || equipped.lens !== 3) return false;
  p.caption('Line up one Frost shot from the west');
  const b = target();
  if (!(yield* p.walkTo(b.x - 256, b.z, { tolerance: 24, frames: 160 })) || p.position.y !== b.y) return false;
  yield* p.chargeAndShoot(b, 2, 46);
  if (target()) return false;
  p.caption('The fireball is clear. Step on the switch');
  yield* p.walkTo(b.x, b.z, { tolerance: 20, frames: 100 });
  return yield* p.until(() => p.scene === 3960, 520);
}
