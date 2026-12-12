// A callback runs under its own ScriptUtilityArguments, so arg1 may be an
// actor ID, a captured value or the first item in one RepeatBlock row.
// Resolve names after parsing every option, including arguments after -e.
"use strict";
const {check} = require("./model");

function frames(proc, symbols, pending) {
  const bindings = new WeakMap();
  const outer = symbols.frame(proc.id, "arg") || {};
  const locals = symbols.frame(proc.id, "local") || {};

  function nameOf(x) {
    if (x.kind === "arg") return bindings.get(x)?.name;
    if (x.kind === "local") return locals[x.value];
    if (x.kind === "variable" && !x.index) return symbols.field(x, proc.id);
  }

  function namesFor(stmt) {
    const key = stmt.args[0]?.value;
    const values = letter => stmt.options.find(o => o.letter === letter)?.args || [];
    const slots = {};
    const taken = new Set();
    function add(slot, name) {
      if (name && !taken.has(name)) {
        slots[slot] = name;
        taken.add(name);
      }
    }
    if (stmt.name === "trap") {
      // Trap_DispatchEvent (0821E040), after Trap_CreateFromScript copies
      // up to four words and four names, each narrowed to 16 bits.
      ["actor", "box", "event", "contact_x", "contact_y", "contact_z"]
        .forEach((name,i) => add(i+1,name));
      values("w").slice(0,4).forEach((x,i) => add(7+i,nameOf(x)));
      values("s").slice(0,4).forEach((x,i) => add(11+i,nameOf(x)));
    } else if (stmt.name === "chara" && [0x430d,0x8b1e,0x8fcc].includes(key)) {
      // Script_CreateDeferredTaskFromScript, DelayedScript_Update and
      // KeyTrigger_Init all use the task's copies, not the enclosing frame.
      values("a").slice(0,8).forEach((x,i) => add(i+1,nameOf(x)));
    } else if (stmt.name === "command" && key === 0x7636) {
      // ScriptUtility_CallRepeatedFromScript reads one group per iteration.
      const width = values("a")[0], data = values("d");
      if (width?.kind === "number" && width.value > 0 && width.value <= data.length &&
          data.length % width.value === 0) {
        const count = data.length / width.value;
        for (let i=0; i<width.value; i++) {
          const column = Array.from({length:count}, (_,j) => data[j*width.value+i]);
          if (count > 1 && column.every((x,j) => x.kind === "number" && x.value === j))
            add(i+1, "index");
          else {
            const name = nameOf(column[0]);
            if (name && column.every(x => nameOf(x) === name)) add(i+1, name);
          }
        }
      }
    }
    return slots;
  }

  function walk(x, labels) {
    if (!x || typeof x !== "object") return;
    if (x.kind === "arg") {
      const prefix = labels === outer ? "arg" : "callback";
      const spelling = pending?.get(x);
      if (spelling) {
        const slot = Object.keys(labels).find(n => labels[n] === spelling.name);
        if (!slot || spelling.prefix !== prefix) {
          const error = new Error("unknown " + spelling.prefix + " name '" + spelling.name + "'");
          error.pos = spelling.pos;
          throw error;
        }
        x.value = Number(slot);
      }
      if (x.value && labels[x.value]) bindings.set(x, {prefix, name:labels[x.value]});
    } else if (x.kind === "local") {
      check(labels === outer, "callback cannot capture an outer local");
      if (locals[x.value]) bindings.set(x, {prefix:"local", name:locals[x.value]});
    } else if (x.kind === "native" && !["if","switch"].includes(x.name)) {
      // Establish all captured operand names before visiting deferred blocks.
      walk(x.args, labels);
      const blocks = [];
      for (const option of x.options) for (const value of option.args) {
        if (value.kind === "block") blocks.push(value);
        else walk(value, labels);
      }
      if (blocks.length) {
        const inner = namesFor(x);
        for (const block of blocks) walk(block, inner);
      }
    } else {
      for (const child of Object.values(x)) walk(child, labels);
    }
  }
  walk(proc.block, outer);
  return bindings;
}
module.exports = {frames};
