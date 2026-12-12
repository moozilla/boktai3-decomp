// Exercise the actual bundled script against a tiny document stub, without a
// browser. Only run code produced by our renderer, never HTML supplied on disk.
import assert from 'node:assert/strict';
import vm from 'node:vm';
import fs from 'node:fs';
import { render } from '../report.mjs';
import { classify, certificate } from '../analysis.mjs';

const digest = '0'.repeat(64);
const example = {
  version: 1,
  plan: {
    title: 'Pulse', frames: 3, steps: [{ at: 'x', keys: ['A'] }],
    x: { label: 'Delay', values: [null, 1] }, y: { label: 'Y', values: [null] },
    watch: { Echo: 'echo' }, group: [{ field: 'Echo', op: 'max' }],
  },
  info: { wasm: digest, types: digest, battery: digest, rom: digest,
    time: '2000-01-01T00:00:00Z', solar: 232, movieFrames: 0 },
  fork: { frame: 0, scene: null, prefix: digest },
  watchOrder: [['Echo', 'echo']], types: ['u16'], columns: [[0, 0], [0, 0, 2, 1, 3, 0]],
  runs: [{ events: [], trace: [0] }, { events: [{ at: 1, frames: 1, keys: ['A'] }], trace: [1] }],
  grid: [0, 1], control: 0, focus: 1, verified: 1, callbacks: 14,
  proofs: [{ id: 1, variants: [{ mask: 0, id: 0 }] }],
};

async function check(book, filename) {
  const html = render(book);
  if (filename) assert.equal(fs.readFileSync(filename, 'utf8'), html, 'stale offline page');
  assert.doesNotMatch(html, /<(?:script|link)\b[^>]*(?:src|href)=/i);
  const scripts = [...html.matchAll(/<script[^>]*>(.*?)<\/script>/gs)];
  assert.equal(scripts.length, 2);
  const elements = new Map();
  function register(markup) {
    for (const [, id] of markup.matchAll(/\bid="([\w-]+)"/g)) {
      elements.set(id, {
        style: { setProperty() {} }, value: '', textContent: '',
        setAttribute() {}, focus() {}, querySelectorAll() { return []; },
        showModal() { this.open = true; }, close() { this.open = false; },
        set innerHTML(text) { this.content = text; register(text); },
        get innerHTML() { return this.content; },
      });
    }
  }
  register(html.split('<script')[0]);
  const get = id => elements.get(id);
  elements.set('book', {});
  get('book').textContent = scripts[0][1];
  get('filter').value = 'different';
  const document = { getElementById: get, addEventListener() {}, createElement: () => ({ click() {} }) };
  let download;
  const URL = { createObjectURL(blob) { download = blob; return 'blob:test'; } };
  vm.runInNewContext(scripts[1][1], { document, URL, Blob, clearInterval, structuredClone, setTimeout() {} });
  assert.equal(get('count').textContent, classify(book).buckets.length);
  assert.equal(get('question').textContent, book.plan.title);
  assert.ok(get('pair').innerHTML.includes('Cold replay'));
  assert.equal((get('matrix').innerHTML.match(/class="cell"/g) ?? []).length, book.grid.length);
  get('export').onclick();
  get('saveRecord').onclick();
  assert.deepEqual(JSON.parse(await download.text()), certificate(book, book.verified));
  get('close').onclick();
  get('csv').onclick();
  assert.equal((await download.text()).trim().split('\n').length, book.plan.frames + 2);
  get('seek').oninput({ target: { value: 1 } });
  assert.equal(get('tick').textContent, '+1');
  get('control').onclick();
  get('swap').onclick();
  get('swap').onclick();
  get('lens').onchange({ target: { value: 1 } });
  get('lens').onchange({ target: { value: 0 } });
  get('explain').onclick();
  assert.match(get('body').innerHTML, /Timing rule/);
  get('close').onclick();
  if (book.proofs.length) {
    get('proof').onclick();
    assert.match(get('body').innerHTML, /subsets tested/);
    get('close').onclick();
  }
  get('edit').onclick();
  assert.equal(get('savePlan').disabled, false);
  get('editor').value = '{}';
  get('editor').oninput();
  assert.equal(get('savePlan').disabled, true);
  console.log('PASS offline script, comparison, grouping, evidence, exports and editor', book.grid.length, 'cells');
}

await check(example);
if (process.argv[2]) await check(JSON.parse(fs.readFileSync(process.argv[2], 'utf8')), process.argv[3]);
