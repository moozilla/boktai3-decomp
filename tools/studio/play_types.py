"""Small live schemas measured from the real headers by the stock ARM compiler.

Offsets and widths come from agbcc, never from the machine running Studio.
Unknown padding is omitted; tentative field names retain the headers' meaning.
"""
import hashlib
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
HEADERS = ('engine.h', 'player.h', 'scene_vec.h', 'contact_position.h',
           'scene_actor_registry.h', 'state_actor.h', 'game_state.h',
           'script_virtual_machine.h', 'display_animation.h', 'render.h')
TYPES = {'Task', 'Player', 'SceneVec', 'ContactPosition', 'SceneActorRegistryActor',
         'StateActor', 'StateActorPos', 'GameState', 'ScriptVm', 'DisplaySequenceSprite',
         'CameraRenderState', 'CameraPosition'}


def declarations(text):
    """Top-level declarations only; nested anonymous records stay opaque."""
    text = re.sub(r'/\*.*?\*/|//[^\n]*', '', text, flags=re.S)
    start = text.find('{') + 1
    depth, current, out = 0, '', []
    for c in text[start:]:
        if c == '{':
            depth += 1
        elif c == '}':
            if depth == 0:
                break
            depth -= 1
        if c == ';' and depth == 0:
            out.append(current.strip())
            current = ''
        else:
            current += c
    return out


def field_kind(decl, name):
    """Conservative decoding: unrecognized declarations are byte strings."""
    pointer = bool(re.search(r'\(\s*\*\s*' + re.escape(name) + r'\b', decl))
    parts = decl.split(',')
    part = next((p for p in parts if re.search(r'\b' + re.escape(name) + r'\b', p)), decl)
    pointer |= bool(re.search(r'\*\s*' + re.escape(name) + r'\b', part))
    array = bool(re.search(r'\b' + re.escape(name) + r'\s*\[', part))
    primitive = re.match(r'\s*(?:const\s+)?([us](?:8|16|32)|s32|u32|int|unsigned)\b', decl)
    nested = re.match(r'\s*(?:const\s+)?struct\s+(\w+)\b', decl)
    if pointer and not array:
        return {'kind': 'pointer', 'type': 'pointer'}
    if nested and not array:
        return {'kind': 'struct', 'type': nested[1]}
    if primitive and not array:
        return {'kind': 'integer', 'type': primitive[1], 'signed': primitive[1].startswith('s') or primitive[1] == 'int'}
    return {'kind': 'bytes', 'type': 'bytes'}


def load():
    import build as buildtool
    sys.path.insert(0, str(ROOT / 'tools' / 'scope'))
    from structure import struct_members
    # Included headers can affect layout too. The cache belongs to this checkout.
    key = hashlib.sha256(b''.join(p.read_bytes() for p in sorted((ROOT / 'include').rglob('*.h')))).hexdigest()
    cache = ROOT / 'build' / 'studio' / 'play-types.json'
    try:
        saved = json.loads(cache.read_text())
        if saved['key'] == key:
            return saved['types']
    except (OSError, ValueError, KeyError):
        pass
    out = {}
    for header in HEADERS:
        text = (ROOT / 'include' / header).read_text()
        for tag, members in struct_members(text).items():
            if tag not in TYPES or tag in out:
                continue
            definition = re.search(r'^struct\s+' + tag + r'\s*\{', text, re.M)
            decls = declarations(text[definition.start():])
            vals = ', '.join(f'(unsigned)&((struct {tag} *)0)->{m}, sizeof(((struct {tag} *)0)->{m})' for m in members)
            source = f'#include "{header}"\nconst unsigned play_layout[] = {{sizeof(struct {tag}), {vals}}};\n'
            cpp = subprocess.run(buildtool.CPP + ['-P', '-nostdinc', '-undef', '-I', 'include', '-'],
                                 input=source, text=True, capture_output=True, cwd=ROOT, timeout=15)
            if cpp.returncode:
                raise RuntimeError(f'Cannot preprocess live type {tag}: {cpp.stderr[-500:]}')
            compiled = subprocess.run([buildtool.AGBCC] + buildtool.CFLAGS + ['-o', '-'], input=cpp.stdout,
                                      text=True, capture_output=True, cwd=ROOT, timeout=15)
            block = re.search(r'play_layout:\n((?:\s*\.word\s+-?(?:0x[0-9a-fA-F]+|\d+)\n)+)', compiled.stdout)
            if compiled.returncode or not block:
                raise RuntimeError(f'Cannot measure live type {tag}: {compiled.stderr[-500:]}')
            words = [int(v, 0) & 0xFFFFFFFF for v in re.findall(r'\.word\s+(-?(?:0x[0-9a-fA-F]+|\d+))', block[1])]
            fields = []
            for i, name in enumerate(members):
                if re.match(r'(?:unk|unknown|pad)', name, re.I):
                    continue
                decl = next((d for d in decls if re.search(r'\b' + re.escape(name) + r'\b', d)), '')
                fields.append(dict(name=name, offset=words[1 + 2 * i], size=words[2 + 2 * i], **field_kind(decl, name)))
            out[tag] = {'size': words[0], 'header': 'include/' + header, 'fields': fields}
    cache.parent.mkdir(parents=True, exist_ok=True)
    cache.write_text(json.dumps({'key': key, 'types': out}))
    return out
