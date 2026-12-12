// Project an editable script instruction onto the same map as Studio Graphics.
// A coordinate may describe a cell corner, a center, an area or a path.
// Keep it separate from the runtime actor position (which can move).
const hash = n => n?.toString(16).toUpperCase().padStart(4, '0');
const height = (hp, x, z) => {
  const i = Math.floor(x / 256), j = Math.floor(z / 256);
  return i >= 0 && i < hp.width && j >= 0 && j < hp.height ? hp.cells[j * hp.width + i][0] * 256 : 0;
};
export const project = (hp, x, y, z) => ({
  x: hp.origin[0] + 3 * (x - z) / 32, y: hp.origin[1] + 3 * (x + z - y) / 32,
});
export function point(hp, site) {
  const a = site.args;
  if (a.box != null) {
    const box = hp.boxes.find(b => b.name === hash(a.box));
    if (box) return { x: (box.x0 + box.x1) / 2, y: box.y0, z: (box.z0 + box.z1) / 2, box };
  }
  const actual = site.observed?.effects?.find(e => e.position)?.position;
  if (Number.isInteger(a.path) && hp.paths[a.path]?.length && site.kind === 'enemy') {
    const route = hp.paths[a.path];
    const start = actual || site.position || route[a.point ?? 0];
    if (!start) return null;
    const { x, z } = start;
    return { x, y: start.y ?? height(hp, x, z), z, route };
  }
  const { x, z } = actual || site.position || site.center || a;
  if (!Number.isFinite(x) || !Number.isFinite(z)) return null;
  return { x, z, y: actual?.y ?? site.position?.y ?? a.y ?? height(hp, x, z) };
}
export function displaced(site, dx, dy, grid) {
  // Move on the original horizontal plane. A change in terrain height is
  // reflected after the game repositions the object on the new cell.
  const snap = d => Math.round(d / grid) * grid;
  return { x: site.args.x + snap((dx + dy) * 16 / 3), z: site.args.z + snap((dy - dx) * 16 / 3) };
}
export function patrol(site) {
  return site.kind === 'enemy' && site.editable.includes('path') && site.editable.includes('point');
}
export function patrolPoints(hp) {
  return hp.paths.map((route, path) => route.map((q, point) => ({
    path, point, ...project(hp, q.x, height(hp, q.x, q.z), q.z),
  })));
}
export function nearest(routes, x, y, preferred) {
  const distance = q => (q.x - x) ** 2 + (q.y - y) ** 2;
  return routes.flat().sort((a, b) => distance(a) - distance(b) ||
    Number(b.path === preferred) - Number(a.path === preferred))[0];
}
export function movable(site) {
  return site.editable.includes('x') && site.editable.includes('z');
}
export const colors = {
  entrance: '#5eebbb', door: '#feaa61', transition: '#feaa61', item: '#ffdc66',
  character: '#b0d4ff', enemy: '#ff7e82', boss: '#ff7e82', switch: '#dd97fd', floor_trap: '#ff7478',
};
export function color(site) { return colors[site.kind] || '#e9e8e3'; }

const maps = new Map();
async function background(room) {
  if (!room.stage?.map || !room.stage?.hp) throw new Error('No single map and terrain pair is known for this scene.');
  const { map, tileset, hp: terrain } = room.stage;
  const palette = room.sites.find(s => s.kind === 'palette' && s.args.palette != null)?.args.palette;
  const live = room.live && room.live.palette.some(n => n > 0);
  const key = [map, tileset, terrain, palette, ...(live ? room.live.palette : [])].join('/');
  if (maps.has(key)) return maps.get(key);
  const [bytes, hp, bank] = await Promise.all([
    res('map', hash(map)), fetch('/api/hp/' + hash(terrain)).then(r => r.ok && r.json()),
    !live && palette != null ? res('t92B3', hash(palette)).catch(() => null) : null,
  ]);
  if (!hp) throw new Error('Could not read the terrain grid.');
  const m = parseMP(bytes);
  if (!m.tiles) await loadPtn();
  const tileAt = m.tiles ? t => t < m.ntiles ? [m.b, m.tiles + t * 32] : null : tilesetOffsets(hash(tileset));
  if (!tileAt) throw new Error('This scene needs a separate tileset.');
  const w = Math.max(...m.ents.map(e => e.w)) * 16, h = Math.max(...m.ents.map(e => e.h)) * 16;
  const paletteName = live ? 'Live colors' : bank ? 'Script palette ' + hash(palette) : 'Grayscale';
  const colors = Array.from({ length: 256 }, (_, i) => live ? rgb(room.live.palette[i]) :
    bank ? rgb(le(bank, 20 + 2 * i)) : Array(3).fill((i & 15) * 17));
  const image = new ImageData(w, h);
  for (let k = m.ents.length - 1; k >= 0; k--) renderMP(m, m.ents[k], tileAt, colors, false, image);
  const canvas = document.createElement('canvas');
  canvas.width = w;
  canvas.height = h;
  canvas.getContext('2d').putImageData(image, 0, 0);
  const result = { hp, canvas, w, h, paletteName, key: [map, tileset, terrain].map(hash).join('-') };
  maps.set(key, result);
  if (maps.size > 3) maps.delete(maps.keys().next().value);
  return result;
}

function line(ctx, points, paint, close = false) {
  ctx.beginPath();
  for (const p of points) ctx.lineTo(p.x, p.y);
  ctx.strokeStyle = paint;
  ctx.lineWidth = 1.6;
  if (close) {
    ctx.closePath();
    ctx.fillStyle = paint + '36';
    ctx.fill();
  }
  ctx.stroke();
}

export async function loadMap(room) {
  const data = await background(room);
  const { hp } = data;
  const pins = room.sites.map(s => {
    const p = point(hp, s);
    return p && { ...project(hp, p.x, p.y, p.z), p, site: s };
  }).filter(Boolean);
  return { ...data, pins, routes: patrolPoints(hp) };
}

export function paint(output, room, data, visible, { current, shift, zoom = 1, boxes = false } = {}) {
  const { hp, canvas, w, h, pins } = data;
  if (output.width !== w || output.height !== h) {
    output.width = w;
    output.height = h;
  }
  const ctx = output.getContext('2d');
  ctx.clearRect(0, 0, w, h);
  ctx.drawImage(canvas, 0, 0);
  const k = Math.max(.7, Math.min(3, 1 / zoom));
  const path = ({ x0, z0, x1, z1, y0 }) => [[x0, z0], [x1, z0], [x1, z1], [x0, z1]]
    .map(([x, z]) => project(hp, x, y0, z));
  if (boxes) for (const b of hp.boxes) line(ctx, path(b), '#7fdafa', true);
  const view = room.live;
  if (view) {
    const x = hp.origin[0] - view.origin.x, y = hp.origin[1] - view.origin.y;
    ctx.strokeStyle = '#ffffffb0';
    ctx.lineWidth = k;
    ctx.setLineDash([4 * k, 3 * k]);
    ctx.strokeRect(x, y, 240, 160);
    ctx.setLineDash([]);
    if (view.x != null) {
      const p = project(hp, view.x, view.y, view.z);
      ctx.save();
      ctx.translate(p.x, p.y);
      ctx.scale(k, k);
      line(ctx, [{ x: 0, y: -10 }, { x: 6, y: 5 }, { x: 0, y: 1 }, { x: -6, y: 5 }], '#ffffff', true);
      ctx.fillStyle = '#386dff';
      ctx.fill();
      ctx.restore();
    }
  }
  const shown = pins.filter(pin => visible.has(pin.site));
  const selected = shown.find(pin => pin.site === current);
  if (selected && patrol(current)) {
    const route = shift?.path ?? current.args.path;
    for (const points of data.routes) {
      if (!points.length) continue;
      const primary = points[0].path === route;
      if (primary) line(ctx, points, color(current));
      for (const q of points) {
        ctx.beginPath();
        ctx.arc(q.x, q.y, (primary ? 3.5 : 2.5) * k, 0, Math.PI * 2);
        ctx.fillStyle = primary ? color(current) : '#ffffffe6';
        ctx.fill();
        ctx.strokeStyle = '#211827';
        ctx.lineWidth = k;
        ctx.stroke();
      }
    }
  }
  const ordered = selected ? [...shown.filter(p => p !== selected), selected] : shown;
  for (const pin of ordered) {
    const { site, p } = pin, chosen = site === current, tint = color(site);
    let { x, y } = pin;
    if (chosen && shift) {
      line(ctx, [{ x, y }, { x: x + shift.x, y: y + shift.y }], tint);
      x += shift.x;
      y += shift.y;
    }
    if (chosen && p.route && !patrol(site)) line(ctx, p.route.map(q => project(hp, q.x, height(hp, q.x, q.z), q.z)), tint);
    if (chosen && p.box) line(ctx, path(p.box), tint, true);
    const ring = (r, fill, stroke, thickness) => {
      ctx.beginPath();
      ctx.arc(x, y, r * k, 0, Math.PI * 2);
      ctx.fillStyle = fill;
      ctx.fill();
      ctx.strokeStyle = stroke;
      ctx.lineWidth = thickness * k;
      ctx.stroke();
    };
    if (chosen) ring(10, tint + '40', '#fff', 1.6);
    ring(chosen ? 5.5 : 4, !site.observed && view ? '#252936' : tint, '#1a1f2a', 2.8);
    ring(chosen ? 5.5 : 4, '#0000', tint, 1.5);
    if (site.observed?.effects?.some(e => e.blocked)) {
      for (const sign of [-1, 1]) line(ctx, [{ x: x - 4 * k, y: y - sign * 4 * k },
        { x: x + 4 * k, y: y + sign * 4 * k }], '#161518');
    }
  }
  return ordered;
}
