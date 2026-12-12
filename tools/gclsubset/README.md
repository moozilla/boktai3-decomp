# GCL subset compiler

A small experimental source language for Boktai 3 U33J. The same JavaScript compiler runs in Node and in the offline lab. It accepts one complete procedure or main block, builds a typed syntax tree and emits VM packets. A separate reader reconstructs source. There is no byte directive, passthrough operand, stored packet width or embedded game data.

## Run

From this directory with Node 19.7 or a recent Node with full ICU and EUC-JP support. No package install or generated files are needed.

~~~sh
nice -n 19 node test.js
printf '%s\n' 'proc 42 { eval(62); @7(arg0); }' | nice -n 19 node cli.js
nice -n 19 node test_lab.js
ROM="$(git rev-parse --show-toplevel)/baserom.gba"
nice -n 19 node audit.js "$ROM"
nice -n 19 node test_edit.js "$ROM"
~~~

`tools/test_all.py` runs all of these through `test_gclsubset.mjs`; the ROM audit is skipped when `baserom.gba` is absent. The audit is the strong check: every one of the 5,615 procedures, the main block and the relinked directory recompile from printed source to the ROM's exact bytes.

The first two commands work independently of the report. The optional page smoke test exercises the scripts with minimal stand-ins for controls. The last two require the local Japanese game image. They open it read-only, print aggregate results and never create extracted scripts, patches or images. The audit checks the cartridge code and assumes the repository's original image, without a full-file digest check.

The CLI reads one source unit from standard input and prints normalized source, byte count and hex for that unit. It does not read a game file. Open the adjacent `index.html` for a live editor. Keep the files together for offline use.

## Authoring

Synthetic example with a variable, a call, a native command and two kinds of block.

~~~text
proc 42 locals 1 {
  local1 = arg1 + 3 * 2;
  if (local1 > 80) {
    @7(local1);
  } elif (arg2) {
    command(key("demo")) -p(4, -3, 100) -e({ @5(ref(3)); });
  } else {
    r708.bit[0x34, 1](8, arg1) = 1;
  }
}
~~~

Values are symbolic where the encoding distinguishes roles. For example, 7 is an integer, key(7) is a 16-bit hash, ref(7) is a procedure reference, text(7) is a bank index and @7() calls a procedure. The native command call(7) has a different encoding. arg0 reads the current VM result. Inline block values in expressions execute and supply a result according to Script_EvalExpression. No execution occurs here.

~~~text
unit      ::= "main" block | "proc" uint ["locals" uint] block
block     ::= "{" statement* "}"
statement ::= "@" uint args ";"
            | name args ("-" letter args)* ";"
            | expression ";"
            | "if" "(" expression ")" block
              ("elif" "(" expression ")" block)* ["else" block]
            | "switch" "(" expression ")" "{"
              ("case" expression block)* ["default" block] "}"
args      ::= "(" [expression ("," expression)*] ")"
atom      ::= uint | "-" uint | string | argN | localN | variable | block
            | "key" "(" (uint | string) ")" | ("ref" | "text") "(" uint ")"
            | "expr" "(" expression ")" | "(" expression ")"
variable  ::= region "." ("word" | "byte" | "key" | "int") "[" uint "]" [index]
            | region "." "bit" "[" uint "," uint "]" [index]
index     ::= "(" expression "," expression ")"
region    ::= "gs" | "r708" | "r700"
name      ::= eval | call | return | print | mesg | chara | trap | load
            | map | restart | command
~~~

Use decimal or lowercase 0x-prefixed hexadecimal integers. Strings use JSON double quotes and escapes. A # comment runs to newline. Option letters are single ASCII letters. Repeats, case, order and empty option lists matter. The control forms lower to native if and switch with positional arguments and ordered i/e or c/d options.

Expressions use atoms with these operators, lowest precedence first.

~~~text
=                  right associative, local or variable on the left
||
&&
|
^
&
== !=
< <= > >=
<< >>
+ -
* / %
- ! ~              prefix
~~~

Other binary operations associate left. An expression statement always emits one expression packet. Inside an argument, condition or index, an operator tree automatically becomes an expression packet. Use expr(x) to require a packet even for a leaf or to nest one. Parentheses alone just group. A minus immediately before a numeric token makes a signed literal. Write -(3) to emit unary negation instead. The VM uses postfix evaluation, including both operands for logical operations. No constant folding or algebraic rewriting occurs. Canonical printing shows expression wrappers in operand positions, decimal integers and numeric hashes even when the author used names.

## Interfaces

~~~js
const {parse, print} = require("./source");
const {compile} = require("./encode");
const {decode} = require("./decode");
const proc = parse("proc 42 { eval(63); @7(arg0); }");
const code = compile(proc);            // Uint8Array of one complete block
const fresh = decode(code, proc.id, proc.locals);
console.log(print(fresh));
~~~

- model.js holds the vocabulary, operator precedence, EUC-JP mapping and name hash.
- source.js supplies the parser and canonical printer. Use compile(parse(source)) for full validation. The encoder expects ASTs produced by this front end.
- encode.js measures children before emitting their parents. decode.js uses a bounded cursor per packet. The two sides share vocabulary, with separate length and value algorithms.
- bank.js supplies readBank(path) and link(slots, units, mainBytes). Each unit has id, locals and bytes. List units in desired physical order, beginning with ID 1 and zero locals. Pass the largest declared ID for this bank. The linker creates fresh section buffers with no gaps in the body. There is no ROM writer.
- audit.js compares each recompiled block and declaration, excludes failures before counting nested nodes and skips linking if any procedure fails. Main or linked-section errors fail the command. test_edit.js tries one reversible in-memory edit.
- inspect.js interprets synthetic byte spans for the page. lab.js handles controls. test.js and test_lab.js cover language, layout and UI logic independently of the ROM.

## Exact boundaries

- Procedure IDs and ref values 1–32767. Local count 0–15, local slots 1 through that count, arg0 through arg270. Direct calls accept at most 16 arguments. Main has zero locals. Native routine signatures, actual argument availability, dynamic targets and all frame lifetimes remain unchecked.
- Integer range −2147483648 through 2147483647. Shortest encoding wins in priority order of immediate −1…62, byte 63…255, signed 16-bit, then signed 32-bit. Overlong numeric forms are rejected. Hashes, text indices and descriptor offsets are unsigned 16-bit. Bit index 0–7. Types word, byte, bit, key, int map to 1, 2, 4, 6, 9. Region nibbles r708, r700, gs map to 0, 1, 8. Indexed variables take a count and an index. Bounds and storage validity are outside this tool.
- Inline strings use a one-byte size including one final NUL. At most 254 encoded bytes, no embedded NUL. Encoding inverts the platform EUC-JP decoder over nonzero ASCII, halfwidth kana and two-byte plane pairs. First spelling wins. Three-byte plane, undecodable and noncanonical encodings fail. key("name") rotates a 16-bit accumulator left five bits and adds each encoded byte modulo 65536. Hash collisions cannot recover names.
- Expression stack limit eight. Unary forms emit a dummy zero left operand. Unknown operators, including VM operation 23, and irregular stacks fail. Native positional byte counts use up to 15 bits. Other packet lengths use up to 24 bits. Shortest headers only. Procedure body and main are each limited to 0xffffff bytes by the bank tool. Deeply recursive or oversized hostile inputs can exceed JS resource limits. The editor caps input at 4096 characters.
- This dialect covers the observed packets in the audited spans. It omits other VM tags, implicit name resolution, type checking against handlers, the external text codec, GCX container serialization and runtime safety checks. Byte equality does not recover original source spelling or prove that an edit can run.
