import {test} from "node:test";
import assert from "node:assert/strict";
import {existsSync} from "node:fs";
import {fileURLToPath} from "node:url";
import {readBank} from "./bank.js";
import {review, survey} from "./conditions.js";

test("nested blocks are reviewed once with the position of the relevant statement", () => {
  const source = `proc 10 {
    if (gs.bit[0, 1] = 1) {
      gs.word[2] == 1;
    }
    gs.int[4] = 2;
    if ((gs.int[4] && 1 << arg1) != 0) { @1(); }
  }`;
  const report = review(source);
  assert.equal(report.assignments, 2);
  assert.equal(report.comparisons, 2);
  assert.equal(report.logical, 1);
  const positions = Object.fromEntries(report.findings.map(f => [f.kind, f.pos]));
  assert.deepEqual(positions, {
    "nested-assignment":source.indexOf("if"),
    "discarded-comparison":source.indexOf("gs.word"),
    "logical-shift":source.lastIndexOf("if"),
  });
  const repaired = source.replace("] = 1", "] == 1").replace("2] == 1", "2] = 1").replace("&&", "&");
  assert.deepEqual(review(repaired).findings, []);
});

test("direct typed comparisons use the VM read ranges in either operand order", () => {
  const {findings} = review(`proc 5 {
    if (gs.byte[0] >= 255 || 0 <= gs.byte[1]) {}
    if (gs.word[2] < 32768 && gs.word[2] >= 32767) {}
    if (gs.bit[4, 6] != 2 || gs.bit[4, 0] == 0) {}
    if (gs.key[6] == key(0xffff) || gs.key[6] == key(0x7fff)) {}
    if (key(100) < gs.word[2]) {}
    if (gs.byte[0] + 1 > 255 || gs.int[8] > 255) {}
  }`);
  assert.deepEqual(findings.map(x => [x.kind, x.type, x.result]), [
    ["constant-comparison", "byte", true],
    ["constant-comparison", "word", true],
    ["constant-comparison", "bit", true],
    ["constant-comparison", "key", false],
    ["key-vs-number", "word", undefined],
  ]);
});

const rom = fileURLToPath(new URL("../../baserom.gba", import.meta.url));
test("stock procedure and main condition inventory", {skip:!existsSync(rom)}, () => {
  const {findings, ...counts} = survey(readBank(rom));
  assert.deepEqual(counts, {declarations:5617, assignments:6753, comparisons:4109, logical:875});
  const ids = kind => findings.filter(f => f.kind === kind).map(f => f.id).sort((a,b) => a-b);
  assert.deepEqual(ids("nested-assignment"), [1074]);
  assert.deepEqual(ids("logical-shift"), [2019]);
  assert.deepEqual(ids("discarded-comparison"), [1126, 2991, 3120, 3120]);
  assert.deepEqual(ids("constant-comparison"), [979, 1139, 2124, 2305, 2524]);
  assert.deepEqual(ids("key-vs-number"), [3004, 3120, 3121, 3122]);
});
