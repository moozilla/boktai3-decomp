import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { test } from 'node:test';
import { root } from '../testbench/support.mjs';
import { ACTOR_HP_OFFSET, HEADER_BYTES, sampleSize } from './projection.mjs';

const game = path.join(root, 'build/port/game');
const blocks = fs.existsSync(path.join(game, 'game-blocks.wasm'));
const wasm = path.join(game, blocks ? 'game-blocks.wasm' : 'game.wasm');
const trace = path.join(game, blocks ? 'trace-blocks.json' : 'trace.json');
const bank = fs.existsSync(path.join(root, 'build/portcov/bank/0002.sav')) ? 'build/portcov/bank' : 'build/saves';
const save = path.join(root, bank, '0044.sav');
const harness = path.join(root, 'build/emu/harness');
const fixture = path.join(root, 'port/tests/verify-movies.json');
const cableRecipe = path.join(root, 'tools/portcov/recipes/bike-lobby-cable-peer.json');
const { save: cableSaveSpec, ...cableMovie } = JSON.parse(fs.readFileSync(cableRecipe));
const cableSave = path.join(root, bank, `${cableSaveSpec.checkpoint}.sav`);
// the tests' scratch folders live here; a fresh worktree has no build/portcov yet
fs.mkdirSync(path.join(root, 'build/portcov'), { recursive: true });
const haveRuntime = [wasm, trace, harness, path.join(root, 'build/port/agent/types.json')].every(file => fs.existsSync(file));

function replayOptions(out) {
  const functions = path.join(out, 'functions.json');
  fs.writeFileSync(functions, JSON.stringify(JSON.parse(fs.readFileSync(trace)).entries.map(e => e.trace)));
  return { wasm, trace, functions };
}

function movieRunner(out, save, env = {}) {
  const portcov = replayOptions(out);
  return (movie, dir = out) => {
    execFileSync(process.execPath, ['tools/portcov/run.mjs', 'run', dir], {
      cwd: root, env: { ...process.env, BOKTAI3_HARNESS: harness, ...env },
      input: JSON.stringify({ kind: 'movie', movie, save, portcov }),
      timeout: 45_000,
    });
    return JSON.parse(fs.readFileSync(path.join(dir, 'measurement.json')));
  };
}

test('the Bike Battle cable peer replay checks the entire lobby outcome', {
  skip: !haveRuntime || !fs.existsSync(cableSave),
}, () => {
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/cable-replay-test-'));
  const replay = movieRunner(out, cableSave, { BOKTAI3_EXEC_BRANCHES: '1' });
  const expectedSamples = cableMovie.outcome.samples;
  const firstPoll = expectedSamples[0].tick;
  const closingPoll = expectedSamples.at(-1).tick;
  assert.deepEqual(expectedSamples.map(({ tick }) => tick),
    Array.from({ length: closingPoll - firstPoll + 1 }, (_, index) => firstPoll + index));
  const accepted = replay(cableMovie, path.join(out, 'connected'));
  assert.equal(accepted.status, 'pass');
  assert.equal(accepted.kind, 'staged-on-both');
  assert.equal(accepted.polls, closingPoll + 1);
  assert.equal(accepted.rom.status, 'match');
  assert.equal(accepted.rom.through, closingPoll);
  assert.deepEqual(accepted.rom.reviewed, ['outcome:bike-lobby-v1']);
  assert.ok(accepted.rom.entries.includes(0x08222D60)); // Serial_ServiceInterrupt
  assert.ok(accepted.rom.entries.includes(0x08109F1C)); // LinkMenu_WaitForReadyPeers

  const sample = expectedSamples.find(({ tick }) => tick === 1790);
  assert.ok(sample, 'The recipe must include the interior control poll');
  const altered = { ...sample, childReady: sample.childReady + 1 };
  const samples = expectedSamples.map(row => row === sample ? altered : row);
  const rejected = replay({ ...cableMovie, outcome: { ...cableMovie.outcome, samples } },
    path.join(out, 'wrong-ready-count')).rom;
  assert.equal(rejected.status, 'outcome-failed');
  assert.equal(rejected.engine, 'port');
  assert.equal(rejected.tick, sample.tick);
  assert.equal(rejected.field, 'childReady');
  assert.equal(rejected.expected, altered.childReady);
  assert.equal(rejected.observed, sample.childReady);
});

test('the outcome audit preserves the Bike Battle cable peer on both engines', {
  skip: !haveRuntime || !fs.existsSync(cableSave),
}, () => {
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/cable-audit-test-'));
  execFileSync(process.execPath, ['tools/portcov/tests/outcome_audit.mjs', out, '--rom'], {
    cwd: root, env: { ...process.env, BOKTAI3_HARNESS: harness },
    input: JSON.stringify({ movie: cableMovie, save: cableSave, portcov: replayOptions(out) }),
    timeout: 45_000,
  });
  const audit = JSON.parse(fs.readFileSync(path.join(out, 'audit.json')));
  assert.equal(audit.polls, cableMovie.outcome.samples.at(-1).tick + 1);
  assert.equal(audit.portFault, null);
  assert.equal(audit.port.first.value, false);
  assert.equal(audit.port.load.value, false);
  assert.equal(audit.port.close.value, true);
  assert.equal(audit.rom.recipe.agree, true);
  assert.equal(audit.rom.recipe.close.value, true);
  for (const name of ['B0', 'B1']) {
    assert.equal(audit.controls[name].fault, null);
    assert.equal(audit.controls[name].reached, true);
    assert.equal(audit.controls[name].close.value, false);
    assert.equal(audit.rom[name].agree, true);
    assert.equal(audit.rom[name].close.value, false);
    assert.match(fs.readFileSync(path.join(out, name, 'harness.txt'), 'utf8'), /^cable bike-lobby$/m);
  }
});

test('the Bike Battle race matches through the return to Link', {
  skip: !haveRuntime || !fs.existsSync(cableSave),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/bike-race-cable-peer.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const save = path.join(root, bank, `${spec.checkpoint}.sav`);
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/bike-race-test-'));
  const result = movieRunner(out, save, { BOKTAI3_EXEC_BRANCHES: '1' })(movie);
  assert.equal(result.kind, 'staged-on-both');
  assert.equal(result.rom.status, 'match');
  assert.deepEqual(result.rom.reviewed, ['outcome:bike-race-v1']);
  assert.equal(result.rom.through, movie.outcome.samples.at(-1).tick);
  assert.ok(result.rom.entries.includes(0x0810AD50)); // LinkSelection_ExchangeParticipantInput
  assert.ok(result.rom.entries.includes(0x0810BBD4)); // LinkSelection_UpdateParticipantScores
});

test('the modeled Data Distribution parent grants Astro', {
  skip: !haveRuntime || !fs.existsSync(cableSave),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/data-distribution-astro.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const save = path.join(root, bank, `${spec.checkpoint}.sav`);
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/distribution-test-'));
  const result = movieRunner(out, save, { BOKTAI3_EXEC_BRANCHES: '1' })(movie);
  assert.equal(result.kind, 'staged-on-both');
  assert.equal(result.rom.status, 'match');
  assert.deepEqual(result.rom.reviewed, ['outcome:data-distribution-v1']);
  assert.equal(result.rom.through, movie.outcome.samples.at(-1).tick);
  assert.ok(result.rom.entries.includes(0x08108C94)); // LinkHandshake_UpdateSearch
  assert.ok(result.rom.entries.includes(0x0822EA14)); // GameState_InsertUniqueListEntry
});

// verify-scene-outcome.mjs reads chained-pointer and task observer fields (scene_observers.mjs
// `chain`/`task`/`at`) the way the ledger does; before ledger 20 it read them as GAME_STATE
// offsets and failed both link recipes at their first sample (race poll 1830, distribution 1687).
test('the standalone scene verifier reads chained observer fields of the link recipes', {
  skip: !haveRuntime || !fs.existsSync(path.join(root, 'build/portcov/bank', `${cableSaveSpec.checkpoint}.sav`)),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/data-distribution-astro.json');
  const output = execFileSync(process.execPath, ['tools/portcov/verify-scene-outcome.mjs', file, wasm], {
    cwd: root, env: { ...process.env, BOKTAI3_HARNESS: harness }, timeout: 120_000, encoding: 'utf8',
  });
  assert.match(output, /data-distribution-v1: both engines matched 97 reviewed observations through poll 2352/);
});

test('the modeled RFU adapter starts an empty Crossover search on both engines', {
  skip: !haveRuntime || !fs.existsSync(cableSave),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/crossover-rfu-adapter.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const save = path.join(root, bank, `${spec.checkpoint}.sav`);
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/rfu-adapter-test-'));
  const result = movieRunner(out, save, { BOKTAI3_EXEC_BRANCHES: '1' })(movie);
  assert.equal(result.kind, 'staged-on-both');
  assert.equal(result.rom.status, 'match');
  assert.deepEqual(result.rom.reviewed, ['outcome:rfu-adapter-v1']);
  assert.equal(result.rom.through, movie.outcome.samples.at(-1).tick);
  assert.ok(result.rom.entries.includes(0x08244A38)); // IntrSIO32, executed in IWRAM
});

test('the modeled Crossover child completes the first application handshake', {
  skip: !haveRuntime || !fs.existsSync(cableSave),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/crossover-rfu-peer.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const save = path.join(root, bank, `${spec.checkpoint}.sav`);
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/rfu-crossover-test-'));
  const result = movieRunner(out, save, { BOKTAI3_EXEC_BRANCHES: '1' })(movie);
  assert.equal(result.kind, 'staged-on-both');
  assert.equal(result.rom.status, 'match');
  assert.deepEqual(result.rom.reviewed, ['outcome:rfu-crossover-v1']);
  assert.equal(result.rom.through, movie.outcome.samples.at(-1).tick);
  assert.ok(result.rom.entries.includes(0x08244D2C)); // sio32intr_clock_slave
  assert.ok(result.rom.entries.includes(0x08035EB8)); // Wireless_BeginParentNiSession
  assert.ok(result.rom.entries.includes(0x08037ECC)); // WirelessExchange_OnPacketSent
  assert.ok(result.rom.entries.includes(0x08037DEC)); // WirelessExchange_OnPacketReceived
  assert.ok(result.rom.entries.includes(0x08038764)); // WirelessGameMenu_UpdateSelection
});

test('the modeled Crossover child finishes a round and Boktai saves the result', {
  skip: !haveRuntime || !fs.existsSync(cableSave),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/crossover-rfu-round.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const save = path.join(root, bank, `${spec.checkpoint}.sav`);
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/rfu-crossover-round-test-'));
  const result = movieRunner(out, save, { BOKTAI3_EXEC_BRANCHES: '1' })(movie);
  assert.equal(result.kind, 'staged-on-both');
  assert.equal(result.rom.status, 'match');
  assert.deepEqual(result.rom.reviewed, ['outcome:rfu-crossover-round-v1']);
  assert.equal(result.rom.through, movie.outcome.samples.at(-1).tick);
  assert.ok(result.rom.entries.includes(0x08038AD4)); // WirelessGameMenu_UpdateActiveRound
  assert.ok(result.rom.entries.includes(0x0803B314)); // WirelessResultPanel_UpdateDismissal
  assert.ok(result.rom.entries.includes(0x08038F08)); // WirelessTradeMenu_UpdateSaveResult
});

test('winning against the modeled Crossover child awards and saves points', {
  skip: !haveRuntime || !fs.existsSync(cableSave),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/crossover-rfu-win.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const save = path.join(root, bank, `${spec.checkpoint}.sav`);
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/rfu-crossover-win-test-'));
  const result = movieRunner(out, save, { BOKTAI3_EXEC_BRANCHES: '1' })(movie);
  const closing = movie.outcome.samples.at(-1);
  assert.equal(result.kind, 'staged-on-both');
  assert.equal(result.rom.status, 'match');
  assert.deepEqual(result.rom.reviewed, ['outcome:rfu-crossover-round-v1']);
  assert.equal(result.rom.through, closing.tick);
  assert.equal(closing.points, 10);
  assert.equal(closing.matchAndWinCounters, 0x10001);
  assert.ok(result.rom.entries.includes(0x080397D4)); // WirelessGame_AddWeightedScore
  assert.ok(result.rom.entries.includes(0x08038F08)); // WirelessTradeMenu_UpdateSaveResult
});

test('a Crossover timeout advances to a second round and shows both total times', {
  skip: !haveRuntime || !fs.existsSync(cableSave),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/crossover-rfu-timeout.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const save = path.join(root, bank, `${spec.checkpoint}.sav`);
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/rfu-crossover-timeout-test-'));
  const result = movieRunner(out, save, { BOKTAI3_EXEC_BRANCHES: '1' })(movie);
  const samples = new Map(movie.outcome.samples.map(sample => [sample.tick, sample]));
  assert.equal(result.kind, 'staged-on-both');
  assert.equal(result.rom.status, 'match');
  assert.deepEqual(result.rom.reviewed, ['outcome:rfu-crossover-timeout-v1']);
  assert.equal(result.rom.through, movie.outcome.samples.at(-1).tick);
  assert.equal(samples.get(3354).roundTimeLeft, 0);
  assert.equal(samples.get(3354).roundActive, 0);
  assert.equal(samples.get(3523).roundCount, 2);
  assert.equal(samples.get(3821).localResultTime, 0x100e00);
  assert.equal(samples.get(3821).remoteResultTime, 0x000e00);
  assert.equal(samples.get(4069).saveResult, 1);
  assert.equal(movie.outcome.samples.at(-1).matchAndWinCounters, 0x10001);
});

test('Crossover applies the selected equipment and item mode', {
  skip: !haveRuntime || !fs.existsSync(cableSave),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/crossover-rfu-selection.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const save = path.join(root, bank, `${spec.checkpoint}.sav`);
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/rfu-crossover-selection-test-'));
  const result = movieRunner(out, save, { BOKTAI3_EXEC_BRANCHES: '1' })(movie);
  const samples = new Map(movie.outcome.samples.map(sample => [sample.tick, sample]));
  assert.equal(result.kind, 'staged-on-both');
  assert.equal(result.rom.status, 'match');
  assert.deepEqual(result.rom.reviewed, ['outcome:rfu-crossover-selection-v1']);
  assert.equal(result.rom.through, movie.outcome.samples.at(-1).tick);
  assert.equal(samples.get(2481).equipmentSlot, 1);
  assert.equal(samples.get(2491).itemSlot, 1);
  assert.equal(samples.get(2501).itemMode, 1);
  assert.equal(samples.get(2522).equipmentMask, 0xecf);
  assert.equal(samples.get(2522).itemMask, 0x5111);
  assert.equal(samples.get(2634).actionVariant, 6);
  assert.equal(samples.get(2704).queuedItemCounts, 3);
  assert.equal(samples.get(3181).saveResult, 1);
});

test('a Crossover attack damages the Count and sends the earned fruit count', {
  skip: !haveRuntime || !fs.existsSync(cableSave),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/crossover-rfu-combat.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const save = path.join(root, bank, `${spec.checkpoint}.sav`);
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/rfu-crossover-combat-test-'));
  const replay = movieRunner(out, save, { BOKTAI3_EXEC_BRANCHES: '1' });
  const result = replay(movie, path.join(out, 'attack'));
  const samples = new Map(movie.outcome.samples.map(sample => [sample.tick, sample]));
  assert.equal(result.kind, 'staged-on-both');
  assert.equal(result.rom.status, 'match');
  assert.deepEqual(result.rom.reviewed, ['outcome:rfu-crossover-combat-v1']);
  assert.equal(result.rom.through, movie.outcome.samples.at(-1).tick);
  assert.equal(samples.get(2823).playerEnergy, 12);
  assert.equal(samples.get(2824).playerEnergy, 8);
  assert.equal(samples.get(2824).localItemCounts, 0x01000000);
  assert.equal(samples.get(2824).matchScore, 2);
  assert.equal(samples.get(2825).countHealth, 1144);
  assert.equal(samples.get(2832).mergingFruitState, 3);
  assert.equal(samples.get(2832).mergingFruitPosition, 0x006f009e);
  assert.equal(samples.get(2857).mergingFruitState, 0);
  assert.equal(samples.get(2875).localItemCounts, 0);
  assert.equal(samples.get(2875).sentPacketHeader, 8);
  assert.equal(samples.get(2875).sentPayload, 0x10005f5d);
  assert.equal(samples.get(2896).outgoingFruitState, 4);
  assert.equal(samples.get(2920).outgoingFruitState, 1);
  assert.equal(samples.get(3354).roundTimeLeft, 0);
  assert.equal(samples.get(4069).saveResult, 1);
  assert.equal(movie.outcome.samples.at(-1).points, 12);
  assert.ok(result.rom.entries.includes(0x080395D4)); // WirelessGame_AddItem
  assert.ok(result.rom.entries.includes(0x0803A514)); // WirelessGameItems_QueueLocalItem

  const withoutB = runs => runs.map(([keys, count]) => [keys & ~2, count]);
  const noAttack = {
    ...movie, keyRuns: withoutB(movie.keyRuns), tickKeyRuns: withoutB(movie.tickKeyRuns),
  };
  const rejected = replay(noAttack, path.join(out, 'without-attack')).rom;
  assert.equal(rejected.status, 'outcome-failed');
  assert.equal(rejected.engine, 'port');
  assert.equal(rejected.tick, 2824);
  assert.equal(rejected.field, 'playerEnergy');
  assert.equal(rejected.expected, 8);
  assert.equal(rejected.observed, 12);
});

test('four Crossover timeouts unlock and apply a form on round five', {
  skip: !haveRuntime || !fs.existsSync(cableSave),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/crossover-rfu-form.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const save = path.join(root, bank, `${spec.checkpoint}.sav`);
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/rfu-crossover-form-test-'));
  const result = movieRunner(out, save, { BOKTAI3_EXEC_BRANCHES: '1' })(movie);
  const samples = new Map(movie.outcome.samples.map(sample => [sample.tick, sample]));
  const closing = movie.outcome.samples.at(-1);
  assert.equal(result.kind, 'staged-on-both');
  assert.equal(result.rom.status, 'match');
  assert.deepEqual(result.rom.reviewed, ['outcome:rfu-crossover-form-v1']);
  assert.equal(result.rom.through, closing.tick);
  for (const [index, tick] of [3354, 4242, 5130, 6018].entries()) {
    assert.equal(samples.get(tick).roundCount, index + 1);
    assert.equal(samples.get(tick).roundTimeLeft, 0);
    assert.equal(samples.get(tick).gameMenuState, 2);
  }
  assert.equal(samples.get(6030).equipmentChoice3, 1);
  assert.equal(samples.get(6053).equipmentSlot, 3);
  assert.equal(samples.get(6074).equipmentMask, 0xc09);
  assert.equal(samples.get(6186).form, 2);
  assert.equal(samples.get(6186).playerSequence, 11);
  assert.equal(samples.get(6208).playerMode, 2);
  assert.equal(samples.get(6733).saveResult, 1);
  assert.equal(closing.scene, 1486);
  assert.equal(closing.points, 10);
  assert.equal(closing.matchAndWinCounters, 0x10001);
  assert.ok(result.rom.entries.includes(0x08158FC0)); // Player_EnterStateEleven
  assert.ok(result.rom.entries.includes(0x08146EAC)); // Player_UpdateAlternateFormCue
});

test('Boktai initiates the Crossover result when it loses all health', {
  skip: !haveRuntime || !fs.existsSync(cableSave),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/crossover-rfu-local-defeat.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const save = path.join(root, bank, `${spec.checkpoint}.sav`);
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/rfu-crossover-local-defeat-test-'));
  const result = movieRunner(out, save, { BOKTAI3_EXEC_BRANCHES: '1' })(movie);
  const samples = new Map(movie.outcome.samples.map(sample => [sample.tick, sample]));
  const closing = movie.outcome.samples.at(-1);
  assert.equal(result.kind, 'staged-on-both');
  assert.equal(result.rom.status, 'match');
  assert.deepEqual(result.rom.reviewed, ['outcome:rfu-crossover-local-defeat-v1']);
  assert.equal(result.rom.through, closing.tick);
  assert.equal(samples.get(5053).playerHealth, 0);
  assert.equal(samples.get(5053).playerDefeated, 1);
  assert.equal(samples.get(5055).localResult, 2);
  assert.equal(samples.get(5055).sentPacketHeader, 0x042d);
  assert.equal(samples.get(5055).sentPayload, 0x20283);
  assert.equal(samples.get(5064).remoteElapsed, 643);
  assert.equal(samples.get(5064).remoteResult, 0);
  assert.equal(samples.get(5086).outcome, 1);
  assert.equal(samples.get(5222).localResultTime, 0x472200);
  assert.equal(samples.get(5222).remoteResultTime, 0x472200);
  assert.equal(samples.get(5471).saveResult, 1);
  assert.equal(closing.scene, 1486);
  assert.equal(closing.points, 0);
  assert.equal(closing.matchAndWinCounters, 1);
  assert.ok(result.rom.entries.includes(0x080396D8)); // WirelessGame_NotifyPlayerDefeated
  assert.ok(result.rom.entries.includes(0x08038094)); // WirelessExchange_CaptureLocalResult
});

test('Boktai queues and applies three kinds of incoming Crossover fruit', {
  skip: !haveRuntime || !fs.existsSync(cableSave),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/crossover-rfu-fruit.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const save = path.join(root, bank, `${spec.checkpoint}.sav`);
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/rfu-crossover-fruit-test-'));
  const result = movieRunner(out, save, { BOKTAI3_EXEC_BRANCHES: '1' })(movie);
  const samples = new Map(movie.outcome.samples.map(sample => [sample.tick, sample]));
  const closing = movie.outcome.samples.at(-1);
  assert.equal(result.kind, 'staged-on-both');
  assert.equal(result.rom.status, 'match');
  assert.deepEqual(result.rom.reviewed, ['outcome:rfu-crossover-fruit-v1']);
  assert.equal(result.rom.through, closing.tick);
  const arrival = samples.get(2644);
  assert.equal(arrival.receivedPayload, 0x1110515e);
  assert.equal(arrival.incomingFruit1, 0x01000105);
  assert.equal(arrival.incomingFruit2, 0x01000105);
  assert.equal(arrival.incomingFruit3, 0x01000105);
  assert.equal(samples.get(2677).effectRequest0, 0x10100);
  assert.equal(samples.get(2745).effectRequest1, 0x10101);
  assert.equal(samples.get(2780).effectRequest0, 0x10102);
  for (const tick of [2678, 2746, 2781]) {
    assert.equal(samples.get(tick).effectActorsUsed, 1);
  }
  assert.equal(samples.get(2746).effectActorState, 3);
  assert.equal(samples.get(2781).effectActorState, 6);
  const drained = samples.get(2843);
  assert.equal(drained.currentFruitCounts, 0);
  assert.equal(drained.effectReadIndex, drained.effectWriteIndex);
  assert.equal(drained.effectActorsUsed, 0);
  assert.equal(samples.get(3305).remoteElapsed, 660);
  assert.equal(samples.get(3721).saveResult, 1);
  assert.equal(closing.scene, 1486);
  assert.equal(closing.points, 10);
  assert.equal(closing.matchAndWinCounters, 0x10001);
  assert.ok(result.rom.entries.includes(0x08199790)); // SceneEffectQueue_QueueTypeZeroEffect
  assert.ok(result.rom.entries.includes(0x081998B0)); // SceneEffectQueue_QueueTypeOneEffect
  assert.ok(result.rom.entries.includes(0x081999CC)); // SceneEffectQueue_QueueTypeTwoEffect
});

test('Boktai dismisses the Crossover error after RFU link recovery expires', {
  skip: !haveRuntime || !fs.existsSync(cableSave),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/crossover-rfu-signal-loss.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const save = path.join(root, bank, `${spec.checkpoint}.sav`);
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/rfu-crossover-signal-loss-test-'));
  const result = movieRunner(out, save, { BOKTAI3_EXEC_BRANCHES: '1' })(movie);
  const samples = new Map(movie.outcome.samples.map(sample => [sample.tick, sample]));
  const closing = movie.outcome.samples.at(-1);
  assert.equal(result.kind, 'staged-on-both');
  assert.equal(result.rom.status, 'match');
  assert.deepEqual(result.rom.reviewed, ['outcome:rfu-crossover-signal-loss-v1']);
  assert.equal(result.rom.through, closing.tick);
  assert.equal(samples.get(2634).gameMenuState, 7);
  assert.equal(samples.get(2634).slotStrength, 0xff);
  for (const [i, tick] of [2638, 2642, 2646, 2650].entries()) {
    assert.equal(samples.get(tick).slotStrength, 0);
    assert.equal(samples.get(tick).missedStrengthChecks, i + 1);
  }
  assert.equal(samples.get(2650).missingSlots, 1);
  assert.equal(samples.get(2650).recoveringSlots, 1);
  assert.equal(samples.get(2889).recoveryTimer, 0);
  assert.equal(samples.get(2890).controllerStatus, 2);
  assert.equal(samples.get(2890).statusMenuState, 2);
  assert.equal(samples.get(2890).statusWindow, 1);
  assert.equal(samples.get(2890).hudControlMode, 7);
  assert.equal(samples.get(2890).backgroundPaletteColor, 0x35b4);
  assert.equal(samples.get(2995).statusMenuState, 3);
  assert.equal(closing.scene, 1486);
  assert.equal(closing.controllerActive, 0);
  assert.equal(closing.statusMenuActive, 0);
  assert.equal(closing.matchAndWinCounters, 0);
  assert.ok(result.rom.entries.includes(0x082239E0)); // RfuManager_UpdateLinkRecovery
  assert.ok(result.rom.entries.includes(0x08036FC8)); // WirelessStatusMenu_UpdateDismissibleMessageState
  assert.ok(result.rom.entries.includes(0x08037064)); // WirelessStatusMenu_UpdateExitState
});

test('Boktai restores a missing Crossover child and receives its next status', {
  skip: !haveRuntime || !fs.existsSync(cableSave),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/crossover-rfu-recovery.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const save = path.join(root, bank, `${spec.checkpoint}.sav`);
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/rfu-crossover-recovery-test-'));
  const result = movieRunner(out, save, { BOKTAI3_EXEC_BRANCHES: '1' })(movie);
  const samples = new Map(movie.outcome.samples.map(sample => [sample.tick, sample]));
  const closing = movie.outcome.samples.at(-1);
  assert.equal(result.kind, 'staged-on-both');
  assert.equal(result.rom.status, 'match');
  assert.deepEqual(result.rom.reviewed, ['outcome:rfu-crossover-recovery-v1']);
  assert.equal(result.rom.through, closing.tick);
  const lost = samples.get(2650);
  assert.equal(lost.connectedSlots, 0);
  assert.equal(lost.missingSlots, 1);
  assert.equal(lost.recoveringSlots, 1);
  assert.equal(lost.recoveryTimer, 239);
  const restored = samples.get(2666);
  assert.equal(restored.slotStrength, 0xff);
  assert.equal(restored.connectedSlots, 1);
  assert.equal(restored.missingSlots, 0);
  assert.equal(restored.recoveringSlots, 0);
  assert.equal(restored.recoveryTimer, 0);
  assert.equal(restored.gameMenuState, 7);
  assert.equal(restored.roundTimeLeft, lost.roundTimeLeft - 16);
  assert.equal(restored.statusMenuState, 0);
  assert.equal(samples.get(2704).receivedPayload, 0x4e5a);
  assert.equal(samples.get(2704).remoteHealth, 0x4e5a);
  assert.equal(samples.get(3181).saveResult, 1);
  assert.equal(closing.scene, 1486);
  assert.equal(closing.points, 10);
  assert.equal(closing.matchAndWinCounters, 0x10001);
});

test('a rejected Crossover status transfer opens the controller error screen', {
  skip: !haveRuntime || !fs.existsSync(cableSave),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/crossover-rfu-request-error.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const save = path.join(root, bank, `${spec.checkpoint}.sav`);
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/rfu-crossover-request-error-test-'));
  const result = movieRunner(out, save, { BOKTAI3_EXEC_BRANCHES: '1' })(movie);
  const samples = new Map(movie.outcome.samples.map(sample => [sample.tick, sample]));
  const closing = movie.outcome.samples.at(-1);
  assert.equal(result.kind, 'staged-on-both');
  assert.equal(result.rom.status, 'match');
  assert.deepEqual(result.rom.reviewed, ['outcome:rfu-crossover-request-error-v1']);
  assert.equal(result.rom.through, closing.tick);
  assert.equal(samples.get(2634).gameMenuState, 7);
  assert.equal(samples.get(2638).controllerStatus, 1);
  assert.equal(samples.get(2638).slotStrength, 0xff);
  assert.equal(samples.get(2639).connectedSlots, 0);
  assert.equal(samples.get(2639).statusMenuState, 1);
  assert.equal(samples.get(2642).statusWindow, -1);
  assert.equal(samples.get(2643).statusWindow, 1);
  assert.equal(samples.get(2643).hudControlMode, 7);
  assert.equal(samples.get(2643).backgroundPaletteColor, 0x35b4);
  for (const tick of [2703, 2713, 2723]) {
    assert.equal(samples.get(tick).statusMenuState, 1);
    assert.equal(samples.get(tick).pauseFlags, 4);
  }
  assert.equal(closing.scene, 1656);
  assert.equal(closing.statusMenuState, 1);
  assert.equal(closing.statusMenuTimer, 125);
  assert.equal(closing.roundTimeLeft, 716);
  assert.equal(closing.matchAndWinCounters, 0);
  assert.ok(result.rom.entries.includes(0x0803524C)); // Wireless_ResetAfterError
  assert.ok(result.rom.entries.includes(0x08036F48)); // WirelessStatusMenu_UpdateDisconnectState
});

test('Crossover disconnects a child whose RFU serial fails admission', {
  skip: !haveRuntime || !fs.existsSync(cableSave),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/crossover-rfu-wrong-serial.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const save = path.join(root, bank, `${spec.checkpoint}.sav`);
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/rfu-crossover-wrong-serial-test-'));
  const replay = movieRunner(out, save, { BOKTAI3_EXEC_BRANCHES: '1' });
  const result = replay(movie, path.join(out, 'rejected-child'));
  const samples = new Map(movie.outcome.samples.map(sample => [sample.tick, sample]));
  const closing = movie.outcome.samples.at(-1);
  assert.equal(result.status, 'pass');
  assert.equal(result.kind, 'staged-on-both');
  assert.equal(result.rom.through, closing.tick);
  assert.deepEqual(result.rom.reviewed, ['outcome:rfu-crossover-wrong-serial-v1']);
  assert.ok(result.rom.entries.includes(0x082245A8)); // RfuManager_UpdateChildAdmissions
  assert.ok(result.rom.entries.includes(0x082249A8)); // RfuManager_DisconnectAndWait
  assert.equal(samples.get(2425).remoteAdapterId, 0x2b01);
  assert.equal(samples.get(2427).remoteSerial, 0x002a);
  assert.equal(samples.get(2431).connectedSlots, 1);
  assert.equal(samples.get(2432).connectedSlots, 0);
  assert.ok(movie.outcome.samples.every(sample => sample.acceptedSlots === 0));
  assert.equal(closing.scene, 1486);
  assert.equal(closing.controllerActive, 0);

  // End the control at the serial observation. The accepted child keeps the
  // lobby open after B and has a different poll schedule from then on.
  const controlSamples = movie.outcome.samples.filter(sample => sample.tick <= 2427);
  const controlPolls = controlSamples.at(-1).tick + 1;
  let controlFrames = controlPolls;
  for (const frame of movie.skipPollFrames) {
    if (frame < controlFrames) ++controlFrames;
  }
  const prefix = (runs, remaining) => {
    const result = [];
    for (const [key, count] of runs) {
      if (!remaining) break;
      const length = Math.min(count, remaining);
      result.push([key, length]);
      remaining -= length;
    }
    return result;
  };
  const accepted = replay({
    ...movie, cablePeer: 'rfu-crossover', keyRuns: prefix(movie.keyRuns, controlFrames),
    skipPollFrames: movie.skipPollFrames.filter(frame => frame < controlFrames),
    tickKeyRuns: prefix(movie.tickKeyRuns, controlPolls),
    outcome: { ...movie.outcome, samples: controlSamples },
  }, path.join(out, 'allowed-child')).rom;
  assert.equal(accepted.status, 'outcome-failed');
  assert.equal(accepted.tick, 2427);
  assert.equal(accepted.field, 'remoteSerial');
  assert.equal(accepted.observed, 0x002b);
});

test('an oversized Crossover status packet exposes the receive timing difference', {
  skip: !haveRuntime || !fs.existsSync(cableSave),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/crossover-rfu-oversize-status.diagnostic');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const save = path.join(root, bank, `${spec.checkpoint}.sav`);
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/rfu-crossover-oversize-status-test-'));
  const result = movieRunner(out, save, { BOKTAI3_EXEC_BRANCHES: '1' })(movie);
  const rejected = movie.outcome.samples.find(sample => sample.tick === 2640);
  assert.equal(rejected.niReceiveState, 0x47);
  assert.equal(rejected.niReceiveError, 0x0701);
  assert.equal(rejected.niDeclaredBytes, 13);
  assert.equal(rejected.niBufferBytes, 12);
  assert.equal(result.status, 'pass');
  assert.equal(result.polls, movie.outcome.samples.at(-1).tick + 1);
  assert.equal(result.rom.status, 'different');
  assert.equal(result.rom.tick, 2642);
  const { actors } = result.rom.changes;
  assert.equal(actors.rom[0].position[1], 526);
  assert.equal(actors.port[0].position[1], 528);
});

test('declining the modeled Crossover child resumes the empty search', {
  skip: !haveRuntime || !fs.existsSync(cableSave),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/crossover-rfu-decline.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const save = path.join(root, bank, `${spec.checkpoint}.sav`);
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/rfu-crossover-decline-test-'));
  const result = movieRunner(out, save, { BOKTAI3_EXEC_BRANCHES: '1' })(movie);
  assert.equal(result.kind, 'staged-on-both');
  assert.equal(result.rom.status, 'match');
  assert.deepEqual(result.rom.reviewed, ['outcome:rfu-crossover-decline-v1']);
  assert.equal(result.rom.through, movie.outcome.samples.at(-1).tick);
  assert.ok(result.rom.entries.includes(0x08036AFC)); // Wireless_RequestDisconnectPeer
  assert.ok(result.rom.entries.includes(0x082466D4)); // rfu_CB_disconnect
  assert.ok(result.rom.entries.includes(0x08034F44)); // Wireless_UpdateSearchRestartDelay

  const diagnostic = path.join(root, 'tools/portcov/recipes/crossover-rfu-no-adapter.diagnostic');
  const { save: absentSpec, ...absent } = JSON.parse(fs.readFileSync(diagnostic));
  assert.deepEqual(absentSpec, spec);
  const noAdapter = movieRunner(out, save, { BOKTAI3_EXEC_BRANCHES: '1' })(absent, path.join(out, 'no-adapter'));
  assert.equal(noAdapter.kind, 'play');
  assert.equal(noAdapter.rom.status, 'match');
  assert.equal(noAdapter.rom.through, absent.outcome.samples.at(-1).tick);
  assert.ok(!noAdapter.rom.entries.includes(0x082466D4));
});

function deriveBattery(spec, out) {
  const save = path.join(out, 'battery.sav');
  execFileSync(process.env.PYTHON || 'python3', ['tools/assets/saves.py', 'derive',
    spec.derivation, path.join(bank, `${spec.checkpoint}.sav`), save], { cwd: root });
  return save;
}

test('dual staging passes, then input, HP and closing-observation edits fail', { skip: !haveRuntime || !fs.existsSync(save) }, () => {
  const movie = JSON.parse(fs.readFileSync(fixture)).movies.smoke;
  movie.commands = [{ afterTick: 1710, op: 'callproc', procedure: 1 }];
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/staged-test-'));
  const result = movieRunner(out, save)(movie);
  const log = fs.readFileSync(path.join(out, 'rom/harness.log'), 'utf8');
  assert.equal(result.kind, 'staged-on-both');
  assert.equal(result.rom.status, 'match');
  assert.equal(result.rom.through, movie.ticks - 1);
  assert.ok(result.rom.entries.includes(0x0821AD08));
  assert.match(log, /^portcov-v3 complete 1842 1$/m);

  const expected = fs.readFileSync(path.join(out, 'rom/portcov-expected.bin'));
  const script = fs.readFileSync(path.join(out, 'rom/harness.txt'), 'utf8').replace(' trace\n', ' check\n');
  function check(name, inputs, samples, want) {
    const dir = path.join(out, name);
    fs.mkdirSync(dir);
    const command = path.join(dir, 'harness.txt');
    fs.writeFileSync(command, inputs);
    fs.writeFileSync(path.join(dir, 'portcov-expected.bin'), samples);
    const output = execFileSync(harness, [path.join(root, 'baserom.gba'), command, dir], {
      env: { ...process.env, BOKTAI3_SAV: save, BOKTAI3_HEADLESS: '1',
        BOKTAI3_EXEC_ONLY: '1', BOKTAI3_NO_COVERAGE: '1' },
      timeout: 20_000, encoding: 'utf8',
    });
    assert.match(output, want);
  }
  check('missing-close', script.replace(/(holdt \S+ )(\d+)\n$/, (_, hold, count) => `${hold}${Number(count) - 1}\n`),
    expected, /^portcov-v3 error 1841 1$/m);
  check('different-keys', script.replace('holdt NONE 942', 'holdt A 942'), expected, /^portcov-v3 different 1 0$/m);
  const hp = Buffer.from(expected);
  let offset = 0, actorPoll = 0;
  while (offset < hp.length && !hp[offset + 19]) {
    const size = sampleSize(hp, offset);
    assert.ok(size);
    offset += size;
    actorPoll++;
  }
  assert.ok(offset < hp.length, 'fixture must contain a live room actor');
  hp[offset + HEADER_BYTES + ACTOR_HP_OFFSET] ^= 1;
  const stageCount = Number(actorPoll > movie.commands[0].afterTick);
  check('different-hp', script, hp, new RegExp(`^portcov-v3 different ${actorPoll + 1} ${stageCount}$`, 'm'));
});

test('the scalar story call and command-omitted control are both required', {
  skip: !haveRuntime || !fs.existsSync(path.join(root, bank, '0002.sav')),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/sealed-prison-advance-story.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const save = path.join(root, bank, `${spec.checkpoint}.sav`);
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/scalar-test-'));
  const replay = movieRunner(out, save);
  const passing = path.join(out, 'passing');
  const result = replay(movie, passing).rom;
  assert.equal(result.status, 'match');
  assert.deepEqual(result.staged.map(s => [s.afterTick, s.scene, s.procedure, s.args, s.scheduler, s.entries]),
    [[1710, 2698, 875, [4], 1, 1]]);
  assert.equal(result.witness.after.story, 4);
  assert.equal(result.control.after.story, 2);
  assert.match(fs.readFileSync(path.join(passing, 'rom/harness.log'), 'utf8'),
    /^portcov-v3 complete 1731 1$/m);
  assert.match(fs.readFileSync(path.join(passing, 'without-command/rom-check/harness.log'), 'utf8'),
    /^portcov-v3 complete 1731 0$/m);
  assert.ok(!fs.existsSync(path.join(passing, 'rom-check')));
  assert.ok(!fs.existsSync(path.join(passing, 'without-command/rom')));
  const bad = replay({ ...movie, stageWitness: { ...movie.stageWitness, without: { scene: 2698, story: 3 } } },
    path.join(out, 'bad-control')).rom;
  assert.equal(bad.status, 'incomplete');
  assert.equal(bad.reason, 'The command-omitted control failed');
  assert.match(bad.control.reason, /expected story=3, got 2/);
});

test('Nidhoggr arrival fills the HUD gauge with one staged creation', {
  skip: !haveRuntime || !fs.existsSync(path.join(root, bank, '0045.sav')),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/nidhoggr-ship-arrival.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const save = path.join(root, bank, `${spec.checkpoint}.sav`);
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/nidhoggr-test-'));
  const { rom } = movieRunner(out, save)(movie);
  assert.equal(rom.status, 'match');
  assert.equal(rom.through, 1412);
  assert.deepEqual(rom.witness.before.storedEnergy, [73, 6609]);
  assert.deepEqual(rom.witness.after.storedEnergy, [6609, 6609]);
  assert.deepEqual(rom.control.after.storedEnergy, [73, 6609]);
  assert.ok(rom.entries.includes(0x0819783c), 'the original Nidhoggr creator ran on both engines');
});

test('Bronze Armor is witnessed by body identity and position', {
  skip: !haveRuntime || !fs.existsSync(path.join(root, bank, '0005.sav')),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/bronze-armor-placement.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const save = path.join(root, bank, `${spec.checkpoint}.sav`);
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/armor-test-'));
  const { rom } = movieRunner(out, save)(movie);
  assert.equal(rom.status, 'match');
  assert.deepEqual(rom.witness.before.sceneBody, [49027, 4, null]);
  assert.deepEqual(rom.witness.after.sceneBody, [49027, 4, [1408, 256, 1024]]);
  assert.deepEqual(rom.control.after.sceneBody, [49027, 4, null]);
  assert.ok(rom.entries.includes(0x0818c674), 'the original Armor creator ran on both engines');
});

test('the Warp Circle reaches full lift while the control stays absent', {
  skip: !haveRuntime || !fs.existsSync(path.join(root, bank, '0014.sav')),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/lifeless-town-warp-circle.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const save = path.join(root, bank, `${spec.checkpoint}.sav`);
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/warp-test-'));
  const { rom } = movieRunner(out, save)(movie);
  assert.equal(rom.status, 'match');
  assert.equal(rom.witness.before.warpCircleLift, null);
  assert.equal(rom.witness.after.warpCircleLift, 24);
  assert.equal(rom.control.after.warpCircleLift, null);
  assert.ok(rom.entries.includes(0x0805376c), 'both engines entered the original Warp Circle creator');
  assert.ok(rom.entries.includes(0x08052a40), 'both engines ran the sprite lift update');
});

test('Hresvelgr event locks movement on both engines', {
  skip: !haveRuntime || !fs.existsSync(path.join(root, bank, '0023.sav')),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/hresvelgr-event-input-lock.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const save = path.join(root, bank, `${spec.checkpoint}.sav`);
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/hresvelgr-test-'));
  const { rom } = movieRunner(out, save)(movie);
  assert.equal(rom.status, 'match');
  assert.deepEqual(rom.witness.after.position, [2816, 512, 2816]);
  assert.deepEqual(rom.control.after.position, [2816, 512, 2672]);
});

test('the forge menu opens with the selected slots before the native timer', {
  skip: !haveRuntime || !fs.existsSync(path.join(root, bank, '0017.sav')),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/smith-forge-result-menu.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/forge-test-'));
  const battery = fs.readFileSync(path.join(root, bank, `${spec.checkpoint}.sav`));
  battery.writeUInt32BE(spec.solarBaseline);
  const save = path.join(out, 'battery.sav');
  fs.writeFileSync(save, battery);
  const { rom } = movieRunner(out, save)(movie);
  assert.equal(rom.status, 'match');
  assert.equal(rom.witness.before.resultMenu, null);
  assert.deepEqual(rom.witness.after.resultMenu, [2, 2, 9]);
  assert.equal(rom.control.after.resultMenu, null);
  assert.ok(rom.entries.includes(0x0801d0bc), 'both engines opened the original Result Menu');
  assert.ok(rom.entries.includes(0x0801c5e4), 'both engines advanced the menu intro');
});

test('the original Vanargand Head enables its foreground sprite', {
  skip: !haveRuntime || !fs.existsSync(path.join(root, bank, '0071.sav')),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/vanargand-head-foreground.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const save = path.join(root, bank, `${spec.checkpoint}.sav`);
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/head-test-'));
  const { rom } = movieRunner(out, save)(movie);
  assert.equal(rom.status, 'match');
  assert.equal(rom.witness.before.headForeground, null);
  assert.deepEqual(rom.witness.after.headForeground, [true, -58, 74]);
  assert.equal(rom.control.after.headForeground, null);
  const rows = fs.readFileSync(path.join(out, 'rom', 'head-foreground.bin'));
  assert.equal(rows[8 + 1], 0, 'the foreground starts disabled');
  assert.equal(rows[16 + 1], 1, 'the next native update enables it');
  assert.ok(rom.entries.includes(0x081f2034), 'both engines entered the native head creator');
});

test('the outdoor Pile Driver displays its active sprite at the room anchor', {
  skip: !haveRuntime || !fs.existsSync(path.join(root, bank, '0016.sav')),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/lifeless-town-piledriver-sprite.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const save = path.join(root, bank, `${spec.checkpoint}.sav`);
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/pile-driver-test-'));
  const { rom } = movieRunner(out, save)(movie);
  assert.equal(rom.status, 'match');
  assert.equal(rom.witness.before.pileDriverSprite, null);
  assert.deepEqual(rom.witness.after.pileDriverSprite, [0, 1920, 512, 1920]);
  assert.equal(rom.control.after.pileDriverSprite, null);
  const rows = fs.readFileSync(path.join(out, 'rom', 'pile-driver-sprite.bin'));
  assert.equal(rows[0], 0, 'the panel is absent before staging');
  assert.equal(rows[10], 1, 'the panel enables its sprite by the next poll');
  assert.ok(rom.entries.includes(0x0805bcec), 'both engines entered the original sprite initializer');
});

test('the Count purification callback dims the display while the gauge stays empty', {
  skip: !haveRuntime || !fs.existsSync(path.join(root, bank, '0016.sav')),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/count-purification-fade.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/purification-test-'));
  const { rom } = movieRunner(out, deriveBattery(spec, out))(movie);
  assert.equal(rom.status, 'match');
  assert.deepEqual(rom.witness.before.fadeLevels, [64, 64]);
  assert.deepEqual(rom.witness.after.fadeLevels, [47, 47]);
  assert.deepEqual(rom.control.after.fadeLevels, [64, 64]);
  const rows = fs.readFileSync(path.join(out, 'rom', 'values.bin'));
  assert.equal(rows.length, (2510 - 2474 + 1) * 16);
  assert.deepEqual([0, 4, 8, 12].map(n => rows.readInt32LE(rows.length - 16 + n)), [0, 2000, 47, 47]);
});

test('the Ratatosk rematch reveals the stage icon ahead of the natural timer', {
  skip: !haveRuntime || !fs.existsSync(path.join(root, bank, '0065.sav')),
}, () => {
  const file = path.join(root, 'tools/portcov/recipes/ratatosk-rematch-stage-icon.json');
  const { save: spec, ...movie } = JSON.parse(fs.readFileSync(file));
  const out = fs.mkdtempSync(path.join(root, 'build/portcov/stage-icon-test-'));
  const { rom } = movieRunner(out, deriveBattery(spec, out))(movie);
  assert.equal(rom.status, 'match');
  assert.equal(rom.witness.before.stageIcon, null);
  assert.deepEqual(rom.witness.after.stageIcon, [11, 0]);
  assert.equal(rom.control.after.stageIcon, null);
  assert.ok(rom.entries.includes(0x08056020), 'both engines entered the native stage icon creator');
  assert.ok(rom.entries.includes(0x08055c04), 'both engines advanced the stage icon reveal');
});
