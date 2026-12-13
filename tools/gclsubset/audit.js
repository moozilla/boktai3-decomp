// No file output. Diagnostics and evidence are aggregate counts only.
"use strict";
const {check} = require("./model");
const {decode} = require("./decode");
const {parse, print} = require("./source");
const {compile} = require("./encode");
const {readBank, link} = require("./bank");

function inventory(root, tally, targets) {
  const add = (k, n = 1) => tally[k] = (tally[k] || 0) + n;
  function walk(x) {
    if (!x || typeof x !== "object") return;
    if (Array.isArray(x)) {
      x.forEach(walk);
      return;
    }
    if (x.kind) add(x.kind);
    if (x.kind === "block") add("statements", x.body.length);
    if (x.kind === "native") {
      add("native." + x.name);
      add("options", x.options.length);
    }
    if (x.kind === "call") targets.add(x.id);
    if (x.kind === "ref") targets.add(x.value);
    if (x.kind === "call" && x.id === 1) add("callsToOne");
    if (x.kind === "variable" && x.index) add("indexed");
    if (x.kind === "operation" && x.op === "=") add("assignments");
    for (const k in x) walk(x[k]);
  }
  walk(root);
}
function audit(bank) {
  const {order, body, slots} = bank;
  const targets = new Set();
  const units = [], counts = {}, excluded = new Map();
  let matched = 0, bytes = 0, leading = 0, descents = 0;
  for (const [i, r] of order.entries()) {
    if (i && r.id < order[i-1].id) descents++;
    const input = body.subarray(r.start, r.end);
    try {
      const source = print(decode(input, r.id, r.locals));
      // Compiler only gets a string. Offsets, encodings and source spans
      // do not cross this boundary.
      const proc = parse(source);
      const output = compile(proc);
      check(proc.id === r.id && proc.locals === r.locals, "changed declaration");
      check(input.equals(output), "changed procedure bytes");
      inventory(proc.block, counts, targets);
      units.push({id:proc.id, locals:proc.locals, bytes:output});
      if (r.id === 1) leading = output.length;
      else {
        matched++;
        bytes += output.length;
      }
    } catch (err) {
      const reason = err.message.replace(/^\d+:\d+ /,"");
      excluded.set(reason, 1 + (excluded.get(reason) || 0));
    }
  }
  const report = {
    // Legacy matched and bytes cover nonzero entries only. The named project
    // applies a separate stricter metric and counts ID 1 as a procedure.
    slots, descents, nonzero:order.length - 1, matched, bytes, leading,
    procedures:units.length, aliases:slots-order.length, procedureBytes:bytes+leading,
    candidates:order.length, rejected:order.length-units.length,
    excludedBytes:body.length-bytes-leading, reasons:Object.fromEntries(excluded), counts,
    linked:false
  };
  if (report.rejected) return report;
  const main = parse(print(decode(bank.main, null, 0)));
  check(main.id === null, "missing main declaration");
  const rebuilt = link(slots, units, compile(main));
  for (const name of ["directory","size","body","mainSize","main"]) {
    check(bank[name].equals(rebuilt[name]), "linked " + name + " mismatch");
    report[name + "Bytes"] = rebuilt[name].length;
  }
  report.mainCounts = {};
  inventory(main.block, report.mainCounts, targets);
  const defined = new Set(units.map(u => u.id));
  report.distinctTargets = targets.size;
  report.unresolvedTargets = Array.from(targets).filter(id => !defined.has(id)).length;
  report.linked = true;
  return report;
}

if (require.main === module) {
  if (process.argv.length !== 3) throw new Error("usage: node audit.js baserom.gba");
  const report = audit(readBank(process.argv[2]));
  console.log(JSON.stringify(report,null,2));
  if (!report.linked) process.exitCode = 1;
}
module.exports = {audit};
