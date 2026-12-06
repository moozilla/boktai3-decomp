// Count_Create (08029798) installs Count_Update as the update in task
// list 8. Count_UpdateFrame reads the sprite position at 0x54 and
// Count_ApplyPendingDamage keeps signed life at 0x94 and sets flag 2
// on defeat. That handler also tests the script's sunlight flag at 0x3ac.
exports.vampireTargets = () => {
  const out = [];
  const update = g.addr('Count_Update') & ~1;
  for (let t = $.gTaskLists[8].head, n = 0; t && n < 512; t = t.next, n++) {
    if ((t.flags & 1) || (t.update & ~1) !== update) continue;
    const addr = t.$addr, flags = g.u32(addr + 0x9c), health = g.s16(addr + 0x94);
    if (health <= 0 || (flags & 2)) continue;
    const solarReactive = Boolean(g.u32(addr + 0x3ac) & 1);
    const solarGuard = g.u8(addr + 0x384);
    out.push({
      addr, health, alive: true, boss: 'Vampire',
      x: g.s16(addr + 0x54), y: g.s16(addr + 0x56), z: g.s16(addr + 0x58),
      hidden: Boolean(flags & 0x10),
      solarReactive, solarGuard, solarWeak: solarReactive && solarGuard === 0,
    });
  }
  return out;
};

// BreakableBarrier_Update drains one hit point per registered contact.
// UpdateBroken disables the collider and decrements the vampire's sunlight
// guard once its destruction animation has played.
exports.barrierTargets = () => {
  const out = [];
  const update = g.addr('BreakableBarriers_Update') & ~1;
  for (let t = $.gTaskLists[8].head, n = 0; t && n < 512; t = t.next, n++) {
    if ((t.flags & 1) || (t.update & ~1) !== update) continue;
    const manager = g.at(t.$addr, 'struct BreakableBarrierManager');
    for (let i = 0; i < Math.min(manager.count, 4); i++) {
      const barrier = manager.barriers[i];
      if (barrier.state !== 1 || !barrier.health) continue;
      const { x, y, z } = barrier.sprite.position;
      out.push({ addr: barrier.$addr, health: barrier.health, alive: true, barrier: true, hitLock: barrier.flash, x, y, z });
    }
  }
  return out;
};

// Skeleton_UpdateBehaviorCallbacks waits while the actor is hit-locked.
// A rollout can let the lock expire before spending another attack.
exports.combatWait = (target) => target.hidden ? 24 : target.hitLock ? Math.min(16, target.hitLock) : 0;

// AxeArmor_Update applies pending damage to health at 0x12A and switches to
// AxeArmor_UpdateDeath once it runs out. Its swings drop a dragged coffin.
exports.axeArmorTargets = () => {
  const out = [];
  const update = g.addr('AxeArmor_Update') & ~1;
  for (let list = 0; list < 14; list++) {
    for (let t = $.gTaskLists[list].head, n = 0; t && n < 512; t = t.next, n++) {
      if ((t.flags & 1) || (t.update & ~1) !== update) continue;
      const armor = g.at(t.$addr, 'struct AxeArmor');
      if (armor.dead || armor.health <= 0) continue;
      const { x, y, z } = armor.sprite.position;
      out.push({ addr: t.$addr, health: armor.health, alive: true, category: 'AxeArmor', hitLock: armor.flashTimer, x, y, z });
    }
  }
  return out;
};

// QuestBarrier_Tick tasks (struct BreakableProp): walls broken only by a contact whose
// statRewardFlags carry 0x200 (QuestBarrier_RequestBreakOnContact), i.e. an explosion;
// breaking one runs its script (3931's runs Trinity's cutscene 55, story 98).
exports.questBarriers = () => exports.tasks().filter((t) => !t.dead && t.update === 'QuestBarrier_Tick').map((t) => {
  const b = g.at(Number(t.task), 'struct BreakableProp');
  const { x, y, z } = b.sprite.position;
  return { addr: Number(t.task), x, y, z, script: b.scriptId, breaking: Boolean(b.destroyRequested) };
}).filter((b) => !b.breaking);
