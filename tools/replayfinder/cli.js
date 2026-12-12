'use strict';
const fs = require('node:fs');
const F = require('./engine.js');
const read = f => fs.readFileSync(f,'utf8');
const json = o => console.log(JSON.stringify(o,null,2));
const where = f => f.file ? f.file + (f.line ? ':'+f.line : '') : f.unit;
const describe = f => ({name:f.name, address:f.addr, source:where(f), evidence:f.kind,
  entries:f.hits.length, timed:f.timed || 0, refs:f.refs, blocks:f.blocks, lead:f.lead});

function main(a,db) {
  switch (a.action) {
    case 'build': return; // F.create validated the catalog.
    case 'search': {
      const hits = db.search(a.query), top = hits.slice(0,a.limit);
      if (a.json) json({count:hits.length,results:top.map(describe)});
      else {
        for (const f of top) console.log(f.addr, f.name, '·', where(f),'·',f.kind,'·',f.hits.length,'runs');
        console.log(hits.length,'matches');
      }
      break;
    }
    case 'find': {
      const {targets:[f,...more],unknown} = db.resolve(a.query);
      if (unknown.length || !f || more.length) throw new Error('Supply one exact symbol or address. Try search or plan.');
      const routes = db.routes(f,a.sort).filter(r => !a.recipe || r.id === a.recipe);
      if (a.recipe && !routes.length) throw new Error('No such original-body hit');
      const best = routes[0];
      const hits = routes.slice(0,a.limit).map(r => ({id:r.id, kind:r.kind, status:r.status,
        ...db.evidence(f,r), intervalEnd:r.end, rom:r.rom, credit:r.credit, source:r.path, command:F.command([r])}));
      const result = {...describe(f), hits};
      if (best) {
        const m = best.movie;
        const first = hits[0].first;
        result.setup = {bank:best.bank,save:m?.save,commands:m?.commands,setup:best.setup,
          pilot:best.pilot,frames:best.frames, observer:m?.outcome?.observer ?? best.observer, title:best.title,
          prefix:first >= 1 && F.canClip(best) && F.frameAt(best,first) != null ?
            F.command([best],first) : null, recorder:F.recorder(best)};
        result.controls = db.controls(f,best).slice(0,a.limit);
      }
      if (a.json) return json(result);
      console.log(f.name, f.addr, where(f),'·', f.hits.length,'entries');
      if (!hits.length) {
        console.log('No original entry. Static leads only.');
        if (f.shim != null) console.log('Replacement:',db.shims[f.shim].file);
        if (f.lead) json(f.lead);
        return;
      }
      for (const h of hits) console.log(h.id, '·', h.kind, '·', F.grades[h.grade],
        '· first', h.first ?? '?', 'frame', h.frame ?? '?', '· function close', h.close ?? '?',
        '· run end', h.intervalEnd ?? '?', h.withheld ? '· withheld' : '',h.flagged ? '· stall/desync' : '');
      if (hits[0].reviewedClose!=null && hits[0].reviewedClose<best.end)
        console.log('Staged review closes at',hits[0].reviewedClose,'on the port. ROM coverage spans the full run.');
      console.log(best.title, '·', best.path, '·', best.credit);
      if (best.bank) console.log('Bank',best.bank.checkpoint,best.bank.label);
      console.log(hits[0].command);
      if (result.setup.prefix) console.log('Diagnostic prefix only\n'+result.setup.prefix);
      if (result.controls.length) {
        const c = result.controls[0];
        console.log('Same-start comparison', c.id, '· first pad difference at frame', c.frame,
          F.buttons(c.positive),'vs',F.buttons(c.negative));
      }
      break;
    }
    case 'together':
    case 'plan': {
      const query = db.resolve(a.targets.join(' '));
      const extra = db.resolve(a.list ? read(a.list) : '');
      const targets = [...new Set([...query.targets,...extra.targets])];
      const unknown = [...query.unknown,...extra.unknown];
      if (extra.expanded?.length) console.error('Expanded entire units or header consumers:',extra.expanded.join(', '));
      if (unknown.length) throw new Error('Unresolved: ' + unknown.join(', '));
      if (!targets.length) throw new Error('Supply symbols, addresses or source files');
      const {policy,objective,play,timed,clean,budget} = a;
      if (a.action === 'together') {
        const no = db.resolve(a.avoid.join(' '));
        if (no.unknown.length) throw new Error('Unknown exclusions: ' + no.unknown.join(', '));
        const all = db.together(targets, {policy,play,timed,clean,ordered:a.ordered,avoid:no.targets});
        const rows = all.slice(0,a.limit);
        if (a.json) return json({count:all.length,results:rows});
        console.log(all.length,'completed shared runs ·',policy,
          a.ordered ? '· measured first ticks in strict order' : '· listed in query order');
        for (const r of rows) {
          console.log(r.id, '·',r.kind,'·',r.polls ?? '?','polls');
          console.log(' ',r.sequence.map(t => t.name+' @ '+(t.first ?? '?')+' ('+t.grade+')').join(' / '));
        }
        if (rows.length) console.log(rows[0].command);
        return;
      }
      const p = db.plan(targets,{policy,objective,play,timed,clean,budget});
      if (a.json) return json(p);
      console.log(p.method, '·', p.covered + '/' + targets.length,'eligible targets covered ·',
        p.suite.length,'runs ·', p.polls ?? 'unknown','polls');
      for (const s of p.suite) console.log(s.id, s.kind, '→', s.targets.map(t =>
        t.name + ' (' + t.grade + ')').join(', '));
      for (const g of p.gaps) console.log('Gap',g.name,'·',g.reason);
      if (p.command) console.log(p.command);
      break;
    }
    case 'export': {
      const r = db.ids.get(a.recipe);
      if (!r) throw new Error('Unknown recipe');
      if (a.recorder) {
        const movie = F.movieInput(r), info = F.recorder(r);
        console.error(info.warnings.join(' '),'\nPlace in',F.base+'/'+info.filename,
          'after portcov creates the battery.\n'+info.command+'\n'+info.verify);
        process.stdout.write(JSON.stringify(movie)+'\n');
      } else {
        if (!r.archive) throw new Error('No archived movie for this ID. Use portcov --only.');
        process.stdout.write(r.archive);
      }
      break;
    }
    case 'compare': {
      const report = db.compare(JSON.parse(read(a.manifest)), JSON.parse(read(a.result)));
      if (a.json) json(report);
      else for (const run of report) {
        console.log(run.id,run.status,run.error || (run.match ? 'projection matched' : 'no strict projection'));
        if (!run.error && run.end !== run.expectedEnd)
          console.log('  Interval changed from',run.expectedEnd,'to',run.end);
        for (const t of run.checks || []) console.log(' ',t.name, t.status, 'first',t.first ?? '?','Δ',t.delta ?? '?');
      }
      if (!report.length) console.error('No planned runs to compare.');
      if (!report.length || report.some(r => r.error || !r.match || r.end !== r.expectedEnd ||
          r.checks.some(t => t.status !== 'both'))) process.exitCode = 2;
      break;
    }
  }
}
try { main(JSON.parse(process.argv[2]),F.create(JSON.parse(read(0)))); }
catch (e) { console.error('replayfinder:',e.message); process.exitCode = 1; }
