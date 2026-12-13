// Directions are coordinates on a paused picture. Never paint on the game's
// framebuffer. Resolve the typed writes through the same preview as a real drag.
import { traceEntrance } from './placement.mjs';

const limit = 8;
const colors = ['#ffe391', '#82eddb', '#ffa1bc', '#a6d9ff'];
const ink = '#171829';

export function pointerMark(actor, from, end) {
  const [x, y] = from;
  const dx = end[0] - x, dy = end[1] - y;
  if (![from, end].every(([u, v]) => Number.isInteger(u) && Number.isInteger(v) &&
    u >= 0 && u < 240 && v >= 0 && v < 160)) return null;
  const mark = { from: { x, y } };
  if (actor) mark.ref = actor.ref;
  if (dx * dx + dy * dy >= 9) mark.to = { x: end[0], y: end[1] };
  return mark;
}

function samePicture(base, state) {
  return state.paused && state.frame === base.frame && state.scene === base.scene &&
    state.revision === base.revision;
}

export async function describeMarks(base, marks, query) {
  const check = state => {
    if (!samePicture(base, state)) throw new Error('The picture changed. Ask for new marks.');
    return state;
  };
  const view = check(await query({ action: 'view' }));
  const directions = [];
  for (const mark of marks) {
    const actor = mark.ref && view.actors.find(a => a.ref === mark.ref);
    if (mark.ref && !actor) throw new Error('That actor has gone. Ask for a new mark.');
    const entry = { number: directions.length + 1, from: mark.from, to: mark.to };
    if (actor) {
      const { name, ref, id, address, type, player, position, box, origin } = actor;
      entry.actor = { name, ref, id, address, type, player, position, box, origin };
      if (mark.to && position) {
        const dx = mark.to.x - mark.from.x, dy = mark.to.y - mark.from.y;
        let preview;
        try {
          preview = await query({ action: 'move', ref, dx, dy, preview: true });
        } catch (e) {
          // An invalid destination should not make the actor uninspectable.
          entry.unavailable = e.message;
        }
        if (preview) {
          check(preview);
          entry.atSameHeight = { ...position };
          entry.changes = preview.changes.map(({ path, from, to }) => {
            const axis = path.split('.').at(-1);
            entry.atSameHeight[axis] = to;
            return { ref, path, value: to, expect: from };
          });
          const entrance = traceEntrance(actor);
          if (entrance && origin.spawn.scene === view.scene) {
            const { x, z } = entry.atSameHeight;
            if (x !== origin.spawn.x || z !== origin.spawn.z) {
              // A lead, not a write. The command checks checkpoint, drafts
              // and the call at this address against the current script.
              entry.entrancePreview = { ref, x, z, preview: true };
            }
          }
        }
      }
    }
    directions.push(entry);
  }
  return { scene: view.scene, frame: view.frame, revision: view.revision, directions };
}

function draw(ctx, mark, number, actors, ghost) {
  const { from, to, ref } = mark;
  const actor = ref && actors.find(a => a.ref === ref);
  const color = colors[(number - 1) % colors.length];
  const line = (start, end, width, stroke) => {
    ctx.beginPath();
    ctx.moveTo(start.x, start.y);
    ctx.lineTo(end.x, end.y);
    ctx.strokeStyle = stroke;
    ctx.lineWidth = width;
    ctx.stroke();
  };
  ctx.save();
  ctx.lineCap = 'round';
  ctx.lineJoin = 'round';
  let labelX = from.x, labelY = from.y - 10;
  if (actor?.box) {
    const [x, y, w, h] = actor.box;
    labelX = x + w / 2;
    labelY = y - 7;
    if (labelY < 6) labelY = y + h + 7;
    if (to) {
      const dx = to.x - from.x, dy = to.y - from.y;
      ctx.globalAlpha = .59;
      ctx.drawImage(ghost, x, y, w, h, x + dx, y + dy, w, h);
      ctx.globalAlpha = 1;
      ctx.setLineDash([2, 1.5]);
      ctx.strokeStyle = color;
      ctx.lineWidth = .8;
      ctx.strokeRect(x + dx, y + dy, w, h);
      ctx.setLineDash([]);
    }
    ctx.strokeStyle = ink;
    ctx.lineWidth = 1.8;
    ctx.strokeRect(x - .6, y - .6, w + 1.2, h + 1.2);
    ctx.strokeStyle = color;
    ctx.lineWidth = .85;
    ctx.strokeRect(x - .6, y - .6, w + 1.2, h + 1.2);
  }
  if (to) {
    const a = Math.atan2(to.y - from.y, to.x - from.x);
    for (const [width, stroke] of [[2.3, ink], [1, color]]) {
      line(from, to, width, stroke);
      for (const angle of [a - .54, a + .54])
        line(to, { x: to.x - 4 * Math.cos(angle), y: to.y - 4 * Math.sin(angle) }, width, stroke);
    }
  }
  const dot = (x, y, r) => {
    ctx.beginPath();
    ctx.arc(x, y, r, 0, Math.PI * 2);
    ctx.fillStyle = color;
    ctx.fill();
    ctx.strokeStyle = ink;
    ctx.lineWidth = .8;
    ctx.stroke();
  };
  if (!actor?.box || to) dot(from.x, from.y, 1.5);
  labelX = Math.max(6, Math.min(234, labelX));
  labelY = Math.max(6, Math.min(154, labelY));
  dot(labelX, labelY, 4.8);
  ctx.font = 'bold 6.2px system-ui';
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillStyle = ink;
  ctx.fillText(String(number), labelX, labelY);
  ctx.restore();
}

export function createPointing({ session, execute, screen, run, point, hit, selected, pretty, toast, paired }) {
  const el = id => document.getElementById(id);
  const layer = el('pointer-layer'), bar = el('point-bar'), start = el('point-agent');
  let sheet, drag, serial = 0;
  function reset() {
    const captured = drag?.id;
    sheet = drag = null;
    if (captured != null && layer.hasPointerCapture(captured)) layer.releasePointerCapture(captured);
    serial++;
    layer.hidden = bar.hidden = true;
    start.setAttribute('aria-pressed', 'false');
    start.textContent = 'Point it out';
  }
  function render() {
    if (!sheet) return;
    const ctx = layer.getContext('2d');
    ctx.setTransform(layer.width / 240, 0, 0, layer.height / 160, 0, 0);
    ctx.clearRect(0, 0, 240, 160);
    ctx.imageSmoothingEnabled = false;
    const marks = [...sheet.marks];
    if (drag?.mark) marks.push(drag.mark);
    marks.forEach((m, i) => draw(ctx, m, i + 1, sheet.view.actors, screen));
    const last = marks.at(-1);
    const actor = last && sheet.view.actors.find(a => a.ref === last.ref);
    el('point-note').textContent = last ?
      marks.length + ' · ' + (actor ? pretty(actor.name) : 'Scene') + (last.to ? ' → ' + last.to.x + ', ' + last.to.y : '') :
      'Click to number something. Drag to draw a move.';
    el('point-undo').disabled = el('point-copy').disabled = !sheet.marks.length;
    el('point-focus').disabled = sheet.marks.length >= limit || !sheet.view.actors.find(a => a.ref === selected() && a.box);
    el('point-copy').textContent = 'Copy request';
  }
  function add(mark) {
    if (!sheet || !mark) return;
    if (sheet.marks.length === limit) return toast('Undo a mark to add another.');
    serial++;
    sheet.marks.push(mark);
    render();
  }
  start.onclick = run(async () => {
    if (sheet) return reset();
    const id = ++serial;
    if (!session.paused) await execute({ action: 'pause' });
    const view = await session.command({ action: 'view' });
    if (!paired() || id !== serial || !view.paused || !session.paused) return;
    sheet = { view, marks: [] };
    layer.hidden = bar.hidden = false;
    start.setAttribute('aria-pressed', 'true');
    start.textContent = 'Clear marks';
    render();
    layer.focus({ preventScroll: true });
  });
  layer.onpointerdown = e => {
    if (!sheet || drag || e.button !== 0 || !e.isPrimary) return;
    if (sheet.marks.length === limit) return toast('Undo a mark to add another.');
    layer.setPointerCapture(e.pointerId);
    const from = point(e);
    const actor = hit(...from);
    drag = { id: e.pointerId, actor, from, mark: pointerMark(actor, from, from) };
    render();
  };
  layer.onpointermove = e => {
    if (!drag || e.pointerId !== drag.id) return;
    drag.mark = pointerMark(drag.actor, drag.from, point(e));
    render();
  };
  layer.onpointerup = e => {
    if (!drag || e.pointerId !== drag.id) return;
    const mark = pointerMark(drag.actor, drag.from, point(e));
    drag = null;
    if (mark) add(mark); else render();
  };
  layer.onpointercancel = layer.onlostpointercapture = e => {
    if (drag?.id === e.pointerId) { drag = null; render(); }
  };
  el('point-focus').onclick = () => {
    const actor = sheet?.view.actors.find(a => a.ref === selected());
    if (!actor?.box) return;
    const [x, y, w, h] = actor.box;
    const center = [Math.max(0, Math.min(239, Math.floor(x + w / 2))),
      Math.max(0, Math.min(159, Math.floor(y + h / 2)))];
    add(pointerMark(actor, center, center));
  };
  el('point-undo').onclick = () => {
    if (sheet) { sheet.marks.pop(); serial++; render(); }
  };
  el('point-copy').onclick = run(async () => {
    if (!sheet?.marks.length) return;
    const id = serial;
    const labels = sheet.marks.map((m, i) => {
      const actor = m.ref && sheet.view.actors.find(a => a.ref === m.ref);
      return '#' + (i + 1) + ' ' + (actor ? pretty(actor.name) : 'spot') +
        ' (' + m.from.x + ', ' + m.from.y + ')' + (m.to ? ' → (' + m.to.x + ', ' + m.to.y + ')' : '');
    });
    const copy = 'I marked ' + labels.join(', ') + ' on scene ' + sheet.view.scene + ', frame ' + sheet.view.frame +
      ' in the paired Studio tab. Read studio_direction before editing. ' +
      'If using the shell in the paired checkout, run build/venv/bin/python tools/studio/play/mcp_server.py call \'{"action":"direction","image":false}\'. ' +
      'Show me the result in that tab. Keep an undo point. ';
    await navigator.clipboard.writeText(copy);
    if (id === serial) el('point-copy').textContent = 'Copied';
  });
  addEventListener('keydown', e => {
    if (sheet && e.key === 'Escape' && !document.querySelector('dialog[open], #peek.on')) reset();
  });

  async function read(cmd) {
    if (drag) throw new Error('Wait for the player to finish drawing.');
    if (!sheet?.marks.length)
      throw new Error('No marks on this frame. Use Point it out in the connected tab.');
    const id = serial;
    const description = await describeMarks(sheet.view, [...sheet.marks], q => session.command(q));
    if (id !== serial || !sheet || !session.paused || drag)
      throw new Error('The marks changed. Read them again.');
    if (cmd.image !== false) {
      const picture = document.createElement('canvas');
      picture.width = layer.width;
      picture.height = layer.height;
      const ctx = picture.getContext('2d');
      ctx.imageSmoothingEnabled = false;
      ctx.drawImage(screen, 0, 0, picture.width, picture.height);
      ctx.drawImage(layer, 0, 0);
      description.image = picture.toDataURL('image/png').split(',')[1];
    }
    return description;
  }
  return {
    read, reset,
    update(state) {
      if (sheet && !samePicture(sheet.view, state)) reset();
      else if (sheet && state.actors) el('point-focus').disabled = sheet.marks.length >= limit ||
        !state.actors.find(a => a.ref === selected() && a.box);
    },
    summary() {
      if (sheet?.marks.length) return { count: sheet.marks.length, frame: sheet.view.frame, tool: 'studio_direction' };
    },
  };
}
