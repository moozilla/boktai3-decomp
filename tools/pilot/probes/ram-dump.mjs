// Probe (port only): replay a recorded recipe's keyRuns (RECIPE=name under tools/portcov/recipes)
// and write EWRAM and IWRAM at the polls listed in AT (comma-separated) to DUMP_DIR/POLL.bin.
// With the stub build (PROBE_WASM=build/port/game-stub/game.wasm, node --import
// ./tools/portcov/stub_preload.mjs, PORT_STUB=ADDR:1) two runs can be diffed word by word to
// find what a stubbed function leaves different (tools/pilot/probes/ram-diff.py).
import fs from 'node:fs';
import { stubbed, stubHits } from '../../portcov/stub_preload.mjs';
const movie = JSON.parse(fs.readFileSync(new URL(`../../portcov/recipes/${process.env.RECIPE}.json`, import.meta.url)));
const at = new Set((process.env.AT ?? '').split(',').filter(Boolean).map(Number));
const dir = process.env.DUMP_DIR;
export default {
  save: `build/saves/${movie.save.checkpoint}.sav`, rawBattery: true, time: movie.time,
  *play(p) {
    const region = parts => {
      const v = [];
      for (const [base, size] of parts)
        // p.read(_, 'u32[1024]') yields 256 words (1 KiB); step by what it returns. (Until play29 this
        // stepped 4 KiB, so each dump held one KiB in four and ram-diff.py's addresses were wrong.)
        for (let a = 0; a < size;) {
          const words = [...p.read(base + a, 'u32[1024]')];
          v.push(...words);
          a += words.length * 4;
        }
      return new Uint32Array(v);
    };
    const last = at.size ? Math.max(...at) : Number(process.env.UNTIL ?? Infinity);
    let poll = 0, scene = -1, lastTasks = null, lastHits = 0, hitPolls = 0;
    if (dir) fs.mkdirSync(dir, { recursive: true });
    // As tools/pilot/observed.mjs replayed(): a take's movie starts one frame before its first
    // input lands, so wait one frame for each input to land on its original frame (WAIT=0: the old
    // timing, one frame early).
    yield* p.wait(Number(process.env.WAIT ?? 1));
    for (const [mask, count] of movie.keyRuns) {
      for (let i = 0; i < count && poll <= last; i++, poll++) {
        if (p.scene !== scene) {
          scene = p.scene;
          console.log(JSON.stringify({ poll, tick: p.tick, frame: p.frame, scene, story: p.story }));
        }
        if (stubbed.length && stubHits() !== lastHits) {
          // PORT_STUB=ADDR:3 counts entries without stubbing: the polls where the function runs.
          if (hitPolls++ < Number(process.env.HIT_LINES ?? 20)) console.log('hits', poll, p.tick, stubHits());
          lastHits = stubHits();
        }
        if (process.env.TASKS) {
          const t = p.tasks().filter(x => x.update.includes(process.env.TASKS)).map(x => `${x.task}:${x.update}${x.dead ? '(dead)' : ''}`).join(' ');
          if (t !== lastTasks) { console.log('tasks', poll, p.tick, p.scene, t || '-'); lastTasks = t; }
        }
        if (at.has(poll)) {
          fs.writeFileSync(`${dir}/${poll}.bin`, Buffer.from(region([[0x02000000, 0x40000], [0x03000000, 0x8000]]).buffer));
          if (process.env.VIDEO) {
            // palette (1 KiB), VRAM (96 KiB), OAM (1 KiB) as VIDEO_POLL.bin
            const v = region([[0x05000000, 0x400], [0x06000000, 0x18000], [0x07000000, 0x400]]);
            fs.writeFileSync(`${dir}/video_${poll}.bin`, Buffer.from(v.buffer));
          }
          fs.writeFileSync(`${dir}/tasks_${poll}.json`, JSON.stringify(p.tasks()));
          console.log('dump', poll, p.tick, p.scene);
        }
        yield* p.hold(mask, 1);
      }
      if (poll > last) break;
    }
    return 'done';
  },
};
