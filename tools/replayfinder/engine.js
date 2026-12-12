// The browser and CLI share evidence rules, ordering, planning and exports.
'use strict';
const Finder = (() => {
  const PEER = 'linked-scripted-peer';
  const labels = { play: 'Ordinary play', 'staged-on-both': 'Staged on both',
    [PEER]: 'Scripted peer', 'port-only': 'Port only', none: 'No agreement' };
  const grades = { ledger: 'Ledger witness', paired: 'Paired entry', linked: 'Linked review',
    raw: 'Port entry', failed: 'Incomplete run' };
  const number = x => x == null ? '—' : x.toLocaleString('en-US');
  const by = (...keys) => (a, b) => {
    for (const k of keys) {
      const x = k(a), y = k(b);
      if (x !== y) return x < y ? -1 : 1;
    }
    return 0;
  };
  const buttons = mask => ['A','B','Select','Start','Right','Left','Up','Down','R','L']
    .filter((_, b) => mask & (1 << b)).join(' + ') || 'Release';
  const escape = s => s.replace(/[.*+?^${}()|[\]\\]/g, '\\$&');
  const python = 'build/venv/bin/python';
  const base = 'build/replayfinder';
  // Escape every non-lowercase byte, including the escape character itself.
  // Recorder sessions must be unique even on case-insensitive filesystems.
  const slug = r => 'rf-' + r.id.replace(/[^a-z0-9-]/g,
    c => '_' + c.charCodeAt(0).toString(16).padStart(2,'0'));
  const price = r => r.end == null ? null : r.end + 1;
  const credited = r => r.credit.startsWith('yes:') && r.status === 'pass' && r.rom === 'match';
  const reviewEnd = r => r.id.startsWith('staged/') ? r.observer?.samples?.at(-1)?.tick : r.end;
  const lower = s => s.toLowerCase();
  const unique = arr => [...new Set(arr)];

  function command(recipes, tick) {
    if (!recipes.length) return '';
    const filter = recipes.map(r => escape(r.id)).join('|');
    if (tick != null && (tick < 1 || recipes.length !== 1 || !canClip(recipes[0])
        || frameAt(recipes[0], tick) == null)) throw new Error('No safe recorded poll prefix');
    return "nice " + python + " tools/portcov/rebuild.py -j1 --entry-only --only '^(?:" +
      filter + ")$'" + (tick == null ? ' --digest build/portcov/replayfinder-digest.json'
      : ' --through-tick ' + tick);
  }

  function frameAt(r, tick) {
    if (!Number.isInteger(tick) || tick < 0 || !r.movie?.skipPollFrames) return null;
    let frame = tick;
    for (const skip of r.movie.skipPollFrames) {
      if (skip > frame) break;
      frame++;
    }
    return frame < r.frames ? frame : null;
  }
  const canClip = r => !!(r.archive && r.movie.skipPollFrames && !r.movie.tickKeyRuns
    && !r.movie.stageWitness && !r.movie.cablePeer && !Object.keys(r.movie).some(k => k.endsWith('V1')));

  function atFrame(r, frame) {
    if (frame == null || !r.movie || frame < 0 || frame >= r.frames) return null;
    let lo = 0, hi = r.offsets.length;
    while (lo + 1 < hi) {
      const mid = (lo + hi) >> 1;
      if (r.offsets[mid] <= frame) lo = mid;
      else hi = mid;
    }
    return lo;
  }

  function recorder(r) {
    const m = r.movie;
    if (!m) return {blocked: 'This testbench case requires the scenario runner.'};
    if (!m.save?.sha256) return {blocked: 'No pinned battery.'};
    if (m.commands?.length || m.cablePeer || m.rtcFault || m.clock === 'running')
      return {blocked: 'Recorder movies cannot apply procedures, cable peers, RTC faults or a running clock.'};
    if (m.solar?.some(([,level]) => level !== (m.initialSolar ?? 232)))
      return {blocked: 'This movie changes sensor level during playback.'};
    const name = slug(r), filename = name + '.json';
    const save = 'build/portcov/batteries/' + m.save.sha256 + '.sav';
    const warnings = ['Pad experiment only. Recheck the observed state in the recording.'];
    if (m.solarIrqs || m.vblanks) warnings.push('Recorder ignores IRQ and lag schedules.');
    return {filename, save, name, warnings,
      command: python + ' -m tools.recorder record ' + name + ' --movie ' + base + '/' +
        filename + ' --time ' + (m.time ?? '2025-11-13T12:00:00Z') + ' --solar ' + (m.initialSolar ?? 232),
      verify: python + ' -m tools.recorder verify ' + name,
      serve: python + ' -m tools.recorder serve ' + name};
  }
  function movieInput(r) {
    const info = recorder(r);
    if (info.blocked) throw new Error(info.blocked);
    return {save:info.save, goal:r.id, frames:r.frames,
      movie:r.movie.keyRuns.flatMap(([k,n]) => Array(n).fill(k))};
  }

  // Archived stageWitness movies record both executions as field samples.
  // A testbench staged/ID has a different, status-based control format.
  function movieWitness(movie, rom) {
    const spec = movie?.stageWitness;
    if (!spec) return true;
    const before = movie.commands?.[0]?.afterTick;
    const agrees = (actual, tick, expected) => actual && actual.tick === tick && expected &&
      Object.entries(expected).every(([key,value]) => JSON.stringify(actual[key]) === JSON.stringify(value));
    return spec.closeTick === rom.through &&
      agrees(rom.witness?.before,before,spec.before) &&
      agrees(rom.witness?.after,spec.closeTick,spec.after) &&
      agrees(rom.control?.before,before,spec.before) &&
      agrees(rom.control?.after,spec.closeTick,spec.without);
  }

  function create(data) {
    const {functions: funcs, recipes, shims, ram} = data;
    const names = new Map(), traces = new Map(), files = new Map(), ids = new Map();
    const replacements = new Set(shims.map(s => s.trace));
    for (const [i,r] of recipes.entries()) {
      if (ids.has(r.id)) throw new Error('Duplicate recipe ' + r.id);
      if (credited(r) && (!Number.isSafeInteger(reviewEnd(r)) || reviewEnd(r) < 0 ||
          reviewEnd(r) > r.end || ['fail','pending'].includes(r.judgment) ||
          (r.judgment === 'weak' && !r.notShown?.length)))
        throw new Error('Inconsistent review for ' + r.id);
      r.i = i;
      ids.set(r.id,r);
      r.entered = [];
      if (r.archive) r.movie = JSON.parse(r.archive);
      if (r.movie) {
        r.frames = 0;
        r.offsets = r.movie.keyRuns.map(([,n]) => {
          const start = r.frames;
          r.frames += n;
          return start;
        });
      }
      r.title = r.movie?.outcome?.name || r.label || r.bank?.label || r.id;
      r.withheld = new Set(r.notShown);
      r.peer = new Set(r.linkCredited);
      r.stalls = new Set(r.flagged);
    }
    for (const [i,f] of funcs.entries()) {
      f.i = i;
      f.rom = parseInt(f.addr,16);
      f.back = [];
      if (f.witness != null) {
        const r = recipes[f.witness];
        if (!r || !credited(r) || r.withheld.has(f.name) || !f.hits.includes(f.witness) ||
            !['play','staged-on-both'].includes(r.kind) || f.close !== reviewEnd(r))
          throw new Error('Inconsistent ledger witness for ' + f.name);
      }
      if (f.file) {
        if (!files.has(f.file)) files.set(f.file, []);
        files.get(f.file).push(f);
      }
      for (const n of [f.name,...(f.aliases || [])]) {
        const key = lower(n);
        if (names.has(key) && names.get(key) !== f) throw new Error('Ambiguous symbol ' + n);
        names.set(key,f);
      }
      if (f.trace != null) {
        if (traces.has(f.trace) || replacements.has(f.trace))
          throw new Error('Ambiguous trace ID for ' + f.name);
        traces.set(f.trace,f);
      }
      for (const j of f.hits) recipes[j].entered.push(i);
      f.text = lower([f.name, f.addr, f.file, f.unit, f.category, ...(f.aliases || []),
        ...(f.refs || []), f.lead?.class].join(' '));
    }
    for (const f of funcs) for (const i of f.links || []) funcs[i].back.push(f.i);
    const sorted = [...funcs].sort(by(f => f.rom));

    // Validate the trace universe and whole original-body set before attaching
    // any tick to the baseline. A comparison file never edits the baseline.
    function measure(r, d) {
      if (!Array.isArray(d?.firstTicks)) throw new Error(r.id + ' has no firstTicks');
      const first = new Map(), seen = new Set(), rom = d.rom || {};
      if ((d.polls != null && (!Number.isSafeInteger(d.polls) || d.polls < 0)) ||
          (rom.through != null && (!Number.isSafeInteger(rom.through) || rom.through < -1)))
        throw new Error(r.id + ' invalid poll interval');
      for (const pair of d.firstTicks) {
        if (!Array.isArray(pair) || pair.length !== 2 || !pair.every(Number.isSafeInteger)
            || pair[1] < 0 || seen.has(pair[0])) throw new Error(r.id + ' invalid/duplicate first tick');
        const [trace,tick] = pair;
        // The final poll can be followed by untimed tail work at tick polls.
        if (d.polls != null && tick > d.polls) throw new Error(r.id + ' first tick past run');
        seen.add(trace);
        if (replacements.has(trace)) continue;
        const f = traces.get(trace);
        if (!f) throw new Error(r.id + ' unknown trace ID ' + trace);
        first.set(f.i,tick);
      }
      const paired = new Set(), close = rom.close ?? rom.through;
      const match = ['play','staged-on-both',PEER].includes(r.kind) &&
        d.kind === r.kind && d.status === 'pass' && rom.status === 'match' &&
        rom.projection === 'portcov-v3' && Number.isSafeInteger(rom.through) && rom.through >= 1 &&
        rom.through + 1 === d.polls && Number.isSafeInteger(close) && close >= 0 && close <= rom.through;
      const held = d.held || d.review || d.reading || d.weak || d.battery === 'implicit' ||
        [d.controls,d.conformance].some(x => x && x.status !== 'pass');
      // Mirror portcov's reviewed_sources. A matching projection can still
      // lose credit, e.g. when the omitted-stage control reaches the goal.
      const sources = Array.isArray(rom.reviewed) ? [...rom.reviewed] : [];
      const validSources = Array.isArray(rom.reviewed) && sources.every(x => typeof x === 'string' &&
        (x === 'expectedOutcome' || x === 'stageWitness' || x.startsWith('outcome:')));
      if (d.conformance?.status === 'pass' && typeof d.conformance.observer === 'string')
        sources.push('conformance:' + d.conformance.observer);
      const staged = r.id.startsWith('staged/');
      const controlsNeeded = r.id.startsWith('auto/') &&
        (r.movie?.outcome || sources.some(x => ['expectedOutcome','outcome:portcov-v3','stageWitness'].includes(x)));
      const reviewed = validSources && !held && !rom.outcomeRejected && sources.length > 0 &&
        'yes: ' + sources.join(', ') === r.credit &&
        (!controlsNeeded || d.controls?.status === 'pass') && movieWitness(r.movie,rom) &&
        (staged ? Number.isSafeInteger(rom.close) && rom.close <= rom.through &&
          rom.close === reviewEnd(r) &&
          rom.control?.status === 'match' && rom.control.outcome === 'fails' : rom.close == null);
      if (match && !held && (!credited(r) || reviewed) && Array.isArray(rom.entries)) {
        // measure.mjs emits only shared originals entered by the run end.
        const shared = new Set(rom.entries);
        for (const [i,t] of first) {
          if (t <= rom.through && shared.delete(funcs[i].rom) && t <= close) paired.add(i);
        }
        if (shared.size) throw new Error(r.id + ' ROM entries disagree with port traces');
      }
      return {first, paired, close, match, reviewed, seen:seen.size};
    }
    const timed = [];
    function attach(digest,hash) {
      // Validate all rows before publishing even one new measurement.
      const pending = [];
      for (const [id,d] of Object.entries(digest)) {
        const r = ids.get(id);
        if (!r) throw new Error('Unknown digest recipe ' + id);
        // Full digests include testbench stalls with null firstTicks.
        // Leave them untimed and keep checking all measured rows atomically.
        if (r.status === 'hang' && d?.status === r.status && r.traces === 0 && !r.entered.length &&
            r.end == null && r.rom === 'unavailable' && d.firstTicks == null && d.polls == null &&
            (d.kind ?? 'port-only') === r.kind && d.rom?.status == null &&
            d.rom?.through == null && d.rom?.entries == null) continue;
        const run = measure(r,d);
        if (credited(r) && (!run.match || !run.reviewed || !Array.isArray(d.rom.entries)))
          throw new Error('Digest disagrees with reviewed interval for ' + id);
        if (d.status !== r.status || d.kind !== r.kind || d.rom?.status !== r.rom ||
            (d.rom?.through >= 0 && d.rom.through != null ? d.rom.through : null) !== r.end ||
            run.seen !== r.traces || run.first.size !== r.entered.length ||
            r.entered.some(i => !run.first.has(i))) throw new Error('Digest disagrees with inventory for ' + id);
        for (const i of run.first.keys()) {
          const f = funcs[i];
          if (f.witness === r.i && (run.close !== f.close || !run.paired.has(i) || run.first.get(i) > f.close))
            throw new Error('Cannot substantiate witness ' + f.name + ' in ' + id);
        }
        pending.push([r,run]);
      }
      if (!pending.length) throw new Error('Empty digest');
      for (const [r,run] of pending) {
        if (!r.run) {
          timed.push(r);
          for (const i of run.first.keys()) funcs[i].timed = (funcs[i].timed || 0) + 1;
        }
        r.run = run;
        r.digestHash = hash;
      }
      return pending.length;
    }
    if (data.digest) attach(data.digest,data.digestHash);

    function address(str) {
      if (!/^(?:0x|sub_)?0?8[0-9a-f]{6}$/i.test(str)) return;
      const a = parseInt(str.replace(/^sub_/i,''),16);
      let lo = 0, hi = sorted.length;
      while (lo < hi) {
        const mid = (lo + hi) >> 1;
        if (sorted[mid].rom <= a) lo = mid + 1;
        else hi = mid;
      }
      const f = sorted[lo-1];
      if (f && (a === f.rom || a < f.rom + f.size)) return f;
    }
    function consumers(header) {
      const seen = new Set([header]), out = [];
      for (const path of seen) {
        if (files.has(path)) out.push(...files.get(path));
        else for (const user of data.users?.[path] || []) seen.add(user);
      }
      return out.sort(by(f=>f.rom));
    }
    function atLine(path,line) {
      return files.get(path)?.filter(f => f.line <= line && line <= (f.endLine || f.line)) || [];
    }

    // Parse only new-side coordinates. Include the entire file when a
    // deletion, helper, declaration or unmatched range is ambiguous.
    function patch(text) {
      const targets = new Set(), unknown = new Set(), expanded = new Set();
      let file, line, deletions = false, added = false, hunks = false;
      function whole() {
        if (!file) return;
        const list = files.get(file) || consumers(file);
        if (!list.length) unknown.add(file);
        else {
          expanded.add(file);
          for (const f of list) targets.add(f);
        }
      }
      function endHunk() {
        if (deletions && !added) whole();
        deletions = added = false;
      }
      for (const s of text.split(/\r?\n/)) {
        if (s.startsWith('diff --git ')) {
          endHunk();
          file = line = null;
        } else if (/^\+\+\+ (?:b\/)?(?:src|include)\//.test(s) || s.startsWith('+++ /dev/null')) {
          endHunk();
          file = s.slice(4).split('\t')[0].replace(/^b\//,'');
          line = null;
        } else if (s.startsWith('+++ ')) {
          endHunk();
          file = line = null;
          unknown.add(s.slice(4).split('\t')[0]);
        } else if (s.startsWith('@@ ')) {
          endHunk();
          const m = /^@@ -\d+(?:,\d+)? \+(\d+)(?:,\d+)? @@/.exec(s);
          if (!m || !file) {unknown.add('Unmapped hunk');continue;}
          hunks = true;
          line = Number(m[1]);
          if (!files.has(file)) whole();
        } else if (line!=null && s.startsWith('-')) {
          deletions = true;
        } else if (line!=null && s.startsWith('+')) {
          const match = atLine(file,line);
          if (match.length===1) targets.add(match[0]);
          else if (!expanded.has(file)) whole();
          line++;
          added = true;
        } else if (line!=null && s.startsWith(' ')) {
          endHunk();
          line++;
        }
      }
      endHunk();
      if (!hunks) unknown.add('No unified diff hunks');
      return {targets:[...targets],unknown:[...unknown],expanded:[...expanded]};
    }
    function resolve(text) {
      if (/^(diff --git |@@ -\d+)/m.test(text)) return patch(text);
      const out = [], unknown = [];
      for (let raw of text.split(/[\s,;|&()]+/).filter(Boolean)) {
        raw = raw.replace(/^\.\//,'').replace(/^[ab]\/((?:src|include)\/)/,'$1');
        const loc = /^(.*\.c):(\d+)(?::\d+)?:?$/.exec(raw);
        if (loc) {
          const found = atLine(loc[1],Number(loc[2]));
          if (found.length) out.push(...found);
          else if (files.has(loc[1])) out.push(...files.get(loc[1]));
          else unknown.push(raw);
          continue;
        }
        const f = names.get(lower(raw)) || address(raw);
        if (f) out.push(f);
        else if (files.has(raw)) out.push(...files.get(raw));
        else if (Object.hasOwn(data.users || {},raw) && consumers(raw).length) out.push(...consumers(raw));
        else if (Object.hasOwn(ram,raw)) out.push(...funcs.filter(x => x.refs?.includes(raw)));
        else if (raw.endsWith('*') && raw.length > 1) {
          const q = lower(raw.slice(0,-1));
          const group = funcs.filter(f => lower(f.name).startsWith(q) || lower(f.file).startsWith(q));
          if (group.length) out.push(...group);
          else unknown.push(raw);
        } else unknown.push(raw);
      }
      return {targets:unique(out), unknown};
    }
    function search(query) {
      const q = lower(query.trim());
      if (!q) return funcs;
      const exact = address(q);
      if (exact) return [exact];
      if (files.has(query.trim())) return files.get(query.trim());
      const parts = q.split(/\s+/);
      return funcs.filter(f => parts.every(w => f.text.includes(w))).sort(by(
        f => lower(f.name) === q ? 0 : lower(f.name).startsWith(q) ? 1 :
             lower(f.name).includes(q) ? 2 : 3, f => f.rom));
    }

    function grade(f,r) {
      if (f.witness === r.i) return 'ledger';
      if (r.status !== 'pass') return 'failed';
      if (credited(r) && !r.withheld.has(f.name)) {
        if (r.kind === PEER) return r.peer.has(f.name) ? 'linked' : 'raw';
        if (r.run?.paired.has(f.i)) return 'paired';
      }
      return 'raw';
    }
    function evidence(f,r) {
      const level = grade(f,r);
      const first = r.run?.first.get(f.i) ?? null;
      return {name:f.name, address:f.addr, grade:level, first, frame:frameAt(r,first),
        reviewedClose:credited(r) ? reviewEnd(r) : null,
        close: level === 'ledger' ? f.close : level === 'paired' ? r.run.close : null,
        flagged:r.stalls.has(f.name), withheld:r.withheld.has(f.name),
        both:r.run ? r.run.paired.has(f.i) : null};
    }
    const rank = {ledger:0,paired:1,linked:2,raw:3,failed:4};
    function routes(f, order='trust') {
      const all = f.hits.map(i => recipes[i]);
      const trust = r => rank[grade(f,r)], cost = r => price(r) ?? Infinity;
      const first = r => r.run?.first.get(f.i) ?? Infinity;
      const sort = order === 'first' ? [first,trust,cost] : order === 'length' ? [cost,trust,first]
        : [trust,r => credited(r) ? 0 : 1, r => r.kind === 'play' ? 0 : 1,cost,first];
      return all.sort(by(...sort,r => r.id));
    }

    // The intersection is distinct from set cover. Avoiding a target
    // means only that its original body was not observed during this run.
    function together(targets, options={}) {
      if (!targets.length) return [];
      const {avoid=[],ordered=false,play=false,policy='entry',timed=false,clean=false} = options;
      const limit = {ledger:0,paired:1,linked:2,entry:3}[policy];
      const seed = targets.reduce((x,y) => x.hits.length <= y.hits.length ? x : y);
      const avoidIDs = new Set(avoid.flatMap(f => f.hits));
      const result = [];
      for (const id of seed.hits) {
        const r = recipes[id];
        if ((play && r.kind !== 'play') || r.status !== 'pass' || avoidIDs.has(id) ||
            ((ordered || timed) && !r.run)) continue;
        if (!targets.every(f => f.hits.includes(id) && rank[grade(f,r)] <= limit &&
                            (!clean || !r.stalls.has(f.name)))) continue;
        const sequence = targets.map(f => evidence(f,r));
        const ascending = r.run ? sequence.every((v,i) => !i || sequence[i-1].first < v.first) : null;
        if (ordered && !ascending) continue;
        const ticks = sequence.map(e => e.first);
        const span = r.run ? Math.max(...ticks) - Math.min(...ticks) : null;
        result.push({id:r.id, kind:r.kind, polls:price(r), sequence, ascending, span,
          weakest:sequence.reduce((a,e) => rank[a] >= rank[e.grade] ? a : e.grade,'ledger'),
          command:command([r])});
      }
      return result.sort(by(x => rank[x.weakest],x => x.polls ?? Infinity,x => x.id));
    }

    // Every edge carries its own evidence grade. A credited recipe is not
    // automatically a witness for the other functions it happened to enter.
    function plan(targets, options={}) {
      const opt = {policy:'paired', objective:'polls', play:false, timed:false,
        budget:0, clean:false, ...options};
      const runs = opt.objective === 'runs';
      const allowed = {ledger:0, paired:1, linked:2, entry:3}[opt.policy];
      if (allowed == null) throw new Error('Unknown policy');
      const pool = new Map(), eligible = new Set();
      let individual = 0;
      for (const f of targets) {
        let best = Infinity;
        for (const i of f.hits) {
          const r = recipes[i], polls = price(r);
          if ((opt.play && r.kind !== 'play') || (opt.timed && !r.run) ||
              (opt.clean && r.stalls.has(f.name)) || rank[grade(f,r)] > allowed ||
              (polls == null && (!runs || opt.budget))) continue;
          if (!pool.has(i)) pool.set(i,{r,polls,cost:runs ? 1 : polls, hits:[]});
          const c = pool.get(i);
          c.hits.push(f);
          eligible.add(f);
          best = Math.min(best,c.cost);
        }
        if (best < Infinity) individual += best;
      }
      const all = [...pool.values()].sort(by(c => c.cost,c => c.polls ?? Infinity,
        c => c.r.kind === 'play' ? 0 : 1,c => c.r.id));
      const common = all.filter(c => c.hits.length === targets.length);
      const exact = eligible.size <= 16 && !opt.budget;
      const selected = exact ? minimum(all,[...eligible]) : greedy(all,eligible,opt.budget);
      const todo = new Set(targets);
      const suite = selected.map(c => {
        const take = c.hits.filter(f => todo.delete(f));
        return {id:c.r.id, kind:c.r.kind, polls:c.polls, path:c.r.path, sha256:c.r.sha, digest:c.r.digestHash,
          targets:take.map(f => evidence(f,c.r)), totalHits:c.hits.length};
      });
      const gaps = [...todo].map(f => ({name:f.name,address:f.addr,
        reason: eligible.has(f) ? 'Greedy budget selection left this uncovered' : !f.hits.length ?
          f.lead?.class || 'No original entry' : 'No eligible run under filters'}));
      return {schema:1, options:opt, method:exact ? 'minimum' : 'greedy',
        targets:targets.map(f => f.name), covered:targets.length-gaps.length,
        polls:suite.every(s => s.polls != null) ? suite.reduce((n,s) => n+s.polls,0) : null,
        individual, common:common.map(c => c.r.id), suite, gaps, command:command(selected.map(c => c.r))};
    }

    // Find a naturally occurring comparison. Match battery, clock and sensor
    // inputs, then maximize the common controller prefix before a real split.
    function controls(f,r) {
      if (!ordinary(r) || !f.hits.includes(r.i)) return [];
      const m = r.movie, key = environment(m);
      const candidates = [];
      for (const b of recipes) {
        if (!ordinary(b) || f.hits.includes(b.i) || environment(b.movie) !== key) continue;
        const split = divergence(r,b);
        if (!split) continue;
        const entryFrame = frameAt(r,r.run?.first.get(f.i));
        if (entryFrame != null && entryFrame < split.frame) continue;
        candidates.push({id:b.id, ...split, duration:b.frames,
          schedules: !!(b.movie.solarIrqs || b.movie.vblanks || m.solarIrqs || m.vblanks),
          command:command([r,b])});
      }
      return candidates.sort(by(c => -c.frame,c => Math.abs(c.duration - r.frames),c => c.id));
    }

    function compare(plan, digest) {
      if (plan?.schema !== 1 || !Array.isArray(plan.suite) ||
          !Array.isArray(plan.targets) || !Array.isArray(plan.gaps))
        throw new Error('Invalid suite manifest');
      // A truncated manifest must not pass by checking only the remaining runs.
      const selected = plan.suite.flatMap(s=>s.targets);
      const requested = new Set(plan.targets);
      const expectedPolls = plan.suite.some(s=>s.polls == null) ? null :
        plan.suite.reduce((sum,s)=>sum+s.polls,0);
      if (plan.polls !== expectedPolls || plan.covered !== selected.length ||
          requested.size !== plan.targets.length ||
          new Set(plan.suite.map(s=>s.id)).size !== plan.suite.length ||
          ![...selected,...plan.gaps].every(t=>requested.delete(t?.name)) || requested.size)
        throw new Error('Suite manifest targets or poll totals changed');
      const rows = [];
      for (const step of plan.suite) {
        const r = ids.get(step.id), d = digest[step.id];
        if (!r || step.kind !== r.kind || step.path !== r.path || step.sha256 !== r.sha ||
            step.polls !== price(r) || !Array.isArray(step.targets) || !step.targets.length)
          throw new Error('Recipe or interval changed for ' + step.id);
        if (!d || !Array.isArray(d.firstTicks)) {
          rows.push({id:step.id, error:'No measurement', status:d?.status ?? 'absent'});
          continue;
        }
        const run = measure(r,d);
        if (run.match && credited(r) && !run.reviewed) {
          rows.push({id:r.id, status:d.status, error:'Reviewed outcome, control or close changed'});
          continue;
        }
        const checks = step.targets.map(t => {
          const f = names.get(lower(t.name));
          if (!f || f.addr !== t.address || f.name !== t.name || !f.hits.includes(r.i) ||
              (['ledger','paired'].includes(t.grade) &&
               (t.close !== reviewEnd(r) || !credited(r) || r.withheld.has(t.name))) ||
              (t.grade === 'linked' && grade(f,r) !== 'linked'))
            throw new Error('Target inventory changed for ' + t.name);
          const first = run.first.get(f.i) ?? null;
          return {name:t.name, first, delta:first == null || t.first == null ? null : first-t.first,
            status:first == null ? 'missing' : run.paired.has(f.i) ? 'both' : 'port only'};
        });
        rows.push({id:r.id, status:d.status, match:run.match, end:d.rom?.through ?? null,
          expectedEnd:r.end, checks});
      }
      return rows;
    }
    return {funcs,recipes,ram,shims,files,names,ids,timed,hash:data.digestHash,
      address,resolve,search,grade,evidence,routes,plan,controls,compare,measure,attach,together,patch,consumers,atLine};
  }

  function minimum(all, targets) {
    // Memoized set cover, branching on the rarest remaining target.
    const bits = new Map(targets.map((f,i) => [f,1 << i]));
    const masks = new Map();
    for (const c of all) {
      const mask = c.hits.reduce((m,f) => m | bits.get(f),0);
      if (!masks.has(mask)) masks.set(mask,c); // already sorted by cost
    }
    const groups = [...bits.values()].map(bit => ({bit,
      options:[...masks].filter(([mask]) => mask & bit)})).sort(by(g => g.options.length));
    const memo = new Map([[0,{cost:0,list:[]}]]);
    function visit(left) {
      if (memo.has(left)) return memo.get(left);
      const group = groups.find(g => left & g.bit);
      let best;
      for (const [mask,c] of group.options) {
        if (best && c.cost > best.cost) break;
        const tail = visit(left & ~mask), cost = c.cost + tail.cost;
        if (!best || cost < best.cost || (cost === best.cost && tail.list.length+1 < best.list.length))
          best = {cost, list:[c,...tail.list]};
      }
      memo.set(left,best);
      return best;
    }
    return visit((1 << targets.length)-1).list;
  }

  function greedy(all, eligible, budget) {
    const left = new Set(eligible), selected = [], count = new Map();
    let remaining = budget || Infinity;
    for (const c of all) c.gain = c.hits.length;
    const adjacency = new Map([...eligible].map(f => [f,[]]));
    for (const c of all) for (const f of c.hits) adjacency.get(f).push(c);
    while (left.size) {
      let best;
      for (const c of all) {
        if (!c.gain || c.polls > remaining) continue;
        if (!best || c.gain*best.cost > best.gain*c.cost) best = c;
      }
      if (!best) break;
      selected.push(best);
      remaining -= best.polls || 0;
      for (const f of best.hits) {
        count.set(f,(count.get(f)||0)+1);
        if (left.delete(f)) for (const c of adjacency.get(f)) c.gain--;
      }
    }
    for (const c of [...selected].sort(by(c => -c.cost))) {
      if (c.hits.every(f => count.get(f) > 1)) {
        selected.splice(selected.indexOf(c),1);
        for (const f of c.hits) count.set(f,count.get(f)-1);
      }
    }
    return selected;
  }

  const ordinary = r => r.kind === 'play' && credited(r) && r.movie?.save?.sha256 &&
    !r.movie.commands?.length && !r.movie.rtcFault && !r.movie.cablePeer;
  const environment = m => JSON.stringify([m.save.sha256,m.time ?? '2025-11-13T12:00:00Z',
    m.clock ?? 'fixed',m.initialSolar ?? 232,m.solar ?? []]);
  function divergence(a,b) {
    let i=0, j=0, frame=0;
    const left = a.movie.keyRuns, right = b.movie.keyRuns;
    while (i < left.length && j < right.length) {
      if (left[i][0] !== right[j][0]) return {frame, positive:left[i][0], negative:right[j][0]};
      const endA = a.offsets[i]+left[i][1], endB = b.offsets[j]+right[j][1];
      frame = Math.min(endA,endB);
      if (frame === endA) i++;
      if (frame === endB) j++;
    }
    return null;
  }
  return {create,labels,grades,number,buttons,command,price,credited,frameAt,atFrame,
    canClip,recorder,movieInput,slug,base,python,PEER,minimum,greedy,by};
})();
if (typeof module !== 'undefined') module.exports = Finder;
