import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { parseArgs } from 'node:util';
import { examples } from './examples.mjs';
import { files, runExperiment } from './experiment.mjs';
import { listFields } from './fields.mjs';
import { classify } from './analysis.mjs';
import { validatePlan } from './plan.mjs';
import { render } from './report.mjs';
import { validateBook } from './validate.mjs';

const help = `Causeway | symbolic input experiments on an existing source port

nice -n 19 node tools/causeway/run.mjs [--example combo|movement | --plan FILE]
    [--save FILE.sav] [--movie PILOT.json [--at FRAME]] [--out FILE.html] [--json FILE.json]
    [--root REPO] [--input BUILD | --wasm FILE --types FILE --trace FILE]
    [--budget FRAMES]

--fields 'gPlayers[0]'  List typed members. Use '*' to list globals
--print combo           Print a plan to edit, without running the game
--replay FILE.json      Verify a selected run exported by the viewer from cold boot
--render FILE.json      Build HTML from a local --json result without the game
--at N                  Consume movie slots [0,N), then settle and prefix before the fork
--budget N              Cap total frame callbacks, including setup and replay (default 60000)
--input DIR             Read DIR/game/{game.wasm,trace.json} and DIR/types.json
--root DIR              Project root, inferred when installed at tools/causeway

Output defaults to causeway.html in the current directory. Paths are relative to cwd.`;

const read = file => JSON.parse(fs.readFileSync(file, 'utf8'));
const names = ['root', 'input', 'wasm', 'trace', 'types', 'save', 'movie', 'at', 'out', 'json', 'example',
  'plan', 'fields', 'replay', 'print', 'render', 'budget'];
const settings = Object.fromEntries(names.map(k => [k, { type: 'string' }]));

async function main() {
  const { values: opts } = parseArgs({ options: { ...settings, help: { type: 'boolean', short: 'h' } } });
  if (opts.help) return console.log(help);
  for (const [key, value] of Object.entries(opts))
    if (!value.trim()) throw new Error('Expected a value for --' + key);
  if (opts.at && !opts.movie) throw new Error('--at requires --movie');
  if (['plan', 'example', 'fields', 'print', 'replay', 'render'].filter(k => opts[k] !== undefined).length > 1)
    throw new Error('Choose one action or experiment');
  opts.root = path.resolve(opts.root ?? fileURLToPath(new URL('../..', import.meta.url)));
  if (opts.fields) {
    const types = read(files(opts).typesPath);
    for (const [name, type] of listFields(types, opts.fields)) console.log(name + '\t' + type);
    return;
  }
  const example = opts.print ?? opts.example ?? 'combo';
  if (!Object.hasOwn(examples, example)) throw new Error('Unknown example ' + example);
  if (opts.print) return console.log(JSON.stringify(examples[example], null, 2));
  opts.budget = Number(opts.budget ?? 60000);
  if (!Number.isSafeInteger(opts.budget) || opts.budget < 1) throw new Error('Expected a positive frame budget');
  opts.checkStop = () => {
    if (fs.existsSync('STOP') || (process.env.CAUSEWAY_STOP && fs.existsSync(process.env.CAUSEWAY_STOP)))
      throw new Error('STOP requested');
  };
  opts.checkStop();
  if (opts.movie && !opts.save) throw new Error('Pass the matching battery with --save when using a movie');
  if (opts.replay) {
    const replay = read(opts.replay);
    if (replay.format !== 'causeway-replay-1' || !Array.isArray(replay.events) || replay.events.length > 32)
      throw new Error('Expected a Causeway replay certificate');
    const fork = await runExperiment(opts, replay.plan, replay);
    return console.log('Verified every watched boundary from frame ' + fork.frame + ' through +' + replay.plan.frames);
  }

  const out = opts.out ?? 'causeway.html';
  if (!/\.html?$/i.test(out) || (opts.json && !/\.json$/i.test(opts.json))) throw new Error('Use .html for --out and .json for --json');
  const sources = [opts.plan, opts.movie, opts.render, ...Object.values(files(opts))]
    .filter(v => typeof v === 'string');
  for (const output of [out, opts.json].filter(Boolean)) {
    const target = fs.lstatSync(output, { throwIfNoEntry: false });
    if (target && (!target.isFile() || target.nlink > 1))
      throw new Error('Refusing to replace a link or non-file output');
    if (sources.some(source => {
      if (path.resolve(output) === path.resolve(source)) return true;
      if (!target) return false;
      const input = fs.statSync(source, { throwIfNoEntry: false });
      return input && input.dev === target.dev && input.ino === target.ino;
    })) throw new Error('Refusing to overwrite an input');
  }
  let book;
  if (opts.render) {
    book = validateBook(read(opts.render));
  } else {
    const plan = opts.plan ? read(opts.plan) : examples[example];
    const { grid } = validatePlan(plan);
    console.log(plan.title, '·', grid.length, 'cells ×', plan.frames, 'frames');
    book = await runExperiment(opts, plan);
  }
  console.log('Scene', book.fork.scene, '· fork', book.fork.frame, '·', book.distinct ?? book.runs.length, 'distinct input streams ·', book.callbacks, 'frame callbacks');
  for (const b of classify(book).buckets) {
    const label = book.plan.names?.find(n => JSON.stringify(n.values) === b.key)?.label ?? b.key;
    const first = book.runs[book.grid[b.best]].events.map(e => e.keys.join('+') + '@' + e.at + '×' + e.frames);
    console.log(label, b.cells.length, '· largest block', b.area, '· shortest', first.join(' ') || 'idle');
  }
  const html = render(book);
  if (opts.json) fs.writeFileSync(opts.json, JSON.stringify(book) + '\n');
  fs.writeFileSync(out, html);
  console.log('Open', out);
}

main().catch(error => {
  console.error('Causeway:', error.message);
  process.exitCode = 1;
});
