'use strict';
const assert=require('node:assert/strict');
const F=require('../engine.js');
let state=17;
function next() {state=(Math.imul(1664525,state)+1013904223)>>>0;return state>>>16;}
function scenario(n,ms) {
  const functions=Array.from({length:n},(_,j)=>({name:'Test'+j,addr:(0x08001000+4*j).toString(16).padStart(8,'0'),
    size:4,file:'src/test.c',hits:ms.flatMap(([m],i)=>m&(1<<j)?[i]:[])}));
  const recipes=ms.map(([,p],i)=>({id:'auto/r'+i,end:p===null?null:p-1,kind:'play',status:'pass',rom:'match',credit:'no reviewed outcome'}));
  return F.create({functions,recipes,ram:{},shims:[]});
}
function oracle(ms,runs) {
  const union=ms.reduce((u,[m,p])=>runs||p!=null?u|m:u,0);
  let min=Infinity;
  for(let take=0;take<1<<ms.length;take++) {
    let total=0, mask=0;
    ms.forEach(([m,p],i)=>{if(take>>i&1) {mask|=m;total+=runs?1:p??Infinity;}});
    if(mask===union) min=Math.min(min,total);
  }
  return [min,union.toString(2).replaceAll('0','').length];
}
let checks=0;
for(const n of [1,3,6,16]) for(let sample=0;sample<12;sample++) {
  const ms=Array.from({length:6},()=>[next()&((1<<n)-1),next()%6===0?null:2+next()%10]);
  const d=scenario(n,ms);
  for(const runs of [false,true]) {
    const options={objective:runs?'runs':'polls',policy:'entry'};
    const plan=d.plan(d.funcs,options);
    assert.equal(plan.method,'minimum');
    assert.deepEqual([runs?plan.suite.length:plan.polls,plan.covered],oracle(ms,runs));
    const budget=d.plan(d.funcs,{...options,budget:9});
    assert.equal(budget.method,'greedy');
    assert.ok(budget.polls!==null && budget.polls<=9);
    checks++;
  }
}
// Greedy picks the first wide set. Two narrower sets suffice.
const demo=scenario(6,[[15,2],[19,2],[44,2]]);
const exact=demo.plan(demo.funcs,{policy:'entry'}), bounded=demo.plan(demo.funcs,{policy:'entry',budget:4});
assert.equal(exact.covered,6);assert.equal(exact.polls,4);
assert.equal(bounded.method,'greedy');
console.log(checks,'exact minima verified by enumeration and budgets checked.');
console.log('Six-target example with 4 polls. Exact covers',exact.covered,'and budgeted greedy covers',bounded.covered);
