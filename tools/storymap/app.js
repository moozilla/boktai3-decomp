"use strict";
const $ = id => document.getElementById(id);
const {Graph,hex,STORY,uniq,storage,evaluate,readSave,limits,legal,dynamic} = Storymap;
const esc = x => String(x??"").replaceAll("&","&amp;").replaceAll("<","&lt;")
  .replaceAll(">","&gt;").replaceAll('"',"&quot;").replaceAll("'","&#39;");
const pretty = x => String(x).replace(/_/g," ").replace(/([a-z])([A-Z])/g,"$1 $2");
const cap = x => x.charAt(0).toUpperCase()+x.slice(1);
const count = x => x.toLocaleString("en-US");
const nOf = (n,label) => count(n)+" "+label+(n===1?"":"s");
const link = (path,label,cls="") => `<a href="#${esc(path)}" class="${cls}">${esc(label)}</a>`;
const pill = (label,cls="") => `<span class="pill ${cls}">${esc(label)}</span>`;
const btn = (action,label,value="",cls="") => `<button data-action="${action}" data-value="${esc(value)}" class="${cls}">${esc(label)}</button>`;
const note = text => `<p class="small">${text}</p>`;
const empty = text => `<div class="empty">${esc(text)}</div>`;
const card = (title,body,extra="") => `<section class="card">${title?`<div class="heading"><h2>${esc(title)}</h2>${extra}</div>`:""}${body}</section>`;
const details = (label,body,open=false) => `<details ${open?"open":""}><summary>${esc(label)}</summary>${body}</details>`;
const columns = (left,right) => `<div class="columns"><div class="stack">${left}</div><div class="stack">${right}</div></div>`;
const row = (path,title,desc="",badge="",end="") => `<a class="row" href="#${esc(path)}">${badge}<span class="grow"><b>${esc(title)}</b>${desc?`<small>${esc(desc)}</small>`:""}</span>${end}<span class="arrow">›</span></a>`;
const options = (items,selected) => items.map(([k,v])=>`<option value="${esc(k)}" ${String(k)===String(selected)?"selected":""}>${esc(v)}</option>`).join("");
const truthName = x => x===null?"?":x?"Yes":"No";
const site = id => "site/"+hex(R[id].at,8);
const proc = p => (D.scenes[p]?"scene/":"proc/")+p;
const field = k => "field/"+k;
const keyName = key => {
  const reg=D.registry[key];
  if (!reg) return "Registry "+hex(key);
  if (reg.label && ["medium","high"].includes(reg.confidence)) return reg.label;
  return pretty(reg.cb.replace(/(_CreateFromScript|_ScriptCreate|FromScript|_Create)$/,""));
};
const roomName = p => {
  const s=D.scenes[p];
  return s ? (s.place==="Unlabeled area" ? "Scene "+p : s.place) : "Procedure "+p;
};
const procName = p => D.scenes[p] ? roomName(p) : D.procs[p]?.name ? cap(pretty(D.procs[p].name)) : "Procedure "+p;
const origin = p => {
  const owners=G.owners.get(p)||[];
  if (owners.length===1) return roomName(owners[0])+" · "+owners[0];
  return owners.length ? nOf(owners.length,"possible scene") : "No scene traced";
};
function fieldName(k) {
  const m=D.fields[k];
  if (!m?.label) return storage(k).split(":")[0]+(dynamic(k)?" [i]":"");
  return cap(m.label.replaceAll("_"," "))+(m.index!=null?" ["+m.index+"]":dynamic(k)?" [i]":"");
}
function expr(x,nested=false) {
  if (D.fields[x]) return fieldName(x);
  if (!Array.isArray(x)) return String(x??"?");
  const [op,l,r]=x;
  if (op==="index") return fieldName(l).replace(/ \[i\]$/,"")+"["+expr(r)+"]";
  if (op==="?") return (/^proc \d+$/.test(l)?procName(+l.slice(5)):l)+"("+x.slice(2).map(v=>expr(v)).join(", ")+")";
  if (x.length===2) return op+expr(l,true);
  const value=expr(l,true)+" "+op+" "+expr(r,true);
  return nested?"("+value+")":value;
}
const typeName = r => r.event!=null ? "Cutscene" : r.effects?.some(e=>e.max) ? "Story" : ({
  test:"Test",write:"Write",call:"Call",door:"Door",chara:"Spawn",command:"Routine",
  trap:"Trap",local:"Eval",computed:"Computed",mesg:"Message",load:"Load"
}[r.kind]||cap(r.kind));
function title(r) {
  if (r.kind==="test") return expr(r.expr);
  if (r.kind==="door") return "To scene "+r.scene+" · entrance "+expr(r.entrance);
  if (r.event!=null) return "Cutscene "+r.event+" · step "+expr(r.step);
  if (r.kind==="write") return expr(r.dest)+" ← "+expr(r.value);
  if (r.call===875) return "Advance story to "+expr(r.args[0]);
  if (r.call===4932 && r.effects?.length===1) return fieldName(r.effects[0].dest)+" ← "+expr(r.args[1]);
  if (r.call) return procName(r.call);
  if (r.family && r.kind==="command") return keyName(r.key)+" spawner";
  if (r.key!=null) return (r.kind==="chara"?"Spawn ":"")+keyName(r.key)+(r.key===0x1c64?" · "+(r.args.find(x=>/^text\d+$/.test(x))||"message"):"");
  if (r.kind==="trap") return "Trap "+(Number.isInteger(r.args[0])?hex(r.args[0]):expr(r.args[0]));
  return r.expr?expr(r.expr):r.raw;
}
let D,G,R,A,B,V,delta,focus,library=[],filtered=[],active=0,saves=[],patch={},lists=[],formulas=[],examples=[];
let previous=[],timer;
const pair = id => [G.gate(id,A.values),G.gate(id,V)];
const flipped = id => {
  const [a,b]=pair(id);
  return a!=null && b!=null && a!==b;
};
const labelPair = id => pair(id).map(truthName).join(" → ");
const at = r => "Proc "+r.p+" · "+hex(r.at,8);
function siteRow(id,context="",short=false) {
  const r=R[id];
  const desc=context || (short? typeName(r)+" · "+(r.call?"proc "+r.call:hex(r.at,8)) :
    origin(r.p)+" · proc "+r.p+(r.trigger?" · option block":""));
  let tail="";
  if (r.kind==="test") tail=pill(labelPair(id),flipped(id)?"b":"");
  return row(site(id),title(r),desc,short?"":pill(typeName(r)),tail);
}
function paged(items,render,size=10,message="No matching sites.") {
  if (!items.length) return empty(message);
  const id=lists.push({items,render,size})-1;
  return `<div id="list${id}">${pageList(id,0)}</div>`;
}
function pageList(id,offset) {
  const {items,render,size}=lists[id];
  const end=Math.min(offset+size,items.length);
  const controls=items.length>size?`<div class="heading spaced"><span class="small">${offset+1}–${end} of ${count(items.length)}</span><span class="line">${offset?btn("page","Previous",id+":"+(offset-size)):""}${end<items.length?btn("page","Next",id+":"+end):""}</span></div>`:"";
  return items.slice(offset,end).map(x=>render(x)).join("")+controls;
}
const siteList = (ids,n=8,msg) => paged(ids,id=>siteRow(id),n,msg);
const sceneRow = p => row(proc(p),roomName(p),D.scenes[p]?.detail,pill(p));
const fieldRow = k => row(field(k),fieldName(k),storage(k),pill(k.startsWith("r700")?"Local":dynamic(k)?"Array":"Field"),
  pill((A.values[k]??"?")+" → "+(V[k]??"?"),A.values[k]!==V[k]?"b":""));

function hero(kicker,heading,description) {
  document.title=heading+" · Storymap";
  return `<section class="hero">
    <svg viewBox="0 0 480 190" aria-hidden="true" preserveAspectRatio="xMaxYMid slice">
      <defs><linearGradient id="gold" x1="0" x2=".1" y1="0" y2="1">
        <stop stop-color="#ffdd92"/><stop offset="1" stop-color="#ed8754"/>
      </linearGradient></defs>
      <g fill="none" stroke="#94c5ae" opacity=".32">
        <circle cx="339" cy="100" r="118"/><circle cx="339" cy="100" r="85"/>
        <circle cx="339" cy="100" r="73" stroke-dasharray="1 6" stroke-width="6"/>
        <circle cx="339" cy="100" r="145"/><path d="M339 0v100M80 100h400"/>
      </g>
      <circle cx="339" cy="100" r="57" fill="url(#gold)"/>
      <path fill="#427b71" d="M0 75L147 63L180 87L230 81L278 108L328 94L384 114L421 86L480 70V190H0Z"/>
      <path fill="#265f5c" d="M0 99L100 84L187 130L262 109L330 139L367 128L433 110L480 125V190H0Z"/>
      <path fill="#0f373f" d="M0 129L115 110L156 141L211 138L305 166L370 150L429 118L480 110V190H0Z"/>
      <path d="M122 169L202 132L278 149L363 116L416 138L469 77" fill="none" stroke="#efcf8e" stroke-dasharray="3 4"/>
      <g fill="#ffdd92" stroke="#163e42" stroke-width="2">
        <circle cx="202" cy="132" r="5"/><circle cx="278" cy="149" r="5"/><circle cx="363" cy="116" r="6"/><circle cx="416" cy="138" r="5"/><circle cx="469" cy="77" r="5"/>
      </g>
    </svg><div class="kicker">${kicker}</div><h1>${esc(heading)}</h1><p>${description}</p></section>`;
}
function makeExamples(){
  const test = (p,cond=()=>true) => (G.byProc.get(p)||[]).find(i=>R[i].kind==="test" && cond(R[i]));
  return [
    [site(test(3255,r=>r.inputs.includes(STORY))),"After the Count","The exit after the Count","One story check decides whether the exit has a special trigger or leads straight back to the previous room."],
    [site(test(3529)),"Candle shutter","Two candles, one shutter","The shutter has to be closed and both candles lit. Try the suggested inputs, then follow either candle to its callback."],
    [traceLink(test(5737),D.bank.length?"A":"B"),"Quiz → enemies","Quiz → enemies",""],
    [field("r708:0x158:t2"),"The scale quiz","The Blackbeard Brothers’ quiz","A saved area value controls the quiz. Trace the calls that set it, then follow the monster branches in procedure 5752."],
    ["beat/56","Story 56","The road to story 56","The call that advances this beat lives in a shared callback. Open it to trace two scene routes back through cutscene 28."],
    ["proc/2566","Town visits","Ten conversations","A return can skip the progress check entirely. The remaining work depends on live counters and indexed flags."]
  ];
}

function toolBar() {
  const labels=saves.map((s,i)=>[i,s.id+" · Story "+(s.values[STORY]??"?")+(s.scene?" · "+roomName(s.scene):"")]);
  const select=(s,letter)=>`<label><span class="letter ${letter.toLowerCase()}">${letter}</span><select aria-label="Snapshot ${letter}" id="select${letter}">${options(labels,saves.indexOf(s))}</select></label>`;
  const n=Object.keys(patch).length;
  $("toolbar").innerHTML=select(A,"A")+btn("swap","⇄","","swap")+select(B,"B")+
    (n?btn("reset","Reset "+nOf(n,"edit"),"","b"):`<span class="small summary">${saves.length>1?count(D.bank.length)+" bank checkpoints · ":""}${link("compare","View differences →")}</span>`);
  document.querySelector(".swap").setAttribute("aria-label","Swap A and B");
  $("flipCount").textContent=count(delta.flipped.length);
}
function sidebar() {
  const navLink=(path,label,icon,n=null)=>`<a href="#${esc(path)}" class="${focus===path?"active":""}"><i>${icon}</i>${esc(label)}${n!=null?`<span class="num">${count(n)}</span>`:""}</a>`;
  $("sidebar").innerHTML=`<div class="group"><div class="kicker">Case studies</div>${examples.map(([path,label],i)=>navLink(path,label,"0"+(i+1))).join("")}</div>
    <div class="group"><div class="kicker">Explore</div>${categories.map(([k,label,icon])=>navLink("browse/"+k,label,icon,library.filter(x=>x.kind===k).length)).join("")}</div>
    <div class="kicker">Recently viewed</div>${previous.slice(1,6).map(x=>navLink(x.path,x.label.slice(0,32),"↗")).join("")||`<div class="meta small">Follow a link to start a trail.</div>`}`;
}
function bankStrip(fn,name) {
  if (!D.bank.length) return "";
  const vals=D.bank.map(s=>fn(s.values));
  const known=vals.filter(x=>x!=null);
  const strip=D.bank.map((s,i)=>{
    const sel=(s===A?"A":"")+(s===B?"B":"");
    const x=vals[i],label=s.id+" · story "+s.values[STORY]+" · "+name+" = "+(x??"unknown");
    return `<button data-action="pick" data-value="${i}" title="${esc(label)}" aria-label="${esc(label)}" class="${x==null?"na":x?"yes":"no"} ${sel?"picked":""}" data-letter="${sel}" tabindex="${i===0?0:-1}"></button>`;
  }).join("");
  return `<div class="heading bankTitle"><b>Bank scan</b><span class="small">${known.filter(Boolean).length} yes · ${known.filter(x=>!x).length} no · ${vals.length-known.length} unknown</span></div>
    <div class="bank">${strip}</div>${note("Each bar tests one original checkpoint. Select B or Shift-select A. Bank order can include alternate runs.")}`;
}

function inputs(keys,gate=null) {
  if (!keys.length) return "";
  const drivers=gate?G.drivers(gate,A.values,V).filter(x=>x.sufficient).map(x=>x.key):[];
  const rows=keys.map(k=>{
    const editable=!dynamic(k);
    const input=editable?`<input data-set="${esc(k)}" inputmode="numeric" value="${V[k]??""}" placeholder="?" aria-label="Assumed B value for ${esc(fieldName(k))}">`:pill("?");
    return `<div class="flagrow"><div>${link(field(k),fieldName(k))}<small>${esc(storage(k))}${drivers.includes(k)?" · alone flips test":""}${k in patch?" · assumed":""}</small></div>${pill(A.values[k]??"?","a")}<span>→</span>${input}</div>`;
  }).join("");
  return card("Inputs",rows+`<div class="spaced">${note("Edit B to test an assumption. A stays fixed. Blank clears an edit. Values marked ? are unavailable.")}</div>`,
    pill("A → B"+(Object.keys(patch).length?"*":"")));
}

function solver(id) {
  const [a,b]=pair(id), target=b!==true;
  const plans=G.solve(id,V,target);
  const apply=plan=>btn("apply","Try in B",formulas.push(plan)-1,"primary");
  return card(target?"Make this test pass":"Make this test fail",
    (plans.length?plans.slice(0,3).map(plan=>`<div class="row"><div class="grow">${Object.entries(plan).map(([k,v])=>`<div>${link(field(k),fieldName(k))} <b>${V[k]??"?"} → ${v}</b></div>`).join("")}</div>${apply(plan)}</div>`).join(""):
      note("No solution found in the bounded search. Live or computed inputs may still matter."))+
    `<div class="spaced">${note("Hypothetical values for this expression only. Other guards and gameplay constraints still apply.")}</div>`,pill("What if","warn"));
}

function evidence(r) {
  const named=D.procs[r.p];
  const links = [];
  if (r.key!=null) links.push(link("actor/"+r.key,"Registry "+hex(r.key)));
  if (r.event!=null) links.push(link("event/"+r.event,"Cutscene "+r.event));
  if (r.scene) links.push(link(proc(r.scene),"Scene "+r.scene));
  if (r.trigger) links.push(link(site(r.trigger),"Option owner"));
  for (const e of r.edges) links.push(link(proc(e.to),cap(e.kind)+" "+e.to));
  return card("GCL evidence",
    `<div class="line">${link(proc(r.p),"Procedure "+r.p)}${pill("Slot "+(r.p-1))}</div>
    <small>${esc(named.name||"Unlabeled procedure")}${named.confidence?" · "+esc(named.confidence)+" confidence":""}</small>
    <pre>${hex(r.at,8)}  ${r.arm?esc(r.arm)+" ":""}${esc(r.raw)}</pre>
    ${note("ROM packet address · "+(r.arm==="case"?"case comparison reconstructed from selector and case":"decoded operands"))}
    <div class="chips spaced">${uniq(links).join("")}</div>
    ${details("Inspect in the checkout",`<pre>build/venv/bin/python tools/assets/gcx.py dis ${r.p}</pre>`+note("Studio → Scripts → "+r.p+" · /scripts#"+r.p))}`,pill("Decoded","a"));
}

function guardLines(r,values,args=[]) {
  const checks=(r.guards||[]).map(g=>{
    const q=G.gate(g,values,args);
    const status=q===null?"?":q?"✓":"×";
    return `<a class="condition" href="#${site(Math.abs(g))}">${q===false?"<strong>":""}${status} ${g<0?"Skip ":"Pass "}${esc(expr(R[Math.abs(g)].expr))}${q===false?"</strong>":""}</a>`;
  });
  for (const ret of r.stops||[]) checks.push(`<a class="condition" href="#${site(ret)}">Bypass return at ${hex(R[ret].at,8)}</a>`);
  if (r.trigger) checks.push(`<a class="condition" href="#${site(r.trigger)}">? Inside ${esc(title(R[r.trigger]))} option block</a>`);
  return checks.slice(0,4).join("")+(checks.length>4?details(nOf(checks.length-4,"more condition"),checks.slice(4).join("")):"");
}
function routes(id) {
  const res=G.routes(id,V);
  const show = x=> {
    const p=R[x.steps[0].id].p;
    const steps=x.steps.map((s,i)=>{
      const r=R[s.id];
      const kind=s.kind==="target"?"Target":cap(s.kind)+" → "+s.to;
      return `<li>${link(site(r.id),title(r))}
        <small>Proc ${r.p} · ${esc(kind)}${s.guarded===false?" · blocked in B":""}</small>${guardLines(r,V,s.args)}</li>`;
    }).join("");
    return `<p class="spaced">${link(proc(p),roomName(p)+" · "+p)}<small>${esc(D.scenes[p].detail)}</small></p>
      <div class="line spaced">${pill(x.blocked+" blocked",x.blocked?"b":"a")}${pill(x.uncertain+" uncertain")}${pill(nOf(x.refs,"reference"))}</div>
      <ol class="track spaced">${steps}</ol>${closest(x)}`;
  };
  const base=res.paths.length?show(res.paths[0])+res.paths.slice(1).map((x,i)=>details(
    "Route "+(i+2)+" · scene "+R[x.steps[0].id].p+" · "+x.blocked+" blocked",show(x))).join("") :
    empty("No scene path found within the search bounds. Inspect direct callers in the procedure.");
  return card("How can I reach this?",note("Showing "+res.paths.length+" of "+res.count+" static routes found, ranked against B. ✓ passes, × fails, ? needs runtime information. The target’s own result is separate.")+
    base+`<hr>${note("Rank favors fewer blocked steps, fewer references and shorter paths. "+(res.truncated?"Search capped. ":"")+"Calls are decoded. References and finish callbacks may never run.")}`,pill("Potential","warn"));
}
function branch(id,yes) {
  const g=yes?id:-id;
  const selected=pair(id).map((v,i)=>v===yes?["A","B"][i]:"").filter(Boolean).join(" + ");
  const ids=G.under.get(g)||[];
  const body=ids.slice(0,5).map(i=>siteRow(i,"",true)).join("");
  const rest=ids.length>5?details(nOf(ids.length-5,"more site"),paged(ids.slice(5),i=>siteRow(i,"",true),6)):"";
  return `<div class="branch"><div class="heading ${selected==="A"?"a":selected==="B"?"b":""}"><b>${yes?"Yes":"No"}</b>${selected?pill(selected,""):""}</div>
    ${body||note("No indexed action in this arm.")}${rest}</div>`;
}
function effectClass(r) {
  if (r.event!=null) return "Cutscenes";
  if (r.call===875 || r.call===4932 || r.dest===STORY) return "Progress";
  if (r.kind==="door" || r.kind==="load") return "Travel";
  if (r.kind==="chara" || r.family) return "Actors";
  if (r.kind==="write" || r.effects) return "Writes";
  return "Other";
}
let direction=1,effectType="";
function impact(id) {
  const g=id*direction, {effects,truncated}=G.downstream(g);
  const kinds=["Cutscenes","Progress","Actors","Travel","Writes","Other"];
  const items=kinds.map(k=>[k,effects.filter(x=>effectClass(R[x.id])===k)]);
  const activeType=items.find(([k,list])=>k===effectType && list.length) || items.find(x=>x[1].length);
  const buttons=items.filter(x=>x[1].length).map(([k,list])=>`<button data-action="effect" data-value="${k}" class="${k===activeType[0]?"active":""}"><b>${list.length}</b>${k}</button>`).join("");
  const result=activeType?paged(activeType[1],x=>{
    const steps=x.via.map(edge=>link(site(edge.id),R[edge.id].p+" · "+edge.kind));
    return siteRow(x.id,"Proc "+R[x.id].p+" · "+(steps.length?nOf(steps.length,"hop"):"in this arm"))+
      (steps.length?`<div class="flow">${[...steps,link(site(x.id),"proc "+R[x.id].p)].join(' <span class="sep">→</span> ')}</div>`:"");
  },5):empty("No indexed effects in range.");
  return card("Downstream effects",`<div class="effects">${buttons}</div>${result}<hr>${note("Potential sites up to five calls or references away. One trail per site. Nested conditions, callbacks and native behavior can prevent execution."+(truncated?" Search capped.":""))}`,
    `<div class="filters">${btn("arm","Yes arm",1,direction===1?"active":"")}${btn("arm","No arm",-1,direction===-1?"active":"")}</div>`);
}

function caseHero(kicker,label,text) {
  const example=examples.find(x=>x[0]===focus);
  return hero(kicker,example?.[2]||label,example?.[3]||text);
}
function siteView(id) {
  const r=R[id], owners=G.owners.get(r.p)||[];
  const where=owners.length===1?link(proc(owners[0]),origin(r.p)):esc(origin(r.p));
  const intro=where+" &nbsp; / &nbsp; "+link(proc(r.p),"Procedure "+r.p)+" &nbsp; / &nbsp; "+hex(r.at,8);
  const top=caseHero(intro,r.kind==="test"?"Branch in "+procName(r.p):title(r),
    r.kind==="test"?"Evaluate this "+r.arm+" condition with two sets of inputs. Follow either arm into its potential effects.":
      "Inspect the guards at this "+typeName(r).toLowerCase()+" site and follow its callers back to possible scene entries.");
  if (r.kind==="test") {
    const [a,b]=pair(id);
    const status=flipped(id)?"Changes":a==null || b==null?"Unresolved":"Same result";
    const blocked=G.available(r,V);
    const test=card("Branch decision",`<div class="formula">${esc(title(r))}</div>
      <div class="heading"><div class="line">${pill("A · "+truthName(a),"a")} → ${pill("B · "+truthName(b),"b")}</div>
      <span class="small">${blocked===false?"Earlier check blocks B":blocked===null?"Earlier check unresolved in B":"If reached"}</span></div>
      <div class="chips">${link(traceLink(id,"A"),"Trace A through saved writes ↗")}${link(traceLink(id,"B"),"Trace B ↗")}</div>
      <div class="fork spaced">${branch(id,true)}${branch(id,false)}</div>
      <div class="spaced">${note("Actions include nested arms. A and B describe this test alone. Execution is unverified.")}</div>`,
      pill(status,flipped(id)?"b":""));
    const strip=bankStrip(v=>G.gate(id,v),"test");
    return top+columns(test+(strip?card("",strip):"")+`<div id="impact">${impact(id)}</div>`+evidence(r),
      inputs(r.inputs,id)+solver(id)+routes(id));
  }
  const writes=r.outputs ? r.effects : r.effects ? G.helperWrites(r,V) : [];
  const effects=writes.length ? paged(writes,e=>e.native ?
    row(field(e.dest),fieldName(e.dest)+" ← "+(e.value??"runtime input"),
      "Registry "+hex(r.key)+" · output reference · "+storage(e.dest)) :
    row(site(e.via),fieldName(e.dest)+" ← "+(e.value??"runtime input"),
      "Assignment inside proc "+R[e.via].p+" · "+(e.valid===false?"blocked in B":e.valid?"helper guards pass in B":"conditional"),
      pill("Inferred","warn")),10) : "";
  const guards=guardLines(r,V);
  const keys=uniq([...r.inputs,...(r.guards||[]).flatMap(g=>R[Math.abs(g)].inputs),
    ...(r.outputs?[]:writes.map(e=>e.dest)),...(r.dest?[Array.isArray(r.dest)?r.dest[1]:r.dest]:[])]);
  const body=(guards?card("Enclosing conditions",`<ol class="track"><li>${guardLines(r,V)}</li></ol>`,pill("B · "+truthName(G.available(r,V)))):"")+
    (effects?card(r.outputs?"Native writes":"Helper writes",effects,pill(writes.length)):"")+evidence(r)+
    (r.edges.length?card("Follow the script",r.edges.map(e=>row(proc(e.to),procName(e.to),"Procedure "+e.to,pill(cap(e.kind)))).join("")):"")+
    (r.event!=null?director(r)+card("After the cutscene",siteList(G.byProc.get(r.finish)||[],6)):"");
  return top+columns(body,inputs(keys)+routes(id));
}
function fieldView(k) {
  const m=D.fields[k],writes=G.writes.get(k)||[],reads=G.reads.get(k)||[];
  const tests=reads.filter(i=>R[i].kind==="test");
  const family=m.family?Object.keys(D.fields).filter(x=>x!==k && D.fields[x].family===m.family):[];
  const values=D.bank.map(s=>s.values[k]);
  const changes=D.bank.filter((s,i)=>values[i]!=null && (!i || values[i]!==values[i-1]));
  const observations=changes.length?card("Checkpoint changes",note("First value and every transition in bank order. Select a checkpoint for B.")+
    paged(changes,s=>`<div class="row"><b class="grow">${esc(s.id)} · ${esc(roomName(s.scene))}<small>Story ${s.values[STORY]} · scene ${s.scene}</small></b>${pill(s.values[k])}${btn("pick","Use B",D.bank.indexOf(s))}</div>`,6)):"";
  const region=k.startsWith("r708")?"Saved script state":k.startsWith("r700")?"Scene-local RAM":"Game state";
  return caseHero(region+" &nbsp; / &nbsp; "+esc(storage(k)),fieldName(k),
    nOf(writes.length,"writer site")+" and "+nOf(tests.length,"branch test")+". Open a writer for the conditions and scene paths that could reach it.")+
    columns(card("Where it changes a branch",siteList(tests.sort((a,b)=>+flipped(b)-+flipped(a)),8,"No direct tests. Check other uses and dynamic indices."),pill(nOf(tests.filter(flipped).length,"flip"),"b"))+
    card("What could set it?",note("Includes assignments, specialized calls and selected native outputs. A helper call can still be guarded internally.")+
      siteList(writes,10,"No indexed assignment. Native code or dynamic accesses may supply the value."),pill(writes.length))+
    card("Other reads and arguments",siteList(reads.filter(i=>R[i].kind!=="test"))),
    (m.outputOnly?card("Bulk output",note("This cell is named only by a sequential write. No snapshot value is collected.")):inputs([k]))+card("Storage",`<pre>${esc(storage(k))}</pre>${note(esc(m.source||"No print-derived label.")+(m.confidence?" · "+esc(m.confidence):""))}${dynamic(k)?note("This is an indexed family. The actual element depends on a runtime expression."):""}`)+
    observations+(family.length?card("Related indices",paged(family,fieldRow,6)):""));
}

function beatView(n) {
  const t=G.beats.get(n),crossing=G.gates.filter(i=>R[i].inputs.includes(STORY) &&
    G.gate(i,{[STORY]:n-1})!==G.gate(i,{[STORY]:n}) && [n-1,n].every(k=>G.gate(i,{[STORY]:k})!==null));
  return caseHero(link(field(STORY),"Story progress")+" / "+n,"Story "+n,
    "Each call asks procedure 875 to raise progress to at least this value. An already higher value stays higher.")+
    columns(card("Who advances it?",siteList(t.sets,8,"No literal call to advance this value."))+
      card("Tests that mention "+n,siteList(t.tests)),
      card("Crossing "+(n-1)+" → "+n,note("Only tests decided by story alone. Other inputs are unknown.")+
        siteList(crossing,6))+inputs([STORY])+card("Mechanism",row(proc(875),"Advance story","Procedure 875 · maximum of current and requested value")));
}

function procView(p) {
  const room=D.scenes[p], ids=G.byProc.get(p)||[], owners=G.owners.get(p)||[];
  const refs=(G.incoming.get(p)||[]);
  const rows=ids.map(i=>R[i]);
  const keys=uniq(rows.flatMap(r=>[...r.inputs,...(r.effects||[]).map(e=>e.dest),...(r.dest?[Array.isArray(r.dest)?r.dest[1]:r.dest]:[])]));
  const subtitle=room?[room.detail,"Map "+(room.map||"unknown"),room.confidence==="group"?"place inferred from connected rooms":room.confidence?room.confidence+" confidence":""].filter(Boolean).map(esc).join(" · "):
    esc(origin(p))+" · "+nOf(ids.length,"site")+(D.procs[p].confidence?" · name confidence "+esc(D.procs[p].confidence):"");
  const source=r=>siteRow(r.id,hex(r.at,8)+" · "+(r.guards?.length?nOf(r.guards.length,"guard")+" · ":"")+
    (r.trigger?"option block · ":"")+(r.kind==="test"?r.arm:r.raw));
  const primary=room?sceneSites(p):[];
  return caseHero((room?"Scene ":"Procedure ")+p+" / "+hex(D.procs[p].at,8),room?roomName(p)+" · "+p:procName(p),subtitle)+columns(
    (primary.length?card("Nearby decisions and effects",note("Potential sites within three hops of this scene. Open a site for ranked route examples.")+paged(primary,i=>siteRow(i),8)):"")+
    card("Procedure "+p,paged(rows,source,16,"No indexed statements."),pill("Slot "+(p-1))),
    (keys.length?card("State touched",paged(keys,fieldRow,6)):"")+
    card("Incoming links",paged(refs,e=>siteRow(e.id,cap(e.kind)+" from proc "+R[e.id].p),8))+
    (!room&&owners.length?card("Potential scenes",paged(owners,sceneRow),pill(owners.length)):""));
}
function sceneSites(p) {
  const queue=[[p,0]],seen=new Set([p]),results=[];
  for (const [q,d] of queue) {
    for (const id of G.byProc.get(q)||[]) {
      const r=R[id];
      if (r.event!=null || r.call===875 || r.kind==="door" || (r.kind==="test" && r.inputs.length) || r.kind==="chara" || r.family) results.push(id);
      if (d===3) continue;
      for (const {to} of r.edges) {
        if (seen.has(to)||D.scenes[to]||(G.owners.get(to)||[]).length>12) continue;
        seen.add(to);
        queue.push([to,d+1]);
      }
    }
  }
  return results.sort((a,b)=>+flippedTest(b)-+flippedTest(a));
}
function flippedTest(id) { return R[id].kind==="test" && flipped(id); }

function registryView(key) {
  const rows=G.actors.get(key), reg=D.registry[key], spawned=rows.filter(i=>R[i].kind==="chara");
  const guarded=rows.filter(i=>R[i].guards?.length);
  const owners=uniq(rows.flatMap(i=>G.owners.get(R[i].p)||[]));
  return hero("Registry / "+hex(key),keyName(key),esc(reg?.cb||"Unresolved native callback")+
    (reg?.label?" · registry name confidence "+esc(reg.confidence):""))+
    columns(card("Sites with enclosing tests",siteList(guarded),pill(guarded.length))+
    card("All script sites",siteList(rows),pill(nOf(spawned.length,"spawn"))),
    card("Possible scenes",paged(owners,sceneRow),pill(owners.length)));
}

function director(r) {
  if (!r.runs) return card("Director calls",note("The start step depends on a runtime value. Listed procedure references are bindings only."));
  return card("Director calls",note("Command 0 binds a message ID to a procedure using this start packet’s p and P lists. Arguments follow the ID. The step still has to run.")+
    paged(r.runs,m=>{
      const detail="Step "+m.step+" · "+hex(m.at,8)+" · ID "+hex(m.who);
      return m.target ? row(proc(m.target),procName(m.target)+"("+m.args.join(", ")+")",
        detail,pill("Proc "+m.target)) : note(detail+" · no binding");
    },7,"No run messages decoded."),pill(r.runs.length));
}
function eventView(n) {
  const ids=G.events.get(n);
  const after=uniq(ids.flatMap(i=>G.byProc.get(R[i].finish)||[]));
  return hero("SceneMessages / 7348","Cutscene "+n,"Open a start site to trace its conditions, or follow the procedure registered for completion.")+
    columns(card("Start sites",siteList(ids))+
      ids.map(i=>director(R[i])).join("")+card("On completion",siteList(after)),card("Finish references",ids.map(i=>row(proc(R[i].finish),
        procName(R[i].finish),"Procedure "+R[i].finish+" · from "+at(R[i]),pill("Step "+R[i].step))).join(""))+
      routes(ids[0]));
}
let compareType="all";
function compare() {
  const changed=delta.changed.sort((a,b)=>(G.reads.get(b)||[]).length-(G.reads.get(a)||[]).length);
  const cases=delta.flipped.filter(i=>{
    const r=R[i];
    if (compareType==="a") return G.gate(i,A.values);
    if (compareType==="b") return G.gate(i,V);
    if (compareType==="other") return !r.inputs.includes(STORY);
    if (compareType==="scene") return (G.owners.get(r.p)||[]).some(p=>p===A.scene || p===B.scene);
    return true;
  });
  const sort=i=>{
    const r=R[i], owners=G.owners.get(r.p)||[];
    return (owners.includes(A.scene)||owners.includes(B.scene)?-1000:0)+(owners.length||999);
  };
  cases.sort((i,j)=>sort(i)-sort(j));
  const filters=[["all","All"],["scene","A or B scene"],["a","Yes → No"],["b","No → Yes"],["other","Beyond story"]];
  const banner=Object.keys(patch).length?"B has hypothetical edits":"Original saved inputs";
  return hero("Snapshot comparison / "+banner,nOf(delta.flipped.length,"branch test")+" changed",
    nOf(changed.length,"field")+" differ where both values are known. These are local expression results across the whole game. The scenes and branches may never have run.")+
    columns(card("Different decisions",`<div class="filters">${filters.map(([k,label])=>btn("compare",label,k,k===compareType?"active":"")).join("")}</div>`+
      paged(cases,i=>{
        const drivers=G.drivers(i,A.values,V);
        return siteRow(i,origin(R[i].p)+" · proc "+R[i].p+" · "+drivers.map(d=>
          fieldName(d.key)+" "+A.values[d.key]+" → "+V[d.key]+(d.sufficient?" (sufficient alone)":"")).join(", "));
      },12,"No flips for this selection. Change a snapshot or try a different filter."),pill(cases.length))+
    card("Known on one side",siteList(delta.resolved)),
    card("Changed fields",paged(changed,fieldRow,10),pill(changed.length))+
    card("Coverage",note(count(G.gates.length)+" local tests, including individual switch cases. "+count(delta.unknown.length)+" have no answer on either side.")+
    details("Why unknown?",note("A save omits scene RAM. The result may also depend on an argument, dynamic index, opaque command or runtime flag."))));
}

const categories=[["beat","Story beats","◈"],["field","State fields","⊞"],["scene","Scenes","⌖"],["event","Cutscenes","▷"],["actor","Registry","◇"],["proc","Procedures","≡"],["test","Tests","⑂"]];
function catalog() {
  const add=(kind,id,label,desc,extra="",path=kind+"/"+id)=>{
    library.push({kind,id,path,label,desc,text:[kind,id,label,desc,extra].join(" ").toLowerCase()});
  };
  for (const n of [...G.beats.keys()].sort((a,b)=>a-b)) {
    const b=G.beats.get(n);
    add("beat",n,"Story "+n,nOf(b.sets.length,"setter")+" · "+nOf(b.tests.length,"test"),"progress");
  }
  for (const k of Object.keys(D.fields).sort((a,b)=>Number(!!D.fields[b].label)-Number(!!D.fields[a].label))) {
    add("field",k,fieldName(k),storage(k),[(/:t4(?:$|[(])/.test(k)?"flag":""),D.fields[k].family||""].join(" "));
  }
  for (const [p,s] of Object.entries(D.scenes)) add("scene",p,roomName(p)+" · "+p,s.detail||"Map "+(s.map||"unknown"),s.map);
  for (const n of [...G.events.keys()].sort((a,b)=>a-b)) add("event",n,"Cutscene "+n,nOf(G.events.get(n).length,"start"));
  for (const [k,ids] of G.actors) add("actor",k,keyName(k),hex(k)+" · "+nOf(ids.length,"site"),"registry "+(D.registry[k]?.cb||""));
  for (const [p,meta] of Object.entries(D.procs)) add("proc",p,procName(p),"Proc "+p+" · "+hex(meta.at,8),[meta.name,"proc_"+p,origin(+p)].join(" "),proc(+p));
  for (const i of G.gates) {
    const r=R[i];
    add("test",i,title(r),at(r),[origin(r.p),r.raw].join(" "),site(i));
  }
}
function find(term,kind,items=library) {
  const words=term.toLowerCase().trim().split(/\s+/).filter(Boolean);
  const matches=items.filter(x=>(!kind||x.kind===kind)&&words.every(w=>x.text.includes(w)));
  const key=words.at(-1);
  if (key) matches.sort((a,b)=>+(String(b.id)===key)-+(String(a.id)===key));
  return matches;
}
const resultRow = x=>x.kind==="test"?siteRow(x.id):x.kind==="field"?fieldRow(x.id):row(x.path,x.label,x.desc,pill(cap(x.kind)));
let browseText="";
function browse(kind) {
  const group=categories.find(c=>c[0]===kind);
  if (!group) return empty("Unknown category");
  return hero("Index / "+count(library.filter(x=>x.kind===kind).length)+" entries",group[1],
    "Filter by name, number or storage. Select an entry to inspect its dependencies.")+
    card("",`<div class="filters"><input type="search" id="filter" placeholder="Filter ${group[1].toLowerCase()}" aria-label="Filter entries" value="${esc(browseText)}"></div><div id="browseList">${browseRows(kind)}</div>`);
}
function browseRows(kind) {
  const hits=find(browseText,kind);
  return note(nOf(hits.length,"result"))+paged(hits,resultRow,20);
}

function search() {
  const q=$("query").value.trim(), panel=$("results");
  const addr=G.address.get(q.toUpperCase().replace(/^0X/,""));
  filtered=q?find(q).slice(0,30):examples.map(([path,label])=>({path,label,kind:"case",desc:"Guided investigation"}));
  if (addr) filtered.unshift({kind:"site",path:site(addr),label:title(R[addr]),desc:at(R[addr])});
  active=0;
  panel.hidden=false;
  panel.innerHTML=note(q?"Top matches · ↑ ↓ select · Return opens":"Try “story 56”, “3255”, “0x158”, “slime” or a ROM packet address.")+
    (filtered.map(resultRow).join("")||empty("No matching entries. Try a shorter term or a hex offset."));
  panel.querySelector(".row")?.classList.add("current");
}
function refresh() {
  V={...B.values,...patch};
  delta=G.compare(A.values,V);
  toolBar();
  render();
}
function render() {
  lists=[];
  formulas=[];
  const [kind,key,side]=focus.split("/");
  let body;
  if (kind==="compare") body=compare();
  else if (kind==="browse") body=browse(key);
  else if (kind==="trace" && R[G.address.get(key)]?.kind==="test") body=tracePage(G.address.get(key),side);
  else if (kind==="site" && G.address.has(key)) body=siteView(G.address.get(key));
  else if (kind==="field" && Object.hasOwn(D.fields,key)) body=fieldView(key);
  else if ((kind==="proc" || kind==="scene") && Object.hasOwn(D.procs,key)) body=procView(+key);
  else if (kind==="event" && G.events.has(+key)) body=eventView(+key);
  else if (kind==="actor" && G.actors.has(+key)) body=registryView(+key);
  else if (kind==="beat" && G.beats.has(+key)) body=beatView(+key);
  else body=card("Unknown destination",link("home","Back to the first investigation"));
  $("main").innerHTML=body;
  previous=[{path:focus,label:document.title.split(" · Storymap")[0]},...previous.filter(x=>x.path!==focus)].slice(0,7);
  sidebar();
}
function navigate() {
  focus=location.hash.slice(1);
  if (!focus||focus==="home") focus=examples[0][0];
  browseText="";
  traceFilter=""; traceGroup="all";
  compareType="all";
  effectType="";
  direction=1;
  $("results").hidden=true;
  $("query").value="";
  refresh();
  window.scrollTo(0,0);
  $("main").focus({preventScroll:true});
}

function announce(text) {
  clearTimeout(timer);
  $("notice").textContent=text;
  timer=setTimeout(()=>$("notice").textContent="",4000);
}
function modal(html) {
  $("content").innerHTML=html;
  $("dialog").showModal();
}
function guide() {
  modal(`<h2>Reading Storymap</h2>
    <p>Press <kbd>/</kbd> to find a field or script. Use ↑ ↓ and Return to follow a link. Browser Back retraces your steps. The address bar names the site. Snapshot edits stay in memory.</p>
    <h3>Start with a question</h3>
    <p>Which door changes after the Count? Open the first case, compare the two arms, then look under Downstream effects. Follow cutscene 28 to its finish callback. Try the candle shutter for a multi-input puzzle.</p>
    <h3>Decoded evidence</h3>
    <p>Packet addresses, storage operands, calls and typed references come from GCL. A procedure’s call ID is one above its table slot. Place names are project labels, sometimes inferred from room connections.</p>
    <h3>Observed state</h3>
    <p>A and B are checksummed snapshot inputs when loaded. Bank saves are checkpoint conversions and can differ from live RAM. A changed expression describes what it would return with those values if reached.</p>
    <h3>Static potential</h3>
    <p>Routes follow calls and references. A reference can be stored, deferred or unused. Door links identify destinations. The analysis does not replay preceding writes, native code, timing, inventory or movement.</p>
    <h3>Unknowns and experiments</h3>
    <p>? can mean a local, argument, native result, indexed access or absent field. Editing B substitutes typed fields without modifying a save or synchronizing overlapping views. Use Reset to clear. The solver tries up to three changes to one predicate.</p>
    <h3>Local only</h3>
    <p>${count(G.gates.length)} tests from ${count(Object.keys(D.procs).length)} occupied slots. ${D.opaque} opaque expression nodes. No server, external assets or persistent storage.</p>`);
}
let uploaded=[];
function loadDialog() {
  uploaded=[];
  modal(`<h2>Open local saves</h2><p>Choose an 8 KiB Boktai 3 EEPROM file. Each copy must pass three checksums and the script timestamp. Valid copies appear below.</p>
    <input type="file" id="battery" accept=".sav" aria-label="Select battery save">
    <div id="copies" role="status"></div><p class="small">Only referenced scalar inputs are kept in this tab. Files are never uploaded or changed. Repeat to compare separate saves.</p>`);
}
function choose(s,side) {
  if (side==="A") A=s;
  else { B=s; patch={}; }
  refresh();
}
function listen() {
  window.addEventListener("hashchange",navigate);
  document.addEventListener("click",e=>{
    const a=e.target.closest("a");
    if (!e.target.closest(".searchbox")||a) $("results").hidden=true;
    if (a && a.hash===location.hash && !e.metaKey && !e.ctrlKey) navigate();
    const b=e.target.closest("[data-action]");
    if (!b) return;
    const {action,value:v}=b.dataset;
    if (action==="page") {
      const [id,offset]=v.split(":").map(Number);
      const list=$("list"+id);
      list.innerHTML=pageList(id,offset);
      list.scrollIntoView({block:"nearest"});
      list.querySelector("a,button")?.focus({preventScroll:true});
    }
    if (action==="swap") { [A,B]=[B,A]; patch={}; refresh(); }
    if (action==="pick") choose(saves[+v],e.shiftKey?"A":"B");
    if (action==="help") guide();
    if (action==="load") loadDialog();
    if (action==="close") $("dialog").close();
    if (action==="reset") { patch={}; refresh(); }
    if (action==="traceGroup") { traceGroup=v; $("traceList").innerHTML=traceResults(); }
    if (action==="compare") { compareType=v; render(); }
    if (action==="arm" || action==="effect") {
      if (action==="arm") { direction=+v; effectType=""; }
      else effectType=v;
      $("impact").innerHTML=impact(G.address.get(focus.split("/")[1]));
    }
    if (action==="apply") {
      Object.assign(patch,formulas[+v]);
      refresh();
      announce("Applied hypothetical inputs to B.");
    }
    if (action==="use") {
      const [side,i]=v.split(":");
      for (const s of uploaded) if (!saves.includes(s)) saves.push(s);
      choose(uploaded[+i],side);
      $("dialog").close();
    }
  });
  $("query").addEventListener("focus",search);
  $("query").addEventListener("input",search);
  document.addEventListener("input",e=>{
    if (e.target.id==="traceFilter") { traceFilter=e.target.value; $("traceList").innerHTML=traceResults(); }
    if (e.target.id==="filter") {
      browseText=e.target.value;
      lists=[];
      $("browseList").innerHTML=browseRows(focus.split("/")[1]);
    }
  });
  document.addEventListener("change",async e=>{
    const el=e.target;
    if (el.id==="battery" && el.files[0]) {
      const file=el.files[0];
      try {
        if (file.size!==8192) throw Error("Expected 8192 bytes. Use a battery .sav.");
        uploaded=readSave(await file.arrayBuffer(),D);
        uploaded.forEach(s=>s.id="Local "+(1+saves.filter(x=>x.id.startsWith("Local ")).length)+" / "+s.copy);
        $("copies").innerHTML=uploaded.map((s,i)=>`<div class="row"><span class="grow">Copy ${s.copy} · story ${s.values[STORY]} · scene ${s.scene}</span>${btn("use","Use A","A:"+i)}${btn("use","Use B","B:"+i)}</div>`).join("");
      } catch (err) { $("copies").textContent=err.message; }
    }
    if (["selectA","selectB"].includes(el.id)) choose(saves[+el.value],el.id.at(-1));
    if (el.dataset.set) {
      const k=el.dataset.set,n=Number(el.value);
      if (!el.value.trim() || n===B.values[k]) delete patch[k];
      else if (legal(k,n)) patch[k]=n;
      else { announce("Enter an integer in "+limits(k).join(" … ")); el.value=V[k]??""; return; }
      refresh();
    }
  });

  document.addEventListener("keydown",e=>{
    if ($("dialog").open || e.altKey || e.metaKey || e.ctrlKey) return;
    const el=e.target;
    if (e.key==="Escape") { $("results").hidden=true; $("query").blur(); }
    if (el.id==="query" && !$("results").hidden && filtered.length) {
      if (["ArrowDown","ArrowUp"].includes(e.key)) {
        e.preventDefault();
        const rows=$("results").querySelectorAll(".row");
        rows[active].classList.remove("current");
        active=(active+(e.key==="ArrowDown"?1:-1)+rows.length)%rows.length;
        rows[active].classList.add("current");
        rows[active].scrollIntoView({block:"nearest"});
      }
      if (e.key==="Enter") {
        e.preventDefault(); el.blur(); $("results").hidden=true;
        location.hash=filtered[active].path;
      }
    }
    if (el.dataset.set && e.key==="Enter") el.blur();
    if (["INPUT","SELECT","TEXTAREA"].includes(el.tagName)) return;
    if (e.key==="/") { e.preventDefault(); $("query").focus(); $("query").select(); }
    if (el.closest(".bank") && ["ArrowLeft","ArrowRight"].includes(e.key)) {
      e.preventDefault();
      const next=e.key==="ArrowLeft"?el.previousElementSibling:el.nextElementSibling;
      if (next) { el.tabIndex=-1; next.tabIndex=0; next.focus(); }
    }
  });
}

function start(data) {
  D=data; G=new Graph(D); R=D.rows;
  examples=makeExamples();
  saves=[...D.bank];
  if (!saves.length) saves.push({id:"No snapshot",values:{}});
  A=saves.find(s=>s.values[STORY]===55)||saves[0];
  B=saves.find(s=>s.values[STORY]===58)||saves.at(-1);
  catalog();
  listen();
  navigate();
}

async function boot() {
  const bytes=Uint8Array.from(atob($("payload").textContent),x=>x.charCodeAt(0));
  const stream=new Blob([bytes]).stream().pipeThrough(new DecompressionStream("gzip"));
  start(await new Response(stream).json());
}
// Expand a potential chain across storage boundaries, preserving a packet at
// each hop. The two scenarios use separate assumptions and are never merged.
let traceSide="A", traceFilter="", traceGroup="all", traceModel;
function traceLink(id,side="A") {
  return "trace/"+hex(R[id].at,8)+"/"+side;
}
function tracePage(id,side) {
  traceSide=side==="B"?"B":"A";
  const values=traceSide==="A"?A.values:V;
  const yes=G.gate(id,values);
  const model=G.ripple(id,values);
  traceModel=model.effects.sort((a,b)=>b.links-a.links || a.path.length-b.path.length);
  const inferred=traceModel.filter(x=>x.links).length;
  const controls=`<div class="chips">${link(traceLink(id,"A"),"A · "+truthName(pair(id)[0]))}${link(traceLink(id,"B"),"B · "+truthName(pair(id)[1]))}</div>`;
  const text=G.available(R[id],values)===false?"An earlier condition blocks this test with the selected inputs.":
    yes===null?"Choose a snapshot or try a suggested input in B to resolve this predicate.":nOf(model.effects.length,"possible effect")+" in "+traceSide+", including "+inferred+" found by following saved writes to other tests. A chain is a hypothesis. Open any step to check its guards.";
  const titleLine=`${traceSide} · ${title(R[id])} → ${truthName(yes)}`;
  return hero(link(site(id),"Back to branch")+" &nbsp; / &nbsp; State propagation",titleLine,esc(text))+
    columns(card("Follow the consequences",`<div class="filters"><input type="search" id="traceFilter" placeholder="Filter trails by target, procedure or flag" aria-label="Filter consequence trails" value="${esc(traceFilter)}"></div>
      <div id="traceList">${traceResults()}</div>`,controls),
      card("Reading the trail",`<p>Every link opens its exact packet. A question mark flags a reference, an option block or an unresolved guard.</p>
        <p>A <b>state link</b> tries one saved write and asks which other tests would change. Other fields are held fixed. It does not establish that one scene follows another.</p><hr>
        ${note("Up to two state links and one example per effect site. Locally false guards prune later sites. Prior side effects are not replayed. "+count(model.visited)+" distinct site and input combinations queued."+(model.truncated?" Search capped.":""))}`)+
      inputs(R[id].inputs,id)+solver(id));
}
function traceResults() {
  const terms=traceFilter.toLowerCase().split(/\s+/).filter(Boolean);
  const group=x=>R[x.id].kind==="test"?"New tests":effectClass(R[x.id]);
  const hits=traceModel.filter(x=>{
    const r=R[x.id];
    const text=[title(r),r.raw,at(r),origin(r.p),...x.path.map(s=>[s.dest||"",R[s.id].p].join(" "))].join(" ").toLowerCase();
    return terms.every(q=>text.includes(q));
  });
  const filters=[["all","All"],["links","Via saved writes"],...uniq(traceModel.map(group)).map(k=>[k,k])];
  const show=hits.filter(x=>traceGroup==="all" || (traceGroup==="links"?x.links>0:group(x)===traceGroup));
  const trail=x=>{
    const steps=x.path.map(step=>{
      const r=R[step.id];
      const edge=step.link==="state"?`${pill("State link","b")} ${link(field(step.dest),fieldName(step.dest))} ${step.before} → ${step.value} ${step.via?link(site(step.via),"via "+R[step.via].p):""}` :
        esc(cap(step.link));
      return `<li><small>${edge}${step.uncertain?" · ?":""}</small>${link(site(step.id),title(r))} <small>${at(r)}</small></li>`;
    }).join("");
    return `<hr><div class="heading"><h3>${link(site(x.id),title(R[x.id]))}</h3>${pill(nOf(x.links,"state link"),x.links?"b":"")}</div>${note(esc(origin(R[x.id].p))+" · "+esc(group(x)))}${details(nOf(x.path.length,"step")+" · inspect evidence",`<ol class="track spaced">${steps}</ol>`,x===show[0])}`;
  };
  return `<div class="filters">${filters.map(([k,v])=>btn("traceGroup",v,k,k===traceGroup?"active":"")).join("")}</div>${note(nOf(show.length,"trail"))}${paged(show,trail,6,"No matching trails. Try another arm or filter.")}`;
}
function closest(route) {
  if (!D.bank.length) return "";
  const matches=G.checkpoints(route,V).filter(x=>D.bank[x.i]!==B || Object.keys(patch).length);
  return details("Find matching checkpoints",`<div class="spaced">${note("Fewest blocked then uncertain steps, same entry scene, fewer input changes, then closer story value. The target’s own result is excluded.")}</div>`+
    matches.slice(0,3).map(x=>{
      const s=D.bank[x.i];
      return `<div class="row"><span class="grow">${esc(s.id)} · story ${s.values[STORY]}<small>Scene ${s.scene} · ${x.blocked} blocked · ${x.uncertain} uncertain</small></span>${btn("pick","Use B",x.i)}</div>`;
    }).join(""));
}

boot().catch(err=>{
  $("main").textContent="Could not open the story index. Use a current browser with built-in gzip support. "+err.message;
  console.error(err);
});
