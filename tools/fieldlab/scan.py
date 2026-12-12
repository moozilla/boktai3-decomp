"""Produce newline-delimited observations from libclang's typed syntax trees.

The compiler never links or emits code. The unit of identity is the source
location of a declaration, not the record's tag. In particular two unrelated
private structs named State cannot contribute evidence to each other.
"""
from __future__ import annotations

import glob
import hashlib
import importlib
import json
import math
import os
from pathlib import Path
import subprocess
import sys
import time

FORMAT = 3


def load_clang():
    """Use installed bindings. Permit explicit LLVM paths without shell hooks."""
    prefix = os.environ.get("FIELDLAB_LLVM")
    candidates = [prefix] if prefix else []
    candidates += ["/opt/homebrew/opt/llvm", "/usr/local/opt/llvm"]
    for home in candidates:
        sites = sorted(glob.glob(home + "/lib/python*/site-packages/clang/cindex.py"))
        libraries = [Path(home) / "lib" / name for name in ("libclang.dylib", "libclang.so")]
        lib = next((p for p in libraries if p.is_file()), None)
        if lib and sites:
            sys.path.insert(0, str(Path(sites[-1]).parents[1]))
            c = importlib.import_module("clang.cindex")
            if not c.Config.loaded:
                c.Config.set_library_file(str(lib))
            break
    else:
        try:
            c = importlib.import_module("clang.cindex")
        except ImportError as exc:
            raise RuntimeError("Install matching LLVM Python bindings and libclang, or set FIELDLAB_LLVM") from exc
    if not hasattr(c.Cursor, "binary_operator"):
        raise RuntimeError("Field Lab requires clang.cindex with Cursor.binary_operator (LLVM 19+)")
    return c


def revision(root):
    result = subprocess.run(["git", "-C", str(root), "rev-parse", "HEAD"],
                            text=True, capture_output=True, check=False)
    return result.stdout.strip() if result.returncode == 0 else ""


def project_paths(root):
    return [p.relative_to(root).as_posix() for base, ext in (("src", "*.c"), ("include", "*.h"), ("src", "*.h"))
            for p in sorted((root / base).rglob(ext))]


class Scanner:
    FLAGS = ["-x", "c", "-std=gnu89", "-fsyntax-only", "--target=arm-none-eabi",
             "-mcpu=arm7tdmi", "-Iinclude", "-funsigned-char", "-Wno-everything",
             "-ffreestanding", "-fno-builtin", "-fno-modules"]

    def __init__(self, out):
        self.c = load_clang()
        self.K = self.c.CursorKind
        self.T = self.c.TypeKind
        self.index = self.c.Index.create()
        self.out = out
        self.seen = set()
        self.covered = set()
        self.files = {}
        self.counts = {}
        self.skip = {self.K.TYPE_REF, self.K.PARM_DECL, self.K.INTEGER_LITERAL,
                     self.K.STRING_LITERAL, self.K.CHARACTER_LITERAL, self.K.FLOATING_LITERAL,
                     self.K.DECL_REF_EXPR, self.K.ENUM_DECL, self.K.ANNOTATE_ATTR}
        self.records = {self.K.STRUCT_DECL, self.K.UNION_DECL}
        self.wrap = {self.K.UNEXPOSED_EXPR, self.K.PAREN_EXPR}
        self.array = {self.T.CONSTANTARRAY, self.T.INCOMPLETEARRAY, self.T.VARIABLEARRAY}

    def emit(self, kind, *args):
        self.counts[kind] = self.counts.get(kind, 0) + 1
        self.out.write(json.dumps([kind, *args], ensure_ascii=False, separators=(",", ":")) + "\n")

    def loc(self, loc):
        file = loc.file
        if not file:
            return None
        name = str(file)
        if name not in self.files:
            namepath = os.path.normpath(name)
            if os.path.isabs(namepath):
                namepath = os.path.relpath(namepath)
            self.files[name] = namepath if namepath.startswith(("include/", "src/")) else None
        return self.files[name]

    def key(self, decl):
        if not decl:
            return ""
        loc = decl.location
        path = self.loc(loc)
        return f"{path}:{loc.line}:{loc.column}" if path else ""

    @staticmethod
    def visible_target(path, target):
        # A shared declaration cannot choose a private completion from the first TU.
        return "" if path.startswith("include/") and target.startswith("src/") else target

    def describe(self, typ):
        """Target record, indirection count and outer-to-inner array dimensions."""
        t = typ.get_canonical()
        ptr, shape = 0, []
        while t.kind in self.array:
            shape.append(max(0, t.get_array_size()))
            t = t.element_type
        while t.kind == self.T.POINTER:
            ptr += 1
            t = t.get_pointee().get_canonical()
        if t.kind != self.T.RECORD:
            return "", ptr, shape
        tag = t.get_declaration()
        definition = tag if tag.is_definition() else tag.get_definition()
        return self.key(definition), ptr, shape

    def pointer(self, typ):
        t = typ.get_canonical()
        if t.kind != self.T.POINTER:
            return ""
        target = t.get_pointee().get_canonical()
        if target.kind != self.T.RECORD:
            return ""
        decl = target.get_declaration()
        return self.key(decl if decl.is_definition() else decl.get_definition())

    def argument(self, exp):
        """Recover the pointer type before an implicit conversion to void *."""
        while exp and exp.kind in self.wrap:
            exp = next((child for child in exp.get_children() if child.kind != self.K.TYPE_REF), None)
        # Preserve a written cast as its own observation. The conversion itself
        # is recorded separately, even when the call argument is void *.
        return self.pointer(exp.type) if exp else ""

    def record(self, node):
        if not node.is_definition():
            return
        rid = self.key(node)
        if not rid or ("record", rid) in self.seen:
            return
        size = node.type.get_size()
        if size < 0:
            return
        self.seen.add(("record", rid))
        line = node.location.line
        fields = []
        for field in node.get_children():
            if field.kind in self.records:
                self.record(field)
        # Implicit anonymous members are absent from get_children().
        for field in node.type.get_fields():
            path = self.loc(field.location)
            if not path:
                continue
            pos = field.get_field_offsetof()
            if pos < 0:
                continue
            target, ptr, shape = self.describe(field.type)
            count = math.prod(shape) if shape else 0
            if ptr:
                target = self.visible_target(path, target)
            bits = field.get_bitfield_width() if field.is_bitfield() else 0
            width = ((pos % 8 + bits + 7) // 8 if field.is_bitfield() else max(0, field.type.get_size()))
            spelling = field.type.spelling
            if "(unnamed" in spelling or "(anonymous" in spelling:
                spelling = "anonymous " + ("union" if "union" in spelling else "record")
            # is_anonymous() alone also matches a named field of an unnamed type.
            promoted = target and not ptr and field.location == field.type.get_declaration().location
            member = "" if promoted else field.spelling
            fields.append([member, pos // 8, width, spelling, target, ptr, count,
                           field.location.line, pos % 8, bits, shape, path])
        name = node.spelling if not node.is_anonymous() else ""
        self.emit("record", rid, name, self.loc(node.location), line, size,
                  "union" if node.kind == self.K.UNION_DECL else "struct", fields)

    def function(self, node, path):
        if not node.spelling:
            return
        line = node.location.line
        key = ("fn", path, line, node.spelling)
        if key in self.seen:
            return
        self.seen.add(key)
        sig = []
        for i, param in enumerate(node.get_arguments()):
            tag = self.visible_target(path, self.pointer(param.type))
            if tag:
                sig.append([i, tag])
        result = self.visible_target(path, self.pointer(node.result_type))
        if result:
            sig.append([-1, result])
        static = node.storage_class == self.c.StorageClass.STATIC
        if node.is_definition():
            self.emit("func", node.spelling, path, line, node.extent.end.line, sig, static)
            self.name, self.path = node.spelling, path
            for child in node.get_children():
                if child.kind == self.K.COMPOUND_STMT:
                    self.walk(child)
        elif sig and not static:
            self.emit("prototype", node.spelling, path, line, sig)

    def mark_cast(self, dest, src, loc):
        if not dest or not src:
            return
        original = self.argument(src)
        path = self.loc(loc)
        if original and dest != original and path:
            self.emit("cast", original, dest, path, loc.line, self.name)

    def walk(self, n, mode="R", op=""):
        k, K = n.kind, self.K
        if k in self.skip:
            return
        if k in self.records:
            self.record(n)
            return
        if k == K.CXX_UNARY_EXPR:  # sizeof and alignof do not access a stored value
            return
        children = list(n.get_children())
        if k == K.MEMBER_REF_EXPR:
            ref = n.referenced
            if ref and ref.kind == K.FIELD_DECL and ref.spelling:
                owner = self.key(ref.semantic_parent)
                loc = n.location
                path = self.loc(loc)
                if owner and mode != "via" and path:
                    self.emit("use", owner, ref.spelling, path, loc.line,
                              loc.column, self.name, mode, op, self.path)
            for child in children:
                # A nested record is a path. A pointer used to reach its
                # pointee is itself read, even on the LHS of an assignment.
                direct = child.type.get_canonical().kind == self.T.RECORD
                self.walk(child, "via" if direct else "R")
            return
        if k in self.wrap:
            # Indexed accesses unwrap the base below. A remaining array-to-pointer
            # conversion forms an address, including decay of a row of a matrix.
            for child in children:
                if (mode == "R" and n.type.get_canonical().kind == self.T.POINTER
                        and child.type.get_canonical().kind in self.array):
                    self.walk(child, "A", "decay")
                else:
                    self.walk(child, mode, op)
            return
        if k == K.ARRAY_SUBSCRIPT_EXPR and len(children) == 2:
            base = children[0]
            while base.kind in self.wrap:
                inner = next(base.get_children(), None)
                if not inner:
                    break
                base = inner
            is_array = base.type.get_canonical().kind in self.array
            self.walk(base, mode if is_array else "R", op if is_array else "")
            self.walk(children[1])
            return
        if k in (K.BINARY_OPERATOR, K.COMPOUND_ASSIGNMENT_OPERATOR) and len(children) == 2:
            operation = n.binary_operator.name
            if operation == "Assign" or k == K.COMPOUND_ASSIGNMENT_OPERATOR:
                lhs, rhs = children
                self.walk(lhs, "W" if operation == "Assign" else "M", operation)
                if operation == "Assign":
                    self.mark_cast(self.pointer(lhs.type), rhs, n.location)
                self.walk(rhs)
                return
        if k == K.UNARY_OPERATOR and children:
            tokens = n.get_tokens()
            first = next(tokens, None)
            text = first.spelling if first else ""
            if text not in ("&", "*", "+", "-", "~", "!", "++", "--"):
                for token in tokens:
                    text = token.spelling
            if text in ("++", "--"):
                self.walk(children[0], "M", "step")
            elif text == "&":
                self.walk(children[0], "A", "address")
            else:
                self.walk(children[0])
            return
        if k == K.CALL_EXPR and n.spelling:
            fn = n.referenced
            if fn and fn.kind == K.FUNCTION_DECL and fn.storage_class != self.c.StorageClass.STATIC:
                for i, a in enumerate(n.get_arguments()):
                    if a:
                        tag = self.argument(a)
                        path = self.loc(n.location)
                        if tag and path:
                            self.emit("call", n.spelling, i, tag, path, n.location.line, self.name)
        if k in (K.VAR_DECL, K.CSTYLE_CAST_EXPR) and children:
            self.mark_cast(self.pointer(n.type), children[-1], n.location)
        for child in children:
            self.walk(child)

    def parse(self, path):
        args = self.FLAGS + (["-include", "global.h"] if path.startswith("include/") else [])
        try:
            unit = self.index.parse(path, args=args)
        except self.c.TranslationUnitLoadError:
            self.emit("error", path, 0, "translation unit unavailable")
            return
        errors = [d for d in unit.diagnostics if d.severity >= self.c.Diagnostic.Error]
        if errors:
            self.emit("error", path, errors[0].location.line, errors[0].spelling[:120])
            return
        for item in unit.cursor.get_children():
            kind = item.kind
            if kind not in self.records and kind not in (self.K.FUNCTION_DECL, self.K.VAR_DECL):
                continue
            place = self.loc(item.location)
            if not place:
                continue
            self.covered.add(place)
            if kind in self.records:
                self.record(item)
            elif kind == self.K.FUNCTION_DECL:
                self.function(item, place)
            else:
                line = item.location.line
                key = ("var", place, line, item.spelling)
                if key in self.seen or item.storage_class == self.c.StorageClass.STATIC:
                    continue
                self.seen.add(key)
                tag, ptr, shape = self.describe(item.type)
                count = math.prod(shape) if shape else 0
                if ptr:
                    tag = self.visible_target(place, tag)
                if tag:
                    self.emit("global", item.spelling, tag, ptr, count, place, line)


def scan(root, out, paths=None):
    """Scan serially and atomically install a completed observation stream."""
    root, out = Path(root).resolve(), Path(out).resolve()
    previous = Path.cwd()
    full = paths is None
    paths = project_paths(root) if full else list(paths)
    out.parent.mkdir(parents=True, exist_ok=True)
    temp = out.with_suffix(".partial")
    start = time.monotonic()
    try:
        os.chdir(root)
        with temp.open("w", encoding="utf-8") as fh:
            scanner = Scanner(fh)
            scanner.emit("start", revision(root), scanner.FLAGS, FORMAT, full)
            # Capture inputs before parsing. The catalog loader rechecks every
            # digest, including failed files and headers with no declarations.
            for path in paths:
                scanner.emit("digest", path, hashlib.sha256(Path(path).read_bytes()).hexdigest())
            for i, path in enumerate(paths):
                if i % 200 == 0:
                    print(f"{i}/{len(paths)} files · {time.monotonic()-start:.1f}s · {scanner.counts}",
                          file=sys.stderr, flush=True)
                stop = os.environ.get("FIELDLAB_STOP")
                if stop and Path(stop).exists():
                    raise InterruptedError("scan cancelled")
                # Source-local headers affect layouts but are not standalone units.
                if full and path.startswith("src/") and path.endswith(".h"):
                    continue
                if path in scanner.covered and path.startswith("include/"):
                    continue
                scanner.parse(path)
            scanner.emit("end", scanner.counts.copy())
        temp.replace(out)
    finally:
        os.chdir(previous)
        temp.unlink(missing_ok=True)
