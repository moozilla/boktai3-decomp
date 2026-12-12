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
        <button id="smithRun" class="primary">Try in Play</button>
        <button id="smithDesign">Edit recipe…</button>
        <button id="smithExample">Starter SP recipe…</button>
        <button id="smithLoad">Import</button><input id="smithFile" type="file" accept=".json" hidden>
        <button id="smithSave"${draft.ranges.length ? '' : ' disabled'}>Export</button>
      </div>
      <div id="smithNotice" role="status"></div>
      <div class="muted">Play stages the materials and doll setting in a temporary copy of 0000.sav. Your timing sets durability. Export saves only the recipe edits.</div>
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
    if ('forgeRank' in fields) text.push('level limit ' + fields.forgeRank);
    if ('element' in fields) text.push('forge type ' + fields.element);
    if ('broken' in fields) text.push('broken replacement ' + (fields.broken === null ? 'none' : title('sword', fields.broken)));
    if ('upgrades' in fields) text.push('upgrade order ' + fields.upgrades.map(k => k === null ? '–' : title('sword', k)).join(' / '));
    return text.join(', ');
  }
  function changes(edits, rows) {
    const fields = Object.entries(edits).flatMap(([name, records]) =>
      Object.entries(records).map(([id, values]) => `<li><b>${title(name === 'swords' ? 'sword' : 'accessory', +id)}</b> · ${rowText(values)}</li>`));
    if (!fields.length) return '<p>This recipe already has the selected result.</p>';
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
  function bind() {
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
        if (file.size > 32000) throw new Error('Expected a recipe project under 32 KiB.');
        const obj = JSON.parse(await file.text());
        if (obj?.version !== 1 || !obj.gear || Object.keys(obj).some(k => !['version', 'back', 'gear'].includes(k)))
          throw new Error('Choose a recipe-only project exported by the Solar Smith.');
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
      notice.textContent = 'Recipe project exported. Trial scripts and inputs are excluded.';
    };
    $('smithRun').onclick = async e => {
      const button = e.target;
      button.disabled = true;
      const input = current();
      persist(input);
      try {
        const data = await request('trial', {...input, back: '/atlas#' + SEL});
        if (!button.isConnected || JSON.stringify(input) !== JSON.stringify(current())) return;
        const key = crypto.randomUUID();
        sessionStorage.setItem('play-project:' + key, JSON.stringify(data));
        location.assign('/play?project=' + key);
      } catch (err) { notice.textContent = err.message; }
      finally { button.disabled = false; }
    };
  }
  return {restore, controls, bind, persist, active: () => !!draft.ranges.length};
})();
