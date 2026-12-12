// Recursive descent for commands and operands, precedence climbing for expressions.
"use strict";
const GclSource = (M => {
  const {check, precedence, operation, number} = M;
  const expression = tree => ({kind:"expr", tree});
  const native = (name, args, options) => ({kind:"native", name, args, options});

  // Earlier projects missed that 8796 reaches Actor_InitBehaviorFromScript.
  // Accept those three spellings for this helper only. Print canonical names.
  function argumentName(id, name) {
    if (id !== 8796) return name;
    if (name === "unused_width") return "near_range";
    if (name === "unused_depth") return "proximity_range";
    if (name === "unused_proc") return "talk_proc";
    return name;
  }

  class Parser {
    constructor(source, symbols, marks) {
      this.symbols = symbols;
      this.queries = new WeakSet();
      this.pending = new WeakMap();
      this.marks = marks;
      this.source = source;
      this.lex = /\s+|#[^\n]*|"(?:[^"\\\n]|\\.)*"|0x[\da-fA-F]+|\d+|[a-zA-Z_]\w*|==|!=|<<|>>|<=|>=|&&|\|\||./gy;
      this.next();
    }
    next() {
      const previous = this.t;
      this.previousEnd = this.lex.lastIndex;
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
    target() {
      if (/^\d/.test(this.t)) return this.integer();
      const id = this.symbols?.procIds.get(this.t);
      check(id, "unknown procedure '" + this.t + "'");
      this.next();
      return id;
    }
    key() {
      if (/^\d/.test(this.t)) return this.integer();
      if (this.t.startsWith('"')) return M.hash(this.quoted());
      const key = this.symbols?.keys.get(this.t);
      check(key !== undefined, "unknown registry name '" + this.t + "'");
      this.next();
      return key;
    }
    operand() {
      const start = this.pos, tree = this.tree();
      // A naked block decodes to an address. Script_EvalExpression is
      // what executes the block and reads its result, even as a lone leaf.
      const value = tree.kind === "operation" || this.queries.has(tree) ? expression(tree) : tree;
      this.marks?.operands?.set(value, {start, end:this.previousEnd});
      return value;
    }
    list(labels, id) {
      this.expect("(");
      const args = [];
      if (this.t !== ")") {
        do {
          const label = labels?.[args.length + 1];
          if (label && argumentName(id, this.t) === label && /^\s*:/.test(this.source.slice(this.lex.lastIndex))) {
            this.next();
            this.expect(":");
          }
          args.push(this.operand());
        } while (this.match(","));
      }
      this.expect(")");
      return args;
    }
    call() {
      this.expect("@");
      const id = this.target();
      return {kind:"call", id, args:this.list(this.symbols?.frame(id, "arg"), id)};
    }
    // A registered native result such as Random(limit: 3) is a one-command
    // value block. Each named field emits its own one-argument option packet.
    query() {
      const args = [{kind:"key", value:this.key()}], options = [];
      this.expect("(");
      if (this.t !== ")") {
        do {
          if (/^[a-zA-Z_]/.test(this.t) && /^\s*:/.test(this.source.slice(this.lex.lastIndex))) {
            const label = this.next();
            this.expect(":");
            const letter = this.symbols.letter("command", args, label);
            check(letter, "unknown query option " + label);
            options.push({letter, args:[this.operand()]});
          } else {
            check(!options.length, "positional argument after a query option");
            args.push(this.operand());
          }
        } while (this.match(","));
      }
      this.expect(")");
      return native("command", args, options);
    }
    literal(start) {
      const end = this.lex.lastIndex, negative = start !== this.pos;
      const operand = number((negative ? -1 : 1) * this.integer());
      // Token offsets, not argument boundaries: leave parentheses and comments
      // intact. A comment between a sign and its digits cannot be one span.
      if (this.marks && !(negative && this.source.slice(start,end).includes("#"))) {
        this.marks.literals ??= new WeakMap();
        this.marks.literals.set(operand, {start, end});
      }
      return operand;
    }
    atom() {
      const start = this.pos, x = this.leaf();
      if (this.marks?.leaves && !this.marks.leaves.has(x)) this.marks.leaves.set(x, start);
      return x;
    }
    leaf() {
      const start = this.pos;
      if (this.t === "{") return this.block();
      if (this.t === "@" || (/^[A-Z]/.test(this.t) && this.symbols?.keys.has(this.t))) {
        const stmt = this.t === "@" ? this.call() : this.query();
        if (this.marks) this.marks.push({pos:start, stmt});
        const block = {kind:"block", body:[stmt]};
        this.queries.add(block);
        return block;
      }
      if (this.match("(")) {
        const tree = this.tree();
        this.expect(")");
        return tree;
      }
      if (this.match("-")) {
        if (/^\d/.test(this.t)) return this.literal(start);
        return operation("neg",null,this.atom());
      }
      if (this.t === "!" || this.t === "~") return operation(this.next(),null,this.atom());
      if (/^\d/.test(this.t)) return this.literal(start);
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
        const start = this.pos, numericKey = kind === "key" && /^\d/.test(this.t);
        const value = kind === "key" ? this.key() : kind === "ref" ? this.target() : this.integer();
        const node = {kind, value};
        if (numericKey) this.marks?.keyLiterals?.set(node, {start, end:this.previousEnd});
        if (kind === "ref") this.marks?.refLiterals?.set(node, {start, end:this.previousEnd});
        this.expect(")");
        return node;
      }
      if (this.match("$")) {
        const field = this.symbols?.addresses.get(this.t);
        check(field, "unknown variable $" + this.t);
        check(this.symbols.field(field, this.id) === this.t, "out-of-scope variable $" + this.t);
        this.next();
        if (!field.index) return {...field};
        this.expect("[");
        const index = this.operand();
        this.expect("]");
        return {...field, index:[field.index[0], index]};
      }
      if (this.t === "arg" || this.t === "callback") {
        const prefix = this.next();
        check(this.symbols, "unknown " + prefix + " name");
        this.expect(".");
        const node = {kind:"arg", value:0};
        this.pending.set(node, {prefix, name:argumentName(prefix === "arg" ? this.id : null, this.next()), pos:start});
        return node;
      }
      if (this.match("local")) {
        const names = this.symbols?.frame(this.id, "local");
        this.expect(".");
        const slot = names && Object.keys(names).find(i => names[i] === this.t);
        check(slot, "unknown local name '" + this.t + "'");
        this.next();
        check(Number(slot) <= this.locals, "local exceeds frame size");
        return {kind:"local", value:Number(slot)};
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
      const val = this.operand();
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
          options.push({letter:"c", args:[this.operand(), this.block()]});
        if (this.match("default")) options.push({letter:"d", args:[this.block()]});
        this.expect("}");
        return native("switch", [value], options);
      }
      let stmt;
      if (this.t === "@") {
        stmt = this.call();
      } else if (M.names.has(this.t)) {
        const name = this.next();
        let args;
        if ((name === "command" || name === "chara") && this.t !== "(") {
          const key = this.key();
          args = [{kind:"key", value:key}, ...this.list()];
        } else {
          args = this.list();
        }
        while (this.match("-")) {
          const letter = this.symbols ? this.symbols.letter(name, args, this.t) : this.t;
          check(letter && /^[A-Za-z]$/.test(letter), "unknown option -" + this.t + " for " + name);
          this.next();
          options.push({letter, args:this.list(this.symbols?.vector(name, args, letter))});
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
      while (this.t !== "}") {
        const pos = this.pos;
        const stmt = this.statement();
        if (this.marks) this.marks.push({pos, end:this.previousEnd, stmt});
        body.push(stmt);
      }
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
      const id = this.id = this.integer();
      if (this.symbols && !["locals", "{"].includes(this.t)) {
        check(this.symbols.procIds.get(this.t) === id, "name does not identify procedure " + id);
        this.next();
      }
      this.locals = this.match("locals") ? this.integer() : 0;
      const block = this.block();
      check(!this.t, "trailing source");
      return {id, locals:this.locals, block};
    }
  }
  function parse(source, symbols, marks) {
    const parser = new Parser(source, symbols, marks);
    try {
      const proc = parser.parse();
      symbols?.resolve(proc, parser.pending);
      return proc;
    } catch (err) {
      const lines = source.slice(0, err.pos ?? parser.pos).split("\n");
      throw new Error(lines.length + ":" + (lines.at(-1).length + 1) + " " + err.message);
    }
  }

  const hex = n => "0x" + n.toString(16);
  function print(proc, symbols) {
    const slots = symbols?.resolve(proc);
    const target = id => symbols?.procs[id]?.name || id;
    const key = value => symbols?.registry[value]?.name || hex(value);
    function operand(x, indent) {
      // A binary or unary tree in an operand already emits an expression packet.
      if (symbols && x.kind === "expr" && x.tree.kind === "operation") return render(x.tree, indent);
      if (symbols && x.kind === "expr" && x.tree.kind === "block" && x.tree.body.length === 1) {
        const inline = singleResult(x.tree.body[0], indent);
        if (inline) return inline;
      }
      return render(x, indent);
    }
    function args(xs, indent, labels, vector = false) {
      const parts = xs.map((x, i) => {
        const label = labels?.[i + 1];
        return (label ? label + ": " : "") + operand(x, indent);
      });
      // Keep each named slot on its own line for large native argument lists
      // such as the destination callbacks and unlock flags on both maps.
      const inline = parts.join(", ");
      if (vector && labels && parts.length >= 5 && inline.length > 96 && !inline.includes("\n")) {
        const next = "\n" + indent + "  ";
        return "(" + next + parts.join("," + next) + "\n" + indent + ")";
      }
      return "(" + inline + ")";
    }
    function control(x, indent) {
      const isIf = x.name === "if";
      const condition = value => "(" + operand(value, indent) + ")";
      const lead = x.name + " " + condition(x.args[0]);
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
        if (isIf) out += last ? " else " : " elif " + condition(values[0]) + " ";
        else out += "\n" + inner + (last ? "default " : "case " + operand(values[0],inner) + " ");
        out += render(values.at(-1), inner);
      }
      return out + (isIf ? "" : "\n" + indent + "}");
    }
    function statement(x, indent) {
      if (x.kind === "expr") {
        const text = render(x.tree, indent);
        return (text.startsWith("@") ? "(" + text + ")" : text) + ";";
      }
      if (x.kind === "call")
        return "@" + target(x.id) + args(x.args, indent, symbols?.frame(x.id, "arg")) + ";";
      if (x.name === "if" || x.name === "switch") return control(x, indent);
      const named = symbols && ["chara", "command"].includes(x.name) && x.args[0]?.kind === "key";
      const head = named ? x.name + " " + key(x.args[0].value) + args(x.args.slice(1), indent)
                         : x.name + args(x.args, indent);
      const options = x.options.map(o => {
        const name = symbols ? symbols.keyword(x.name, x.args, o.letter) : o.letter;
        return "-" + name + args(o.args, indent, symbols?.vector(x.name, x.args, o.letter), true);
      });
      if (symbols && options.length > 1 && (head + options.join(" ")).length + indent.length > 104) {
        return head + options.map(t => "\n" + indent + "  " + t.replaceAll("\n", "\n  ")).join("") + ";";
      }
      return [head, ...options].join(" ") + ";";
    }
    function singleResult(stmt, indent) {
      if (symbols.note(stmt)) return null;
      if (stmt.kind === "call") return statement(stmt, indent).slice(0,-1);
      if (stmt.name !== "command" || stmt.args[0]?.kind !== "key" ||
          !stmt.options.every(o => o.args.length === 1)) return null;
      const name = key(stmt.args[0].value);
      if (!/^[A-Z]/.test(name)) return null;
      const values = stmt.args.slice(1).map(x => operand(x, indent));
      for (const opt of stmt.options) {
        const label = symbols.keyword(stmt.name, stmt.args, opt.letter);
        values.push(label + ": " + operand(opt.args[0], indent));
      }
      return name + "(" + values.join(", ") + ")";
    }
    function render(x, indent, min = 0, result=false) {
      const v = x.value;
      switch (x.kind) {
        case "block": {
          if (!x.body.length) return "{}";
          // Only execution in a value context can be printed as a query.
          // Deferred callbacks and branch bodies retain explicit braces.
          if (result && symbols && x.body.length === 1) {
            const inline = singleResult(x.body[0], indent);
            if (inline) return inline;
          }
          const inner = indent + "  ";
          const body = x.body.map(stmt =>
            inner + statement(stmt, inner) + (symbols ? symbols.note(stmt) : "")).join("\n");
          return "{\n" + body + "\n" + indent + "}";
        }
        case "number": return String(v);
        case "key": return "key(" + hex(v) + ")";
        case "text": return "text(" + v + ")";
        case "ref": return "ref(" + target(v) + ")";
        case "arg": case "local": {
          const label = slots?.get(x);
          return label ? label.prefix + "." + label.name : x.kind + v;
        }
        case "string": return JSON.stringify(v);
        case "variable": {
          const name = symbols?.field(x, proc.id);
          if (name) return "$" + name + (x.index ? "[" + operand(x.index[1], indent) + "]" : "");
          return x.region + "." + x.type + "[" + hex(x.offset) +
            (x.type === "bit" ? ", " + x.bit : "") + "]" + (x.index ? args(x.index,indent) : "");
        }
        case "expr": return "expr(" + render(x.tree, indent, 0, true) + ")";
        case "operation": {
          if (!x.left) {
            const symbol = x.op === "neg" ? "-" : x.op;
            return symbol + "(" + render(x.right, indent, 0, true) + ")";
          }
          const p = precedence.get(x.op), rtl = x.op === "=";
          const text = render(x.left, indent, p + Number(rtl), true) + " " + x.op + " " +
                       render(x.right, indent, p + Number(!rtl), true);
          return p < min ? "(" + text + ")" : text;
        }
        default: throw new Error("unprintable operand");
      }
    }
    if (proc.id === null) return "main " + render(proc.block, "");
    const name = symbols?.procs[proc.id]?.name;
    return "proc " + proc.id + (name ? " " + name : "") + (proc.locals ? " locals " + proc.locals : "") +
           " " + render(proc.block, "");
  }
  return {parse, print};
})(typeof module === "undefined" ? GclModel : require("./model"));
if (typeof module !== "undefined") module.exports = GclSource;
