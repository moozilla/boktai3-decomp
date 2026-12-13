// Review expressions without rewriting them. The same checks accept decoder
// marks (packet offsets) or parser marks (source offsets) for edited scripts.
"use strict";
const {readBank} = require("./bank");
const {decode} = require("./decode");
const {parse} = require("./source");

// Script_ReadTypedVariable sign-extends both t1 and t6. Script_DecodeOperand
// zero-extends a literal t6. A key and a key field need not compare equal.
const domains = {
  bit:[0, 1], byte:[0, 255], word:[-32768, 32767], key:[-32768, 32767],
  int:[-2147483648, 2147483647],
};
const reverse = {"==":"==", "!=":"!=", "<":">", ">":"<", "<=":">=", ">=":"<="};

function constantComparison(type, op, n) {
  const [lo, hi] = domains[type];
  if (op === "==" || op === "!=") {
    if (n < lo || n > hi) return op === "!=";
    return;
  }
  const test = x => ({"<":x < n, "<=":x <= n, ">":x > n, ">=":x >= n})[op];
  if (test(lo) === test(hi)) return test(lo);
}

function inspect(marks) {
  const findings = [];
  let comparisons = 0, logical = 0, assignments = 0;
  for (const {stmt, ...where} of marks) {
    function visit(x, standalone = false) {
      // All nested statements, including value blocks, have their own marks.
      if (!x || typeof x !== "object" || x.kind === "block") return;
      if (x.kind === "expr") return visit(x.tree, standalone);
      if (x.kind === "operation") {
        const {op, left, right} = x;
        const report = (kind, details) => findings.push({...where, kind, op, ...details});
        if (op === "=") {
          assignments++;
          if (!standalone) report("nested-assignment");
        } else if (op === "&&" || op === "||") {
          logical++;
          if ([left, right].some(node => ["<<", ">>"].includes(node.op))) report("logical-shift");
        } else if (reverse[op]) {
          comparisons++;
          if (standalone) report("discarded-comparison");
          const [field, literal] = left.kind === "variable" ? [left, right] : [right, left];
          if (field.kind === "variable" && ["key", "number"].includes(literal.kind)) {
            const type = field.type, value = literal.value;
            const result = constantComparison(type, field === left ? op : reverse[op], value);
            if (result !== undefined) report("constant-comparison", {type, value, result});
            if (literal.kind === "key" && type !== "key") report("key-vs-number", {type, value});
          }
        }
      }
      for (const child of Object.values(x)) visit(child);
    }
    visit(stmt, stmt.kind === "expr");
  }
  return {assignments, comparisons, logical, findings};
}

function review(source, symbols) {
  const marks = [];
  parse(source, symbols, marks);
  return inspect(marks);
}

function survey(bank) {
  const results = {declarations:0, assignments:0, comparisons:0, logical:0, findings:[]};
  function unit(bytes, id, locals) {
    const marks = [];
    decode(bytes, id, locals, marks);
    const report = inspect(marks);
    results.declarations++;
    for (const field of ["assignments", "comparisons", "logical"]) results[field] += report[field];
    for (const row of report.findings) results.findings.push({id:id ?? 0, ...row});
  }
  for (const r of bank.order) unit(bank.body.subarray(r.start, r.end), r.id, r.locals);
  unit(bank.main, null, 0);
  return results;
}

if (require.main === module) {
  if (process.argv.length !== 3) throw new Error("usage: node conditions.js baserom.gba");
  console.log(JSON.stringify(survey(readBank(process.argv[2])), null, 2));
}
module.exports = {review, survey};
