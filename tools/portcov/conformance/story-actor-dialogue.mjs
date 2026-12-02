// Observe a native message actor's animation, acknowledgment and page advance.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { compare, loadMovie, playPort, playRom, verifySamples } from './movie.mjs';

const WAIT = 0x081cd024; // MessageActor_WaitForState4A
const ANIMATION_STATE = 0x081c879c; // StoryCharacter_StartAndMaybeFinishAnim
const ANIMATION = 0x0802dcd8; // Actor_PlayAnimationEntry
const ACK = 0x08020d68; // Trigger_ConsumePending
const TEXT = 0x0821add4; // Text_LookupString
const WINDOW = 0x08030dbc; // MessageWindow_ShowMessage
const RECEIVER = 0x168;
const ACK_RETURN = 0x081cd049;
const ANIMATION_RETURNS = [0x081c8849, 0x081c88e9];

function timeline(events, watch) {
  let actor = 0;
  const observed = [];
  for (const { tick, name, args: [r0, r1, r2] } of events) {
    if (tick < watch.from || tick >= watch.through) continue;
    if (name === 'wait') {
      assert(r1, 'Missing message actor');
      if (!actor) {
        actor = r1;
        observed.push({ tick, name });
      }
      assert.equal(r1, actor, 'Ambiguous message actor identity');
    } else if (name === 'animation') {
      assert(actor && r0 === actor, 'Animation came from a different actor');
      observed.push({ tick, name, animation: r1, mode: r2 });
    } else if (name === 'ack') {
      assert(actor && r0 === actor + RECEIVER, 'Acknowledgment used a different receiver');
      assert.equal(r1, 1, 'Acknowledgment consumed a different message count');
      observed.push({ tick, name });
    } else if (name === 'window') {
      observed.push({ tick, name });
    } else if (r0 >= 6028 && r0 <= 6029) {
      observed.push({ tick, name, id: r0 });
    }
  }
  return observed;
}

async function main() {
  const [file, out, wasm] = process.argv.slice(2);
  assert(file && out, 'Usage: node tools/portcov/conformance/story-actor-dialogue.mjs RECIPE OUT [WASM]');
  const replay = loadMovie(file);
  const watch = replay.movie.storyActorDialogueV1;
  assert(watch && Number.isInteger(watch.from) && watch.from >= 0 &&
    watch.from < watch.through && watch.through === replay.keys.length - 1, 'Invalid closing poll');

  const port = [];
  const samples = await playPort(replay, wasm, [], (g, tick) => {
    const record = (name, args) => { port.push({ tick: tick(), name, args }); };
    let waiting = false, animating = false;
    g.on(WAIT, args => { waiting = true; record('wait', args); });
    g.on(WAIT, () => { waiting = false; }, { exit: true });
    g.on(ANIMATION_STATE, () => { animating = true; });
    g.on(ANIMATION_STATE, () => { animating = false; }, { exit: true });
    g.on(ANIMATION, args => { if (animating) record('animation', args); });
    g.on(ACK, args => { if (waiting) record('ack', args); });
    g.on(TEXT, args => record('text', args));
    g.on(WINDOW, args => record('window', args));
  });

  const rom = playRom(replay, out, [], [
    ['wait', WAIT], ['animation', ANIMATION], ['ack', ACK], ['text', TEXT], ['window', WINDOW],
  ]);
  verifySamples(samples, rom.samples, replay.keys, watch.scene);
  const romEvents = rom.events.filter(event =>
    (event.name !== 'animation' || ANIMATION_RETURNS.includes(event.args[14])) &&
    (event.name !== 'ack' || event.args[14] === ACK_RETURN));
  const portOutcome = timeline(port, watch), romOutcome = timeline(romEvents, watch);
  fs.writeFileSync(path.join(out, 'outcome.json'), JSON.stringify({ portOutcome, romOutcome }) + '\n');
  compare(portOutcome, romOutcome, 'Port and ROM message outcome differs');
  assert.deepEqual(portOutcome, watch.outcomes, 'Wrong animation or dialogue sequence');
  console.log(`${file}: matched the actor command and page advance through poll ${watch.through}`);
}

await main();
