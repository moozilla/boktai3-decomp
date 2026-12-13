// Bounded cursors enforce both the packet and positional-argument boundaries.
"use strict";
// The first game looks up full 16-bit keys. The later games use a signed
// positive slot number. Keep the ordinary compiler strict by default.
const GclDecode = (function codec(M, maxId = 32767) {
  const {check, range, number, operation} = M;
  const invert = map => new Map(Array.from(map, ([k,v]) => [v,k]));
  const regions = invert(M.regions), types = invert(M.types);

  class Reader {
    constructor(bytes, start = 0, end = bytes.length, marks) {
      this.marks = marks;
      check(0 <= start && start <= end && end <= bytes.length, "invalid span");
      this.b = bytes;
      this.p = start;
      this.end = end;
    }
    peek() {
      check(this.p < this.end, "unexpected end");
      return this.b[this.p];
    }
    read() {
      const n = this.peek();
      this.p++;
      return n;
    }
    le(n) {
      let x = 0;
      for (let i = 0; i < n; i++) x |= this.read() << (8*i);
      return x;
    }
    take(n) {
      check(n >= 0 && this.p + n <= this.end, "overrun");
      const child = new Reader(this.b, this.p, this.p + n, this.marks);
      this.p += n;
      return child;
    }
    packet(family) {
      const tag = this.read();
      check(tag >> 4 === family, "wrong packet family");
      const code = tag & 15;
      const n = code <= 12 ? code : this.le(code - 12);
      check(code <= 12 || n >= [13,256,65536][code - 13], "long packet header");
      return this.take(n);
    }
    done() {
      check(this.p === this.end, "trailing data");
    }
    endZero() {
      check(this.read() === 0, "missing terminator");
      this.done();
    }
    args() {
      const xs = [];
      while (this.p < this.end) {
        const offset = this.p, operand = this.value();
        xs.push(operand);
        if (this.marks && operand.kind === "number") {
          this.marks.literals ??= new WeakMap();
          this.marks.literals.set(operand, {offset, size:this.p-offset});
        }
      }
      return xs;
    }
    value() {
      const o = this.peek(), family = o >> 4, lo = o & 15;
      if (family === 3) return this.expression();
      if (family === 8) return this.block();
      this.read();
      if (o >= 192) return number(o - 193);
      if (family === 4) return {kind:"arg", value:lo === 15 ? 15 + this.read() : lo};
      if (family === 9) return {kind:"local", value:range(lo,1,15,"local")};
      if (family === 1 || family === 2) {
        const field = this.read(), type = types.get(lo), region = regions.get(field >> 4);
        check(type && region, "unknown variable descriptor");
        const bit = range(field & 15, 0, type === "bit" ? 7 : 0, "bit");
        const offset = this.read() << 8 | this.read();
        const index = family === 2 ? [this.value(), this.value()] : null;
        return {kind:"variable", region, type, offset, bit, index};
      }
      switch (o) {
        case 1: {
          const n = this.le(2) << 16 >> 16;
          check(n < -1 || n > 255, "long word");
          return number(n);
        }
        case 2: return number(range(this.read(),63,255,"byte literal"));
        case 6: return {kind:"key", value:this.le(2)};
        case 7: {
          const data = this.take(this.read());
          const text = this.b.subarray(data.p, data.end - 1);
          check(data.p < data.end && this.b[data.end-1] === 0 && !text.includes(0),
                "invalid string terminator");
          const value = M.decoder.decode(text);
          const encoded = M.encodeText(value);
          check(encoded.length === text.length && encoded.every((n,i) => text[i] === n),
                "ambiguous string mapping");
          return {kind:"string", value};
        }
        case 8: return {kind:"ref", value:range(this.le(2),1,maxId,"reference")};
        case 9: {
          const n = this.le(4);
          check(n < -32768 || n > 32767, "long integer");
          return number(n);
        }
        case 14: return {kind:"text", value:this.le(2)};
        default: throw new Error("unsupported operand " + o);
      }
    }
    expression() {
      const r = this.packet(3), stack = [];
      while (true) {
        if ((r.peek() & 224) !== 160) {
          check(stack.length < 8, "expression overflow");
          stack.push(r.value());
          continue;
        }
        const op = r.read() & 31;
        if (op === 0) break;
        check(M.operators[op] && stack.length >= 2, "bad expression operator");
        const right = stack.pop(), left = stack.pop();
        if (op < 4) check(left.kind === "number" && left.value === 0, "unary padding");
        stack.push(operation(M.operators[op], op < 4 ? null : left, right));
      }
      r.done();
      check(stack.length === 1, "expression result count");
      return {kind:"expr", tree:stack[0]};
    }
    statement() {
      const family = this.peek() >> 4;
      if (family === 3) return this.expression();
      if (family === 7) {
        const r = this.packet(7), id = range(r.le(2),1,maxId,"call");
        const args = r.take(r.end - r.p - 1).args();
        r.endZero();
        check(args.length <= 16, "call argument overflow");
        return {kind:"call", id, args};
      }
      const r = this.packet(6), name = M.commands.get(r.le(2));
      check(name, "unknown command");
      const high = r.read();
      const size = high < 128 ? high : ((high & 127) << 8 | r.read());
      check(high < 128 || size >= 128, "long argument size");
      const args = r.take(size).args(), options = [];
      while (r.peek()) {
        const option = r.packet(5);
        const letter = String.fromCharCode(option.read());
        check(/^[a-zA-Z]$/.test(letter), "unknown keyword");
        options.push({letter, args:option.args()});
      }
      r.endZero();
      return {kind:"native", name, args, options};
    }
    block() {
      const r = this.packet(8), body = [];
      while (r.peek()) {
        const offset = r.p;
        const stmt = r.statement();
        if (r.marks) r.marks.push({offset, size:r.p-offset, stmt});
        body.push(stmt);
      }
      r.endZero();
      return {kind:"block", body};
    }
  }
  function decode(bytes, id, locals, marks) {
    const r = new Reader(bytes, 0, bytes.length, marks);
    const block = r.block();
    r.done();
    if (id === null) {
      check(locals === 0, "main has no locals");
      return {id, locals, block};
    }
    return {id:range(id,1,maxId,"procedure ID"), locals:range(locals,0,15,"locals"), block};
  }
  return {Reader, decode, keyed: () => codec(M, 65535)};
})(typeof module === "undefined" ? GclModel : require("./model"));
if (typeof module !== "undefined") module.exports = GclDecode;
