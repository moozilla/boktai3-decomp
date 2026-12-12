// Project spellings are reversible bindings, never hashes of our translations.
// The standalone compiler also accepts numeric IDs without loading a symbol table.
"use strict";
const {check, types, number} = require("./model");
const {frames} = require("./frames");

function storage(x) {
  const bit = x.type === "bit" ? "." + x.bit : "";
  const index = x.index ? "(" + (x.index[0].kind === "number" ? x.index[0].value : "?") + ")" : "";
  return x.region + ":0x" + x.offset.toString(16) + bit + ":t" + types.get(x.type) + index;
}

function descriptor(key) {
  const match = /^(r700|r708|gs):(0x[0-9a-f]+)(?:\.([0-7]))?:t([12469])(?:\((\d+)\))?$/.exec(key);
  check(match, "invalid variable storage " + key);
  const [,region,offset,bit,t,count] = match;
  const type = [...types].find(([,id]) => id === Number(t))[0];
  check((type === "bit") === (bit !== undefined), "bad bit in " + key);
  return {kind:"variable", region, type, offset:Number(offset), bit:Number(bit || 0),
          index:count ? [number(Number(count))] : null};
}

function bind(map, name, value) {
  check(/^[A-Za-z_]\w*$/.test(name), "invalid identifier " + name);
  check(!map.has(name), "ambiguous name " + name);
  map.set(name, value);
}

function owner(name, args) {
  if (name !== "command" && name !== "chara") return name;
  return args[0]?.kind === "key" ? args[0].value.toString(16).toUpperCase().padStart(4, "0") : null;
}

class Symbols {
  constructor({procs = {}, registry = {}, fields = {}, options = {}, vectors = {}, texts = {}, prints = {}}) {
    Object.assign(this, {procs, registry, fields, options, vectors, texts, prints});
    this.bindings = new WeakMap();
    this.procIds = new Map();
    this.keys = new Map();
    this.addresses = new Map();
    for (const [id,row] of Object.entries(procs)) {
      if (row.name) bind(this.procIds, row.name, Number(id));
      for (const slots of [row.args, row.locals]) {
        const names = new Map();
        for (const [slot,name] of Object.entries(slots || {})) if (name) bind(names, name, Number(slot));
      }
    }
    // 1145 announces the trap before combat. Earlier project files
    // referred to the same callback by its old, provisional name.
    if (this.procIds.get("start_defeat_count_event") === 1145 && !this.procIds.has("play_defeat_event_reward"))
      this.procIds.set("play_defeat_event_reward", 1145);
    if (this.procIds.get("has_title") === 1782 && !this.procIds.has("get_flag_15d"))
      this.procIds.set("get_flag_15d", 1782);
    // These wrappers place the activation callback for a key door.
    for (const [id,old,current] of [
      [1184,"place_scene_object_at_box_default","place_key_door"],
      [1185,"append_scene_object_at_box","register_key_door"],
    ]) {
      if (this.procIds.get(current) === id && !this.procIds.has(old)) this.procIds.set(old, id);
    }
    // Projects authored before a native gets a reviewed GCL name may use
    // the C callback. Keep unique callbacks as aliases. Canonical GCL names
    // always take priority and remain the only names used when printing.
    const callbacks = new Map();
    for (const [key,row] of Object.entries(registry)) {
      if (row.name) bind(this.keys, row.name, Number(key));
      if (row.callback) callbacks.set(row.callback, callbacks.has(row.callback) ? null : Number(key));
    }
    for (const [name,key] of callbacks)
      if (key !== null && !this.keys.has(name)) bind(this.keys, name, key);
    // Older project files used provisional C names for GCL meter commands.
    for (const [key,old,current] of [
      [0x055a,"Player_SaveCurrentHealth","CoffinBike_SaveRiderLife"],
      [0x296e,"Player_RestoreCurrentHealth","CoffinBike_RestoreRiderLife"],
      [0x5335,"ScriptActor_SetLevelFromScript","Player_SetLife"],
      [0x6779,"ScriptActor_SetEnergyMaxFromScript","Player_SetEnergy"],
    ]) {
      if (this.keys.get(current) === key && !this.keys.has(old)) bind(this.keys, old, key);
    }
    this.scoped = new Map();
    for (const [key,row] of Object.entries(fields)) {
      const value = descriptor(key);
      if (!row.contexts) {
        bind(this.addresses, row.name, value);
        continue;
      }
      check(!row.name && row.contexts.length, "conflicting field aliases for " + key);
      const scopes = new Map();
      this.scoped.set(key, scopes);
      for (const context of row.contexts) {
        bind(this.addresses, context.name, value);
        check(context.procedures?.length, "empty scope for " + key);
        for (const pid of context.procedures) {
          check(Number.isInteger(pid) && pid >= 0 && !scopes.has(pid),
                "invalid or ambiguous field " + key + " in proc " + pid);
          scopes.set(pid, context);
        }
      }
    }
    for (const [key,group] of Object.entries(vectors)) {
      for (const [letter,labels] of Object.entries(group)) {
        check(options[key]?.[letter], "unknown vector keyword " + letter);
        const names = new Map();
        for (const [position,label] of Object.entries(labels)) {
          check(/^[1-9]\d*$/.test(position), "invalid vector position " + position);
          bind(names, label, Number(position));
        }
      }
    }
    for (const entry of Object.values(options)) {
      const names = new Map();
      for (const [letter,name] of Object.entries(entry)) {
        check(/^[a-zA-Z]$/.test(letter) && name.length > 1, "invalid keyword alias " + name);
        bind(names, name, letter);
      }
    }
  }
  resolve(proc, pending) {
    if (!this.bindings.has(proc)) this.bindings.set(proc, frames(proc, this, pending));
    return this.bindings.get(proc);
  }
  binding(key, id) {
    const scope = this.scoped.get(key);
    return scope ? scope.get(id ?? 0) : this.fields[key];
  }
  field(variable, id) {
    return this.binding(storage(variable), id)?.name;
  }
  frame(id, kind) {
    return this.procs[id]?.[kind === "arg" ? "args" : "locals"];
  }
  vector(name, args, letter) {
    return this.vectors[owner(name, args)]?.[letter];
  }
  keyword(name, args, letter) {
    return this.options[owner(name, args)]?.[letter] || letter;
  }
  letter(name, args, keyword) {
    if (/^[a-zA-Z]$/.test(keyword)) return keyword;
    const key = owner(name, args);
    const entry = this.options[key];
    // EAB4 sets flag 16 (screen space). The old name was shared with
    // ED1F, which sets flag 4 and really does flip the displayed sprite.
    if (key === "EAB4" && keyword === "mirror" && entry?.m === "screen_space") return "m";
    return entry && Object.keys(entry).find(letter => entry[letter] === keyword);
  }
  note(stmt) {
    const notes = [];
    function add(text) {
      if (text) notes.push(text.replace(/[\r\n\u2028\u2029]/g, " "));
    }
    if (stmt.name === "print") {
      for (const x of stmt.args) if (x.kind === "string") add(this.prints[x.value]);
    }
    const values = (stmt.args || []).concat((stmt.options || []).flatMap(o => o.args));
    for (const x of values) if (x.kind === "text" && this.texts[x.value]) {
      add("text " + x.value + " " + this.texts[x.value]);
    }
    return notes.length ? "  # " + notes.join(" / ") : "";
  }
}
module.exports = {Symbols, storage};
