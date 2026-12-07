// Re-check the keep rules (standards.mjs assess) against the scores stored in
// tools/pilot/continuous/chain.json, without replaying anything.
//
//   node tools/pilot/reassess.mjs [chain.json]
//
// A rule whose inputs a segment did not store is reported as "not recorded",
// never assumed to pass: segments kept before audit 5 lack the fights list,
// per-fight damage, per-room attack-area frames and per-room maxLife, and the
// flagged-walk damage record (notes/audit5-fixes_2026-12-07.md). For them the
// room budget uses the segment's end maxLife, the largest it reached, so a
// room that fails here fails for certain; one that passes is not proven.
import fs from 'node:fs';
import { pathToFileURL } from 'node:url';
import { assess, limits } from './standards.mjs';

// The per-fight and per-room figures the keep rules check, stored with every
// segment kept from audit 5 on (continuous.mjs).
export function storedRuleData(metrics) {
  return { fights: metrics.fights.map(f => ({ ...f })), roomDetail: metrics.rooms.map(r => ({ ...r })),
    flaggedDamage: metrics.flaggedDamage ?? [] };
}

// A stored policy from before audit 5 wrote `lifeGains: { drain: N }` meaning
// life points (one Dark Trance bite: "+43 measured"); read it as that, with
// the one gain event its segment's comment states.
export function currentPolicy(policy = {}) {
  const { lifeGains, ...rest } = policy;
  if (!lifeGains) return rest;
  return { ...rest, lifeGainLife: { ...lifeGains, ...rest.lifeGainLife },
    lifeGainEvents: { ...Object.fromEntries(Object.keys(lifeGains).map(k => [k, 1])), ...rest.lifeGainEvents } };
}

// `marked`: the ids chain.json's `notRecorded` lists as kept before these
// fields were stored. A later scored segment without them is an error.
export function reassessSegment(segment, marked = new Set()) {
  const s = segment.score;
  if (!s) return { id: segment.id, unscored: true };
  const notRecorded = [];
  const missing = ['fights', 'roomDetail', 'flaggedDamage'].filter(k => !Array.isArray(s[k]));
  if (missing.length && !marked.has(segment.id))
    return { id: segment.id, pass: false, failures: [`score lacks ${missing.join(', ')} and is not marked not recorded`], notRecorded };
  const maxLife = segment.to?.maxLife;
  let rooms;
  if (Array.isArray(s.roomDetail)) rooms = s.roomDetail;
  else {
    notRecorded.push('per-room attack-area frames', 'per-room maxLife (end maxLife used)');
    rooms = s.rooms.map(([scene, damage, frames]) => ({ scene, damage, frames, maxLife, attackAreaFrames: 0 }));
  }
  let fights = [];
  if (Array.isArray(s.fights)) fights = s.fights;
  else notRecorded.push('fights list and per-fight damage');
  if (!Array.isArray(s.flaggedDamage)) notRecorded.push('flagged-walk damage causes');
  const metrics = { frames: s.frames, rooms, fights, strikes: s.strikes, connected: s.connected,
    healingItems: s.healingItems, lifeGainsByClass: s.lifeGainsByClass ?? {}, flaggedDamage: s.flaggedDamage ?? [],
    died: segment.to?.life === 0 };
  const policy = { ...limits, ...currentPolicy(segment.policy) };
  const { pass, failures } = assess(metrics, policy);
  return { id: segment.id, pass, failures, notRecorded,
    ...(segment.policy?.lifeGains && { legacyPolicy: segment.policy.lifeGains }) };
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  const chain = JSON.parse(fs.readFileSync(process.argv[2] ?? 'tools/pilot/continuous/chain.json', 'utf8'));
  const marked = new Set(chain.notRecorded?.segments ?? []);
  const results = chain.segments.map(segment => reassessSegment(segment, marked));
  for (const r of results) console.log(JSON.stringify(r));
  const failed = results.filter(r => r.pass === false);
  console.error(`${results.filter(r => !r.unscored).length} scored segments, ${failed.length} fail on the stored data` +
    (failed.length ? `: ${failed.map(r => r.id).join(', ')}` : ''));
  process.exitCode = failed.length ? 1 : 0;
}
