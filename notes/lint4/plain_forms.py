#!/usr/bin/env python3
"""lint4 classification pass: score each grouping-loop function's plain form.

The plain form unwraps every `do { ... } while (0);` that starts inside the function's
body (inner statements kept, braces dropped: a `{` block is kept when the loop declared
locals). Run from the repo root: python3 notes/lint4/plain_forms.py [FUNC...]
Variants go to build/l4/plain/.
"""
import re
import subprocess
import sys
from pathlib import Path

FUNCS = {
    "ContactActor_UpdateRetreat": "src/bosses/count/ContactActor_UpdateRetreat.c",
    "BatFlockBat_Wander": "src/effects/bat_flock.c",
    "ResourceRegistry_AllocateEntry": "src/engine/resource_registry.c",
    "Random_InitValueTable": "src/engine/video/anim/Random_InitValueTable.c",
    "Palette_ApplyObjectFade": "src/engine/video/palette/Palette_ApplyObjectFade.c",
    "SceneActorTarget_UpdateWaitThenReturn": "src/link/session/SceneActorTarget_UpdateWaitThenReturn.c",
    "MotionActor_DispatchRequestedState": "src/minigames/coffin_bike/MotionActor_DispatchRequestedState.c",
    "Otenko_EnterProjectedIdle": "src/npc/otenko/Otenko_EnterProjectedIdle.c",
    "TetherActor_BeginAuxiliaryState": "src/objects/coffin/tether_actor.c",
    "Player_GetForceDirection": "src/player/movement/Player_GetForceDirection.c",
    "SceneActorRegistry_UpdateActors": "src/scene/actor/registry/SceneActorRegistry_UpdateActors.c",
    "ClockEvents_Update": "src/system/clock/clock_events.c",
    "StageIconDisplay_TickReveal": "src/ui/hud/stage_icon/StageIconDisplay_TickReveal.c",
    "TutorialOtenko_ConfigureInteractionChildFromScript": "src/ui/title/tutorial_otenko.c",
    "DarkLoan_CreateHiddenDisplay": "src/ui/town/dark_loan.c",
}


def unwrap(text):
    """Unwrap `do {` ... `} while (0);` pairs (line-based, nesting-aware)."""
    lines = text.split("\n")
    out, stack = [], []
    for line in lines:
        s = line.strip()
        if s == "do {":
            stack.append(len(out))
            out.append(None)  # placeholder: becomes "{" if the loop declares locals
            continue
        if s == "} while (0);" and stack:
            start = stack.pop()
            body = [l for l in out[start + 1:] if l is not None]
            declares = any(re.match(r"\s*(const\s+)?(u8|u16|u32|s8|s16|s32|int|struct|union)\b[^(=]*[=;]", l)
                           for l in body)
            if declares:
                out[start] = line.replace("} while (0);", "{")
                out.append(line.replace("} while (0);", "}"))
            continue
        if s.startswith("} while (") and stack:  # a real do-while loop: keep it
            out[stack.pop()] = re.sub(r"\S.*", "do {", line)
        out.append(line)
    return "\n".join(l for l in out if l is not None)


def func_span(text, func):
    m = re.search(r"^[^\n;]*\b" + re.escape(func) + r"\([^;{]*\)\s*\{", text, re.M)
    i = text.index("{", m.end() - 1)
    depth = 0
    for j in range(i, len(text)):
        if text[j] == "{":
            depth += 1
        elif text[j] == "}":
            depth -= 1
            if depth == 0:
                return m.start(), j + 1
    raise ValueError(func)


def score(path, func):
    r = subprocess.run(["nice", "-n", "19", "python3", "tools/scope/scope.py", str(path), func],
                       capture_output=True, text=True)
    if "\nMATCH" in "\n" + r.stdout:
        return "MATCH"
    return next((l for l in r.stdout.splitlines() if "differ" in l), (r.stdout + r.stderr)[-300:])[:100]


def main():
    out = Path("build/l4/plain")
    out.mkdir(parents=True, exist_ok=True)
    for func in sys.argv[1:] or FUNCS:
        text = Path(FUNCS[func]).read_text()
        a, b = func_span(text, func)
        new = text[:a] + unwrap(text[a:b]) + text[b:]
        p = out / f"{func}.c"
        p.write_text(new)
        print(f"{func:50s} {score(p, func)}")


if __name__ == "__main__":
    main()
