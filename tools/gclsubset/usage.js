// The same parser and statement map as room edits. Index operand tokens,
// including tests inside conditions and results inside expression blocks.
// Each nested statement has its own packet. Never walk a block twice.
"use strict";
const {storage} = require("./symbols");
const {WRITES} = require("./bridge");

// Reward types in the third flags byte select independent scalar bit masks.
const masks = {
  1:{storage:"gs:0x5b8:t9", count:32, role:"place_map"},
  8:{storage:"gs:0x728:t9", count:27, role:"place_photo", category:8},
  16:{storage:"gs:0x596:t1", count:10, role:"place_doll", category:10},
};

function number(x) {
  if (x?.kind === "expr") x = x.tree;
  return x?.kind === "number" ? x.value : null;
}

// An immediate join can provide the category, item and flags through
// separate locals (3470). Bind each arm as one tuple. A Cartesian product
// would suggest rewards that never occur. Stop on any intervening statement
// or nonliteral assignment, even if another arm has a plausible value.
function branchPickups(block, locations) {
  const byAssignment = new Map();
  if (!block) return byAssignment;
  for (let n = 1; n < block.body.length; ++n) {
    const call = block.body[n], prev = block.body[n-1];
    if (call.kind !== "call" || ![1118,1119,1120].includes(call.id)) continue;
    if (!["if","switch"].includes(prev.name)) continue;
    const i = call.id === 1118 ? 5 : 7;
    const args = [call.args[0],call.args[1],call.args[i],call.args[i+1]];
    if (!args.every(x => x?.kind === "local") || new Set(args.map(x => x.value)).size !== 4) continue;
    const arms = prev.options.map(o => o.args.at(-1));
    if (prev.name === "if") arms.unshift(prev.args[1]);
    for (const arm of arms) {
      const locals = new Map();
      for (let j = arm.body.length-1; j >= 0; --j) {
        const stmt = arm.body[j], tree = stmt.tree;
        if (tree?.op !== "=" || tree.left.kind !== "local" || number(tree.right) === null) break;
        if (!locals.has(tree.left.value)) locals.set(tree.left.value, stmt);
      }
      const [category, item, flags, flag] = args.map(x => locals.get(x.value));
      if (!category || !item || !flags || !flag) continue;
      const via = {via:call.id, viaOffset:locations.get(call).offset};
      byAssignment.set(item, {...via, category:number(category.tree.right),
                              mask:number(flags.tree.right), item:number(item.tree.right),
                              flag:number(flag.tree.right)});
      byAssignment.set(flag, {...via, mode:number(flags.tree.right) & 255, index:number(flag.tree.right)});
    }
  }
  return byAssignment;
}

function references(source, marks, locations, names, block, pid) {
  const branches = branchPickups(block, locations);
  const out = [], starts = [0];
  for (let i = 0; i < source.length; ++i) if (source[i] === "\n") starts.push(i + 1);

  for (const {stmt, pos} of marks) {
    const {offset} = locations.get(stmt);
    const {args, options, name} = stmt;
    const key = name === "command" || name === "chara" ? args[0].value : null;
    const optionsFor = letter => options.find(o => o.letter === letter)?.args || [];
    const opt = letter => optionsFor(letter)[0];
    const labels = stmt.kind === "call" && names.frame(stmt.id, "arg");
    function emit(x, kind, role, data) {
      const at = marks.leaves.get(x) ?? marks.operands.get(x)?.start ?? pos;
      let line = 1;
      while (line < starts.length && starts[line] <= at) ++line;
      out.push({offset, line, column:at - starts[line-1] + 1, kind, role, ...data});
    }
    function operand(x, role, slot, call) {
      if (!x) return;
      const argument = slot || undefined;
      if (x.kind === "expr") operand(x.tree, role, slot);
      if (x.kind === "operation") {
        // A comparison as a standalone statement is still not a store.
        const test = ["==", "!=", "<", ">", "<=", ">="].includes(x.op) || role === "test";
        operand(x.left, x.op === "=" ? "write" : test ? "test" : "read");
        operand(x.right, test ? "test" : "read");
      }
      if (x.kind === "variable") {
        const index = number(x.index?.[1]);
        // ScriptUtility_WriteValuesToReference runs Script_WriteReferenceValue
        // with successive indices, added to the base subscript by the VM.
        const count = role === "native_output" && key === 0x7935 ? args.length - 2 : undefined;
        emit(x, "field", role, {storage:storage(x), index, dynamic:!!x.index && index === null,
                                argument, count});
        for (const part of x.index || []) operand(part, "read");
      }
      if (x.kind === "ref" || (call && x.kind === "number"))
        emit(x, "procedure", call || "reference", {target:x.value, argument});
      if (x.kind === "text") emit(x, "text", "literal", {text:x.value, argument});
    }
    function actor(x, role) {
      if (x?.kind === "key") emit(x, "actor", role, {key:x.value});
    }
    function item(c, x, role) {
      const id = number(x);
      if (c !== null && id !== null && c >= 0 && id >= 0)
        emit(x, "item", role, {category:c, item:id});
    }
    // Map pages and collection books each use a mask. A bit belongs to a
    // scalar, not an array element (field(..., index) addresses arrays).
    function maskBit(x, type, role) {
      const bit = number(x);
      const {storage, count} = masks[type];
      if (bit !== null && (bit < 0 || bit >= count)) return;
      emit(x || stmt, "field", role, {storage, bit, index:null, dynamic:false,
                                      via:stmt.id ?? key, viaNative:key ?? undefined});
    }
    // In 550 the repeat cursor visits pickup IDs 0..245. Only arms
    // which set the second argument of 10421 to one keep collected
    // pickups. An equality in another condition is not that contract.
    if (pid === 550 && name === "if") {
      for (const [test, body] of [args, ...options.map(o => o.args)]) {
        if (body?.kind !== "block" || body.body.length !== 1) continue;
        const action = body.body[0].tree;
        if (action?.op !== "=" || action.left.kind !== "variable" ||
            storage(action.left) !== "r700:0xb.0:t4" || number(action.right) !== 1) continue;
        function collect(term) {
          if (term.op === "||") {
            collect(term.left);
            collect(term.right);
          } else if (term.op === "==" && term.left.kind === "variable" &&
                     storage(term.left) === "r700:0xa:t2") {
            const index = number(term.right);
            if (index !== null && index >= 0 && index < 246)
              emit(term.right, "pickup", "carry_if_collected", {mode:2, index, via:10421});
          }
        }
        if (test.kind === "expr") collect(test.tree);
      }
    }
    if (stmt.kind === "expr") {
      const fact = branches.get(stmt);
      if (fact) {
        const token = stmt.tree.right;
        if (fact.item !== undefined && fact.item >= 0 && fact.category >= 0) {
          emit(token, "item", "branch_item", fact);
          const type = (fact.mask >>> 16) & 255;
          const mask = masks[type];
          if (fact.category >= 6 && mask && fact.item < mask.count) {
            emit(token, "field", mask.role, {storage:mask.storage, bit:fact.item, index:null, dynamic:false,
                                             via:fact.via, viaOffset:fact.viaOffset});
          }
        } else if (fact.index >= 0 && ((fact.mode === 1 && fact.index < 48) ||
                                       (fact.mode === 2 && fact.index < 246))) {
          emit(token, "pickup", "placement", fact);
        }
      }
      operand(stmt, "read");
      continue;
    }
    const outputs = name === "command" && WRITES.get(key);
    const conditional = name === "if" || name === "switch";
    if (stmt.kind === "call") {
      emit(stmt, "procedure", "call", {target:stmt.id});
      if ([1118,1119,1120,1137].includes(stmt.id))
        item(number(args[0]), args[1], stmt.id === 1137 ? "drop" : "place");
      if ([1804,1806].includes(stmt.id)) item(stmt.id === 1804 ? 0 : 1, args[0], "shop_check");
      if (stmt.id === 1245 || stmt.id === 3065) {
        maskBit(args[0], 16, "unlock_doll");
        item(10, args[0], "unlock_doll");
      }
      // Keep the actual operand and slice, even on a live redirect.
      // The Python side resolves each slice against the installed tables.
      if ([1128,1130,1131,1132].includes(stmt.id) && args[0]?.kind === "text") {
        const pool = stmt.id === 1128, list = stmt.id === 1131;
        const start = pool ? 0 : number(args[list ? 2 : 1]);
        const count = pool || list ? number(args[1]) : 1;
        emit(args[0], "reward", stmt.id === 1130 ? "query" : "placement", {
          via:stmt.id, table:args[0].value, start, count, flag:pool ? number(args[7]) : null
        });
      }
      if (stmt.id === 1248) {
        const record = number(args[4]);
        if (record !== null && record >= 0 && record < 15)
          emit(args[4], "mission", "mission_reward", {via:stmt.id, record});
      }
      if (stmt.id === 1135) item(0, args[3], "drop");
      if (stmt.id === 1781 || stmt.id === 1782)
        state(args[0], 9, "r708:0x15d.0:t4(9)", stmt.id === 1781 ? "award" : "query");
      // 1184 supplies 1186 as the interaction, checking and consuming
      // key_item. The same ID indexes the bit, not the actor slot (ID+1).
      if (stmt.id === 1184 || stmt.id === 1185) {
        if (stmt.id === 1184 || args[8]?.kind === "ref" && args[8].value === 1186)
          item(0, args[7], "unlock");
        state(args[6], 32, "r708:0x62.0:t4(32)", "lock");
      }
      if ([1172,1173,1174,1175,3275].includes(stmt.id)) {
        const i = {1172:7,1173:7,1174:8,1175:1,3275:6}[stmt.id];
        state(args[i], 16, "r708:0x145.0:t4(16)", "candle");
      }
      // 1083/1084 dispatch 1085/1086 with the captured switch number.
      // 1087 accesses the same bit directly and via callback 1088.
      if ([1083,1084,1087].includes(stmt.id))
        state(args[stmt.id === 1084 ? 3 : 2], 48, "r708:0x133.0:t4(48)", "switch");
      // 1118/1119 forward these to 1120. The low byte alone selects
      // temporary (1) or persistent (2) state in 1120 and 1122.
      const i = stmt.id === 1118 ? 5 : 7, flags = number(args[i]);
      if ([1118,1119,1120].includes(stmt.id) && flags !== null) {
        pickup(args[i+1], flags & 255, "placement");
        // 1120 maps categories >= 7 to 6. 1122 then uses the third
        // flags byte for the reward type, even if the category differs.
        const reward = (flags >>> 16) & 255;
        if (number(args[0]) >= 6 && masks[reward]) {
          const {role, category} = masks[reward];
          maskBit(args[1], reward, role);
          if (category && number(args[0]) !== category) item(category, args[1], role);
        }
      }
      if (stmt.id === 1125 || stmt.id === 1126)
        pickup(args[0], stmt.id === 1125 ? 1 : 2, "query");
    }
    function state(x, count, storage, role) {
      const index = number(x);
      if (index !== null && index >= 0 && index < count)
        emit(x, "field", role, {via:stmt.id, index, dynamic:false, storage});
    }
    function pickup(x, mode, role) {
      const index = number(x);
      if (index !== null && index >= 0 && ((mode === 1 && index < 48) || (mode === 2 && index < 246)))
        emit(x, "pickup", role, {mode, index, via:stmt.id});
    }
    if (key !== null) emit(stmt, "native", name, {key});
    if (name === "trap" && args[1]?.kind === "key" && ![0x14c9,0x1516].includes(args[1].value))
      emit(args[1], "native", name, {key:args[1].value});
    if (name === "chara") actor(args[1], "instance");
    if (name === "command") {
      // The same three inventory banks as 1122 and Inventory_CanReceiveItem.
      switch (key) {
        case 0x54c1: maskBit(opt("i"), 1, "reveal_map"); break;
        case 0x4a0a: maskBit(opt("i"), 8, "unlock_photo"); break;
        case 0x5d5f: maskBit(opt("i"), 16, "unlock_doll"); break;
        case 0x6389: maskBit(opt("i"), 16, "has_doll"); break;
        case 0x852d: maskBit(null, 8, "all_photos"); break;
        case 0x9882: maskBit(null, 16, "all_dolls"); break;
        case 0x7935: {
          const dst = args[1];
          if (dst?.kind !== "variable") break;
          // 1803/1805 feed these lists into 1804/1806. Do not
          // reinterpret any other WriteValues as a table of items.
          const c = {"r700:0x15c:t1(15)":0, "r700:0x17a:t1(39)":1}[storage(dst)];
          if (c !== undefined) for (const arg of args.slice(2)) item(c, arg, "shop_required");
          break;
        }
        case 0x305a: item(0, opt("i"), "give"); break;
        case 0x3a5d: case 0xb75d: item(0, opt("i"), "remove"); break;
        case 0x814c: item(0, opt("i"), "has"); break;
        case 0x4d88: item(number(opt("k")), opt("i"), "capacity"); break;
        case 0x3757: item(1, opt("w"), "give"); break;
        case 0x297e: item(2, opt("a"), "give"); break;
        case 0xea00: item(0, opt("E"), "apply"); break;
        case 0xfd86: item(number(opt("k")), opt("i"), "move"); break;
        case 0x0955: case 0xddcf:
          item(number(opt("I")), optionsFor("I")[1], key === 0x0955 ? "drop" : "place"); break;
      }
    }
    args.forEach((x,i) => {
      const label = labels?.[i+1];
      if (label === "name" && stmt.id !== 878) actor(x, "instance");
      if (label === "track" && stmt.id === 1087) actor(x, "track");
      const output = outputs && i > outputs[0] && i <= outputs[0] + outputs[1];
      const call = (name === "load" || name === "call") && !i ? name : null;
      // 2FE4 reads the backup, not the current live field. 3C8D
      // captures fields before resetting and then restores them.
      const backup = x.kind === "variable" && name === "command" &&
        ({0x5c9e:"backup", 0x2fe4:"backup_read", 0x3c8d:"preserve"})[key];
      operand(x, backup || (output ? "native_output" : conditional ? "test" : "read"), label, call);
    });
    for (const o of options || []) {
      const label = names.keyword(name, args, o.letter);
      const vector = names.vector(name, args, o.letter);
      o.args.forEach((x,i) => {
        const output = key === 0xeaaf && o.letter === "p" && i < 3;
        if (!i && ["name","actor"].includes(label) && key !== 0x0272) actor(x, label);
        operand(x, output ? "native_output" : conditional ? "test" : "read", vector?.[i+1] || label);
      });
    }
  }
  return out.sort((a,b) => a.line - b.line || a.column - b.column || a.offset - b.offset);
}

module.exports = {references};
