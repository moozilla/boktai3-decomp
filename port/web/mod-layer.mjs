// Decorations stay on the browser's output surface. The game, its OAM,
// and exported patches never read pixels back from here.
const WIDTH = 240, HEIGHT = 160;
function integer(value, min, max) {
  if (!Number.isInteger(value) || value < min || value > max)
    throw new Error('Invalid drawing coordinate or size');
  return value;
}
function color(value) {
  if (typeof value !== 'string' || !/^#[0-9a-f]{6}$/i.test(value))
    throw new Error('Use #rrggbb colors');
  return parseInt(value.slice(1, 3), 16) | parseInt(value.slice(3, 5), 16) << 8 | parseInt(value.slice(5), 16) << 16;
}
function blend(a, b, amount) {
  const inverse = 256 - amount;
  const rb = ((a & 0xff00ff) * inverse + (b & 0xff00ff) * amount) >>> 8;
  const g = ((a & 0xff00) * inverse + (b & 0xff00) * amount) >>> 8;
  return 0xff000000 | (rb & 0xff00ff) | (g & 0xff00);
}
export function validateEffects(effects, actors) {
  if (!Array.isArray(effects) || effects.length > 32) throw new Error('Use up to 32 drawing operations');
  return effects.map(e => {
    const opacity = e.opacity ?? 1;
    if (!Number.isFinite(opacity) || opacity < 0 || opacity > 1) throw new Error('Opacity must be 0 to 1');
    const alpha = Math.round(opacity * 256);
    if (e.kind === 'tint') return { kind: e.kind, tint: color(e.color), alpha };
    if (e.kind === 'sprite') {
      if (!Array.isArray(e.rows) || !e.rows.length || e.rows.length > 64 || e.rows.some(
        line => typeof line !== 'string' || line.length > 64 || /[^.0-9a-f]/i.test(line)))
        throw new Error('Use at most 64 rows of 64 pixels, . for clear or 0–f for a palette index');
      if (!Array.isArray(e.palette) || e.palette.length > 16 || !e.palette.length) throw new Error('Use 1 to 16 colors');
      const palette = e.palette.map(color);
      for (const line of e.rows) for (const digit of line)
        if (digit !== '.' && parseInt(digit, 16) >= palette.length) throw new Error('Missing palette entry ' + digit);
      return { kind: e.kind, rows: e.rows, palette, x: integer(e.x, -32768, 32767), y: integer(e.y, -32768, 32767), alpha };
    }
    if (e.kind === 'ghost') {
      const actor = actors[e.index];
      if (!actor?.position || !Number.isInteger(e.index)) throw new Error('Choose a positioned actor for a ghost');
      const world = ['x', 'y', 'z'].map(k => integer(e.position?.[k], -32768, 32767));
      return { kind: e.kind, id: actor.id, name: actor.name, world, tint: color(e.color), alpha };
    }
    throw new Error('Unknown drawing operation');
  });
}

export function drawEffects(output, effects, g, tools, actors) {
  let sprites, live;
  for (const e of effects) {
    if (e.alpha === 0) continue;
    if (e.kind === 'tint') {
      for (let i = 0; i < output.length; i++) output[i] = blend(output[i], e.tint, e.alpha);
    } else if (e.kind === 'sprite') {
      e.rows.forEach((row, dy) => {
        const y = e.y + dy;
        if (y < 0 || y >= HEIGHT) return;
        for (let dx = 0; dx < row.length; dx++) {
          const x = e.x + dx;
          if (x < 0 || x >= WIDTH || row[dx] === '.') continue;
          const i = y * WIDTH + x;
          output[i] = blend(output[i], e.palette[parseInt(row[dx], 16)], e.alpha);
        }
      });
    } else if (e.kind === 'ghost') {
      live ??= actors.list();
      const actor = live.find(a => a.id === e.id && a.name === e.name);
      if (!actor?.box || !actor.anchor) continue;
      sprites ??= new Uint32Array(tools.spriteLayer().buffer);
      const point = g.lib.project(...e.world);
      const [left, top, width, height] = actor.box;
      const dx = point.x - actor.anchor.x, dy = point.y - actor.anchor.y;
      for (let y = Math.max(top, 0, -dy); y < Math.min(top + height, HEIGHT, HEIGHT - dy); y++) {
        for (let x = Math.max(left, 0, -dx); x < Math.min(left + width, WIDTH, WIDTH - dx); x++) {
          const source = sprites[y * WIDTH + x];
          if (!(source >>> 24)) continue;
          const i = (y + dy) * WIDTH + x + dx;
          // Avoid drawing over the live player with their own afterimage.
          if (sprites[i] >>> 24) continue;
          output[i] = blend(output[i], blend(source, e.tint, 140), e.alpha);
        }
      }
    }
  }
}
