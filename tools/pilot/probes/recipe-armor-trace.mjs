// Probe: replay a committed recipe's pad input on the port and print, at chosen polls, every live
// Armor (kind, behavior, phase, action, life +0xB1C) with Django's life and position.
//   RECIPE=bank0039-flame-victory AT=6490-6520,7000 [UNTIL=N] node tools/pilot/probes/probe.mjs \
//     tools/pilot/probes/recipe-armor-trace.mjs
// AT is a comma list of polls or FROM-TO ranges; EVERY=N also prints every N polls; CHANGES=1 prints
// whenever an Armor's kind, behavior or action changes.
import fs from 'node:fs';

const movie = JSON.parse(fs.readFileSync(`tools/portcov/recipes/${process.env.RECIPE}.json`));
const at = new Set();
for (const part of (process.env.AT ?? '').split(',').filter(Boolean)) {
  const [a, b = a] = part.split('-').map(Number);
  for (let i = a; i <= b; i++) at.add(i);
}
const every = Number(process.env.EVERY ?? 0);
const changes = Boolean(process.env.CHANGES);
const until = Number(process.env.UNTIL ?? (changes ? Infinity : Math.max(0, ...at) + 1));
export default {
  save: `build/saves/${movie.save.checkpoint}.sav`, rawBattery: true, time: movie.time,
  *play(p) {
    let poll = 0, last = '';
    const armorKey = () => p.tasks().filter(t => t.update === 'Armor_Update' && !t.dead).map(t => {
      const a = p.read(t.task, 'struct SceneCombatActor');
      return `${a.kind}/${a.behavior}/${a.action}`;
    }).join();
    const show = () => {
      const armors = p.tasks().filter(t => t.update === 'Armor_Update' && !t.dead).map(t => {
        const a = p.read(t.task, 'struct SceneCombatActor');
        const life = p.u16(t.task + 0xb1c);
        return `k${a.kind} b${a.behavior}/${a.behaviorPhase} a${a.action} hp${life}`;
      });
      const pos = p.position ? `${p.position.x},${p.position.z}` : '-';
      console.log(`poll ${poll} tick ${p.tick} scene ${p.scene} life ${p.life} pos ${pos} | ${armors.join(' | ')}`);
    };
    yield* p.wait(1);
    for (const [mask, count] of movie.keyRuns) {
      for (let i = 0; i < count; i++, poll++) {
        let key = changes ? armorKey() : '';
        if (at.has(poll) || (every && poll % every === 0) || key !== last) show();
        last = key;
        if (poll >= until) return 'ok';
        yield* p.hold(mask, 1);
      }
    }
    return 'ok';
  },
};
