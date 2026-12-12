/* Offline explorer. The embedded index contains data only. No source text is evaluated. */
"use strict";
const $ = id => document.getElementById(id);
const esc = value => String(value ?? "").replace(/[&<>"']/g, ch =>
  ({"&":"&amp;", "<":"&lt;", ">":"&gt;", '"':"&quot;", "'":"&#39;"})[ch]);
const hex = (n, width = 0) => n == null ? "—" : "0x" + n.toString(16).toUpperCase().padStart(width, "0");
const offset = n => "+" + hex(n, 3);
const count = n => n.toLocaleString("en-US");
const unique = items => [...new Set(items)];
const sum = array => array.reduce((a, b) => a + b, 0);
const number = s => /^0[2389][a-f0-9]{6}$/i.test(s) ? parseInt(s, 16) :
  /^(0x[\da-f]+|\d+)$/i.test(s) ? Number(s) : null;
const empty = s => `<div class="empty">${esc(s)}</div>`;
const lane = key => `<span class="lane ${key}">${key}</span>`;
const tag = (s, kind = "") => `<span class="chip ${kind}">${esc(s)}</span>`;
const title = (s, suffix = "") => `<div class="heading"><h2>${esc(s)}</h2>${suffix}</div>`;
const panel = html => `<section class="panel">${html}</section>`;
const siteText = id => { const [file, line] = D.sites[id]; return D.files[file] + ":" + line; };
const basename = id => siteText(id).split("/").pop();
const fieldLabel = i => R[F[i].record].name + "." + (F[i].name || "(anonymous)");
const reads = f => (f.uses.R || 0) + (f.uses.M || 0);
const writes = f => (f.uses.W || 0) + (f.uses.M || 0);
const useCount = f => sum(Object.values(f.uses));
const modes = {R:"Read", W:"Write", M:"Modify", A:"Address"};
const fieldPath = (r, o, b, slot) =>
  "#r=" + r + "&o=" + o + (b != null ? "&b=" + b : "") + (slot != null ? "&field=" + slot : "");
const fieldLink = i => fieldPath(F[i].record, F[i].off, null, i);
const fnLink = i => "#fn=" + i;
const target = q => "#q=" + encodeURIComponent(q);
const main = $("main");
let D, R, F, G, FN, index, byField, byFn, pairs, owners, leadsAt;
let view = null, selections = [], highlight = -1, noticeTimer;
let mode = "", scope = "", leadKind = "", leadText = "", leadLimit = 40;

function url(path, line) {
  return /^https:\/\//.test(D.meta.source) ? D.meta.source + "/" +
    path.split("/").map(encodeURIComponent).join("/") + "#L" + line : "";
}
function source(path, line, label = path + ":" + line) {
  const href = url(path, line);
  return href ? `<a class="loc" href="${esc(href)}" title="${esc(path)}:${line}" target="_blank" rel="noopener noreferrer">${esc(label)} ↗</a>`
    : `<span class="loc" title="${esc(path)}:${line}">${esc(label)}</span>`;
}
function loc(id, label) {
  if (id == null) return "";
  const [file, line] = D.sites[id];
  return source(D.files[file], line, label);
}
function message(text) {
  $("notice").textContent = text;
  $("notice").hidden = false;
  clearTimeout(noticeTimer);
  noticeTimer = setTimeout(() => $("notice").hidden = true, 3000);
}
function indexCatalog() {
  if (D.version !== 4) throw new Error("Unsupported index version");
  R = D.records; F = D.fields; FN = D.functions; G = D.globals;
  byField = F.map(() => []); byFn = FN.map(() => []);
  for (const event of D.uses) {
    byField[event[0]].push(event);
    byFn[event[1]].push(event);
  }
  pairs = R.map(() => new Map());
  for (const relation of D.relations) {
    pairs[relation.a].set(relation.b, relation);
    pairs[relation.b].set(relation.a, relation);
  }
  owners = R.map(() => []);
  F.forEach((f, i) => { if (f.ref != null) owners[f.ref].push(i); });
  leadsAt = F.map(() => []);
  for (const lead of D.leads) {
    leadsAt[lead[0]].push(lead);
    leadsAt[lead[1]].push(lead);
  }
  index = [
    ...R.map((r, id) => ["record", id, r.name.toLowerCase(), r.uses]),
    ...F.map((f, id) => ["field", id, f.name.toLowerCase(), useCount(f)]),
    ...FN.map((fn, id) => ["function", id, fn.name.toLowerCase(), byFn[id].length]),
    ...G.map((g, id) => ["global", id, g[0].toLowerCase(), 0])
  ];
  $("build").textContent = "ARM7TDMI · " + (D.meta.revision.slice(0, 9) || "local");
  $("leadCount").textContent = count(D.leads.length);
  $("stats").textContent = `${count(R.length)} records  ·  ${count(F.length)} fields  ·  ${count(D.uses.length)} typed references`;
}
function trace(r, o, parent = null, depth = 0) {
  const result = [];
  if (depth > 20) return result;
  for (const i of R[r].fields) {
    const f = F[i], delta = o - f.off;
    if (delta < 0 || delta >= f.size) continue;
    const node = {i, r, o, delta, parent, depth};
    result.push(node);
    if (f.ref != null && !f.ptr && R[f.ref].size)
      result.push(...trace(f.ref, delta % R[f.ref].size, node, depth + 1));
  }
  return result;
}
function resolveField(r, tokens, byte = 0) {
  const [name, ...rest] = tokens, found = [];
  const part = /^(\w+)((?:\[\d+\])*)$/.exec(name);
  if (!part) return found;
  for (const i of R[r].fields) {
    const f = F[i], shape = f.shape || [];
    let addr = byte + f.off, stride = f.size;
    if (!f.name && f.ref != null && !f.ptr) {
      found.push(...resolveField(f.ref, tokens, addr));
      continue;
    }
    if (f.name.toLowerCase() !== part[1]) continue;
    const indices = (part[2].match(/\d+/g) || []).map(Number);
    if (indices.length > shape.length || indices.some((el, j) => el >= shape[j])) continue;
    indices.forEach((el, j) => {
      stride /= shape[j];
      addr += el * stride;
    });
    if (!rest.length) found.push([addr, i]);
    else if (f.ref != null && !f.ptr && indices.length === shape.length)
      found.push(...resolveField(f.ref, rest, addr));
  }
  return found;
}
function find(text) {
  const q = text.trim().replace(/^(struct|union)\s+/i, "").toLowerCase();
  if (!q) return [];
  const address = number(q.replace(/^\+/, ""));
  if (address != null) {
    if (address < 0x02000000) return F.flatMap((f, i) =>
      f.off === address ? [["field", i]] : []).sort((a, b) => useCount(F[b[1]]) - useCount(F[a[1]]));
    const rows = [];
    G.forEach(([, addr, rid, ptr, n], i) => {
      const bytes = (ptr ? 4 : rid != null ? R[rid].size : 1) * Math.max(1, n);
      if (addr != null && address >= addr && address < addr + bytes) rows.push(["global", i, address - addr]);
    });
    FN.forEach((fn, i) => {
      if (fn.addr && address >= fn.addr && address < fn.addr + Math.max(1, fn.size))
        rows.push(["function", i, address - fn.addr]);
    });
    return rows;
  }
  if (["?", "unknown", "padding", "gaps"].includes(q)) {
    return F.flatMap((f, i) => f.class === "gap" || (["?", "unknown"].includes(q) && f.class === "unknown")
      ? [["field", i]] : []).sort((a, b) => (leadsAt[b[1]][0]?.[3] || 0) - (leadsAt[a[1]][0]?.[3] || 0));
  }
  const typed = /^([\w$]+)\s*(?:\+|:|\s)\s*(0x[\da-f]+|\d+)$/.exec(q);
  if (typed) return R.flatMap((r, id) => r.name.toLowerCase() === typed[1] ?
    [["record", id, number(typed[2])]] : []);
  if (q.includes(".")) {
    const [name, ...tokens] = q.split(".");
    return R.flatMap((r, id) => r.name.toLowerCase() === name ?
      resolveField(id, tokens).map(([o, i]) => ["record", id, o, i]) : []);
  }
  return index.filter(row => row[2].includes(q))
    .map(([kind, id, name, n]) => [kind, id, null, null, name === q ? 0 : name.startsWith(q) ? 1 : 2, n])
    .sort((a, b) => a[4] - b[4] || b[5] - a[5]);
}
function describeHit([kind, i, off, slot]) {
  if (kind === "field") {
    const f = F[i];
    return [fieldLink(i), fieldLabel(i), `${offset(f.off)} · ${f.type} · ${siteText(f.site)}`, kind];
  }
  if (kind === "record") {
    const r = R[i];
    return [fieldPath(i, off ?? 0, null, slot), r.name + (off == null ? "" : offset(off)),
      `${r.size} B · ${r.fields.length} fields · ${siteText(r.site)}`, r.kind];
  }
  if (kind === "function") {
    const fn = FN[i];
    return [fnLink(i), fn.name, `${fn.addr ? hex(fn.addr, 8) + " · " : ""}${D.files[fn.file]}:${fn.line}`, kind];
  }
  const [name, address, rid, ptr, , site] = G[i];
  return ["#g=" + i + "&o=" + (off ?? 0), name,
    [hex(address, 8), ptr ? "pointer slot" : "", R[rid]?.name, site != null ? siteText(site) : ""].filter(Boolean).join(" · "), kind];
}
function hit(item, id) {
  const [href, label, detail, kind] = describeHit(item);
  return `<a class="item" href="${href}" data-hit="${id}">${tag(kind)}
    <div><strong>${esc(label)}</strong><small>${esc(detail)}</small></div><span class="chev">›</span></a>`;
}
function searchList(text) {
  const hits = find(text);
  if (hits.length === 1) {
    location.replace(describeHit(hits[0])[0]);
    return;
  }
  main.innerHTML = `<div class="bar"><h1>${count(hits.length)} results for “${esc(text)}”</h1></div>` +
    panel(hits.length ? `<div id="hits"></div>` : empty("No indexed match. Try the exact record tag, a field fragment or an eight-digit GBA address."));
  if (hits.length) paginate($("hits"), hits, hit, 60);
}
function paginate(host, rows, draw, step) {
  let i = 0;
  function next() {
    const start = i;
    i = Math.min(i + step, rows.length);
    host.insertAdjacentHTML("beforeend", rows.slice(start, i).map((row, n) => draw(row, start + n)).join(""));
    if (i < rows.length) {
      const button = document.createElement("button");
      button.className = "more";
      button.textContent = `Show more · ${count(rows.length - i)} remaining`;
      button.onclick = () => { button.remove(); next(); };
      host.append(button);
    }
  }
  next();
}
function hideSuggest() {
  $("suggest").hidden = true; selections = []; highlight = -1;
}
function suggest() {
  hideSuggest();
  const text = $("query").value.trim();
  if (!text) return;
  const rows = find(text);
  selections = rows.slice(0, 7);
  $("suggest").innerHTML = selections.map(hit).join("") +
    `<a class="item" href="${target(text)}">${rows.length ? "See all " + count(rows.length) + " results" : "No matching field, record, function or address"}</a>`;
  $("suggest").hidden = false;
}

function choose(r, o, slot) {
  const path = trace(r, o);
  const leaf = path.find(n => n.i === slot) || path.reduce((best, n) =>
    !best || n.depth > best.depth || (n.depth === best.depth && useCount(F[n.i]) > useCount(F[best.i])) ? n : best, null);
  return {r, o, path, leaf, f: F[leaf?.i]};
}
function peerCandidates(a) {
  return [...pairs[a.r]].flatMap(([b, relation]) => {
    const peer = choose(b, a.o);
    if (!peer.f) return [];
    const score = Math.max(...(leadsAt[a.leaf?.i] || []).filter(lead =>
      lead[0] === peer.leaf.i || lead[1] === peer.leaf.i).map(lead => lead[3]), 0);
    return [{...peer, relation, score}];
  }).sort((x, y) => y.score - x.score || y.relation.proof.length - x.relation.proof.length ||
    y.relation.anchors.length - x.relation.anchors.length);
}
function select(r, o, b, slot) {
  const a = choose(r, o, slot), peers = peerCandidates(a);
  const peer = b === -1 ? null : b != null && b !== r && R[b] ? choose(b, o) : peers[0];
  const relation = peer && pairs[r].get(peer.r);
  const sides = peer ? [a, peer] : [a];
  const sharedDeclaration = Boolean(a.leaf && a.leaf.i === peer?.leaf?.i);
  const events = sides.flatMap((side, index) => side.leaf && (!index || !sharedDeclaration) ?
    byField[side.leaf.i].map(event => ({event, key: index ? "B" : "A"})) : []);
  // A nested field declaration can occur in several unrelated subobjects.
  const touched = new Map(sides.map(side => [side.r, side.leaf?.depth === 0 ?
    unique(byField[side.leaf.i].map(e => e[1])).map(id => FN[id]) : []]));
  function relevance([kind, label, site, paired, from, to]) {
    const [file, line] = D.sites[site];
    const hasCaller = touched.get(from).some(fn => fn.file === file && fn.line <= line && fn.end >= line);
    const hasCallee = paired != null && touched.get(to).some(fn =>
      fn.file === D.sites[paired][0] && fn.line === D.sites[paired][1]);
    return (hasCaller ? 2 : 0) + (hasCallee ? 2 : 0) + (kind === "argument" ? 1 : 0);
  }
  const proof = relation ? [...relation.proof].sort((x, y) => relevance(y) - relevance(x)) : [];
  return {a, peer, peers, relation, sides, events, proof, sharedDeclaration, b: peer?.r ?? -1};
}
function fieldName(side) {
  return side.f ? side.f.name || "(anonymous)" : side.o >= R[side.r].size ? "Out of range" : "No member";
}
function typeAt(side) {
  if (!side.f) return "";
  const {f, leaf} = side;
  return f.type + (f.bits ? " · bit " + f.bit + " · " + f.bits + " bits" : "") + (leaf.delta ? " · byte " + (leaf.delta + 1) : "");
}
function cols() {
  return innerWidth < 590 ? 3 : innerWidth < 970 ? 5 : innerWidth < 1200 ? 6 : 7;
}
function layout(v) {
  const {a, peer, sides} = v, n = cols();
  const start = Math.max(0, a.o - Math.floor((n - 1) / 2));
  const bytes = Array.from({length:n}, (_, i) => i + start);
  const ticks = `<div class="placeholder"></div>` + bytes.map(o =>
    `<span class="tick ${o === a.o ? "selected" : ""}">${offset(o)}</span>`).join("");
  const grid = sides.map((side, idx) => {
    const key = idx ? "B" : "A", r = R[side.r];
    const label = `<div class="record">${lane(key)}<div class="desc">
      <strong title="${esc(r.name)}"><a href="#record=${side.r}&o=${a.o}">${esc(r.name)}</a></strong>
      <small>${count(r.size)} B · ${r.fields.length} fields</small></div></div>`;
    return label + bytes.map(o => {
      const s = o === a.o ? side : choose(side.r, o);
      const isSelected = o === a.o, f = s.f;
      const label = fieldName(s), sub = typeAt(s);
      return `<button class="cell ${key} ${f?.class || "void"} ${isSelected ? "selected" : ""}" data-byte="${o}"
        ${o >= R[a.r].size ? "disabled" : ""} title="${esc(r.name + offset(o) + ' · ' + label + ' · ' + sub)}">
        <b>${esc(label)}</b><span>${esc(sub || "—")}</span></button>`;
    }).join("");
  }).join("");
  const label = peer ? (v.relation ? "Candidate view" : "Manual comparison") : "One layout";
  return `<div class="map">
    <div class="bar"><div class="label"><span class="kicker">Byte alignment</span>
      <small class="mono">${offset(start)} – ${offset(start + n - 1)}</small></div>
      <div class="options"><button data-byte="${a.o-1}" ${!a.o ? "disabled" : ""} aria-label="Previous byte">←</button>
      <button data-byte="${a.o+1}" ${a.o + 1 >= R[a.r].size ? "disabled" : ""} aria-label="Next byte">→</button>
      <a href="#record=${a.r}&o=${a.o}">Full layout</a>${peer ? `<a href="${fieldPath(a.r, a.o, -1, a.leaf?.i)}">Remove B</a>` : ""}</div></div>
    <div class="grid" style="--cols:${n}">${ticks}${grid}</div>
    <div class="rail"><div class="legend"><span><i class="key A"></i> Focus</span>
      ${peer ? `<span><i class="key B"></i> ${label}</span>` : ""}
      <span>${peer && v.relation ? count(v.relation.proof.length) + " source links" : peer ? "No direct source link" : "Each column spans one byte"}</span>
      ${peer && a.o < R[peer.r].size ? `<a href="${fieldPath(peer.r, a.o, a.r)}">Swap A and B</a>` : ""}</div>
      <form id="compare" class="compare">
        <input id="peerName" placeholder="Compare another type" list="typeNames" aria-label="Type to compare" spellcheck="false" autocomplete="off" required>
        <button type="submit">Compare →</button></form></div>
    </div>`;
}
function eventLine(item, withField = false) {
  const {event, key} = item, [fi, , site, kind, op] = event;
  const f = F[fi], [file, line, text] = D.sites[site];
  const code = f.name ? esc(text).replace(new RegExp("\\b" + f.name.replace(/[.*+?^${}()|[\]\\]/g, "\\$&") + "\\b", "g"),
    `<mark class="${key}">$&</mark>`) : esc(text);
  return `<div class="event">${withField ? "" : lane(key)}<span class="mode ${kind}" title="${esc(op)}">${modes[kind]}</span>
    <a class="line" ${url(D.files[file], line) ? `href="${esc(url(D.files[file], line))}" target="_blank" rel="noopener noreferrer"` : ""} title="${esc(siteText(site))}">${line}</a>
    <code>${withField ? `<a href="${fieldLink(fi)}">${esc(fieldLabel(fi))} ${offset(f.off)}</a><br>` : ""}${code}</code></div>`;
}
function matches(mode, event) {
  return !mode || mode === event[3] || (event[3] === "M" && ["R", "W"].includes(mode));
}
function trail(v, fnView = false) {
  const touched = new Map();
  const rows = v.events.filter(item => !scope || item.key === scope);
  const filtered = rows.filter(item => matches(mode, item.event));
  for (const item of filtered) {
    const id = item.event[1];
    if (!touched.has(id)) touched.set(id, []);
    touched.get(id).push(item);
  }
  const groups = [...touched];
  const filters = [["","All"],["R","Reads"],["W","Writes"],["A","Address"]].map(([key, label]) =>
    `<button data-mode="${key}" class="${mode === key ? "active" : ""}">${label} ${count(rows.filter(e => matches(key, e.event)).length)}</button>`).join("");
  const side = v.peer && !v.sharedDeclaration ? `<div class="filters">${[["","Both views"],["A","A only"],["B","B only"]].map(([key, label]) =>
    `<button data-scope="${key}" class="${scope === key ? "active" : ""}">${label}</button>`).join("")}</div>` : "";
  const heading = title(fnView ? "Field accesses" : "Source trail", `<div class="filters">${filters}</div>`);
  const legend = `<div class="heading" style="padding-top:0"><small>${count(filtered.length)} references in ${count(groups.length)} function${groups.length === 1 ? "" : "s"} · Modify counts in both filters</small>${side}</div>`;
  const extra = [];
  if (v.sharedDeclaration) extra.push("Both paths reach one declaration. Its references are counted once.");
  if (v.sides?.some(s => s.path.some(n => F[n.i].shape?.length)))
    extra.push("These references cover all array elements. Individual subscripts are not resolved at use sites.");
  if (v.sides?.some(s => s.path.length > 1))
    extra.push("References belong to the declared member. An enclosing object may vary by caller.");
  const context = extra.length ? `<div class="heading" style="padding-top:0"><p class="note">${extra.join(" ")}</p></div>` : "";
  $("trail").innerHTML = heading + legend + context + (groups.length ? '<div id="groups"></div>' :
    empty("No direct references in this selection. Address-taking and nested storage are tracked separately."));
  if (!groups.length) return;
  paginate($("groups"), groups, ([id, events]) => {
    const fn = FN[id];
    return `<article class="group"><div class="func"><a href="${fnLink(id)}" title="Follow this function">${esc(fn.name)} ↗</a>
      <small>${fn.addr ? hex(fn.addr, 8) + " · " : ""}${loc(events[0].event[2], D.files[D.sites[events[0].event[2]][0]].split("/").pop())}</small></div>
      ${events.sort((a, b) => D.sites[a.event[2]][1] - D.sites[b.event[2]][1]).map(item => eventLine(item, fnView)).join("")}</article>`;
  }, 12);
}
function endpoints([kind, , , , a, b, depth]) {
  const join = kind === "prototype" || kind === "global" ? " ↔ " : " → ";
  const storage = depth == null ? "" : " (pointer depth " + depth + ")";
  return siteText(R[a].site) + join + siteText(R[b].site) + storage;
}
function proofBlock(proof) {
  const [kind, label, site, other] = proof;
  const lines = [site, other].filter(x => x != null).map(s =>
    `${loc(s, basename(s))}<code>${esc(D.sites[s][2])}</code>`).join("");
  return `<div class="proof"><div class="label">${tag(kind)}<strong class="small">${esc(label)}</strong></div><small>${esc(endpoints(proof))}</small>${lines}</div>`;
}
function evidence(v) {
  const {a, peer, relation, proof} = v;
  if (!peer) return "";
  if (!relation) return panel(title("Manual comparison", tag("No direct link", "warn")) +
    `<div class="pad divider"><p class="note warn">Only the byte position is shared. The index found no source connection between these records.</p></div>`);
  const names = relation.anchors.map(([name, off]) =>
    `<a class="sub" href="${fieldPath(a.r, off, peer.r)}">${esc(name)} ${offset(off)}</a>`).join(" ");
  const differs = R[a.r].size !== R[peer.r].size;
  const same = a.f && peer.f && a.f.size === peer.f.size && a.leaf.delta === peer.leaf.delta;
  const explain = a.f?.bits || peer.f?.bits ?
    "This is a byte-level view of a bitfield. Check its start bit and width in Declarations. Bitfields contribute no anchors or ranking points." :
    !same ? "The member spans differ or one side has no member." :
    a.f.name === peer.f.name ? "These members share a name and byte span." :
    "Two names cover the same byte span.";
  const roles = unique(proof.map(p => p[1])).length;
  const stats = `<strong>${count(proof.length)} source site${proof.length === 1 ? "" : "s"}</strong> · ${count(roles)} distinct link${roles === 1 ? "" : "s"}`;
  return panel(title("Why these views?", tag(relation.declarationsOnly ? "Declarations only" : "Hypothesis", "warn")) +
    `<div class="pad" style="padding-top:0">
      <p class="note">${explain} ${differs ? "Record sizes differ. " : ""}These source links suggest a possible relationship. Verify the object and its lifetime before sharing a name.</p>
      <p class="small">${stats}</p><div class="spaced">${proofBlock(proof[0])}</div>
      ${proof.length > 1 ? `<details class="spaced"><summary>Explore ${count(proof.length - 1)} more sites</summary><div id="proofs"></div></details>` : ""}
      ${names ? `<details class="spaced"><summary>${relation.anchors.length} matching named fields</summary>${names}</details>` : ""}
    </div>`);
}

function coordinate(off, bit, bits) {
  return offset(off) + (bits ? " · bit " + bit + " · width " + bits : "");
}
function indicesAt(n) {
  const field = F[n.i];
  let stride = field.size;
  return (field.shape || []).map(length => {
    stride /= length;
    return "[" + Math.floor(n.delta / stride) % length + "]";
  }).join("");
}
function memberPath(leaf) {
  const parts = [];
  for (let n = leaf; n; n = n.parent)
    if (F[n.i].name) parts.unshift(F[n.i].name + indicesAt(n));
  return parts.join(".");
}
function storagePaths(r, byte) {
  const path = trace(r, byte);
  const parents = new Set(path.map(n => n.parent));
  return path.filter(n => !parents.has(n)).map(memberPath).filter(Boolean).join(" | ");
}
function pathBlock(side, key) {
  const {path, r, f} = side, rec = R[r];
  const fields = path.map(n => {
    const node = F[n.i];
    const array = indicesAt(n);
    const port = node.port != null && (node.bits || node.portBits || node.port !== node.off) ?
      `<small>Port · ${coordinate(node.port, node.portBit, node.portBits)}</small>` : "";
    return `<div class="row"><code><a href="${fieldPath(n.r, n.o, null, n.i)}">${esc(R[n.r].name)}.${esc(node.name || "(anonymous)")}${array}</a></code>
      <code>${coordinate(node.off, node.bit, node.bits)}</code></div>${port}${loc(node.site, basename(node.site))}`;
  }).join("");
  const pointer = f?.ptr && f.ref != null ? `<p class="spaced small">Pointer to <a href="#record=${f.ref}">${esc(R[f.ref].name)}</a> · separate storage</p>` :
    f?.ptr && /\b(struct|union)\b/.test(f.type) ? '<p class="spaced small">Pointer target unresolved in this declaration.</p>' : "";
  const peerCases = side.path.filter(n => n.depth === side.leaf?.depth && n.i !== side.leaf?.i);
  const alternatives = peerCases.map(n =>
    `<a class="sub" href="${fieldPath(r, side.o, null, n.i)}">Inspect ${esc(F[n.i].name)}</a>`).join("");
  const port = rec.port ? `<p class="small spaced">Port metadata ${tag(rec.port.state, rec.port.state === "agree" ? "good" : "warn")}
      · ${rec.port.matched}/${rec.port.total} named coordinates aligned · ${rec.port.size ?? "?"} B</p>` : "";
  return `<div class="group"><div class="label">${lane(key)}<a href="#record=${r}&o=${side.o}"><strong>${esc(rec.name)}</strong></a>
      ${f ? tag(f.type + " · " + (f.bits ? f.bits + " bits" : f.size + " B")) : ""}</div>
      <div class="table">${fields || '<small>No explicit field spans this byte.</small>'}</div>
      ${pointer}${alternatives}${port}</div>`;
}
function peerList(v) {
  const {a, peer, peers} = v;
  const rows = peers.filter(p => p.r !== peer?.r);
  if (!rows.length) return "";
  return panel(title("Other views at " + offset(a.o), tag(count(rows.length))) + '<div id="peers" class="divider"></div>');
}
function parentList(r, o) {
  const rows = owners[r];
  if (!rows.length) return "";
  return panel(title("Storage and owners", tag(count(rows.length))) + `<div class="divider">${rows.slice(0, 60).map(i => {
    const f = F[i];
    const href = f.ptr ? fieldLink(i) : fieldPath(f.record, f.off + o);
    return `<a class="item" href="${href}">${tag(f.ptr ? "pointer" : "inline", f.ptr ? "" : "good")}
      <div><strong>${esc(fieldLabel(i))}</strong><small>${offset(f.off)} · ${esc(f.type)} · ${esc(basename(f.site))}</small></div></a>`;
  }).join("")}</div>${rows.length > 60 ? '<div class="pad small">Showing the first 60 owners.</div>' : ""}`);
}
function companionPanel(v) {
  const rows = [];
  v.sides.forEach((side, n) => {
    if (!side.leaf || (n && v.sharedDeclaration)) return;
    const focus = side.leaf.i;
    const functions = unique(byField[focus].map(e => e[1]));
    const shared = new Map();
    for (const fn of functions) {
      for (const event of byFn[fn]) {
        const id = event[0];
        if (id === focus || F[id].record !== F[focus].record) continue;
        if (!shared.has(id)) shared.set(id, new Map());
        if (!shared.get(id).has(fn)) shared.get(id).set(fn, event);
      }
    }
    const order = [...shared].sort((a,b) => b[1].size - a[1].size || F[a[0]].off - F[b[0]].off);
    for (const [id, calls] of order.slice(0, 6)) {
      const [fn, event] = calls.entries().next().value;
      rows.push(`<div class="item">${lane(n ? "B" : "A")}<div>
        <a href="${fieldLink(id)}"><strong>${esc(fieldLabel(id))}</strong> <code>${offset(F[id].off)}</code></a>
        <small><a href="${fnLink(fn)}">${esc(FN[fn].name)}</a> · ${loc(event[2], basename(event[2]))}</small></div>
        ${tag(calls.size + " of " + functions.length + " functions")}</div>`);
    }
  });
  if (!rows.length) return "";
  return panel(title("Other fields in these functions") +
    `<div class="pad" style="padding-top:0"><p class="small">Up to six members per view, ordered by shared functions. They belong to the same declared type. Each use can involve a different instance.</p></div>` + rows.join(""));
}
function crossFunctions(v) {
  // Require both functions to reference selected members. This is not a control-flow trace.
  if (v.sharedDeclaration) return "";
  const links = [];
  for (const [kind, label, site, other, from, to] of v.proof) {
    if (kind !== "argument" || other == null) continue;
    const [file, line] = D.sites[site];
    const calls = v.events.filter(({event: [fi, i, s]}) =>
      F[fi].record === from && D.sites[s][0] === file && FN[i].file === file &&
      FN[i].line <= line && FN[i].end >= line);
    const role = v.events.filter(({event: [fi, i]}) =>
      F[fi].record === to && FN[i].file === D.sites[other][0] && FN[i].line === D.sites[other][1]);
    if (!calls.length || !role.length) continue;
    const caller = calls[0].event[1], callee = role[0].event[1];
    const nearest = calls.sort((a, b) =>
      Math.abs(D.sites[a.event[2]][1] - line) - Math.abs(D.sites[b.event[2]][1] - line))[0];
    const delta = Math.abs(D.sites[nearest.event[2]][1] - line);
    links.push({caller, callee, label, site, nearest, delta, role});
  }
  links.sort((a, b) => a.delta - b.delta);
  if (!links.length) return "";
  return panel(title("Follow the call", tag(count(links.length) + " linked sites", "good")) +
    `<div class="pad" style="padding-top:0"><p class="small">Nearby references use the corresponding declarations. Check whether the same object reaches the call and which branches execute.</p></div>` +
    links.slice(0, 3).map(({caller, callee, label, site, nearest, role}) =>
      `<div class="group"><div class="func"><a href="${fnLink(caller)}">${esc(FN[caller].name)} ↗</a>
        ${loc(site, basename(site))}</div>
        ${[nearest.event[2], site].sort((a,b) => D.sites[a][1] - D.sites[b][1]).map((s, n) =>
          s === nearest.event[2] && (s !== site || !n) ? eventLine(nearest) :
            `<div class="event"><span class="lane B">↓</span><span class="mode">Call</span><span class="line">${D.sites[s][1]}</span>
            <code>${esc(D.sites[s][2])}</code></div>`).join("")}
        <div class="func spaced"><a href="${fnLink(callee)}">↳ ${esc(FN[callee].name)} ↗</a>
        <small>${esc(label.split(" · ").pop())}</small></div>${role.slice(0, 5).map(row => eventLine(row)).join("")}</div>`).join(""));
}
function investigate(r, o, b, slot) {
  if (!R[r] || !Number.isSafeInteger(o) || o < 0) return missing();
  if (o >= R[r].size) {
    main.innerHTML = panel(empty(`${offset(o)} is outside ${R[r].name} (${R[r].size} B).`) +
      `<a class="item" href="#record=${r}">Open the full layout →</a>`);
    return;
  }
  const v = view = select(r, o, b, slot);
  const {a, peer, sides} = v;
  const labels = sides.map((s, i) => lane(i ? "B" : "A") + esc(fieldName(s))).join('<span class="arrow">↔</span>');
  const lead = v.relation && a.leaf && peer?.leaf && leadsAt[a.leaf.i].find(l => l[0] === peer.leaf.i || l[1] === peer.leaf.i);
  main.innerHTML = `<div class="bar"><div>
    <div class="kicker">Field inspection ${lead ? ' · ' + (lead[4] === "gap" ? "Opaque field" : "Name disagreement") : ""}</div>
    <h1 class="field-title">${labels} <span class="offset">${offset(o)}</span></h1></div>
    <div class="actions"><button class="quiet" id="copy">Copy findings</button></div></div>
    <div id="layout">${layout(v)}</div>
    ${sides.some(side => R[side.r].port?.state === "different") ?
      '<p class="note warn spaced">A record size, named offset or bitfield span differs in the port metadata. This view uses ARM Clang coordinates. Check the declarations and verify the original layout separately.</p>' : ""}
    <div class="columns"><div class="stack"><section class="panel" id="trail"></section>${crossFunctions(v)}${companionPanel(v)}</div>
    <div class="stack">${evidence(v)}${panel(title("Declarations") + sides.map((s, i) => pathBlock(s, i ? "B" : "A")).join(""))}
    ${peerList(v)}${parentList(a.r, o)}</div></div>`;
  trail(v);
  if ($("proofs")) paginate($("proofs"), v.proof.slice(1), proofBlock, 8);
  if ($("peers")) paginate($("peers"), v.peers.filter(p => p.r !== peer?.r), p =>
    `<a class="item" href="${fieldPath(a.r, a.o, p.r, a.leaf?.i)}"><div><strong>${esc(R[p.r].name)}</strong>
      <small>${esc(fieldName(p))} · ${esc(typeAt(p))}</small></div>${tag(p.relation.proof.length + " sites")}<span class="chev">›</span></a>`, 8);
  $("copy").onclick = () => copyBrief(v);
}
async function copyBrief(v) {
  const lines = ["## " + v.sides.map(s => R[s.r].name + "." + (memberPath(s.leaf) || fieldName(s))).join(" ↔ ") + " " + offset(v.a.o),
    "Source revision " + (D.meta.revision || "local") + ". ARM Clang source analysis.", ""];
  v.sides.forEach((s, i) => {
    const f = s.f;
    if (!f) return;
    lines.push(`- ${i ? "B" : "A"} · ${fieldLabel(s.leaf.i)} (${f.type}, ${f.bits ? "bit " + f.bit + ", width " + f.bits : f.size + " B"}) · ${siteText(f.site)} · ${reads(f)} reads, ${writes(f)} writes, ${f.uses.A || 0} address uses`);
  });
  if (v.peer) lines.push("", v.relation ?
    `Hypothesis only. ${v.proof.length} source connections and ${v.relation.anchors.length} matching named coordinates. Check object identity and lifetime.` :
    "Manual offset comparison. No direct connection found.");
  for (const proof of v.proof.slice(0, 3)) {
    const [kind, label, s, t] = proof;
    lines.push(`- ${kind} · ${label} · ${siteText(s)}${t == null ? "" : " ↔ " + siteText(t)} · ${endpoints(proof)}`);
  }
  lines.push("", "### Declaration references across all objects, enclosing members and indices");
  for (const {event: [, fn, s, m], key} of v.events.slice(0, 40))
    lines.push(`- ${key} · ${modes[m]} · ${FN[fn].name} · ${siteText(s)} · ${D.sites[s][2]}`);
  if (v.events.length > 40) lines.push("First 40 of " + v.events.length + " direct references.");
  const text = lines.join("\n");
  try { await navigator.clipboard.writeText(text); }
  catch {
    const area = document.createElement("textarea");
    area.className = "copyarea"; area.value = text;
    document.body.append(area); area.select();
    if (!document.execCommand("copy")) {
      message("Copy the selected text, then click outside it.");
      area.onblur = () => area.remove();
      return;
    }
    area.remove();
  }
  message("Findings copied as Markdown.");
}
function recordPage(id, o) {
  const r = R[id];
  if (!r) return missing();
  const sorted = [...r.fields].sort((a, b) => F[a].off - F[b].off);
  main.innerHTML = `<div class="bar"><div><div class="kicker">${r.kind} · ${count(r.size)} bytes · ${count(r.fields.length)} fields</div>
    <h1>${esc(r.name)}</h1>${loc(r.site)}</div>
    <form id="jump" data-record="${id}" class="actions"><input id="byte" class="input" aria-label="Byte offset" size="9" value="${hex(o)}">
    <button class="primary" type="submit">Inspect byte</button></form></div>
    <div class="columns"><div>${panel(title("Declared layout", tag(count(r.uses) + " references")) +
    `<div class="divider">${sorted.map(i => {
      const f = F[i];
      return `<a class="item ${o >= f.off && o < f.off + f.size ? "selected" : ""}" href="${fieldLink(i)}">
        <span class="num">${offset(f.off)}</span><div><strong>${esc(f.name || "(anonymous)")}</strong>
        <small>${esc(f.type)} · ${f.bits ? "bit " + f.bit + ", width " + f.bits : f.size + " B"} · ${count(useCount(f))} references</small></div>
        ${leadsAt[i].length ? tag(leadsAt[i].length + " leads", "good") : ""}
        ${f.class !== "named" ? tag(f.class, "warn") : ""}<span class="chev">›</span></a>`;
    }).join("")}</div>`)}</div>
    <div class="stack">${parentList(id, o)}
    ${panel(title("Linked records", tag(count(pairs[id].size))) +
    [...pairs[id]].sort((a,b) => b[1].proof.length-a[1].proof.length).map(([rid, rel]) =>
      `<a class="item" href="${fieldPath(id, o, rid)}"><div><strong>${esc(R[rid].name)}</strong><small>${rel.proof.length} sites · ${rel.anchors.length} named coordinates</small></div></a>`).join(""))}</div></div>`;
}
function functionPage(id) {
  const fn = FN[id];
  if (!fn) return missing();
  const events = byFn[id].map(event => ({event, key:"A"}));
  view = {events, fnView:true};
  const ids = unique(events.map(({event}) => event[0]));
  main.innerHTML = `<div class="bar"><div><div class="kicker">Function · ${fn.addr ? hex(fn.addr, 8) + " · " + fn.size + " bytes" : "source only"}</div>
    <h1>${esc(fn.name)}</h1>${source(D.files[fn.file], fn.line)}</div></div>
    <div class="columns"><section id="trail" class="panel"></section>${panel(title("Touched fields", tag(ids.length)) +
    ids.map(i => `<a class="item" href="${fieldLink(i)}"><div><strong>${esc(fieldLabel(i))}</strong>
      <small>${offset(F[i].off)} · ${esc(F[i].type)}</small></div><span class="chev">›</span></a>`).join(""))}</div>`;
  trail(view, true);
}
function globalPage(id, o) {
  if (!G[id]) return missing();
  const [name, address, rid, ptr, n, site] = G[id];
  const siblings = G.flatMap(([label, addr, r, depth, size], i) => {
    const extent = (depth ? 4 : r != null ? R[r].size : 1) * Math.max(1, size);
    return label === name && address === addr && o < extent ? [i] : [];
  });
  const rows = siblings.map(i => {
    const [, , r, depth, count, s] = G[i];
    if (r == null || !R[r].size) return "";
    const stride = depth ? 4 : R[r].size;
    const byte = o % stride;
    const prefix = count ? "[" + Math.floor(o / stride) + "] " : "";
    const code = prefix + (depth ? "Pointer slot · target address unknown" : storagePaths(r, byte) || "No member");
    return `<div class="group"><div class="bar"><div><h3>${esc(R[r].name)}${" *".repeat(depth)}${count ? "[" + count + "]" : ""}</h3>
      ${D.globalSites[i].map(site => loc(site)).join("<br>")}</div><a class="quiet" href="${depth ? "#record=" + r : fieldPath(r, byte)}">${depth ? "Target layout" : "Inspect " + offset(byte)} →</a></div>
      <code>${esc(code)}</code></div>`;
  }).join("");
  main.innerHTML = `<div class="bar"><div><div class="kicker">Global · ${address != null ? hex(address + o, 8) : "unmapped"}</div>
    <h1>${esc(name)}</h1>${loc(site)}</div></div>` + panel(title("Declared storage", tag(ptr ? "pointer" : rid == null ? "symbol" : "inline storage")) +
    `<div class="pad divider"><p class="note">${ptr ? "The address identifies a four-byte pointer slot. Its target lives elsewhere. Follow the target layout without assuming a fixed RAM address." :
      rid == null ? "The optional port index supplies a symbol address. There is no matching record declaration in this scan." :
      "The source declares a record by value. Compare the views below at the selected byte. An address alone does not identify the active interpretation."}</p></div>` + rows);
}

function renderLeads() {
  const q = leadText.trim().toLowerCase();
  const rows = D.leads.filter(([a, b, , , k]) => (!leadKind || k === leadKind) &&
    (!q || (fieldLabel(a) + " " + fieldLabel(b) + " " + offset(F[b].off)).toLowerCase().includes(q)));
  $("leadSummary").textContent = count(rows.length) + " candidate pairs";
  $("leadList").innerHTML = rows.length ? "" : empty("No candidates match these filters.");
  paginate($("leadList"), rows, ([a, b, ri, rank, kind]) => {
    const rel = D.relations[ri], f = F[b];
    return `<a class="item" href="${fieldPath(F[a].record, f.off, f.record, a)}">
      <span class="num">${offset(f.off)}</span><div>
      <div class="dual"><code>${esc(fieldLabel(a))}</code><span>↔</span><code>${esc(fieldLabel(b))}</code></div>
      <small>${kind === "gap" ? "Opaque span" : "Different names"} · ${rel.proof.length} ${rel.declarationsOnly ? "declaration links" : "source links"} · ${rel.anchors.length} matching coordinates · B has ${reads(f)} reads, ${writes(f)} writes</small></div>
      ${tag("Score " + rank, "good")}<span class="chev">›</span></a>`;
  }, leadLimit);
}
function leadsPage() {
  main.innerHTML = `<div class="bar"><div><div class="kicker">Discovery queue</div><h1>Candidate field relationships</h1></div>
    <input class="input" id="leadQuery" value="${esc(leadText)}" placeholder="Filter type, field or +0x…" aria-label="Filter candidates"></div>
    <p class="note">Every candidate has a source connection. Opaque spans contain an accessed, named member in another view.
    Scores prioritize review effort. They do not measure confidence. <a href="#coverage">How ranking works →</a></p>
    <div class="panel spaced"><div class="heading"><h2 id="leadSummary"></h2><div class="filters">
    ${[["","All"],["gap","Opaque spans"],["names","Different names"]].map(([key, label]) =>
      `<button class="${leadKind === key ? "active" : ""}" data-kind="${key}">${label}</button>`).join("")}
    </div></div><div class="divider" id="leadList"></div></div>`;
  $("leadQuery").oninput = e => { leadText = e.target.value; renderLeads(); };
  renderLeads();
}
function coveragePage() {
  const stats = [["Records", R.length], ["Fields", F.length], ["Typed references", D.uses.length],
    ["Functions", FN.length], ["ROM ranges", FN.filter(fn => fn.addr).length], ["Source-linked pairs", D.relations.length],
    ["Opaque leads", D.leads.filter(l => l[4] === "gap").length], ["Skipped files", D.errors.length]];
  const ports = R.filter(r => r.port);
  const counts = ["agree", "partial", "different"].map(k => [k, ports.filter(r => r.port.state === k).length]);
  main.innerHTML = `<div class="bar"><div><div class="kicker">Index provenance</div><h1>Coverage and interpretation</h1></div></div>
    <div class="metricgrid">${stats.map(([label, value]) => panel(`<div class="pad"><strong>${count(value)}</strong>${label}</div>`)).join("")}</div>
    <div class="columns"><div class="stack">${panel(title("What the evidence shows") + `<div class="pad divider">
      <p><strong>Observed in C.</strong> Clang resolves a member expression to its declaring record. Assignments are writes, compound assignments and increments are modifications, and address-taking, including array decay, is recorded separately. Each source expression counts once per field and mode. A nested by-value base is a path to its terminal field. A pointer base is read.</p>
      <p><strong>Possible relationships.</strong> A call argument, prototype or return slot with a distinct record type is compared to a unique external function definition. Explicit pointer conversions and alternate declarations of a global can also establish links. Shared field positions support these connections. Offset coincidence alone creates no links.</p>
      <p><strong>Storage and identity.</strong> Array dimensions use declared row strides. A pointer stops inline traversal. A shared header declaration cannot select a private completion from an arbitrary source file. Repeated private tags remain separate by declaration site.</p>
      <p><strong>Questions to check.</strong> Do both functions really receive the same object? Does a lifetime boundary separate the uses? Are either side’s pointer types tentative? Different record sizes, common base types, casts and generic callees can all produce misleading pairings.</p>
      <p class="note warn"><strong>Source analysis only.</strong> This explorer does not prove execution, physical memory contents, agbcc layout, ROM identity or indirect reads and writes. Arrays are summarized at the declared field. Size-only expressions are excluded. Macros can collapse multiple expressions to one location. Source excerpts are capped at 230 characters.</p>
    </div>`)}
    ${panel(title("How ranking works") + `<div class="pad divider"><p>A source-linked opaque span earns 8 points, an identical span 4 and a named candidate with both reads and writes 3. Matching non-generic named coordinates add up to 6, link sites up to 4, and log₂(1 + references) rounded down adds up to 4. The maximum is 29.</p>
    <p>Opaque names include numbered unknowns, padding and reserved members. Different-name leads require equal byte spans, references on each side and at least one read or write on side B. Bitfields are excluded both as candidates and from the shared coordinates used for scoring.</p></div>`)}
    ${panel(title("Files skipped after syntax diagnostics", tag(D.errors.length, "warn")) +
    D.errors.map(([file, line, text]) => `<div class="group"><code>${esc(file)}</code><p class="small">${esc(text)}</p></div>`).join(""))}
    </div><div class="stack">${panel(title("Source snapshot") + `<div class="pad divider"><code>${esc(D.meta.revision || "Local")}</code>
      <p class="spaced">${count(D.meta.checked)} source files checked by digest. ${count(D.meta.unresolved || 0)} unresolved access records.</p>
      <p class="small">Function addresses come from PROGRESS.json. RAM symbols and independent type offsets come from optional port metadata.</p>
      <p><code>${esc(D.meta.flags.join(" "))}</code></p></div>`)}
    ${panel(title("Port offset checks", tag(ports.length + " records")) + `<div class="pad divider">
      <p>Shared header tags are compared by record size and named member coordinates. Port bitfields encode a word base and a bit displacement. Field Lab converts them to byte and local bit, then checks the start and width. A missing coordinate gives partial coverage. Signedness and member types require separate checks.</p>
      <div class="table">${counts.map(([key, n]) => `<div class="row"><span>${key}</span><strong>${n}</strong></div>`).join("")}</div>
      <p class="small spaced">Port stamp <code>${esc(D.meta.portStamp || "unavailable")}</code></p>
      ${D.meta.portFailed?.length ? `<p class="small">Port failures · ${esc(D.meta.portFailed.join(", "))}</p>` : ""}
      </div>` + R.map((r,i) => r.port?.state === "different" ? `<a class="item" href="#record=${i}">${esc(r.name)} →</a>` : "").join(""))}
    </div></div>`;
}
function demo() {
  const r = R.findIndex(r => r.name === "SabataActorState");
  const b = R.findIndex(r => r.name === "SabataAttackActor");
  if (r >= 0 && b >= 0 && R[r].size > 0x4e2) investigate(r, 0x4e2, b);
  else if (D.leads.length) {
    const [a, c] = D.leads[0];
    investigate(F[a].record, F[c].off, F[c].record, a);
  } else if (R.length) investigate(0, 0);
  else main.innerHTML = empty("There are no records in this index.");
}
function missing() {
  main.innerHTML = panel(empty("The selected entry is missing from this snapshot.") +
    '<a class="item" href="#demo">Open the example investigation →</a>');
}
function route() {
  hideSuggest();
  mode = ""; scope = ""; view = null;
  const path = location.hash.slice(1), params = new URLSearchParams(path);
  const n = key => params.has(key) && /^-?\d+$/.test(params.get(key)) ? Number(params.get(key)) : null;
  const page = ["leads", "coverage"].includes(path) ? path : "inspect";
  for (const name of ["inspect", "leads", "coverage"]) $(name).classList.toggle("active", page === name);
  $("query").value = params.get("q") || "";
  if (page === "leads") leadsPage();
  else if (page === "coverage") coveragePage();
  else if (params.has("q")) searchList(params.get("q"));
  else if (params.has("record")) recordPage(n("record"), n("o") ?? 0);
  else if (params.has("fn")) functionPage(n("fn"));
  else if (params.has("g")) globalPage(n("g"), n("o") ?? 0);
  else if (params.has("r")) investigate(n("r"), n("o") ?? 0, n("b"), n("field"));
  else demo();
  if (view?.a) $("query").value = R[view.a.r].name + offset(view.a.o);
  document.title = (main.querySelector("h1")?.innerText || "Boktai 3") + " · Field Lab";
  window.scrollTo(0, 0);
}
function go(hash) {
  if (location.hash === hash) route();
  else location.hash = hash;
}
function wire() {
  $("examples").innerHTML = `<span class="small">Try</span><a href="#demo">SabataActorState+0x4E2</a>` +
    ["ChaseActor.base.tracking.flags", "unknown", "02000598", "0817E6E0"].map(q =>
      `<a href="${target(q)}">${esc(q)}</a>`).join("");
  const list = document.createElement("datalist");
  list.id = "typeNames";
  list.innerHTML = unique(R.filter(r => !r.anonymous).map(r => r.name)).sort().map(name =>
    `<option value="${esc(name)}"></option>`).join("");
  document.body.append(list);
  $("query").oninput = suggest;
  $("query").onfocus = () => $("query").select();
  $("query").onkeydown = e => {
    if (e.key === "Escape") { hideSuggest(); $("query").blur(); return; }
    if (!["ArrowDown", "ArrowUp"].includes(e.key)) return;
    e.preventDefault();
    if (!selections.length) suggest();
    if (!selections.length) return;
    highlight = (highlight + (e.key === "ArrowDown" ? 1 : -1) + selections.length) % selections.length;
    $("suggest").querySelectorAll("[data-hit]").forEach((el, i) => el.classList.toggle("focus", i === highlight));
    $("suggest").querySelector(".focus")?.scrollIntoView({block:"nearest"});
  };
  document.addEventListener("submit", e => {
    e.preventDefault();
    if (e.target.id === "search") {
      const q = $("query").value.trim();
      if (!q) return;
      const rows = find(q);
      const hash = highlight >= 0 ? describeHit(selections[highlight])[0] :
        rows.length === 1 || (rows[0]?.[4] === 0 && rows[1]?.[4] !== 0) ? describeHit(rows[0])[0] : target(q);
      hideSuggest(); $("query").blur(); go(hash);
    } else if (e.target.id === "compare") {
      const q = $("peerName").value.trim().replace(/^(struct|union)\s+/i, "").toLowerCase();
      const matches = R.flatMap((r, i) => r.name.toLowerCase() === q && i !== view.a.r ? [i] : []);
      if (!matches.length) return message("Choose a different, exact record tag.");
      if (matches.length > 1) {
        $("suggest").innerHTML = matches.map(i =>
          `<a class="item" href="${fieldPath(view.a.r, view.a.o, i)}"><strong>${esc(R[i].name)}</strong>${esc(siteText(R[i].site))}</a>`).join("");
        $("suggest").hidden = false; window.scrollTo(0, 0); return;
      }
      go(fieldPath(view.a.r, view.a.o, matches[0], view.a.leaf?.i));
    } else if (e.target.id === "jump") {
      const byte = number($("byte").value.trim().replace(/^\+/, ""));
      if (byte == null) return message("Enter a decimal offset or 0x-prefixed hex.");
      go(fieldPath(Number(e.target.dataset.record), byte));
    }
  });
  document.addEventListener("click", e => {
    if (!e.target.closest(".entry")) hideSuggest();
    const chosen = e.target.closest("#suggest a");
    if (chosen) {
      hideSuggest();
      if (chosen.hash === location.hash) route();
    }
    const el = e.target.closest("button");
    if (!el) return;
    const d = el.dataset;
    if ("byte" in d) go(fieldPath(view.a.r, Number(d.byte), view.b));
    if ("mode" in d) { mode = d.mode; trail(view, view.fnView); }
    if ("scope" in d) { scope = d.scope; trail(view); }
    if ("kind" in d) { leadKind = d.kind; leadsPage(); }
  });
  document.addEventListener("keydown", e => {
    if (["INPUT", "SELECT", "TEXTAREA"].includes(e.target.tagName) || e.ctrlKey || e.metaKey || e.altKey) return;
    if (e.key === "/") { e.preventDefault(); $("query").focus(); }
    if (e.key === "Escape") hideSuggest();
    if (view?.a && ["ArrowLeft","ArrowRight"].includes(e.key)) {
      const byte = view.a.o + (e.key === "ArrowLeft" ? -1 : 1);
      if (byte >= 0 && byte < R[view.a.r].size) go(fieldPath(view.a.r, byte, view.b));
    }
  });
  let width = cols();
  window.addEventListener("resize", () => {
    if (width !== cols() && view?.a) $("layout").innerHTML = layout(view);
    width = cols();
  });
  window.addEventListener("hashchange", route);
}
async function start() {
  if (!window.DecompressionStream) throw new Error("Open in a recent browser with gzip DecompressionStream support.");
  const payload = $("catalog");
  const compressed = Uint8Array.from(atob(payload.textContent.trim()), c => c.charCodeAt(0));
  payload.remove();
  const stream = new Blob([compressed]).stream().pipeThrough(new DecompressionStream("gzip"));
  D = await new Response(stream).json();
  indexCatalog();
  wire();
  route();
}
start().catch(err => { main.innerHTML = empty("Unable to open the index. " + err.message); console.error(err); });
