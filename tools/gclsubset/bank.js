// Node only. Access the local U33J image read-only and return separate sections.
"use strict";
const fs = require("node:fs");
const {check, range} = require("./model");

function readBank(path) {
  const fd = fs.openSync(path, "r");
  try {
    function read(pos, n) {
      const b = Buffer.alloc(n);
      check(fs.readSync(fd, b, 0, n, pos) === n, "short image read");
      return b;
    }
    check(read(0xac, 4).toString("ascii") === "U33J", "expected U33J image");
    const table = 0xd5a85c + 4; // gcx.IMAGE - ROM_BASE, plus timestamp
    const window = read(table, 32768 * 4);
    const order = [];
    let n = 0;
    while (n < 32768 && window.readUInt32LE(4*n) !== 0xffffffff) {
      const entry = window.readUInt32LE(4*n);
      if (entry) order.push({id:n+1, locals:entry >>> 24, start:entry & 0xffffff});
      n++;
    }
    check(n < 32768, "missing directory sentinel");
    const directory = window.subarray(0, 4*n + 4);
    const base = table + directory.length;
    const header = base + read(base,4).readUInt32LE();
    const size = read(header,4);
    const body = read(header + 4, range(size.readUInt32LE(),1,0xffffff,"body size"));
    order.sort((a,b) => a.start - b.start);
    // ID 1 is called but its zero word shares the unused representation.
    check(directory.readUInt32LE() === 0 && order.length && order[0].start > 0,
          "expected a leading block at offset zero");
    order.unshift({id:1, locals:0, start:0});
    for (let i = 0; i < order.length; i++) {
      const record = order[i];
      record.end = order[i+1]?.start ?? body.length;
      check(record.start < record.end && record.end <= body.length, "overlapping or invalid span");
    }
    const mainHeader = header + 4 + body.length;
    const mainSize = read(mainHeader,4);
    const main = read(mainHeader + 4, range(mainSize.readUInt32LE(),1,0xffffff,"main size"));
    return {directory, slots:n, size, body, order, mainSize, main};
  } finally {
    fs.closeSync(fd);
  }
}

// Link in declaration order. No original offsets, lengths, padding or flags supplied.
function link(slots, units, main) {
  const directory = Buffer.alloc(4 * (range(slots,1,32767,"slots") + 1));
  directory.writeUInt32LE(0xffffffff, 4*slots);
  const used = new Set(), chunks = [];
  let offset = 0;
  for (const {id, locals, bytes} of units) {
    range(id,1,slots,"procedure ID");
    range(locals,0,15,"locals");
    check(!used.has(id), "duplicate ID");
    check(bytes.length > 0, "empty unit");
    check(offset || (id === 1 && locals === 0), "first procedure must be ID 1 with zero locals");
    used.add(id);
    directory.writeUInt32LE(locals * 0x1000000 + offset, 4*(id-1));
    chunks.push(bytes);
    offset = range(offset + bytes.length,1,0xffffff,"bank length");
  }
  check(used.size > 0, "empty bank");
  const size = Buffer.alloc(4);
  size.writeUInt32LE(offset);
  const mainSize = Buffer.alloc(4);
  mainSize.writeUInt32LE(range(main.length,1,0xffffff,"main size"));
  return {directory, size, body:Buffer.concat(chunks), mainSize, main:Buffer.from(main)};
}
module.exports = {readBank, link};
