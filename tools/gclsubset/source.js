// Recursive descent for commands and operands, precedence climbing for expressions.
"use strict";
const GclSource = (M => {
  const {check, precedence, operation, number} = M;
  const expression = tree => ({kind:"expr", tree});
  const native = (name, args, options) => ({kind:"native", name, args, options});
  const asOperand = tree => tree.kind === "operation" ? expression(tree) : tree;

  class Parser {
    constructor(source) {
      this.source = source;
      this.lex = /\s+|#[^\n]*|"(?:[^"\\\n]|\\.)*"|0x[\da-fA-F]+|\d+|[a-zA-Z_]\w*|==|!=|<<|>>|<=|>=|&&|\|\||./gy;
      this.next();
    }
    next() {
      const previous = this.t;
      do {
        this.pos = this.lex.lastIndex;
        this.t = this.lex.exec(this.source)?.[0] ?? "";
      } while (/^[\s#]/.test(this.t));
      return previous;
    }
    match(t) {
      if (this.t !== t) return false;
      this.next();
      return true;
    }
    expect(t) {
      check(this.match(t), "expected '" + t + "'");
    }
    integer() {
      check(/^\d/.test(this.t), "expected unsigned integer");
      return M.range(Number(this.next()),0,2147483648,"magnitude");
    }
    quoted() {
      try { return JSON.parse(this.next()); }
      catch { throw new Error("invalid quoted string"); }
    }
    list() {
      this.expect("(");
      const args = [];
      if (this.t !== ")") {
        do { args.push(asOperand(this.tree())); } while (this.match(","));
      }
      this.expect(")");
      return args;
    }
    atom() {
      if (this.t === "{") return this.block();
      if (this.match("(")) {
        const tree = this.tree();
        this.expect(")");
        return tree;
      }
      if (this.match("-")) {
        if (/^\d/.test(this.t)) return number(-this.integer());
        return operation("neg",null,this.atom());
      }
      if (this.t === "!" || this.t === "~") return operation(this.next(),null,this.atom());
      if (/^\d/.test(this.t)) return number(this.integer());
      if (this.t.startsWith('"')) return {kind:"string", value:this.quoted()};
      if (this.match("expr")) {
        this.expect("(");
        const tree = this.tree();
        this.expect(")");
        return expression(tree);
      }
      if (["key","text","ref"].includes(this.t)) {
        const kind = this.next();
        this.expect("(");
        const value = kind === "key" && this.t.startsWith('"') ? M.hash(this.quoted()) : this.integer();
        this.expect(")");
        return {kind, value};
      }
      const slot = /^(arg|local)(\d+)$/.exec(this.t);
      if (slot) {
        this.next();
        const value = Number(slot[2]);
        check(slot[1] !== "local" || value <= this.locals, "local exceeds frame size");
        return {kind:slot[1], value};
      }
      if (M.regions.has(this.t)) {
        const region = this.next();
        this.expect(".");
        const type = this.next();
        check(M.types.has(type), "unknown variable type");
        this.expect("[");
        const offset = this.integer();
        let bit = 0;
        if (type === "bit") {
          this.expect(",");
          bit = this.integer();
        }
        this.expect("]");
        const index = this.t === "(" ? this.list() : null;
        return {kind:"variable", region, type, offset, bit, index};
      }
      throw new Error("expected operand");
    }
    tree(min = 1) {
      let left = this.atom();
      while (precedence.get(this.t) >= min) {
        const op = this.next();
        const right = this.tree(precedence.get(op) + (op === "=" ? 0 : 1));
        left = operation(op,left,right);
      }
      return left;
    }
    condition() {
      this.expect("(");
      const val = asOperand(this.tree());
      this.expect(")");
      return val;
    }
    statement() {
      const options = [];
      if (this.match("if")) {
        const args = [this.condition(), this.block()];
        while (this.match("elif")) options.push({letter:"i", args:[this.condition(), this.block()]});
        if (this.match("else")) options.push({letter:"e", args:[this.block()]});
        return native("if", args, options);
      }
      if (this.match("switch")) {
        const value = this.condition();
        this.expect("{");
        while (this.match("case"))
          options.push({letter:"c", args:[asOperand(this.tree()), this.block()]});
        if (this.match("default")) options.push({letter:"d", args:[this.block()]});
        this.expect("}");
        return native("switch", [value], options);
      }
      let stmt;
      if (this.match("@")) {
        stmt = {kind:"call", id:this.integer(), args:this.list()};
      } else if (M.names.has(this.t)) {
        const name = this.next(), args = this.list();
        while (this.match("-")) {
          check(/^[A-Za-z]$/.test(this.t), "expected option letter");
          options.push({letter:this.next(), args:this.list()});
        }
        stmt = native(name, args, options);
      } else {
        stmt = expression(this.tree());
      }
      this.expect(";");
      return stmt;
    }
    block() {
      this.expect("{");
      const body = [];
      while (this.t !== "}") body.push(this.statement());
      this.expect("}");
      return {kind:"block", body};
    }
    parse() {
      if (this.match("main")) {
        this.locals = 0;
        const block = this.block();
        check(!this.t, "trailing source");
        return {id:null, locals:0, block};
      }
      this.expect("proc");
      const id = this.integer();
      this.locals = this.match("locals") ? this.integer() : 0;
      const block = this.block();
      check(!this.t, "trailing source");
      return {id, locals:this.locals, block};
    }
  }
  function parse(source) {
    const parser = new Parser(source);
    try { return parser.parse(); }
    catch (err) {
      const lines = source.slice(0, parser.pos).split("\n");
      throw new Error(lines.length + ":" + (lines.at(-1).length + 1) + " " + err.message);
    }
  }

  const hex = n => "0x" + n.toString(16);
  function print(proc) {
    function args(xs, indent) {
      return "(" + xs.map(x => render(x, indent)).join(", ") + ")";
    }
    function control(x, indent) {
      const isIf = x.name === "if";
      const lead = x.name + " " + args([x.args[0]], indent);
      check(x.args.length === (isIf ? 2 : 1), "control argument count");
      if (isIf) check(x.args[1].kind === "block", "missing then block");
      let out = lead + " " + (isIf ? render(x.args[1], indent) : "{");
      let last = false;
      const inner = isIf ? indent : indent + "  ";
      for (const option of x.options) {
        const {letter, args:values} = option;
        check(!last, "trailing branch");
        last = letter === (isIf ? "e" : "d");
        check(last || letter === (isIf ? "i" : "c"), "unsupported branch");
        check(values.length === (last ? 1 : 2) && values.at(-1).kind === "block", "branch shape");
        if (isIf) out += last ? " else " : " elif " + args([values[0]], inner) + " ";
        else out += "\n" + inner + (last ? "default " : "case " + render(values[0],inner) + " ");
        out += render(values.at(-1), inner);
      }
      return out + (isIf ? "" : "\n" + indent + "}");
    }
    function statement(x, indent) {
      if (x.kind === "expr") return render(x.tree, indent) + ";";
      if (x.kind === "call") return "@" + x.id + args(x.args, indent) + ";";
      if (x.name === "if" || x.name === "switch") return control(x, indent);
      return x.name + args(x.args, indent) +
        x.options.map(o => " -" + o.letter + args(o.args, indent)).join("") + ";";
    }
    function render(x, indent, min = 0) {
      const v = x.value;
      switch (x.kind) {
        case "block": {
          if (!x.body.length) return "{}";
          const inner = indent + "  ";
          const body = x.body.map(stmt => inner + statement(stmt, inner)).join("\n");
          return "{\n" + body + "\n" + indent + "}";
        }
        case "number": return String(v);
        case "key": return "key(" + hex(v) + ")";
        case "text": case "ref": return x.kind + "(" + v + ")";
        case "arg": case "local": return x.kind + v;
        case "string": return JSON.stringify(v);
        case "variable": return x.region + "." + x.type + "[" + hex(x.offset) +
          (x.type === "bit" ? ", " + x.bit : "") + "]" + (x.index ? args(x.index,indent) : "");
        case "expr": return "expr(" + render(x.tree, indent) + ")";
        case "operation": {
          if (!x.left) {
            const symbol = x.op === "neg" ? "-" : x.op;
            return symbol + "(" + render(x.right, indent) + ")";
          }
          const p = precedence.get(x.op), rtl = x.op === "=";
          const text = render(x.left, indent, p + Number(rtl)) + " " + x.op + " " +
                       render(x.right, indent, p + Number(!rtl));
          return p < min ? "(" + text + ")" : text;
        }
        default: throw new Error("unprintable operand");
      }
    }
    if (proc.id === null) return "main " + render(proc.block, "");
    return "proc " + proc.id + (proc.locals ? " locals " + proc.locals : "") +
           " " + render(proc.block, "");
  }
  return {parse, print};
})(typeof module === "undefined" ? GclModel : require("./model"));
if (typeof module !== "undefined") module.exports = GclSource;
