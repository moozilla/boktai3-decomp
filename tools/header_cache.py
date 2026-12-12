"""Content keys for the project's literal, quoted C includes.

Follow even inactive includes (an overestimate). Re-resolve every quoted name
on the next run so creating a closer file shadows the old header immediately.
Only save a key if the compiler's own dependency list agrees that we hashed
every input. Unknown directives or missing dependencies disable the fast path.
"""
import hashlib
import os
from pathlib import Path
import re
import shlex


# Do not try to expand C macros here. Include directives with interleaved
# comments, digraphs, angle brackets, etc. take the slow path.
_DIRECTIVE = re.compile(rb'#[ \t]*include[ \t]*"([a-zA-Z0-9_./+-]+)"')
_UNSAFE = re.compile(rb'#[ \t\f\v]*(?:include|import|embed|/|\\)|%:|\?\?[=/]|'
                     rb'__has_(?:include|embed)|__(?:TIME|DATE|TIMESTAMP)__')


class Headers:
    """One build's search path and shared, immutable header contents."""

    def __init__(self, root, directories, forced=()):
        self.root = os.path.abspath(root)
        self.directories = tuple(os.path.join(self.root, d) for d in directories)
        self.forced = tuple(os.path.join(self.root, f) for f in forced)
        self.resolved = {}
        self.files = {}

    def _resolve(self, parent, name):
        pair = parent, name
        if pair not in self.resolved:
            for directory in (parent, *self.directories):
                path = os.path.normpath(os.path.join(directory, name))
                if os.path.isfile(path):
                    self.resolved[pair] = path
                    break
            else:
                raise FileNotFoundError(name)
        return self.resolved[pair]

    def _includes(self, path, text):
        if b'\\' in text:
            text = re.sub(rb'\\[ \t]*\r?\n', b'', text)
        if _UNSAFE.search(_DIRECTIVE.sub(b'', text)):
            raise ValueError('non-literal dependency')
        parent = os.path.dirname(path)
        return tuple(self._resolve(parent, name.decode()) for name in _DIRECTIVE.findall(text))

    def inputs(self, source, text):
        """Return a conservative path -> digest map, or None to always compile."""
        path = os.path.normpath(os.path.join(self.root, source))
        files = {path: hashlib.sha256(text).digest()}
        try:
            pending = [*self.forced, *self._includes(path, text)]
            while pending:
                header = pending.pop()
                if header in files:
                    continue
                if header not in self.files:
                    data = Path(header).read_bytes()
                    self.files[header] = hashlib.sha256(data).digest(), self._includes(header, data)
                files[header], nested = self.files[header]
                pending.extend(nested)
        except (OSError, ValueError):
            return None
        return files

    def key(self, inputs, context):
        """Keep keys relocatable when a worker copies the build cache."""
        if not inputs:
            return None
        digest = hashlib.sha256(context)
        for path, data in sorted(inputs.items()):
            digest.update(os.fsencode(os.path.relpath(path, self.root)) + b'\0' + data)
        return digest.hexdigest()

    def verified(self, inputs, depfile):
        """The actual compiler can veto any key, including a missing .d file."""
        if not inputs:
            return False
        try:
            target, sep, files = Path(depfile).read_text().partition(':')
            if not sep or target != 'unit':
                return False
            names = shlex.split(files.replace('\\\n', ' ').replace('$$', '$'))
            return bool(names) and all(
                os.path.normpath(os.path.join(self.root, name)) in inputs for name in names)
        except (OSError, ValueError):
            return False
