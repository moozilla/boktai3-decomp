'use strict';
(() => {
const $ = id => document.getElementById(id);
const data = JSON.parse($('data').textContent);
const engine = Lab.engine(data.cmap);
const work = Lab.workspace(data), value = work.value;
const ids = Object.keys(data.source).map(Number);
const font = Uint8Array.from(atob(data.font), c=>c.charCodeAt(0));
const cfg = {...Lab.profile};
const esc = s => String(s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const num = n => n.toLocaleString('en-US');
const chip = (s,cls='') => '<span class="chip '+cls+'">'+esc(s)+'</span>';
const short = (s,n=60) => s.length>n ? s.slice(0,n)+'…' : s;
const pad = n => String(n).padStart(3,'0');
const uniq = xs => [...new Set(xs)];
const original = id => data.source[id];
const books = new Map(data.books.map(b=>[b.pid,b]));
const uses = new Map(), copies = new Map(), labels = new Set(), quality=new Map();
const push = (m,k,v) => { if (!m.has(k)) m.set(k,[]); m.get(k).push(v); };
const sites = id => uses.get(id)||[];
const twins = id => (copies.get(original(id))||[]).filter(x=>x!==id);
const tagOf = s => s.match(/<LABEL(?:=([^>]+))?>/)?.[1] || '';
const sid = id => sites(id)[0]?.label || tagOf(original(id));
// A LABEL caption may be styled prose. Its key controls a portrait.
const caption = s => Lab.clean(s.match(/<LABEL(?:=[^>]+)?>(.*?)<\/LABEL>/)?.[1]||'');
const displayName = label => label ? label==='NONE'?'No portrait (NONE)':label==='PLAYER'?'Player (dynamic)':
  label.toLowerCase().replaceAll('_',' ').replace(/\b\w/g,x=>x.toUpperCase()) : 'No portrait key';
const bookType = b => b.event==null ? 'Script '+b.pid : 'Cutscene '+pad(b.event);
const place = b => b.scenes.map(i=>data.places[i]).find(Boolean)?.split(/ \(| \/ /)[0] ||
  (b.scenes.length ? 'Scene '+b.scenes[0] : b.name.startsWith('proc_')?'GCL library':b.name.replaceAll('_',' '));
const bookTitle = b => short(Lab.title(value(b.fork?.id??b.cues[0].id)) || displayName(sid(b.cues[0].id)),72);
const previewText = id => Lab.clean(value(id)) || Lab.controls(value(id)).join(' ') || 'Blank';
const nameKeys = new Set(data.nameKeys);
function check(id,s=value(id)) {
  const result=engine.check(original(id),s,cfg,uses.has(id),work.baseline(id));
  if (nameKeys.has(id) && s!==original(id))
    result.warnings.push('Name-entry key · stock code copies two bytes. Check keyboard and code patch.');
  return result;
}
function scan(id) {
  const {errors,warnings}=check(id);
  quality.set(id,{errors,warnings});
}
function index() {
  for (const b of data.books) {
    b.ids=uniq(b.cues.flatMap(c=>c.ids));
    for (const cue of b.cues) {
      let label='',from=null;
      for (const id of cue.ids) {
        if (original(id).includes('<LABEL')) {
          label=tagOf(original(id)); from=id;
        }
        if (label) labels.add(label);
        push(uses,id,{b,cue,label,from});
      }
    }
  }
  for (const id of ids) {
    if (Lab.clean(original(id))) push(copies,original(id),id);
    const label=tagOf(original(id));
    if (label) labels.add(label);
    scan(id);
  }
}
index();
const initial = books.get(3310)?.fork ? books.get(3310) : data.books.find(b=>b.fork)||data.books[0];
const state = {tab:'stories',filter:'all',book:initial,id:initial.fork?initial.cues.find(c=>c.route===0)?.id??initial.fork.id:initial.ids[0],
               route:-1,lead:false,jp:false,tail:false,limit:75,hits:[],results:[]};
// Bank edits are global, but evidence and navigation belong to one cue.
const site = () => sites(state.id).find(u=>u.b===state.book &&
  (state.line==null || u.cue.line===state.line));
const issue = i => quality.get(i).errors.length || quality.get(i).warnings.length;
const repeated = i => sites(i).length+(data.refs[i]?.length||0)>1;
const dirty = i => work.edits.has(i);
const flag = i => quality.get(i).errors.length ? chip('Control / text','error') :
  quality.get(i).warnings.length ? chip('Advisory','warn') : '';
let noticeTimer;
function notify(msg) {
  clearTimeout(noticeTimer);
  $('notice').textContent=msg;
  noticeTimer=setTimeout(()=>$('notice').textContent='',3500);
}
function show(title,html) {
  $('modalTitle').textContent=title;
  $('content').innerHTML=html;
  if (!$('modal').open) $('modal').showModal();
  $('content').scrollTop=0;
}
function hide() { $('modal').close(); }
function actions() {
  for (const key of ['undo','redo']) {
    $(key).disabled=!work[key].length;
    $(key).title=work[key].at(-1)?.label||key;
  }
  $('changes').textContent=work.edits.size ? num(work.edits.size)+' changed' : 'No edits';
  $('changes').disabled=!work.edits.size;
}
const storyOrder=[...data.books].sort((a,b)=>Number(b===initial)-Number(a===initial) ||
  Number(!!b.fork)-Number(!!a.fork) || (a.event??999)-(b.event??999) || a.pid-b.pid);
$('who').innerHTML='<option value="">All portrait keys</option>'+[...labels].sort().map(l=>'<option value="'+esc(l)+'">'+esc(displayName(l))+'</option>').join('');

function search(reset=false) {
  if (reset) { state.limit=75; $('results').scrollTop=0; }
  const list=state.tab==='stories',q=$('search').value.trim().toLowerCase(), who=$('who').value;
  const exact=/^#\d+$/.test(q) ? Number(q.slice(1)) : null;
  const match=(i,b)=>{
    if (who && !sites(i).some(u=>(!b||u.b===b) && u.label===who) && tagOf(original(i))!==who) return false;
    if (state.filter==='issues' && !issue(i) || state.filter==='edits' && !dirty(i) ||
        state.filter==='shared' && !repeated(i) || state.filter==='copies' && !twins(i).length ||
        state.filter==='choices' && !original(i).includes('<ALTER>') ||
        state.filter==='controls' && !quality.get(i).errors.length ||
        state.filter==='layout' && !quality.get(i).warnings.length) return false;
    if (!q) return true;
    if (exact!==null) return exact===i;
    const str=[i,value(i),original(i),sid(i),Lab.clean(value(i))].join(' ').toLowerCase();
    return str.includes(q) || !!b && [bookType(b),b.pid,b.name,place(b),...b.scenes].join(' ').toLowerCase().includes(q);
  };
  const hits=[],results=[];
  if (list) {
    for (const b of storyOrder) {
      if (state.filter==='forks' && !b.fork) continue;
      if (state.filter==='menus' && !b.cues.some(c=>c.answers)) continue;
      const matches=b.ids.filter(i=>match(i,b));
      if (!matches.length) continue;
      hits.push(...matches);
      results.push({b,i:matches[0]});
    }
  } else for (const i of ids) if (match(i)) { hits.push(i); results.push({i}); }
  state.hits=uniq(hits); state.results=results;
  for (const el of $('tabs').children) el.classList.toggle('current',el.dataset.tab===state.tab);
  const filters=list ? {all:'All',forks:'Branches',menus:'Menus',shared:'Shared',issues:'Issues',edits:'Edited'} :
    {all:'All',controls:'Controls',layout:'Advisories',copies:'Copies',shared:'Shared',choices:'Choices',edits:'Edited'};
  $('filters').innerHTML=Object.entries(filters).map(([key,label])=>
    '<button data-filter="'+key+'" class="'+(key===state.filter?'on':'')+'">'+label+'</button>').join('');
  $('count').textContent=num(results.length)+(list?' scripts · '+num(state.hits.length)+' IDs':' of '+num(ids.length)+' strings');
  renderResults();
}
function renderResults() {
  const scroll=$('results').scrollTop;
  const filtered=$('search').value.trim() || $('who').value || !['all','forks'].includes(state.filter);
  $('results').innerHTML=state.results.slice(0,state.limit).map(({b,i},index)=>{
    const active=b?b===state.book:i===state.id, group=b?b.ids:[i];
    const marks=(group.some(dirty)?chip('Edited','changed'):'')+(b?.fork?chip('⑂ 2','copy'):'')+
      (group.some(issue)?chip('!','warn'):'');
    const subject=b&&!filtered?bookTitle(b):previewText(i);
    const where=b?place(b)+' · '+b.cues.length+' cues':displayName(sid(i))+' · '+sites(i).length+' cues';
    return '<button data-hit="'+index+'" class="'+(active?'current':'')+'"><span class="spread"><span class="over">'+
      (b?bookType(b):'#'+i)+'</span><span class="row">'+marks+'</span></span><span class="summary">'+
      esc(short(subject,85))+'</span><small class="where">'+esc(where)+'</small></button>';
  }).join('')+(state.results.length>state.limit?'<button id="more">Show more ↓</button>':'') ||
    '<div class="empty">No matches. Try Reset or search the text bank.</div>';
  $('results').scrollTop=scroll;
}

function avatar(label) {
  const face=data.faces[label];
  return '<span class="avatar">'+(face?'<img alt="" src="data:image/png;base64,'+face.png+'">':
    label==='PLAYER'?'P':label==='NONE'?'?':'…')+'</span>';
}
function speaker(label,note) {
  return '<div class="row speaker">'+avatar(label)+'<div><b>'+esc(displayName(label))+'</b><small>'+esc(note)+'</small></div></div>';
}
const tail = i => Lab.isTail(original(i)) && Lab.isTail(value(i));
function page(i,line) {
  const current=i===state.id && (line==null || line===site()?.cue.line);
  if (tail(i) && !state.tail && !current && !dirty(i) && !issue(i)) return '';
  const links=twins(i);
  const marks=(dirty(i)?chip('Edited','changed'):'')+flag(i)+
    (links.length?chip('≋ '+links.length+' '+(links.length===1?'copy':'copies'),'copy'):'')+
    (repeated(i)?chip('Shared','changed'):'');
  const body=esc(previewText(i)).replace(/&lt;(NAME|BIKE|EXTEND=\d+|VAR=\d+)&gt;/g,'<span class="var">$1</span>');
  return '<button class="page '+(current?'current ':'')+(tail(i)?'tail':'')+'" data-page="'+i+'" data-line="'+(line??'')+'">'+
    '<span class="meta">#'+i+' '+marks+'</span>'+body+(state.jp?'<span class="jp" lang="ja">'+esc(Lab.clean(original(i)))+'</span>':'')+'</button>';
}
function resultSite(hit) {
  return sites(hit.id).find(u=>u.b.pid===hit.path.at(-1) && u.cue.line===hit.line);
}
function responseIds(book) {
  if (!book) return [];
  return uniq(book.cues.flatMap(c=>c.answers ?
    [c.id,...c.answers.routes.flat().flatMap(hit=>resultSite(hit)?.cue.ids||[])] : []));
}
function answers(cue) {
  const info=cue.answers;
  if (!info) return '';
  const opts=Lab.options(value(cue.id));
  return '<div class="outcomes"><div class="over">Choice callback '+info.callback+'</div>'+
    '<p class="muted">Possible follow-ups by answer index. Nested conditions are unresolved. Cancel paths are omitted.</p>'+
    info.routes.map((route,index)=>{
      const items=route.map(hit=>{
        const u=resultSite(hit);
        if (!u) return '';
        const chain=hit.path.join(' → ')+(hit.arg?' · 1786 arg '+hit.arg:'');
        return '<button class="linebutton" data-follow="'+hit.id+'" data-pid="'+u.b.pid+'" data-origin="'+cue.id+'" data-from="'+cue.line+'" data-line="'+hit.line+'">'+
          '<small>#'+hit.id+' · '+chain+' · line '+hit.line+'</small><br>'+esc(short(Lab.title(value(hit.id))||previewText(hit.id),96))+' ↗</button>';
      }).join('');
      return '<details '+(route.length===1?'open':'')+'><summary><span class="badge">'+
        index+'</span>'+esc(Lab.clean(opts[index]||'Missing answer'))+' · '+route.length+' sites</summary>'+
        (items||'<small>No dialogue mapped in this arm. Other actions or untraced calls may follow.</small>')+'</details>';
    }).join('')+'</div>';
}
function card(cue) {
  const label=tagOf(original(cue.id));
  const info=cue.step!=null?'Step '+cue.step+' · Case '+cue.case:
    'Line '+cue.line+(cue.context?' · '+cue.context.replace(/:t\d/g,''):'');
  let rows='';
  for (const i of cue.ids) {
    if (i!==cue.id && original(i).includes('<LABEL')) rows+=speaker(tagOf(original(i)),'New label');
    rows+=page(i,cue.line);
  }
  return '<article class="card '+(cue===site()?.cue?'selected':'')+'">'+speaker(label,info)+rows+answers(cue)+'</article>';
}
function heading() {
  const b=state.book;
  const label=b ? bookType(b)+'  /  '+place(b) : 'Text bank  /  #'+state.id;
  const title=b?bookTitle(b):short(previewText(state.id));
  const meta=b ? (b.mode==='event'?'Director steps':'Script order · may include alternatives')+
    ' · '+b.ids.filter(i=>!tail(i)).length+' pages':'No dialogue cue indexed';
  const back=state.origin?'<button class="quiet" id="back">← Prompt #'+state.origin.id+'</button>':'';
  $('heading').innerHTML=back+'<div class="spread"><span class="over">'+esc(label)+'</span>'+
    '<button class="quiet" id="evidence">Evidence ↗</button></div><h1>'+esc(title)+'</h1>'+
    '<div class="spread wrap"><small>'+esc(meta)+'</small><div class="row">'+
    '<button id="jp" class="'+(state.jp?'on':'')+'">日本語</button>'+
    '<button id="tail" class="'+(state.tail?'on':'')+'">End tags</button></div></div>';
}
function branch(b) {
  const fork=b.fork;
  const shared=b.cues.filter(c=>c.route===-1 && c.id!==fork.id);
  const labels=Lab.options(value(fork.id));
  const opts=fork.routes.map((r,i)=>
    '<button data-route="'+i+'" class="'+(i?'b ':'')+(state.route===i?'active':'')+'"><span class="badge">'+
    String.fromCharCode(65+i)+'</span>'+esc(Lab.clean(labels[i]||'Missing answer'))+'</button>').join('');
  const button=state.route===-1?'Select an answer to focus':'Show both answers';
  const focus=state.route===-1?'<small>'+button+'</small>':'<button data-route="-1">'+button+'</button>';
  const lanes=fork.routes.map((r,i)=>{
    if (state.route>=0 && state.route!==i) return '';
    const cues=b.cues.filter(c=>c.route===i);
    return '<div class="lane '+(i?'b':'')+'"><div class="laneTitle">'+String.fromCharCode(65+i)+
      ' · STEP '+r.step+' → '+cues.filter(c=>c.step!==undefined).length+' CUES</div>'+
      (cues.map(card).join('')||'<div class="empty">No further dialogue mapped on this answer.</div>')+'</div>';
  }).join('');
  return '<div class="lead"><button id="lead">'+(state.lead?'Hide':'↑ Show')+' lead-in · '+
    shared.flatMap(c=>c.ids).filter(i=>!tail(i)).length+' pages</button></div>'+
    (state.lead?shared.map(card).join(''):'')+
    '<div class="fork '+(state.id===fork.id?'selected':'')+'"><div class="spread wrap"><div class="row">'+
    avatar(tagOf(original(fork.id)))+'<button class="prompt" data-page="'+fork.id+'"><span class="over">'+
    esc(displayName(tagOf(original(fork.id))))+' · Choice #'+fork.id+'</span><br><small>Edit prompt and answers ↗</small></button>'+
    flag(fork.id)+(dirty(fork.id)?chip('Edited','changed'):'')+'</div>'+focus+'</div>'+
    (state.jp?'<div lang="ja">'+esc(Lab.clean(original(fork.id)))+'</div>':'')+
    '<div class="split paths">'+opts+'</div></div><div class="'+(state.route===-1?'split':'')+'">'+lanes+'</div>';
}
function board(reset=false) {
  heading();
  const b=state.book, scroller=$('board');
  const scroll=scroller.scrollTop;
  if (b) {
    scroller.innerHTML=b.fork?branch(b):b.cues.map(card).join('');
  } else {
    const k=ids.indexOf(state.id);
    scroller.innerHTML='<div class="card"><p class="muted">Nearby bank IDs · sequence unknown</p>'+
      ids.slice(Math.max(0,k-4),k+7).map(i=>page(i)).join('')+'</div>';
  }
  scroller.scrollTop=reset?0:scroll;
}
function select(i,b,reset=false,scroll=true,line=null) {
  if (!quality.has(i)) return;
  const changed=state.book!==b;
  if (changed || reset) { state.route=-1; state.lead=false; }
  state.book=b; state.id=i; state.line=line;
  const cue=site()?.cue;
  if (b?.fork && cue) {
    if (cue.route===-1 && i!==b.fork.id) state.lead=true;
    if (state.route!==-1 && cue.route>=0) state.route=cue.route;
  }
  board(reset||changed);
  inspector(); renderResults();
  if (scroll) $('board').querySelector('.page.current,.fork.selected')?.scrollIntoView({block:'nearest'});
}
function openHit(index) {
  const hit=state.results[index];
  if (!hit) return;
  state.origin=null;
  const {b,i}=hit;
  if (b && !($('search').value.trim()||$('who').value) && ['all','forks'].includes(state.filter)) {
    select(b.fork?b.cues.find(c=>c.route===0)?.id??b.fork.id:i,b,true,false);
  } else select(i,b||sites(i)[0]?.b||null,true);
}
function evidence() {
  const b=state.book, u=site(), c=u?.cue, f=b?.fork, face=data.faces[u?.label];
  let html='<p>Source tags come from the Japanese ROM. The working text comes from the selected local bank. These are static reconstructions. No playthrough was sampled.</p>';
  if (b) html+='<h3>'+esc(bookType(b))+' · procedure '+b.pid+'</h3><p>'+esc(b.name)+' · '+
    'reachable from '+(b.scenes.length?'scene entries '+b.scenes.join(', '):'no indexed scene entry')+
    '. Reachability includes callbacks. Place names are project annotations.</p>';
  if (c) html+='<p>GCX line '+c.line+' · command '+(c.menu?'71E7 (choice)':'1C64 (message table)')+
    ' → #'+c.id+(c.menu?' · immediate display.':' through #'+c.ids.at(-1)+' by consecutive lookup to &lt;END&gt;.')+
    (c.step!=null?' Director step '+c.step+', case '+c.case+'.':' '+esc(c.context))+'</p>';
  if (c?.answers) html+='<h3>Answer paths</h3><p>Menu setup passes procedure '+c.answers.callback+
    ' to ChoiceMenu. The reply links come from literal argument-1 arms plus up to two calls and procedure 1786’s paired alternatives. Nested conditions, indirect callbacks and cancellation are unresolved. A link is a candidate site, not proof it will run.</p>';
  if (f) html+='<h3>How the answers were mapped</h3><p>Choice #'+f.id+' stops the director. Procedure 1029 passes callback '+
    f.callback+' through 1028. ChoiceMenu sends the selected index as argument 1. Each arm sets a restart step and a counter seed, then calls '+b.pid+' again.</p>'+
    f.routes.map((r,i)=>'<p><b>Index '+i+'</b> · r700[0x2b0] = '+r.step+' · r700[0x2af] = '+(r.case-1)+
      ' → step '+r.step+' / case '+r.case+'</p>').join('')+
    '<p>Answers end at the next restart segment or the table end. The displayed runs pair the director calls with their self-callback close cases. Completion and other actors are not simulated.</p>';
  if (u?.from!=null && u.label) html+='<h3>Portrait evidence</h3><p>Source label '+esc(u.label)+' at #'+u.from+
    (u.from===state.id?' on this page.':' carried within this message, inferred.')+
    (face?' Portrait sample from animation 4BBF → '+face.sprite+' frame '+face.frame+', palette '+face.pool+'.':' No fixed portrait shown.')+'</p>';
  show('Script evidence',html+'<h3>Preview</h3><p>8 × 16 and 16 × 16 font tiles. Window model follows procedures 1019 and 1028 (28 columns, 6 tile rows). Palette, timing and substitutions are illustrative. Other surfaces may have different bounds.</p>');
}

function draw(result,cv=$('canvas')) {
  const ctx=cv.getContext('2d');
  cv.width=cfg.cols*8;
  cv.height=Math.min(24,Math.max(cfg.rows,result.used))*16;
  ctx.fillStyle='#522f2c'; ctx.fillRect(0,0,cv.width,cv.height);
  ctx.fillStyle='#1e3b39'; ctx.fillRect(0,0,cv.width,cfg.rows*16);
  const colors=[['','#fff9df','#b6cabf','#779894'],['','#ffce75','#e6a54e','#a36932']];
  function tile(offset,x,y,palette) {
    for (let j=0;j<8;j++) for (let k=0;k<8;k++) {
      const v=(font[offset+j*4+(k>>1)]>>(4*(k&1)))&15;
      if (v>=1 && v<=3) { ctx.fillStyle=colors[palette][v];ctx.fillRect(x+k,y+j,1,1); }
    }
  }
  for (const [row,parts] of result.lines.slice(0,24).entries()) {
    for (const p of parts) {
      const x=p.x*8,y=row*16;
      if (p.bad || p.dynamic) {
        ctx.fillStyle=p.bad?'#ff8777':'#70caba';
        ctx.fillRect(x,y+3,p.w*8-1,11);
      } else if (p.ascii!=null) {
        const offset=12+(p.ascii-32)*64;
        tile(offset,x,y,p.ink); tile(offset+32,x,y+8,p.ink);
      } else {
        const offset=0x200c+p.glyph*128;
        for(let n=0;n<4;n++) tile(offset+32*n,x+8*(n%2),y+8*(n>>1),p.ink);
      }
    }
  }
}
function slotPreview(id,answers) {
  if (!answers) return '';
  const {jp,before,after,translated,warning}=answers;
  const columns=translated?[jp,before,after]:[jp,after];
  // A shared text ID can have several uses. Only attach a director step
  // when there is a single indexed use and its callback is mapped.
  const book=sites(id).length===1?sites(id)[0].b:null;
  const fork=book?.fork?.id===id?book.fork:null;
  const rows=Array.from({length:Math.max(...columns.map(c=>c.length))},(_,i)=>{
    const changed=before[i]!==after[i];
    const cells=columns.map((col,k)=>'<td'+(k===0?' lang="ja"':'')+'>'+
      esc(col[i]===undefined?'Missing':col[i]||'Empty')+'</td>').join('');
    return '<tr'+(changed?' class="changedSlot"':'')+'><th scope="row">'+i+
      (fork&&fork.routes[i]?' · '+String.fromCharCode(65+i):'')+'</th>'+cells+'</tr>';
  }).join('');
  const routes=fork?'<small>Callback '+fork.callback+' · '+fork.routes.map((route,i)=>{
    const cue=book.cues.find(c=>c.route===i);
    return i+' → step '+route.step+(cue?' → #'+cue.id:'');
  }).join(' &nbsp; / &nbsp; ')+'</small>':'';
  return '<section class="slotReview'+(warning?' attention':'')+'"><strong>#'+id+' · '+
    esc(warning||'Answer slots')+'</strong>'+
    (warning?'<div>Callbacks still use the original slots. Valid formatting cannot confirm meaning. Check each answer against its response.</div>':'')+
    '<table><thead><tr><th>Slot</th><th>Japanese</th>'+(translated?'<th>Starting</th>':'')+
    '<th>Current</th></tr></thead><tbody>'+rows+'</tbody></table>'+routes+'</section>';
}
function updateEditor() {
  const i=state.id,s=Lab.pack($('editor').value);
  const result=check(i,s);
  draw(result);
  $('answerSlots').innerHTML=slotPreview(i,result.answers);
  $('byteCount').textContent=(result.parts.some(p=>p.bad)?'—':result.bytes+' B')+' · '+result.used+' rows';
  $('meter').innerHTML=result.widths.slice(0,Math.min(24,result.used)).map((n,y)=>
    '<div class="'+(y>=cfg.rows?'overrun':'')+'"><i style="width:'+n*100/cfg.cols+'%"></i></div>').join('');
  const cursors=result.choices.map(c=>'('+c.x+', '+c.y+')').join(' · ');
  $('widths').textContent='Cells  '+(result.widths.slice(0,Math.min(24,result.used)).join(' / ')||'0')+
    (result.dynamic?' · ▩ reserved cells':'')+(result.used>24?' · first 24':'')+
    (cursors?' · Menu (cell, row) from zero '+cursors:'');
  $('validation').innerHTML=result.errors.concat(result.warnings).slice(0,6).map((m,n)=>
    '<div class="'+(n<result.errors.length?'error':'warn')+'">'+esc(m)+'</div>').join('')||
    '<div class="good">✓ Controls match'+(result.layout?' · Fits this estimate':' · Bounds unknown')+'</div>';
  $('repair').hidden=engine.repair(original(i),s)===s;
  $('reflow').disabled=engine.reflow(s,cfg)===s;
  $('commit').disabled=s===value(i);
}
function impact(c) {
  const examples=sites(c.id);
  if (!examples.length) return '';
  return '<details><summary>In context · '+examples.length+' cues</summary>'+
    examples.map(({b,cue})=>{
      const block=cue.ids.filter(i=>!tail(i));
      const at=block.indexOf(c.id);
      const near=block.slice(Math.max(0,at-1),at+2);
      return '<p><b>'+esc(bookType(b))+' · p'+b.pid+' · line '+cue.line+'</b><br>'+
        near.map(i=>i===c.id?'<strong class="good">'+esc(Lab.clean(c.after))+'</strong>':esc(previewText(i))).join(' → ')+'</p>';
    }).join('')+'</details>';
}
function references(i) {
  const refs=sites(i), other=data.refs[i]||[], duplicates=twins(i);
  const list=refs.map(u=>'<button class="linebutton" data-ref="'+u.b.pid+'" data-line="'+u.cue.line+'">'+esc(bookType(u.b))+
    ' · '+esc(place(u.b))+'<br><small>Proc '+u.b.pid+' · '+(u.cue.id===i?'Direct #'+i:'Page '+(i-u.cue.id+1)+' of #'+u.cue.id)+
    ' · line '+u.cue.line+'</small></button>').join('');
  return '<details open><summary>Used here · '+(refs.length+other.length)+'</summary>'+
    (list||'<small>No message call indexed.</small>')+
    other.map(([p,n,op])=>'<p class="muted">Operand · proc '+p+' / line '+n+' · '+esc(op)+'</p>').join('')+
    '<small>One edit affects every use of this ID. Code and computed references may be missing.</small></details>'+
    (duplicates.length?'<details open><summary>Identical Japanese · '+duplicates.length+' other IDs</summary>'+
     '<button id="sync" class="quiet">Compare and sync copies ↗</button>'+
     duplicates.slice(0,15).map(x=>'<button class="linebutton" data-other="'+x+'">#'+x+' · '+(value(i)===value(x)?'Same text':'Different text')+
       '<br><small>'+esc(short(previewText(x)))+'</small></button>').join('')+'</details>':'');
}
function inspector() {
  const i=state.id, u=site(), label=u?.label||tagOf(original(i)), source=original(i);
  const from=u?.from??i;
  const note=from!==i?'Inferred from #'+from:
    label?'Source · LABEL='+label:source.includes('<LABEL>')?'Bare LABEL':'No portrait key on this page';
  const text=caption(original(from));
  const detail=text && (!label || label==='NONE') ? note+' · Caption “'+short(text,45)+'”' : note;
  $('inspector').innerHTML='<div class="spread"><h2>Page #'+i+'</h2><div class="row"><button id="prev" aria-label="Previous page">↑</button><button id="next" aria-label="Next page">↓</button></div></div>'+
    speaker(label,detail)+(u?'<small>Proc '+u.b.pid+' · GCX line '+u.cue.line+'</small>':'')+
    '<div class="spread"><span class="over">Japanese source</span><button class="quiet" id="reset">Reset edit</button></div>'+
    '<div class="paper" lang="ja">'+esc(Lab.plain(source)||Lab.unpack(source))+'</div>'+
    '<div class="spread"><label class="over" for="editor">Working text</label><small id="byteCount"></small></div>'+
    '<textarea id="editor" maxlength="8192" spellcheck="false" aria-label="Working text"></textarea>'+
    '<div class="row wrap"><button id="reflow">Reflow</button><button id="repair">Fix tags</button><span class="grow"></span><button id="commit" class="primary">Apply ⌘↵</button></div>'+
    '<div id="answerSlots" aria-live="polite"></div>'+
    '<div class="preview"><div class="spread"><span class="over">Font preview · estimate</span><button class="quiet" style="color:white" id="settings">'+cfg.cols+' × '+cfg.rows+' ⚙</button></div>'+
    '<div class="screen"><canvas id="canvas" aria-label="Estimated layout in game font"></canvas></div><div class="meter" id="meter"></div><small id="widths"></small></div>'+
    '<div id="validation" aria-live="polite"></div>'+
    (u&&!u.cue.menu&&!tail(i)&&u.cue.ids.length>2?'<button id="balance" class="linebutton">Balance speech across pages ↗</button>':'')+
    (/\$[A-Z]=====/.test(value(i))?'<button id="recover" class="linebutton">Separate imported records ↗</button>':'')+
    '<details '+(quality.get(i).errors.length?'open':'')+'><summary>Source controls · '+Lab.controls(source).length+'</summary>'+
    '<div class="taglist">'+Lab.controls(source).map((t,n)=>'<button data-insert="'+n+'">'+esc(t)+'</button>').join('')+'</div>'+
    '<small>Click a tag to insert at the caret. Preserve the sequence.</small><div class="paper">'+esc(Lab.unpack(source))+'</div></details>'+
    references(i)+'<details><summary>Starting text</summary><div class="paper">'+esc(Lab.unpack(work.baseline(i)))+'</div></details>';
  $('editor').value=Lab.unpack(value(i));
  $('editor').oninput=updateEditor;
  $('reset').disabled=!dirty(i);
  $('inspector').scrollTop=0;
  updateEditor();
}
function refresh(changes) {
  changes.forEach(c=>scan(c.id));
  actions(); search(); board(); inspector();
}
function commit(changes,label) {
  if (!changes.length) return;
  work.commit(changes,label); refresh(changes);
  notify(label+' · '+changes.length+' changed');
}
function fitsField(text) {
  if (text.length<=8192) return true;
  notify('Over 8192 characters including escaped breaks. Shorten the edit or press Esc to discard it.');
  $('editor').focus();
  return false;
}
function commitField() {
  if (!$('editor')) return true;
  const i=state.id, text=Lab.pack($('editor').value);
  if (!fitsField(text)) return false;
  commit(work.plan([[i,text]]),'Page #'+i);
  return true;
}
function move(delta) {
  const b=state.book;
  if (!b) {
    const i=ids[ids.indexOf(state.id)+delta];
    if (i!=null) select(i,sites(i)[0]?.b||null);
    return;
  }
  const line=site()?.cue.line;
  const group=b.cues.filter(c=>state.route===-1 || c.route===-1 || c.route===state.route)
    .flatMap(c=>c.ids.filter(i=>state.tail || !tail(i) || dirty(i) || issue(i) ||
      (i===state.id && c.line===line)).map(id=>({id,line:c.line})));
  const pos=group.findIndex(p=>p.id===state.id && p.line===line);
  const next=pos<0 ? null : group[pos+delta];
  if (next) select(next.id,b,false,true,next.line);
}
function settings() {
  const fields={cols:'Columns',rows:'Text rows',name:'NAME / BIKE',value:'VAR / EXTEND'};
  show('Layout assumptions','<p>Profile for all dialogue estimates. Widths are in narrow cells. Names default to five wide glyphs (10 cells). Menus and unrelated bank strings can use different windows.</p><div class="row">'+
    Object.keys(fields).map(k=>'<label class="grow">'+fields[k]+'<input type="number" id="set-'+k+'" min="1" max="'+(k==='rows'?10:30)+'" value="'+cfg[k]+'"></label>').join('')+
    '</div><div class="row"><button id="preset">Defaults</button><button class="primary" id="rescan">Recheck bank</button></div>');
  $('preset').onclick=()=>{ for (const k in fields) $('set-'+k).value=Lab.profile[k]; };
  $('rescan').onclick=()=>{
    for (const k in fields) if (!$('set-'+k).value || !$('set-'+k).reportValidity()) return;
    for (const k in fields) cfg[k]=Number($('set-'+k).value);
    ids.forEach(scan); hide(); refresh([]);
  };
}

function scope(key) {
  switch (key) {
    case 'copies': return twins(state.id);
    case 'responses': return responseIds(state.book);
    case 'hits': return state.hits;
    case 'bank': return ids;
    case 'changed': return [...work.edits.keys()];
    case 'story': return state.book?.ids||[state.id];
    case 'lane': return uniq(state.book?.cues.filter(c=>state.route===-1||c.route===-1||c.route===state.route)
      .flatMap(c=>c.ids)||[state.id]);
    default: return [state.id];
  }
}
function scopes(selected) {
  const labels={story:'Whole story',hits:'Current search',bank:'Text bank',changed:'My edits',page:'This page'};
  if (responseIds(state.book).length) labels.responses='Menus + possible replies';
  if (state.route!==-1) labels.lane='Focused answer + lead-in';
  return Object.keys(labels).map(k=>'<option value="'+k+'" '+(k===selected?'selected':'')+'>'+
    labels[k]+' · '+num(scope(k).length)+'</option>').join('');
}
function batch() {
  show('Batch edit','<div class="row wrap"><label class="grow">Operation<select id="op"><option value="term">Replace literal text</option>'+
    '<option value="fix">Repair control drift</option><option value="wrap">Reflow flagged dialogue</option>'+
    '<option value="reset">Revert to starting text</option></select></label><label class="grow">Scope<select id="scope">'+
    scopes($('search').value||$('who').value||state.filter!=='all'?'hits':'story')+'</select></label></div>'+
    '<div class="row" id="terms"><label class="grow">Find<input id="find" placeholder="Case-sensitive phrase"></label>'+
    '<label class="grow">Replace with<input id="replacement" placeholder="Leave empty to remove"></label></div>'+
    '<p class="muted" id="explain"></p><div class="row"><button class="primary" id="preview">Review changes →</button>'+
    '<span class="muted" id="message"></span></div>');
  const help={
    term:'Within a page and line. Protects control and glyph tokens. One change per ID, including every reference.',
    fix:'Propose missing leading controls, corrected speaker keys or removal of extra emphasis. Review each proposal.',
    wrap:'Balance words within the current column budget and space menu options. No truncation. Only dialogue with layout warnings.',
    reset:'Remove edits within the selection. Undo restores the whole group.'
  };
  $('op').onchange=()=>{ $('terms').hidden=$('op').value!=='term'; $('explain').textContent=help[$('op').value]; };
  $('op').onchange();
  $('find').focus();
  $('preview').onclick=()=>{
    try {
      const op=$('op').value,term=$('find').value,to=$('replacement').value;
      if (op==='term' && (!term||/[<{\\]/.test(to))) throw Error('Enter a phrase and plain replacement text.');
      const pairs=scope($('scope').value).map(i=>{
        const s=value(i);
        switch (op) {
          case 'fix': return [i,quality.get(i).errors.length?engine.repair(original(i),s):s];
          case 'wrap': return [i,uses.has(i)&&quality.get(i).warnings.length?engine.reflow(s,cfg):s];
          case 'reset': return [i,work.baseline(i)];
          default: return [i,engine.replace(s,term,to)];
        }
      });
      const changes=work.plan(pairs);
      if (changes.length) review(changes,$('op').selectedOptions[0].textContent);
      else $('message').textContent='No changes in this scope.';
    } catch (err) { $('message').textContent=err.message; }
  };
}
function balanceSpeech() {
  const cue=site()?.cue;
  if (!cue) return;
  // Don't let a speaker boundary, callback or menu shift onto another page.
  const groups=[];
  for (const id of cue.ids) {
    if (tail(id)) continue;
    if (!groups.length || original(id).includes('<LABEL')) groups.push([]);
    groups.at(-1).push(id);
  }
  const group=groups.find(g=>g.includes(state.id));
  try {
    if (!group || group.length<2) throw Error('This speech has no adjacent body page with the same label.');
    if (group.some(id=>quality.get(id).errors.length)) throw Error('Resolve control and text errors in this speech first.');
    if (group.some(repeated)) throw Error('Shared pages require manual review before moving words.');
    const after=engine.balance(group.map(value),cfg);
    const diff=work.plan(group.map((id,n)=>[id,after[n]]));
    if (!diff.length) return notify('This speech already fits the profile.');
    review(diff,'Balance speech across pages',false,true);
  } catch(err) { show('Speech unchanged','<p>'+esc(err.message)+'</p>'); }
}
function recoverRecords() {
  try {
    const edits=engine.splitRecords(state.id,data.source,value);
    review(work.plan(edits),'Separate imported records',false,true);
  } catch(err) { show('Record unchanged','<p>'+esc(err.message)+'</p>'); }
}
function review(changes,label,record=false,linked=false) {
  if (!changes.length) { notify('No changes to review'); return; }
  const selected=new Set(changes.map(c=>c.id)), booksHit=new Set();
  let refs=0,errors=0,warnings=0,shown=0;
  for (const c of changes) {
    const sitesHere=sites(c.id);
    sitesHere.forEach(u=>booksHit.add(u.b.pid));
    refs+=sitesHere.length+(data.refs[c.id]?.length||0);
    const r=check(c.id,c.after);
    c.errors=r.errors; c.warnings=r.warnings; c.answers=r.answers;
    if (r.errors.length) errors++;
    if (r.warnings.length) warnings++;
  }
  const note=linked ? (label.startsWith('Separate') ?
    'Restores consecutive text records into untouched IDs. Embedded X records are removed only where the original bank preserves a binary entry. Apply together or cancel.' :
    'Words can move between pages. Review the new breaks and apply all pages together or cancel.') :
    'Before → After · edits with errors stay in the workspace for repair. Select an ID to visit it instead.';
  show(label,'<p>'+num(changes.length)+' IDs · '+num(refs)+' indexed uses · '+num(booksHit.size)+' scripts with dialogue</p>'+
    '<div class="row reviewBar wrap"><button id="all">All</button><button id="none">None</button><button id="valid">Clean only</button>'+
    chip(errors+' errors','error')+chip(warnings+' advisories','warn')+'<span class="grow"></span><button id="apply" class="primary"></button></div>'+
    '<p class="muted">'+esc(note)+'</p>'+
    '<div id="diffs"></div><button id="moreDiff">Show more</button>');
  for (const key of ['all','none','valid']) $(key).hidden=linked;
  function count() {
    $('apply').textContent=(record?'Revert ':'Apply ')+num(selected.size);
    $('apply').disabled=!selected.size;
    for (const x of $('diffs').querySelectorAll('input')) x.checked=selected.has(+x.value);
  }
  const miniature=(c,side)=>{
    const index=changes.indexOf(c);
    return changes.length<=100 && uses.has(c.id)?
      '<div class="mini"><canvas id="preview-'+side+index+'"></canvas></div>':'';
  };
  function more() {
    const part=changes.slice(shown,shown+100); shown+=part.length;
    $('diffs').insertAdjacentHTML('beforeend',part.map(c=>'<div class="reviewRow">'+
      '<input type="checkbox" '+(linked?'disabled':'')+' value="'+c.id+'" aria-label="Select '+c.id+'">'+
      '<div><button class="quiet" data-visit="'+c.id+'">#'+c.id+' ↗</button><small>'+esc(displayName(sid(c.id)))+' · '+
      (sites(c.id).length+(data.refs[c.id]?.length||0))+' uses</small><pre>'+esc(Lab.unpack(c.before))+'</pre>'+miniature(c,'before')+'</div>'+
      '<div><small>'+esc(c.errors.length?c.errors[0]:c.warnings[0]||'✓ Checked')+'</small>'+
      '<pre>'+esc(Lab.unpack(c.after))+'</pre>'+miniature(c,'after')+impact(c)+'</div>'+
      (c.answers?.warning?slotPreview(c.id,c.answers):'')+'</div>').join(''));
    if (changes.length<=100) for (const [i,c] of part.entries()) {
      if (uses.has(c.id)) for (const side of ['before','after']) {
        draw(check(c.id,c[side]),$('preview-'+side+i));
      }
    }
    $('moreDiff').hidden=shown===changes.length;
    count();
  }
  more();
  $('moreDiff').onclick=more;
  $('diffs').onchange=e=>{
    const box=e.target;
    if (box.checked) selected.add(+box.value); else selected.delete(+box.value);
    count();
  };
  $('diffs').onclick=e=>{
    if (e.target.dataset.visit) {
      const i=+e.target.dataset.visit;
      hide(); select(i,sites(i)[0]?.b||null,true);
    }
  };
  $('none').onclick=()=>{selected.clear();count();};
  $('all').onclick=()=>{changes.forEach(c=>selected.add(c.id));count();};
  $('valid').onclick=()=>{
    selected.clear();
    for (const c of changes) if (!c.errors.length&&!c.warnings.length) selected.add(c.id);
    count();
  };
  $('apply').onclick=()=>{
    const group=changes.filter(c=>selected.has(c.id));
    hide();
    if (record) commit(work.plan(group.map(c=>[c.id,c.before])),'Revert edits');
    else commit(group,label);
  };
}
function download(name,body,type) {
  const a=document.createElement('a');
  a.href=URL.createObjectURL(new Blob([body],{type}));
  a.download=name;
  document.body.append(a);
  a.click(); a.remove();
  setTimeout(()=>URL.revokeObjectURL(a.href),5000);
}
function exportDialog() {
  const patch=work.patch();
  const errors=patch.changes.filter(c=>quality.get(c.id).errors.length);
  const warnings=patch.changes.filter(c=>quality.get(c.id).warnings.length);
  const menus=patch.changes.map(c=>({id:c.id,answers:Lab.answerReview(original(c.id),c.before,c.after)}))
    .filter(c=>c.answers?.warning);
  const swaps=menus.filter(c=>c.answers.warning.startsWith('Answer swap'));
  const reviewMenus=menus.length?'<h3>Review answer order · '+menus.length+' prompts</h3>'+
    (swaps.length?'<div class="warn swapList">Answer swap detected · '+swaps.map(c=>'#'+c.id).join(', ')+'</div>':'')+
    '<div class="menuChecks">'+menus.map(c=>slotPreview(c.id,c.answers)).join('')+'</div>':'';
  show('Export work','<h3>Change set · '+work.edits.size+' IDs</h3><p>JSON preserves edits for re-import. Materialize a new project bank with <code>dialoguelab.py --apply</code>. The default base is Japanese. Unchanged target text requires <code>--overlay-target</code>.</p>'+
    reviewMenus+'<div class="row wrap">'+chip(errors.length+' blocking','error')+chip(warnings.length+' advisories','warn')+
    '<button id="savePatch" class="primary" '+(!work.edits.size?'disabled':'')+'>'+(errors.length?'Save draft JSON':'Download patch JSON')+'</button></div>'+
    (errors.length?'<p>Fix before applying · '+errors.slice(0,20).map(c=>'#'+c.id).join(', ')+'</p>':'')+
    '<h3>Translation worksheet</h3><p>UTF-8 TSV with source, current text and context. Edit the translation column. Keep answers in their original slots and check each response. Keep literal <code>\\n</code> for breaks. Import to review as a batch.</p>'+
    '<div class="row"><select id="scope" class="grow" aria-label="Worksheet scope">'+scopes('story')+'</select><button class="primary" id="tsv">Download TSV</button></div>'+
    '<p class="muted">Edits live in memory only. Save JSON before closing. Keep exports local with ROM-derived files.</p>');
  $('savePatch').onclick=()=>download('dialoguelab.json',JSON.stringify(patch,null,2)+'\n','application/json');
  $('tsv').onclick=()=>{
    const group=scope($('scope').value);
    if (!group.length) return;
    const text=Lab.worksheet(data,group,value,i=>sites(i).map(({b,cue,label})=>
      [bookType(b),'p'+b.pid,cue.step!=null?'step '+cue.step:'line '+cue.line,
        cue.route>=0?'answer '+(cue.route+1):'',label].filter(Boolean).join(' ')).join(' | '));
    download('dialoguelab.tsv',text,'text/tab-separated-values;charset=utf-8');
  };
}
function help() {
  show('Working in Dialogue Lab','<p><b>Start with a choice.</b> Branches compare answer paths from real callback assignments. Select A or B to focus. Show lead-in for earlier pages. Evidence explains the mapping. Ordinary script views list sites in code order and can include mutually exclusive arms.</p>'+
    '<p><b>Follow a line.</b> Search both languages, a portrait key, procedure or exact #ID. Captions can be styled text. Portraits can depend on game state. Shared means multiple indexed uses of one ID. Copies are separate IDs with the exact same Japanese. Review before syncing them.</p>'+
    '<p><b>Edit.</b> Press Apply or click another control to record the current field in memory. Batch edit previews changes and their reach. Undo restores a whole batch. Export JSON before closing. Nothing is sent or automatically written.</p>'+
    '<p><b>Issues.</b> Red checks enforce Japanese tag order, font coverage and bank notation. Amber flags mark answer edits, estimated layout issues, data after END and changed name-entry keys. Callbacks use the answer index. Compare each translated option with its Japanese slot and the response shown in Evidence. Teal blocks in the preview stand for runtime values.</p>'+
    '<p><kbd>/</kbd> Search · <kbd>J</kbd> / <kbd>K</kbd> Move · <kbd>E</kbd> Edit · <kbd>⌘ ↵</kbd> Apply · <kbd>Esc</kbd> Cancel field · <kbd>⌘ Z</kbd> Undo · <kbd>⌘ ⇧ Z</kbd> Redo. Ctrl also works.</p>'+
    '<p class="muted">'+num(data.procedures)+' procedures scanned · '+num(ids.length)+' text IDs · '+num(uses.size)+' IDs in indexed cues · bank '+data.digest.slice(0,12)+'</p>');
}
function history(back) {
  const op=work.travel(back);
  if (op) { refresh(op.changes); notify((back?'Undid ':'Redid ')+op.label); }
}
function click(button) {
  const d=button.dataset, key=button.id;
  if (d.insert!=null) {
    const field=$('editor');
    field.setRangeText(Lab.controls(original(state.id))[+d.insert],field.selectionStart,field.selectionEnd,'end');
    field.focus(); updateEditor(); return;
  }
  if (key==='repair' || key==='reflow') {
    const text=Lab.pack($('editor').value);
    const after=key==='repair'?engine.repair(original(state.id),text):engine.reflow(text,cfg);
    if (!fitsField(after)) return;
    commit(work.plan([[state.id,after]]),key==='repair'?'Repair controls':'Reflow');
    return;
  }
  const hit=d.hit!=null?state.results[+d.hit]:null;
  if (!commitField()) return;
  if (d.follow) {
    state.origin={id:+d.origin,b:state.book,line:+d.from};
    select(+d.follow,books.get(+d.pid),true,true,+d.line); return;
  }
  if (key==='back' && state.origin) {
    const origin=state.origin; state.origin=null;
    select(origin.id,origin.b,true,true,origin.line); return;
  }
  if (d.page) return select(+d.page,state.book||sites(+d.page)[0]?.b||null,false,false,d.line?+d.line:null);
  if (d.other) return select(+d.other,sites(+d.other)[0]?.b||null,true);
  if (d.ref) return select(state.id,books.get(+d.ref),true,true,+d.line);
  if (d.tab) { state.tab=d.tab; state.filter='all'; search(true); return; }
  if (d.filter) { state.filter=d.filter; search(true); return; }
  if (hit) {
    state.origin=null;
    const idx=state.results.findIndex(r=>r.i===hit.i&&r.b===hit.b);
    if (idx>=0) openHit(idx); else select(hit.i,hit.b||sites(hit.i)[0]?.b||null,true);
    return;
  }
  if (d.route!=null) {
    state.route=+d.route;
    const b=state.book;
    const i=b.cues.find(c=>c.route===state.route && c.route>=0)?.id??b.fork.id;
    select(i,b,false,false);
    $('board').querySelector('.fork')?.scrollIntoView({block:'nearest'});
    return;
  }
  switch (key) {
    case 'lead':
      state.lead=!state.lead; board(true); break;
    case 'jp': case 'tail': state[key]=!state[key]; board(); break;
    case 'evidence': evidence(); break;
    case 'prev': case 'next': move(key==='prev'?-1:1); break;
    case 'undo': case 'redo': history(key==='undo'); break;
    case 'more': state.limit+=100; renderResults(); break;
    case 'clear':
      $('who').value=$('search').value=''; state.filter='all'; search(true); break;
    case 'reset': commit(work.plan([[state.id,work.baseline(state.id)]]),'Reset page'); break;
    case 'settings': settings(); break;
    case 'balance': balanceSpeech(); break;
    case 'recover': recoverRecords(); break;
    case 'help': help(); break;
    case 'batch': batch(); break;
    case 'changes': review(work.patch().changes,'My edits',true); break;
    case 'sync': review(work.plan(twins(state.id).map(i=>[i,value(state.id)])),'Sync from #'+state.id); break;
    case 'import': $('file').click(); break;
    case 'export': exportDialog(); break;
  }
}
document.addEventListener('click',e=>{
  const button=e.target.closest('button');
  if (button && !button.closest('dialog')) click(button);
});
$('close').onclick=hide;
$('file').onchange=async()=>{
  const file=$('file').files[0];
  if (!file) return;
  $('file').value='';
  try {
    if (file.size>24*1024*1024) throw Error('File exceeds 24 MB');
    review(work.read(await file.text()),'Import changes');
  } catch(err) { show('Import canceled','<p>'+esc(err.message)+'</p><p>No imported edits applied.</p>'); }
};
$('search').oninput=()=>search(true);
$('who').onchange=()=>search(true);
document.addEventListener('keydown',e=>{
  if ($('modal').open || e.isComposing) return;
  const key=e.key.toLowerCase(), mod=e.metaKey||e.ctrlKey;
  if (e.target===$('editor')) {
    if (key==='enter'&&mod) { e.preventDefault(); commitField(); }
    if (key==='escape') { $('editor').value=Lab.unpack(value(state.id)); updateEditor(); $('editor').blur(); }
    return;
  }
  if (e.target===$('search') && key==='enter') { if (!commitField()) return; openHit(0);$('board').focus();return; }
  if (['INPUT','SELECT','TEXTAREA'].includes(e.target.tagName)) return;
  if (key==='z'&&mod) { e.preventDefault(); if (commitField()) history(!e.shiftKey); return; }
  if (mod||e.altKey) return;
  if (key==='/') { e.preventDefault(); $('search').select(); }
  if (key==='e') { e.preventDefault(); $('editor').focus(); }
  if (key==='j'||key==='k') { if (commitField()) move(key==='j'?1:-1); }
  if (key==='?') help();
});
window.addEventListener('beforeunload',e=>{
  if (work.edits.size || Lab.pack($('editor').value)!==value(state.id)) { e.preventDefault(); e.returnValue=''; }
});
actions(); search(true); board(true); inspector();
})();
