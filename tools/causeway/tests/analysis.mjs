// Exhaustive small cases with independent, uncompressed oracles.
import assert from 'node:assert/strict';
import { measure, sample, diffColumns, separators, timingRule, classify } from '../analysis.mjs';

const pack = a => a.flatMap((v,i) => i===0 || v!==a[i-1] ? [i,v] : []);
const sequences = Array.from({length:81},(_,n)=>Array.from({length:4},(_,i)=>[null,0,1][Math.floor(n/3**i)%3]));
for (const a of sequences) {
  const c=pack(a);
  for(let i=0;i<4;i++) assert.equal(sample(c,i),a[i]);
  const nums=a.filter(v=>v!==null);
  const path=a.filter((v,i)=>!i||v!==a[i-1]);
  const oracle={min:nums.length?Math.min(...nums):null,max:nums.length?Math.max(...nums):null,
    end:a[3],first:a.includes(1)?a.indexOf(1):null,duration:a.slice(1).filter(v=>v===1).length,
    entries:a.slice(1).filter((v,i)=>v===1&&a[i]!==1).length,changes:path.length-1,path};
  for(const [op,value] of Object.entries(oracle)) assert.deepEqual(measure(c,{op,value:1},3),value);
  for(const b of sequences){
    const delta=[0,1,2,3].filter(t=>a[t]!==b[t]);
    assert.deepEqual(diffColumns(c,pack(b),3),{first:delta.at(0)??null,last:delta.at(-1)??null,count:delta.length});
  }
}
console.log('PASS 81 dense traces with missing data, 648 measures, 6561 ordered comparisons');
const coords=[[0,0],[1,0],[2,0],[0,1],[1,1],[2,1]];
const grid=coords.map((_,i)=>i);
const plan={frames:3,x:{values:[0,1,2]},y:{values:[0,1]},watch:{Y:'y',X:'x',Missing:'m'},group:[{field:'Y',op:'end'}]};
for(let mask=1;mask<64;mask++){
  const expected=grid.filter(i=>mask>>i&1);
  const cols=grid.flatMap(i=>[[0,0,0,mask>>i&1],[0,coords[i][0],coords[i][1],0],[0,null,0,i]]);
  const book={plan,grid,columns:cols.map(pack),runs:grid.map(i=>({trace:[3*i,3*i+1,3*i+2],events:[]}))};
  const bucket=classify(book).buckets.find(b=>b.key==='[1]');
  assert.deepEqual(bucket.cells,expected);
  let area=0;
  for(const [x0,y0] of coords) for(const [x1,y1] of coords){
    const rect=grid.filter(i=>{const [x,y]=coords[i];return x>=x0&&x<=x1&&y>=y0&&y<=y1});
    if(rect.every(i=>expected.includes(i)))area=Math.max(area,rect.length);
  }
  assert.equal(bucket.area,area);
  const rule=timingRule(book,bucket);
  const covered=grid.filter(i=>rule.terms.every(({axis,lo,hi})=>{
    const [x,y]=coords[i], v={x,y,'x+y':x+y,'x-y':x-y}[axis];
    return lo<=v&&v<=hi;
  }));
  assert(expected.every(i=>covered.includes(i)));
  assert.equal(covered.length-expected.length,rule.extra);
  const signals=separators(book,bucket);
  for (const [j,name] of Object.keys(plan.watch).entries()){
    const outside=grid.filter(i=>!expected.includes(i));
    const t=outside.length?[0,1,2,3].find(t=>{
      const values=grid.map(i=>cols[3*i+j][t]);
      return !values.includes(null)&&expected.every(i=>outside.every(k=>values[k]!==values[i]));
    }):undefined;
    assert.equal(signals.find(s=>s.field===name)?.t,t);
  }
}
console.log('PASS 63 nonempty 3×2 groups, dense separators and largest blocks, rule coverage and extras');
const signature=(combo,mode)=>[measure(pack(combo),{op:'max'},3),measure(pack(mode),{op:'entries',value:3},3)];
assert.deepEqual(signature([0,0,1,2],[0,3,3,3]),[2,1]);
assert.deepEqual(signature([2,0,0,0],[3,0,3,3]),[2,1]);
assert.deepEqual(diffColumns(pack([0,0,0,0]),pack([0,1,1,0]),3),{first:1,last:2,count:2});
console.log('PASS two different histories share [2,1], temporary movement can have zero endpoint delta');
