/* Run through test_dialoguelab.py. The corpus is supplied on stdin at test time. */
'use strict';
const assert=require('node:assert/strict');
const Lab=require('./engine.js');
const data=JSON.parse(require('node:fs').readFileSync(0,'utf8'));
const work=Lab.workspace(data), engine=Lab.engine(data.cmap);
const ids=Object.keys(data.source).map(Number);
const dialogue=new Set(data.books.flatMap(b=>b.cues.flatMap(c=>c.ids)));
for (const [n,[original,edit,valid]] of (data.examples||[]).entries()) {
  const result=engine.check(original,edit);
  assert.equal(result.errors.length===0,valid,'edit case '+n+' '+result.errors.join(', '));
}

// Menu and message windows use different tag scanners. Test both the
// same-line offset and the explicit newline that resets the menu scanner.
const label=Lab.controls(data.source[6206]).slice(0,2).join('');
const answers=' <ALTER>A</ALTER> <ALTER>B</ALTER>';
const shifted=engine.check(data.source[6206],label+answers);
assert.deepEqual(shifted.errors,[]);
assert.deepEqual(shifted.choices.map(c=>c.x),[3,5]);
assert(shifted.warnings.some(w=>w.includes('cursor')));
const reset=engine.check(data.source[6206],label+'Q\\n'+answers);
assert.deepEqual(reset.choices.map(c=>[c.x,c.y]),[[1,1],[3,1]]);
assert.deepEqual(reset.errors,[]);
assert.deepEqual(reset.warnings,['Answer text changed · verify each response by slot']);
const menuText=(...xs)=>xs.map(x=>'<ALTER>'+x+'</ALTER>').join(' ');
const start=menuText('A','B','C'), choice=menuText('1','2','3');
assert.equal(Lab.answerReview(start,choice,'Prompt '+choice).warning,'');
assert.equal(Lab.answerReview(start,choice,menuText('B','A','C')).warning,
  'Answer swap detected against Japanese');
assert.equal(Lab.answerReview(start,choice,menuText('1','3','2')).warning,
  'Answer swap detected against starting text');
assert.equal(Lab.answerReview(start,choice,menuText('1','D','D')).warning,'Repeated answer labels');
assert.equal(Lab.answerReview(start,choice,menuText('2','D','3')).warning,
  'An answer label appears in another slot');
assert.equal(Lab.answerReview(start,choice,menuText('X','D','Z')).warning,'Answer text changed');
const dynamicMenu=menuText('<EXTEND=0>A','<EXTEND=1>B');
const movedText=menuText('<EXTEND=0>B','<EXTEND=1>A');
const swappedWords=engine.check(dynamicMenu,movedText);
assert.deepEqual(swappedWords.errors,[]);
assert.equal(swappedWords.answers.warning,'Answer swap detected in literal text');
assert.equal(Lab.answerReview(start,choice,menuText(' 1','2','3')).warning,'Answer text changed');
const swaps=[];
for (const i of ids) {
  const initial=work.baseline(i);
  const labels=Array.from(initial.matchAll(/<ALTER>(.*?)<\/ALTER>/g),m=>m[1]);
  if (labels.length<2 || labels[0].trim()===labels[1].trim()) continue;
  [labels[0],labels[1]]=[labels[1],labels[0]];
  let n=0;
  const swapped=initial.replace(/<ALTER>.*?<\/ALTER>/g,()=>'<ALTER>'+labels[n++]+'</ALTER>');
  const check=engine.check(data.source[i],swapped,Lab.profile,dialogue.has(i),initial);
  if (check.errors.length) continue;
  assert.equal(check.answers.warning,'Answer swap detected against starting text');
  assert(check.warnings.some(w=>w.includes('Answer swap detected')));
  swaps.push(i);
}

const anomalies=ids.filter(i=>{
  const tags=Lab.controls(data.source[i]);
  return tags.filter(t=>t.startsWith('<LABEL')).length!==tags.filter(t=>t==='</LABEL>').length;
});
assert.deepEqual(anomalies,[10,3942,4000,5593]);
for (const i of anomalies)
  assert(engine.check(data.source[i],data.source[i]).warnings.some(w=>w.includes('unbalanced')));
const opaque='A<END>BC';
const playback=engine.check(opaque,opaque);
assert(playback.warnings.some(w=>w.includes('END')));
assert.deepEqual(playback.widths,[1]);
assert.equal(playback.bytes,opaque.length);
for (const id of [229,230,231]) {
  const s=data.source[id], parsed=engine.check(s,s);
  assert.equal(parsed.used,0);
  assert.equal(parsed.choices.length,Lab.options(s).length);
}
const named='a\\nb\\n'+'x'.repeat(18)+'<NAME>!';
const full=engine.check(named,named);
assert.deepEqual(full.widths,[1,1,28,1]);
assert(full.warnings.length);
const edge='x'.repeat(27)+'<NAME>';
assert.deepEqual(engine.check(edge,edge).widths,[27,10]);
assert.deepEqual(engine.check(edge,edge,{...Lab.profile,name:7}).widths,[27,7]);
const wide='x'.repeat(27)+'あ';
const fit=engine.check(wide,wide);
assert.deepEqual(fit.widths,[27,2]);
assert.equal(fit.bytes,29);
const literal='A\\\\name B';
assert.equal(engine.reflow(literal),literal);
assert.deepEqual(engine.balance([literal+' C D','E'],{...Lab.profile,cols:8,rows:1}),
  [literal,'C D E']);
const separate=Lab.workspace({digest:'test',source:{1:'A',2:'A'},target:{}});
separate.commit(separate.plan([[1,'B']]),'one');
assert.equal(separate.value(1),'B');
assert.equal(separate.value(2),'A');
assert.equal(separate.patch().changes.length,1);
separate.travel();
assert.equal(separate.edits.size,0);

const rejected=[],layout=[],lengths={},fixes=[],recoveries=[];
let balanceCount=0,changed=0;
for (const i of ids) {
  const source=data.source[i], text=work.value(i);
  assert.equal(Lab.pack(Lab.unpack(text)),text,'textarea '+i);
  assert.deepEqual(engine.check(source,source).errors,[],'original '+i);
  const check=engine.check(source,text,Lab.profile,dialogue.has(i),work.baseline(i));
  if (check.warnings.length) layout.push(i);
  if (check.errors.length) {
    rejected.push(i);
    const fixed=engine.repair(source,text);
    if (fixed!==text) {
      assert.deepEqual(engine.check(source,fixed).errors,[]);
      fixes.push(i);
    }
    if (text.includes('$')) {
      let split;
      try { split=engine.splitRecords(i,data.source,work.value); } catch { continue; }
      recoveries.push(i);
      for (const [k,after] of split) {
        assert(data.source[k]!==undefined);
        assert.equal(after.includes('$'),false);
        assert.deepEqual(engine.check(data.source[k],after).errors,[]);
      }
    }
  } else lengths[i]=check.bytes;
  if (dialogue.has(i)) {
    const result=engine.reflow(text);
    assert.deepEqual(Lab.controls(result),Lab.controls(text));
    assert.equal(Lab.clean(result).replace(/\s/g,''),Lab.clean(text).replace(/\s/g,''));
  }
}

for (const b of data.books) for (const cue of b.cues) {
  const pages=cue.ids.filter(i=>!Lab.isTail(data.source[i])).map(work.value);
  if (pages.length<2 || pages.slice(1).some(s=>s.includes('<LABEL'))) continue;
  let results;
  try { results=engine.balance(pages); } catch { continue; }
  balanceCount++;
  assert.equal(pages.length,results.length);
  assert.equal(pages.map(Lab.clean).join(' '),results.map(Lab.clean).join(' '));
  for (const [index,result] of results.entries()) {
    assert.deepEqual(Lab.controls(result),Lab.controls(pages[index]));
    const checked=engine.check(pages[index],result);
    assert.equal(checked.errors.length+checked.warnings.length,0);
    if (result!==pages[index]) changed++;
  }
}
if (Object.keys(data.target).length>5000) assert(balanceCount>0);

// The whole real bank survives an unchanged spreadsheet round trip.
const sheet=Lab.worksheet(data,ids,work.value,id=>'#'+id);
assert.equal(Lab.parseTSV(sheet).length,ids.length);
assert.deepEqual(work.read(sheet),[]);
const menu=data.books.find(b=>b.event===36).fork.id;
const source=data.source[menu];
const controls=Lab.controls(source);
assert(controls.includes('<ALTER>'));
assert(engine.check(source,source.replace('<ALTER>','')).errors.length);
assert(engine.check(source,source.replace('<ALTER>','<ALTER>\\n')).errors.length);
assert(engine.check(source,source+'\\x00').errors.length);
assert(engine.check(source,source+'{0100}').errors.length);
assert(engine.check(source,source+'<').errors.length);
assert(engine.check(source,source,{...Lab.profile,cols:5}).warnings.length);
assert.equal(engine.replace(source,'ALTER',''),source);
assert.equal(engine.width('<NAME>',Lab.profile),Lab.profile.name);
assert.equal(engine.width('<VAR=0>',Lab.profile),Lab.profile.value);

const pair=ids.filter(i=>dialogue.has(i)&&data.source[i]===data.source[6221]);
assert(pair.includes(6243));
const changes=work.plan(pair.map(i=>[i,work.value(i)+'!']));
work.commit(changes,'paired edit');
assert.equal(work.edits.size,pair.length);
const patch=work.patch();
work.travel();
assert.equal(work.edits.size,0);
assert.deepEqual(work.read(JSON.stringify(patch)),changes);
work.travel(false);
assert.equal(work.edits.size,pair.length);
assert.deepEqual(work.read(JSON.stringify(patch)),[]);
assert.throws(()=>work.read(JSON.stringify({...patch,base:''})));
assert.throws(()=>work.read(JSON.stringify({...patch,changes:[...patch.changes,...patch.changes]})));
assert.throws(()=>work.plan([[ids.at(-1)+1,'']]));
assert.throws(()=>work.commit(changes,'stale'));
const editedSheet=Lab.worksheet(data,pair,work.value,id=>'#'+id);
const lines=editedSheet.split('\r\n');
lines[1]=lines[1].slice(0,-1)+'!"';
const importChanges=work.read(lines.join('\r\n'));
assert.equal(importChanges.length,1);
work.commit(importChanges,'worksheet edit');
assert.throws(()=>work.read(JSON.stringify(patch)));
const latest=work.value(pair[0]);
assert.equal(work.read(editedSheet).length,0);
assert.equal(work.value(pair[0]),latest);
work.travel();
work.commit(work.plan([[pair[0],work.baseline(pair[0])]]),'reset one');
assert.equal(work.redo.length,0);
assert.equal(work.edits.size,pair.length-1);

process.stdout.write(JSON.stringify({patch,swaps,rejected,layout,lengths,fixes,recoveries,balanceCount,changed}));
