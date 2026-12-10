// Probe (play20): bank 0060 (Dark Castle after the Cloud Armor, 5524, story 165). 5524 CD22 to
// 5378, CD22 to 5070 (the elevator hall). Procedure 5063 puts five floor buttons (procedure 5065,
// InteractionPrompt) at x 1792, z 2560/2304/2048/1792/1536 for floors 0/6/12/18/24, enabled
// from story 1/157/162/164/166; r708[0x17b] is the elevator's floor. On floor 24 (story < 167)
// 5070's CD23 leads to 5056 entrance 58, where cutscene 93 (Trinity: "Huh? Where am I?", sets
// story 167) sends warp circle 0x1acf a kind-6 scene message: WarpCircle_LowerLift and on.
// Prints scene, story, floor and the circle's update callback whenever one changes.
// node tools/pilot/probes/probe.mjs tools/pilot/probes/dark-castle-elevator.mjs
// Env: FLOOR button index (default 4: floor 24), FRAMES after the door (default 4000).
export default {
  id: 'probe-dark-castle-elevator',
  save: `build/saves/${process.env.BANK ?? '0060'}.sav`,
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    p.beginSegment();
    const g = p.lib.session.g;
    const floor = () => { const r = p.u32(0x02000708); return r ? p.u16(r + 0x17b - 1) >> 8 | (p.u16(r + 0x17b + 1) & 0xff) << 8 : -1; };
    let seen = '';
    const show = tag => {
      const c = p.$.gWarpCircle;
      const s = `${p.scene} ${p.story} ${c && c.update ? g.name(c.update) : '-'}`;
      if (s !== seen || tag) { console.log('t', p.tick, tag ?? '', s, 'floor', floor(), JSON.stringify(p.position), p.observe().dialogue.open ? 'dlg' : ''); seen = s; }
    };
    p.onSample = () => show();
    show('start');
    const settle = function* (n = 600) {
      for (let i = 0; i < n && (!p.position || p.observe().dialogue.open); i++) {
        if (p.observe().dialogue.open) yield* p.tap('a', 4); else yield* p.wait(1);
      }
      yield* p.wait(20);
    };
    yield* settle();
    for (const [door, to] of (process.env.ROUTE ?? 'CD23:5378,CD22:5070').split(',').map(s => s.split(':')).map(([d, s]) => [d, Number(s)])) {
      const from = p.scene;
      for (let n = 0; n < 3 && p.scene === from; n++) yield* p.navigate(door, { frames: 1500, eventWait: 40 });
      yield* p.until(() => p.scene === to, 300);
      yield* settle();
      show('room');
    }
    const z = [2560, 2304, 2048, 1792, 1536][Number(process.env.FLOOR ?? 4)];
    yield* p.navigate([Number(process.env.BX ?? 1920), z], { frames: 900, eventWait: 40 });
    show('button');
    for (let k = 0; k < 4; k++) {
      yield* p.tap('a', 20);
      show('a');
    }
    for (let i = 0; i < 900; i += 4) { if (p.observe().dialogue.open) yield* p.tap('a', 4); else yield* p.wait(4); }
    show('ride');
    for (let n = 0; n < 3 && p.scene === 5070; n++) yield* p.navigate('CD23', { frames: 1500, eventWait: 40 });
    for (let i = 0; i < Number(process.env.FRAMES ?? 4000); i += 4) {
      if (p.observe().dialogue.open) yield* p.tap('a', 4); else yield* p.wait(4);
    }
    show('end');
    return true;
  },
};
