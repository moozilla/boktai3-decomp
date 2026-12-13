// The game's background format gives each 8x8 tile its own bank of
// fifteen opaque RGB555 colors. Empty index zero is transparent. Do not
// change colors to make a picture fit without telling the author.
const DIGITS = '.123456789ABCDEF';
const rgb = n => '#' + [n & 31, (n >> 5) & 31, (n >> 10) & 31]
  .map(c => ((c << 3) | (c >> 2)).toString(16).padStart(2, '0')).join('');

function rgb15(pixels, index) {
  const i = index * 4;
  return (pixels[i] >> 3) | ((pixels[i + 1] >> 3) << 5) | ((pixels[i + 2] >> 3) << 10);
}
function banksFor(tiles) {
  const banks = [];
  // Place difficult tiles first. Reuse palettes even for nonadjacent pieces
  // of the same character. Empty slots are shared by later tiles.
  for (const tile of [...tiles].sort((a, b) => b.colors.size - a.colors.size)) {
    if (tile.colors.size > 15)
      throw new Error('Tile at ' + tile.x + ', ' + tile.y + ' uses more than 15 colors. Choose a simpler frame.');
    let best = null;
    for (const bank of banks) {
      const extra = [...tile.colors].filter(c => !bank.colors.has(c)).length;
      if (bank.colors.size + extra > 15) continue;
      if (best === null || extra < best.extra) best = { bank, extra };
    }
    if (!best && banks.length === 13)
      throw new Error('This picture did not fit the 13 background palettes. Try a frame with fewer effects.');
    if (!best) banks.push({ id: banks.length, colors: new Map() });
    const bank = best?.bank ?? banks.at(-1);
    for (const color of tile.colors) {
      if (!bank.colors.has(color)) bank.colors.set(color, DIGITS[bank.colors.size + 1]);
    }
    tile.bank = bank;
  }
  return banks;
}
export function capture(pixels, { id, name, cutout }) {
  if (pixels.length !== 240 * 160 * 4) throw new Error('Capture a 240 by 160 screen');
  if (!Number.isInteger(id) || id < 1 || id > 65535 ||
      typeof name !== 'string' || !/^[a-zA-Z_][a-zA-Z0-9_-]*$/.test(name))
    throw new Error('Supply a resource ID and a name with no spaces');
  if (cutout) {
    const { x, y, width, height, transparent = true, origin } = cutout;
    if (![x, y, width, height].every(Number.isInteger) || x < 0 || y < 0 ||
        width < 1 || height < 1 || width > 32 || height > 32 || x + width > 240 || y + height > 160)
      throw new Error('Choose a rectangle within the screen, up to 32 by 32 pixels');
    if (origin !== undefined && (!Array.isArray(origin) || origin.length !== 2 ||
        !origin.every((c, i) => Number.isInteger(c) && c >= 0 && c <= [width, height][i])))
      throw new Error('Choose an origin inside the sprite');
    const background = transparent ? rgb15(pixels, 240 * y + x) : -1;
    const ink = new Map();
    const rows = Array.from({ length: height }, (_, row) => {
      let out = '';
      for (let i = x; i < x + width; i++) {
        const c = rgb15(pixels, 240 * (y + row) + i);
        if (c === background) { out += '.'; continue; }
        if (!ink.has(c)) ink.set(c, DIGITS[ink.size + 1]);
        if (ink.size > 15) throw new Error('This cutout uses more than 15 colors');
        out += ink.get(c);
      }
      return out;
    });
    if (!ink.size) throw new Error('This cutout would be transparent');
    return { sprite: { id, name, colors: [...ink.keys()].map(rgb), origin: origin ?? [width >> 1, height],
      frames: [{ name: 'still', rows }] } };
  }
  const tiles = [];
  for (let y = 0; y < 160; y += 8) {
    for (let x = 0; x < 240; x += 8) {
      const data = Array.from({ length: 64 }, (_, i) => rgb15(pixels, (y + (i >> 3)) * 240 + x + (i & 7)));
      tiles.push({ x, y, data, colors: new Set(data) });
    }
  }
  const palette = banksFor(tiles);
  const colors = palette.flatMap((bank, index) => {
    const entries = [...bank.colors.keys()].map(rgb);
    if (index + 1 < palette.length) while (entries.length < 15) entries.push('#000000');
    return entries;
  });
  const rows = Array(160).fill('');
  const banks = Array(20).fill('');
  for (const tile of tiles) {
    banks[tile.y / 8] += tile.bank.id.toString(16).toUpperCase();
    tile.data.forEach((color, i) => { rows[tile.y + (i >> 3)] += tile.bank.colors.get(color); });
  }
  const backdrop = { id, name, colors, rows };
  if (palette.length > 1) backdrop.banks = banks;
  return { backdrop, bankCount: palette.length };
}
