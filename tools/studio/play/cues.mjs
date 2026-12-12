// A path is a list of GCL MoveTo destinations. Always draw the game in
// its own canvas, so captures and cartridge comparisons see the real pixels.
const $ = id => document.getElementById('cue-' + id);
const make = (tag, text) => Object.assign(document.createElement(tag), { textContent: text ?? '' });
const panel = document.getElementById('cues');
const tab = document.getElementById('view-cues');
const round = n => Math.round(n * 100) / 100;

function image({ rows, colors }) {
  const c = document.createElement('canvas');
  c.width = rows[0].length;
  c.height = rows.length;
  const context = c.getContext('2d');
  rows.forEach((row, y) => Array.from(row).forEach((p, x) => {
    if (p === '.') return;
    context.fillStyle = colors[parseInt(p, 16) - 1];
    context.fillRect(x, y, 1, 1);
  }));
  return c;
}

export function createCues({ session, scripts, execute, pane, run, point, toast }) {
  const trail = $('trail'), clock = $('clock'), form = $('edit');
  let data, role, motion, draft, held, latest, busy, current, version = 0;
  const ready = () => data && !busy && data.called != null && session.paused;
  const path = () => data.scene.cues.filter(q => q.actor === role.name && q.to);
  const endpoint = q => q === motion ? draft.to : q.to;
  const send = args => execute({ action: 'direct', entry: data.scene.entry, expect: data.revision, ...args });
  function reset() {
    version++;
    data = role = motion = draft = held = current = latest = null;
    busy = false;
    trail.hidden = tab.hidden = $('body').hidden = true;
    if (!panel.hidden) pane('actors');
  }
  function update(s) {
    tab.hidden = !session.project?.backdrops || !session.project?.sprites;
    if (s.scene != null) current = s.scene;
    if (s.frame != null) latest = s.frame;
    if (!data || panel.hidden) return;
    const t = data.called == null ? null : latest - data.called - 1;
    const end = data.scene.cues.at(-1).at;
    if (t != null && !clock.matches(':active')) clock.value = Math.min(end, Math.max(0, t));
    $('time').textContent = t == null ? 'Waiting for entry' : t > end ? 'Scene finished' :
      t + ' / ' + end + ' ticks   ·   ' + round(t / 60) + ' s';
    $('lanes').style.setProperty('--playhead', (100 * clock.value / Math.max(1, end)) + '%');
    clock.disabled = !ready();
    visible();
    if (motion) buttons();
  }
  function visible() {
    trail.hidden = !data || !role || panel.hidden || !$('show').checked || !session.paused ||
      data.called == null || latest - data.called - 1 > data.scene.cues.at(-1).at || !motion;
  }
  function draw() {
    visible();
    if (trail.hidden) return;
    const ctx = trail.getContext('2d'), moves = path();
    ctx.setTransform(6, 0, 0, 6, 0, 0);
    ctx.clearRect(0, 0, 240, 160);
    ctx.lineJoin = 'round';
    ctx.setLineDash([2.2, 1.5]);
    ctx.beginPath();
    ctx.moveTo(...role.at);
    for (const move of moves) ctx.lineTo(...endpoint(move));
    ctx.strokeStyle = 'rgba(255,255,250,.92)';
    ctx.lineWidth = 1.6;
    ctx.stroke();
    ctx.strokeStyle = '#174556';
    ctx.lineWidth = .6;
    ctx.stroke();
    ctx.setLineDash([]);
    for (const q of [...moves.filter(q => q !== motion), motion]) {
      ctx.beginPath();
      const active = q === motion;
      const [x, y] = endpoint(q);
      ctx.arc(x, y, active ? 3.8 : 2.4, 0, 2 * Math.PI);
      ctx.fillStyle = active ? '#d74232' : '#114c5c';
      ctx.fill();
      ctx.strokeStyle = '#fff';
      ctx.lineWidth = .85;
      ctx.stroke();
      ctx.beginPath();
      ctx.arc(x, y, active ? 1.8 : 1.05, 0, 2 * Math.PI);
      ctx.fillStyle = '#fff';
      ctx.fill();
    }
  }
  function buttons() {
    const changed = draft && (draft.over !== motion.over || String(draft.to) !== String(motion.to) ||
      draft.pose !== poseAt(motion));
    $('reset').disabled = !changed || busy;
    $('apply').disabled = !changed || !ready();
    $('go').disabled = !ready() || !!changed;
    $('help').textContent = !ready() ? 'Pause during this scene to edit.' :
      changed ? 'Apply the new path or reset it.' : 'Drag a dot on the game to move it.';
  }
  function poseAt(q) {
    return data.scene.cues.find(b => b.actor === role.name && b.at === q.at && b.pose)?.pose || '';
  }
  function select(move) {
    motion = move;
    form.hidden = !move;
    if (!move) { visible(); return; }
    draft = { ...move, to: [...move.to], pose: poseAt(move) };
    $('x').value = move.to[0];
    $('y').value = move.to[1];
    $('duration').value = move.over;
    $('pose').replaceChildren(...(draft.pose ? [] : [new Option('Keep pose', '')]),
      ...data.poses[role.name].map(name => new Option(name, name)));
    $('pose').value = draft.pose;
    for (const b of $('list').children) b.setAttribute('aria-pressed', Number(b.dataset.at) === move.at);
    $('action').textContent = 'Move at tick ' + move.at;
    buttons();
    draw();
  }
  function choose(actor, at) {
    role = actor;
    const moves = path(), tick = latest - data.called - 1;
    $('noun').textContent = actor.name + ' · ' + moves.length + (moves.length === 1 ? ' move' : ' moves');
    for (const row of $('lanes').children) row.setAttribute('aria-pressed', row.dataset.name === actor.name);
    $('list').replaceChildren(...moves.map(move => {
      const item = make('button');
      item.dataset.at = move.at;
      item.append(make('span', move.at + ' → ' + (move.at + move.over)), make('strong', poseAt(move) || 'move'),
        make('span', move.to.join(', ')));
      item.onclick = () => select(move);
      return item;
    }));
    if (!moves.length) $('list').append(make('p', 'This actor stays in place. Edit its poses in Scripts.'));
    const target = moves.find(q => q.at === at) || moves.findLast(q => q.at <= tick) || moves[0];
    select(target);
    if (target) {
      const item = $('list').querySelector('[aria-pressed=true]');
      if (item) $('list').scrollTop = item.offsetTop - $('list').clientHeight / 3;
    }
  }
  function lanes() {
    const end = data.scene.cues.at(-1).at;
    clock.max = end;
    $('lanes').replaceChildren(...data.scene.cast.map(actor => {
      const b = make('button');
      b.dataset.name = actor.name;
      b.title = actor.name + ' · ' + actor.sprite;
      const strip = make('span');
      b.append(image(data.thumbnails[actor.name]), make('strong', actor.name), strip);
      for (const cue of data.scene.cues) {
        if (cue.actor !== actor.name) continue;
        const bar = make('i');
        bar.style.left = (100 * cue.at / Math.max(1, end)) + '%';
        if (cue.to) {
          bar.style.width = (100 * cue.over / Math.max(1, end)) + '%';
          bar.className = 'move';
        }
        strip.append(bar);
      }
      b.onclick = () => choose(actor);
      return b;
    }));
  }
  async function load(id, keep) {
    const previous = keep && role?.name, at = keep ? motion?.at : null;
    const seq = ++version;
    data = role = motion = null;
    $('body').hidden = trail.hidden = true;
    $('status').textContent = 'Reading the track…';
    try {
      const row = await scripts.command({ action: 'direct', entry: id, thumbnails: true });
      if (seq !== version) return;
      data = row;
      $('body').hidden = false;
      $('status').textContent = data.called == null ? 'Play to this scene first.' :
        'Choose an actor and jump to any tick. Save the project to keep your edits.';
      lanes();
      const cast = row.scene.cast;
      const last = row.scene.cues.findLast(q => q.at <= data.tick && q.to && q.at + q.over >= data.tick);
      const first = row.scene.cues.find(q => q.to);
      choose(cast.find(a => a.name === previous) || cast.find(a => a.name === last?.actor) ||
        cast.find(a => a.name === first?.actor) || cast[0], at);
      update({});
    } catch (error) {
      if (seq === version) $('status').textContent = error.message;
    }
  }
  async function refresh() {
    if (panel.hidden) return;
    const sources = await scripts.project();
    const ids = sources.filter(e => e.source.includes('chara ProjectedSpriteManager(') &&
      e.source.includes('command Background_LoadMaps(')).map(e => e.id);
    const entry = ids.includes(data?.scene.entry) ? data.scene.entry : ids.includes(current) ? current : ids[0];
    $('scene').replaceChildren(...ids.map(id => new Option('Scene ' + id, id)));
    if (!entry) {
      $('status').textContent = 'Open a project with a scene track to edit movement.';
      data = null;
      trail.hidden = $('body').hidden = true;
      return;
    }
    $('scene').value = entry;
    await load(entry, true);
  }
  async function seek(n) {
    if (!ready()) return;
    busy = true;
    update({});
    try { await send({ seek: Math.min(n, +clock.max) }); }
    finally { busy = false; update({}); draw(); }
  }
  tab.onclick = run(async () => {
    pane('cues');
    if (!session.paused) await session.command({ action: 'pause' });
    await refresh();
  });
  $('scene').onchange = run(() => load(+$('scene').value, false));
  $('gcl').onclick = run(() => data && scripts.open(data.scene.track));
  $('show').onchange = draw;
  clock.oninput = () => { $('time').textContent = 'Jump to tick ' + clock.value; };
  clock.onchange = run(() => seek(+clock.value));
  $('go').onclick = run(() => seek(motion.at + motion.over));
  $('reset').onclick = () => select(motion);
  form.oninput = () => {
    draft.to = [$('x').valueAsNumber, $('y').valueAsNumber];
    draft.over = $('duration').valueAsNumber;
    draft.pose = $('pose').value;
    buttons();
    if (form.checkValidity()) draw();
  };
  form.onsubmit = run(async e => {
    if (!ready() || !motion) return;
    const { actor, at, over, to, pose } = draft;
    const cmd = { actor, at, to, over };
    if (pose && pose !== poseAt(motion)) cmd.pose = pose;
    busy = true;
    update({});
    try {
      const result = await send({ changes: [cmd] });
      toast('Updated ' + actor + ' and replayed ' + result.replayFrames + ' frames.');
    } finally { busy = false; update({}); }
  });
  form.addEventListener('submit', e => e.preventDefault());
  trail.onpointerdown = e => {
    if (!ready() || e.button !== 0) return;
    const [x, y] = point(e);
    const distance = q => Math.hypot(endpoint(q)[0] - x, endpoint(q)[1] - y);
    const q = path().sort((a, b) => distance(a) - distance(b))[0];
    if (!q || distance(q) > 7) return;
    if (q !== motion) select(q);
    held = e.pointerId;
    trail.setPointerCapture(held);
  };
  trail.onpointermove = e => {
    if (held !== e.pointerId) return;
    const [x, y] = point(e);
    draft.to = [Math.min(303, Math.max(-64, x)), Math.min(223, Math.max(-64, y))];
    [$('x').value, $('y').value] = draft.to;
    draw();
    buttons();
  };
  trail.onlostpointercapture = () => { held = null; };
  return { reset, update, refresh };
}
