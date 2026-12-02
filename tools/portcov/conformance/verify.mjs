// Run the committed movie outcome observers in separate processes.
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';

const directory = 'tools/portcov/recipes';
const observers = {
  armorApproachV1: 'armor-approach',
  armorLocomotionV1: 'armor-locomotion',
  axeEncounterV1: 'axe-encounter',
  bestiaryMotionV1: 'bestiary-motion',
  countCurtainsV1: 'count-curtains',
  darkLoanCollectionV1: 'dark-loan',
  forgingTutorialV1: 'forging-tutorial',
  hresvelgrShotV1: 'hresvelgr-shot',
  kuroLibraryV1: 'kuro-library',
  nidhoggrCannonV1: 'nidhoggr-cannon',
  nidhoggrDuelGridV1: 'nidhoggr-duel',
  octopusCaptureV1: 'octopus-capture',
  pileTrapActivationV1: 'pile-trap',
  ratatoskDamageV1: 'ratatosk-damage',
  shopEquipmentTradeV1: 'shop-equipment',
  skeletonRevivalV1: 'skeleton-revival',
  storageEquipmentV1: 'storage-equipment',
  storyActorDialogueV1: 'story-actor-dialogue',
  tetherRingV1: 'tether-ring',
  trinityWallV1: 'trinity-wall',
  tutorialOtenkoCurveV1: 'tutorial-otenko',
  vanargandHeadDepartureV1: 'vanargand-head',
  vanargandSweepV1: 'vanargand-sweep',
};
const [pattern = '.*'] = process.argv.slice(2);
const select = new RegExp(pattern);

let completed = 0;
for (const filename of fs.readdirSync(directory).sort()) {
  if (!filename.endsWith('.json')) continue;
  const name = path.basename(filename, '.json');
  if (!select.test(name)) continue;
  const file = path.join(directory, filename);
  const recipe = JSON.parse(fs.readFileSync(file));
  const matches = Object.keys(observers).filter(key => Object.hasOwn(recipe, key));
  if (!matches.length) continue;
  assert.equal(matches.length, 1, `Expected one outcome observer for ${filename}`);
  assert(!fs.existsSync('build/STOP'), `Stopped after ${completed} completed outcomes`);
  execFileSync(process.execPath, [
    path.join('tools/portcov/conformance', observers[matches[0]] + '.mjs'),
    file, path.join('build/portcov/conformance', name),
  ], { stdio: 'inherit' });
  completed++;
}
assert(completed > 0, `No outcome recipes matched ${pattern}`);
console.log(`Verified ${completed} targeted movie outcomes`);
