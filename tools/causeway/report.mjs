import fs from 'node:fs';
import { validateBook } from './validate.mjs';

const read = file => fs.readFileSync(new URL(file, import.meta.url), 'utf8');

// Three small modules are shared with Node. Inline them as one lexical scope
// for file:// pages, where relative module imports can be blocked by CORS.
export function render(book) {
  validateBook(book);
  const code = ['plan.mjs', 'analysis.mjs', 'viewer.js'].map(name =>
    read(name).replace(/^import .*?;$/gm, '').replace(/^export /gm, '')).join('\n');
  const data = JSON.stringify(book).replaceAll('<', '\\u003c');
  // Insert each slot once, even when a user label contains a template marker.
  const slots = { STYLE: read('viewer.css'), DATA: data, APP: code.replace(/<\/script/gi, '<\\/script') };
  return read('viewer.html').replace(/\/\*(STYLE|DATA|APP)\*\//g, (_, key) => slots[key]);
}
