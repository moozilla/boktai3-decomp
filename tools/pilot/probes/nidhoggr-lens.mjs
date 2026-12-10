// Probe (play27): which gun lens bank 0045 owns for the deck Nidhoggr's weakness (statRewardFlags
// 16 = Player_GetAttackAttributeFlags mode 4). Prints the weapon status, then tries LENS (default 4).
// node tools/pilot/probes/probe.mjs tools/pilot/probes/nidhoggr-lens.mjs
export default {
  id: 'probe-nidhoggr-lens',
  save: 'build/saves/0045.sav',
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(20);
    console.log('before', JSON.stringify(p.status().player?.weapon));
    const lens = Number(process.env.LENS ?? 4);
    const r = yield* p.equipLens(lens);
    console.log('equip', lens, JSON.stringify(r));
    yield* p.wait(10);
    console.log('after', JSON.stringify(p.status().player?.weapon), 'mode', (p.u16(p.u32(0x02000580) + 0) & 0));
    return true;
  },
};
