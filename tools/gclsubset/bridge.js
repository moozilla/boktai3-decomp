// Compile a JSON request on stdin. Python owns the ROM, paths and placement.
// For recovery, only the decoder sees the original bytes. The linker always
// gets freshly compiled declarations in the order supplied by the caller.
// An unchanged declaration's bytes may come from build/gcl/compiled/, keyed by
// its source, the bindings and every compiler file, so a hit equals a compile.
"use strict";
const crypto = require("node:crypto");
const fs = require("node:fs");
const path = require("node:path");
const {check} = require("./model");
const {decode} = require("./decode");
const {parse, print} = require("./source");
const {compile} = require("./encode");
const {link} = require("./bank");
const {Symbols, storage} = require("./symbols");
const {placePlayer, placementMap} = require("./placement");

// SceneMessages_ScriptStart binds script instance IDs (not always procedure
// IDs) to actual GCL callbacks. Preserve dynamic values as unknown.
function directorStart(x) {
  function literal(value) {
    return ["key", "number", "ref"].includes(value?.kind) ? value.value : null;
  }
  const args = letter => x.options.find(o => o.letter === letter)?.args.map(literal) || [];
  const scene = args("d")[0] ?? null, step = args("c")[0] ?? null, finish = args("e")[0] ?? null;
  const ids = args("p"), scripts = args("P");
  check(args("d").length === 1 && args("c").length === 1, "cutscene requires scene and step");
  check(scene === null || (scene >= 0 && scene < 240), "cutscene outside 0..239");
  check(step === null || (step >= 0 && step <= 32767), "invalid cutscene step");
  check(ids.length <= 16 && ids.length === scripts.length, "expected up to 16 paired scene bindings");
  const operand = x.options.find(o => o.letter === "c")?.args[0];
  const stepField = operand?.kind === "variable" ? storage(operand) : null;
  return {scene, step, stepField, finish, ids, scripts};
}

// Ten choice callbacks select both the director step and the next dialogue
// case. Recognize the actual assignments, independently of source labels.
function choiceBranches(block) {
  const [branch, resume] = block.body;
  if (branch?.name !== "switch" || resume?.kind !== "call") return [];
  const arg = branch.args[0]?.tree;
  if (arg?.kind !== "arg" || arg.value !== 1) return [];
  const out = [];
  for (const {letter, args} of branch.options) {
    if (letter !== "c" || args[0].kind !== "number") return [];
    const values = {};
    for (const stmt of args[1].body) {
      const x = stmt.tree;
      if (x?.op === "=" && x.left.kind === "variable" && x.right.kind === "number")
        values[storage(x.left)] = x.right.value;
    }
    const step = values["r700:0x2b0:t1"], counter = values["r700:0x2af:t2"];
    if (step === undefined || counter === undefined) return [];
    out.push({choice:args[0].value, step, dialogueCase:counter+1, resume:resume.id});
  }
  return out;
}

// Script_ReadReference copies a four-byte variable descriptor at the current
// PC. A local, call argument or expression here instead consumes bytes of the
// next operand and may overwrite unrelated state. Each pair is [first output,
// output count] in the positional arguments, excluding the registry key.
const WRITES = new Map([
  [0xbec2, [1, 3]], // SceneBody_ReadPositionFromScript
  [0x3db8, [2, 3]], // Path_GetPointFromScript
  [0xda5a, [1, 9]], // Terrain_ExportBoxBoundsFromScript
  [0x0cd4, [2, 1]], [0x4b41, [2, 1]], [0xa39f, [2, 1]], // height, cell word, floor kind
  [0x39c6, [0, 1]], [0x7935, [0, 1]], // ScriptUtility pause latch and value list
  [0x4ccd, [0, 3]], [0x81c4, [0, 1]], // SaveData play time and play frames
  [0xb55a, [0, 6]], [0x1c3e, [0, 1]], [0xfbc1, [6, 1]], // date/time, weekday, difference
  [0x2f01, [0, 1]], [0x3c47, [0, 4]], [0x5365, [0, 4]], // light phase, sunrise, sunset
  [0x1022, [0, 1]], [0x1e6e, [0, 1]], // LinkPanel value, GameFlag test
  [0x1722, [0, 5]], [0x8400, [0, 6]], // PileDriver status, full status
  [0x78ee, [0, 1]], [0xa301, [0, 4]], // StrikeTrap count, TetherActor transform
  [0xab41, [1, 3]], // Script_TeleportToCell
]);

function checkOutputs(x) {
  const key = x.args[0].value;
  function variables(args, start, count, option="") {
    for (let i = start; i < start + count; i++) {
      check(args[i]?.kind === "variable",
        "native " + key.toString(16).toUpperCase().padStart(4,"0") + option + " argument " +
        (i+1) + " writes through a storage reference. Use a field such as $point_x");
    }
  }
  const outputs = WRITES.get(key);
  if (outputs && !(key === 0xda5a && x.args.length === 1))
    variables(x.args.slice(1), ...outputs);
  if (key === 0xeaaf) { // SlidingDoors_ScriptReadPosition
    for (const opt of x.options)
      if (opt.letter === "p") variables(opt.args, 0, 3, " -position");
  }
  // Trigger_MoveDropsByItemFromScript uses uninitialized coordinates when
  // this option is omitted. Every matching movable item receives them.
  if (key === 0xfd86)
    check(x.options.find(o => o.letter === "p")?.args.length >= 3,
          "Drop_Move needs all three coordinates in -position(x, y, z)");
}

function facts(proc, symbols) {
  const slots = symbols.resolve(proc);
  const blockers = new Set(), targets = new Set(), fields = new Set(), keys = new Set(), texts = new Set();
  const id = proc.id ?? 0, starts = [];
  function named(pid) {
    if (!symbols.procs[pid]?.verified) blockers.add("procedure:" + pid);
  }
  function registry(x) {
    if (x?.kind !== "key") {
      blockers.add("dynamic:registry");
      return;
    }
    keys.add(x.value);
    if (!symbols.registry[x.value]?.verified)
      blockers.add("registry:" + x.value.toString(16).toUpperCase().padStart(4,"0"));
  }
  function walk(x) {
    if (!x || typeof x !== "object") return;
    if (x.kind === "call" || x.kind === "ref") {
      const target = x.kind === "call" ? x.id : x.value;
      targets.add(target);
      named(target);
    } else if (x.kind === "native") {
      if (x.name === "command" || x.name === "chara") {
        check(x.args[0]?.kind === "key", x.name + " needs a registry key");
        if (x.name === "chara") check(x.args.length >= 2, "chara needs an instance");
        registry(x.args[0]);
        if (x.name === "command") checkOutputs(x);
        // Script_ParseStringRef reads pc[1..2] later, without evaluating the
        // operand. Even a valid argument holding text(N) can read outside the
        // string directory here. Preserve a missing -r for the inline form.
        if (x.name === "command" && [0x1c64, 0x71e7].includes(x.args[0].value)) {
          const text = x.options.find(o => o.letter === "r");
          if (text) check(text.args[0]?.kind === "text", "message table needs a literal -text(text(ID))");
        }
        if (x.name === "command" && x.args[0].value === 0x7348)
          starts.push(directorStart(x));
      }
      if (x.name === "trap" && !(x.args[1]?.kind === "key" && [0x14c9, 0x1516].includes(x.args[1].value)))
        registry(x.args[1]);
      if (x.name === "call" || x.name === "load") {
        const target = x.args[0];
        if (target?.kind === "number") {
          targets.add(target.value);
          named(target.value);
        } else if (target?.kind !== "ref") blockers.add("dynamic:" + x.name);
      }
    } else if (x.kind === "variable") {
      const addr = storage(x);
      // The VM reads the count but performs no bounds check. Check known
      // literal ranges against the type stride and region before an edit runs.
      const stride = {word:2, byte:1, bit:0, key:2, int:4}[x.type];
      const count = x.index?.[0].kind === "number" ? x.index[0].value : null;
      const index = x.index?.[1].kind === "number" ? x.index[1].value : null;
      check(count === null || count > 0, "invalid array count for " + addr);
      check(index === null || (index >= 0 && (count === null || index < count)),
            "array index out of bounds for " + addr);
      const n = count ?? (index ?? 0) + 1;
      const size = stride ? n * stride : Math.ceil((n + x.bit)/8);
      check(x.offset + size <= (x.region === "gs" ? 0x898 : 0x400), "field outside region: " + addr);
      fields.add(addr);
      if (!symbols.binding(addr, id)?.verified) blockers.add("field:" + addr);
    } else if (x.kind === "arg" || x.kind === "local") {
      const name = slots.get(x)?.name;
      // arg0 is the VM result register. Raw frame slots and position-only
      // parameter labels are useful for editing but carry no naming credit.
      if (x.value && (!name || /^[abc]$/.test(name) || /^(?:arg|local|unk|w|v|p|value_?)\d+$/i.test(name)))
        blockers.add(x.kind + ":" + x.value);
    } else if (x.kind === "text") texts.add(x.value);
    for (const child of Object.values(x)) walk(child);
  }
  if (id) named(id);
  walk(proc.block);
  const choices = choiceBranches(proc.block);
  return {choices, status:blockers.size ? "decompiled" : "matched", blockers:[...blockers].sort(),
          targets:[...targets], fields:[...fields], keys:[...keys], texts:[...texts], starts};
}

// The parser and decoder both visit nested statements before their enclosing
// statement. Pair them in that order, then index in increasing source/ROM order.
function packets(source, positions, spans, symbols) {
  const lines = [0];
  for (let i = source.indexOf("\n"); i >= 0; i = source.indexOf("\n", i+1)) lines.push(i+1);
  function position(at) {
    let lo = 0, hi = lines.length;
    while (lo+1 < hi) {
      const mid = (lo + hi) >> 1;
      if (lines[mid] <= at) lo = mid;
      else hi = mid;
    }
    return {line:lo+1, column:at-lines[lo]+1}; // one-based UTF-16 column for browser editors
  }
  check(positions.length === spans.length, "statement count changed");
  const items = spans.map(({offset, size, stmt}, i) => {
    const {pos, stmt:parsed} = positions[i];
    check(parsed.kind === stmt.kind && parsed.name === stmt.name && parsed.id === stmt.id,
          "statement order changed");
    const item = {...position(pos), offset, size, kind:stmt.name || stmt.kind, arguments:[]};
    if (stmt.kind === "call") item.target = stmt.id;
    if (["command", "chara", "trap"].includes(stmt.name)) {
      const key = stmt.args[stmt.name === "trap" ? 1 : 0];
      if (key?.kind === "key") item.key = key.value;
    }
    // Only direct, replaceable literals. Never flatten expressions, callbacks,
    // references or the type/key selector into apparently editable numbers.
    function argumentsOf(args, operands, letter=null, first=0) {
      check(args.length === operands.length, "argument count changed");
      const option = letter && symbols.keyword(stmt.name, stmt.args, letter);
      const labels = stmt.kind === "call" ? symbols.frame(stmt.id, "arg")
                     : letter ? symbols.vector(stmt.name, stmt.args, letter) : null;
      for (let j = first; j < args.length; j++) {
        const token = positions.literals?.get(args[j]);
        if (!token) continue;
        const encoded = spans.literals?.get(operands[j]);
        check(encoded && args[j].value === operands[j].value, "literal encoding changed");
        const index = j-first;
        item.arguments.push({index, name:labels?.[index+1] || null, option, letter,
                             value:args[j].value, ...token, ...position(token.start), ...encoded});
      }
    }
    if (stmt.args && !["if", "switch"].includes(stmt.name)) {
      const first = ["command","chara"].includes(stmt.name) && stmt.args[0]?.kind === "key" ? 1 : 0;
      argumentsOf(parsed.args, stmt.args, null, first);
      stmt.options?.forEach((o, j) => {
        check(parsed.options[j].letter === o.letter, "option order changed");
        argumentsOf(parsed.options[j].args, o.args, o.letter);
      });
    }
    return item;
  }).sort((a,b) => a.offset - b.offset);
  return items;
}

// Memoized compile of declarations that are neither inspected nor edited.
function compiledCache(bindings) {
  const dir = path.resolve(__dirname, "../../build");
  if (!fs.existsSync(dir)) return null;
  const hash = crypto.createHash("sha256");
  for (const name of fs.readdirSync(__dirname).filter(n => n.endsWith(".js")).sort())
    hash.update(name + "\0").update(fs.readFileSync(path.join(__dirname, name)));
  hash.update(JSON.stringify(bindings ?? null));
  const file = path.join(dir, "gcl/compiled", hash.digest("hex") + ".json");
  const key = (id, source) => id + ":" + crypto.createHash("sha1").update(source).digest("hex");
  let entries = {};
  try { entries = JSON.parse(fs.readFileSync(file, "utf8")); } catch { /* cold */ }
  let added = 0;
  return {
    get(id, source) {
      const hit = entries[key(id, source)];
      return hit && {locals: hit[0], bytes: Buffer.from(hit[1], "base64")};
    },
    put(id, source, locals, bytes) {
      entries[key(id, source)] = [locals, bytes.toString("base64")];
      added++;
    },
    save() {
      if (!added) return;
      fs.mkdirSync(path.dirname(file), {recursive: true});
      const temp = file + "." + process.pid;
      fs.writeFileSync(temp, JSON.stringify(entries));
      fs.renameSync(temp, file);
    },
  };
}

function assemble({units, slots, symbols:bindings, details, placement}) {
  const symbols = new Symbols(bindings);
  const cache = placement ? null : compiledCache(bindings);
  const requested = details ? new Set(details) : null;
  const order = [], records = [];
  let main;
  for (const unit of units) {
    const id = unit.id;
    const want = !requested || requested.has(id);
    try {
      const input = unit.code ? Buffer.from(unit.code, "base64") : null;
      const plain = cache && !want && !input && typeof unit.source === "string";
      const hit = plain && cache.get(id, unit.source);
      if (hit) {
        if (id) order.push({id, locals:hit.locals, bytes:hit.bytes});
        else {
          check(!main, "duplicate main");
          main = hit.bytes;
        }
        continue;
      }
      const spans = want ? [] : null, positions = want ? [] : null;
      const edit = placement ? placePlayer(unit, symbols, placement) : null;
      const source = input ? print(decode(input, id || null, unit.locals, spans), symbols)
                           : edit?.source ?? unit.source;
      const proc = parse(source, symbols, positions);
      check(proc.id === (id || null), "wrong declaration, expected " + (id ? "proc " + id : "main"));
      const bytes = Buffer.from(compile(proc));
      if (plain) cache.put(id, unit.source, proc.locals, bytes);
      if (input) {
        check(proc.locals === unit.locals && bytes.equals(input), "source did not reproduce original block");
      } else if (want) {
        // Validate edited packet structure independently of the encoder.
        const decoded = decode(bytes, proc.id, proc.locals, spans);
        check(bytes.equals(compile(decoded)), "noncanonical encoding");
      }
      if (id) order.push({id, locals:proc.locals, bytes});
      else {
        check(!main, "duplicate main");
        main = bytes;
      }
      if (want) {
        const row = {id, source, size:bytes.length, locals:proc.locals, ...facts(proc, symbols),
                     packets:packets(source, positions, spans, symbols)};
        if (edit) row.placement = placementMap(edit, positions, spans, row.packets);
        if (slots === null) row.data = bytes.toString("base64");
        records.push(row);
      }
    } catch (error) {
      throw new Error((id ? "proc " + id : "main") + " " + error.message);
    }
  }
  cache?.save();
  if (slots === null) return {records, directory:"", code:""}; // inspect a single edited source
  check(main, "missing main");
  const bank = link(slots, order, main);
  return {records, directory:bank.directory.toString("base64"),
          code:Buffer.concat([bank.size, bank.body, bank.mainSize, bank.main]).toString("base64")};
}

if (require.main === module) {
  try {
    const request = JSON.parse(require("node:fs").readFileSync(0,"utf8"));
    process.stdout.write(JSON.stringify(assemble(request)));
  } catch (error) {
    process.stderr.write(error.message + "\n");
    process.exitCode = 1;
  }
}
module.exports = {assemble, WRITES};
