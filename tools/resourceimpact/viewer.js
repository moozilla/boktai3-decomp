/* Standalone and deliberately independent of the Studio server. */
"use strict";
const Lab = (() => {
  const format = "resourceimpact.palette.v1";
  const channels = v => [v & 31, (v >>> 5) & 31, (v >>> 10) & 31];
  const rgb = v => channels(v).map(c => Math.floor(c * 255 / 31));
  const clamp = n => Math.max(0, Math.min(31, Math.round(n)));
  const pack = (parts, original) => (original & 32768) | clamp(parts[0]) |
    (clamp(parts[1]) << 5) | (clamp(parts[2]) << 10);
  const toHex = word => "#" + rgb(word).map(x => x.toString(16).padStart(2, "0")).join("").toUpperCase();
  function fromHex(value, old) {
    const match = /^#?([a-f0-9]{6})$/i.exec(value.trim());
    if (!match) throw Error("Use six hex digits, such as #50D4C9.");
    return pack(match[1].match(/../g).map(p => parseInt(p, 16) * 31 / 255), old);
  }
  function look(word, key) {
    const [r, g, b] = channels(word);
    const hi = Math.max(r,g,b), lo = Math.min(r,g,b);
    const x = (hi * .65 + r * .11 + g * .19 + b * .05) / 31;
    const light = Math.min(1, (lo / 31) * .67 + x * x * .33);
    const ramp = {
      tidal:  [[.06,.26,.69], [.40,1,.91]],
      ember:  [[.72,.14,.26], [1,.81,.35]],
      orchid: [[.37,.14,.68], [1,.62,.93]]
    }[key];
    if (!ramp) throw Error("Unknown color ramp.");
    return pack(ramp[0].map((dark, i) => 31 * Math.pow(x, .89) *
      (dark + (ramp[1][i] - dark) * Math.min(1, light * .8 + x * .62))), word);
  }
  const maskFor = (data, edits, bank) => data.banks[bank].reduce(
    (m, _, s) => m | (edits.has(bank * 16 + s) ? 1 << s : 0), 0);
  function plan(data, edits) {
    return {format, base:data.sha1, changes:[...edits.entries()].sort((a,b) => a[0]-b[0])
      .map(([k,v]) => [k >> 4, k & 15, data.banks[k >> 4][k & 15], v])};
  }
  function validate(data, source) {
    const m = new Map();
    if (!source || source.format !== format || source.base !== data.sha1 ||
        !Array.isArray(source.changes) || source.changes.length > data.banks.length * 15)
      throw Error("This plan has the wrong format or base ROM.");
    for (const row of source.changes) {
      if (!Array.isArray(row) || row.length !== 4 || !row.every(Number.isInteger))
        throw Error("Expected four integers in each edit.");
      const [b, slot, before, after] = row;
      if (b < 0 || b >= data.banks.length || slot < 1 || slot > 15 ||
          data.banks[b][slot] !== before || after < 0 || after > 65535 ||
          before === after || ((before ^ after) & 32768) || m.has(b * 16 + slot))
        throw Error("Invalid bank, slot, original color, protected bit or duplicate edit.");
      m.set(b * 16 + slot, after);
    }
    return m;
  }
  const addressText = n => n.toString(16).padStart(8,"0");
  function index(data) {
    const banks = data.banks.map((colors, id) => ({
      id, colors, edges:[], unresolved:[], usage:Array(16).fill(0),
      text:new Set([String(id), String(id).padStart(3,"0"), addressText(data.pool+id*32)])
    }));
    const records = data.records.map((r, id) => ({...r, id, edges:[]}));
    const links = data.links.map(([r, b, structural, events], id) => {
      const bank = banks[b], sprite = records[r];
      const shadowed = sprite.duplicate && sprite.firstMatch !== r;
      const part = sprite.kind === "package" ? b - sprite.base : 0;
      const observed = events.some(x => x[0] === "run");
      const scenes = new Set(events.flatMap(x => x[2]).filter(n => n >= 0));
      const edge = {id, b, sprite, part, structural, events, observed, scenes, shadowed,
                    level:shadowed ? "shadowed" : observed ? "observed" : structural ? "default" : "inferred",
                    counts:[], pixels:0, coverage:0, usage:Array(16).fill(0)};
      for (const [i,frame] of sprite.frames.entries()) {
        const hist = frame[5], row = [];
        for (let j = 0; j < hist.length; j += 2) {
          const code = hist[j], n = hist[j+1];
          if ((code >> 4) !== part) continue;
          row.push(code & 15, n);
          edge.pixels += n;
          bank.usage[code & 15] += n;
          edge.usage[code & 15] += n;
        }
        if (row.length) {
          edge.counts.push([i, row]);
          edge.coverage++;
        }
      }
      bank.text.add(sprite.hash);
      bank.text.add(sprite.kind);
      bank.text.add(edge.level);
      bank.text.add(addressText(sprite.addr));
      for (const [kind, ref, ids] of events) {
        bank.text.add(kind);
        bank.text.add(typeof ref === "number" ? addressText(ref) : ref);
        if (data.callers[ref]) {
          bank.text.add(data.callers[ref][0]);
          bank.text.add(addressText(data.callers[ref][1]));
          bank.text.add(data.callers[ref][2]);
        }
        for (const s of ids) if (s >= 0) {
          bank.text.add("scene "+s);
          if (data.scenes[s]) bank.text.add("map "+data.scenes[s]);
        }
      }
      for (const a of sprite.animations) bank.text.add("key "+a[0].toString(16).padStart(4,"0"));
      bank.edges.push(edge);
      sprite.edges.push(edge);
      return edge;
    });
    for (const u of data.unresolved) if (banks[u[1]]) {
      banks[u[1]].unresolved.push(u);
      banks[u[1]].text.add(u[0]);
    }
    for (const b of banks) b.text = Array.from(b.text).join(" ").toLowerCase();
    return {banks, records, links};
  }
  function impact(edge, mask) {
    const byFrame = new Map();
    let pixels = 0, best = 0, bestCount = -1, keys = 0;
    for (const [i, hist] of edge.counts) {
      let n = 0;
      for (let j = 0; j < hist.length; j+=2) if (mask & (1 << hist[j])) n += hist[j+1];
      if (n) byFrame.set(i, n);
      pixels += n;
      if (n > bestCount) { best = i; bestCount = n; }
    }
    if (!pixels && mask !== 65534 && edge.pixels) best = impact(edge,65534).best;
    for (const [,seq] of edge.sprite.animations)
      for (const [f] of seq) if (byFrame.has(f)) keys++;
    return {edge, byFrame, frames:byFrame.size, best, pixels, keys};
  }
  function windows(rows) {
    const result = new Map();
    for (const row of rows) {
      for (const n of row.edge.scenes) {
        if (n < 0) continue;
        if (!result.has(n)) result.set(n, {id:n, rows:[], affected:0});
        const window = result.get(n);
        window.rows.push(row);
        if (row.pixels) window.affected++;
      }
    }
    return [...result.values()].sort((a,b)=>b.affected-a.affected ||
      b.rows.length-a.rows.length || a.id-b.id);
  }
  function merged(data, ix, edits) {
    const result = [];
    for (const r of ix.records) {
      const rows = r.edges.map(e => [e,maskFor(data,edits,e.b)]).filter(x => x[1])
        .map(([e,m]) => impact(e,m));
      if (!rows.length) continue;
      if (r.kind === "large" || rows.length === 1) {
        result.push(...rows);
        continue;
      }
      // Multiple package banks share the same composited image. Each visible
      // pixel has only one bank and slot, so union frame IDs and sum pixels.
      const byFrame = new Map();
      for (const row of rows) for (const [i,n] of row.byFrame)
        byFrame.set(i,(byFrame.get(i)||0)+n);
      const ranked = [...byFrame].sort((a,b) => b[1]-a[1]);
      result.push({edge:rows[0].edge, byFrame, best:ranked[0]?.[0] ?? rows[0].best,
        frames:byFrame.size, pixels:rows.reduce((n,x) => n+x.pixels,0),
        keys:r.animations.reduce((n,a) => n + a[1].filter(k=>byFrame.has(k[0])).length,0)});
    }
    return result;
  }
  function rgba(data,pixels,edge,frame,edits,view="after",combined=false) {
    const [offset,w,h] = edge.sprite.frames[frame];
    const result = new Uint8ClampedArray(w*h*4);
    const palette = [];
    for (let i=0; i<w*h; i++) {
      const code = pixels[offset+i];
      if (!(code & 15)) continue;
      let color = palette[code];
      if (!color) {
        const b = edge.sprite.kind === "large" ? edge.b : edge.sprite.base + (code >> 4);
        const s = code & 15;
        const edit = (combined || b === edge.b) && view !== "before" ? edits.get(b*16+s) : undefined;
        color = palette[code] = (view === "diff" && edit === undefined)
          ? [0,0,0,0] : [...rgb(edit ?? data.banks[b][s]),255];
      }
      result.set(color,4*i);
    }
    return result;
  }
  return {channels,rgb,pack,toHex,fromHex,look,maskFor,plan,validate,index,impact,windows,merged,rgba};
})();
if (typeof module !== "undefined" && module.exports) module.exports = Lab;
if (typeof document !== "undefined") {
  boot().catch(err => {
    document.getElementById("loading").hidden = false;
    document.getElementById("loading").textContent = "Unable to open the preview. "+err.message;
    console.error(err);
  });
}
async function boot() {
  const $ = id => document.getElementById(id);
  const data = JSON.parse($("impact-meta").textContent);
  if (typeof DecompressionStream === "undefined") throw Error("Open this file in a modern browser with DecompressionStream.");
  const raw = atob($("impact-pixels").textContent);
  const buf = new Uint8Array(raw.length);
  for (let i=0;i<raw.length;i++) buf[i]=raw.charCodeAt(i);
  const stream = new Blob([buf]).stream().pipeThrough(new DecompressionStream("deflate"));
  const pixels = new Uint8Array(await new Response(stream).arrayBuffer());
  if (pixels.length !== data.pixels) throw Error("The frame index has an unexpected length.");
  const ix = Lab.index(data);
  const {banks,records,links} = ix;
  const esc = val => String(val).replace(/[&<>"']/g,ch=>({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;"}[ch]));
  const fmt = n => n.toLocaleString("en-US");
  const hex = (n,w=8) => n.toString(16).toUpperCase().padStart(w,"0");
  const pad = (n,w=3) => String(n).padStart(w,"0");
  const sum = (list,key) => list.reduce((n,r)=>n+r[key],0);
  const plural = (n,name) => fmt(n)+" "+name+(n===1?"":"s");
  const icon = name => '<svg class="ic" aria-hidden="true"><use href="#i-'+name+'"/></svg>';
  const labels = {observed:"Observed",default:"ROM default",inferred:"Inferred",shadowed:"Stored only"};
  const badge = key => '<span class="tag '+key+'"><i></i>'+labels[key]+'</span>';
  const rank = {observed:0,default:1,inferred:2,shadowed:3};
  const sortRows = (a,b) => Number(!a.pixels)-Number(!b.pixels) ||
    rank[a.edge.level]-rank[b.edge.level] || b.pixels-a.pixels || a.edge.id-b.edge.id;
  const editedBanks = () => [...new Set([...state.edits.keys()].map(k=>k>>4))].sort((a,b)=>a-b);
  const value = (b,s) => state.edits.get(b*16+s) ?? data.banks[b][s];
  const favorites = [439,365,42,402,627,64,75,111,575];
  const params = new URLSearchParams(location.hash.slice(1));
  const first = params.has("bank") && banks[Number(params.get("bank"))] ? Number(params.get("bank")) : 439;
  const state = {b:first, slot:7, scope:banks[first].edges.length ? "linked":"all",
                 filter:"all",tab:"compare",edits:new Map(),look:"",sample:false, inspect:null};
  const undo=[], redo=[];
  let noticeTimer, editDrag = null;
  const active = () => banks[state.b];
  const mask = () => Lab.maskFor(data,state.edits,state.b);
  const summary = counts => counts.map(([n,key])=>'<div class="metric"><strong>'+fmt(n)+'</strong><span>'+key+'</span></div>').join("");
  function toast(message) {
    clearTimeout(noticeTimer);
    $("toast").textContent=message;
    $("toast").hidden=false;
    noticeTimer=setTimeout(()=>$("toast").hidden=true,3600);
  }
  function snapshot() {
    return {b:state.b,slot:state.slot,edits:new Map(state.edits),look:state.look,sample:state.sample};
  }
  function historyStart() {
    undo.push(snapshot());
    if (undo.length>60) undo.shift();
    redo.length=0;
    state.sample=false;
    state.look="";
  }
  function travel(from,to) {
    if (!from.length) return;
    to.push(snapshot());
    Object.assign(state,from.pop());
    state.filter="all";
    show();
  }
  function put(bank,slot,v) {
    if (!slot) return;
    const k=bank*16+slot;
    if (v===data.banks[bank][slot]) state.edits.delete(k);
    else state.edits.set(k,v);
  }
  function paint(v) {
    if (v===value(state.b,state.slot)) return;
    if (!editDrag) historyStart();
    else if (!editDrag.started) {historyStart(); editDrag.started=true;}
    const wasEdited=!!mask();
    put(state.b,state.slot,v);
    if (state.scope==="edited" && wasEdited!==!!mask()) renderBanks();
    update();
  }
  function preset(key,initial=false) {
    if (!initial) historyStart();
    state.look=key;
    state.sample=initial;
    for (let i=1;i<16;i++) put(state.b,i,Lab.look(active().colors[i],key));
    if (!initial) show();
  }
  function strip(b) {
    const stops = [];
    for (let s=1;s<16;s++) stops.push(Lab.toHex(value(b,s))+" "+((s-1)*100/15)+"% "+(s*100/15)+"%");
    return "linear-gradient(90deg,"+stops.join(",")+")";
  }
  function renderBanks(reveal=false) {
    const query = $("query").value.trim().toLowerCase().replace(/^0x/,"");
    const edited = new Set(editedBanks());
    const filtered = banks.filter(b => {
      if (state.scope==="linked" && !b.edges.length && !b.unresolved.length) return false;
      if (state.scope==="edited" && !edited.has(b.id)) return false;
      if (!query) return true;
      if (/^\d{1,3}$/.test(query)) return b.id === Number(query);
      return b.text.includes(query);
    });
    const list = $("banks");
    const row=b=>'<button class="bank '+(edited.has(b.id)?"dirty":"")+'" aria-current="'+(b.id===state.b)+
      '" data-bank="'+b.id+'" title="Bank '+b.id+' · '+plural(b.edges.length,"link")+'">'+
      '<span class="no">'+pad(b.id)+'</span><span class="strip" style="background:'+strip(b.id)+
      '"></span><span class="nb">'+b.edges.length+'</span><i class="dot"></i></button>';
    const picked=state.scope==="linked" && !query;
    const examples=picked? favorites.filter(id=>banks[id]?.edges.length).map(id=>banks[id]):[];
    const remaining=filtered.filter(b=>!examples.includes(b));
    list.innerHTML=(examples.length ? '<div class="group-title">Explore</div>'+examples.map(row).join(""):"")+
      (remaining.length ? '<div class="group-title">'+(query?"Search results":state.scope==="edited"?"Edited banks":"Bank index")+
        '</div>'+remaining.map(row).join(""):"")+
      (filtered.length?"":'<div class="empty">No matching banks. Try All, or search a four-digit sprite hash.</div>');
    $("bankCount").textContent=filtered.length;
    $("indexStats").textContent=fmt(banks.length)+" banks";
    for (const btn of $("scope").querySelectorAll("button")) btn.setAttribute("aria-pressed",btn.dataset.scope===state.scope);
    if (reveal) {
      const target=list.querySelector('[aria-current="true"]');
      if (target) {
        const t=target.getBoundingClientRect(),l=list.getBoundingClientRect();
        if (t.top<l.top || t.bottom>l.bottom) list.scrollTop+=t.top-l.top-35;
      }
    }
  }
  function go(b,slot=null,tab="compare") {
    if (!banks[b]) return;
    if ($("inspector").open) $("inspector").close();
    if (state.b!==b) {
      if (state.sample) {
        state.edits.clear();
        if (state.scope==="edited") state.scope="linked";
      }
      state.look="";
      state.sample=false;
    }
    state.b=b; state.filter="all"; state.tab=tab;
    state.slot=slot || active().usage.reduce((best,n,s,a)=>n>a[best]?s:best,1);
    $("query").value="";
    if (state.scope==="edited" && !mask() || !active().edges.length) state.scope="all";
    document.querySelector(".sidebar").classList.remove("open");
    show();
    window.scrollTo(0,0);
  }
  function panel() {
    const b=active(), bits=mask(), s=state.slot, val=value(b.id,s);
    $("address").textContent="0x"+hex(data.pool+b.id*32);
    $("title").textContent="Bank "+pad(b.id);
    $("demoTag").hidden=!bits;
    $("keep").hidden=!state.sample || !bits;
    $("demoTag").textContent=state.sample?"Sample edit":plural(b.colors.filter((v,i)=>bits & (1<<i)).length,"slot")+" edited";
    const scenes=new Set(b.edges.flatMap(e=>[...e.scenes]));
    const sources=b.edges.filter(e=>e.observed).length;
    $("summary").textContent=plural(b.edges.length,"sprite")+" linked  ·  "+sources+" observed"+
      (scenes.size?" across "+plural(scenes.size,"survey window"):"");
    $("swatches").innerHTML=b.colors.map((v,i)=>{
      const next=value(b.id,i), [r,g,blue]=Lab.rgb(next);
      return '<button class="sw" data-slot="'+i+'" '+(!i?"disabled":"")+
        ' aria-label="'+(!i?"Slot 0, transparent":"Slot "+i+", "+Lab.toHex(next))+
        '" title="'+(!i?"Transparent":("Slot "+i+" · "+Lab.toHex(next)+" · "+plural(b.usage[i],"pixel")))+'" aria-pressed="'+(i===s)+
        '" style="'+(i?"background:"+Lab.toHex(next)+";color:"+((r*.25+g*.65+blue*.10)>137?"#111920":"#f7f8ff"):"")+'">'+
        (v===next?"":'<i style="background:'+Lab.toHex(v)+'"></i>')+'<b>'+pad(i,2)+'</b></button>';
    }).join("");
    for (const btn of document.querySelectorAll("[data-look]")) btn.setAttribute("aria-pressed",btn.dataset.look===state.look);
    $("slot").textContent="Slot "+pad(s,2);
    $("oldColor").style.background=Lab.toHex(b.colors[s]);
    $("oldColor").title="Original "+Lab.toHex(b.colors[s]);
    $("newColor").style.background=Lab.toHex(val);
    $("color").value=Lab.toHex(val);
    $("hex").value=Lab.toHex(val);
    $("word").textContent="0x"+hex(val,4);
    $("word").title="RGB15 at 0x"+hex(data.pool+b.id*32+s*2);
    ["red","green","blue"].forEach((name,i)=>{
      const v=Lab.channels(val)[i]; $(name).value=v; $(name).nextElementSibling.textContent=v;
    });
    $("restore").disabled=val===b.colors[s];
    $("undo").disabled=!undo.length;
    $("redo").disabled=!redo.length;
    $("reset").disabled=!bits;
    $("save").disabled=!state.edits.size || state.sample;
    $("save").title=state.sample?"Keep the sample before saving a plan.":"Export changed entries";
    $("nEdits").textContent=state.edits.size;
    const activeBtn=$("banks").querySelector('[data-bank="'+state.b+'"]');
    if (activeBtn) {
      activeBtn.classList.toggle("dirty",!!bits);
      activeBtn.querySelector(".strip").style.background=strip(state.b);
    }
  }
  function pair(edge, frame, combined=false) {
    const canvas=(view,label)=>'<div class="image"><span>'+label+'</span><canvas data-edge="'+edge.id+
      '" data-frame="'+frame+'" data-view="'+view+'" data-combined="'+Number(combined)+
      '" aria-label="'+label+' · '+esc(edge.sprite.hash)+' frame '+frame+'"></canvas></div>';
    return '<div class="pair">'+canvas("before","Original")+canvas($("diff").checked?"diff":"after",
      $("diff").checked?"Changed only":"Preview")+'<div class="transition">'+icon("arrow")+'</div></div>';
  }
  function fit(c) {
    const parent = c.parentNode;
    const style = getComputedStyle(parent);
    const w=parent.clientWidth-parseFloat(style.paddingLeft)-parseFloat(style.paddingRight);
    const h=parent.clientHeight-parseFloat(style.paddingTop)-parseFloat(style.paddingBottom);
    const s=Math.min(w/c.width,h/c.height,14);
    const scale=s>=1?Math.floor(s):s;
    c.style.width=Math.max(1,Math.floor(c.width*scale))+"px";
    c.style.height=Math.max(1,Math.floor(c.height*scale))+"px";
  }
  function draw(root) {
    const items=root.querySelectorAll("canvas[data-edge]");
    for (const c of items) {
      const e=links[+c.dataset.edge], i=+c.dataset.frame, [,w,h]=e.sprite.frames[i];
      if (!w || !h) {c.width=1; c.height=1; continue;}
      c.width=w; c.height=h;
      const rgba=Lab.rgba(data,pixels,e,i,state.edits,c.dataset.view,c.dataset.combined==="1");
      c.getContext("2d").putImageData(new ImageData(rgba,w,h),0,0);
    }
    for (const c of items) fit(c);
  }
  function cards(rows,changed,combined=false) {
    if (!rows.length) return '<div class="sheet empty"><h3>No consumers in this view</h3>Choose another evidence filter or bank. Unlinked banks may still be used by game code.</div>';
    return '<div class="cards">'+rows.map(({edge:e,best,pixels:n,frames,keys})=>{
      const r=e.sprite;
      const kind=r.kind==="large"?"Large sprite":"Package";
      const label=combined ? r.kind==="large"?"Bank "+pad(e.b):"All edits":kind;
      const count=n?'<strong>'+fmt(n)+'</strong> '+(changed?"px changed":"source px"):changed?"Unaffected":"No visible pixels";
      const note=keys?plural(keys,"key"):plural(frames,"frame");
      return '<button class="card" data-open="'+e.id+'" data-frame="'+best+'" data-combined="'+Number(combined)+
        '" title="Inspect '+esc(r.hash)+' · record '+r.id+' · frame '+best+'">'+
        '<div class="caption"><span class="hash">'+esc(r.hash)+'</span><span class="kind">'+label+(r.duplicate?" · #"+r.id:"")+
        '</span>'+badge(e.level)+icon("expand")+'</div>'+pair(e,best,combined)+
        '<div class="tail"><span>'+count+'</span><span class="mono">'+note+'</span></div></button>';
    }).join("")+'</div>';
  }
  const field=(key,body)=>'<div class="evidence"><div class="label">'+key+'</div><div class="info">'+body+'</div></div>';
  const bankJump=(b,label)=>'<button class="chip '+(b===state.b?"active":"")+'" data-jump="'+b+'">'+esc(label || pad(b))+'</button>';
  function evidence(e) {
    const r=e.sprite;
    const origin=r.kind==="large"?"98F5 record "+r.id:"CB05 package";
    let html=field("Resource",'<div class="mono">'+origin+' · 0x'+hex(r.addr)+'</div>'+
      (r.duplicate?'<div class="inferred">'+(r.firstMatch===r.id ?
        "First match in 98F5/FF54 if the load succeeds. Later records with the same ID are shadowed." :
        "Stored record only. AnimData_Load finds record #"+r.firstMatch+" first.")+"</div>":""));
    if (e.structural) html+=field(badge("default"),r.kind==="large" ?
      "Bank "+r.base+" in the palette field at +2 of every frame record.":
      "Package base "+r.base+" + part bank "+e.part+" = "+e.b+". A runtime override can replace this mapping.");
    const methods = {run:"Observed",script:"Script option",code:"Code pair",trace:"Symbolic trace"};
    const explanations = {
      run:"Logged call, paired by pointer with the last load request. Addresses are return sites.",
      code:"A constant selection follows a constant sprite load in the same function.",
      trace:"Static analysis relates a possible sprite, palette or family.",
      script:"A script option and the family’s palette base suggest this assignment."
    };
    for (const kind of ["run","code","trace","script"]) {
      const entries=e.events.filter(ev=>ev[0]===kind);
      if (!entries.length) continue;
      const rows=entries.map(([,ref,ids])=>{
        const info=data.callers[ref];
        let row=typeof ref==="number"?'<div class="mono">'+(info ? esc(info[0])+
          ' + 0x'+hex(ref-info[1],1)+'<br><span class="muted">':"")+
          '0x'+hex(ref)+(info?" · "+esc(info[2])+"</span>":"")+"</div>":"<div>"+esc(ref)+"</div>";
        const visits=ids.filter(x=>x>=0);
        if (ids.includes(-1)) row+='<div class="muted">Also logged before the warp survey.</div>';
        if (visits.length) row+='<details><summary>'+plural(visits.length,"survey scene")+
          '</summary><div class="lead">Open a survey window and its map ID.</div><div class="links">'+
          visits.map(n=>'<button class="chip" data-owner="'+e.id+'" data-scene="'+n+'">'+n+
          (data.scenes[n]?" · "+esc(data.scenes[n]):"")+'</button>').join("")+'</div></details>';
        return '<div class="row">'+row+'</div>';
      }).join("");
      html+=field('<span class="'+(kind==="run"?"observed":"inferred")+'">'+methods[kind]+'</span>',
        '<div class="lead">'+explanations[kind]+'</div>'+rows);
    }
    if (r.edges.length>1) html+=field(r.kind==="large"?"Other assignments":"Other part banks",
      '<div class="links">'+r.edges.filter(x=>x!==e).sort((a,b)=>a.b-b.b).map(x=>bankJump(x.b)).join("")+'</div>');
    return html;
  }
  function ambiguous(b) {
    if (!b.unresolved.length) return "";
    return b.unresolved.map(([h,bank,reason,details])=>{
      const ids=records.filter(r=>r.hash===h && r.kind==="large").map(r=>"#"+r.id).join(", ");
      const note=reason==="duplicate"?"Multiple records ("+ids+") share this hash.":"The recorded resource is not in the decoded index.";
      const refs=details.map(([kind,v])=>esc(kind)+" "+(typeof v==="number"?"0x"+hex(v):esc(v))).join(" · ");
      return '<div class="warning"><b>'+esc(h)+' · unresolved assignment</b> &nbsp;'+note+
        ' This link is excluded from impact counts.<br><span class="mono">'+refs+"</span></div>";
    }).join("");
  }
  function evidenceView(rows) {
    return '<div class="sheet"><h3>How this bank reaches a sprite</h3>'+
      '<p>Pool base <code>0x'+hex(data.pool)+'</code> + '+state.b+' × 32 bytes → <code>0x'+hex(data.pool+32*state.b)+
      '</code>. Slot '+state.slot+' is a 16-bit color at <code>0x'+hex(data.pool+32*state.b+state.slot*2)+'</code>.</p>'+
      '<p>Defaults come from decoded records. Variants come from <code>data/sprite_palettes.csv</code>. '+
      (data.survey?'Scene details use <code>build/centaur/sprite_pools.tsv</code>.':'The optional scene log was unavailable or disabled.')+
      ' Function names use the containing interval in <code>PROGRESS.json</code>.</p></div>'+
      rows.map(row=>'<article class="sheet"><div class="evidHead"><strong>'+esc(row.edge.sprite.hash)+'</strong>'+
        badge(row.edge.level)+'<button class="click" data-open="'+row.edge.id+'" data-frame="'+row.best+'">Inspect frames '+
        icon("arrow")+'</button></div>'+evidence(row.edge)+'</article>').join("");
  }
  function windowView(rows, changed) {
    const visits=Lab.windows(rows);
    const effected=visits.filter(v=>v.affected);
    $("scopeNote").textContent=plural(visits.length,"recorded window")+
      (changed?" · "+plural(effected.length,"window")+" with a potentially changed sprite":"");
    if (!visits.length) {
      const candidates=[365,64,75,575].filter(b=>banks[b]?.edges.some(e=>e.scenes.size));
      return '<article class="sheet empty"><h3>No scene window for this bank</h3>'+
        (data.survey ? 'The variant catalog may contain logged calls outside the local warp survey. No scene can be attributed to those calls.' :
          'The optional local scene survey was unavailable or excluded.')+
        (candidates.length?'<div class="links">'+candidates.map(b=>bankJump(b,"Try bank "+b)).join("")+'</div>':"")+
        '</article>';
    }
    const visit=visits.find(v=>v.id===state.window)??visits[0];
    const fallback=state.window!==undefined && state.window!==visit.id
      ? '<div class="warning">No local request for bank '+state.b+' in window '+esc(state.window)+
        '. Showing window '+visit.id+' instead.</div>' : "";
    if (!fallback) state.window=visit.id;
    const other=[...new Set(links.filter(e=>e.scenes.has(visit.id) && e.b!==state.b).map(e=>e.b))].sort((a,b)=>a-b);
    const title=v=>'Scene '+v.id+(data.scenes[v.id]?' · Map '+esc(data.scenes[v.id]):'')+' · '+plural(v.rows.length,"link");
    const picker='<select aria-label="Choose a survey window" id="windowPicker">'+
      visits.map(v=>'<option value="'+v.id+'" '+(v===visit?"selected":"")+'>'+title(v)+'</option>').join("")+'</select>';
    const addresses=[...new Set(visit.rows.flatMap(r=>r.edge.events.filter(x=>x[0]==="run" &&
        x[2].includes(visit.id)).map(x=>x[1])))];
    const callers=addresses.map(addr=>'<span class="mono">'+esc(data.callers[addr]?.[0] || "Caller")+
      ' · 0x'+hex(addr)+'</span>').join("<br>");
    return fallback+'<article class="sheet window-summary"><div class="spread"><h3>Survey requests</h3>'+picker+'</div>'+
      '<p>During this warp window the logger associated '+plural(visit.rows.length,"sprite ID")+
      ' with bank '+state.b+'. The previews show source frames, without proof of display.</p>'+
      field("Return sites",callers)+
      (other.length?field("Other banks",'<div class="links">'+other.map(b=>
      '<button data-visit="'+visit.id+'" data-other="'+b+'" class="chip">'+pad(b)+'</button>').join("")+'</div>'):"")+
      '</article>'+cards(visit.rows,changed);
  }
  function planView() {
    const rows=Lab.merged(data,ix,state.edits).sort(sortRows);
    const changed=rows.filter(r=>r.pixels);
    $("scopeNote").innerHTML=plural(state.edits.size,"edit")+" across "+plural(editedBanks().length,"bank")+
      " · "+plural(changed.length,"affected preview")+" · "+plural(sum(changed,"frames"),"source frame");
    if (!state.edits.size) return '<div class="sheet empty"><h3>No edits yet</h3>Select a palette slot or try a look. Changes stay in this tab until you save a plan.</div>';
    return '<div class="sheet"><div class="spread"><h3>Changes in memory</h3><button id="clear-all" class="outline">Clear all</button></div>'+
      '<p>Package banks are previewed together. Each alternative assignment on a large sprite is counted separately.</p>'+
      editedBanks().map(b=>'<div class="edits">'+bankJump(b,"Bank "+pad(b))+
        banks[b].colors.map((v,s)=>v===value(b,s)?"":'<button class="chip" data-jump="'+b+'" data-pick="'+s+
        '" title="'+Lab.toHex(v)+' → '+Lab.toHex(value(b,s))+'">'+pad(s,2)+'<i style="background:'+Lab.toHex(v)+'"></i>'+
        icon("arrow")+'<i style="background:'+Lab.toHex(value(b,s))+'"></i></button>').join("")+'</div>').join("")+
        '</div>'+cards(rows,true,true);
  }
  function resultView() {
    const bank=active(), bits=mask();
    const rows=bank.edges.map(e=>Lab.impact(e,bits || 65534)).sort(sortRows);
    const touched=rows.filter(x=>x.pixels>0);
    $("metrics").innerHTML=summary([[touched.length,bits?"Sprites changed":"Visible sprites"],
      [sum(rows,"frames"),bits?"Frames changed":"Source frames"],
      [sum(rows,"pixels"),bits?"Pixels changed":"Source pixels"]]);
    for (const b of $("tabs").querySelectorAll("button"))
      b.setAttribute("aria-selected",b.dataset.tab===state.tab);
    $("filter").hidden=state.tab==="plan" || state.tab==="windows";
    $("diff").parentNode.hidden=state.tab==="evidence";
    if (state.tab==="windows") {
      $("results").innerHTML=windowView(rows,!!bits);
      const picker=$("windowPicker");
      if (picker) picker.onchange=ev=>{state.window=+ev.target.value; resultView();};
    } else if (state.tab==="plan") {
      $("results").innerHTML=planView();
    } else {
      const keep={
        all:()=>true,
        changed:r=>bits && r.pixels,
        observed:r=>r.edge.observed,
        default:r=>r.edge.structural,
        inferred:r=>r.edge.level==="inferred",
        shadowed:r=>r.edge.shadowed,
        packages:r=>r.edge.sprite.kind==="package"
      };
      const titles={all:"All links",changed:"Changed",observed:"Observed",default:"ROM defaults",
        inferred:"Inferred only",shadowed:"Stored only",packages:"Packages"};
      if (!bits && state.filter==="changed") state.filter="all";
      $("filter").innerHTML=Object.keys(keep).map(k=>'<option value="'+k+'" '+
        (state.filter===k?"selected":"")+'>'+titles[k]+' ('+rows.filter(keep[k]).length+')</option>').join("");
      const shown=rows.filter(keep[state.filter]);
      const hint=state.tab==="evidence"?"Evidence can overlap. Open a source frame to inspect exact pixels.":
        bits?"Most affected frame per sprite · select a card to inspect":"Original colors · pick a look or edit one slot to compare";
      $("scopeNote").innerHTML='<span>'+hint+'</span><span class="legend">'+
        ["observed","default","inferred","shadowed"].filter(k=>rows.some(x=>x.edge.level===k)).map(badge).join("")+'</span>';
      const shadowed=bank.edges.filter(e=>e.shadowed);
      const warning=shadowed.length?'<div class="warning">Includes '+plural(shadowed.length,"shadowed record")+
        ' for inspection. The startup loader stops at the first matching ID. Stored-only records count as source previews, without a runtime assignment.</div>':"";
      $("results").innerHTML=warning+ambiguous(bank)+(state.tab==="evidence"?evidenceView(shown):cards(shown,!!bits));
    }
    draw($("results"));
    $("footer").textContent="Static source frames · Palette selection does not guarantee a visible frame. "+
      "Fades, lighting and unrecorded overrides can change the final image.";
  }
  function update() {panel();resultView();}
  function show() {renderBanks(true);update();}
  function displayFrame(i) {
    const ctx=state.inspect;
    if (!ctx) return;
    const {edge:e,combined,row}=ctx;
    const r=e.sprite;
    ctx.i=Math.max(0,Math.min(r.frames.length-1,Math.floor(i)||0));
    const f=r.frames[ctx.i];
    $("frameNo").value=ctx.i;
    $("frameBar").value=ctx.i;
    $("prev").disabled=ctx.i===0;
    $("next").disabled=ctx.i===r.frames.length-1;
    $("framePair").innerHTML=pair(e,ctx.i,combined);
    draw($("framePair"));
    const currentMask=combined?1:Lab.maskFor(data,state.edits,e.b);
    $("frameFacts").innerHTML='<span class="mono">0x'+hex(f[3])+'</span><span>'+f[1]+" × "+f[2]+
      '</span><span>'+plural(row.byFrame.get(ctx.i)||0,"pixel")+(currentMask?" changed":" in this bank")+'</span>'+
      (f[4]!==null?'<span class="mono">Frame ID '+hex(f[4],4)+'</span>':"");
    const refs=[];
    const options=[];
    for (const [index,[id,seq,addr]] of r.animations.entries()) {
      const hits=seq.map(([idx,duration],k)=>idx===ctx.i?'key '+k+" · raw duration "+duration:null).filter(Boolean);
      if (hits.length) {
        refs.push('<div class="mono">Sequence '+index+' · ID '+hex(id,4)+' · 0x'+hex(addr)+' · '+hits.join(" / ")+'</div>');
        options.push('<details><summary>Inspect '+hex(id,4)+' frame references</summary><div class="links">'+
          seq.map(([j,duration],k)=>'<button class="chip '+(j===ctx.i?"active":"")+'" title="Key '+k+
              ' · raw duration '+duration+'" data-at="'+j+'">'+j+'</button>').join("")+'</div></details>');
      }
    }
    $("frameKeys").innerHTML=r.kind==="package" ?
      field("Animation keys",refs.length ? refs.join("")+options.join("") : "No package key references this frame.") :
      field("Frame record",'<span class="mono">Palette at 0x'+hex(f[3]+2)+' · stored bank '+r.base+'</span>');
    $("frameHint").textContent=f[1]?"Pick a pixel to edit its original palette slot.":"Empty frame record.";
  }
  function inspect(id, i, combined) {
    const e=links[id], r=e.sprite;
    const row=combined ? Lab.merged(data,ix,state.edits).find(x=>x.edge.id===id) :
      Lab.impact(e,Lab.maskFor(data,state.edits,e.b)||65534);
    if (!row) return;
    state.inspect={edge:e, combined, row, i};
    const changes=combined || Lab.maskFor(data,state.edits,e.b);
    const hits=[...row.byFrame.keys()].sort((a,b)=>a-b);
    $("detail").innerHTML='<div class="dialog-body"><button class="close icon" data-close aria-label="Close inspector">'+
      icon("close")+'</button><div class="eyebrow">'+(combined && r.kind==="package"?"COMBINED BANKS":"BANK "+pad(e.b))+
      ' · '+(r.kind==="large"?"LARGE SPRITE":"PACKAGE")+'</div>'+
      '<div class="drawer-title"><h2 id="inspectTitle">'+esc(r.hash)+'</h2>'+badge(e.level)+
      '<span class="muted">'+plural(row.frames,changes?"changed frame":"linked frame")+
      (r.kind==="package"?" · "+plural(row.keys,"key reference"):"")+'</span></div>'+
      '<div id="framePair"></div><div class="frame-controls">'+
      '<button id="prev" class="icon" aria-label="Previous frame">‹</button>'+
      '<input aria-label="Frame number" class="frame-num" id="frameNo" type="number" min="0" max="'+(r.frames.length-1)+'">'+
      '<span class="mono">/ '+(r.frames.length-1)+'</span>'+
      '<button id="next" class="icon" aria-label="Next frame">›</button>'+
      '<input aria-label="Browse frames" type="range" min="0" max="'+(r.frames.length-1)+'" id="frameBar">'+
      '<button id="nextChanged" '+(!hits.length?"disabled":"")+'>Next '+(changes?"changed":"linked")+'</button></div>'+
      '<div id="frameHint" class="explain"></div><div class="detail-facts" id="frameFacts"></div><div id="frameKeys"></div>'+
      '<h3>Assignment evidence</h3>'+(combined && r.kind==="package" ?
        r.edges.filter(x=>Lab.maskFor(data,state.edits,x.b)).map(evidence).join("") :
        evidence(e))+'</div>';
    $("inspector").showModal();
    $("inspector").scrollTop=0;
    displayFrame(i);
    $("prev").onclick=()=>displayFrame(state.inspect.i-1);
    $("next").onclick=()=>displayFrame(state.inspect.i+1);
    $("nextChanged").onclick=()=>displayFrame(hits.find(j=>j>state.inspect.i)??hits[0]);
    $("frameNo").onchange=ev=>displayFrame(+ev.target.value);
    $("frameBar").oninput=ev=>displayFrame(+ev.target.value);
    $("framePair").onclick=event=>{
      const canvas=event.target.closest("canvas");
      if (!canvas) return;
      const rect=canvas.getBoundingClientRect(), [start,w,h]=r.frames[state.inspect.i];
      const x=Math.floor((event.clientX-rect.left)*w/rect.width);
      const y=Math.floor((event.clientY-rect.top)*h/rect.height);
      if (x<0 || x>=w || y<0 || y>=h) return;
      const code=pixels[start+y*w+x], b=r.kind==="large"?e.b:r.base+(code>>4);
      if (!(code&15)) { $("frameHint").textContent="Transparent pixel. Select a colored pixel.";return; }
      go(b,code&15);
      toast("Selected bank "+b+" · slot "+(code&15)+" from "+r.hash);
    };
  }
  function clearAll() {
    historyStart();
    state.edits.clear();
    state.scope=active().edges.length?"linked":"all";
    show();
    toast("Preview cleared. You can undo this.");
  }
  function initLook() {
    const look=params.get("look") ?? (params.has("bank")?"":"tidal");
    if (["tidal","ember","orchid"].includes(look)) preset(look,true);
    const slot=Number(params.get("slot"));
    if (Number.isInteger(slot) && slot>0 && slot<16) state.slot=slot;
    else if (!active().usage[state.slot]) state.slot=active().usage.reduce((best,n,s,a)=>n>a[best]?s:best,1);
  }
  document.addEventListener("click",event=>{
    const btn=event.target.closest("button");
    const aside=document.querySelector(".sidebar");
    if (aside.classList.contains("open") && !aside.contains(event.target) && btn?.id!=="mobileBanks") {
      aside.classList.remove("open");
      return;
    }
    if (!btn || btn.disabled) return;
    const d=btn.dataset;
    if ("bank" in d) go(+d.bank);
    else if ("jump" in d) go(+d.jump,+d.pick||null);
    else if ("scope" in d) {state.scope=d.scope; renderBanks(true);}
    else if ("slot" in d) {
      state.slot=+d.slot;
      panel();
      if (state.tab==="evidence") resultView();
      $("swatches").querySelector('[data-slot="'+state.slot+'"]').focus({preventScroll:true});
    }
    else if ("tab" in d) {state.tab=d.tab;resultView();}
    else if ("look" in d) preset(d.look);
    else if ("open" in d) inspect(+d.open,+d.frame,d.combined==="1");
    else if ("close" in d) btn.closest("dialog").close();
    else if ("at" in d) displayFrame(+d.at);
    else if ("scene" in d) {
      if ($("inspector").open) $("inspector").close();
      state.window=+d.scene;
      const owner=links[+d.owner];
      if (owner && owner.b!==state.b) go(owner.b,null,"windows");
      else {state.tab="windows";resultView();}
    } else if ("visit" in d) {
      state.window=+d.visit;
      go(+d.other,null,"windows");
    } else if (btn.id==="clear-all") clearAll();
  });
  $("mobileBanks").onclick=()=>{
    document.querySelector(".sidebar").classList.toggle("open");
    $("query").focus();
  };
  $("filter").onchange=event=>{state.filter=event.target.value;resultView();};
  $("diff").onchange=resultView;
  $("query").oninput=()=>{renderBanks();$("banks").scrollTop=0;};
  $("query").onkeydown=ev=>{if (ev.key==="Enter") $("banks").querySelector("button")?.click();};
  $("undo").onclick=()=>travel(undo,redo);
  $("redo").onclick=()=>travel(redo,undo);
  $("keep").onclick=()=>{
    if (!state.sample) return;
    state.sample=false;
    panel();
    toast("This edit will stay when you switch banks.");
  };
  $("reset").onclick=()=>{
    historyStart();
    for (let i=1;i<=15;i++) put(state.b,i,active().colors[i]);
    show();
  };
  $("restore").onclick=()=>paint(active().colors[state.slot]);
  const sliders=["red","green","blue"].map($);
  for (const item of [...sliders,$("color")]) {
    item.addEventListener("pointerdown",()=>editDrag={started:false});
    item.addEventListener("change",()=>editDrag=null);
    item.addEventListener("blur",()=>editDrag=null);
  }
  window.addEventListener("pointerup",()=>editDrag=null);
  window.addEventListener("pointercancel",()=>editDrag=null);
  for (const item of sliders) item.oninput=()=>paint(Lab.pack(sliders.map(el=>+el.value),value(state.b,state.slot)));
  $("color").oninput=ev=>paint(Lab.fromHex(ev.target.value,value(state.b,state.slot)));
  $("hex").onchange=()=>{
    try { paint(Lab.fromHex($("hex").value,value(state.b,state.slot))); }
    catch(e) {toast(e.message);}
    $("hex").value=Lab.toHex(value(state.b,state.slot));
  };
  $("hex").onkeydown=ev=>{if(ev.key==="Enter") ev.target.blur();};
  $("about").onclick=()=>$("guide").showModal();
  $("fresh").onclick=()=>{$("guide").close();clearAll();};
  $("startDemo").onclick=()=>{
    $("guide").close(); historyStart();
    state.edits.clear();state.b=439;state.slot=7;state.tab="compare";state.filter="all";state.scope="linked";
    $("query").value=""; $("diff").checked=false;
    preset("tidal",true);show();
  };
  for(const dialog of [$("guide"),$("inspector")]) dialog.onclick=ev=>{
    if (ev.target===dialog) dialog.close();
  };
  $("inspector").onclose=()=>state.inspect=null;
  $("save").onclick=()=>{
    const json=JSON.stringify(Lab.plan(data,state.edits),null,2);
    const url=URL.createObjectURL(new Blob([json],{type:"application/json"}));
    const a=document.createElement("a");
    a.href=url; a.download="palette-edits.json";document.body.appendChild(a);a.click();a.remove();
    setTimeout(()=>URL.revokeObjectURL(url),2000);
  };
  $("load").onclick=()=>$("input").click();
  $("input").onchange=async ev=>{
    const selected=ev.target.files[0];ev.target.value="";
    if (!selected) return;
    try {
      if (selected.size>2000000) throw Error("This plan is too large.");
      const next=Lab.validate(data,JSON.parse(await selected.text()));
      historyStart(); state.edits=next; state.scope=next.size?"edited":"linked";
      go(editedBanks()[0]??state.b,null,"plan");
      toast("Loaded "+plural(next.size,"edit")+". Undo restores the previous preview.");
    } catch(err) {toast(err instanceof SyntaxError?"Invalid JSON. Your edits are unchanged.":err.message);}
  };
  document.addEventListener("keydown",ev=>{
    if ($("guide").open) return;
    if ($("inspector").open) {
      if (!["INPUT","BUTTON"].includes(ev.target.tagName) && ev.key==="ArrowRight") $("next").click();
      if (!["INPUT","BUTTON"].includes(ev.target.tagName) && ev.key==="ArrowLeft") $("prev").click();
      return;
    }
    if (ev.key==="Escape") document.querySelector(".sidebar").classList.remove("open");
    if (["INPUT","SELECT"].includes(ev.target.tagName)) return;
    if (ev.key==="/") {
      ev.preventDefault();
      if (matchMedia("(max-width:800px)").matches) document.querySelector(".sidebar").classList.add("open");
      $("query").focus();
    }
    if ((ev.metaKey||ev.ctrlKey) && ev.key.toLowerCase()==="z") {
      ev.preventDefault(); travel(ev.shiftKey?redo:undo,ev.shiftKey?undo:redo);
    }
  });
  let resize;
  window.addEventListener("resize",()=>{
    clearTimeout(resize);resize=setTimeout(()=>document.querySelectorAll("canvas[data-edge]").forEach(fit),100);
  });
  $("totals").textContent=[plural(banks.length,"bank"),plural(records.length,"resource record"),
    plural(records.reduce((n,r)=>n+r.frames.length,0),"source frame"),plural(links.length,"assignment"),
    plural(data.unresolved.length,"unresolved assignment")].join("  /  ");
  initLook();
  if (params.has("color") && /^[A-Fa-f0-9]{6}$/.test(params.get("color"))) {
    put(state.b,state.slot,Lab.fromHex(params.get("color"),value(state.b,state.slot)));
    state.sample=!!mask();
  }
  if (params.has("scene")) state.window=Number(params.get("scene"));
  if (["evidence","plan","windows"].includes(params.get("tab"))) state.tab=params.get("tab");
  $("loading").hidden=true;
  $("app").hidden=false;
  show();
  if (params.has("record")) {
    const e=active().edges.find(edge=>edge.sprite.id===Number(params.get("record")));
    if (e) inspect(e.id,Number(params.get("frame"))||0,false);
  }
}
