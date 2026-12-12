'use strict';
const F = Finder;
const $ = id => document.getElementById(id);
const esc = x => String(x ?? '').replaceAll('&','&amp;').replaceAll('<','&lt;')
  .replaceAll('>','&gt;').replaceAll('"','&quot;').replaceAll("'",'&#39;');
const num = F.number;
const badge = (text,color='muted') => '<span class="badge '+color+'">'+esc(text)+'</span>';
const btn = (action,label,cls='',value='') =>
  '<button data-act="'+action+'" data-val="'+esc(value)+'" class="'+cls+'">'+esc(label)+'</button>';
const link = (action,label,value) => btn(action,label,'link',value);
const info = text => '<div class="info">'+esc(text)+'</div>';
const pretty = o => '<pre>'+esc(JSON.stringify(o,null,2))+'</pre>';
const fields = rows => '<dl>'+rows.filter(([,v]) => v !== null && v !== '' && v !== undefined)
  .map(([k,v]) => '<dt>'+esc(k)+'</dt><dd>'+esc(v)+'</dd>').join('')+'</dl>';
const code = text => '<pre>'+esc(text)+'</pre>'+btn('copy','Copy command','mini',text);
const details = (title,html) => '<details><summary>'+esc(title)+'</summary>'+html+'</details>';
const dataRow = rows => '<div class="data">'+rows.map(([k,v,n,color]) =>
  '<div><span>'+esc(k)+'</span><strong class="'+(color || '')+'">'+esc(v)+'</strong><span>'+
    esc(n)+'</span></div>').join('')+'</div>';
let db, focus, recipe, page='lab', tab='reproduce', plan, frame=0, timer, matches=[], visible=70;
let routeOrder='trust', routeFilter='', routeKind='', routeLimit=40;
const pinned = new Set();
const filters = {policy:'paired', objective:'polls', budget:0, play:false,timed:false,clean:false};
const show = (title,html) => {
  $('modalTitle').textContent=title;
  $('content').innerHTML=html;
  $('modal').showModal();
  $('modal').scrollTop=0;
};
const toast = msg => {
  $('toast').textContent=msg;
  clearTimeout(timer);
  timer=setTimeout(() => $('toast').textContent='',3000);
};
async function copy(text) {
  try { await navigator.clipboard.writeText(text); toast('Copied'); }
  catch {show('Copy this text','<textarea rows="7" readonly>'+esc(text)+'</textarea>');
    $('content').querySelector('textarea').select();}
}
function download(name,text) {
  const el=document.createElement('a');
  el.href=URL.createObjectURL(new Blob([text],{type:'application/json'}));
  el.download=name;
  el.click();
  setTimeout(()=>URL.revokeObjectURL(el.href),3000);
}
function go(f, r, next='lab', historyMode='push') {
  const changed = f !== focus;
  if (changed) { routeOrder='trust'; routeFilter=''; routeKind=''; routeLimit=40; tab='reproduce'; }
  page=next;
  focus=f;
  recipe=r || db.routes(f)[0];
  frame=recipe ? F.frameAt(recipe,recipe.run?.first.get(f.i)) ?? Math.max(0,(recipe.frames || 1)-1) : 0;
  $('lab').classList.toggle('current',page==='lab');
  $('suite').classList.toggle('current',page==='suite');
  document.title=(page==='lab' ? f.name : 'Test suite')+' · Replayfinder';
  if (historyMode) {
    const h = new URLSearchParams({fn:f.addr});
    if (recipe) h.set('run',recipe.id);
    if (page==='suite') h.set('suite','1');
    if (pinned.size && pinned.size <= 180) h.set('pins',[...pinned].map(x=>x.addr).join(','));
    const hash='#'+h;
    if (location.hash!==hash) {
      if (historyMode==='replace') history.replaceState(null,'',hash);
      else history.pushState(null,'',hash);
    }
  }
  render();
  list();
  if (innerWidth <= 740 && historyMode) $('view').scrollIntoView({block:'start'});
  else window.scrollTo(0,0);
}
function restore(initial=false) {
  const h = new URLSearchParams(location.hash.slice(1));
  if (initial && h.has('pins')) for (const a of h.get('pins').split(',')) {
    const f=db.address(a);
    if (f) pinned.add(f);
  }
  const f=db.address(h.get('fn') || '') || db.names.get('skeleton_updatedefeat') || db.funcs[0];
  const r=db.ids.get(h.get('run'));
  go(f,r && f.hits.includes(r.i) ? r : null,h.has('suite')?'suite':'lab',false);
}
function matchScope(f) {
  const v=$('scope').value;
  if ($('category').value && f.category!==$('category').value) return false;
  if (!v) return true;
  if (v==='timed') return !!f.timed;
  if (v==='missing') return !f.hits.length;
  if (v==='raw') return f.kind==='none' && f.hits.length;
  if (v==='hardware') return f.lead?.class==='needs a peer or hardware';
  if (v==='shim') return f.shim != null;
  return f.kind===v;
}
function search() {
  const q=$('q').value.trim(), many=db.resolve(q);
  const featured=['Skeleton_UpdateDefeat','BatFlockBat_Wander','CoffinBike_StartFromScript',
    'WirelessController_SetLocalInput','BatFlockBat_Destroy','LightFixture_NullCallback',
    'Wireless_StartChildSearch','Player_GetForceDirection','ClockEvents_Update'];
  let elements;
  if (!q && !$('scope').value && !$('category').value) {
    elements=[...new Set([...featured.map(n=>db.names.get(n.toLowerCase())).filter(Boolean),...db.funcs])];
  } else elements = many.targets.length && (many.targets.length>1 || many.unknown.length || q.includes(':') || q.startsWith('include/') || q.endsWith('*'))
    ? many.targets : db.search(q);
  matches=elements.filter(matchScope);
  const multi=q && many.targets.length && /[\s,;|&]/.test(q);
  $('suggest').innerHTML=multi ? '<div class="small">Recognized '+num(many.targets.length)+' targets'+
    (many.unknown.length?' · ignored '+esc(many.unknown.slice(0,5).join(' ')):'')+'</div>'+
    btn('all','Plan these matches →','primary mini space'):'';
  visible=70;
  list();
  $('matches').scrollTop=0;
}
function list() {
  $('results').innerHTML='<span>'+num(matches.length)+' symbols</span>'+
    (matches.length ? btn('all','+ Add results','mini') : btn('clear','Clear filters','mini'));
  $('matches').innerHTML=matches.slice(0,visible).map(f =>
    '<button class="hit '+(f===focus?'active':'')+'" data-act="open" data-val="'+f.i+'"><b>'+esc(f.name)+'</b>'+
    '<small><span class="dot '+f.kind+'"></span><span class="mono">'+f.addr+'</span>'+
    esc(f.kind==='none' ? f.hits.length?'Entry only':'Unentered' :
      f.kind==='play'?'Play':f.kind===F.PEER?'Peer':'Staged')+
    (f.timed ? '<span class="gold">◷ '+f.timed+'</span>':'')+
    (pinned.has(f)?'<span class="mint">✓</span>':'')+'</small></button>').join('')+
    (matches.length>visible?btn('more','More matches ↓','ghost'):'')+
    (matches.length?'':'<p class="muted">No matches. Try a shorter name, a RAM global or a ROM address.</p>');
}
function intro(f) {
  const n = f.file ? db.files.get(f.file).length : 0;
  return '<div class="between"><span class="eyebrow">'+esc(f.category)+' &nbsp; / &nbsp; '+esc(f.unit)+'</span>'+
    '<div class="chips">'+(n>1?btn('file','+ File · '+n,'mini'):'')+
    btn('pin',pinned.has(f)?'✓ In suite':'+ Add to suite',pinned.has(f)?'on':'primary')+'</div></div>'+
    '<h1 class="space">'+esc(f.name)+'</h1><div class="row space"><span class="mono gold">'+f.addr+'</span>'+
    (f.file?link('copy',f.file+(f.line?':'+f.line:''),f.file+(f.line?':'+f.line:'')):'No C unit')+
    '<span class="small">'+num(f.hits.length)+' entries · '+num(f.timed || 0)+' timed</span></div>';
}
function render() {
  $('nPins').textContent=num(pinned.size);
  if (page==='suite') return renderPlan();
  const f=focus,r=recipe;
  $('view').innerHTML=intro(f)+(r?hero(f,r):unentered(f))+
    '<div class="grid"><section class="card"><div class="tabs" id="tabs"></div><div id="detail"></div></section>'+
      (r?routeBox():sourceBox(f))+'</div>';
  renderDetail();
  if (r) {routeList(); draw();}
}
function hero(f,r) {
  const e=db.evidence(f,r), t=e.first;
  const title=r.movie?.outcome?.name || r.label || r.id.split('/').slice(1).join('/').replaceAll('-',' ');
  const warning=e.withheld?'The review withholds credit for this function.':
    e.flagged?'Stub test flagged a stall or desync. Inspect the effect before relying on this run.':
    e.grade==='linked'?'Linked credit only. A scripted peer is required.':
    e.grade==='raw'?'This original body ran on the port. The run’s outcome alone does not establish agreement for this function.':
    e.grade==='failed'?'The port did not complete. This is an observed entry before failure.':'';
  return '<section class="hero"><div class="between"><div class="chips">'+badge(F.grades[e.grade],e.grade)+
    badge(F.labels[r.kind],r.kind)+(r.bank?badge('Bank '+r.bank.checkpoint):'')+'</div>'+
    link('runs','Choose run ↓')+'</div><h2>'+esc(title)+'</h2>'+
    '<div class="small mono wrap space">'+esc(r.id)+(r.bank?' &nbsp;·&nbsp; '+esc(r.bank.label):'')+'</div>'+
    dataRow([['First port tick', t==null?'Unknown':num(t), t==null?'No first-tick sample':'Zero-based input poll','gold'],
      ['Poll frame',num(e.frame),e.frame==null?'No inferred mapping':'Tick boundary, not hook frame'],
      [e.close==null?'Run interval end':'Agreement through',num(e.close ?? r.end),
       e.close==null?'No function cutoff':e.grade==='ledger'?'Ledger close':'Paired interval close','mint']])+
    (e.reviewedClose!=null && e.reviewedClose<r.end ?
      info('Staged review closes at tick '+num(e.reviewedClose)+'. Only the port has entry ticks. ROM coverage spans the full run through tick '+num(r.end)+'.'):'')+
    (warning?info(warning):'')+
    (r.movie?'<div class="chart"><canvas id="chart" aria-label="Pad activity across video frames"></canvas>'+
      '<input type="range" aria-label="Scrub video frame" id="scrub" min="0" max="'+(r.frames-1)+'" value="'+frame+'">'+
      '<div class="between"><div id="readout" class="mono"></div><div class="chips">'+btn('prev','‹ Run','mini')+
        (e.frame!=null?btn('jump','First entry','mini on',e.frame):'')+
        btn('next','Run ›','mini')+btn('jump','End','mini',r.frames-1)+'</div></div></div>':
      '<div class="muted">Scripted testbench · No recorded frame stream</div>')+'</section>';
}
function draw() {
  const canvas=$('chart'), r=recipe;
  if (!canvas || !r?.movie) return;
  const w=canvas.clientWidth,h=canvas.clientHeight,dpr=window.devicePixelRatio || 1;
  canvas.width=w*dpr; canvas.height=h*dpr;
  const c=canvas.getContext('2d');
  c.scale(dpr,dpr); c.font='11px ui-monospace,monospace';
  const x=f=>56+(w-60)*f/Math.max(1,r.frames-1);
  function rect(left,top,width,height,color) {
    c.fillStyle=color; c.fillRect(left,top,width,height);
  }
  function text(label,left,y,color='#a0aec3') {
    c.fillStyle=color; c.fillText(label,left,y);
  }
  const lanes=[['A / B',3,'#69dfc6'],['Move',240,'#88b7ff'],['L / R',768,'#c5afff'],['Menu',12,'#ffb58f']];
  for (let i=0;i<=8;i++) rect(x((r.frames-1)*i/8),20,1,74,'#243142');
  for (const [j,[label,mask,color]] of lanes.entries()) {
    const y=22+18*j;
    text(label,0,y+10,color);
    rect(56,y,w-60,12,'#192433');
    r.movie.keyRuns.forEach(([keys,len],i)=>{
      if (keys&mask) rect(x(r.offsets[i]),y,Math.max(1,x(len)-56),12,color);
    });
  }
  const e=db.evidence(focus,r);
  if (e.frame!=null) {
    const xx=x(e.frame);
    rect(xx-1,15,2,84,'#ffcb6b');
    text('ENTRY '+e.first,Math.max(0,Math.min(w-92,xx-36)),12,'#ffcb6b');
  }
  const xx=x(frame);
  if (frame!==e.frame) rect(xx-1,17,2,82,'#f4f6ff');
  text('0',56,h-1);text(num(r.frames-1)+' f',w-7-c.measureText(num(r.frames-1)+' f').width,h-1);
  const idx=F.atFrame(r,frame), [mask,len]=r.movie.keyRuns[idx];
  const skip=r.movie.skipPollFrames;
  const poll=skip ? skip.includes(frame)?'no poll':'tick '+num(frame-skip.filter(f=>f<frame).length):'no poll map';
  $('scrub').value=frame;
  $('readout').innerHTML='Frame '+num(frame)+' · '+poll+' · <span class="gold">'+
    esc(F.buttons(mask))+'</span> <span class="small">× '+num(len)+' f</span>';
}
function jump(value) {
  if (!recipe?.movie) return;
  frame=Math.min(recipe.frames-1,Math.max(0,Math.round(value)));
  draw();
}
function routeBox() {
  return '<section class="card runs" id="runBox"><div class="between"><h2>Scenarios</h2><span id="runCount" class="small"></span></div>'+
    '<input type="search" id="rfilter" placeholder="Recipe, bank, outcome…" aria-label="Search scenarios" value="'+esc(routeFilter)+'">'+
    '<div class="row"><select id="kind" aria-label="Scenario type">'+
    Object.entries({'':'All kinds',play:'Ordinary','staged-on-both':'Staged',[F.PEER]:'Peer','port-only':'Port only',timed:'Timed'}).map(([v,label])=>
      '<option value="'+v+'" '+(v===routeKind?'selected':'')+'>'+label+'</option>').join('')+'</select>'+
    '<select id="sort" aria-label="Sort scenarios">'+Object.entries({trust:'Best evidence',length:'Shortest run',first:'Earliest entry'})
      .map(([v,label])=>'<option value="'+v+'" '+(v===routeOrder?'selected':'')+'>'+label+'</option>').join('')+
    '</select></div><div id="routeList"></div></section>';
}
function routeList() {
  const rows=db.routes(focus,routeOrder).filter(r=>{
    const test=!routeKind || (routeKind==='timed'?!!r.run:r.kind===routeKind);
    return test && [r.id,r.credit,r.title,r.bank?.label,r.bank?.checkpoint].join(' ').toLowerCase().includes(routeFilter.toLowerCase());
  });
  $('runCount').textContent=rows.length+' of '+focus.hits.length;
  $('routeList').innerHTML=rows.slice(0,routeLimit).map(r=>{
    const e=db.evidence(focus,r);
    return '<button class="route '+(r===recipe?'active':'')+'" data-act="run" data-val="'+r.i+'"><b>'+
      esc(r.id)+'</b><small><span class="'+r.kind+'">'+esc(F.labels[r.kind])+'</span> · '+
      esc(e.withheld?'Withheld':F.grades[e.grade])+'</small><small>'+
      (e.first!=null?'<span class="gold">First '+num(e.first)+'</span> · ':'')+
      (e.close!=null && e.close!==r.end?'Close '+num(e.close)+' · ':'')+(r.end!=null?'End '+num(r.end):'End unknown')+'</small></button>';
  }).join('')+(rows.length>routeLimit?btn('moreRuns','More scenarios ↓','mini'):'')+
    (!rows.length?'<p class="muted">No matching runs.</p>':'');
}
function sourceBox(f) {
  return '<section class="card"><h2>Source neighborhood</h2>'+source(f)+'</section>';
}
function source(f) {
  const neighbors=f.file?db.files.get(f.file):[];
  const group=(title,arr)=>arr.length?'<h3 class="pad">'+title+' · '+arr.length+'</h3><div class="stack space">'+
    arr.map(g=>'<div class="between">'+link('open',g.name,g.i)+btn('add',pinned.has(g)?'✓':'+','mini',g.i)+'</div>').join('')+'</div>':'';
  return '<p class="small">Text references in C definitions. They can include callbacks. Macros and indirect calls can hide references.</p>'+
    fields([['Unit',f.file],['Definition',f.macro?'Macro invocation':null],['Size',f.size?num(f.size)+' bytes':null],['Aliases',f.aliases?.join(', ')],
      ['Blocks',f.blocks?f.blocks.join(' / ')+' across all measurements':null]])+
    (f.refs?'<h3>RAM mentions</h3><div class="chips space">'+f.refs.map(n=>btn('lookup',n,'mini',n)).join('')+'</div>':'')+
    group('Same file',neighbors.filter(g=>g!==f))+group('References',(f.links||[]).map(i=>db.funcs[i]))+
    group('Referenced by',f.back.map(i=>db.funcs[i]));
}
function unentered(f) {
  const l=f.lead,s=db.shims[f.shim];
  const caller=db.address(l?.nearest_reached_caller?.split(' ')[0] || '');
  const rid=l?.creator_witness?.split('@')[0] || l?.closest_recipe;
  const lead=db.ids.get(rid);
  return '<section class="hero">'+badge('No original entry','rose')+' '+badge(l?.class || 'No frontier row','gold')+
    '<h2>No recorded scenario enters this body</h2>'+
    (s?info('Replacement '+s.name+' in '+s.file+' ran in '+s.hits.length+' scenarios. These hits are excluded.'):'')+
    '<p class="muted">Static frontier leads can suggest an experiment. A pointer or door route does not establish reachability.</p>'+
    fields([['Original body',l?.original_body],['Nearest caller',l?.nearest_reached_caller],['Path',l?.evidence_path],
      ['Creator',l?.creator],['Target scenes',l?.target_scenes],['Door route',l?.door_route],['Stage',l?.existing_stage_recipe],
      ['Creator witness',l?.creator_witness],['Closest run',l?.closest_recipe]])+
    (caller?btn('open','Inspect '+caller.name,'mini',caller.i):'')+
    (lead?details('Starting experiment only · '+rid,code(F.command([lead]))):'')+'</section>';
}
function renderDetail() {
  const r=recipe,f=focus;
  const items=r?{reproduce:'Reproduce',proof:'Evidence',contrast:'Compare',record:'Recorder',source:'C & RAM'}:
    {frontier:'Frontier details'};
  if (!items[tab]) tab=Object.keys(items)[0];
  $('tabs').innerHTML=Object.entries(items).map(([id,name])=>btn('tab',name,id===tab?'current':'',id)).join('');
  let html;
  if (!r) html=f.lead?pretty(f.lead):'<p>No frontier record.</p>';
  else if (tab==='source') html=source(f);
  else if (tab==='record') html=recordPanel(f,r);
  else if (tab==='contrast') html=contrast(f,r);
  else if (tab==='proof') html=proof(f,r);
  else {
    const m=r.movie, bank=r.bank;
    const e=db.evidence(f,r);
    const prefix=e.first>=1 && F.canClip(r) && e.frame!=null;
    html='<h2>Replay the full scenario</h2><p class="small">From the repository root with portcov prerequisites. Writes a diagnostic subset and digest under build/portcov. May build tools and run both engines.</p>'+
      code(F.command([r]))+' '+btn('attach','Load timing digest…','mini')+' '+btn('guide','Setup guide','ghost mini')+
      (prefix?details('Stop at first tick · diagnostic only',
        '<p>Truncation can remove the outcome. Recheck the full interval before drawing conclusions.</p>'+code(F.command([r],e.first))):'')+
      '<hr><h3>Starting conditions</h3>'+
      fields([['Source',r.path],['Pilot segment',r.pilot],['Input preset',r.fixture],
        ['Battery',!m?null:m.save?.erased?'Erased EEPROM':bank?'Bank '+bank.checkpoint+' · '+bank.label:'Implicit'],
        ['Bank origin',bank?'Scene '+bank.scene+' · story '+bank.story+' · entrance '+bank.entrance:null],
        ['Header edit',m?.save?.solarBaseline],['Derivation',m?.save?.derivation],
        ['RTC',m?(m.time ?? '2025-11-13T12:00:00Z')+' · '+(m.clock||'fixed'):null],
        ['Solar',m?(m.initialSolar ?? 232)+' initial · '+(m.solar?.length||0)+' changes':null],
        ['Hardware',m?[m.cablePeer?'Scripted peer '+m.cablePeer:'',m.rtcFault?'RTC fault':'',
          m.solarIrqs?'Solar IRQ schedule':'',m.vblanks?'VBlank schedule':''].filter(Boolean).join(' · '):null],
        ['Controller',m?num(r.frames)+' video frames · '+num(m.keyRuns.length)+' runs':null],
        ['Procedures',m?.commands?.length?m.commands.length+' staged calls':null],
        ['Bank SHA-256',m?.save?.sha256],['Recipe SHA-256',r.sha]])+
      (r.setup?pretty(r.setup):'')+(m?.commands?details('Staged command sequence',pretty(m.commands)):'')+
      (m?.solar?.length?details('Sensor changes',pretty(m.solar)):'')+
      '<div class="chips">'+(r.archive?btn('recipe','↓ Original recipe','primary'):'')+
      btn('tab','Recorder input →','', 'record')+'</div>'+
      (r.archive?'<p class="small">Exact archived JSON. Use the existing recipe ID for ledger work. A renamed copy has no inherited credit.</p>':'');
  }
  $('detail').innerHTML=html;
}
function proof(f,r) {
  const e=db.evidence(f,r),m=r.movie;
  const graded=e.grade==='ledger'?'The ledger names this run for this function. It prefers ordinary play, then the shortest credited close.':
    e.grade==='paired'?'The port entered the original body by the reviewed close. ROM coverage records an entry somewhere in the full run. This pairing comes from the digest.':
    e.grade==='linked'?'The peer review lists this function. Linked evidence is outside one-console totals.':
    'The report lists this port entry. A credited run can contain many uncredited functions.';
  const claims=m?Object.fromEntries(Object.entries(m).filter(([k])=>['expectedOutcome','stageWitness','outcome'].includes(k)||k.endsWith('V1'))):r.observer;
  const obs=claims?JSON.stringify(claims,null,2):'';
  const sequence=r.run?[...r.run.first].filter(([i,t])=>Math.abs(t-e.first)<=10)
      .sort(F.by(([i,t])=>t,([i])=>i)):[];
  return '<h2>'+esc(F.grades[e.grade])+'</h2><p>'+esc(graded)+'</p>'+
    fields([['Port',r.status+' · '+num(r.traces)+' trace IDs including shims'],['ROM',r.rom],
      ['Run credit',r.credit],['Judgment',r.judgment],['Withheld',e.withheld?'Yes':null],
      ['Stall flag',e.flagged?'Stub showed by stall or desync':null],['Run end',r.end],
      ['Function close',e.close],['First port tick',e.first??'Unknown'],['Trace ID','0x'+f.trace.toString(16).toUpperCase()],
      ['Digest pair',e.both===null?'Not sampled':e.both?'Port by close, ROM during the full run':'No passing pair'],
      ['Blocks',f.blocks?f.blocks.join(' / ')+' · all runs combined':null]])+
    (obs?'<h3>Outcome checks</h3><pre>'+esc(obs.length>7000?obs.slice(0,3300)+'\n… excerpt …\n'+obs.slice(-3300):obs)+'</pre>':'')+
    (sequence.length?'<h3 class="pad">First entries within 10 ticks</h3><p class="small">Shared timing does not establish call order.</p><div class="stack">'+
      sequence.map(([i,t])=>'<div class="row"><span class="mono">'+num(t)+'</span>'+link('same',db.funcs[i].name,i)+'</div>').join('')+'</div>':'')+
    '<hr>'+btn('inspect','Browse all '+num(r.entered.length)+' entries')+
    (r.run?details('Baseline digest SHA-256','<code>'+esc(r.digestHash)+'</code>'):'');
}
function recordPanel(f,r) {
  const rec=F.recorder(r);
  if (rec.blocked) return info(rec.blocked)+'<p>Use the full portcov command on the Reproduce tab.</p>';
  return '<h2>Flight recorder</h2>'+info(rec.warnings.join(' '))+
    '<p>Run the full scenario first to generate the pinned battery. Prepare the instrumented port and types per tools/recorder/README.md. Put the download in <code>build/replayfinder/</code>.</p>'+
    btn('movie','↓ Recorder movie','primary')+
    fields([['File',rec.filename],['Battery',rec.save],['Frame masks',num(r.frames)]])+
    code([rec.command,rec.verify,rec.serve].join('\n'))+
    (f.refs?'<hr><h3>Watch a RAM reference</h3><p class="small">These names occur in the C body. Confirm the relevant field in the recording.</p>'+
      f.refs.map(n=>details(n+' · '+db.ram[n],code(F.python+' -m tools.recorder history '+rec.name+' '+n+' --changes'))).join(''):'');
}
function contrast(f,r) {
  const pairs=db.controls(f,r);
  return '<h2>Same start, different input</h2><p>Find ordinary runs with the same battery digest, initial clock and sensor input where this function wasn’t observed. Longest common pad prefix first.</p>'+
    info('Absence is limited to that interval. IRQ schedules, lag and run length can differ. A split suggests a test, not a cause.')+
    (pairs.length?pairs.slice(0,10).map(c=>'<hr><h3 class="wrap">'+esc(c.id)+'</h3>'+
      fields([['First split','Frame '+num(c.frame)],['This run',F.buttons(c.positive)+' · '+num(r.frames)+' frames'],
        ['Comparison',F.buttons(c.negative)+' · '+num(c.duration)+' frames']])+
      btn('jump','Show split','mini',c.frame)+' '+btn('copy','Copy paired command','mini',c.command)).join(''):
      '<p class="muted">No comparable reviewed pair for this scenario.</p>');
}
function renderPlan() {
  const targets=[...pinned];
  const p=plan=db.plan(targets,filters);
  const select=(id,values)=>'<select id="'+id+'" aria-label="'+id+'">'+values.map(([v,n])=>
    '<option value="'+v+'" '+(filters[id]===v?'selected':'')+'>'+n+'</option>').join('')+'</select>';
  const check=(id,label)=>'<label><input id="'+id+'" type="checkbox" '+(filters[id]?'checked':'')+'>'+label+'</label>';
  const tags=targets.slice(0,100).map(f=>btn('unpin',f.name+' ×','mini',f.i)).join('')+
    (targets.length>100?'<span class="small">+ '+num(targets.length-100)+' more in export</span>':'');
  $('view').innerHTML='<div class="between"><h1>Build a test suite</h1>'+btn('lab','← Symbol lab','mini')+'</div>'+
    '<p class="muted">Paste symbols, addresses, C paths, header paths or a unified diff for this snapshot. Use a trailing * for a family.</p>'+
    '<section class="card"><textarea rows="3" placeholder="Skeleton_UpdateDefeat, Player_AddExperience&#10;src/effects/bat_flock.c" id="batch" aria-label="Suite targets" spellcheck="false"></textarea>'+
    '<div class="between space"><div class="chips">'+btn('batch','Add targets','primary')+
    btn('example','Try a mixed file suite','mini')+btn('duo','Try a first-tick pair','mini')+'</div>'+btn('reset','Clear suite','ghost mini')+'</div>'+
    '<div id="unknown"></div><div class="chips pad">'+tags+'</div><hr>'+
    '<div class="row">'+select('policy',[['ledger','Ledger only'],['paired','Ledger + paired'],['linked','Include linked reviews'],['entry','Any completed port entry']])+
    select('objective',[['polls','Minimize polls'],['runs','Minimize runs']])+
    '<label class="row">Poll budget <input id="budget" style="width:108px" type="number" min="0" placeholder="No limit" value="'+(filters.budget||'')+'"></label>'+
    btn('guide','How it works','link')+'</div><div class="row pad">'+check('play','Ordinary only')+
    check('timed','Measured first ticks')+check('clean','Exclude stall flags')+'</div></section>'+
    (targets.length?'<section class="hero">'+dataRow([['Covered',num(p.covered)+' / '+num(targets.length),'Within policy','mint'],
      ['Scenarios',num(p.suite.length),p.method==='minimum'?'Exact cover cost':'Greedy estimate'],
      ['Polls',num(p.polls),p.polls==null?'Includes unknown lengths':'Full intervals','gold']])+
      '<div class="small">'+(p.options.objective==='polls'?'Separate cheapest runs would use '+num(p.individual)+' polls for eligible targets. ':'')+
      'Unknown durations require “Minimize runs” without a budget. '+num(p.common.length)+' single runs meet all targets before budget.</div>'+
      (p.common.length?details('All targets together',p.common.slice(0,30).map(id=>'<p>'+link('joint',id,id)+' · '+num(F.price(db.ids.get(id)))+' polls</p>').join('')):'')+
      '<div class="chips pad">'+(p.command?btn('copy','Copy suite command','primary',p.command):'')+
      btn('manifest','↓ Suite JSON')+btn('shared','Explore shared runs…')+(p.suite.length?btn('compare','Check a new digest…'):'')+'</div></section>'+
      '<div id="comparison"></div>'+
      (p.gaps.length?'<section class="card pad"><h2>Gaps · '+num(p.gaps.length)+'</h2><div class="stack pad">'+p.gaps.slice(0,150).map(g=>
        '<div class="between">'+link('open',g.name,db.address(g.address).i)+'<span class="small">'+esc(g.reason)+'</span></div>').join('')+'</div>'+
        (p.gaps.length>150?'<small>First 150 shown. All gaps in JSON.</small>':'')+'</section>':'')+
      p.suite.map((s,i)=>'<section class="card pad"><div class="between"><h2>'+esc(s.id)+'</h2>'+
        btn('copy','Copy run','mini',F.command([db.ids.get(s.id)]))+'</div><div class="chips space">'+badge(F.labels[s.kind],s.kind)+
        badge(num(s.polls)+' polls')+badge(s.targets.length+' new · '+s.totalHits+' eligible')+'</div>'+
        '<div class="stack space">'+s.targets.slice(0,100).map(t=>
          '<div class="between">'+link('step',t.name,i+','+t.address)+
          '<div class="chips">'+(t.first!=null?'<span class="mono gold">t '+num(t.first)+'</span>':'')+
          badge(F.grades[t.grade],t.grade)+'</div></div>').join('')+'</div>'+
        (s.targets.length>100?'<small>First 100 shown. Full mapping in JSON.</small>':'')+'</section>').join(''):'');
}
function addBatch(text) {
  const {targets,unknown,expanded}=db.resolve(text);
  for (const f of targets) pinned.add(f);
  go(focus,recipe,'suite','replace');
  if (unknown.length) {
    $('unknown').innerHTML=info('Unresolved · '+unknown.join(' '));
    $('batch').value=unknown.join('\n');
  }
  if (expanded?.length) $('unknown').innerHTML+=info('Expanded whole files or header consumers · '+expanded.join(', '));
}
function compare() {
  const input=document.createElement('input');
  input.type='file'; input.accept='.json';
  input.onchange=async()=>{
    try {
      const rows=db.compare(plan,JSON.parse(await input.files[0].text()));
      $('comparison').innerHTML='<section class="card pad"><h2>Run comparison</h2><p class="small">Measured entries only. No new ledger credit is assigned. Δ is the shift in first port tick.</p>'+
        rows.map(r=>'<hr><h3>'+esc(r.id)+'</h3>'+
        (r.error?info(r.error):'<p>'+badge(r.end!==r.expectedEnd?'Interval changed':r.match?'Projection matched':'No strict match',r.match && r.end===r.expectedEnd?'mint':'rose')+
        ' · End '+esc(num(r.end))+' · Expected '+esc(num(r.expectedEnd))+'</p><div class="stack">'+
        r.checks.map(t=>'<div class="between">'+esc(t.name)+badge(t.status+' · '+num(t.first)+' · Δ '+num(t.delta),t.status==='both'?'mint':'rose')+'</div>').join('')+'</div>')).join('')+'</section>';
      $('comparison').scrollIntoView({block:'center'});
    } catch(e) {show('Cannot compare digest',info(e.message));}
  };
  input.click();
}
function guide() {
  show('Replayfinder field guide',`
    <h3>From a code change to a run</h3>
    <p>Press <kbd>/</kbd> to search. Enter opens the first result. Paste multiple symbols or paths and press Enter to plan. RAM names find textual references. Use the + button to collect targets. Open a run’s Evidence tab to follow nearby first entries.</p>
    <p>For a sequence, add targets in order. In Test suite open Explore shared runs, choose the evidence threshold and select Strict first-tick order. Exclude other symbols to isolate a path. These are first entries anywhere in the interval, not a call stack.</p>
    <p>Use src/path.c:line to select a function. A unified diff uses the new line numbers, so build the snapshot from the changed tree. Unmapped edits and deletion-only blocks expand to the whole unit. Header paths expand to transitive literal include users. This is an estimate of which code changed, not proof that any particular line ran.</p>
    <h3>Read the clocks separately</h3>
    <p>First tick is the first port hook poll recorded by portcov. The agreement close is how far the reviewed interval extends. Both are zero-based. A recorded skip list maps polls to video frames. Tick key runs alone cannot supply that mapping. The chart shows recorded video masks, including unpolled frames. A hook marked t can run after the preceding poll and before poll t. Tick zero includes startup. The vertical marker is the poll boundary.</p>
    <p>For missing timing, run the full scenario and use Load timing digest. This checks the entire set of original entries and interval metadata against this catalog before adding first ticks in memory. Use only digests from this checkout. A digest does not authenticate the recipe or executable.</p>
    <h3>How strong is a hit?</h3>
    <p>Ledger witnesses prefer ordinary play, then the shortest passing close. Paired entries require a matching portcov-v3 interval, the same reviewed outcome and controls, and no listed exclusion. The port must enter the original by the reviewed close. ROM coverage spans the entire run and gives no first tick. A staged outcome can close early. Only reviewed names get linked status. Raw entries can include boot, setup or a later failure.</p>
    <h3>Plan and check</h3>
    <p>Default suites cover ledger and paired hits. At most 16 eligible targets without a budget use exact minimum cost. Larger or budgeted searches add the most new targets per unit cost and prune redundant runs. A different selection may fit more targets in the budget. A run costs end tick + 1 polls or one launch. Slots, retries, build time and controls are not included.</p>
    <p>Copy a suite command, then load its digest with Check a new digest. Compare entries and timing before reviewing outcome controls. This comparison leaves the baseline unchanged. The digest lacks an input hash, so verify the recipe separately.</p>
    <h3>Local prerequisites</h3>
    <p>The page runs offline. Commands are for a prepared repository with Node, Python environment, matching ELF, own ROM, harness tools and translation bank. See tools/portcov/README.md. Running a command may rebuild or replay. The subset goes to build/portcov/partial and the JSON to build/portcov/replayfinder-digest.json. Move earlier results before reuse.</p>
    <p>Bank batteries are built from checkpoints. Edited headers and scripted procedures count as staged. A scripted peer differs from testing on hardware. Flight recorder movies reproduce controller masks, not hardware schedules.</p>
    <p class="small">${num(db.timed.length)} digest runs · ${num(db.funcs.filter(f=>f.timed).length)} original symbols with measured ticks · ${num(db.shims.length)} replacement IDs excluded.</p>`);
}
function action(a,v) {
  const f=db.funcs[+v];
  switch(a) {
    case 'dismiss': $('modal').close(); break;
    case 'guide': guide(); break;
    case 'lab': go(focus,recipe); break;
    case 'suite': go(focus,recipe,'suite'); break;
    case 'open': go(f); break;
    case 'same': go(f,recipe); break;
    case 'run': go(focus,db.recipes[+v]); break;
    case 'joint': $('modal').close();go([...pinned][0],db.ids.get(v)); break;
    case 'step': {
      const [index,addr]=v.split(',');
      go(db.address(addr),db.ids.get(plan.suite[+index].id));
      break;
    }
    case 'more': visible+=100;list();break;
    case 'moreRuns': routeLimit+=100;routeList();break;
    case 'lookup': case 'clear':
      $('q').value=a==='lookup'?v:'';
      $('scope').value=$('category').value='';
      search(); $('q').focus();break;
    case 'pin':
      if (pinned.has(focus)) pinned.delete(focus);
      else pinned.add(focus);
      go(focus,recipe,page,'replace');break;
    case 'add':
      if (pinned.has(f)) pinned.delete(f); else pinned.add(f);
      $('nPins').textContent=num(pinned.size);
      list();renderDetail();break;
    case 'file': for (const g of db.files.get(focus.file)) pinned.add(g);
      go(focus,recipe,'suite');break;
    case 'all': for (const g of matches) pinned.add(g);
      go(focus,recipe,'suite');break;
    case 'unpin': pinned.delete(f);go(focus,recipe,'suite','replace');break;
    case 'reset': pinned.clear();go(focus,recipe,'suite','replace');break;
    case 'batch': addBatch($('batch').value);break;
    case 'example': addBatch('src/effects/bat_flock.c Skeleton_UpdateDefeat Player_AddExperience');break;
    case 'compare': compare();break;
    case 'duo': addBatch('Skeleton_UpdateDefeat Player_AddExperience');break;
    case 'shared': shared();break;
    case 'attach': attach();break;
    case 'manifest': download('replayfinder-suite.json',JSON.stringify(plan,null,2));break;
    case 'copy': copy(v);break;
    case 'recipe': download(recipe.path.split('/').at(-1),recipe.archive);break;
    case 'movie': download(F.recorder(recipe).filename,JSON.stringify(F.movieInput(recipe)));break;
    case 'tab': tab=v;renderDetail();break;
    case 'runs': $('runBox').scrollIntoView({block:'center'});$('rfilter').focus();break;
    case 'jump': jump(+v);break;
    case 'prev': case 'next': {
      const index=F.atFrame(recipe,frame)+(a==='prev'?-1:1);
      jump(recipe.offsets[index] ?? (index<0?0:recipe.frames-1));break;
    }
    case 'inspect': {
      show(recipe.id,'<p>Original port entries in ROM order. Select one to inspect this run.</p>'+
        '<input type="search" id="within" placeholder="Filter names…" aria-label="Filter entries"><div class="stack pad" id="entries"></div>');
      const update=()=>{
        const q=$('within').value.toLowerCase();
        $('entries').innerHTML=recipe.entered.filter(i=>db.funcs[i].text.includes(q)).map(i=>
          '<div class="between">'+link('inside',db.funcs[i].name,i)+badge(F.grades[db.grade(db.funcs[i],recipe)])+'</div>').join('');
      };
      $('within').oninput=update; update(); $('within').focus(); break;
    }
    case 'inside': $('modal').close();go(f,recipe);break;
  }
}
function bind() {
  $('category').innerHTML+=[...new Set(db.funcs.map(f=>f.category))].sort().map(c=>'<option>'+esc(c)+'</option>').join('');
  stats();
  $('q').oninput=$('scope').onchange=$('category').onchange=search;
  document.addEventListener('click',ev=>{
    const b=ev.target.closest('[data-act]');
    if (b) action(b.dataset.act,b.dataset.val);
    if (ev.target.id==='chart') jump((ev.offsetX-56)/(ev.target.clientWidth-60)*(recipe.frames-1));
  });
  document.addEventListener('input',ev=>{
    if (ev.target.id==='scrub') jump(+ev.target.value);
    if (ev.target.id==='rfilter') {routeFilter=ev.target.value;routeLimit=40;routeList();}
  });
  document.addEventListener('change',ev=>{
    const {id,value,checked,type}=ev.target;
    if (id==='sort' || id==='kind') {
      if (id==='sort') routeOrder=value; else routeKind=value;
      routeLimit=40;routeList();
    }
    if (Object.hasOwn(filters,id)) {
      filters[id]=type==='checkbox'?checked:type==='number'?Math.max(0,Math.trunc(+value)):value;
      const batch=$('batch').value;
      renderPlan();$('batch').value=batch;$(id).focus({preventScroll:true});
    }
  });
  document.addEventListener('keydown',ev=>{
    if ($('modal').open || ev.ctrlKey || ev.metaKey || ev.altKey) return;
    const k=ev.key,t=ev.target;
    if (t===$('q')) {
      if (k==='Enter' && matches.length) {
        const many=db.resolve(t.value);
        if (many.targets.length>1) action('all');
        else go(matches[0]);
        $('view').focus({preventScroll:true});
      }
      if (k==='ArrowDown') {ev.preventDefault();$('matches').querySelector('button')?.focus();}
      if (k==='Escape') {t.value='';search();t.blur();}
      return;
    }
    if (t.matches('input,textarea,select')) return;
    if (t.matches('.hit') && ['ArrowUp','ArrowDown'].includes(k)) {
      ev.preventDefault();
      (k==='ArrowUp'?t.previousElementSibling || $('q'):t.nextElementSibling)?.focus();
    }
    if (k==='/') {ev.preventDefault();$('q').select();}
    if (k==='?') guide();
  });
  window.addEventListener('popstate',()=>restore());
  window.addEventListener('resize',draw);
  search(); restore(true);
}
async function boot() {
  const blob=Uint8Array.from(atob($('catalog').textContent),c=>c.charCodeAt(0));
  $('catalog').remove();
  const data=await new Response(new Blob([blob]).stream().pipeThrough(new DecompressionStream('gzip'))).json();
  db=F.create(data);
  bind();
}
boot().catch(e=>{
  $('view').innerHTML='<h2>Could not read local data</h2>'+info(e.message)+
    '<p>Use a current browser with DecompressionStream or rebuild the snapshot.</p>';
  console.error(e);
});

function stats() {
  $('stats').innerHTML='Offline · '+num(db.funcs.length)+' symbols<br>'+num(db.recipes.length)+' scenarios · '+db.timed.length+' timed';
}
function attach() {
  const input=document.createElement('input');
  input.type='file'; input.accept='.json';
  input.onchange=async()=>{
    try {
      const bytes=await input.files[0].arrayBuffer();
      const hash=Array.from(new Uint8Array(await crypto.subtle.digest('SHA-256',bytes)),
        n=>n.toString(16).padStart(2,'0')).join('');
      const n=db.attach(JSON.parse(new TextDecoder().decode(bytes)),hash);
      stats();search();go(focus,recipe,page,'replace');
      toast('Timing attached in this tab · '+n+' runs');
    } catch(e) {show('Digest does not match this snapshot',info(e.message)+
      '<p>Use a full-interval result for the same checkout. Diagnose changed results with Test suite → Check a new digest.</p>');}
  };
  input.click();
}
function shared() {
  const targets=[...pinned];
  show('Explore shared runs',
    '<p>Require all '+num(targets.length)+' targets in a single completed run. Order follows the suite list. These controls are independent of the suite budget and filters.</p>'+
    '<div class="row"><label><input type="checkbox" id="ordered">Strict first-tick order</label>'+
    '<label><input type="checkbox" id="ordinary">Ordinary play</label>'+
    '<label><input type="checkbox" id="paired">Ledger or paired only</label></div>'+
    '<label class="eyebrow pad" for="avoid">Exclude runs entering</label>'+
    '<input class="space" id="avoid" placeholder="Optional symbols or files">'+
    '<p class="small">Absence applies only to the measured interval. Equal or missing ticks cannot establish order. First entries need not be causally connected.</p>'+
    '<div id="sharedList"></div>');
  const update=()=>{
    const avoid=db.resolve($('avoid').value);
    if (avoid.unknown.length) {
      $('sharedList').innerHTML=info('Unknown exclusions · '+avoid.unknown.join(' '));
      return;
    }
    const rows=db.together(targets,{ordered:$('ordered').checked,play:$('ordinary').checked,
      policy:$('paired').checked?'paired':'entry',avoid:avoid.targets});
    $('sharedList').innerHTML='<h3>'+num(rows.length)+' shared runs'+(rows.length>40?' · first 40':'')+'</h3>'+
      rows.slice(0,40).map(r=>'<hr><div class="between">'+link('joint',r.id,r.id)+
        btn('copy','Copy run','mini',r.command)+'</div><div class="small">'+esc(F.labels[r.kind])+' · '+num(r.polls)+' polls'+
        (r.span==null?' · No timing':' · First entries span '+num(r.span)+' ticks')+'</div>'+
        '<div class="stack space">'+r.sequence.slice(0,60).map(t=>'<div class="between"><span class="mono">'+esc(t.name)+
          '</span><span class="chips">'+badge(F.grades[t.grade],t.grade)+'<span class="mono gold">t '+num(t.first)+'</span></span></div>').join('')+
        (r.sequence.length>60?'<small>First 60 targets shown</small>':'')+'</div>').join('');
  };
  for (const id of ['avoid','ordered','ordinary','paired']) $(id).oninput=update;
  update();
}
