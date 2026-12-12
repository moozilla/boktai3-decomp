// Shared vocabulary. All AST leaves are numbers, identifiers or Unicode text.
"use strict";
const GclModel = (() => {
  function check(ok, reason) {
    if (!ok) throw new Error(reason);
  }
  function range(value, min, max, field) {
    check(Number.isInteger(value) && value >= min && value <= max,
          field + " must be in " + min + ".." + max);
    return value;
  }
  const regions = new Map([["r708", 0], ["r700", 1], ["gs", 8]]);
  const types = new Map([["word", 1], ["byte", 2], ["bit", 4], ["key", 6], ["int", 9]]);
  const operators = [null, "neg", "!", "~", "+", "-", "*", "/", "%", "<<", ">>",
    "==", "!=", "<", "<=", ">", ">=", "|", "&", "^", "||", "&&", "="];
  const precedence = new Map();
  ["=", "||", "&&", "|", "^", "&", "== !=", "< <= > >=", "<< >>", "+ -", "* / %"]
    .forEach((group, i) => group.split(" ").forEach(op => precedence.set(op, i + 1)));

  // WHATWG EUC-JP has a decoder but no encoder. Invert ASCII, kana and
  // the two-byte plane once, choosing the first spelling on collisions.
  let reverse;
  const decoder = new TextDecoder("euc-jp", {fatal: true});
  function encodeText(str) {
    check(!str.includes("\0"), "embedded NUL");
    if (!reverse) {
      reverse = new Map();
      for (let i = 1; i < 128; i++) reverse.set(String.fromCharCode(i), [i]);
      const pairs = [];
      for (let a = 0x8e; a <= 0xfe; a++) {
        if (a !== 0x8e && a < 0xa1) continue;
        for (let b = 0xa1; b <= (a === 0x8e ? 0xdf : 0xfe); b++) pairs.push(a, b);
      }
      const chars = Array.from(new TextDecoder("euc-jp").decode(Uint8Array.from(pairs)));
      check(chars.length * 2 === pairs.length, "unsupported EUC-JP mapping");
      chars.forEach((c, i) => {
        if (c !== "\ufffd" && !reverse.has(c)) reverse.set(c, pairs.slice(i*2, i*2+2));
      });
    }
    const out = [];
    for (const c of str) {
      check(reverse.has(c), "unrepresentable EUC-JP character");
      out.push(...reverse.get(c));
    }
    return out;
  }

  function hash(name) {
    let h = 0;
    for (const byte of encodeText(name))
      h = (((h << 5) | (h >>> 11)) + byte) & 65535;
    return h;
  }
  const commands = new Map(["if", "switch", "eval", "call", "return", "print",
    "mesg", "chara", "trap", "load", "map", "restart", "command"].map(s => [hash(s), s]));
  const names = new Set(commands.values());
  const assignable = x => x.kind === "variable" || x.kind === "local";
  const number = value => ({kind: "number", value});
  const operation = (op, left, right) => {
    if (op === "=") check(assignable(left), "expected assignable local or variable");
    return {kind: "operation", op, left, right};
  };
  return {check, range, regions, types, operators, precedence, decoder, encodeText,
          hash, commands, names, number, operation};
})();
if (typeof module !== "undefined") module.exports = GclModel;
