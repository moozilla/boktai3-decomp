/** Node-only logic and event tests using synthetic pixels. No browser or DOM package. */
import test from "node:test";
import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {deflateSync, inflateSync} from "node:zlib";
import vm from "node:vm";
import {createRequire} from "node:module";
const Lab = createRequire(import.meta.url)("./viewer.js");
const source = readFileSync(new URL("./viewer.js", import.meta.url), "utf8");
const bytes = Uint8Array.from([17,0,1,17]);
const edits = new Map([[1,32768],[17,32768]]);
const fixture = {
  pool:0x08001000, sha1:"synthetic", pixels:bytes.length, unresolved:[], scenes:{3:"ABCD"},
  banks:Array.from({length:440},()=>Array.from({length:16},(_,i)=>32768+i)),
  callers:{[0x08002004]:["Caller",0x08002000,"src/example.c"]},
  records:[
    {kind:"package",base:0,hash:"AAAA",addr:0x08003000,
     frames:[[0,2,1,0,8,[17,1]],[2,2,1,0,7,[1,1,17,1]]],
     animations:[[4,[[1,3],[1,2],[0,0]],1]]},
    {kind:"large",base:439,hash:"BBBB",addr:0x08004000,
     frames:[[2,1,1,0,null,[1,1]]],animations:[]}
  ],
  links:[[0,0,true,[]],[0,1,true,[]],[1,439,true,[["run",0x08002004,[-1,3,4]],["run",5,[3]]]]]
};
const ix=Lab.index(fixture);

test("five-bit RGB recovers every original color and preserves the protected bit",()=>{
  for (let v=0; v<65536; v++) {
    assert.equal(Lab.fromHex(Lab.toHex(v),v),v);
    assert.equal(Lab.look(v,"tidal")&32768,v&32768);
  }
});
test("package edits merge frame coverage, including repeated key references",()=>{
  const [row]=Lab.merged(fixture,ix,edits);
  assert.equal(row.keys,3);
  assert.equal(row.frames,2);
  assert.equal(row.pixels,3);
  const rgba=(frame,view,all)=>[...Lab.rgba(fixture,bytes,ix.links[0],frame,edits,view,all)];
  assert.deepEqual(rgba(0,"before",true),[8,0,0,255,0,0,0,0]);
  assert.deepEqual(rgba(1,"diff",false),[0,0,0,255,0,0,0,0]);
  assert.deepEqual(rgba(1,"after",true),[0,0,0,255,0,0,0,255]);
});
test("plans validate atomically without mutating the preview",()=>{
  const plan=Lab.plan(fixture,edits);
  assert.deepEqual(Lab.validate(fixture,plan),edits);
  for (const change of [[0,0,32768,32769],[0,1,32769,1],[0,2,32770,65536],
                        [1,1,32769,32769],[0,2,32770,1.5],[5,-1,1,0]]) {
    assert.throws(()=>Lab.validate(fixture,{...plan,changes:[change]}));
  }
  assert.throws(()=>Lab.validate(fixture,{...plan,changes:plan.changes.concat(plan.changes)}));
  assert.throws(()=>Lab.validate(fixture,{...plan,base:"other"}));
  assert.equal(edits.size,2);
});
test("survey windows exclude startup and collapse duplicate caller sightings",()=>{
  const row=Lab.impact(ix.links[2],2);
  const windows=Lab.windows([row]);
  assert.deepEqual(windows.map(w=>[w.id,w.affected,w.rows.length]),[[3,1,1],[4,1,1]]);
  assert.deepEqual(Lab.windows([Lab.impact(ix.links[2],4)]).map(w=>w.affected),[0,0]);
});
test("search covers eight-digit return sites, function and record addresses",()=>{
  const b=ix.banks[439];
  for(const addr of ["08002004","08002000","08004000","080046e0","map abcd","scene 3"])
    assert.ok(b.text.includes(addr),addr);
});

async function mockPage(hash="") {
  const elements=new Map(), handlers={};
  function element(id) {
    if (!elements.has(id)) elements.set(id,{
      id, value:"", style:{}, nextElementSibling:{}, parentNode:{},
      classList:{remove(){},contains(){return false;},toggle(){}},
      querySelectorAll(){return [];},
      querySelector(q){return q.startsWith("[data-slot=") ? {focus(){}} : null;},
      showModal(){this.open=true;}, close(){this.open=false;}, addEventListener(){}
    });
    return elements.get(id);
  }
  const doc={getElementById:element,querySelector:element,querySelectorAll(){return [];},
             addEventListener(k,f){handlers[k]=f;}};
  const click=dataset=>handlers.click({target:{closest:()=>({dataset})}});
  element("impact-meta").textContent=JSON.stringify(fixture);
  element("impact-pixels").textContent=deflateSync(bytes).toString("base64");
  const context=vm.createContext({console,URLSearchParams,Blob,Response,DecompressionStream,atob,
    location:{hash},window:{scrollTo(){},addEventListener(){}},setTimeout(){},clearTimeout(){}});
  vm.runInContext(source,context);
  context.document=doc;
  await vm.runInContext("boot()",context);
  return {element,click};
}
const needsStreams = {skip: typeof DecompressionStream === "undefined" || typeof Response === "undefined"};
test("an untouched sample cannot leak into an unrelated plan",needsStreams,async()=>{
  const {click,element:e}=await mockPage();
  assert.equal(e("save").disabled,true);
  click({bank:"0"});
  e("red").value="12"; e("red").oninput();
  assert.equal(+e("nEdits").textContent,1);
  click({tab:"evidence"});
  click({slot:"2"});
  assert.match(e("results").innerHTML,/Slot 2 is/);
  assert.match(e("results").innerHTML,/0x08001004/);
  e("reset").onclick();
  assert.equal(+e("nEdits").textContent,0);
  e("undo").onclick();
  assert.equal(+e("nEdits").textContent,1);
  e("redo").onclick();
  assert.equal(+e("nEdits").textContent,0);
});
test("a kept sample survives a bank switch",needsStreams,async()=>{
  const {click,element:e}=await mockPage();
  const count=+e("nEdits").textContent;
  assert.ok(count>0);
  e("keep").onclick();
  click({bank:"1"});
  assert.equal(+e("nEdits").textContent,count);
  assert.equal(e("save").disabled,false);
});
test("combined package inspector includes both groups and wraps the sorted frame list",needsStreams,async()=>{
  const {click,element:e}=await mockPage();
  const file=JSON.stringify(Lab.plan(fixture,edits));
  await e("input").onchange({target:{files:[{size:file.length,text:async()=>file}]}});
  click({open:"0",frame:"1",combined:"1"});
  e("nextChanged").onclick();
  assert.equal(+e("frameNo").value,0);
  assert.match(e("detail").innerHTML,/part bank 1/);
  assert.match(e("frameKeys").innerHTML,/raw duration 0/);
});
test("deep-linked windows show the caller and exclude pre-survey events",needsStreams,async()=>{
  const {element:e}=await mockPage("#bank=439&tab=windows&scene=3");
  assert.match(e("results").innerHTML,/Scene 3 · Map ABCD/);
  assert.match(e("results").innerHTML,/0x08002004/);
  assert.doesNotMatch(e("results").innerHTML,/Scene -1/);
});

test("a missing survey deep link flags the fallback even after an edit",needsStreams,async()=>{
  const {element:e}=await mockPage("#bank=439&tab=windows&scene=12");
  assert.match(e("results").innerHTML,/window 12/);
  assert.match(e("results").innerHTML,/Showing window 3/);
  e("blue").value="15"; e("blue").oninput();
  assert.match(e("results").innerHTML,/window 12/);
});
test("generated page rendering agrees with frame histograms on every assignment",
     {skip:!process.env.RESOURCEIMPACT_HTML},()=>{
  const page=readFileSync(process.env.RESOURCEIMPACT_HTML,"utf8");
  const meta=JSON.parse(page.split('id="impact-meta" type="application/json">')[1].split("</script>")[0]);
  const pixels=inflateSync(Buffer.from(page.split('type="application/octet-stream">')[1].split("</script>")[0],"base64"));
  assert.equal(pixels.length,meta.pixels);
  const index=Lab.index(meta);
  for (const edge of index.links) {
    const slots = new Map();
    for (let s=1;s<=15;s+=2) slots.set(edge.b*16+s,meta.banks[edge.b][s]^1);
    const row=Lab.impact(edge,Lab.maskFor(meta,slots,edge.b));
    const oldPixels=Lab.rgba(meta,pixels,edge,row.best,slots,"before");
    const newPixels=Lab.rgba(meta,pixels,edge,row.best,slots);
    let n=0;
    for (let i=0;i<oldPixels.length;i+=4) if (oldPixels[i]!==newPixels[i]) n++;
    assert.equal(n,row.byFrame.get(row.best)??0);
  }
});
