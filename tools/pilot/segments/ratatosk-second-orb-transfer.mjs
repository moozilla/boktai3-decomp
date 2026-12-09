import opening from './ratatosk-sun-orb.mjs';

// Bank 0065 (story 169, Ratatosk) on the unchanged battery, through the sun-orb take (Ratatosk at
// 1,208 HP, health phase 2, Django at full life). Then no more strikes: uninterrupted,
// Ratatosk summons his own orb (Ratatosk_UpdateSunOrbSummon: selectedPoint = slot 0) and
// then, in the same placement (Ratatosk_UpdateSunOrbPlacement with the orb manager busy),
// raises a second orb at the orb point nearest Django: selectedTarget = slot 1. While that
// orb's slot state is 31 to 239 and Django is within 0x3fff (squared) of it,
// Ratatosk_UpdateSunOrbPlayerTransfer compares the nearest orb with
// Ratatosk_GetSelectedTargetIndex() (1) and starts the transfer: Django is lifted into the
// orb (transferDelay 90, Player_ResetPositionState) and set down again
// (Player_ResetModePosition) when the delay runs out.
// Reviewed: observer ratatosk-orb-transfer-v1 (Ratatosk's selectedPoint, selectedTarget,
// transferDelay, interruptLock and transferArmed; scene actor slot 4) before the placement,
// with the second orb up, during the transfer and after it.
const OBSERVER = 'ratatosk-orb-transfer-v1';
const SLOT4 = 0x020000c8;
const SLOTS = 0x020005ec;

export default {
  id: 'ratatosk-second-orb-transfer',
  title: 'Ratatosk - walk into the second sun orb',
  save: opening.save,
  rawBattery: true,
  witnesses: opening.witnesses,
  *play(p) {
    if (!(yield* opening.play(p, { continuous: true }))) return false;
    const g = p.lib.session.g;
    const rat = () => { const a = p.u32(SLOT4); return a ? g.at(a, 'struct Ratatosk') : null; };
    const slotState = i => { const c = p.u32(SLOTS); return c ? p.u32(c + 0x38 + i * 0x3ac) | 0 : -1; };
    const fields = () => {
      const r = rat();
      return { observer: OBSERVER, scene: p.scene, selectedPoint: r?.selectedPoint ?? 0,
        selectedTarget: r?.selectedTarget ?? 0, transferDelay: r?.transferDelay ?? 0,
        interruptLock: r?.interruptLock ?? 0, transferArmed: r?.transferArmed ?? 0 };
    };
    function* sample() {
      const f = fields();
      const tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.hold(0, 1);
      p.review('observer', f);
      return f;
    }
    yield* sample();
    p.caption('Hold back: Ratatosk raises his own orb, then a second one beside Django');
    if (!(yield* p.until(() => rat()?.selectedTarget === 1 && slotState(1) > 30, 700))) return false;
    yield* sample();
    const orb = g.at(p.u32(SLOTS), 'struct OrbitEffectManager').slots[1].sprite.position;
    p.caption('Walk into the second orb');
    yield* p.walkTo(orb.x, orb.z, { frames: 120, tolerance: 16, stop: () => rat()?.transferDelay > 0 });
    if (!(yield* p.until(() => rat()?.transferDelay > 0, 60))) return false;
    yield* sample();
    if (!(yield* p.until(() => rat()?.transferDelay === 0, 120))) return false;
    yield* p.wait(20);
    const last = yield* sample();
    return last.selectedTarget === 1 && last.interruptLock > 0;
  },
};
