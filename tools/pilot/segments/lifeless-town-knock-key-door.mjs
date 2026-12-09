import { waitForField } from '../tactics/white-forest-merchant.mjs';

// Bank 0012 (story 49, scene 3154, Trinity Puzzle) on the unchanged battery. The room's
// sliding doors controller (6D69, resource 0x85E6) holds one key door (proc 1185: type 2,
// id 11, interaction script 1186) at box CD23, (1664,512), cell 30, with cellA 18 (the cell
// north of it). Back to a wall (walking diagonally into it: sequence 4,
// Player_UpdateObjectPush) and A knocks (phase 2): the knock sound (0xEB or 0xEC, music slot
// 20), and SlidingDoors_HasTypeTwoResource asks whether the knocked cell is a key door's
// cellA; if so the locked-door sound 0x184 (slot 25) plays too. The door's own A script
// (1186) does nothing in sequence 4 (PlayerCue_IsStateFour), so the knock is all that runs.
// 1. Knock on the wall west of the door (up+left): only the knock sound.
// 2. Knock on the door (up+right from (1600,640): back to cell 18): the knock and 0x184.
// Reviewed: observer knock-sound-v1 (gMusicSlotSongs slots 20 and 25).
const OBSERVER = 'knock-sound-v1';
const SONGS = 0x03005470;

export default {
  id: 'lifeless-town-knock-key-door',
  title: 'Lifeless Town - knock on the wall, then on the locked key door',
  save: 'build/saves/0012.sav',
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    if (!(yield* waitForField(p, 80)) || p.scene !== 3154) return false;
    p.beginSegment();
    const g = p.lib.session.g;
    const player = () => g.$.gPlayers[0];
    const fields = () => ({ observer: OBSERVER, scene: p.scene, song20: g.u16(SONGS + 40), song25: g.u16(SONGS + 50) });
    function* sample(keys = 0) {
      const f = fields();
      const tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.hold(keys, 1);
      p.review('observer', f);
      return f;
    }
    function* knock(dir) {
      yield* p.walkTo(1600, 640, { frames: 400 });
      yield* p.hold(dir, 60);
      if (player().tetherMode !== 4) return false;
      yield* p.hold(dir + '+a', 2);
      for (let i = 0; i < 20 && player().tetherPhase !== 1; i++) yield* p.hold(dir, 1);
      yield* p.hold(dir, 10);
      return player().tetherMode === 4;
    }
    yield* sample();
    p.caption('Back to the wall and knock');
    if (!(yield* knock('up+left'))) return false;
    const wall = yield* sample('up+left');
    if (wall.song25 === 0x184) return false;
    yield* p.wait(20);
    p.caption('Knock on the locked key door');
    if (!(yield* knock('up+right'))) return false;
    const door = yield* sample('up+right');
    return door.song25 === 0x184;
  },
};
