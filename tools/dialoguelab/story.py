"""Static dialogue views over the project's GCX and SceneMessages decoders."""
import csv
import json
import re
from collections import defaultdict

MESSAGE = re.compile(r"command 0x(1c64|71e7) r: text#(\d+)$")
COUNTER = "r700[0x119]:t2"
INCREMENT = f"{COUNTER} = ({COUNTER} + 1)"
RESUME = f"{COUNTER} = (r700[0x2af]:t2 + 1)"


def pages(source, start, menu=False):
    """Menus render once. Normal playback increments the bank index until END."""
    ids = []
    while start in source:
        ids.append(start)
        if menu or "<END>" in source[start]:
            break
        start += 1
    return ids


def cases(lines):
    """Top-level literal arms only. Keep line numbers for stable site identity."""
    result = {}
    arm = None
    for n, (depth, t) in enumerate(lines, 1):
        if not depth:
            m = re.fullmatch(r"case (\d+) \{", t)
            arm = int(m[1]) if m else None
            if arm is not None:
                if arm in result:
                    return {}
                result[arm] = []
        elif arm is not None:
            result[arm].append((n, t))
    return result


def restart(procs, pid, event, choice, arms):
    """Recover menu index -> (restart step, script case) from actual assignments.

    proc 1029 passes arg2 through 1028 to ChoiceMenu. Its callback dispatches
    on arg1 and re-enters the suspended director one case after the choice.
    Never infer an answer from the bank order or the English label.
    """
    block = [t for _, t in arms[choice]]
    resume = [t for _, t in arms.get(choice + 1, [])]
    if ("command 0xd0c3" not in block or INCREMENT not in block or RESUME not in resume
            or not any(t.startswith(f"command 0x7348 d: {event} c: r700[0x2b0]:t1 ") for t in resume)):
        return
    cb = next((int(m[1], 0) for t in block
               if (m := re.fullmatch(r"proc_1029 \d+ (0x[\da-f]+) <end>", t))), None)
    lines = procs.get(cb, [])
    if not lines or lines[0] != (0, "switch (arg1)") or lines[-1] != (0, f"proc_{pid} <end>"):
        return
    routes = []
    for idx, body in sorted(cases(lines).items()):
        values = {}
        for _, text in body:
            match = re.fullmatch(r"r700\[(0x2b0|0x2af)\]:t[12] = (\d+)", text)
            if match:
                values[match[1]] = int(match[2])
        if idx != len(routes) or len(values) != 2:
            return
        routes.append(dict(step=values["0x2b0"], case=values["0x2af"] + 1))
    if len(routes) > 1:
        return dict(callback=cb, routes=routes)


def director(start, procs, steps, cues, source):
    """Pair event runs with literal cases, splitting at verified restarts.

    The close callback normally consumes a second case. Reject partial or
    ambiguous mappings so the UI can offer script order instead.
    """
    pid = start["proc"]
    if not start["ids"] or start["scripts"][:1] != [pid]:
        return
    lines = procs[pid]
    if (0, f"switch ({COUNTER})") not in lines:
        return
    arms = cases(lines)
    if INCREMENT not in [t for _, t in arms.get(0, [])]:
        return
    runs = [i for i, row in enumerate(steps) for msg in row
            if i >= start["step"] and msg["kind"] == 1 and msg["cmd"] == 0
            and msg["args"] and msg["args"][0] & 65535 == start["ids"][0]]
    lookup = {cue["line"]: cue for cue in cues}
    by_case = {}
    for key, body in arms.items():
        hits = [lookup[n] for n, _ in body if n in lookup]
        if len(hits) > 1:
            return
        if hits:
            by_case[key] = hits[0]
    if len(by_case) != len(cues):
        return
    choice = [k for k, c in by_case.items() if c["menu"]]
    fork = None
    if choice:
        if len(choice) != 1:
            return
        fork = restart(procs, pid, start["event"], choice[0], arms)
        if not fork:
            return
        fork["id"] = by_case[choice[0]]["id"]
        if source[fork["id"]].count("<ALTER>") != len(fork["routes"]):
            return
    segments = [dict(step=start["step"], case=1)] + (fork["routes"] if fork else [])
    ordered = []
    for segment in sorted(segments, key=lambda r: r["step"]):
        k = segment["case"]
        route = fork["routes"].index(segment) if segment is not segments[0] else -1
        until = min((s["step"] for s in segments if s["step"] > segment["step"]), default=len(steps))
        for step in runs:
            if not segment["step"] <= step < until:
                continue
            cue = by_case.get(k)
            if not cue and route >= 0 and k > max(arms):
                break  # restart past the last case (silent answer)
            if not cue:
                return
            ordered.append(dict(cue, step=step, case=k, route=route))
            body = [t for _, t in arms[k]]
            if cue["menu"]:
                break
            # Dismissal invokes the same procedure, including DD91's p: list.
            if INCREMENT not in body or not any(
                    t.startswith((f"proc_1022 {pid:#x} ", f"proc_1019 {pid:#x} ", f"proc_6320 {pid:#x} ",
                                  f"command 0xdd91 p: {pid:#x} ")) for t in body):
                return
            close = [t for _, t in arms.get(k + 1, [])]
            if "command 0x2502" not in close or INCREMENT not in close and f"{COUNTER} = 0" not in close:
                return
            k += 2
    if len(ordered) == len(cues) and {c["line"] for c in ordered} == set(lookup):
        return ordered, fork


def places(root):
    """Use labels and any already-present stage index. Never extract stages."""
    import areas
    with (root / "data/labels/scenes.csv").open(encoding="utf8") as f:
        names = {int(r["scene"]): r["place"] for r in csv.DictReader(f)}
    path = root / "build/assets/stages.json"
    if path.exists():
        groups = areas.build(json.loads(path.read_text(encoding="utf8")))["areas"]
        for group in groups:
            if group["label"]:
                for scene in group["scenes"]:
                    names.setdefault(scene, re.split(r" \(| / ", group["label"])[0])
    return names


def catalogue(root, source):
    import cutscenes
    import gclfiles
    scripts = cutscenes.scan()
    procs = scripts["procs"]
    starts = {s["proc"]: s for s in scripts["starts"]}
    labels = places(root)
    owners = gclfiles.owners()
    books, other = [], defaultdict(list)
    for pid, lines in procs.items():
        cues = []
        stack = []
        for n, (depth, t) in enumerate(lines, 1):
            stack = stack[:depth]
            if t.endswith("{"):
                stack.append(t[:-1].strip())
            if m := MESSAGE.fullmatch(t):
                tid = int(m[2])
                menu = m[1] == "71e7"
                ids = pages(source, tid, menu)
                if not ids or not menu and "<END>" not in source[ids[-1]]:
                    raise ValueError(f"Unterminated message in procedure {pid} at #{tid}")
                cues.append(dict(line=n, id=tid, ids=ids, menu=menu, context=" / ".join(stack)))
            else:
                for raw in re.findall(r"text#(\d+)", t):
                    if int(raw) in source:
                        other[int(raw)].append([pid, n, " ".join(t.split()[:2]) if t.startswith(
                            ("command ", "chara ")) else t.split()[0]])
        if not cues:
            continue
        book = dict(pid=pid, name=cutscenes.proc_name(pid), cues=cues,
                    scenes=sorted(owners.get(pid, [])), mode="script")
        if pid in starts:
            st = starts[pid]
            event = st["event"]
            book.update(event=event)
            mapped = director(st, procs, cutscenes.table()[event], cues, source)
            if mapped:
                book.update(mode="event", cues=mapped[0], fork=mapped[1])
        else:
            for cue in cues:
                if cue["menu"]:
                    cue["answers"] = response_paths(lines, cue, procs, source)
        books.append(book)
    return dict(books=books, refs=other, places=labels, procedures=len(procs))


def answer_block(lines, index):
    """Select only a literal outer dispatch. Keep nested conditions unresolved."""
    mode = None
    take = False
    found = []
    for line, (depth, text) in enumerate(lines, 1):
        if depth:
            if take:
                found.append((line, text))
            continue
        if text == "switch (arg1)":
            mode = "switch"
        elif mode == "switch" and (m := re.fullmatch(r"case (\d+) \{", text)):
            take = int(m[1]) == index
        elif mode == "switch" and text == "default {":
            take = index not in cases(lines)
        elif m := re.fullmatch(r"(?:if|elif) \(arg1 (==|<) (\d+)\) \{", text):
            mode = "if"
            take = index == int(m[2]) if m[1] == "==" else index < int(m[2])
        elif mode == "if" and text == "else {":
            take = True
        elif mode and text == "}":
            if take:
                return found
            take = False
        elif mode:
            return []
    return []


def response_paths(lines, cue, procs, source):
    """Possible follow-ups of a non-director menu, not an execution trace.

    Walk up to two ordinary calls inside the selected arm and the literal
    proc_1786 conversation alternatives. Stop on each message site. Do not
    infer callback identities from numeric arguments of arbitrary commands.
    """
    if cue["line"] < 2:
        return
    depth, setup = lines[cue["line"] - 2]
    if depth != lines[cue["line"] - 1][0]:
        return
    args = setup.split()
    if not args or args[0] not in ("proc_1189", "proc_1190", "proc_1191", "proc_1028"):
        return
    token = args[4 if args[0] == "proc_1028" else 2]
    if not re.fullmatch("0x[0-9a-f]+", token):
        return
    callback = int(token, 0)

    def follow(body, path, seen):
        for line, t in body:
            if m := MESSAGE.fullmatch(t):
                tid = int(m[2])
                if tid not in seen:
                    seen.add(tid)
                    yield dict(id=tid, path=path, line=line)
                continue
            if len(path) > 3:
                continue
            if m := re.fullmatch(r"proc_1786 \S+ \S+ (0x[\da-f]+) (0x[\da-f]+) <end>", t):
                for arg, key in enumerate(m.groups(), 3):
                    pid = int(key, 0)
                    for n, (_, sub) in enumerate(procs.get(pid, []), 1):
                        if match := MESSAGE.fullmatch(sub):
                            tid = int(match[2])
                            if tid not in seen:
                                seen.add(tid)
                                yield dict(id=tid, path=path + [1786, pid], arg=arg, line=n)
            elif len(path) < 3 and (m := re.match(r"proc_(\d+) ", t)):
                pid = int(m[1])
                if pid in path or pid < 1400 or pid == 1786:
                    continue
                dest = procs.get(pid, [])
                if dest is lines:
                    continue  # mutable counter re-entry, not a direct reply
                first = t.split()[1]
                if first.isdecimal() and (0, "switch (arg1)") in dest:
                    nested = answer_block(dest, int(first))
                else:
                    nested = [(n, s) for n, (_, s) in enumerate(dest, 1)]
                yield from follow(nested, path + [pid], seen)

    routes = []
    for i in range(source[cue["id"]].count("<ALTER>")):
        arm = answer_block(procs.get(callback, []), i)
        routes.append(list(follow(arm, [callback], set())))
    return dict(callback=callback, routes=routes)
