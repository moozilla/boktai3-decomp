import { decode, encode, keyForCode, route } from '../tactics/password.mjs';

// Bank 0086 on the unchanged battery: New Game, "Enter password?" Yes, then type a valid
// password and confirm it (PasswordMenu state 1: Password_DecodeEntry). The password is
// built here from the format in tactics/password.mjs: version 1, key 0, every record field
// zero except the five name bytes (glyph codes from text 9514). The accepted path runs
// Password_EncodeSymbols to the end, NameEntry_DecodeAndValidate,
// EncodedRecord_DecodeAlternateFields, Password_ValidateNameGlyphs and
// Password_ApplyDecoded, which writes the name and GameState values08[0..3]
// (password-rejected-new-game stops at the first unknown glyph). The game then says the
// data of "Zoku Bokura no Taiyou" (Boktai 2) was carried over, and the new game continues
// through the intro to the first field (scene 6554).
// Reviewed: observer password-entry-v1 (GameState values08 and the first name bytes):
// before the menu, after the accepted password, and in the first field.
const NAME = [0x01, 0x02, 0x03, 0x00, 0x00];
const KEY = 0;

const g = p => p.lib.session.g;
const menuTask = p => p.tasks().find(t => t.update === 'PasswordMenu_Update' && !t.dead);
function entry(p) {
  const s = g(p);
  const gs = s.u32(s.types.globals.gGameState.addr);
  const word = off => s.u32(gs + off);
  return { scene: p.scene, values08a: word(0x08), values08b: word(0x0c), name0: word(0x780) };
}
function menu(p) {
  const t = menuTask(p);
  if (!t) return null;
  const m = g(p).at(Number(t.task), 'struct PasswordMenu');
  return { selection: m.selection, position: m.position, state: m.state };
}

function* press(p, key) {
  yield* p.hold(key, 2);
  yield* p.wait(4);
}

export default {
  id: 'password-accepted-new-game',
  title: 'Title - New Game with a valid password',
  save: 'build/saves/0086.sav',
  rawBattery: true,
  *play(p) {
    const codes = encode({ name: NAME }, KEY);
    const check = decode(codes);
    if (check.error || check.version !== 1 || check.name.join() !== NAME.join()) throw new Error('encoder');
    p.caption(`Password codes ${codes.join(' ')}`);
    // Same title inputs as password-rejected-new-game up to the password menu.
    yield* p.wait(949);
    p.review('observer', { observer: 'password-entry-v1', ...entry(p) });
    for (const [k, rest] of [['a', 144], ['start', 144], ['a', 144], ['down', 30], ['a', 144], ['left', 20], ['a', 4]]) {
      yield* p.hold(k, k === 'left' || (k === 'a' && rest === 4) ? 4 : 6);
      yield* p.wait(rest);
    }
    if (!(yield* p.until(() => menu(p)?.state === 0, 600))) return false;
    yield* p.wait(30);
    p.caption('Password menu');
    for (let i = 0; i < 24 && menu(p).position > 0; i++) yield* press(p, 'l');
    if (menu(p).position !== 0) return false;
    for (let i = 0; i < 24; i++) {
      const want = keyForCode(codes[i]);
      for (const dir of route(menu(p).selection, want)) yield* press(p, dir);
      if (menu(p).selection !== want) throw new Error(`symbol ${i}: selection ${menu(p).selection}, wanted ${want}`);
      yield* press(p, 'a');
    }
    // After the 24th symbol the cursor jumps to the confirm button (0x41); A decodes.
    if (menu(p).selection !== 0x41) throw new Error(`after entry: selection ${menu(p).selection}`);
    yield* p.wait(20);
    yield* press(p, 'a');
    if (!(yield* p.until(() => !menuTask(p), 600))) return false;
    yield* p.wait(120);
    const accepted = entry(p);
    p.caption(`Accepted: ${JSON.stringify(accepted)}`);
    if ((accepted.values08a & 0xffff) !== 1 || (accepted.name0 & 0xffff) !== 0x0180) return false;
    p.review('observer', { observer: 'password-entry-v1', ...accepted });
    // The new game goes on to the field with the password's name; close there.
    for (let i = 0; i < 120 && !p.position?.x; i++) {
      yield* press(p, 'a');
      yield* p.wait(60);
    }
    if (!p.position) return false;
    p.beginSegment();
    yield* p.wait(60);
    const after = entry(p);
    p.review('observer', { observer: 'password-entry-v1', ...after });
    return after.name0 === accepted.name0 && after.values08a === accepted.values08a;
  },
};
