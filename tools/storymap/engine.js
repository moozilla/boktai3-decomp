/* Storymap analysis kernel. No DOM, network, file access or code evaluation. */
"use strict";
const Storymap = (() => {
  const STORY = "r708:0x3c:t1";
  const uniq = items => [...new Set(items)];
  const hex = (n, size=4) => Number(n).toString(16).toUpperCase().padStart(size, "0");
  const truth = x => x == null ? null : !!x;
  const invert = x => x == null ? null : !x;
  const and = xs => xs.includes(false) ? false : xs.includes(null) ? null : true;
  const isField = x => typeof x === "string" && /^(gs|r70[08]):/.test(x);
  const dynamic = k => k.includes("(");
  const storage = k => k.replace(/^([^:]+):([^:]+):/, "$1[$2]:");
  const parts = k => {
    const [region, addr, t] = k.split(":");
    const [offset, bit] = addr.split(".");
    return {region, offset:Number(offset), bit:Number(bit), type:Number(t.slice(1))};
  };
  const limits = k => {
    const t = parts(k).type;
    return t === 4 ? [0,1] : [2,3].includes(t) ? [0,255] :
      [1,6].includes(t) ? [-32768,32767] : t === 8 ? [0,65535] : [-2147483648,2147483647];
  };
  const legal = (k,n) => Number.isInteger(n) && !dynamic(k) &&
    n >= limits(k)[0] && n <= limits(k)[1];

  // Value visible on a subsequent Script_ReadTypedVariable of the same type.
  function stored(k,n) {
    if (n==null || dynamic(k)) return null;
    switch (parts(k).type) {
      case 4: return +!!n;
      case 2: case 3: return n & 255;
      case 1: case 6: return n << 16 >> 16;
      case 8: return n & 65535;
      default: return n|0;
    }
  }

  // An option block runs in a fresh argument frame. Literals still propagate.
  const callArgs = (r,args,values) => r.args.map(x=>evaluate(x,values,r.trigger ? [] : args));

  function literals(x, out=[]) {
    if (typeof x === "number") out.push(x);
    else if (Array.isArray(x)) x.slice(1).forEach(v => literals(v,out));
    return out;
  }
  function fields(x, out=[]) {
    if (isField(x)) out.push(x);
    else if (Array.isArray(x)) x.slice(1).forEach(v => fields(v,out));
    return out;
  }

  // Script_ApplyOperator uses signed 32-bit results and logical right shift.
  // Unknown inputs stay unknown except for decisive boolean operands.
  function evaluate(x, values={}, args=[]) {
    if (typeof x === "number") return x;
    if (isField(x)) return values[x] ?? null;
    if (!Array.isArray(x)) {
      if (/^arg\d+$/.test(x)) return args[+x.slice(3)-1] ?? null;
      return null;
    }
    const [op,left,right] = x;
    if (["?", "index", "="].includes(op)) return null;
    const a = evaluate(left,values,args);
    if (x.length === 2) {
      if (a == null) return null;
      return op === "!" ? +!a : op === "~" ? ~a : op === "-" ? -a|0 : null;
    }
    const b = evaluate(right,values,args);
    if (op === "&&" && (a === 0 || b === 0)) return 0;
    if (op === "||" && (a || b)) return 1;
    if (a == null || b == null) return null;
    switch (op) {
      case "<": return +(a < b);
      case ">": return +(a > b);
      case "<=": return +(a <= b);
      case ">=": return +(a >= b);
      case "==": return +(a === b);
      case "!=": return +(a !== b);
      case "||": case "&&": return +!!(a && b);
      case "+": return (a+b)|0;
      case "-": return (a-b)|0;
      case "*": return Math.imul(a,b);
      case "/": return b ? (a/b)|0 : null;
      case "%": return b ? (a%b)|0 : null;
      case "&": return a & b;
      case "|": return a | b;
      case "^": return a ^ b;
      case ">>": return b>=0 && b<32 ? (a >>> b)|0 : null;
      case "<<": return b>=0 && b<32 ? a << b : null;
      default: return null;
    }
  }

  function readSave(buffer, data) {
    if (buffer.byteLength !== 8192) throw Error("Expected an 8 KiB battery save (.sav).");
    const raw = new Uint8Array(buffer);
    const bytes = raw.map((_, i) => raw[i ^ 7]);
    const d = new DataView(bytes.buffer), u16 = i => d.getUint16(i,true);
    const {copies,sizes,stamp} = data.layout;
    const result = [];
    for (const [copy,blocks] of Object.entries(copies)) {
      const regions = {};
      let valid = true;
      for (const [key,block] of Object.entries(blocks)) {
        const start = block*8, size = sizes[key], end = start+size;
        let xor = 0, sum = 0;
        for (let i=start; i<end; i+=2) { xor ^= u16(i); sum = (sum+u16(i)) & 65535; }
        if (u16(end)!==xor || u16(end+2)!==sum || u16(end+4)!==size || u16(end+6)!==65535) valid = false;
        regions[key] = bytes.slice(start,end);
      }
      if (!valid || d.getUint32(blocks.game*8,true)!==stamp) continue;
      const gs = new Uint8Array([...regions.game,...regions.game2]);
      const banks = {r708:new DataView(regions.vars.buffer), gs:new DataView(gs.buffer)};
      const values = {};
      for (const k in data.fields) {
        if (dynamic(k) || data.fields[k].outputOnly) continue;
        const {region,offset:o,bit,type:t} = parts(k), bank = banks[region];
        const size = [1,6,8].includes(t) ? 2 : t===9 ? 4 : 1;
        if (!bank || o<0 || o+size>bank.byteLength) continue;
        values[k] = t===4 ? (bank.getUint8(o)>>bit)&1 : t===9 ? bank.getInt32(o,true) :
          t===8 ? bank.getUint16(o,true) : size===2 ? bank.getInt16(o,true) : bank.getUint8(o);
      }
      result.push({copy, scene:banks.gs.getUint32(0x5a4,true), values});
    }
    if (!result.length) throw Error("Neither copy passed the three checksums and GCL timestamp.");
    return result;
  }

  function add(map,key,x) {
    if (!map.has(key)) map.set(key,[]);
    map.get(key).push(x);
  }

  class Graph {
    constructor(data) {
      if (data.version !== 1) throw Error("Unsupported Storymap index");
      this.data = data;
      this.rows = data.rows;
      this.byProc = new Map();
      this.reads = new Map();
      this.writes = new Map();
      this.gates = [];
      this.under = new Map();
      this.continues = new Map();
      this.incoming = new Map();
      this.events = new Map();
      this.actors = new Map();
      this.beats = new Map();
      this.owners = new Map();
      this.calls = new Map();
      this.address = new Map();
      this.rows.forEach((r,id) => {
        if (!r) return;
        r.id = id;
        delete r.effects; // Derived below, including when reindexing the same model.
        this.address.set(hex(r.at,8),id);
        add(this.byProc,r.p,id);
        const inputs = r.args ? r.args.slice() : [];
        if (r.outputs) {
          // Only the subscript of a destination is an input.
          const ref = inputs[1];
          inputs[1] = Array.isArray(ref) ? ref[2] : null;
          r.effects = r.outputs.map((dest,i) => {
            data.fields[dest] ||= {outputOnly:true};
            add(this.writes,dest,id);
            const n=r.key===0x7935 && !Array.isArray(ref) ? evaluate(r.args[i+2]) : null;
            return {dest,value:stored(dest,n),native:true};
          });
        }
        r.inputs = uniq([r.expr,r.value,...inputs,Array.isArray(r.dest) ? r.dest[2] : null]
          .flatMap(x => fields(x)));
        r.inputs.forEach(k => add(this.reads,k,id));
        if (r.kind === "test") {
          this.gates.push(id);
          if (r.inputs.includes(STORY)) {
            for (const n of this.thresholds(r.expr)) this.beat(n).tests.push(id);
          }
        }
        if (r.dest) add(this.writes,Array.isArray(r.dest) ? r.dest[1] : r.dest,id);
        if (r.key!=null) {
          add(this.actors,r.key,id);
          r.family = data.registry[r.key]?.family;
        }
        if (r.event!=null) add(this.events,r.event,id);
        for (const g of r.guards||[]) add(this.under,g,id);
        for (const ret of r.stops||[]) {
          for (const g of this.rows[ret].guards||[]) add(this.continues,-g,id);
        }
        r.edges = [];
        const edge = (to,kind) => {
          if (!data.procs[to]) return;
          const item = {id,to,kind};
          r.edges.push(item);
          add(this.incoming,to,item);
          add(this.calls,r.p,item);
        };
        if (r.call) edge(r.call,"call");
        for (const p of r.inner||[]) edge(p,"expression");
        for (const p of r.refs||[]) {
          const run=r.runs?.find(m=>m.target===p);
          if (run) edge(p,"director");
          if (r.finish===p) edge(p,"on finish");
          else if (!run) edge(p,r.scene===p ? "destination" : "reference");
        }
      });
      this.summarize();
      // Like gclfiles.owners: cross references are potential, stop at another scene.
      for (const p of Object.keys(data.scenes).map(Number)) {
        const todo = new Set([p]);
        for (const q of todo) {
          add(this.owners,q,p);
          for (const {to} of this.calls.get(q)||[]) {
            if (!data.scenes[to] && to!==860) todo.add(to);
          }
        }
      }
    }

    beat(n) {
      if (!this.beats.has(n)) this.beats.set(n,{sets:[],tests:[]});
      return this.beats.get(n);
    }

    thresholds(x, out=new Set()) {
      if (Array.isArray(x)) {
        if (["==","!=","<",">","<=",">="].includes(x[0])) {
          if (x[1]===STORY && Number.isInteger(x[2])) out.add(x[2]);
          if (x[2]===STORY && Number.isInteger(x[1])) out.add(x[1]);
        }
        x.slice(1).forEach(y=>this.thresholds(y,out));
      }
      return out;
    }

    summarize() {
      // Specialize literal calls into storage writes. Keep both packet IDs and
      // the guard status so a conditional helper never looks like a bare store.
      const members = new Map();
      for (const [k,m] of Object.entries(this.data.fields)) {
        if (m.index!=null) members.set(m.family+"#"+m.index,k);
      }
      for (const [pid,ids] of this.byProc) {
        const writes = ids.map(i=>this.rows[i]).filter(r=>r.dest && !r.trigger &&
          (Array.isArray(r.dest) || /^arg\d+$/.test(r.value)));
        if (!writes.length) continue;
        for (const e of this.incoming.get(pid)||[]) {
          if (e.kind!=="call") continue;
          const site = this.rows[e.id], args=site.args.map(x=>evaluate(x));
          for (const w of writes) {
            const valid = this.available(w,{},args);
            if (valid===false) continue;
            const dest = Array.isArray(w.dest) ?
              members.get(w.dest[1]+"#"+evaluate(w.dest[2],{},args)) : w.dest;
            const value = evaluate(w.value,{},args);
            if (!dest || (value==null && !Array.isArray(w.dest) && pid!==875 && pid!==4932)) continue;
            const summary = {dest,value:stored(dest,value),via:w.id,valid,max:pid===875 && dest===STORY};
            (site.effects ||= []).push(summary);
            if (!(this.writes.get(dest)||[]).includes(e.id)) add(this.writes,dest,e.id);
            if (summary.max && value!=null) this.beat(value).sets.push(e.id);
          }
        }
      }
    }

    // Specialization builds a potential writer index. Test the original guard
    // again for this snapshot and frame before reporting an actual state link.
    helperWrites(r,values,args=[]) {
      const frame=callArgs(r,args,values);
      return r.effects.map(w=>{
        const source=this.rows[w.via];
        const valid=this.available(source,values,frame);
        const value=stored(w.dest,evaluate(source.value,values,frame));
        return {...w,valid,value};
      });
    }

    gate(g,values,args=[]) {
      const test = this.rows[Math.abs(g)];
      const value = truth(evaluate(test.expr,values,test.trigger ? [] : args));
      return g<0 ? invert(value) : value;
    }

    available(r,values,args=[]) {
      // A prior return blocks continuation exactly when its enclosing arm runs.
      // Earlier returns in a sequence are already included by the outer list.
      const checks = (r.guards||[]).map(g=>this.gate(g,values,args));
      for (const i of r.stops||[]) {
        checks.push(invert(and((this.rows[i].guards||[]).map(g=>this.gate(g,values,args)))));
      }
      return and(checks);
    }

    compare(a,b) {
      const changed = Object.keys(this.data.fields).filter(k =>
        a[k]!=null && b[k]!=null && a[k]!==b[k]);
      const flipped=[], resolved=[], unknown=[];
      for (const id of this.gates) {
        const x = this.gate(id,a), y = this.gate(id,b);
        if (x===null && y===null) unknown.push(id);
        else if (x===null || y===null) resolved.push(id);
        else if (x!==y) flipped.push(id);
      }
      return {changed,flipped,resolved,unknown};
    }

    // Which individual substitutions from B into A could flip this predicate?
    drivers(id,a,b) {
      const before = this.gate(id,a), after = this.gate(id,b);
      return this.rows[id].inputs.filter(k=>a[k]!=null && b[k]!=null && a[k]!==b[k])
        .map(k=>({key:k, sufficient:before!=null && after!=null && before!==after &&
          this.gate(id,{...a,[k]:b[k]})===after}));
    }

    // A small counterfactual search, with every answer checked by evaluation.
    // Candidates come from comparison boundaries and observed checkpoint values.
    solve(id,values,target=true) {
      const r=this.rows[id], keys=r.inputs.filter(k=>!dynamic(k)).slice(0,8);
      const tryValues=Object.create(values), candidates=[];
      const literalsHere=uniq(literals(r.expr));
      for (const k of keys) {
        const candidatesHere = uniq([
          ...literalsHere.flatMap(n=>[n,n-1,n+1]),
          0,1,...keys.map(key=>values[key]),...this.data.bank.map(s=>s.values[k])
        ]).filter(n=>legal(k,n) && n!==values[k]);
        const distance = n => Math.abs(n-(values[k]??0));
        candidates.push([k,candidatesHere.sort((a,b)=>distance(a)-distance(b)).slice(0,16)]);
      }
      const solutions = [];
      let attempts = 0;
      const visit = (start,left,patch) => {
        if (attempts>=4096 || solutions.length>=8) return;
        if (!left) {
          attempts++;
          if (this.gate(id,tryValues)===target) solutions.push({...patch});
          return;
        }
        for (let i=start;i<=candidates.length-left;i++) {
          const [k,options] = candidates[i];
          for (const n of options) {
            tryValues[k]=patch[k]=n;
            visit(i+1,left-1,patch);
            delete patch[k];
            delete tryValues[k];
            if (attempts>=4096 || solutions.length>=8) return;
          }
        }
      };
      for (let width=0;width<=Math.min(keys.length,3) && !solutions.length;width++) visit(0,width,{});
      return solutions;
    }

    // Bounded reverse search. Keep alternate incoming sites, avoid recursive
    // cycles and scene crossings. References are distinctly weaker than calls.
    routes(id,values,limit=5) {
      const target=this.rows[id], queue=[{p:target.p,steps:[],seen:[target.p]}];
      const expanded=new Map(), paths=[];
      let head=0, truncated=false;
      while (head<queue.length && head<1800 && paths.length<120) {
        const item=queue[head++];
        if (this.data.scenes[item.p]) {
          paths.push(this.score([...item.steps,{id,kind:"target"}],values));
          continue;
        }
        const count=expanded.get(item.p)||0;
        if (item.steps.length>=12 || count>=5) { truncated=true; continue; }
        expanded.set(item.p,count+1);
        for (const edge of this.incoming.get(item.p)||[]) {
          const from=this.rows[edge.id].p;
          if (item.seen.includes(from) || edge.kind==="destination" || !this.owners.has(from)) continue;
          if (queue.length>=6000) { truncated=true; break; }
          queue.push({p:from,steps:[edge,...item.steps],seen:[from,...item.seen]});
        }
      }
      paths.sort((a,b)=>a.score-b.score);
      return {paths:paths.slice(0,limit),count:paths.length,truncated:truncated || head<queue.length};
    }

    score(path,values) {
      let args=[], blocked=0, uncertain=0, refs=0;
      const steps=path.map(edge=>{
        const r=this.rows[edge.id];
        const guarded=this.available(r,values,args);
        if (guarded===false) blocked++;
        if (guarded===null || r.trigger) uncertain++;
        if (["reference","on finish","director"].includes(edge.kind)) refs++;
        const step={...edge,guarded,args};
        // Direct calls carry resolved inputs. Other edges start a fresh frame.
        args = edge.kind==="call" ? callArgs(r,args,values) : [];
        return step;
      });
      return {steps,blocked,uncertain,refs,score:100*blocked+4*refs+2*uncertain+path.length};
    }

    // Propagate one changed decision into calls, then treat each new saved
    // assignment as an independent intervention. Every link retains a witness.
    // This is a slice of potential influence, never a sequential execution.
    ripple(id, values, maxLinks=2) {
      const start=this.rows[id];
      if (start?.kind!=="test" || this.gate(id,values)===null || this.available(start,values)===false) {
        return {effects:[],truncated:false,visited:0};
      }
      const effects=[], queue=[], seen=new Set(), reached=new Set();
      let head=0,truncated=false;
      const enqueue=(next,ctx,link,args=ctx.args) => {
        if (queue.length>=9000 || ctx.path.length>=16) { truncated=true; return; }
        const r=this.rows[next];
        const guard=this.available(r,ctx.values,args);
        if (guard===false) return;
        // Different arguments and saved writes can open different later arms.
        // Keep one example per site for display only (reached).
        const token=JSON.stringify([r.id,args,
          ctx.path.filter(h=>h.link==="state").map(h=>[h.dest,h.value])]);
        if (seen.has(token)) return;
        seen.add(token);
        const uncertain=guard===null || !!r.trigger || ["on finish","reference","director"].includes(link);
        queue.push({id:next,values:ctx.values,args,links:ctx.links,
          path:[...ctx.path,{id:next,link,uncertain}]});
      };
      const branch=(gate,ctx)=>{
        const sign=this.gate(gate,ctx.values,ctx.args)?gate:-gate;
        for (const i of this.under.get(sign)||[]) enqueue(i,ctx,sign>0?"yes arm":"no arm");
        for (const i of this.continues.get(sign)||[]) enqueue(i,ctx,"bypass return");
      };
      branch(id,{values,links:0,args:[],path:[{id,link:"start",uncertain:!!start.trigger || this.available(start,values)!==true}]});
      while (head<queue.length && head<5000) {
        const ctx=queue[head++];
        const r=this.rows[ctx.id];
        const writes = r.outputs ? r.effects :
          r.effects ? this.helperWrites(r,ctx.values,ctx.args).filter(w=>w.valid!==false) :
          isField(r.dest) ? [{dest:r.dest,value:evaluate(r.value,ctx.values,r.trigger ? [] : ctx.args)}] : [];
        if (writes.length || r.family || r.dest || r.event!=null || r.key!=null ||
            ["door","trap","load","mesg"].includes(r.kind)) {
          if (!reached.has(r.id)) {
            effects.push({id:r.id,links:ctx.links,path:ctx.path});
            reached.add(r.id);
          }
        }
        for (const w of writes) {
          if (ctx.links>=maxLinks || w.value==null || w.dest.startsWith("r700")) continue;
          const before=ctx.values[w.dest];
          const value=stored(w.dest,w.value);
          if (before==null || value===before || !legal(w.dest,value)) continue;
          const after=Object.create(ctx.values);
          after[w.dest]=value;
          for (const g of this.reads.get(w.dest)||[]) {
            const test=this.rows[g];
            if (test.kind!=="test" || ctx.path.some(h=>h.id===g)) continue;
            const x=this.gate(g,ctx.values), y=this.gate(g,after);
            if (x==null || y==null || x===y || this.available(test,after)===false) continue;
            const step={id:g,link:"state",dest:w.dest,before,value,via:w.via,uncertain:true};
            const path=[...ctx.path,step];
            if (!reached.has(g)) {
              effects.push({id:g,links:ctx.links+1,path});
              reached.add(g);
            }
            branch(g,{values:after,links:ctx.links+1,path,args:[]});
          }
        }
        // For a test here the enclosing arm already enumerated its children.
        // Expression calls are evaluated even when their result is unknown.
        for (const {to,kind} of r.edges) {
          if (this.data.scenes[to] || [860,875,4932].includes(to)) continue;
          const args=kind==="call" ? callArgs(r,ctx.args,ctx.values) : [];
          for (const next of this.byProc.get(to)||[]) enqueue(next,ctx,kind,args);
        }
      }
      return {effects,truncated:truncated || head<queue.length,visited:seen.size};
    }

    // Find nearby real checkpoints satisfying the most path requirements.
    // Unknown guards remain visible even on the best result.
    checkpoints(route, baseline) {
      const rows=route.steps.map(step=>this.rows[step.id]);
      const fields=uniq(rows.flatMap(r=>[...(r.guards||[]).flatMap(g=>this.rows[Math.abs(g)].inputs),
        ...(r.stops||[]).flatMap(i=>(this.rows[i].guards||[]).flatMap(g=>this.rows[Math.abs(g)].inputs))]));
      const results=this.data.bank.map((s,i)=>{
        const scored=this.score(route.steps,s.values);
        const changes=fields.filter(k=>baseline[k]!=null && s.values[k]!=null && baseline[k]!==s.values[k]);
        const distance=Math.abs((s.values[STORY]??0)-(baseline[STORY]??0));
        const sameScene=+(s.scene===rows[0].p);
        return {i,changes,distance,sameScene,blocked:scored.blocked,uncertain:scored.uncertain};
      });
      return results.sort((a,b)=>a.blocked-b.blocked || a.uncertain-b.uncertain ||
        b.sameScene-a.sameScene || a.changes.length-b.changes.length || a.distance-b.distance);
    }

    downstream(g,depth=5) {
      // Follow a selected arm into callees and typed references. One shortest
      // witness per effect site. Crossing a scene boundary ends the trail.
      const todo=(this.under.get(g)||[]).map(id=>({id,via:[]}));
      const seen=new Set(), sites=new Set(), effects=[];
      let head=0, truncated=false;
      while (head<todo.length && head<4000) {
        const {id,via}=todo[head++], r=this.rows[id];
        if (sites.has(id)) continue;
        sites.add(id);
        if (r.effects || ["chara","event","door","write","trap","mesg","load"].includes(r.kind) ||
            r.key===0x1c64 || r.family) effects.push({id,via});
        for (const edge of r.edges) {
          const {to}=edge;
          if (this.data.scenes[to] || seen.has(to) || to===860 || to===875 || to===4932) continue;
          if (via.length>=depth || todo.length>=8000) { truncated=true; continue; }
          seen.add(to);
          for (const child of this.byProc.get(to)||[]) todo.push({id:child,via:[...via,edge]});
        }
      }
      return {effects,truncated:truncated || head<todo.length};
    }
  }

  return {Graph,evaluate,readSave,limits,legal,hex,uniq,fields,parts,dynamic,storage,STORY};
})();
if (typeof module !== "undefined") module.exports=Storymap;
