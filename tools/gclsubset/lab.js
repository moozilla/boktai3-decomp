// Offline page adapter. Examples are invented, with no dependency on a bank.
"use strict";
(() => {
  const get = id => document.getElementById(id);
  const source = get("source"), bytes = get("bytes"), tabs = get("examples").children;
  const examples = [
    [source.value, get("hint").textContent],
    ["proc 42 locals 1 {\n  local1 = arg1 + 3 * 2;\n  @7(local1);\n}",
     "Select the operators below the byte count. Multiplication precedes addition in the postfix output. Try (arg1 + 3) * 2."],
    ["proc 42 {\n  if (arg1 > 12) {\n    @7(1);\n  } else {\n    return(0);\n  }\n}",
     "The condition and first block are positional. The else block is the value of option e. Try changing 12 or removing the else branch."],
    ['proc 42 {\n  command(key("demo"))\n    -p(20, 30, 40)\n    -e({ @7(ref(3)); });\n}',
     "The name hashes to a 16-bit key. Read back shows the numeric key because names can collide. Change demo to another name."]
  ];
  let active = 0, readback = false;
  function detail(title,text) {
    get("label").textContent = title;
    get("note").textContent = text;
  }
  function refresh() {
    bytes.replaceChildren();
    get("error").hidden = true;
    get("readback").textContent = "";
    get("byteTab").setAttribute("aria-pressed", String(!readback));
    get("textTab").setAttribute("aria-pressed", String(readback));
    get("readback").hidden = !readback;
    bytes.hidden = readback;
    const small = source.value === examples[0][0];
    get("edit").hidden = !small && source.value !== examples[0][0].replace("62","63");
    get("edit").textContent = small ? "Try 63 →" : "← Try 62";
    try {
      const ast = GclSource.parse(source.value);
      const output = GclEncode.compile(ast);
      const back = GclSource.print(GclDecode.decode(output,ast.id,ast.locals));
      const again = GclEncode.compile(GclSource.parse(back));
      GclModel.check(output.length === again.length && again.every((n,i)=>n===output[i]),
                     "Round-trip mismatch");
      get("status").textContent = "✓ Recompiled exactly";
      get("size").textContent = output.length + " bytes";
      if (readback) {
        get("readback").textContent = back;
        detail("Canonical source","Decoded from the newly compiled block using the declaration’s ID and local count. Comments and spacing disappear.");
        return;
      }
      let selected;
      for (const row of GclInspect(output)) {
        const button = document.createElement("button");
        const name = document.createElement("span"), code = document.createElement("b");
        name.textContent = row.label;
        code.textContent = Array.from(output.subarray(row.start,row.end),
          n => n.toString(16).padStart(2,"0").toUpperCase()).join(" ");
        button.className = "byte";
        button.setAttribute("aria-pressed","false");
        button.append(name,code);
        button.onclick = () => {
          if (selected) selected.setAttribute("aria-pressed","false");
          selected = button;
          button.setAttribute("aria-pressed","true");
          const length = row.end - row.start;
          detail("Offset " + row.start + " · " + length + (length===1 ? " byte" : " bytes"), row.note);
        };
        bytes.append(button);
        if (!selected) button.onclick();
      }
    } catch (err) {
      get("error").hidden = false;
      get("error").textContent = err.message;
      get("status").textContent = "Unable to compile";
      get("size").textContent = "—";
      bytes.replaceChildren();
      bytes.hidden = true;
      detail("Check the source","Syntax errors show the line and column. Try Reset to restore this example.");
    }
  }
  function choose(i) {
    active = i;
    readback = false;
    Array.from(tabs).forEach((tab,j)=>tab.setAttribute("aria-pressed",String(i===j)));
    source.value = examples[i][0];
    get("hint").textContent = examples[i][1];
    refresh();
  }
  Array.from(tabs).forEach((tab,i)=>tab.onclick=()=>choose(i));
  source.oninput = refresh;
  get("edit").onclick = () => {
    source.value = source.value === examples[0][0] ? source.value.replace("62","63") : examples[0][0];
    refresh();
  };
  get("reset").onclick = () => choose(active);
  get("byteTab").onclick = () => { readback = false; refresh(); };
  get("textTab").onclick = () => { readback = true; refresh(); };
  choose(0);
})();
