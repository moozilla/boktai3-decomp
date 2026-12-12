/* Pure functions shared by the offline page and Node tests.
 * Strings stay in text_bank source notation until the textarea boundary. */
const Lab = (() => {
  const tagRE = /<[^<>\n]*>/gu;
  const atomRE = /<[^<>\n]*>|\\x[0-9a-fA-F]{2}|\\.|\{[^{}]*\}|./gsu;
  const variable = /^<(NAME|BIKE|VAR|EXTEND)(?:=\d+)?>$/;
  const controls = s => s.match(tagRE) || [];
  const unpack = s => s.replace(/\\\\|\\n/g, x => x === '\\n' ? '\n' : x);
  const pack = s => s.replace(/\r?\n/g, '\\n');
  const plain = s => unpack(s.replace(tagRE, t => variable.test(t) ? t : ''));
  const clean = s => plain(s).replace(/\s+/g, ' ').trim();
  const title = s => clean(s.replace(/^<LABEL[^>]*>.*?<\/LABEL>:?/, '')).replace(/^"/, '');
  const playback = s => s.split('<END>',1)[0];
  const suffix = s => s.slice(playback(s).length + 5);
  const isTail = s => s.includes('<END>') && !clean(s);
  const rawOptions = s => Array.from(s.matchAll(/<ALTER>(.*?)<\/ALTER>/g), m => m[1]);
  const options = s => rawOptions(s).map(v=>v.trim());
  // Index, not wording, is sent to the callback. Keep Japanese and the
  // initial working bank separate so a swap in either language is visible.
  function answerReview(source,starting,text) {
    if (!source.includes('<ALTER>')) return null;
    const raw=[source,starting,text].map(rawOptions);
    const same=(a,b)=>a.length===b.length && a.every((v,i)=>v===b[i]);
    const report={jp:raw[0],before:raw[1],after:raw[2],translated:!same(raw[0],raw[1]),warning:''};
    if (same(raw[1],raw[2])) return report;
    const [jp,before,after]=raw.map(xs=>xs.map(v=>v.trim()));
    const reordered=(xs,ys=after)=>!same(xs,ys) && same([...xs].sort(),[...ys].sort());
    // A slot can own a dynamic prefix such as EXTEND. Its visible wording
    // can trade places while the controls correctly stay in their slots.
    const literals=xs=>xs.map(v=>v.replace(tagRE,'').trim());
    const words=literals(after);
    const moved=xs=>after.some((v,i)=>v && v!==xs[i] && xs.includes(v));
    if (reordered(before)) report.warning='Answer swap detected against starting text';
    else if (reordered(jp)) report.warning='Answer swap detected against Japanese';
    else if (words.every(Boolean) && [before,jp].some(xs=>reordered(literals(xs),words)))
      report.warning='Answer swap detected in literal text';
    else if (new Set(after).size<after.length) report.warning='Repeated answer labels';
    else if (moved(before) || moved(jp)) report.warning='An answer label appears in another slot';
    else report.warning='Answer text changed';
    return report;
  }
  // NameEntry_AppendChar writes slots 0 through 4, two bytes each.
  const profile = {cols:28, rows:3, name:10, value:6};
  const own = (obj, key) => Object.prototype.hasOwnProperty.call(obj, key);

  function engine(cmap) {
    const mapped = new Set(Object.values(cmap));
    // Numeric aliases of whitespace glyphs have width but no visible ink.
    const blanks = new Set(Object.entries(cmap).filter(([c])=>!c.trim()).map(([,g])=>g));
    const inked = t => !t.tag && !t.nl && t.raw.trim() && !blanks.has(t.glyph);
    function tokens(s) {
      const parts = [];
      let ink = 0;
      for (const match of s.matchAll(atomRE)) {
        const raw = match[0], code = raw.codePointAt(0);
        const p = {raw, ink, w:0, bytes:raw.length, at:match.index};
        if (raw === '\\n') {
          p.nl = true;
          p.bytes = 1;
        } else if (raw.length > 1 && raw.startsWith('<')) {
          p.tag = true;
          if (variable.test(raw)) p.dynamic = /^<(NAME|BIKE)>/.test(raw) ? 'name' : 'value';
          if (['<WEIGHT>', '<ALTER>'].includes(raw)) ink = 1;
          if (['</WEIGHT>', '</ALTER>'].includes(raw)) ink = 0;
        } else if (['\\{', '\\\\'].includes(raw)) {
          p.ascii = raw.charCodeAt(1);
          p.bytes = p.w = 1;
        } else if (raw.length === 1 && code >= 32 && code < 127 && !'<{\\'.includes(raw)) {
          p.ascii = code;
          p.w = 1;
        } else {
          let glyph;
          if (own(cmap,raw)) glyph = cmap[raw];
          else if (/^\{[0-9A-F]{4}\}$/.test(raw)) glyph = parseInt(raw.slice(1,-1),16);
          if (mapped.has(glyph) && (glyph & 255)) {
            p.glyph = glyph;
            p.bytes = p.w = 2;
          } else {
            p.bad = raw === '<' ? 'Unclosed tag' : raw.startsWith('\\') ?
              'Unsupported escape ' + raw : 'Unavailable glyph ' + raw;
            p.w = 1;
          }
        }
        parts.push(p);
      }
      return parts;
    }

    // ChoiceMenu_LayoutText uses explicit newlines only. The message renderer
    // independently wraps before a 1- or 2-cell glyph. Compare the cursors.
    function check(source, s, cfg=profile, dialogue=true, starting=source) {
      const errors = new Set(), warnings = new Set();
      const expected = controls(source), actual = controls(s);
      const parts = tokens(s), lines = [[]], widths = [0], choices = [];
      const layout = dialogue || actual.includes('<ALTER>');
      if (expected.filter(t=>t.startsWith('<LABEL')).length!==expected.filter(t=>t==='</LABEL>').length)
        warnings.add('Source LABEL tags are unbalanced. Preserve original controls pending review.');
      let bytes=0, wrap=0, dynamic=false, menuX=0, menuY=0, active=null;
      const newline = () => { lines.push([]); widths.push(0); };
      if (s.length > 8192) errors.add('Over 8192 characters');
      if (/\$[A-Z]=====/.test(s)) errors.add('Embedded script record');
      // END completes this step. Depending on pauseOnTags it can consume
      // one more glyph. Omit the suffix from the preview, but count its
      // bytes and let the independent menu scanner continue.
      const end=playback(s).length;
      if (suffix(s)!==suffix(source)) errors.add('Changed data after END · restore the original suffix');
      if (suffix(s)) warnings.add('Preview omits data after END. The last step can consume another glyph. Menus scan the suffix.');
      if (!parts.some(p=>p.at<end && inked(p)) && tokens(playback(source)).some(inked))
        errors.add('Empty body');
      if (expected.join('') !== actual.join('')) {
        const i = Array.from({length:Math.max(expected.length,actual.length)},(_,j)=>j)
          .find(j=>expected[j] !== actual[j]);
        errors.add('Control ' + (i+1) + ' expects ' + (expected[i] || 'no tag') + ' · found ' + (actual[i] || 'none'));
      }
      for (const p of parts) {
        if (p.bad) errors.add(p.bad);
        bytes += p.bytes;
        const playing=p.at<end;
        if (p.dynamic) { p.w = cfg[p.dynamic]; if (playing) dynamic=true; }
        if (p.nl) {
          menuX=0;
          menuY++;
          if (playing) newline();
          continue;
        }
        if (p.raw === '<ALTER>') {
          active = {x:menuX,y:menuY,at:p.at,visible:false};
          if (playing && (menuY !== lines.length-1 || menuX !== widths.at(-1)))
            warnings.add('Choice cursor differs from rendered text');
        } else if (p.raw === '</ALTER>' && active) {
          if (active.y !== menuY) errors.add('Line break inside choice');
          if (active.y !== menuY || (playing && active.y !== lines.length-1))
            warnings.add('Choice crosses a row');
          if (!active.visible || active.y === menuY && menuX <= active.x)
            errors.add('Empty choice');
          active.end = menuX;
          choices.push(active);
          active=null;
        }
        if (active && (inked(p) || p.dynamic)) active.visible=true;
        // ChoiceMenu_ParseTag returns *at* '>' for unhandled tags. Its
        // caller counts that byte, even for a name rendered as many cells.
        if (p.tag && !/^<\/?ALTER>|^<(?:EXTEND|VAR)(?:=\d+)?>/.test(p.raw)) {
          menuX++;
          if (active) warnings.add('Check control inside choice against cursor width');
        } else menuX += p.w;
        if (!playing || !p.w) continue;
        // Stock names use wide glyphs. An odd custom reserve ends with
        // one narrow cell. Other substitutions use narrow placeholders.
        const step=p.dynamic==='name' ? 2 : p.dynamic ? 1 : p.w;
        for (let n=0; n<p.w; n+=step) {
          const w=Math.min(step,p.w-n);
          if (widths.at(-1) + w > cfg.cols) { newline(); wrap++; }
          lines.at(-1).push({...p,w,x:widths.at(-1)});
          widths[widths.length-1] += w;
        }
      }
      for (let i=0; i<choices.length; i++) {
        const a=choices[i], b=choices[i-1];
        if (a.end > cfg.cols) warnings.add('Choice extends past window');
        if (b && b.y===a.y && a.x-b.end < 1)
          warnings.add('No space for choice cursor');
      }
      const used = widths.findLastIndex(x=>x>0)+1;
      if (layout && used>cfg.rows) warnings.add('Needs ' + used + ' rows of ' + cfg.rows);
      if (layout && wrap) warnings.add('Automatic wrap ×' + wrap);
      if (actual.includes('<ALTER>') && /<NAME>|<BIKE>/.test(s))
        warnings.add('Check name width against choice cursor');
      const answers=answerReview(source,starting,s);
      if (answers?.warning) warnings.add(answers.warning+' · verify each response by slot');
      return {parts, lines, widths, choices, used, bytes, wrap, dynamic, layout, answers,
              errors:[...errors], warnings:[...warnings]};
    }

    function width(s,cfg) {
      return tokens(s).reduce((n,p)=>n+(p.dynamic ? cfg[p.dynamic] : p.w),0);
    }

    // Minimum-raggedness English wrap. Keep the label row, blank lines,
    // explicit menu rows and tag order. Do not truncate or split a word.
    function reflow(s,cfg=profile) {
      if (tokens(s).some(p=>p.bad) || s.includes('<END>')) return s;
      const chunks = unpack(s).split('\n');
      const out=[], body=[];
      function flush() {
        if (!body.length) return;
        const words=body.join(' ').trim().split(/ +/);
        const sizes=words.map(w=>width(w,cfg));
        const cost=Array(words.length+1).fill(Infinity), next=[];
        cost[words.length]=0;
        for (let i=words.length-1; i>=0; i--) {
          let sum=0;
          for (let j=i; j<words.length; j++) {
            sum+=sizes[j]+(j===i?0:1);
            if (sum>cfg.cols) break;
            const candidate=cost[j+1]+cfg.cols**2+(cfg.cols-sum)**2*(j===words.length-1?0.45:1);
            if (candidate<cost[i]) { cost[i]=candidate; next[i]=j+1; }
          }
        }
        if (!Number.isFinite(cost[0])) out.push(...body);
        else for (let i=0;i<words.length;i=next[i]) out.push(words.slice(i,next[i]).join(' '));
        body.length=0;
      }
      for (const row of chunks) {
        const choices=row.match(/<ALTER>.*?<\/ALTER>/g);
        if (choices && !row.replace(/<ALTER>.*?<\/ALTER>/g,'').trim()) {
          flush();
          // Keep the row count and option order. Reserve cursor gutters.
          const total=choices.reduce((n,w)=>n+width(w,cfg),0);
          const free=cfg.cols-total;
          if (free<choices.length) out.push(row);
          else out.push(' '+choices.join(' '.repeat(Math.max(1,Math.floor((free-1)/choices.length)))));
        } else if (!row.trim() || choices || /^<LABEL[^>]*>.*?<\/LABEL>:?$/.test(row)) {
          flush(); out.push(row);
        } else body.push(row);
      }
      flush();
      const result=out.join('\\n');
      return controls(result).join('')===controls(s).join('') ? result : s;
    }

    function repair(source,s) {
      // Only propose self-contained fixes. Never guess a translated name.
      const prefix = source.match(/^(?:<PROC=\d+>|<LABEL=[^<>]+><\/LABEL>)+/)?.[0];
      const candidates = [];
      if (prefix) candidates.push(prefix+s);
      candidates.push(s.replace(/<\/WEIGHT(?=[.,!?]|$)/g,'</WEIGHT>'));
      if (!/WEIGHT/.test(source))
        candidates.push(s.replace(/<\/?WEIGHT(?:>|(?=[.,!?]|$))/g,''));
      candidates.push(s.replace(/<LABEL=[^>]+>/,source.match(/<LABEL=[^>]+>/)?.[0] || ''));
      return candidates.find(t=>t!==s && !check(source,t).errors.length) || s;
    }

    // Redistribute an English speech over its existing page IDs. Search possible
    // word boundaries, carrying the cheapest feasible prefix for each boundary.
    // No new page, callback or tag is generated. Label lines remain fixed.
    function balance(pages,cfg=profile) {
      const words=[],ends=[],headers=[],spaces=[],targets=[];
      if (pages.length<2 || pages.length>24) throw Error('Select 2–24 consecutive speech pages');
      for (const s of pages) {
        const prefix=s.match(/^<LABEL[^>]*>.*?<\/LABEL>:?(?:\\n|(?=<|[^\\]))/)?.[0] || '';
        const rest=s.slice(prefix.length);
        const body=unpack(rest);
        if (tokens(s).some(t=>t.bad) || /<(?!NAME>|BIKE>|VAR=|EXTEND=)|\$[A-Z]=====/.test(rest) ||
            !body.trim() || /(?:^ | $| {2}|\n\n|[^\n\x20-\x7e])/.test(body))
          throw Error('Requires plain English body text. Keep formatted pages and intentional spacing separate.');
        if (prefix && !prefix.endsWith('\\n') && width(prefix,cfg)>0)
          throw Error('An inline name needs its own line before balancing');
        if (width(prefix,cfg)>cfg.cols) throw Error('Label does not fit');
        headers.push(prefix);
        spaces.push(cfg.rows-(prefix.endsWith('\\n')?1:0));
        targets.push(controls(rest).join(''));
        words.push(...body.split(/ |\n/).filter(Boolean));
        ends.push(words.length);
      }
      if (words.length>500) throw Error('Too many words for a single speech');
      const sizes=words.map(w=>width(w,cfg));
      const marks=words.map(w=>controls(w).join(''));
      if (sizes.some(n=>n>cfg.cols)) throw Error('A word is wider than the window');
      let frontier=new Map([[0,{cost:0,output:[]}]]);
      for (let p=0;p<pages.length;p++) {
        const next=new Map();
        for (const [start,path] of frontier) {
          let rows=1, used=0, tags='';
          const last=Math.min(words.length-(pages.length-1-p),ends[p]+32);
          for (let end=start+1;end<=last;end++) {
            const size=sizes[end-1];
            if (used && used+size+1>cfg.cols) { used=0; rows++; }
            used+=size+(used?1:0);
            if (rows>spaces[p]) break;
            tags+=marks[end-1];
            if (!targets[p].startsWith(tags)) break;
            if (tags!==targets[p] || end<ends[p]-32) continue;
            const shift=Math.abs(end-ends[p]);
            // Prefer small changes, with a bonus for sentence boundaries.
            const cost=path.cost+shift*10+(shift && !/[.!?]["']?$/.test(words[end-1])?4:0);
            if (next.has(end) && next.get(end).cost<=cost) continue;
            next.set(end,{cost,output:[...path.output,[start,end]]});
          }
        }
        frontier=next;
      }
      const best=frontier.get(words.length);
      if (!best) throw Error('No fit within 32 words of each original break. Shorten the speech or adjust the profile.');
      return best.output.map(([a,b],p)=>{
        const old=pages[p];
        if (a===(ends[p-1]||0) && b===ends[p] && !check(old,old,cfg).warnings.length) return old;
        const after=headers[p]+reflow(words.slice(a,b).join(' '),cfg);
        const test=check(old,after,cfg);
        if (test.errors.length || test.warnings.length) throw Error('Unable to fit while preserving controls');
        return after;
      });
    }

    function splitRecords(id,source,value) {
      const s=value(id);
      const marks=[...s.matchAll(/\\n\$([A-Z])=====(\d+)=====\\n/g)];
      if (!marks.length) throw Error('No supported record boundary');
      const changes=[[id,s.slice(0,marks[0].index)]];
      for (const [idx,m] of marks.entries()) {
        const dest=Number(m[2]);
        if (dest!==id+idx+1) throw Error('Nonconsecutive record');
        if (m[1]==='X' && !own(source,dest)) continue; // original blob is preserved
        if (!own(source,dest) || m[1]==='X' || value(dest)!==source[dest])
          throw Error('Protected or already translated destination #'+dest);
        const part=s.slice(m.index+m[0].length,marks[idx+1]?.index);
        changes.push([dest,part]);
      }
      for (const [key,after] of changes) {
        if (check(source[key],after).errors.length) throw Error('Record needs manual recovery at #'+key);
      }
      return changes;
    }

    function replace(s,find,to) {
      if (!find) return s;
      // Don't allow even a partial substitution inside a control or glyph.
      let out='',run='';
      for (const p of tokens(s)) {
        if (p.tag || p.raw.length>1) {
          out+=run.split(find).join(to)+p.raw;
          run='';
        } else run+=p.raw;
      }
      return out+run.split(find).join(to);
    }
    return {tokens, check, reflow, repair, replace, width, balance, splitRecords};
  }

  // Bilingual worksheets use one physical TSV row per ID, in bank notation.
  // Guard formula-like cells and escape quotes in standard spreadsheet syntax.
  const safe = s => /^[\s]*[=+@'\-]/.test(s) ? "'"+s : s;
  const unsafe = s => /^'\s*[=+@'\-]/.test(s) ? s.slice(1) : s;
  const header=['bank','id','context','source','before','translation'];
  function worksheet(data,ids,value,context) {
    const rows=[header];
    for (const i of new Set(ids)) rows.push([data.digest,String(i),context(i),
      data.source[i],value(i),value(i)]);
    return '\ufeff'+rows.map(row=>row.map(s=>'"'+safe(s).replaceAll('"','""')+'"').join('\t')).join('\r\n')+'\r\n';
  }
  function parseTSV(text) {
    const rows=[];
    for (const line of text.replace(/^\ufeff/,'').split(/\r?\n/)) {
      if (!line) continue;
      const row=[];
      let i=0;
      while (i<=line.length) {
        let j;
        if (line[i]==='"') {
          j=i+1;
          while (j<line.length) {
            if (line[j]==='"') {
              if (line[j+1]==='"') j+=2;
              else break;
            } else j++;
          }
          if (j>=line.length || j+1<line.length && line[j+1]!=='\t')
            throw Error('Malformed quoted field on row '+(rows.length+1));
          row.push(unsafe(line.slice(i+1,j).replaceAll('""','"')));
          i=j+2;
        } else {
          j=line.indexOf('\t',i);
          if (j<0) j=line.length;
          row.push(unsafe(line.slice(i,j)));
          i=j+1;
        }
      }
      rows.push(row);
    }
    if (rows.shift()?.join('|')!==header.join('|')) throw Error('Expected a Dialogue Lab worksheet');
    return rows.map(r=>{
      if (r.length!==6 || !/^\d+$/.test(r[1])) throw Error('Malformed worksheet row');
      return {base:r[0],id:Number(r[1]),source:r[3],before:r[4],after:r[5]};
    });
  }

  function workspace(data) {
    const edits=new Map(), undo=[], redo=[];
    const baseline = id => data.target[id] ?? data.source[id];
    const value = id => edits.get(id) ?? baseline(id);
    const ensure = (id,after) => {
      if (!Number.isInteger(id) || !own(data.source,id) || typeof after!=='string' || after.length>8192)
        throw Error('Invalid ID or text at #'+id);
    };
    function plan(pairs) {
      const seen=new Set(), result=[];
      for (const [id,after] of pairs) {
        ensure(id,after);
        if (seen.has(id)) throw Error('Duplicate #'+id);
        seen.add(id);
        const before=value(id);
        if (before!==after) result.push({id,before,after});
      }
      return result;
    }
    function apply(changes,key) {
      for (const c of changes) {
        if (c[key]===baseline(c.id)) edits.delete(c.id);
        else edits.set(c.id,c[key]);
      }
    }
    function commit(changes,label) {
      if (!changes.length) return;
      for (const c of changes) {
        ensure(c.id,c.after);
        if (c.before!==value(c.id)) throw Error('Stale preview for #'+c.id);
      }
      plan(changes.map(c=>[c.id,c.after]));
      apply(changes,'after');
      undo.push({changes,label});
      redo.length=0;
    }
    function travel(back=true) {
      const op=(back?undo:redo).pop();
      if (!op) return;
      apply(op.changes,back?'before':'after');
      (back?redo:undo).push(op);
      return op;
    }
    function patch() {
      const changes=Array.from(edits,([id,after])=>({id,before:baseline(id),after}));
      return {format:'dialoguelab/1',base:data.digest,changes};
    }
    function read(text) {
      const json=text.trimStart().startsWith('{');
      const obj=json ? JSON.parse(text) : null;
      if (json && (obj.format!=='dialoguelab/1' || obj.base!==data.digest || !Array.isArray(obj.changes)))
        throw Error('Wrong bank revision or patch format');
      const rows=json?obj.changes:parseTSV(text);
      const pairs=[],seen=new Set();
      for (const c of rows) {
        const {id,before,after}=c;
        ensure(id,after);
        if (seen.has(id)) throw Error('Duplicate #'+id);
        seen.add(id);
        if (json ? before!==baseline(id) : c.base!==data.digest || c.source!==data.source[id])
          throw Error('Bank revision or source conflict at #'+id);
        if (after===before || value(id)===after) continue;
        if (value(id)!==before && (json || value(id)!==baseline(id)))
          throw Error('Local edit conflicts at #'+id+' · import canceled');
        pairs.push([id,after]);
      }
      return plan(pairs);
    }
    return {edits,undo,redo,baseline,value,plan,commit,travel,patch,read};
  }
  return {engine,workspace,worksheet,parseTSV,pack,unpack,controls,profile,plain,clean,title,isTail,options,answerReview};
})();
if (typeof module==='object') module.exports=Lab;
