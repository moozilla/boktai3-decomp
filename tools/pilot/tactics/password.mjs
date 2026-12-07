// Boktai 3 password format (title "Enter password?" -> PasswordMenu), worked out from the ROM:
// Password_DecodeEntry, NameEntry_DecodeAndValidate, EncodedRecord_DecodeAlternateFields,
// EncodedRecord_XorRange, Crc_Compute16 (notes/staged-frontier-10, -11).
//
// 24 symbols of 6 bits, read LSB first. Bits 0-15 CRC-CCITT (MSB first, init 0xFFFF,
// complemented) of symbols 3..23 as they are entered, 16-17 unused, 18-20 version (1),
// 21-23 key. From bit 24 the record fields; symbols 4..23 are then XORed with a mask stream
// (seed 0xB8E6E, word = seed * 0x6262C05D + 1, skipping key + 4 words first).

export const FIELDS = [
  ['sessionValue', 6], ['value660', 3], ['value662', 4], ['counter538', 8], ['value664', 7],
  ['value7B4', 6], ['reserved18', 6], ['value520', 10], ['value51C', 8], ['elapsedUnits', 6],
  ['value536', 16], ['name0', 8], ['name1', 8], ['name2', 8], ['name3', 8], ['name4', 8],
];

function writeBits(codes, pos, count, value) {
  for (let i = 0; i < count; i++, pos++) codes[Math.floor(pos / 6)] |= ((value >>> i) & 1) << (pos % 6);
  return pos;
}
function readBits(codes, pos, count) {
  let v = 0;
  for (let i = 0; i < count; i++, pos++) v |= ((codes[Math.floor(pos / 6)] >> (pos % 6)) & 1) << i;
  return [v >>> 0, pos];
}
function xorRange(codes, start, end, seed, skip, mask) {
  let word = 0xffff;
  const next = () => (seed = (Math.imul(seed, 0x6262c05d) + 1) >>> 0);
  for (let i = 0; i < skip + 4; i++) word = (word ^ next()) >>> 0;
  for (let i = start; i < end; i++) {
    codes[i] = (codes[i] ^ word) & mask;
    word = (word ^ next()) >>> 0;
  }
}
export function crc16(data, start, end, poly = 0x1021) {
  let crc = 0xffff;
  for (let i = start; i < end; i++) {
    crc ^= data[i] << 8;
    for (let b = 0; b < 8; b++) crc = crc & 0x8000 ? ((crc << 1) ^ poly) : crc << 1;
    crc &= 0xffff;
  }
  return ~crc & 0xffff;
}

// fields: { sessionValue, ..., name: [b0..b4] }; returns 24 codes (0..63).
export function encode(fields, key = 0) {
  const codes = new Array(24).fill(0);
  let pos = 24;
  for (const [name, bits] of FIELDS) {
    const v = name.startsWith('name') ? (fields.name?.[Number(name[4])] ?? 0) : (fields[name] ?? 0);
    pos = writeBits(codes, pos, bits, v);
  }
  xorRange(codes, 4, 24, 0xb8e6e, key, 63);
  writeBits(codes, 18, 3, 1);
  writeBits(codes, 21, 3, key);
  writeBits(codes, 0, 16, crc16(codes, 3, 24));
  return codes;
}

export function decode(input) {
  const codes = [...input];
  let pos = 0, crc, version, key;
  [crc, pos] = readBits(codes, pos, 16);
  [, pos] = readBits(codes, pos, 2);
  [version, pos] = readBits(codes, pos, 3);
  [key, pos] = readBits(codes, pos, 3);
  if (crc16(codes, 3, 24) !== crc) return { error: -1 };
  xorRange(codes, 4, 24, 0xb8e6e, key, 63);
  const out = { version, key, name: [] };
  pos = 24;
  for (const [name, bits] of FIELDS) {
    let v;
    [v, pos] = readBits(codes, pos, bits);
    if (name.startsWith('name')) out.name.push(v); else out[name] = v;
  }
  return out;
}

// Keyboard selection k (PasswordMenu.selection; its label is text 9447 + k) that types
// symbol code c. The decode table (text 9513) lists glyphs 0x8001.. in code order; keys
// 38-44 show five of them in a different order (both string tables read from the ROM).
// Key 64 shows the table's 65th glyph, which GlyphTable_FindPair never reaches (it scans
// 64 pairs), so it always fails; keys 60-64 sit on the right-hand column.
export function keyForCode(c) {
  if (c < 38 || c >= 45) return c;
  if (c <= 42) return c + 2;
  return c - 5; // 43 -> 38, 44 -> 39
}

// PasswordMenu_MoveCursor{Up,Down,Left,Right}.
const UP = { 0: 25, 1: 26, 2: 27, 3: 28, 4: 29, 30: 55, 31: 56, 32: 57, 33: 58, 34: 59, 60: 65, 61: 65, 62: 60, 63: 61, 64: 62, 65: 64 };
const DOWN = { 25: 0, 26: 1, 27: 2, 28: 3, 29: 4, 55: 30, 56: 31, 57: 32, 58: 33, 59: 34, 60: 62, 61: 63, 62: 64, 63: 64, 64: 65, 65: 60 };
const LEFT = { 0: 61, 5: 63, 10: 64, 15: 65, 20: 65, 25: 65, 30: 4, 35: 9, 40: 14, 45: 19, 50: 24, 55: 29, 60: 34, 62: 39, 64: 44, 65: 49 };
const RIGHT = { 4: 30, 9: 35, 14: 40, 19: 45, 24: 50, 29: 55, 34: 60, 39: 62, 44: 64, 49: 65, 54: 65, 59: 65, 61: 0, 63: 5, 64: 63, 65: 15 };
export const MOVES = {
  up: s => UP[s] ?? s - 5, down: s => DOWN[s] ?? s + 5, left: s => LEFT[s] ?? s - 1, right: s => RIGHT[s] ?? s + 1,
};

// Shortest list of d-pad presses from selection a to b.
export function route(a, b) {
  const prev = new Map([[a, null]]);
  const queue = [a];
  while (queue.length) {
    const s = queue.shift();
    if (s === b) break;
    for (const [dir, f] of Object.entries(MOVES)) {
      const t = f(s);
      if (t >= 0 && t <= 65 && !prev.has(t)) { prev.set(t, [s, dir]); queue.push(t); }
    }
  }
  const path = [];
  for (let s = b; prev.get(s); s = prev.get(s)[0]) path.unshift(prev.get(s)[1]);
  return path;
}
