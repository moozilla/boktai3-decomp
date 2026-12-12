/* Read a local Storymap payload without executing any code from the file. */
"use strict";
const fs = require("node:fs");
const zlib = require("node:zlib");
const {Graph,hex,STORY} = require("./engine.js");

const usage = `node tools/storymap/query.cjs FILE [COMMAND]
FILE is a locally generated HTML page or JSON index.
  summary                         counts and available checkpoint IDs (default)
  proc ID                         sites in a procedure, using its one-based call ID
  field KEY                       readers and potential writers of a typed field
  routes HEX_ADDRESS [CHECKPOINT] ranked scene routes to a packet
  compare CHECKPOINT CHECKPOINT   changed fields and local predicate results
  trace HEX_ADDRESS CHECKPOINT    possible consequences of a test
Addresses are hexadecimal ROM packet addresses. Use exact checkpoint IDs.
The JSON output contains local evidence. Keep it private.`;

function load(file) {
  const text=fs.readFileSync(file,"utf8").trimStart();
  if (text.startsWith("{")) return JSON.parse(text);
  const payload=/<script id="payload" type="application\/octet-stream">([^<]+)<\/script>/.exec(text);
  if (!payload) throw Error("Expected a Storymap page or JSON index.");
  return JSON.parse(zlib.gunzipSync(Buffer.from(payload[1],"base64")));
}

function query(g, command="summary", ...args) {
  const {rows,data}=g;
  const [first,second]=args;
  const arities={summary:[0],proc:[1],field:[1],routes:[1,2],compare:[2],trace:[2]};
  if (!Object.hasOwn(arities,command) || !arities[command].includes(args.length)) throw Error(usage);
  const snapshot=id=>{
    const save=data.bank.find(s=>s.id===id);
    if (!save) throw Error("Unknown checkpoint. Run summary to list available IDs.");
    return save.values;
  };
  const site=id=>{
    const r=rows[id];
    return {proc:r.p,at:hex(r.at,8),kind:r.kind,packet:r.raw};
  };
  if (command==="summary") {
    return {procedures:Object.keys(data.procs).length,sceneCandidates:Object.keys(data.scenes).length,
      sites:rows.length-1,tests:g.gates.length,fields:Object.keys(data.fields).length,
      checkpoints:data.bank.map(s=>({id:s.id,scene:s.scene,story:s.values[STORY]}))};
  }
  if (command==="proc") {
    if (!Object.hasOwn(data.procs,first)) throw Error("Unknown procedure ID.");
    return (g.byProc.get(+first)||[]).map(id=>{
      const r=rows[id];
      return {...site(id),reads:r.inputs,destination:r.dest,possibleWrites:r.effects?.map(e=>e.dest),
        guards:r.guards?.map(k=>({at:site(Math.abs(k)).at,required:k>0})),
        returnsToBypass:r.stops?.map(i=>site(i).at),optionOwner:r.trigger && site(r.trigger).at};
    });
  }
  if (command==="field") {
    if (!Object.hasOwn(data.fields,first)) throw Error("Unknown typed field key.");
    return {key:first,metadata:data.fields[first],reads:(g.reads.get(first)||[]).map(site),
      possibleWriters:(g.writes.get(first)||[]).map(site)};
  }
  if (command==="compare") {
    const a=snapshot(first), b=snapshot(second);
    const diff=g.compare(a,b);
    return {a:first,b:second,changed:diff.changed.map(key=>({key,a:a[key],b:b[key]})),
      flipped:diff.flipped.map(i=>({...site(i),a:g.gate(i,a),b:g.gate(i,b)})),
      knownOnOneSide:diff.resolved.length,unknownOnBoth:diff.unknown.length};
  }
  const id=g.address.get(first.toUpperCase().replace(/^0X/,""));
  if (!id) throw Error("Unknown packet address. Use proc to list addresses.");
  const values=second===undefined ? {} : snapshot(second);
  if (command==="routes") {
    const {count,truncated,paths}=g.routes(id,values);
    return {found:count,truncated,examples:paths.map(p=>({blocked:p.blocked,uncertain:p.uncertain,
      steps:p.steps.map(s=>({...site(s.id),edge:s.kind,guard:s.guarded}))}))};
  }
  if (rows[id].kind!=="test") throw Error("Trace requires a test packet.");
  const trace=g.ripple(id,values);
  return {test:site(id),checkpoint:second,ifReached:g.gate(id,values),available:g.available(rows[id],values),
    truncated:trace.truncated,possibleEffects:trace.effects.map(e=>({...site(e.id),links:e.links,
      trail:e.path.map(h=>({at:site(h.id).at,link:h.link,uncertain:h.uncertain,
        field:h.dest,before:h.before,after:h.value,via:h.via && site(h.via).at}))}))};
}

if (require.main===module) {
  const [file,...args]=process.argv.slice(2);
  try {
    if (!file || file==="--help") console.log(usage);
    else console.log(JSON.stringify(query(new Graph(load(file)),...args),null,2));
  } catch (error) {
    console.error(error.message);
    process.exitCode=1;
  }
}
module.exports={load,query};
