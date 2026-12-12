// Lower AST to the shortest supported VM representation. No input buffer.
"use strict";
// The first game looks up full 16-bit keys. The later games use a signed
// positive slot number. Keep the ordinary compiler strict by default.
const GclEncode = (function codec(M, maxId = 32767) {
  const {check, range, types, regions, hash, operators} = M;
  const u16 = n => [n & 255, n >>> 8 & 255];
  const id = n => u16(range(n, 1, maxId, "procedure ID"));
  function packet(family, bytes) {
    const n = range(bytes.length, 0, 0xffffff, "packet length");
    const tag = family << 4;
    if (n <= 12) return [tag | n].concat(bytes);
    if (n <= 255) return [tag | 13, n].concat(bytes);
    if (n <= 65535) return [tag | 14, ...u16(n)].concat(bytes);
    return [tag | 15, ...u16(n), n >>> 16].concat(bytes);
  }
  function integer(n) {
    range(n, -2147483648, 2147483647, "integer");
    if (-1 <= n && n <= 62) return [193 + n];
    if (0 <= n && n <= 255) return [2, n];
    if (-32768 <= n && n <= 32767) return [1, ...u16(n)];
    return [9, ...u16(n), ...u16(n >>> 16)];
  }
  function operand(x) {
    const v = x.value;
    switch (x.kind) {
      case "number": return integer(v);
      case "key": return [6, ...u16(range(v, 0, 65535, "key"))];
      case "ref": return [8, ...id(v)];
      case "text": return [14, ...u16(range(v, 0, 65535, "text index"))];
      case "string": {
        const bytes = M.encodeText(v);
        return [7, range(bytes.length + 1, 1, 255, "string size"), ...bytes, 0];
      }
      case "arg":
        range(v, 0, 270, "argument");
        return v < 15 ? [64 + v] : [79, v - 15];
      case "local": return [144 + range(v, 1, 15, "local")];
      case "variable": {
        check(regions.has(x.region) && types.has(x.type), "unknown variable");
        range(x.offset, 0, 65535, "offset");
        range(x.bit, 0, x.type === "bit" ? 7 : 0, "bit");
        const desc = [(x.index ? 32 : 16) | types.get(x.type),
          regions.get(x.region) << 4 | x.bit, x.offset >>> 8, x.offset & 255];
        if (!x.index) return desc;
        check(x.index.length === 2, "expected count and index");
        return desc.concat(x.index.flatMap(operand));
      }
      case "block": return block(x);
      case "expr": return expression(x.tree);
      default: throw new Error("unknown operand");
    }
  }
  function expression(tree) {
    // Even logical NOT pops two slots in Script_EvalExpression.
    function emit(x, depth) {
      check(depth < 8, "expression exceeds eight slots");
      if (x.kind !== "operation") return operand(x);
      const code = operators.indexOf(x.op);
      check(code > 0, "invalid operator");
      const lhs = code < 4 ? [193] : emit(x.left, depth);
      return lhs.concat(emit(x.right, depth + 1), 160 | code);
    }
    return packet(3, emit(tree, 0).concat(160));
  }
  function option(x) {
    check(/^[a-zA-Z]$/.test(x.letter), "expected option letter");
    return packet(5, [x.letter.charCodeAt(0)].concat(x.args.flatMap(operand)));
  }
  function statement(x) {
    if (x.kind === "expr") return expression(x.tree);
    const args = x.args.flatMap(operand);
    if (x.kind === "call") {
      check(x.args.length <= 16, "more than 16 call arguments");
      return packet(7, id(x.id).concat(args, 0));
    }
    check(x.kind === "native" && M.names.has(x.name), "unknown command");
    const n = range(args.length, 0, 32767, "positional size");
    const size = n < 128 ? [n] : [128 | n >>> 8, n & 255];
    return packet(6, u16(hash(x.name)).concat(size, args, x.options.flatMap(option), 0));
  }
  function block(x) {
    return packet(8, x.body.flatMap(statement).concat(0));
  }
  function compile(proc) {
    if (proc.id === null) check(proc.locals === 0, "main has no locals");
    else id(proc.id);
    range(proc.locals, 0, 15, "local count");
    return Uint8Array.from(block(proc.block));
  }
  return {packet, integer, operand, expression, statement, block, compile, keyed: () => codec(M, 65535)};
})(typeof module === "undefined" ? GclModel : require("./model"));
if (typeof module !== "undefined") module.exports = GclEncode;
