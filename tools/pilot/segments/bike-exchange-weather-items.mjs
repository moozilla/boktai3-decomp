import { actionRow, close, gridSlot, itemSlots, menu, openPage, press } from '../tactics/pause-menu.mjs';

// Bank 0066 (story 175) on the unchanged battery: Continue opens the San Miguel town
// map; the fifth entry (R three times) is the bike circuit (scene 2201). Elefan trades
// bike points (GameState +0x7B2; the bank holds 1,662) for prizes (GCL procedures
// 2193-2197): 300 points draw from items 0, 4 and 12, 600 points from bike parts the
// player lacks and the weather items 27 (Mr. Rainnot), 28 (Tonniar .rM) and 29 (Sunny
// Clog). No bank save holds a weather item and no shop sells one; this is how a player
// gets them. One 300 draw first moves the script's random sequence so the two 600 draws
// give 28 and 29.
// Then the pause item page uses both (definition action kind 8): the Sunny Clog
// (selector 2) launches the bouncing action icon (SceneHud_LaunchActionIcon) and the
// timed result panel; Tonniar .rM runs the character item use
// (PauseMenu_BeginCharacterItemUse, PauseMenu_ApplyCharacterSelection).
// Reviewed (observer weather-items-v1): the first bag slot (GameState +0xA0) and the
// forecast flags the items set (PauseMenu_ApplyCharacterSelection: +0x610 sun, +0x612
// rain; Solar_ApplyIntensityModifiers reads them): slot 4 and no forecast on arrival,
// 29 after the swap that brings the Sunny Clog to slot 0, a forecast set after the Clog
// (which one depends on where it lands), 28 after the second swap, and after Tonniar .rM
// the slot empty with the rain forecast set and the sun forecast clear. The Clog lands
// on rain here (the same with 0-40 frames of waiting before the menu), so Tonniar .rM
// writes the forecast the Clog already set: the samples show the Clog's effect (no
// forecast -> rain); Tonniar's use shows only as its slot emptying.
const ELEFAN = { x: 896, z: 1408 }; // procedure 2199: placed at (768 + 128, 1280 + 128)
const running = (p, update) => p.tasks().some(t => t.update === update && !t.dead);
const g = p => p.lib.session.g;
function bag(p) {
  const gs = g(p).u32(g(p).types.globals.gGameState.addr);
  return { scene: p.scene, carriedSlot0: g(p).s16(gs + 0xa0), sunForecast: g(p).s16(gs + 0x610),
    rainForecast: g(p).s16(gs + 0x612) };
}

function* keys(p, list) {
  for (const tok of list.split(' ')) {
    const [k, f] = tok.split(':');
    if (k === 'w') yield* p.wait(Number(f));
    else {
      yield* p.hold(k, Number(f ?? 2));
      yield* p.wait(30);
    }
  }
}

// Swap bag slot FROM into slot 0 on the item page (action column row 1).
function* swapToFirst(p, from) {
  if (!(yield* openPage(p, 1))) return false;
  if (!(yield* actionRow(p, 1))) return false;
  if (!(yield* press(p, 'a', 1, 'PauseMenu_OnSwapSelectionUpdate'))) return false;
  if (!(yield* press(p, 'a', 1, 'SceneHud_UpdateActionSwap'))) return false;
  if (!(yield* gridSlot(p, from))) return false;
  yield* press(p, 'a');
  yield* p.wait(40);
  return yield* close(p);
}

// Use the item in bag slot 0 and page through its messages.
function* useFirst(p) {
  if (!(yield* openPage(p, 1))) return false;
  if (!(yield* actionRow(p, 0))) return false;
  if (!(yield* press(p, 'a', 1, 'SceneHud_UpdateActionSelection'))) return false;
  if (!(yield* press(p, 'a', 1, 'PauseMenu_OnItemUseConfirmationUpdate'))) return false;
  for (let i = 0; i < 4; i++) {
    yield* keys(p, 'a');
    yield* p.wait(30);
  }
  yield* p.wait(90);
  return yield* close(p);
}

export default {
  id: 'bike-exchange-weather-items',
  title: 'Bike circuit - trade bike points for weather items, then use them',
  save: 'build/saves/0066.sav',
  rawBattery: true,
  *play(p) {
    try {
      yield* p.continueSave(1500);
    } catch {
      // The bank save continues on the town map, not in a field scene.
    }
    if (!(yield* p.until(() => running(p, 'TownMap_OnUpdate'), 900))) return false;
    yield* p.wait(60);
    p.caption('Town map: the bike circuit');
    yield* keys(p, 'r w:20 r w:20 r w:20 a');
    if (!(yield* p.until(() => p.scene === 2201 && p.position, 900))) return false;
    yield* p.wait(90);
    p.beginSegment();
    p.review('observer', { observer: 'weather-items-v1', ...bag(p) });

    p.caption('Elefan: one 300-point and two 600-point exchanges');
    yield* p.walkTo(1000, 1430, { frames: 240 });
    yield* p.interact(ELEFAN);
    const tiers = ['w:20 a', 'w:20 right w:30 a', 'w:20 right w:30 a'];
    let tier = 0;
    for (let i = 0; i < 40; i++) {
      yield* p.wait(30);
      const dialogue = p.observe().dialogue;
      const id = dialogue.open ? dialogue.id : null;
      if (id === 5047) yield* keys(p, tiers[tier++]); // "Exchange how many points? 300 600 1200"
      else if (id === null) {
        if (tier >= tiers.length) break;
        yield* p.interact(ELEFAN);
      } else yield* keys(p, 'a');
    }
    yield* p.wait(60);
    const slots = itemSlots(p);
    const clog = slots.indexOf(29), tonniar = slots.indexOf(28);
    if (clog < 0 || tonniar < 0) return false;

    p.caption('Swap the Sunny Clog to the first slot');
    if (!(yield* swapToFirst(p, clog))) return false;
    if (bag(p).carriedSlot0 !== 29) return false;
    p.review('observer', { observer: 'weather-items-v1', ...bag(p) });

    p.caption('Use the Sunny Clog (29)');
    const before = bag(p);
    if (before.sunForecast || before.rainForecast) return false;
    if (!(yield* useFirst(p))) return false;
    if (itemSlots(p).includes(29)) return false;
    if (!bag(p).sunForecast === !bag(p).rainForecast) return false;
    p.review('observer', { observer: 'weather-items-v1', ...bag(p) });

    p.caption('Swap Tonniar .rM to the first slot');
    if (!(yield* swapToFirst(p, itemSlots(p).indexOf(28)))) return false;
    if (bag(p).carriedSlot0 !== 28) return false;
    p.review('observer', { observer: 'weather-items-v1', ...bag(p) });

    p.caption('Use Tonniar .rM (28)');
    if (!(yield* useFirst(p))) return false;
    if (itemSlots(p).includes(28)) return false;
    yield* p.wait(60);
    p.review('observer', { observer: 'weather-items-v1', ...bag(p) });
    const end = bag(p);
    return end.carriedSlot0 === -1 && end.rainForecast === 1 && end.sunForecast === 0 &&
      menu(p)?.callback === 'Hud_UpdateEquipmentPrompt';
  },
};
