// A compact statement index. Keep actual operand types, enclosing condition
// text and exact integer tokens separately, never recover them with regexes.
"use strict";
const {parse} = require("./source");
const {decode} = require("./decode");
const {compile} = require("./encode");
const {check} = require("./model");
const {Symbols} = require("./symbols");

function calls(id, source, symbols, references = false) {
  const marks = [], spans = [], locations = new WeakMap(), out = [];
  if (references) marks.leaves = new WeakMap();
  marks.operands = new WeakMap();
  marks.keyLiterals = new WeakMap();
  marks.refLiterals = new WeakMap();
  const proc = parse(source, symbols, marks);
  check(proc.id === (id || null), "unexpected declaration");
  const bytes = compile(proc);
  decode(bytes, proc.id, proc.locals, spans);
  check(marks.length === spans.length, "unpaired room statements");
  marks.forEach(({stmt,pos},i) => {
    const ref = spans[i];
    check(ref.stmt.kind === stmt.kind && ref.stmt.id === stmt.id, "statement order changed");
    locations.set(stmt, {offset:ref.offset, size:ref.size, pos});
  });
  function text(x) {
    const span = marks.operands.get(x);
    return source.slice(span.start, span.end);
  }
  function value(x) {
    const t = marks.literals?.get(x);
    if (t) return ["number",x.value,t.start,t.end];
    const k = marks.keyLiterals.get(x);
    if (k) return ["key",x.value,k.start,k.end];
    const ref = marks.refLiterals.get(x);
    if (ref) return ["ref",x.value,ref.start,ref.end];
    if (["number","key","text","ref","arg"].includes(x.kind)) return [x.kind,x.value];
    return [x.kind,null];
  }
  function walk(block, guards, deferred) {
    for (const stmt of block.body) {
      const registry = stmt.name === "command" && stmt.args[0]?.value;
      const native = stmt.name === "trap" ? "trigger" : registry === 0x30ad ? "terrain"
                   : registry === 0x7a27 ? "background" : null;
      if (stmt.kind === "call" || native) {
        const {offset,size,pos} = locations.get(stmt);
        const line = source.slice(0,pos).split("\n").length;
        const info = {target:stmt.id || 0, offset, size, line, guards, deferred, args:stmt.args.map(value)};
        if (native) {
          info.native = native;
          const options = {trigger:"mp", terrain:"phtrz", background:"dc"}[native];
          if (native !== "trigger") info.args = [];
          for (const l of options) {
            const arg = stmt.options.find(o => o.letter === l)?.args[0];
            info.args.push(arg ? value(arg) : ["default",null]);
          }
        }
        out.push(info);
      }
      if (stmt.name === "if" || stmt.name === "switch") {
        const before = guards.slice(), test = text(stmt.args[0]);
        const negate = term => "!(" + term + ")";
        if (stmt.name === "if") {
          walk(stmt.args[1], [...before,test], deferred);
          before.push(negate(test));
        }
        for (const option of stmt.options) {
          if (option.args.length === 1) {
            walk(option.args[0], before.slice(), deferred);
          } else {
            const cond = text(option.args[0]);
            const term = stmt.name === "switch" ? "(" + test + ") == (" + cond + ")" : cond;
            walk(option.args[1], [...before,term], deferred);
            before.push(negate(term));
          }
        }
      } else {
        // A callback executes with a fresh frame. Keep its location and
        // guards without pretending its argN belongs to this procedure.
        for (const option of stmt.options || []) for (const x of option.args)
          if (x.kind === "block") walk(x, guards, true);
      }
    }
  }
  walk(proc.block, [], false);
  const [first, second] = proc.block.body;
  const room = first?.kind === "call" && first.id === 861 && second?.kind === "call" && second.id === 864;
  const row = {size:bytes.length, calls:out, links:linksOf(proc), room};
  if (references) row.references = require("./usage").references(source, marks, locations, symbols, proc.block, id);
  return row;
}

function linksOf(proc, mentions) {
  // References count toward possible owners, but are never followed as
  // placement statements. A stored callback is not a call at load time.
  const links = new Set();
  function add(pid) {
    links.add(pid);
    if (mentions) mentions[pid] = (mentions[pid] || 0) + 1;
  }
  function refs(x) {
    if (!x || typeof x !== "object") return;
    if (x.kind === "ref") add(x.value);
    if (x.kind === "call") add(x.id);
    if (["call","load"].includes(x.name) && x.args[0]?.kind === "number") add(x.args[0].value);
    for (const child of Object.values(x)) refs(child);
  }
  refs(proc.block);
  return [...links];
}

// First pass before decompilation. Attribute stage identities and roles
// from real call operands. Defer printing until these names are bound.
function scan({id, code, locals}) {
  const bytes = Buffer.from(code, "base64"), spans = [];
  const proc = decode(bytes, id || null, locals, spans);
  const calls = [];
  for (const {stmt, offset} of spans) {
    if (stmt.kind !== "call") continue;
    const args = stmt.args.map(x => [x.kind, ["ref","number","key"].includes(x.kind) ? x.value : null]);
    calls.push({target:stmt.id, args, offset});
  }
  calls.sort((a,b) => a.offset - b.offset);
  const [first, second] = proc.block.body;
  const room = first?.kind === "call" && first.id === 861 && second?.kind === "call" && second.id === 864;
  const mentions = {};
  return {calls, room, links:linksOf(proc, mentions), mentions};
}

function index({units,symbols}) {
  const names = new Symbols(symbols), rows = {};
  for (const unit of units) {
    const {id, source} = unit;
    try { rows[id] = unit.code ? scan(unit) : calls(id,source,names,unit.references); }
    catch (err) { throw new Error("proc " + id + " " + err.message); }
  }
  return rows;
}

if (require.main === module) {
  try {
    const data = JSON.parse(require("node:fs").readFileSync(0,"utf8"));
    process.stdout.write(JSON.stringify(index(data)));
  } catch (err) {
    process.stderr.write(err.message + "\n");
    process.exitCode = 1;
  }
}
module.exports = {calls,index};
