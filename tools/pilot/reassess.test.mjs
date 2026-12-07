import assert from 'node:assert/strict';
import fs from 'node:fs';
import { test } from 'node:test';
import { reassessSegment, storedRuleData } from './reassess.mjs';
import { newMetrics, sampleFrame, summarize } from './standards.mjs';

const old = (gains, policy) => ({ id: 'iron-armor', policy, to: { life: 130, maxLife: 130 },
  score: { frames: 100, strikes: 2, connected: 2, healingItems: 0, rooms: [[3095, 0, 100]], lifeGainsByClass: gains } });

test('a stored legacy life-gain limit is re-read as life points (audit 5)', () => {
  const marked = new Set(['iron-armor']);
  assert.equal(reassessSegment(old({ drain: { events: 1, life: 43 } }, { lifeGains: { drain: 43 } }), marked).pass, true);
  // Under the old reading 43 bites passed; now two fail on both counts.
  assert.deepEqual(reassessSegment(old({ drain: { events: 2, life: 86 } }, { lifeGains: { drain: 43 } }), marked).failures,
    ['2 life gains from drain (+86), 1 allowed', '+86 life from drain (2 gains), +43 allowed']);
});

test('rules a past segment cannot show are reported not recorded, and an unmarked gap is an error', () => {
  const r = reassessSegment(old({}, {}), new Set(['iron-armor']));
  assert.ok(r.notRecorded.includes('fights list and per-fight damage'));
  assert.ok(r.notRecorded.includes('per-room attack-area frames'));
  assert.equal(reassessSegment(old({}, {}), new Set()).pass, false);
});

test('a segment kept now stores what the fight and attack-area rules read', () => {
  const m = newMetrics(0, 3095, { life: 130 });
  m.fights.push({ name: 'Iron Armor', maxLife: 130, frames: 0, damage: 0, attackAreaFrames: 0, completed: true });
  m.activeFight = 0;
  for (let f = 1; f <= 10; f++) sampleFrame(m, f, 3095, { life: 130 - f * 2, maxLife: 130 }, true);
  const s = summarize(m);
  const score = { frames: s.frames, strikes: 0, connected: 0, healingItems: 0, rooms: s.rooms.map(r => [r.scene, r.damage, r.frames]),
    lifeGainsByClass: {}, ...storedRuleData(s) };
  const r = reassessSegment({ id: 'new', to: { life: 110, maxLife: 130 }, score });
  assert.deepEqual(r.notRecorded, []);
  assert.deepEqual(r.failures, ['scene 3095: room damage 20', 'scene 3095: attack area 10/10 frames',
    'Iron Armor: fight damage 20', 'Iron Armor: attack area 10/10 frames']);
});

test('the stored chain re-assesses with no failures and every gap marked', () => {
  const chain = JSON.parse(fs.readFileSync(new URL('./continuous/chain.json', import.meta.url)));
  const marked = new Set(chain.notRecorded.segments);
  const failed = chain.segments.map(s => reassessSegment(s, marked)).filter(r => r.pass === false);
  assert.deepEqual(failed, []);
});
