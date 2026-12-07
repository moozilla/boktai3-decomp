import { actionRow, close, gridSlot, openPage, press } from './pause-menu.mjs';

// The White Forest merchant room (scene 4142) from bank 0032 (4217, story 110):
// 4217 CD22 -> 4192 CD22 -> 4158 CD22 -> 4136 CD26 -> 4142. In 4136 a QuestBarrier
// (proc_1091 at (512,1536), callback procedure 4140 sets r708[0x149.6]) closes CD26; only
// an explosion breaks it, and the bank owns the Bomber frame (gun frame 9, action 10).
//
// Who stands in 4142 (procedure 1792, the room's call to it with (1280,1024)): on entry by
// a door other than the last one, procedure 1783 reads SunClock's light phase. Lit phases
// 1-3 (daytime) give r708[0x178] = 14 and GariGari-kun's stall (scene 1811 creates
// Shop_CreateGariGariKunStall); unlit phases give 23 and the traveling merchant
// (Shop_CreateTravelingMerchant). Not random: the cartridge clock decides.

const g = p => p.lib.session.g;
export const stall = p => g(p).u8(g(p).u32(0x02000708) + 0x178);

export function bag(p) {
  const gs = g(p).u32(g(p).types.globals.gGameState.addr);
  const out = { scene: p.scene };
  for (let i = 0; i < 8; i++) out[`slots${2 * i}${2 * i + 1}`] = g(p).u32(gs + 0xa0 + 4 * i);
  return out;
}

export function* waitForField(p, steps) {
  for (let i = 0; i < steps; i++) {
    const room = p.observe();
    if (room.player?.x && !(room.player.flags & 0x40000) && !room.dialogue.open) return true;
    if (room.dialogue.open || !room.player?.x) yield* p.tap('a', 16);
    else yield* p.wait(16);
  }
  return false;
}

function* cross(p, door, scene) {
  yield* p.navigate(door, { frames: 1500, eventWait: 40, allowPush: true, allowBreak: true });
  yield* waitForField(p, 25);
  return p.scene === scene;
}

// From the field in 4217 to the merchant room; true in 4142 with the merchant present.
export function* toMerchantRoom(p) {
  const L = p.lib;
  for (const [door, scene] of [['CD22', 4192], ['CD22', 4158], ['CD22', 4136]])
    if (!(yield* cross(p, door, scene))) return false;
  p.caption('Bomber frame: break the barrier in front of CD26');
  yield* p.walkTo(1152, 1664, { frames: 400 });
  const frame = L.explosiveFrames()[0];
  if (frame === undefined || !(yield* L.equipFrame(frame)).done) return false;
  const gone = () => !L.questBarriers().length;
  for (let i = 0; i < 4 && !gone(); i++) {
    yield* p.face({ x: 640, z: 1664 });
    yield* p.hold('b', 2);
    yield* p.wait(110);
    if (i === 1 && !gone()) yield* p.walkTo(1000, 1664, { frames: 200 });
  }
  if (!gone()) return false;
  yield* waitForField(p, 40);
  yield* L.quickChange({ gun: false });
  if (!(yield* cross(p, 'CD26', 4142))) return false;
  yield* p.wait(30);
  return yield* p.until(() => L.people().length > 0, 120);
}

// Talk to whoever stands in 4142 and answer the first choice (Buy / GariGari).
export function* openShop(p) {
  const L = p.lib;
  const person = L.people()[0];
  yield* L.interact(person.x, person.z, { avoid: p.observe().doors.map(d => d.name) });
  for (let i = 0; i < 12 && !p.observe().dialogue.open; i++) yield* p.wait(10);
  for (let i = 0; i < 60 && ![4534, 4420].includes(p.observe().dialogue.id); i++) {
    yield* p.hold('a', 2);
    yield* p.wait(40);
  }
  if (![4534, 4420].includes(p.observe().dialogue.id)) return false;
  yield* p.hold('a', 2);
  return yield* p.until(() => L.shopState()?.callback === 'Shop_RunController', 300);
}

// Use the consumable in bag slot `slot` from the pause item page.
export function* useSlot(p, slot) {
  if (!(yield* openPage(p, 1))) return false;
  if (!(yield* actionRow(p, 0))) return false;
  if (!(yield* press(p, 'a', 1, 'SceneHud_UpdateActionSelection'))) return false;
  if (!(yield* gridSlot(p, slot))) return false;
  if (!(yield* press(p, 'a', 1, 'PauseMenu_OnItemUseConfirmationUpdate'))) return false;
  for (let i = 0; i < 4; i++) {
    yield* p.hold('a', 2);
    yield* p.wait(60);
  }
  yield* p.wait(90);
  return yield* close(p);
}
