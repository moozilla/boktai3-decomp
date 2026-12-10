// Probe (port only): the continuous playthrough's Count purification (segment purify-count) played
// again from the chain at its start poll with dodgeVisibleStrikes (the warning burst on screen +
// REACT frames, default 18). Ledger 17 ran it with holdPurification too (reads the hidden
// gPileDriver.scheduledFrame, steps on the drop frame): both reach story 64 with 0 damage; neither
// reproduces the recorded keys (they differ from frame 325900, the coffin grab: the carry tactic
// changed after the 2026-12-07 take).
// Logs, for every strike the rig drops (PileDriver_TickHazardSpawner -> AnimatedHazard_Create):
// the frame scheduledFrame resets (hidden, logged for reference), the frame the first warning
// burst is emitted (ImpactBurst_EmitOffset hook, AnimatedHazard_EmitWarning timer 0), the frame
// the tactic starts to move, the strike frame (state 3), Django's distance from the spot then,
// and life. Ends with the segment's result, story and damage (pilot metrics).
//   node tools/pilot/probes/purify-react.mjs           (about 4 minutes: replays 325,276 polls)
import fs from 'node:fs';
import path from 'node:path';
import { openPilot } from '../pilot.mjs';
import { readRecipe } from '../recipe.mjs';
import { erasedBattery } from '../continuous.mjs';
import segment from '../continuous/purify.mjs';
import { root } from '../../autopilot/lib/rom.mjs';

const REACT = Number(process.env.REACT ?? 18);
const chain = JSON.parse(fs.readFileSync(path.join(root, 'tools/pilot/continuous/chain.json'), 'utf8'));
const seg = chain.segments.find(s => s.id === 'purify-count');
const head = readRecipe(path.join(root, 'tools/portcov/recipes/pilot-continuous.json'));
const from = { movie: head.movie.slice(0, seg.startFrame), readFrames: head.readFrames.filter(f => f < seg.startFrame),
  solar: head.solar.filter(([frame]) => frame < seg.startFrame) };
if (from.readFrames.length !== seg.startPoll) throw new Error(`prefix has ${from.readFrames.length} polls, chain says ${seg.startPoll}`);
const log = e => process.stderr.write(JSON.stringify(e) + '\n');
const out = fs.mkdtempSync(path.join(root, 'build/probe-purify-'));
let frame = 0;
const bursts = [];
const pilot = await openPilot({ save: erasedBattery(), out, rawBattery: true, from,
  onBoot(g) { g.on('ImpactBurst_EmitOffset', () => bursts.push(frame)); } });
process.env.PURIFY_REACT = String(REACT);
const result = pilot.run(function* (p) {
  if (p.frame !== seg.startFrame) throw new Error(`resumed at ${p.frame}, expected ${seg.startFrame}`);
  // Per-frame reference log (not read by the tactic).
  let lastSched = 0, strikes = new Map();
  const hz = () => p.$.gAnimatedHazardManager;
  p.onSample = f => {
    frame = f;
    const D = p.$.gPileDriver, m = hz();
    if (D && D.scheduledFrame < lastSched) log({ reset: f, django: p.position && [p.position.x, p.position.z], life: p.life });
    lastSched = D?.scheduledFrame ?? 0;
    if (!m) return;
    for (let i = 0; i < 8; i++) {
      const h = m.hazards[i];
      const key = i, prev = strikes.get(key) ?? -1;
      if (h.active && h.state !== prev && (h.state === 2 || h.state === 3)) {
        const spot = h.sprite.position, d = p.position ? Math.hypot(p.position.x - spot.x, p.position.z - spot.z) : null;
        log({ hazard: i, state: h.state, frame: f, spot: [spot.x, spot.z], distance: d && Math.round(d), life: p.life,
          burstFrames: bursts.slice(-3) });
      }
      strikes.set(key, h.active ? h.state : -1);
    }
  };
  const ok = yield* segment.play(p);
  return ok;
});
const run = pilot.recording({ ...segment, result });
// The recorded segment's keys against this run's.
const recorded = head.movie.slice(seg.startFrame, seg.endFrame), played = run.movie.slice(seg.startFrame);
const firstDiff = recorded.findIndex((k, i) => played[i] !== k);
log({ result, story: run.end?.story ?? null, quality: run.quality?.pass, failures: run.quality?.failures,
  damage: run.metrics?.rooms?.filter(r => r.damage), frames: run.frames, recordedEnd: seg.endFrame,
  sameKeysAsRecorded: firstDiff < 0 && played.length >= recorded.length,
  firstDifferentFrame: firstDiff < 0 ? null : seg.startFrame + firstDiff });
