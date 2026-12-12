// Everything in this page is computed from the embedded measurement book.
// No engine, network requests, external assets or game data are required.
const $ = id => document.getElementById(id);
const book = JSON.parse($('book').textContent);
const { plan, runs, grid, info, fork } = book;
const fields = Object.keys(plan.watch), width = plan.x.values.length, height = plan.y.values.length;
const esc = v => String(v).replace(/[&<>"']/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' })[c]);
const val = v => v === null ? '—' : Array.isArray(v) ? v.map(val).join(' → ') : String(v);
const level = v => v === null ? 'Off' : Array.isArray(v) ? v.join('+') || 'Idle' : v;
const coord = i => plan.x.label + ' ' + level(plan.x.values[i % width]) + ' · ' +
  plan.y.label + ' ' + level(plan.y.values[Math.floor(i / width)]);
const inputText = id => runs[id].events.map(e => e.keys.join('+') + ' @' + e.at + (e.frames === 1 ? '' : ' ×' + e.frames)).join('   ') || 'Idle';
const palette = ['#69cfaf', '#f9bf89', '#aebcf8', '#f2da7f', '#dfa9cc', '#7cd2df', '#abc989', '#f79586'];
const marks = ['◆', '●', '▲', '■', '✚', '◇', '◉', '✦'];
const swatch = bucket => `<span class="dot" style="--color:${bucket.color}">${bucket.mark}</span>`;
const htmlOptions = options => options.map((name, i) => `<option value="${i}">${esc(name)}</option>`).join('');
const describe = m => m.field + ' ' + m.op + (m.value == null ? '' : ' ' + m.value);
let group = plan.group, model, filter = null, windowBucket = null;
let selected = book.focus, anchor = null, leftId, rightId = grid[selected];
let rows = [], tick = 0, timer = null;

function labelOf(values) {
  if (group === plan.group) {
    const match = plan.names?.find(n => JSON.stringify(n.values) === JSON.stringify(values));
    if (match) return match.label;
  }
  return values.map((v, i) => group[i].field + ' ' + val(v)).join(' · ');
}
const nameOf = id => labelOf(outcome(book, id, group));

function regroup(next) {
  group = next;
  filter = windowBucket = null;
  model = classify(book, group);
  model.buckets.forEach((b, i) => {
    b.name = labelOf(b.values);
    b.color = palette[i] ?? `hsl(${(137 * i) % 360} 58% 76%)`;
    b.mark = marks[i] ?? String(i + 1);
  });
  $('count').textContent = model.buckets.length;
  $('lens').title = group.map(describe).join(' · ');
}

function buildMap() {
  const minWidth = Math.max(20, ...plan.x.values.map(v => String(level(v)).length * 8 + 5));
  const matrix = $('matrix');
  matrix.style.gridTemplateColumns = `max-content repeat(${width},minmax(${minWidth}px,1fr))`;
  matrix.style.setProperty('--height', Math.min(38, Math.max(18, Math.round(294 / height))) + 'px');
  let html = '<span></span>' + plan.x.values.map(v => `<span class="level">${esc(level(v))}</span>`).join('');
  grid.forEach((id, i) => {
    if (i % width === 0) html += `<span class="level">${esc(level(plan.y.values[Math.floor(i / width)]))}</span>`;
    html += `<button class="cell" data-i="${i}" id="cell${i}"></button>`;
  });
  matrix.innerHTML = html;
  matrix.onclick = e => {
    const i = e.target.dataset.i;
    if (i !== undefined) selectCell(+i, e.shiftKey, true);
  };
  matrix.onmouseover = e => { if (e.target.dataset.i !== undefined) inspect(+e.target.dataset.i); };
  matrix.onmouseleave = () => inspect(selected);
  matrix.onkeydown = e => {
    const j = Number(e.target.dataset.i);
    if (!Number.isInteger(j)) return;
    const moves = { ArrowUp: -width, ArrowDown: width, ArrowLeft: -1, ArrowRight: 1, Home: -j, End: grid.length - 1 - j };
    if (e.key in moves || e.key === 'Enter' || e.key === ' ') {
      e.preventDefault();
      const i = Math.max(0, Math.min(grid.length - 1, j + (moves[e.key] ?? 0)));
      selectCell(i, e.shiftKey, true);
    }
  };
}

function inspect(i) {
  $('inspect').textContent = i === null ? nameOf(rightId) + ' · ' + inputText(rightId) :
    coord(i) + '   /   ' + model.cells[i].name + '   /   ' + inputText(grid[i]);
}

function paintMap() {
  model.cells.forEach((bucket, i) => {
    const el = $('cell' + i);
    const row = Math.floor(i / width), col = i % width;
    const highlight = bucket === windowBucket && row >= bucket.top && row <= bucket.bottom && col >= bucket.left && col <= bucket.right;
    const pinned = i === anchor, chosen = i === selected;
    el.className = 'cell' + (filter && bucket !== filter ? ' dim' : '') + (pinned ? ' pinned' : '') +
      (chosen ? ' chosen' : '') + (highlight ? ' window' : '');
    el.style.setProperty('--color', bucket.color);
    el.textContent = chosen ? pinned ? 'AB' : 'B' : pinned ? 'A' : bucket.mark;
    el.title = coord(i) + ' · ' + bucket.name + ' · ' + inputText(grid[i]);
    el.setAttribute('aria-label', (chosen ? 'B ' : '') + (pinned ? 'A ' : '') + el.title);
    el.tabIndex = i === (selected ?? 0) ? 0 : -1;
  });
  inspect(selected);
  $('all').disabled = !filter && !windowBucket;
  $('nearest').disabled = selected === null || model.buckets.length < 2;
  $('buckets').innerHTML = model.buckets.map((b, i) => `
    <button class="bucket ${filter === b ? 'focused' : ''} ${model.cells[selected] === b ? 'active' : ''}"
      data-bucket="${i}" aria-pressed="${filter === b}" title="${esc(b.name + ' · ' + b.key)}">
      ${swatch(b)}<span class="label">${esc(b.name)}</span>
      <span class="meter"><i style="width:${100 * b.cells.length / grid.length}%;--color:${b.color}"></i></span>
      <small>${b.cells.length}</small>
    </button>`).join('');
  const b = filter ?? model.cells[selected] ?? model.buckets[0];
  evidence(b);
  const range = (axis, low, high) => axis.label + ' ' + level(axis.values[low]) + (low === high ? '' : '–' + level(axis.values[high]));
  $('finding').innerHTML = `<h3>${swatch(b)}${esc(b.name)}</h3>
    <p>${esc(group.map((m, i) => describe(m) + ' = ' + val(b.values[i])).join(' · '))}</p>
    <p><strong>Largest block · ${b.area} cells</strong><br>${esc(range(plan.x, b.left, b.right))} · ${esc(range(plan.y, b.top, b.bottom))}</p>
    <p><strong>Shortest in grid</strong><br><code>${esc(inputText(grid[b.best]))}</code></p>
    <div class="bar"><button id="stable">Show block</button><button id="shortest">Select shortest</button></div>`;
  $('stable').onclick = () => {
    filter = windowBucket = b;
    selectCell(b.center);
  };
  $('shortest').onclick = () => {
    windowBucket = null;
    selectCell(b.best);
  };
}

$('buckets').onclick = e => {
  const btn = e.target.closest('[data-bucket]');
  if (!btn) return;
  const b = model.buckets[+btn.dataset.bucket];
  filter = filter === b ? null : b;
  windowBucket = null;
  if (filter) selectCell(b.best);
  else paintMap();
};
$('all').onclick = () => { filter = windowBucket = null; paintMap(); };
function selectCell(i, pin = false, focus = false) {
  if (pin) { anchor = i; leftId = grid[i]; }
  else {
    selected = i; rightId = grid[i];
    if (filter !== model.cells[i]) filter = windowBucket = null;
  }
  updatePair();
  if (focus) $('cell' + i).focus();
}
function nearest() {
  anchor = neighbor(selected, model.cells, width);
  leftId = anchor === null ? book.control : grid[anchor];
  updatePair();
}
$('nearest').onclick = nearest;
$('control').onclick = () => { anchor = null; leftId = book.control; updatePair(); };
$('swap').onclick = () => {
  [anchor, selected] = [selected, anchor];
  [leftId, rightId] = [rightId, leftId];
  filter = windowBucket = null;
  updatePair();
};

function runCard(id, index, side) {
  const label = index !== null ? coord(index) : id === book.control ? 'Fixed inputs only' : 'Omission trial';
  return `<div class="card">
    <div class="bar"><span class="badge">${side}</span><strong>${esc(nameOf(id))}</strong>
    <span class="spacer"></span><span class="mono">${esc(inputText(id))}</span></div>
    <div class="input-lane">${runs[id].events.map(e =>
      `<i title="${esc(e.keys.join('+'))} @${e.at}" style="left:${100 * e.at / plan.frames}%;width:${100 * e.frames / plan.frames}%"></i>`).join('')}</div>
    <p>${esc(label)}${id === book.verified ? ' · Cold replay ✓' : ''}</p></div>`;
}

function updatePair() {
  pause();
  paintMap();
  rows = compare(book, leftId, rightId);
  const differences = rows.filter(r => r.count);
  const first = differences[0]?.first, last = Math.max(...differences.map(r => r.last));
  const a = pad(runs[leftId].events, plan.frames), b = pad(runs[rightId].events, plan.frames);
  const forkAt = a.findIndex((v, t) => v !== b[t]);
  $('pair').innerHTML = runCard(leftId, anchor, 'A') + runCard(rightId, selected, 'B');
  $('split').innerHTML = (forkAt < 0 ? 'Identical controller inputs' : `Inputs split at +${forkAt}`) +
    (differences.length ? `<span>→</span><button id="jump">First watched Δ +${first} · ${esc(differences[0].field)}</button>
    <span class="muted">${differences.length} of ${rows.length} fields differ${last < plan.frames ? ' · rejoined at +' + (last + 1) : ' · still apart at end'}</span>` :
    `<span class="muted">All ${rows.length} watches agree through +${plan.frames}</span>`);
  if ($('jump')) $('jump').onclick = () => seek(first);
  $('proof').disabled = !book.proofs.length;
  seek(first ?? plan.frames);
}

function plot(row) {
  const n = plan.frames + 1;
  const all = [...row.left, ...row.right].filter((v, i) => i % 2 && v !== null);
  const min = Math.min(...all), max = Math.max(...all);
  const y = v => v === null ? 37 : max === min ? 19 : 32 - 26 * (v - min) / (max - min);
  const line = col => {
    let d = '';
    for (let i = 0; i < col.length; i += 2)
      d += (i ? 'V' : 'M0 ') + y(col[i + 1]) + 'H' + (col[i + 2] ?? n);
    return d;
  };
  let rects = '', start = null;
  for (let t = 0; t <= n; t++) {
    if (t < n && sample(row.left, t) !== sample(row.right, t)) start ??= t;
    else if (start !== null) {
      rects += `<rect x="${start}" width="${t - start}" height="39" fill="#fae6c7"/>`;
      start = null;
    }
  }
  return `<svg viewBox="0 0 ${n} 39" preserveAspectRatio="none" aria-hidden="true">
    ${rects}
    <path d="${line(row.left)}" vector-effect="non-scaling-stroke" stroke="var(--a)" stroke-width="2.6" fill="none"/>
    <path d="${line(row.right)}" vector-effect="non-scaling-stroke" stroke="var(--b)" stroke-width="1.8" fill="none"/>
  </svg>`;
}

function renderTracks() {
  const q = $('search').value.toLowerCase(), mode = $('filter').value;
  const shown = rows.filter(r => {
    if (!(r.field + ' ' + plan.watch[r.field] + ' ' + book.types[r.i]).toLowerCase().includes(q)) return false;
    switch (mode) {
      case 'different': return r.count;
      case 'now': return sample(r.left, tick) !== sample(r.right, tick);
      case 'back': return r.count && r.last < plan.frames;
      case 'end': return r.last === plan.frames;
      default: return true;
    }
  });
  $('tracks').innerHTML = shown.map(r => {
    const a = sample(r.left, tick), b = sample(r.right, tick);
    return `<div class="track field">
      <div><button data-field="${r.i}" class="quiet" title="${esc(plan.watch[r.field])}">${esc(r.field)}</button>
        <small>${esc(book.types[r.i])} · ${r.count} Δ</small></div>
      <span class="a ${a !== b ? 'diff' : ''}">${val(a)}</span><span class="b ${a !== b ? 'diff' : ''}">${val(b)}</span>
      <div class="graph" data-track="${r.i}" title="Click to seek">${r.plot ??= plot(r)}
        <i class="cursor" style="left:${100 * (tick + .5) / (plan.frames + 1)}%"></i></div>
      ${r.first === null ? '<span>—</span>' : `<button class="jump link" data-tick="${r.first}">+${r.first}</button>`}
    </div>`;
  }).join('') || '<p class="muted">No fields match this view. <button class="link" data-reset>Show all fields</button></p>';
}

function seek(t) {
  tick = Math.max(0, Math.min(plan.frames, t));
  $('seek').value = tick;
  $('tick').textContent = '+' + tick;
  $('tick').title = 'Port boundary ' + (fork.frame + tick);
  renderTracks();
}

function stepChange(direction) {
  const changes = new Set([0, plan.frames]);
  for (const r of rows) if (r.count) for (const col of [r.left, r.right])
    for (let i = 0; i < col.length; i += 2) changes.add(col[i]);
  const target = [...changes].filter(t => (t - tick) * direction > 0).sort((a, b) => direction * (a - b))[0];
  if (target !== undefined) seek(target);
}

function pause() {
  clearInterval(timer);
  timer = null;
  $('play').textContent = 'Play';
}
$('play').onclick = () => {
  if (timer) return pause();
  if (tick >= plan.frames) seek(0);
  $('play').textContent = 'Pause';
  timer = setInterval(() => { seek(tick + 1); if (tick >= plan.frames) pause(); }, 110);
};
$('prev').onclick = () => stepChange(-1);
$('next').onclick = () => stepChange(1);
$('seek').oninput = e => seek(+e.target.value);
$('search').oninput = renderTracks;
$('filter').onchange = renderTracks;
$('tracks').onclick = e => {
  const el = e.target, graph = el.closest('[data-track]');
  if (graph) seek(Math.floor((e.clientX - graph.getBoundingClientRect().left) / graph.clientWidth * (plan.frames + 1)));
  if (el.hasAttribute('data-tick')) seek(+el.dataset.tick);
  if (el.hasAttribute('data-reset')) { $('search').value = ''; $('filter').value = 'all'; renderTracks(); }
  if (el.hasAttribute('data-field')) showField(rows.find(r => r.i === +el.dataset.field));
};

function modal(title, html) {
  pause();
  $('heading').textContent = title;
  $('body').innerHTML = html;
  if (!$('dialog').open) $('dialog').showModal();
  $('dialog').scrollTop = 0;
}
$('close').onclick = () => $('dialog').close();

function showField(r) {
  const changes = new Set([0]);
  for (const col of [r.left, r.right]) for (let i = 0; i < col.length; i += 2) changes.add(col[i]);
  modal(r.field, `<p><code>${esc(book.types[r.i])} ${esc(plan.watch[r.field])}</code></p>
    <p>${r.count} differing samples. Each row is a boundary where at least one value changed, plus the initial state.</p>` +
    [...changes].sort((a, b) => a - b).map(t => {
      const a = sample(r.left, t), b = sample(r.right, t);
      return `<button class="proof mono" data-go="${t}"><span>+${t} · f${fork.frame + t}</span>
        <span class="a">A ${val(a)}</span><span class="b">B ${val(b)}</span><span>${a === b ? '=' : 'Δ'}</span></button>`;
    }).join(''));
  $('body').querySelectorAll('[data-go]').forEach(btn => btn.onclick = () => { seek(+btn.dataset.go); $('dialog').close(); });
}

function download(file, text, type = 'application/json') {
  const url = URL.createObjectURL(new Blob([text], { type }));
  const a = document.createElement('a');
  a.href = url; a.download = file; a.click();
  setTimeout(() => URL.revokeObjectURL(url), 30000);
}
const saveJson = (file, data) => download(file, JSON.stringify(data, null, 2) + '\n');
const command = 'nice -n 19 node tools/causeway/run.mjs';
$('export').onclick = () => {
  const record = certificate(book, rightId);
  modal('Reproduce B', `<p>Replay <strong>${esc(nameOf(rightId))}</strong> with the same local battery and build. The certificate contains inputs, file digests and the expected typed changes.</p>
    <pre>${esc(JSON.stringify(record.events, null, 2))}</pre>
    <p>Save replay.json in build/. From the project root, use the original build and battery options. A movie also requires --movie and --save. Replay reuses the recorded cut.</p><pre>${command} --replay build/replay.json</pre>
    <button id="saveRecord" class="primary">Save replay.json ↓</button>`);
  $('saveRecord').onclick = () => saveJson('replay.json', record);
};
$('csv').onclick = () => {
  const csv = [['boundary', 'port_frame', 'pad_A', 'pad_B', ...rows.flatMap(r => ['A ' + plan.watch[r.field], 'B ' + plan.watch[r.field]])]];
  const a = pad(runs[leftId].events, plan.frames), b = pad(runs[rightId].events, plan.frames);
  const names = mask => buttons.filter((_, i) => mask & (1 << i)).join('+');
  for (let t = 0; t <= plan.frames; t++) csv.push([t, fork.frame + t, names(a[t]), names(b[t]),
    ...rows.flatMap(r => [sample(r.left, t), sample(r.right, t)])]);
  download('causeway-pair.csv', csv.map(r => r.join(',')).join('\r\n') + '\r\n', 'text/csv');
};

function proofView(id) {
  const proof = book.proofs.find(p => p.id === id) ?? book.proofs[0];
  const parent = proof.id;
  const key = JSON.stringify(outcome(book, parent, group));
  const same = variant => JSON.stringify(outcome(book, variant.id, group)) === key;
  const matches = proof.variants.filter(same).length;
  modal('Which inputs are necessary?', `
    <p>Remove whole steps from a witness chosen under the original grouping. The remaining inputs stay at the same frames. Select a trial to compare it against the full sequence.</p>
    <div class="bar"><select id="witness" aria-label="Example">${htmlOptions(book.proofs.map(p => nameOf(p.id) + ' · ' + inputText(p.id)))}</select></div>
    <h3>${matches ? matches + ' subsets reproduce this group' : 'No proper subset reproduced this group at these timings'}</h3>
    <p>${esc(inputText(parent))} · ${proof.variants.length} subsets tested, including any identical masks. Grouping by ${esc(group.map(describe).join(', '))}.</p>
    ${proof.variants.map(v => {
      const removed = runs[parent].events.filter((_, i) => !(v.mask & (1 << i))).map(e => e.keys.join('+') + '@' + e.at);
      return `<button class="proof" data-id="${v.id}"><span>Drop ${esc(removed.join(', '))}</span><span class="${same(v) ? 'b' : 'a'}">${esc(nameOf(v.id))} ${same(v) ? '=' : '≠'}</span></button>`;
    }).join('')}`);
  $('witness').value = book.proofs.indexOf(proof);
  $('witness').onchange = e => proofView(book.proofs[+e.target.value].id);
  $('body').querySelectorAll('[data-id]').forEach(btn => btn.onclick = () => {
    leftId = +btn.dataset.id; rightId = parent;
    const i = grid.indexOf(leftId);
    anchor = i < 0 ? null : i;
    selected = grid.indexOf(parent);
    filter = windowBucket = null;
    updatePair(); $('dialog').close(); $('compare').scrollIntoView({ block: 'start' });
  });
}
$('proof').onclick = () => proofView(rightId);

$('info').onclick = () => {
  modal('Measurement record', `<p>Scene ${esc(fork.scene)} · VBlank ${fork.frame} · ${grid.length} cells · ${book.distinct ?? runs.length} distinct input streams including controls and omissions · ${book.callbacks} frame callbacks.</p>
    <p>All traces agreed through their shared input prefixes. The control matched again after the sweep. A fresh boot reproduced <code>${esc(inputText(book.verified))}</code> at every watched boundary. Other cells share an in-memory checkpoint.</p>
    <p>These are observations of the source port with video off. No claim of original hardware agreement. Labels interpret selected fields and can depend on the checkpoint.</p>
    <h3>Inputs and SHA-256 digests</h3><pre>${esc(JSON.stringify({ ...info, ...fork }, null, 2))}</pre>
    <h3>Watches</h3><pre>${fields.map((f, i) => esc(f + '   ' + book.types[i] + '   ' + plan.watch[f])).join('\n')}</pre>
    <div class="bar"><button id="raw">Measurement JSON ↓</button><button id="basePlan">Original plan ↓</button></div>`);
  $('raw').onclick = () => saveJson('results.json', book);
  $('basePlan').onclick = () => saveJson('plan.json', plan);
};
$('help').onclick = () => modal('Read the experiment', `
  <p>Cells with identical controller masks share one recording. Off skips steps using that axis. Times are frames from the fork. A gap counts from one press onset to the next.</p>
  <p><strong>A</strong> is the reference. Choose any cell as <strong>B</strong>. Shift-click to pin A. Nearest split finds the closest different group in grid steps. Control runs the fixed inputs only.</p>
  <p>Pick an outcome to isolate it. The largest block covers consecutive integer settings. Shortest means fewest frames with buttons down, then earliest finish, then fewest steps and earliest inputs within the grid.</p>
  <p>First Δ is the earliest boundary where a watched field differs. Rejoining covers the remaining watched samples only. A null pointer shows as —. Click any trace to seek.</p>
  <p><kbd>↑ ↓ ← →</kbd> Move in a focused map. <kbd>Shift</kbd> + arrows moves the reference. Elsewhere <kbd>← →</kbd> step one frame. <kbd>[</kbd> <kbd>]</kbd> jump between changes. <kbd>Space</kbd> plays. <kbd>/</kbd> searches. <kbd>Esc</kbd> closes dialogs.</p>
  <p>A frame here is a port VBlank slot. The game may skip polling the controller. The report runs offline. Use Design a sweep to save a new plan for the local runner.</p>`);

let currentLens = 0;
function changeGroup(next) {
  currentLens = +$('lens').value;
  regroup(next);
  updatePair();
}
$('lens').innerHTML = htmlOptions(['Experiment outcome', ...fields.map(f => f + ' · final'), 'Custom measures']);
$('lens').onchange = e => {
  const i = +e.target.value;
  if (!i) return changeGroup(plan.group);
  if (i > fields.length) {
    $('lens').value = currentLens;
    return customGroup();
  }
  changeGroup([{ field: fields[i - 1], op: 'end' }]);
};

function customGroup() {
  modal('Group the measured runs', `<p>Recompute the map locally. One group contains runs with equal results on every selected measure.</p>
    <div id="measures"></div><div class="bar"><button id="add">+ Measure</button>
    <button id="apply" class="primary">Regroup</button></div>
    <p class="muted">Entries counts transitions into a value after the fork. First returns its earliest boundary. Duration counts completed frames at that value. Path ignores time spent at each successive value.</p>`);
  function add(m) {
    const div = document.createElement('div');
    div.className = 'bar';
    div.innerHTML = `<select aria-label="Field">${htmlOptions(fields)}</select><select aria-label="Measure">${htmlOptions(operators)}</select>
      <input type="number" required step="any" aria-label="Value" value="${m.value ?? 0}"><button aria-label="Remove">✕</button>`;
    $('measures').append(div);
    const [field, op, value, remove] = div.children;
    field.value = fields.indexOf(m.field); op.value = operators.indexOf(m.op);
    op.onchange = () => { value.hidden = !['first', 'entries', 'duration'].includes(operators[op.value]); };
    op.onchange();
    remove.onclick = () => { if ($('measures').childElementCount > 1) div.remove(); };
  }
  group.forEach(add);
  $('add').onclick = () => { if ($('measures').childElementCount < 6) add({ field: fields[0], op: 'max' }); };
  $('apply').onclick = () => {
    for (const input of $('measures').querySelectorAll('input'))
      if (!input.hidden && !input.reportValidity()) return;
    const next = Array.from($('measures').children, div => {
      const [f, op, v] = div.children;
      return { field: fields[f.value], op: operators[op.value], ...(!v.hidden && { value: Number(v.value) }) };
    });
    $('lens').value = fields.length + 1;
    changeGroup(next); $('dialog').close();
  };
}
$('regroup').onclick = customGroup;

$('edit').onclick = () => {
  const draft = structuredClone(plan);
  if (group !== plan.group) {
    draft.group = group;
    delete draft.names;
    delete draft.target;
  }
  modal('Design a sweep', `<p>Start from these inputs and the current grouping. Save the plan and run it with your own port. This page never fabricates new measurements.</p>
    <div id="designer"></div>
    <details><summary>Edit complete plan</summary>
      <textarea id="editor" aria-label="Experiment JSON" spellcheck="false"></textarea></details>
    <p id="check"></p>
    <div class="bar"><button id="savePlan" class="primary">Save plan.json ↓</button><button id="reset">Reset</button></div>
    <p>Save plan.json in build/ and run this from the project root.</p>
    <pre>${command} --plan build/plan.json --out build/result.html</pre>
    <p class="muted">Supply the same battery and build options, or choose another checkpoint. The runner also checks field paths against the local types.</p>`);
  const editor = $('editor');
  const validate = () => {
    try {
      const p = JSON.parse(editor.value);
      const design = validatePlan(p);
      $('check').className = 'b';
      $('check').textContent = design.grid.length + ' grid cells · ' + design.grid.length * p.frames + ' grid frames · ' + Object.keys(p.watch).length + ' fields';
      $('savePlan').disabled = false;
      return p;
    } catch (e) {
      $('check').className = 'error'; $('check').textContent = e.message;
      $('savePlan').disabled = true;
    }
  };
  function design(p) {
    editor.value = JSON.stringify(p, null, 2);
    $('designer').innerHTML = `<div class="bar">
      <label>Observe <input type="number" min="1" id="frames" value="${p.frames}"> frames</label>
      <label>Settle <input type="number" min="0" id="settle" value="${p.settle ?? 0}"> frames</label></div>` +
      ['x', 'y'].map(k => {
        const levels = p[k].values.filter(n => n !== null);
        if (!levels.length || levels.some((n, i) => !Number.isInteger(n) || n !== levels[0] + i)) return '';
        return `<fieldset><legend>${esc(p[k].label)} · ${k}</legend><div class="bar">
          <label>From <input type="number" id="${k}from" value="${levels[0]}"></label>
          <label>To <input type="number" id="${k}to" value="${levels.at(-1)}"></label>
          <label><input type="checkbox" id="${k}off" ${p[k].values.includes(null) ? 'checked' : ''}> Include Off</label>
        </div></fieldset>`;
      }).join('') + p.steps.map((e, i) => `<div class="bar"><label>+${esc(e.at)} · ${esc(e.frames ?? 1)}f
        ${Array.isArray(e.keys) ? `<input id="chord${i}" value="${esc(e.keys.join('+'))}" aria-label="Step ${i + 1} buttons">` : esc(e.keys)}</label></div>`).join('');
    $('designer').oninput = () => {
      const next = structuredClone(p);
      next.frames = +$('frames').value; next.settle = +$('settle').value;
      for (const k of ['x', 'y']) if ($(k + 'from')) {
        const low = +$(k + 'from').value, high = +$(k + 'to').value;
        const length = Math.min(65, high - low + 1);
        next[k].values = Array.from({ length }, (_, i) => low + i);
        if ($(k + 'off').checked) next[k].values.unshift(null);
      }
      next.steps.forEach((e, i) => {
        if ($('chord' + i)) e.keys = $('chord' + i).value.split(/[+ ,]+/).filter(Boolean);
      });
      editor.value = JSON.stringify(next, null, 2); validate();
    };
    validate();
  }
  design(draft);
  editor.oninput = () => { $('designer').innerHTML = ''; validate(); };
  $('reset').onclick = () => design(draft);
  $('savePlan').onclick = () => { const valid = validate(); if (valid) saveJson('plan.json', valid); };
};

document.addEventListener('keydown', e => {
  if (e.defaultPrevented || e.ctrlKey || e.metaKey || e.altKey || $('dialog').open ||
      ['INPUT', 'SELECT', 'TEXTAREA'].includes(e.target.tagName)) return;
  if (e.key === '/') { e.preventDefault(); $('search').focus(); }
  else if (e.key === '?') $('help').click();
  else if (e.key === '[' || e.key === ']') stepChange(e.key === '[' ? -1 : 1);
  else if (e.key === 'ArrowLeft' || e.key === 'ArrowRight') { e.preventDefault(); seek(tick + (e.key === 'ArrowLeft' ? -1 : 1)); }
  else if (e.key === ' ' && e.target.tagName !== 'BUTTON') { e.preventDefault(); $('play').click(); }
});

document.title = plan.title + ' · Causeway';
$('meta').textContent = 'Wasm measured  /  Scene ' + (fork.scene ?? '—') + '  /  Fork ' + fork.frame;
$('question').textContent = plan.title;
$('note').textContent = plan.note ?? '';
$('stats').innerHTML = `<div><b>${grid.length}</b>grid cells</div><div><b>${plan.frames}</b>frames each</div><div><b>${fields.length}</b>fields</div>`;
$('xlabel').textContent = plan.x.label + ' →';
$('ylabel').textContent = '← ' + plan.y.label;
$('seek').max = plan.frames;
regroup(plan.group);
buildMap();
nearest();

function ruleText(rule) {
  return rule.terms.map(t => {
    const axis = { x: plan.x.label, y: plan.y.label, 'x+y': 'x + y', 'x-y': 'x − y' }[t.axis];
    return axis + ' ' + t.lo + (t.lo === t.hi ? '' : '–' + t.hi);
  }).join('  ·  ');
}

function evidence(b) {
  const rule = b.rule ??= timingRule(book, b);
  const signals = b.signals ??= separators(book, b);
  const first = signals[0];
  $('evidence').innerHTML = `<div>
    <span class="tiny">${rule.extra ? 'Covering range' : 'Exact on this grid'} · ${b.cells.length} of ${grid.length} cells</span>
    <strong>${esc(ruleText(rule) || 'All tested settings')}${rule.extra ? ' · ' + rule.extra + ' extra' : ''}</strong>
    </div><div><span class="tiny">Earliest separating field</span>
    <strong>${first ? esc(first.field) + ' at +' + first.t + ' · ' + esc(first.values.slice(0, 4).join(', ')) + (first.values.length > 4 ? '…' : '') : 'No single field separates'}</strong></div>
    <button id="explain">Inspect evidence ↗</button>`;
  $('explain').onclick = () => {
    const outsiders = grid.length - b.cells.length;
    modal(b.name + ' · evidence', `
      <h3>Timing rule</h3>
      <p class="match"><b>${esc(ruleText(rule) || 'All tested settings')}</b><br>
      Covers all ${b.cells.length} cells in this group and ${rule.extra} of the ${outsiders} others.</p>
      <p>x = ${esc(plan.x.label)}. y = ${esc(plan.y.label)}. Ranges include both ends. Off and button lists never satisfy a numeric term.</p>
      <p>Causeway bounds this group on x, y, their sum and their difference. It tests all combinations of these bounds, minimizing extra cells and then the number of terms. No prediction outside the sampled grid.</p>
      <h3>When can you tell?</h3>
      <p>At each field’s first separating boundary, the values below appear in this group and in none of the ${outsiders} other cells. This association can include the grouping fields themselves. It does not establish a causal mechanism.</p>
      ${signals.map((s, i) => `<button class="proof" data-signal="${i}"><span>+${s.t} · ${esc(s.field)}
        <small>${esc(plan.watch[s.field])}</small></span><span class="mono">${esc(s.values.join(', '))}</span></button>`).join('') || '<p>No single field separates these groups with complete data.</p>'}
      <h3>All matching inputs</h3>
      <p>Choose a schedule to load it and its nearest different neighbor.</p>
      ${b.cells.map(i => `<button class="proof" data-match="${i}"><span>${esc(coord(i))}</span><span class="mono">${esc(inputText(grid[i]))}</span></button>`).join('')}`);
    $('body').querySelectorAll('[data-match]').forEach(el => el.onclick = () => {
      selected = +el.dataset.match;
      rightId = grid[selected]; windowBucket = null;
      nearest(); $('dialog').close();
    });
    $('body').querySelectorAll('[data-signal]').forEach(el => el.onclick = () => {
      const s = signals[+el.dataset.signal];
      if (model.cells[selected] !== b) { selected = b.best; rightId = grid[selected]; }
      if (anchor === null || model.cells[anchor] === b) nearest();
      else updatePair();
      $('dialog').close(); $('search').value = s.field; $('filter').value = 'all'; seek(s.t);
      $('compare').scrollIntoView({ block: 'start' });
    });
  };
}
