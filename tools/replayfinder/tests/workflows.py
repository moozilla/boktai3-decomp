"""Test CLI wiring and selectors. Never run any generated commands."""
import json
from pathlib import Path
import re
import shlex
import subprocess
import sys
import tempfile

tool = Path(__file__).resolve().parents[1]
root = Path(sys.argv[1]) if len(sys.argv) > 1 else tool.parents[1]
scratch = Path(sys.argv[2]) if len(sys.argv) > 2 else root / 'build'

sys.path.insert(0,str(tool))
import catalog

def node(args, obj):
    return subprocess.run(['node', *args], input=json.dumps(obj),
                          text=True, capture_output=True)

ids=list(catalog.summary(root/'coverage/SUMMARY.md'))
js="""const F=require(require('node:path').resolve(process.argv[1],'engine.js'));
const rows=JSON.parse(require('node:fs').readFileSync(0,'utf8')).map(id=>({id}));
console.log(JSON.stringify([...rows.map(r=>F.command([r])),F.command(rows)]));"""
out=node(['-e',js,str(tool)],ids)
assert out.returncode==0
commands=json.loads(out.stdout)
assert len(commands)==len(ids)+1
for i,cmd in enumerate(commands):
    args=shlex.split(cmd)
    assert args[:6]==['nice','build/venv/bin/python','tools/portcov/rebuild.py','-j1','--entry-only','--only']
    assert args[7:]==['--digest','build/portcov/replayfinder-digest.json']
    if i<len(ids):
        assert args[6]=='^(?:'+ids[i].replace('.','\\.')+')$'
    else:
        selector=re.compile(args[6])
        assert all(selector.search(r) and not selector.search(r+'/unselected') for r in ids)
print(len(ids),'anchored selectors and combined Python regex passed')
r={'id':'staged/TEST','kind':'staged-on-both','rom':'match','end':7,'traces':1,'status':'pass',
   'credit':'yes: outcome:staged-task-v1','observer':{'samples':[{'tick':3}]},
   'path':'tools/testbench/smoke.mjs','setup':{'actor':'TEST','staged':True}}
f={'name':'Probe','addr':'08001000','file':'src/demo.c','size':4,'trace':0x08001000,'hits':[0],
   'witness':0,'close':3,'kind':r['kind']}
g={'name':'Unseen','addr':'08001004','file':'src/demo.c','size':4,'hits':[],'kind':'none'}
data={'functions':[f,g],'recipes':[r],'ram':{},'shims':[]}
digest={r['id']:{'status':'pass','kind':r['kind'],'firstTicks':[[f['trace'],2]],'polls':8,
                 'rom':{'projection':'portcov-v3','status':'match','through':7,'entries':[f['trace']],
                        'reviewed':['outcome:staged-task-v1'],'control':{'status':'match','outcome':'fails'},'close':3}}}
def cli(action, **kw):
    opts=dict(action=action,json=True,limit=2,**kw)
    out=node([str(tool/'cli.js'),json.dumps(opts)],data)
    if not out.stdout: raise RuntimeError(out.stderr.splitlines()[-1])
    return out.returncode,json.loads(out.stdout)

bad=[]
def expect(label, condition):
    print('PASS' if condition else 'FAIL',label)
    if not condition: bad.append(label)

code,info=cli('find',query=f['name'])
expect('staged setup and observer exposed in find JSON',code==0 and info['setup'].get('observer')==r['observer']
       and info['setup']['setup']['staged'])
# Keep all temporary JSON under build/ or an explicit local output directory.
with tempfile.TemporaryDirectory(dir=scratch) as tmp:
    manifest=Path(tmp)/'plan.json'
    result=Path(tmp)/'result.json'
    for name in ['Probe','Unseen']:
        code,plan=cli('plan',targets=[name],policy='paired',objective='polls',budget=0)
        assert code==0
        manifest.write_text(json.dumps(plan))
        result.write_text(json.dumps(digest if name=='Probe' else {}))
        status, report=cli('compare',manifest=str(manifest),result=str(result))
        if name=='Probe':
            expect('valid staged plan round trip',status==0 and report[0]['checks'][0]['status']=='both')
        else:
            expect('no eligible runs cannot produce a passing CLI comparison',status!=0)
    # Exercise the actual Python front end with a small synthetic catalog.
    from replayfinder import generate
    snapshot = Path(tmp) / 'snapshot.html'
    data['digest'] = catalog.compact_digest(digest)
    generate(json.dumps(data).encode(), snapshot)
    cmd = [sys.executable, '-B', str(tool / 'replayfinder.py'), '--snapshot', str(snapshot)]
    info = json.loads(subprocess.check_output([*cmd, 'find', 'Probe', '--json']))
    expect('compact digest retains review and timing', info['hits'][0]['first'] == 2)
    data['digest'][r['id']]['rom']['control']['outcome'] = 'holds'
    generate(json.dumps(data).encode(), snapshot)
    dest = Path(tmp) / 'existing.html'
    dest.write_text('previous')
    broken = subprocess.run([*cmd, 'build', str(dest)], capture_output=True, text=True)
    expect('failed validation preserves previous output', broken.returncode != 0
           and 'reviewed interval' in broken.stderr and dest.read_text() == 'previous')
sys.exit(bool(bad))
