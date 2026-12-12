// Solar Smith changes live in this tab. Only the explicitly staged Play trial
// receives a script, a save selector and input samples. Export is gear only.
const Smith = (() => {
  const cache = 'atlas.smith.v1';
  let base, draft, last, warning = '';
  const undo = [];
  const clean = () => ({edits: {}, ranges: [], impact: []});
  const current = () => ({
    page: SEL, sword: +$('smithSword').value, accessory: +$('smithItem').value,
    broken: $('smithBroken').checked, grade: +$('smithRank').value,
    wide: $('smithDoll').checked, heat: $('smithHeat').selectedIndex, hammer: $('smithHammer').selectedIndex,
  });
  function controls() {
    return `<div class="smith-edit">
      <div class="smith-buttons">
        <button id="smithRun" class="primary">Try this recipe</button>
        <button id="smithDesign">Edit recipe…</button>
        <button id="smithExample">Starter SP recipe…</button>
        <button id="smithLoad">Import</button><input id="smithFile" type="file" accept=".json" hidden>
        <button id="smithSave"${draft.ranges.length ? '' : ' disabled'}>Export</button>
      </div>
      <div id="smithNotice" role="status"></div>
      <div class="muted">Play stages the materials and doll setting in a temporary copy of 0000.sav. Your timing sets durability. Export saves only equipment edits.</div>
      ${draft.ranges.length ? `<div class="smith-buttons">
        <button id="smithInspect">Review ${draft.ranges.length} changed definition${draft.ranges.length === 1 ? '' : 's'}</button>
        <button id="smithUndo"${undo.length ? '' : ' disabled'}>Undo</button>
        <button id="smithReset">Reset all</button>
        <small>Draft in this tab</small>
      </div>` : undo.length ? '<button id="smithUndo">Undo reset</button>' : ''}
    </div>
    <dialog class="smith-modal" id="smithModal" aria-labelledby="smithHeading">
      <div class="smith-buttons"><h2 id="smithHeading"></h2><button id="smithClose">Close</button></div>
      <div id="smithBody"></div>
    </dialog>`;
  }
  async function request(action, options = {}) {
    const r = await fetch('/api/smith', {
      method: 'POST', headers: {'Content-Type': 'application/json'},
      body: JSON.stringify({action, edits: draft.edits, ...options}),
    });
    const data = await r.json();
    if (!r.ok || data.error) throw new Error(data.error || 'Could not calculate this recipe.');
    return data;
  }
  function setDraft(next) {
    draft = {edits: next.edits, ranges: next.ranges, impact: next.impact};
    GEAR = next.index ? {...base, ...next.index} : base;
  }
  async function restore() {
    base = GEAR;
    setDraft(clean());
    try {
      const saved = JSON.parse(sessionStorage.getItem(cache) || 'null');
      if (!saved) return;
      if (Object.keys(saved.edits).length) setDraft(await request('inspect', {edits: saved.edits}));
      last = saved.input;
    } catch (e) {
      warning = 'Could not restore this draft. ' + e.message;
    }
  }
  function persist(input = current()) {
    last = input;
    try {
      sessionStorage.setItem(cache, JSON.stringify({edits: draft.edits, input}));
      warning = '';
    } catch {
      warning = 'Storage unavailable. Export this draft before leaving.';
      if ($('smithNotice')) $('smithNotice').textContent = warning;
    }
  }
  function setInput(input) {
    if (input?.page !== SEL) return;
    const m = GEAR.materials;
    if (!m.swords.includes(input.sword) || !m.accessories.includes(input.accessory)
        || ![input.grade, input.heat, input.hammer].every(x => [0,1,2].includes(x))) return;
    $('smithSword').value = input.sword;
    $('smithItem').value = input.accessory;
    $('smithRank').value = input.grade;
    $('smithBroken').checked = input.broken;
    $('smithDoll').checked = input.wide;
    $('smithHeat').selectedIndex = input.heat;
    $('smithHammer').selectedIndex = input.hammer;
  }
  function replace(next, input, remember = true) {
    const scroll = $('view').scrollTop;
    $('smithModal').close();
    if (remember) undo.push({data: {...draft, index: GEAR}, input: current()});
    if (undo.length > 25) undo.shift();
    setDraft(next);
    persist(input);
    route();
    $('view').scrollTop = scroll;
  }
  const title = (kind, id) => esc(E[gearID(kind, id)]?.title || id);
  function rowText(fields) {
    const text = [];
    if (fields.effects) text.push(fields.effects.map((_, i) => label(fields, i)).join(' / '));
    if ('forgeRank' in fields) text.push('level limit ' + fields.forgeRank);
    if ('element' in fields) text.push('forge type ' + fields.element);
    if ('broken' in fields) text.push('broken replacement ' + (fields.broken === null ? 'none' : title('sword', fields.broken)));
    if ('upgrades' in fields) text.push('upgrade order ' + fields.upgrades.map(k => k === null ? '–' : title('sword', k)).join(' / '));
    return text.join(', ');
  }
  function changes(edits, rows) {
    const fields = Object.entries(edits).flatMap(([name, records]) =>
      Object.entries(records).map(([id, values]) => `<li><b>${title(name === 'swords' ? 'sword' : 'accessory', +id)}</b> · ${rowText(values)}</li>`));
    if (!fields.length) return '<p>No changes to the current draft.</p>';
    if (!rows.length) return '<ul>' + fields.join('') + '</ul><p>All recipes stay the same.</p>';
    const blades = rows.filter(r => r.old !== r.new).length;
    const branch = {broken: 'broken blade', upgrade: 'upgrade', lowRank: 'fallback', grade: 'rank up', keep: 'keep rank', reset: 'reset rank'};
    return `<ul>${fields.join('')}</ul>
      <p>${rows.length} material and condition combinations change. ${blades} lead to a different blade. Other changes affect rank, SP or both.</p>
      <details><summary>All affected combinations</summary>
        <table class="t"><thead><tr><th>Materials</th><th>Before</th><th>After</th></tr></thead><tbody>
        ${rows.map(r => `<tr><td>${title('sword', r.s)}${r.broken ? ' (broken)' : ''}<br>+ ${title('accessory', r.a)}</td>
          <td>${title('sword', r.old)}<br><small>${branch[r.previous]}</small></td>
          <td>${title('sword', r.new)}<br><small>${branch[r.branch]}${r.roll ? ' · SP roll changed' : ''}</small></td></tr>`).join('')}
        </tbody></table>
      </details>`;
  }
  function modal(title, body) {
    $('smithHeading').textContent = title;
    $('smithBody').innerHTML = body;
    $('smithModal').showModal();
  }
  function design(example) {
    const input = example ? {...current(), sword: 0, accessory: 11, broken: false, grade: 0, wide: false} : current();
    const {sword, accessory, broken} = input;
    const options = GEAR.materials.swords.filter(n => n !== sword);
    const previous = smithRecipe(sword, accessory, broken).grades[input.grade][0];
    const preferred = sword === 37 ? 45 : 37;
    modal(example ? 'Starter SP recipe' : 'Edit a Solar Smith recipe', `
      <p>${title('sword', sword)} (${broken ? 'broken' : 'intact'}) + ${title('accessory', accessory)} currently gives ${title('sword', previous)}.</p>
      <div class="smith-inputs">
        <label class="material">New result<select id="smithTarget">${smithOptions(options, swordID, preferred)}</select></label>
        <label class="check"><input type="checkbox" id="smithGuarantee"${example ? ' checked' : ''}>Always copy SP</label>
      </div>
      <p class="muted">Recipes share tables. The editor changes the accessory’s type or level limit when needed and tries to preserve other upgrades. Always copying SP raises this accessory’s limit to 255 for every recipe.</p>
      <div id="smithPlan" aria-live="polite"></div>
      <button id="smithApply" class="primary" disabled>Apply to draft</button>`);
    const plan = $('smithPlan'), apply = $('smithApply'), force = $('smithGuarantee');
    let seq = 0;
    async function preview() {
      const n = ++seq;
      const target = +$('smithTarget').value;
      force.disabled = !GEAR.swords[target].modifiers.some(Boolean);
      if (force.disabled) force.checked = false;
      apply.disabled = true;
      plan.textContent = 'Checking other recipes…';
      try {
        const data = await request('plan', {...input, target, guarantee: force.checked});
        if (n !== seq) return;
        plan.innerHTML = changes(data.delta, data.affected);
        apply.disabled = !Object.keys(data.delta).length;
        apply.onclick = () => replace(data, input);
      } catch (err) {
        if (n === seq) plan.textContent = err.message;
      }
    }
    $('smithTarget').onchange = force.onchange = preview;
    preview();
  }
  const worn = [9, 25, 36, 46];
  const parts = ['Head', 'Body', 'Arms', 'Feet'];
  const effect = kind => GEAR.accessoryEffects.find(r => r.kind === kind);
  function label(row, i) {
    const r = row.effects[i];
    const e = effect(r.kind);
    const amount = e.amount === 'first' ? row.effects[0].amount : r.amount;
    return e.name + (e.amount ? ' · ' + amount : '');
  }
  function outfit(row) {
    worn[row.slot] = row.id;
    return `<h3>Equipped together <span class="n">Try a set</span></h3>
      <div class="smith" id="outfit">
        <div class="wear-slots">${parts.map((name,i) => `<div>
          <span id="wearPic${i}"></span>
          <label>${name}<select id="wear${i}">
            <option value="-1">Empty</option>
            ${smithOptions(GEAR.accessories.filter(r => r.slot === i).map(r => r.id), accessoryID, worn[i])}
          </select></label></div>`).join('')}</div>
        <div class="wear-sets">${GEAR.sets.map((set,i) => `<button data-outfit="${i}">${esc(set.name)}</button>`).join('')}
          <button id="wearAlone">Only ${title('accessory',row.id)}</button></div>
        <div id="wearReadout" aria-live="polite"></div>
        <div class="smith-buttons">
          <button class="primary" id="wearTest" disabled>Try this outfit</button>
          <button id="wearEdit">Edit ${title('accessory', row.id)}…</button>
          ${row.id === 9 ? '<button id="wearPact">Trade life for power…</button>' : ''}
          ${undo.length ? '<button id="wearUndo">Undo</button>' : ''}
        </div>
        <div class="wear-foot">Fight Vanargand with a temporary copy of save 0070.
          Compare the initial power with the hit in mGBA. ${codeLink('0813EDDC','How gear combines ↗')}</div>
      </div>`;
  }
  function editEffects(id, preset) {
    const row = GEAR.accessories[id];
    const options = (selected, stock) => GEAR.accessoryEffects.filter(e => !!e.stock.length === stock && e.kind)
      .map(e => `<option value="${e.kind}"${e.kind === selected ? ' selected' : ''}>${esc(e.name)} · ${e.kind}</option>`).join('');
    const initial = row.effects.map((r, i) => preset && i === 1 ? {kind:86,amount:0} : r);
    modal('Edit ' + E[accessoryID(id)].title, `<p>Every copy of this accessory will use both effects. The original item description stays as written.</p>
      ${initial.map((r,i) => `<div class="smith-inputs">
        <label class="material">Effect ${i+1}<select id="wearKind${i}">
          <option value="0">Empty</option>
          <optgroup label="On existing items">${options(r.kind, true)}</optgroup>
          <optgroup label="Unused by stock items">${options(r.kind, false)}</optgroup>
        </select></label>
        <label>Amount<input id="wearAmount${i}" type="number" value="${r.amount}" min="0" max="255" step="1"></label>
        </div><p id="wearNote${i}" class="muted"></p>`).join('')}
      <div role="status" id="wearWarning"></div>
      <button class="primary" id="wearConfirm">Apply to draft</button>`);
    const read = () => [0, 1].map(i => ({kind: +$('wearKind'+i).value, amount: $('wearAmount'+i).valueAsNumber}));
    function update() {
      const fields = read();
      fields.forEach(({kind}, i) => {
        const e = effect(kind);
        const uses = e.amount === 'own' || i === 0 && fields.some(f => effect(f.kind).amount === 'first');
        $('wearAmount'+i).disabled = !uses;
        const info = e.stock.map(k => link(accessoryID(k))).join(' · ');
        $('wearNote'+i).innerHTML = (info ? 'Found on ' + info + '. ' : kind ? 'Unused by stock accessories. ' : '') +
          esc(e.note) + (kind === 86 ? ' ' + codeLink('0814A7D8','Power ↗') + ' · ' + codeLink('0815E8A4','Life ↗') : '');
      });
      $('wearConfirm').disabled = fields.some(f => !Number.isInteger(f.amount) || f.amount < 0 || f.amount > 255)
        || JSON.stringify(fields) === JSON.stringify(row.effects);
    }
    for (const el of $('smithBody').querySelectorAll('input,select')) el.oninput = update;
    update();
    $('wearConfirm').onclick = async () => {
      const edits = structuredClone(draft.edits);
      edits.accessories ??= {};
      edits.accessories[id] = {...edits.accessories[id], effects: read()};
      try {
        const button = $('wearConfirm');
        button.disabled = true;
        const next = await request('inspect', {edits});
        if (!button.isConnected || !$('smithModal').open) return;
        if (JSON.stringify(edits.accessories[id].effects) !== JSON.stringify(read())) {
          update();
          return;
        }
        worn[row.slot] = id;
        replace(next, current());
      } catch (err) {
        $('wearWarning').textContent = err.message;
        update();
      }
    };
  }
  function bindOutfit() {
    const stage = $('outfit');
    const row = GEAR.accessories[E[SEL].order];
    const output = $('wearReadout'), test = $('wearTest');
    let seq = 0, project;
    const signed = n => (n > 0 ? '+' : '') + n;
    async function update() {
      const turn = ++seq;
      test.disabled = true;
      parts.forEach((_, i) => {
        const k = worn[i], el = $('wearPic'+i);
        $('wear'+i).value = k ?? -1;
        const entry = k === null ? null : E[accessoryID(k)];
        el.innerHTML = entry ? `<a href="#${accessoryID(k)}" title="${esc(entry.title)}">${picOf(entry, 40)}</a>` : '–';
        hydrate(el);
      });
      try {
        const response = await fetch('/api/play/script/equipment', {method:'POST',
          headers:{'Content-Type':'application/json'}, body:JSON.stringify({gear:draft.edits, outfit:worn})});
        const data = await response.json();
        if (turn !== seq || !stage.isConnected) return;
        if (data.error) throw new Error(data.error);
        const r = data.current;
        const stats = ['VIT', 'SPR', 'STR', 'Flame', 'Frost', 'Cloud', 'Earth'];
        const values = [...r.stats, ...r.defenses.slice(2).map(n => n-4)];
        const effects = worn.flatMap(k => k === null ? [] : GEAR.accessories[k].effects.map(e => effect(e.kind)));
        const active = [...new Set(effects.filter(e => e.kind !== 72 && e.flags.length && e.flags.some(n => r.flags.includes(n)))
          .map(e => e.name))];
        if (r.collision) active.push('Collision mode ' + r.collision);
        const notes = [...new Set(effects.filter(e => e.note).map(e => e.note))];
        output.innerHTML = `<b>${r.outfit ? esc(r.outfit)+' set' : 'Equipment bonuses'}</b>
          ${r.note ? '<p>'+esc(r.note)+'</p>' : ''}
          ${gearStats(stats.map((name, i) => [name, signed(values[i])]))}
          ${active.length ? '<p>'+active.map(esc).join(' · ')+'</p>' : ''}
          ${notes.map(n => '<p>'+esc(n)+'</p>').join('')}
          <details><summary>Player fields</summary>Palette ${r.palette} · Collision ${r.collision} ·
            Equipment bits ${r.flags.join(', ') || 'none'}. Resistance changes assume a neutral starting value of 4.</details>`;
        project = {...data.project, back:'/atlas#'+SEL};
        test.disabled = false;
      } catch (err) {
        if (turn === seq) output.textContent = err.message;
      }
    }
    parts.forEach((_, i) => {
      $('wear'+i).onchange = e => { worn[i] = +e.target.value < 0 ? null : +e.target.value; update(); };
    });
    for (const b of stage.querySelectorAll('[data-outfit]')) {
      b.onclick = () => { worn.splice(0, 4, ...GEAR.sets[b.dataset.outfit].ids); update(); };
    }
    $('wearAlone').onclick = () => { worn.fill(null); worn[row.slot] = row.id; update(); };
    $('wearEdit').onclick = () => editEffects(row.id, false);
    if ($('wearPact')) $('wearPact').onclick = () => editEffects(row.id, true);
    if ($('wearUndo')) $('wearUndo').onclick = () => $('smithUndo').click();
    test.onclick = () => {
      try { openProject(project); }
      catch (err) { output.textContent = err.message; }
    };
    update();
  }
  function openProject(data) {
    const key = crypto.randomUUID();
    sessionStorage.setItem('play-project:' + key, JSON.stringify(data));
    location.assign('/play?project=' + key);
  }
  function bind() {
    if ($('outfit')) bindOutfit();
    const notice = $('smithNotice');
    if (warning) notice.textContent = warning;
    setInput(last);
    $('smith').addEventListener('change', () => persist());
    $('smithClose').onclick = () => $('smithModal').close();
    $('smithDesign').onclick = () => design(false);
    $('smithExample').onclick = () => design(true);
    if ($('smithInspect')) $('smithInspect').onclick = () => modal('Draft changes', changes(draft.edits, draft.impact));
    if ($('smithReset')) $('smithReset').onclick = () => replace(clean(), current());
    if ($('smithUndo')) $('smithUndo').onclick = () => {
      const item = undo.pop();
      replace(item.data, item.input.page === SEL ? item.input : current(), false);
    };
    $('smithLoad').onclick = () => $('smithFile').click();
    $('smithFile').onchange = async e => {
      try {
        const file = e.target.files[0];
        if (!file) return;
        if (file.size > 32000) throw new Error('Expected an equipment project under 32 KiB.');
        const obj = JSON.parse(await file.text());
        if (obj?.version !== 1 || !obj.gear || Object.keys(obj).some(k => !['version', 'back', 'gear'].includes(k)))
          throw new Error('Choose an equipment draft from Atlas.');
        const restored = await request('inspect', {edits: obj.gear});
        if (notice.isConnected) replace(restored, current());
      } catch (err) { notice.textContent = err.message; }
      finally { e.target.value = ''; }
    };
    $('smithSave').onclick = () => {
      const data = {version: 1, back: '/atlas#' + SEL, gear: draft.edits};
      const link = document.createElement('a');
      link.href = URL.createObjectURL(new Blob([JSON.stringify(data, null, 2) + '\n'], {type:'application/json'}));
      link.download = 'solar-smith.json';
      link.click();
      setTimeout(() => URL.revokeObjectURL(link.href), 1000);
      notice.textContent = 'Equipment project exported. Trial scripts and inputs are excluded.';
    };
    $('smithRun').onclick = async e => {
      const button = e.target;
      button.disabled = true;
      const input = current();
      persist(input);
      try {
        const data = await request('trial', {...input, back: '/atlas#' + SEL});
        if (!button.isConnected || JSON.stringify(input) !== JSON.stringify(current())) return;
        openProject(data);
      } catch (err) { notice.textContent = err.message; }
      finally { button.disabled = false; }
    };
  }
  return {restore, label, outfit, controls, bind, persist, active: () => !!draft.ranges.length};
})();
