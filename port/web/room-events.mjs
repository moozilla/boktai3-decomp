// The item belongs to a trigger list. The creature belongs to a scene
// registry. A scheduler task alone cannot say which placement took effect.
function vector(p) { return p && { x: p.x, y: p.y, z: p.z }; }

export function roomEvents(g, emit) {
  g.on('TriggerManager_InsertTrigger', ([address]) => {
    const t = g.at(address, 'struct Trigger');
    emit({ kind: t.type === 1 ? 'container' : 'drop', id: t.id, variant: t.kind, hidden: !!t.started,
      position: vector(t.position), flip: t.flip, frame: g.frameNo });
  });
  // Follow the existing branches in LinkActor, including failed attempts.
  // An empty pair lookup followed by no free slot is different from a
  // match for a recorded actor. Never infer either just from a missing sprite.
  const attempts = [];
  g.on('SceneActorRegistry_LinkActor', ([address]) => {
    const actor = g.at(address, 'struct RoomActor');
    attempts.push({ kind: 'registry', name: actor.body.id, health: actor.health, experience: actor.experience,
      hudLabel: actor.hudLabel, position: vector(actor.body.position), frame: g.frameNo });
  });
  function watch(fn, check) {
    g.on(fn, ([result]) => {
      const a = attempts.at(-1);
      if (a) check(a, result);
    }, { exit: true });
  }
  watch('SceneActorRecord_FindPair', (a, pair) => {
    if (pair) a.record = { scene: g.u16(pair), name: g.u16(pair + 2), ticks: g.u16(pair + 4) };
  });
  watch('SceneActorRecord_CanRecordPair', (a, ok) => {
    if (!ok) a.blocked = a.record ? 'recorded' : 'records full';
  });
  watch('SceneActorRegistry_FindById', (a, found) => { if (found) a.blocked = 'already present'; });
  g.on('SceneActorRegistry_LinkActor', ([linked]) => {
    const a = attempts.pop();
    if (!a) return;
    a.linked = !!linked;
    if (!linked && !a.blocked) {
      const manager = g.$.gSceneActorRegistryManager;
      a.blocked = !manager ? 'no manager' : manager.field32 > 19 ? 'registry full' : 'unresolved';
    }
    emit(a);
  }, { exit: true });
}

// Only expose the semantic fields needed by the room model. The table
// stores twenty packed (scene, instance ID, remaining ticks) triples.
export function registry(g) {
  const gs = g.u32(0x02000710);
  if (gs < 0x02000000 || gs + 0x86c > 0x02040000) return;
  const records = [], actors = [];
  for (let slot = 0; slot < 20; slot++) {
    const p = gs + 0x670 + 6 * slot, name = g.u16(p + 2);
    if (name) records.push({ slot, scene: g.u16(p), name, ticks: g.u16(p + 4) });
  }
  const manager = g.$.gSceneActorRegistryManager;
  let node = manager && g.$.gSceneActorRegistryNode;
  for (let i = 0; node?.actor && i < 20; i++, node = node.next) {
    const actor = node.actor.base;
    actors.push({ name: actor.body.id, position: vector(actor.body.position), health: actor.health });
  }
  return { records, actors, tracking: !!(g.u32(gs + 0x868) & 4), count: manager?.field32 || 0 };
}
