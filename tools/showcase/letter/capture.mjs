// Feed mGBA's native frames through the same asset maker as studio_capture.
// A menu and a single sprite suffice. Never put the pixels in source control.
import fs from 'node:fs';
import { capture } from '../../studio/play/capture.mjs';

function pixels(file) {
  const bytes = fs.readFileSync(file);
  const header = Buffer.from('P6\n240 160\n255\n');
  if (!bytes.subarray(0, header.length).equals(header) || bytes.length !== header.length + 240 * 160 * 3)
    throw new Error('Expected a 240x160 PPM shot from the cartridge');
  const rgba = new Uint8Array(240 * 160 * 4);
  for (let i = 0; i < 240 * 160; i++) {
    const offset = header.length + i * 3;
    rgba.set(bytes.subarray(offset, offset + 3), i * 4);
    rgba[i * 4 + 3] = 255;
  }
  return rgba;
}

const old = pixels(process.argv[2]), revised = pixels(process.argv[3]);
const cutout = { x: 31, y: 68, width: 10, height: 13, origin: [5, 12] };
const { sprite } = capture(old, { id: 0x7cd5, name: 'small_n', cutout });
const blank = (cutout.y * 240 + cutout.x) * 4, color = old.slice(blank, blank + 4);
for (let y = cutout.y; y < cutout.y + cutout.height; y++)
  for (let x = cutout.x; x < cutout.x + cutout.width; x++) old.set(color, 4 * (y * 240 + x));
const before = capture(old, { id: 0x7cd3, name: 'empty_line' });
const after = capture(revised, { id: 0x7cd4, name: 'awake' });
if (before.bankCount !== 1 || after.bankCount !== 1 || sprite.colors.length !== 3)
  throw new Error('The two screens differ from the expected Sleep menus. Check the save and English project.');
console.log(JSON.stringify({ backdrops: [before.backdrop, after.backdrop], sprites: [sprite] }));
