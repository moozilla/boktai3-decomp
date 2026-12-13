// Specialize one entrance call in its caller. The stock helpers are parsed as
// source. Their original operations, option order and callbacks remain intact.
"use strict";
const {check, number} = require("./model");
const {parse, print} = require("./source");
const {compile} = require("./encode");
const {decode} = require("./decode");
const {storage} = require("./symbols");

// k = instance/box key, n = literal number, c = callback ref or disabled (0).
const signatures = {
  909:"knn", 910:"knnc", 911:"knnnnc", 912:"knnnncc", 913:"knncc",
  914:"nnnn", 915:"nnnnnc", 916:"nnnnnnncc", 917:"nnn", 918:"nnncc",
  919:"knnknc", 920:"knnkncc", 921:"knn", 922:"knnc", 924:"knn", 925:"knnc",
};

function literal(x, type) {
  if (type === "c") return x.kind === "ref" || (x.kind === "number" && !x.value);
  return x.kind === (type === "k" ? "key" : "number");
}

// A call inside an expression or a deferred inline block may have result
// or frame semantics that cannot be preserved by copying statements.
function scope(block, call, parent=null, branch=null) {
  const index = block.body.indexOf(call);
  if (index >= 0) return {block, index, parent, branch};
  for (const stmt of block.body) {
    if (!["if", "switch"].includes(stmt.name)) continue;
    const children = stmt.options.map(o => o.args.at(-1));
    if (stmt.name === "if") children.push(stmt.args[1]);
    for (const child of children) {
      if (child.kind !== "block") continue;
      const result = scope(child, call, block, stmt);
      if (result) return result;
    }
  }
}

function substitute(node, args) {
  if (node.kind === "arg") {
    check(node.value >= 1 && node.value <= args.length, "entrance needs a missing argument");
    return args[node.value-1];
  }
  check(node.kind !== "local", "entrance needs its own stack frame");
  for (const [key, child] of Object.entries(node))
    if (child && typeof child === "object") node[key] = substitute(child, args);
  return node;
}

function appearance(branch) {
  const test = branch?.args[0]?.tree;
  check(branch?.name === "if" && !branch.options.length && test?.op === "==" &&
        test.left.kind === "variable" && storage(test.left) === "r708:0x70:t1" &&
        test.right.kind === "number", "expected a constant appearance-point guard");
  return test.right.value;
}

function specialize(source, args, target, symbols, x, z) {
  const helper = parse(source, symbols);
  check(helper.id === target && !helper.locals, "unsupported entrance helper");
  const block = substitute(helper.block, args), branch = block.body.at(-1);
  const door = target === 919 || target === 920, entrance = appearance(branch);
  check(door ? block.body.length === 2 && block.body[0].id === 961 : block.body.length === 1,
        "unexpected entrance setup");
  const steps = branch.args[1].body, motion = steps.at(-1), before = steps.at(-2);
  check(motion.id === 928 && before.id === (door ? 932 : 931) &&
        motion.args[0].value === args[1].value, "unexpected entrance motion");
  if (door) {
    // Already positions the player from the door's exported box. Keep its
    // fourth argument as well as the preceding unconditional door creation.
    before.args.splice(0, 2, number(x), number(z));
  } else {
    // Retain the bounds export and any setup the original placement performs.
    steps.splice(-1, 0, {kind:"call", id:932, args:[number(x), number(z), args[1]]});
  }
  const lines = print({id:null, locals:0, block}, symbols).split("\n").slice(1,-1);
  return {lines:lines.map(line => line.slice(2)), entrance, facing:args[1].value,
          kind:door ? "door" : "box"};
}

// Accept an existing override only in the matching guard, immediately before
// the same motion. Spurious @932 calls elsewhere cannot be selected by address.
function override(call, context) {
  const {block, index, parent, branch} = context, entrance = appearance(branch);
  const steps = block.body, motion = steps[index+1];
  const door = parent.body[parent.body.indexOf(branch)-1]?.id === 961;
  check(index === steps.length-2 && motion.id === 928 && call.args.every(a => literal(a, "n")) &&
        motion.args.length === 7 && motion.args[0].kind === "number" && motion.args[0].value === call.args[2]?.value &&
        ((call.args.length === 3 && steps[index-1]?.id === 931) ||
         (call.args.length === 4 && call.args[3].value === 1 && door)),
        "position does not belong to a specialized entrance");
  return {kind:"override", entrance, facing:call.args[2].value};
}

function placePlayer(unit, symbols, {offset,x,z,helpers,changed}) {
  const positions = [], spans = [], source = unit.source;
  const proc = parse(source, symbols, positions);
  check(proc.id === unit.id, "wrong procedure declaration");
  decode(compile(proc), proc.id, proc.locals, spans);
  // Both visitors use postorder. First containing packet is the innermost one.
  const i = spans.findIndex(s => s.offset <= offset && offset < s.offset+s.size);
  check(i >= 0 && positions.length === spans.length && spans[i].stmt.kind === "call",
        "address does not select an entrance call");
  const {pos, end, stmt} = positions[i], target = stmt.id, args = stmt.args;
  const context = scope(proc.block, stmt);
  check(context, "cannot specialize an expression or callback");
  const signature = signatures[target];
  if (target !== 932) {
    check(signature, "unsupported entrance helper " + target);
    check(args.length === signature.length && args.every((arg,i) => literal(arg, signature[i])),
          "expected constant entrance arguments and callbacks");
  }
  const dependencies = [target, 900, 928, 932, 933];
  if (target === 932 || target === 919 || target === 920) dependencies.push(961);
  if (target === 932 || target < 914 || target > 920) dependencies.push(931);
  check(!dependencies.some(id => changed.includes(id)), "a shared entrance helper was edited");
  if (target === 932 || target >= 914 && target <= 918) {
    const info = target === 932 ? override(stmt, context) : {
      kind:"direct", entrance:args[({914:3,915:4,916:6})[target] ?? 2].value,
      facing:target >= 917 ? null : args[2].value,
    };
    const [a,b] = args.map(arg => positions.literals?.get(arg));
    check(a && b, "coordinates need two replaceable integer literals");
    const updated = source.slice(0,a.start) + x + source.slice(a.end,b.start) + z + source.slice(b.end);
    return {...info, target, source:updated, from:pos, to:pos+1, next:target};
  }
  check(!source.slice(pos,end).includes("#"), "an interior comment would be lost");
  const {lines, ...info} = specialize(helpers[target], args, target, symbols, x, z);
  const prefix = source.slice(source.lastIndexOf("\n", pos-1)+1, pos).match(/^[ \t]*/)[0];
  const text = lines.join("\n" + prefix);
  return {...info, target, source:source.slice(0,pos) + text + source.slice(end),
          from:pos, to:pos+text.length, next:932};
}

// Use the recompiled source map because even a two-number edit may resize the
// packet header or an enclosing branch. Keep the new offset for the next drag.
function placementMap(edit, positions, spans, packets) {
  const indices = [];
  positions.forEach(({pos,stmt}, i) => {
    if (pos >= edit.from && pos < edit.to && stmt.id === edit.next) indices.push(i);
  });
  check(indices.length === 1, "ambiguous revised player position");
  const offset = spans[indices[0]].offset;
  const {line,column} = packets.find(p => p.offset === offset);
  const {kind,target,entrance,facing} = edit;
  return {kind,target,entrance,facing,offset,line,column};
}

module.exports = {placePlayer, placementMap};
