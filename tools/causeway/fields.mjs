// Check the path before boot even when its live pointer will be null.
// Reads themselves go through the port's typed proxy (including bit fields).
function resolve(db, t) {
  const name = t;
  for (let i = 0; i < 32; i++) {
    if (typeof t === 'string') t = db.types[t];
    if (!t) break;
    if (t.k !== 'typedef') return t;
    t = t.to;
  }
  throw new Error('Unresolved type ' + name);
}

function fields(db, type) {
  return (type.fields ?? []).flatMap(f => f.name ? [f] : fields(db, resolve(db, f.type)));
}

function route(db, path) {
  if (!/^[A-Za-z_]\w*(?:\.[A-Za-z_]\w*|\[\d+\])*$/.test(path)) throw new Error('Invalid field path ' + path);
  const parts = path.match(/\w+/g);
  if (!Object.hasOwn(db.globals, parts[0])) throw new Error('Unknown global ' + parts[0]);
  let type = db.globals[parts[0]].type;
  for (const part of parts.slice(1)) {
    let t = resolve(db, type);
    if (t.k === 'ptr') t = resolve(db, t.to);
    if (t.k === 'array') {
      if (!/^(0|[1-9]\d*)$/.test(part) || !t.n || Number(part) >= t.n)
        throw new Error('Expected a bounded array index in ' + path);
      type = t.of;
    } else {
      const f = fields(db, t).find(f => f.name === part);
      if (!f || part in Object.prototype) throw new Error('No readable member ' + part + ' in ' + path);
      type = f.type;
    }
  }
  return { parts, type };
}

function typeText(t) {
  if (typeof t === 'string') return t;
  if (t.k === 'ptr') return typeText(t.to) + ' *';
  if (t.k === 'array') return typeText(t.of) + '[' + (t.n || '') + ']';
  return t.name ?? t.k;
}

export function listFields(db, path) {
  if (path === '*') return Object.entries(db.globals).map(([k, v]) => [k, typeText(v.type)]);
  const { type } = route(db, path);
  let t = resolve(db, type);
  if (t.k === 'ptr') t = resolve(db, t.to);
  const members = fields(db, t);
  if (!members.length) return [[path, typeText(type)]];
  return members.map(f => [path + '.' + f.name, typeText(f.type)]);
}

export function bindWatches(db, watch) {
  return Object.values(watch).map(path => {
    const { parts, type } = route(db, path);
    const t = resolve(db, type);
    if (!['int', 'enum', 'float'].includes(t.k) || ![1, 2, 4].includes(t.size))
      throw new Error('Watch a 1, 2 or 4 byte scalar at ' + path + ' (found ' + typeText(type) + ')');
    return {
      type: typeText(type),
      read(globals) {
        let v = globals;
        for (const k of parts) {
          if (v === null) return null;
          if (typeof v !== 'object') throw new Error('Unreadable intermediate at ' + path);
          v = v[k];
        }
        if (!Number.isFinite(v)) throw new Error('Unreadable scalar at ' + path);
        return v;
      },
    };
  });
}
