/* The Atlas follows game concepts. Specialist tools open beside the dossier. */
'use strict';
studioHeader();
let catalogData, routeSequence = 0;
const kindNames = { place: 'Place', area: 'Area', scene: 'Room', char: 'Character', monster: 'Enemy', item: 'Item', system: 'Game system', actor: 'Game object', unit: 'Code subsystem', sprite: 'Sprite', package: 'Sprite package', file: 'Script', song: 'Music / sound', beat: 'Story event', cut: 'Story scene', tileset: 'Tileset', bgtiles: 'Map tiles' };
const groupDescriptions = { places: 'Walk through the world, from each place to its rooms, inhabitants, music, and story events.', characters: 'Meet the cast through their dialogue, portraits, appearances, and the code that brings them to life.', enemies: 'From the bestiary to behavior: find an enemy’s family, artwork, encounters, and actual C.', items: 'Find equipment and supplies, their icons and text, and the rooms whose scripts place them.', systems: 'Look inside the mechanics. These editorial entry points collect named code subsystems and the game objects they control.', story: 'Follow the story-progress values recovered from the scripts: where they are set and which events and doors they affect.' };
const anchor = id => '#' + encodeURIComponent(id);
const conceptURL = id => '/atlas' + anchor(id);
const api = async url => { const r = await fetch(url); if (!r.ok) throw Error(r.status === 404 ? 'This concept is not in the current index.' : `The game index could not load (${r.status}).`); return r.json(); };
const link = (id, text) => `<a href="${anchor(id)}">${esc(text)}</a>`;
const codeLink = (addr, text) => `<a href="/code#${encodeURIComponent(addr)}" data-peek>${esc(text)}</a>`;
const captureURL = scene => `/api/live/file/captures/scene_${String(scene).padStart(4, '0')}/screen.png`;
const thumb = (kind, hash, size, options = {}) => `<span class="pic" data-kind="${kind}" data-hash="${esc(hash)}" data-size="${size}" data-options="${esc(JSON.stringify(options))}"></span>`;
function picture(e, size = 48) {
  if (e.kind === 'monster' && e.palette) return thumb('big', e.palette.sprite, size, { pool: e.palette.pool });
  if (e.portrait) return thumb('big', e.portrait.sprite, size, { pool: e.portrait.pool, frame: e.portrait.frame });
  if (e.icon) { const [hash, frame] = e.icon.split('/'); return thumb('spr', hash, size, { frame: +frame }); }
  if (e.kind === 'sprite') return thumb('big', e.key || e.id.slice(7), size);
  if (e.kind === 'package') return thumb('spr', e.key || e.id.slice(4), size);
  const shot = e.kind === 'scene' ? e.shot && +(e.key || e.id.slice(6)) : typeof e.shot === 'number' ? e.shot : null;
  return shot != null && shot !== false ? `<img class="shot" alt="Captured game screen" loading="lazy" src="${captureURL(shot)}">` : '';
}
const observer = new IntersectionObserver(entries => {
  for (const entry of entries) if (entry.isIntersecting) {
    const el = entry.target; observer.unobserve(el);
    spriteThumb(el.dataset.kind, el.dataset.hash, +el.dataset.size, JSON.parse(el.dataset.options)).then(cv => {
      if (cv && el.isConnected) el.replaceChildren(cv);
    }).catch(() => { if (el.isConnected) el.remove(); });
  }
}, { rootMargin: '120px' });
function hydrate() { document.querySelectorAll('.pic[data-hash]').forEach(el => observer.observe(el)); }
const card = e => `<a class="concept-card" href="${anchor(e.id)}">${picture(e)}<span><strong>${esc(e.title)}</strong><small>${esc(kindNames[e.kind] || e.kind)}${e.description ? ' · ' + esc(e.description) : ''}</small></span></a>`;
function cards(items, id, limit = 18) {
  return `<div class="cards" id="${id}">${items.slice(0, limit).map(card).join('')}</div>${items.length > limit ? `<button class="more-button" data-more="${id}">Show all ${items.length}</button>` : ''}`;
}
let moreItems = {};
function registerCards(items, id, limit = 18) { moreItems[id] = items; return cards(items, id, limit); }
function home() {
  const count = catalogData.counts;
  return `<section class="hero"><div><div class="eyebrow">Boktai 3 · Inside the game</div><h1>Every place has<br>a story. Follow it.</h1>
    <p class="lede">A room leads to a monster. A monster leads to its animation, its encounters, and the code that decides its next move. Explore the whole game through the things you know.</p>
    <button class="start-search" data-search>Find a place, character, item… <span class="kbd">⌘K</span></button></div>
    <div class="hero-orbit" aria-hidden="true"><strong>☀</strong><span>World → characters → behavior<br>One connected game</span></div></section>
    <div class="portals">${catalogData.groups.map(g => `<a class="portal" href="${anchor('group:' + g.id)}"><span class="number">${g.items.length.toLocaleString()} →</span><b>${esc(g.title)}</b><small>${esc(groupDescriptions[g.id])}</small></a>`).join('')}</div>
    <h2>Follow a thread</h2><div class="trails">
      <article class="trail"><div class="eyebrow">From sunlight to C</div><h3>${link('system:sun', 'How does the sun work?')}</h3><p>Open the sensor and clock subsystems. Read their structures, direct calls, and state switches from the matching source.</p></article>
      <article class="trail"><div class="eyebrow">From an encounter to behavior</div><h3><a href="#group:enemies">What makes a monster tick?</a></h3><p>Choose an enemy, follow its object family, then compare its artwork with the C behind it.</p></article>
      <article class="trail"><div class="eyebrow">From a room to the story</div><h3><a href="#group:places">What happened here?</a></h3><p>Explore a place through its rooms, inhabitants, scene scripts, story events, and recorded screens.</p></article></div>
    <p class="section-note">This Atlas connects ${Number(count.scene || 0).toLocaleString()} rooms and ${Number(count.actor || 0).toLocaleString()} game objects using decoded game data and matching C. Unrecovered links remain visible as gaps. <a href="/catalog">Browse all resources</a> or use the Tools menu for editors and inspectors.</p>`;
}
function groupPage(group) {
  return `<div class="crumb"><a href="/atlas">Atlas</a> / ${esc(group.title)}</div><div class="eyebrow">Explore the game</div><h1>${esc(group.title)}</h1><p class="lede">${esc(groupDescriptions[group.id])}</p>
    <div class="filterbar"><input id="concept-filter" type="search" placeholder="Filter ${esc(group.title.toLowerCase())}…" aria-label="Filter concepts"><span class="muted" id="filter-count">${group.items.length} entries</span></div><div id="group-results">${registerCards(group.items, 'group-cards', 120)}</div>`;
}
function sectionRelations(d, kinds) {
  const found = new Map();
  for (const r of d.relations) if (kinds.includes(r.entity.kind) && !found.has(r.entity.id)) found.set(r.entity.id, r.entity);
  return [...found.values()];
}
function notebook(e) {
  if (['place', 'system'].includes(e.kind)) return '';
  return `<details class="notebook" data-notebook="${esc('/catalog?embed=1&bare=1#' + encodeURIComponent(e.id))}"><summary>Open the detailed resource notebook</summary><p class="section-note">Decoded tables, palette variants, script details, and specialist controls for this concept.</p><iframe class="resource-frame" title="Detailed resource notebook" loading="lazy"></iframe></details>`;
}
function dialogue(e) {
  const lines = e.dialogue || [];
  if (!lines.length) return '';
  return `<h3>In their own words <span class="muted">${lines.length} pages</span></h3>${lines.slice(0, 5).map(l => `<blockquote><p>${esc(l.en || l.jp).replace(/\n/g, '<br>')}</p><small><a href="/text#${l.id}" data-peek>Dialogue ${l.id}</a>${l.file ? ' · ' + link(l.file, 'Scene script') : ''}</small></blockquote>`).join('')}${lines.length > 5 ? '<p class="section-note">All dialogue is available in the detailed notebook below.</p>' : ''}`;
}
function dossierPage(d) {
  const e = d.entity, sections = [
    ['world', 'Where it belongs', ['place', 'area', 'scene']],
    ['people', 'Characters, enemies and objects', ['char', 'monster', 'actor']],
    ['story', 'In the story', ['beat', 'cut', 'file']],
    ['assets', 'Artwork, items and sound', ['sprite', 'package', 'tileset', 'bgtiles', 'item', 'song']],
    ['systems', 'Connected systems', ['system', 'unit']],
  ];
  const summary = e.description || (e.kind === 'place' ? 'Explore its areas and rooms, then follow the people, events, and resources connected to them.' : e.kind === 'monster' ? 'Follow this enemy from its bestiary entry to its object family, encounters, artwork, and behavior.' : e.kind === 'char' ? 'Dialogue, appearances, artwork, and the game objects connected to this character.' : e.kind === 'unit' ? 'The named code subsystem, its game objects, shared types, state switches, and direct calls.' : 'Follow the connections recovered from the game’s scripts, resources, and matching C.');
  return `<div class="crumb"><a href="/atlas">Atlas</a> / ${esc(e.kind_label)}</div><div class="dossier-head">${picture(e, 112)}<div><div class="eyebrow">${esc(e.kind_label)}</div><h1>${esc(e.title)}</h1></div></div><p class="lede">${esc(summary)}</p>
    ${e.jp ? `<p lang="ja" class="muted">${esc(e.jp)}</p>` : ''}${e.selection ? `<p class="evidence">${esc(e.selection)}</p>` : ''}
    <div class="facts">${Object.entries({ 'Connected concepts': d.facts.related_concepts, 'Rooms linked': d.facts.rooms, 'Behavior functions': d.facts.functions, 'Recorded screens': d.facts.captures }).map(([label, n]) => `<div><strong>${n.toLocaleString()}</strong><span>${label}</span></div>`).join('')}</div>
    <nav class="jumpnav" aria-label="On this concept page">${sections.filter(([, , kinds]) => sectionRelations(d, kinds).length).map(([id, title]) => `<a href="#" data-scroll="${id}">${title}</a>`).join('')}${d.code.length ? '<a href="#" data-scroll="behavior">Inside the behavior</a>' : ''}${d.captures.length || d.checkpoints.length ? '<a href="#" data-scroll="observed">Recorded in the game</a>' : ''}</nav>
    <div class="dossier-grid"><div>
      ${sections.map(([id, title, kinds]) => { const items = sectionRelations(d, kinds); return items.length ? `<section id="${id}"><h2>${title}</h2>${registerCards(items, 'cards-' + id)}</section>` : ''; }).join('')}
      ${dialogue(e)}
      <section id="behavior"><h2>Inside the behavior</h2>${d.code.length ? `<p class="section-note">${d.code.length} functions connected through this concept’s objects and code subsystems. Read the source with its shared types, state switches, and calls.</p><button class="load-code" data-code="${esc(e.id)}">Explore the implementation →</button><div id="implementation"></div><details><summary>All ${d.code.length} connected functions</summary><div class="code-functions">${d.code.map(f => codeLink(f.addr, f.name)).join('')}</div></details>` : '<p class="section-note">No behavior functions are linked to this entry yet. Follow a related game object or code subsystem, or search for a function with ⌘K.</p>'}</section>
      ${d.captures.length || d.checkpoints.length ? `<section id="observed"><h2>Recorded in the game</h2><p class="section-note">Screens and checkpoints are observations, not proof that every related behavior ran. Script placement links above describe what scripts can create.</p><div class="captures">${d.captures.slice(0, 12).map(s => `<a href="/captures#scene_${String(s.id.slice(6)).padStart(4, '0')}" data-peek><img alt="${esc(s.title)}" src="${captureURL(s.id.slice(6))}" loading="lazy">${esc(s.title)}</a>`).join('')}</div>${d.checkpoints.map(c => `<div class="checkpoint"><strong>${esc(c.label)}</strong> · story ${c.story} · ${link('scene:' + c.scene, 'room ' + c.scene)}<div class="source-meta">${esc(c.save)}</div></div>`).join('')}</section>` : ''}
      ${notebook(e)}
    </div><aside class="relations"><h3>Follow the connections</h3><p class="evidence">${esc(d.evidence)}</p>${d.relations.slice(0, 45).map(r => `<a class="relation" href="${anchor(r.entity.id)}">${esc(r.entity.title)}<small>${r.incoming ? '← ' : '→ '}${esc(r.label)} · ${esc(r.evidence)}</small></a>`).join('')}${d.relations.length > 45 ? `<p class="evidence">${d.relations.length} relations; the sections show every connected concept.</p>` : ''}</aside></div>`;
}
function implementationHTML(d) {
  const node = Object.fromEntries(d.nodes.map(n => [n.id, n]));
  return `<p class="section-note">${esc(d.limits)}</p>
    ${d.subsystems.map(s => `<p><strong>${esc(s.name)}</strong><br><span class="section-note">${esc(s.evidence)}</span></p>`).join('')}
    <h3>Data structures <span class="muted">${d.types.length}</span></h3>${d.types.length ? d.types.map(t => `<details><summary>${esc(t.kind)} ${esc(t.name)} <span class="source-meta">${esc(t.file)}:${t.line}</span></summary><pre>${esc(t.text)}</pre><a href="/code#type:${encodeURIComponent(t.name)}" data-peek>Inspect field offsets and uses →</a></details>`).join('') : '<p class="section-note">No shared header types were identified in these function bodies. Local types remain visible in the source explorer.</p>'}
    <h3>State switches <span class="muted">${d.switches.length}</span></h3>${d.switches.length ? d.switches.map(s => `<article class="state-machine"><div class="state-title">${codeLink(s.addr, s.function)} · switch (${esc(s.expression)})</div><div class="source-meta">${esc(s.file)}:${s.source_line}</div><div class="state-nodes">${s.states.map(state => `<div class="state-node"><b>${esc(state.label)}</b><small>${state.assignments.length ? state.assignments.map(t => '→ ' + esc(t)).join('<br>') : 'No explicit next value'}<br>source line +${state.line - 1}</small></div>`).join('')}</div><p class="evidence">${esc(s.meaning)}</p></article>`).join('') : '<p class="section-note">No explicit switch statements were found. This code may use conditions or callback tables.</p>'}
    <h3>Calls within this concept <span class="muted">${d.edges.length}</span></h3>${d.edges.length ? `<div class="call-list">${d.edges.slice(0, 100).map(e => `${codeLink(e.from, node[e.from]?.name || e.from)}<span>→</span>${codeLink(e.to, node[e.to]?.name || e.to)}`).join('')}</div>${d.edges.length > 100 ? `<p class="section-note">First 100 of ${d.edges.length} calls; each function’s source explorer lists all callers and callees.</p>` : ''}` : '<p class="section-note">No direct calls between these functions. Callback dispatch can connect functions without a direct call.</p>'}
    ${d.services.length ? `<h3>Engine services it calls</h3><div class="code-functions">${d.services.map(s => codeLink(s.addr, `${s.name} (${s.calls})`)).join('')}</div>` : ''}
    <h3>Read the C</h3>${d.sources.map(s => `<details><summary>${esc(s.name)} <span class="source-meta">${esc(s.file)}:${s.line || ''}</span></summary><pre>${esc(s.text)}</pre>${codeLink(s.addr, 'Open beside the original instructions →')}</details>`).join('')}`;
}
async function route() {
  const seq = ++routeSequence, h = decodeURIComponent(location.hash.slice(1));
  observer.disconnect(); moreItems = {};
  $('atlas').innerHTML = '<p class="loading">Following the connections…</p>';
  try {
    catalogData ||= await api('/api/concepts');
    if (seq !== routeSequence) return;
    let html, title = '';
    if (!h) html = home();
    else if (h.startsWith('group:')) {
      const group = catalogData.groups.find(g => g.id === h.slice(6));
      if (!group) throw Error('Unknown Atlas collection.');
      html = groupPage(group); title = group.title;
    } else if (h.startsWith('node:')) { location.replace('/catalog#' + encodeURIComponent(h)); return; }
    else { const d = await api('/api/concept/' + encodeURIComponent(h)); if (seq !== routeSequence) return; html = dossierPage(d); title = d.entity.title; }
    $('atlas').innerHTML = html; pageTitle(title, 'Atlas'); markNav(); hydrate();
    window.scrollTo(0, 0);
    const filter = $('concept-filter');
    if (filter) filter.oninput = () => {
      const group = catalogData.groups.find(g => g.id === h.slice(6)), q = filter.value.toLowerCase().trim();
      const items = group.items.filter(e => (e.title + ' ' + (e.description || '')).toLowerCase().includes(q));
      $('filter-count').textContent = items.length + ' entries';
      $('group-results').innerHTML = items.length ? registerCards(items, 'group-cards', 120) : '<p class="muted">No entries match. Try the global search for script, code, and text names.</p>'; hydrate();
    };
    document.querySelectorAll('[data-notebook]').forEach(el => el.addEventListener('toggle', () => { if (el.open && !el.querySelector('iframe').src) el.querySelector('iframe').src = el.dataset.notebook; }));
  } catch (error) { if (seq === routeSequence) $('atlas').innerHTML = `<div class="error"><h2>Couldn’t open the Atlas</h2><p>${esc(error.message)}</p><p><a href="/atlas">Return to the Atlas</a> · <a href="/catalog">Open the resource catalog</a></p></div>`; }
}
document.addEventListener('click', async event => {
  const target = event.target.closest('[data-search], [data-scroll], [data-more], [data-code]');
  if (!target) return;
  event.preventDefault();
  if (target.hasAttribute('data-search')) searchOpen();
  if (target.dataset.scroll) $(target.dataset.scroll)?.scrollIntoView({ behavior: matchMedia('(prefers-reduced-motion: reduce)').matches ? 'instant' : 'smooth' });
  if (target.dataset.more) { $(target.dataset.more).innerHTML = moreItems[target.dataset.more].map(card).join(''); target.remove(); hydrate(); }
  if (target.dataset.code) {
    const seq = routeSequence, el = $('implementation'); target.disabled = true; target.textContent = 'Reading the matching C…';
    try { const d = await api('/api/concept-code/' + encodeURIComponent(target.dataset.code)); if (seq !== routeSequence) return; el.innerHTML = implementationHTML(d); target.remove(); }
    catch (error) { if (seq !== routeSequence) return; el.innerHTML = `<p class="error">${esc(error.message)}</p>`; target.disabled = false; target.textContent = 'Try loading the implementation again'; }
  }
});
window.addEventListener('hashchange', route);
route();
