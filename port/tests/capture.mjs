import test from 'node:test';
import assert from 'node:assert/strict';
import { capture } from '../../tools/studio/play/capture.mjs';

const req = { id: 0x7cd3, name: 'post' };
const canvas = () => new Uint8ClampedArray(240 * 160 * 4);
const put = (data, x, y, r, g, b) => data.set([r, g, b, 255], (y * 240 + x) * 4);

test('the upper left color becomes transparent only on cutouts that request it', () => {
  const data = canvas();
  put(data, 4, 2, 253, 0, 5);
  const cutout = { x: 3, y: 2, width: 2, height: 2 };
  const { sprite } = capture(data, { ...req, cutout });
  assert.deepEqual(sprite.origin, [1, 2]);
  assert.deepEqual(sprite.frames[0].rows, ['.1', '..']);
  assert.deepEqual(sprite.colors, ['#ff0000']);
  cutout.transparent = false;
  assert.deepEqual(capture(data, { ...req, cutout }).sprite.frames[0].rows, ['12', '11']);
  assert.throws(() => capture(data, { ...req, cutout: { ...cutout, width: 33 } }), /rectangle/);
  assert.throws(() => capture(data, { ...req, cutout: { ...cutout, origin: [7, 2] } }), /origin/);
});

test('two tiles can share patterns but need different palettes', () => {
  const data = canvas();
  for (let x = 0; x < 16; x++) {
    for (let y = 0; y < 8; y++) put(data, x, y, 8 * ((y*8 + x%8) % 15 + 1), x < 8 ? 16 : 0, 0);
  }
  const { backdrop, bankCount } = capture(data, req);
  assert.equal(bankCount, 3);
  assert.equal(backdrop.colors.length, 31);
  assert.equal(backdrop.banks[0].slice(0, 3), '012');
  assert.equal(backdrop.rows[0].slice(0, 16), '1234567812345678');
  assert.equal(backdrop.rows[159].length, 240);
  put(data, 4, 2, 217, 33, 33);
  assert.throws(() => capture(data, req), /15 colors/);
  assert.throws(() => capture(data, { ...req, cutout: { x: 0, y: 0, width: 16, height: 8 } }), /15 colors/);
  assert.throws(() => capture(data, { ...req, id: 0 }), /16-bit|resource ID/);
  assert.throws(() => capture(data, { ...req, name: '../screen' }), /name/);
});
