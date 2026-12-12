// Run the packaged scripts against a small, dependency-free DOM surface.
// This checks event handlers and generated markup, not browser rendering.
'use strict';
const vm=require('node:vm'),fs=require('node:fs'),assert=require('node:assert/strict');
const html=fs.readFileSync(process.argv[2]||0,'utf8'), scripts=Array.from(html.matchAll(/<script[^>]*>([\s\S]*?)<\/script>/g),m=>m[1]);
const doc={},handlers={};
let fills=0;
class El {
  constructor(tag='div',attrs='') {
    this.tagName=tag.toUpperCase();this.dataset={};this.value='';this.children=[];this.scrollTop=0;
    for(const pair of attrs.matchAll(/([\w-]+)="([^"]*)"/g)){
      if(pair[1].startsWith('data-'))this.dataset[pair[1].slice(5)]=pair[2];else this[pair[1]]=pair[2];
    }
    this.classList={toggle:()=>{}};
    if(this.id)doc[this.id]=this;
  }
  set innerHTML(h) {
    assert(!h.includes('[object Object]')); this.html=h;this.children=[];
    for(const m of h.matchAll(/<(\w+)([^>]*)>/g)) {
      const el=new El(m[1],m[2]); this.children.push(el);
    }
    for(const el of this.children.filter(x=>x.tagName==='SELECT')){
      const options=h.split('id="'+el.id+'"')[1].split('</select>')[0];
      const sel=options.match(/<option value="([^"]*)" selected>([^<]*)/)||options.match(/<option value="([^"]*)"[^>]*>([^<]*)/);
      if(sel){el.value=sel[1];el.selectedOptions=[{textContent:sel[2]}];}
    }
  }
  get innerHTML(){return this.html;}
  closest(n){return this.tagName===n.toUpperCase()?this:null;}
  querySelector(){return null;}
  querySelectorAll(s){return this.children.filter(x=>x.tagName===s.toUpperCase());}
  getContext(){return {fillRect(){fills++;}};}
  showModal(){this.open=true;}
  close(){this.open=false;}
  focus(){}
  select(){}
  blur(){}
  reportValidity(){return true;}
  insertAdjacentHTML(k,h){this.innerHTML=this.innerHTML+h;}
}
let root=new El();root.innerHTML=html.split('<script')[0];doc.data={textContent:scripts[0]};
const document={getElementById:id=>doc[id]||null,addEventListener:(key,f)=>handlers[key]=f};
const ctx=vm.createContext({console,atob,window:{addEventListener:()=>{}},document,setTimeout:()=>{},clearTimeout:()=>{}});
vm.runInContext(scripts[1],ctx);vm.runInContext(scripts[2],ctx);
function click(id){assert(doc[id],id);handlers.click({target:doc[id]});}
function press(key,value){handlers.click({target:new El('button','data-'+key+'="'+value+'"')});}
function assertContains(id,s){assert(doc[id].innerHTML.includes(s),id+' missing '+s);}
function type(s){doc.editor.value=s;doc.editor.oninput();}
function find(i){doc.search.value='#'+i;doc.search.oninput();press('hit',0);assertContains('inspector','Page #'+i);}

const data=JSON.parse(scripts[0]);
function choose(container,attrs) {
  const button=doc[container].children.find(el=>el.tagName==='BUTTON' &&
    Object.entries(attrs).every(([k,v])=>el.dataset[k]===String(v)));
  assert(button,'Missing '+JSON.stringify(attrs));
  handlers.click({target:button});
}
function selected(id,line) {
  const active=doc.board.children.filter(el=>el.class?.split(' ').includes('current'));
  assert.equal(active.length,1);
  assert.equal(active[0].dataset.page,String(id));
  assert.equal(active[0].dataset.line,String(line));
  click('evidence');
  assertContains('content','GCX line '+line+' ·');
  doc.close.onclick();
}

assert(fills>2);
assertContains('heading','Cutscene 036');
choose('board',{route:1});
assertContains('inspector','Page #6231');
assert(!doc.board.innerHTML.includes('data-page="6208"'));
choose('board',{route:-1});
press('tab','bank');
find(2128);
choose('inspector',{ref:1005,line:29});
selected(2128,29);
choose('board',{page:2132,line:23});
click('next');
selected(2128,29);
click('prev');
selected(2132,23);
choose('board',{page:2132,line:29});
click('next');
selected(2132,29);
click('tail');
click('next');
selected(2133,29);
click('tail');
find(2151);
choose('inspector',{ref:1006,line:62});
click('next');
selected(2151,66);
click('next');
selected(2125,76);
click('prev');
selected(2151,66);
type(doc.editor.value+'!');
click('commit');
selected(2151,66);
assert.equal(doc.changes.textContent,'1 changed');
choose('inspector',{ref:1006,line:62});
assert(doc.editor.value.endsWith('!'));
click('undo');
assert.equal(doc.changes.textContent,'No edits');
click('redo');
assert.equal(doc.changes.textContent,'1 changed');
click('undo');

find(3992);
assertContains('board','Cancel paths are omitted');
const reply=doc.board.children.find(el=>el.dataset.follow==='3994');
assert(reply);
handlers.click({target:reply});
selected(3994,+reply.dataset.line);
click('back');
selected(3992,+reply.dataset.from);

// Changed labels need review even when controls, encoded text and layout fit.
find(6206);
assertContains('answerSlots','Callback 3311');
assertContains('answerSlots','0 → step 14 → #6208');
assertContains('answerSlots','1 → step 28 → #6231');
const prompt=doc.editor.value;
const options=Array.from(prompt.matchAll(/<ALTER>(.*?)<\/ALTER>/g),m=>m[1]);
assert.equal(options.length,2);
assert(!doc.answerSlots.innerHTML.includes('Answer swap detected'));
type(prompt.replace(/<ALTER>.*?<\/ALTER>/,'<ALTER>New & safe</ALTER>'));
assertContains('answerSlots','Answer text changed');
assertContains('answerSlots','New &amp; safe');
type(prompt.replace(/<ALTER>.*?<\/ALTER>/g,()=>'<ALTER>'+options.pop()+'</ALTER>'));
assertContains('answerSlots','Answer swap detected against starting text');
assertContains('answerSlots','Valid formatting cannot confirm meaning');
assertContains('answerSlots','0 · A');
assertContains('answerSlots','1 · B');
assertContains('answerSlots','Japanese');
assertContains('answerSlots','Current');
assertContains('validation','verify each response by slot');
click('export');
assertContains('content','Review answer order');
assertContains('content','Answer swap detected · #6206');
assertContains('content','0 blocking');
assertContains('content','Download patch JSON');
doc.close.onclick();
click('changes');
assertContains('diffs','Answer swap detected');
doc.close.onclick();
click('undo');
assert(!doc.answerSlots.innerHTML.includes('Answer swap detected'));
assert.equal(doc.changes.textContent,'No edits');

// A visible newline occupies two bank characters. Don't throw, navigate
// away, or lose the edit if the escaped text overflows the limit.
const over='A'.repeat(8190)+'\nB';
type(over);
click('export');
assert(!doc.modal.open);
assert.equal(doc.editor.value,over);
assert(doc.notice.textContent.includes('8192'));
assert.equal(doc.changes.textContent,'No edits');
click('next');
assert.equal(doc.editor.value,over);
handlers.keydown({target:doc.editor,key:'Escape'});
assert.equal(doc.editor.value,prompt);
type(over.slice(1));
click('commit');
assert.equal(doc.changes.textContent,'1 changed');
click('undo');
assert.equal(doc.editor.value,prompt);

find(6199);
type(data.source[6199]+'OK');
assertContains('validation','after END');
assert.equal(doc.widths.textContent,'Cells  0');
click('export');
assertContains('content','Save draft JSON');
doc.close.onclick();
click('undo');
find(9516);
type('A');
assertContains('validation','two bytes');
click('commit');
click('undo');
for (const tag of ['<LABEL>', '<LABEL=NONE>']) {
  const id=Object.keys(data.source).find(i=>data.source[i].includes(tag) &&
    /<LABEL(?:=NONE)?>[^<]+<\/LABEL>/.test(data.source[i]));
  find(id);
  assertContains('inspector','Caption');
}
click('clear');
doc.who.value=data.source[6206].match(/<LABEL=([^>]+)>/)[1];
doc.who.onchange();
click('batch');
assert.equal(doc.scope.value,'hits');
doc.close.onclick();
console.log('Offline navigation, references, editing and advisories passed');
