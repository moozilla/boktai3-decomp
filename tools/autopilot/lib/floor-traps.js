// FloorTrap_TickIdle and FloorTrap_ApplyContactEffects check the player in
// the square 128 units from the trigger's center on each horizontal axis.
// SceneActorQuery_FindPlayerInBounds uses X and Z here.
exports.floorTrapCells = () => {
  const manager = $.gTileTriggerManager;
  const cells = new Set();
  for (let i = 0; manager && i < manager.tiles.length; i++) {
    if (!(manager.used & (1 << i))) continue;
    const tile = manager.tiles[i];
    // The manager skips disabled slots, and StepHold waits for its hold flag.
    if (!tile || (tile.triggerFlags & 0x200) || !tile.state ||
        (tile.state === 3 && !(tile.triggerFlags & 0x20))) continue;
    const { x, z } = tile.position;
    // Use cell interiors. A centered trap covers one cell, and a trap off
    // center can overlap several. Pathfinding keeps turns inside safe cells.
    for (let cz = (z - 128) >> 8; cz <= (z + 127) >> 8; cz++) {
      for (let cx = (x - 128) >> 8; cx <= (x + 127) >> 8; cx++) cells.add(`${cx},${cz}`);
    }
  }
  for (const k of exports.strikeTrapCells()) cells.add(k);
  return cells;
};

// StrikeTrap_InitSlot: a 30-unit contact collider at each live slot. Any
// non-attack contact (the player, a dragged coffin) sets it off
// (StrikeTrap_ReceiveHit), and the burst knocks the coffin loose. A finished
// slot is removed (StrikeTrap_UpdateAll), so walking in clears it for good.
exports.strikeTrapCells = () => {
  const cells = new Set();
  const update = g.addr('StrikeTrap_UpdateAll') & ~1;
  for (let list = 0; list < 14; list++) {
    for (let t = $.gTaskLists[list].head, n = 0; t && n < 512; t = t.next, n++) {
      if ((t.flags & 1) || (t.update & ~1) !== update) continue;
      const manager = g.at(t.$addr, 'struct CollisionManager');
      for (let i = 0; i < 16; i++) {
        const slot = manager.slots[i];
        if (!slot.active || slot.mode !== 0 || (slot.collider.state & 4)) continue;
        // The slot's sprite is a union of the idle drawable and the hit playback.
        const { x, z } = (slot.sprite.draw ?? slot.sprite).position;
        for (let cz = (z - 64) >> 8; cz <= (z + 63) >> 8; cz++) {
          for (let cx = (x - 64) >> 8; cx <= (x + 63) >> 8; cx++) cells.add(`${cx},${cz}`);
        }
      }
    }
  }
  return cells;
};

// Proximity emitters: no enemy category and no collider of their own, so
// neither the enemy list nor the hazard scan sees them until they fire.
// Pollen flowers (src/monsters/pollen_flowers; ProximitySequence_TestPlayerDistance)
// start a 180-frame spore burst when the player comes within rangeSquared
// (default 512 units) on X and Z. Popbuds (src/monsters/popbud;
// ProjectileEmitter_WaitForPlayerApproach) start a 180-frame volley within
// nearRadiusSquared (default 768) through a ProjectilePool, whose
// TimedSpriteEffect shots carry projectilePower (3400: 27 a hit). Defeated
// popbuds are skipped. Returns the cells whose center is within a trigger range.
exports.proximityEmitterCells = () => {
  const cells = new Set();
  const flower = g.addr('PollenFlower_UpdateAnimation') & ~1;
  const popbud = g.addr('Popbud_UpdateDamageAnimation') & ~1;
  const add = (x, z, r2) => {
    const r = Math.ceil(Math.sqrt(r2));
    for (let cz = (z - r) >> 8; cz <= (z + r) >> 8; cz++) {
      for (let cx = (x - r) >> 8; cx <= (x + r) >> 8; cx++) {
        const dx = cx * 256 + 128 - x, dz = cz * 256 + 128 - z;
        if (dx * dx + dz * dz < r2) cells.add(`${cx},${cz}`);
      }
    }
  };
  for (let list = 0; list < 14; list++) {
    for (let t = $.gTaskLists[list].head, n = 0; t && n < 512; t = t.next, n++) {
      if (t.flags & 1) continue;
      const update = t.update & ~1;
      if (update === flower) {
        const f = g.at(t.$addr, 'struct PollenFlower');
        add(f.initialPosition.x, f.initialPosition.z, f.rangeSquared);
      } else if (update === popbud) {
        const b = g.at(t.$addr, 'struct PinkSpineState');
        if (b.defeated || b.health <= 0) continue;
        add(b.sprite.position.x, b.sprite.position.z, b.nearRadiusSquared);
      }
    }
  }
  return cells;
};

// SceneIndicator_CreateFromScript (src/ui/hud/scene_indicator.c): terrain
// spikes with a damage collider, refreshed while visible. Mode 0 cycles on
// times[], mode 1 rises after the player steps on its tile, mode 2 follows
// the scripts (SceneIndicator_Pause / _Resume, often a floor switch's).
exports.sceneSpikes = () => {
  const m = $.gSceneIndicators, out = [];
  if (!m) return out;
  for (let i = 0; i < 16; i++) {
    const p = m.indicators[i];
    if (!p.active || p.disabled) continue;
    const { x, z } = p.sprite.position;
    out.push({ id: p.id, mode: p.mode, visible: p.visible, cell: [x >> 8, z >> 8] });
  }
  return out;
};
