// Byte ranges for the offline inspector. Walk the newly compiled stream.
"use strict";
const GclInspect = ((M,D) => {
  function inspect(bytes) {
    const rows = [];
    const span = (start,end,label,note) => {
      if (end > start) rows.push({start,end,label,note});
    };
    const r = new D.Reader(bytes);
    const block = r.packet(8);
    r.done();
    span(0,block.p,"Block", (block.end-block.p) + " payload bytes including the block stop.");
    while (block.peek()) {
      const start = block.p, kind = block.peek() >> 4;
      const item = block.packet(kind);
      const label = {3:"Expression",6:"Native",7:"Call"}[kind];
      span(start,item.p,label,(item.end-item.p) + " bytes follow this packet header.");
      if (kind === 3) {
        while (item.peek() !== 160) {
          const pos = item.p;
          if ((item.peek() & 224) === 160) {
            const op = M.operators[item.read() & 31];
            span(pos,item.p,"Apply " + op,"Pop two slots and leave one result.");
          } else {
            const x = item.value();
            span(pos,item.p,"Push " + x.kind,"Push the decoded operand onto the expression stack.");
          }
        }
        span(item.p,item.end,"Result","End the expression and return the top value.");
        continue;
      }
      const id = item.le(2);
      span(item.p-2,item.p,kind === 6 ? M.commands.get(id) : "@" + id,
           kind === 6 ? "Native name hash in little-endian order." : "One-based procedure ID, little-endian.");
      let args;
      if (kind === 6) {
        const pos = item.p, high = item.read();
        const size = high < 128 ? high : ((high & 127) << 8 | item.read());
        span(pos,item.p,"Arg size",size + " positional bytes before options.");
        args = item.take(size);
      } else args = item.take(item.end-item.p-1);
      while (args.p < args.end) {
        const pos = args.p, x = args.value();
        let name = x.kind, note = "Complete " + name + " operand.";
        if (name === "number") {
          name = String(x.value);
          note = ["","Immediate in −1…62.","Unsigned byte with a type tag.",
                  "Signed 16-bit literal.","","Signed 32-bit literal."][args.p-pos];
        } else if (name === "arg") {
          name += x.value;
          note = x.value ? "Argument of the current procedure." : "Read the current VM result.";
        } else if (name === "block") note = "Nested executable block, including its stop.";
        else if (name === "expr") note = "Nested expression packet, including its result marker.";
        span(pos,args.p,name,note);
      }
      while (item.peek()) {
        const pos = item.p, option = item.packet(5);
        span(pos,item.p,"−" + String.fromCharCode(option.read()),"Keyword packet, including all its values.");
      }
      span(item.p,item.end,"End","End of the " + label.toLowerCase() + " argument stream.");
    }
    span(block.p,block.end,"Stop","End of the outer executable block.");
    return rows;
  }
  return inspect;
})(typeof module === "undefined" ? GclModel : require("./model"),
   typeof module === "undefined" ? GclDecode : require("./decode"));
if (typeof module !== "undefined") module.exports = GclInspect;
