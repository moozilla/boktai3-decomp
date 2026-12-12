// Text-only stdin inspector for a single user-authored procedure or main block.
"use strict";
const fs = require("node:fs");
const {parse,print} = require("./source");
const {compile} = require("./encode");
const {decode} = require("./decode");
const {check} = require("./model");

try {
  const ast = parse(fs.readFileSync(0,"utf8"));
  const bytes = Buffer.from(compile(ast));
  const source = print(decode(bytes,ast.id,ast.locals));
  check(bytes.equals(compile(parse(source))),"round-trip mismatch");
  console.log(source);
  console.log(bytes.length + " bytes");
  console.log(bytes.toString("hex").match(/../g).join(" "));
} catch (err) {
  console.error(err.message);
  process.exitCode = 1;
}
