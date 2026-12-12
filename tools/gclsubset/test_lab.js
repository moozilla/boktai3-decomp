// Optional page smoke check. Leaf nodes only, no browser or DOM dependency.
"use strict";
const fs = require("node:fs");
const vm = require("node:vm");
const path = require("node:path");
const assert = require("node:assert/strict");

const base = __dirname;
const html = fs.readFileSync(path.join(base,"index.html"),"utf8");
class Leaf {
  constructor() { this.children = []; }
  append(...children) { this.children.push(...children); }
  replaceChildren() { this.children = []; }
  setAttribute(name,value) { this[name] = value; }
}
const nodes = {};
for (const m of html.matchAll(/ id="(\w+)"/g)) {
  assert(!nodes[m[1]]);
  nodes[m[1]] = new Leaf();
}
nodes.source.value = html.match(/<textarea[^>]*>([\s\S]*?)<\/textarea>/)[1];
nodes.hint.textContent = html.match(/<p id="hint">(.*?)<\/p>/)[1];
nodes.examples.children = Array.from(html.match(/id="examples"[^>]*>(.*?)<\/div>/s)[1]
  .matchAll(/<button/g), () => new Leaf());
const document = {getElementById:id=>nodes[id],createElement:()=>new Leaf()};
const context = vm.createContext({document,TextDecoder});
for (const m of html.matchAll(/<script src="([^"]+)"><\/script>/g)) {
  assert(/^[a-z_]+[.]js$/.test(m[1]));
  vm.runInContext(fs.readFileSync(path.join(base,m[1]),"utf8"), context);
}

assert.equal(nodes.size.textContent,"13 bytes");
nodes.edit.onclick();
assert.equal(nodes.size.textContent,"15 bytes");
nodes.reset.onclick();
assert.equal(nodes.size.textContent,"13 bytes");
assert.equal(nodes.examples.children.length,4);
for (const tab of nodes.examples.children) {
  tab.onclick();
  assert(nodes.error.hidden, nodes.error.textContent);
  const groups = nodes.bytes.children;
  const size = groups.reduce((n,group)=>n+group.children[1].textContent.split(" ").length,0);
  assert.equal(nodes.size.textContent,size+" bytes");
  groups.at(-1).onclick();
  assert(nodes.label.textContent.startsWith("Offset " + (size-1) + " "));
  nodes.textTab.onclick();
  assert(nodes.readback.textContent.startsWith("proc 42"));
  nodes.byteTab.onclick();
  assert(!nodes.bytes.hidden);
}
nodes.source.value = "main { invalid(); }";
nodes.source.oninput();
assert(!nodes.error.hidden);
assert(!nodes.bytes.children.length);
nodes.reset.onclick();
assert(nodes.error.hidden);
console.log("ok page scripts, four examples, width edit, spans, readback and invalid input");
