#!/usr/bin/env python3
"""lint4: Lun_HandlePlayerContact variants (run from the repo root).

Replaces the function's tail (from SceneActorChase_SetControl to the end) in a copy of
src/monsters/lun.c and scores each with scope. Usage: python3 notes/lint4/lun_variants.py [NAME...]
"""
import re
import subprocess
import sys
from pathlib import Path

SRC = Path("src/monsters/lun.c").read_text()
START = "    SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);\n"
END = "        Player_QueueStatusEffect(gPlayers[0], 2);\n    }\n}\n"
COMMON = START + """    Lun_SetState(actor, 0, 2, 0);
    EffectCollision_Disable(&actor->base.colliderB);
    EffectCollision_Disable(&actor->base.colliderA);
    Lun_SetContactFlag(actor, 0x800);
    Lun_ClearReactionFlags(actor, 0x180);
"""
TAIL_Q = """    if (*palette == 1) {
        Player_QueueStatusEffect(gPlayers[0], 1);
    } else {
        Player_QueueStatusEffect(gPlayers[0], 2);
    }
}
"""

V = {}
# DEBUG_PRINT form of the current source (lint3's 5/5)
V["dbg"] = COMMON.replace("    Lun_SetState", "    phase = 2;\n    Lun_SetState") + """    while (Lun_CapturePalette(actor, &palette) == 0) {
        if (Lun_ReadContextFlags(actor, phase))
            DEBUG_PRINT();
        Player_IncrementActionSpeedBonus(gPlayers[0], 0);
        Lun_ApplyContactFlag(actor->base.context);
        Sound_PlaySong(0x2AD);
        return;
    }
    if (Lun_ReadContextFlags(actor, phase))
        DEBUG_PRINT();
    Lun_ApplyContactFlag(actor->base.context);
""" + TAIL_Q
# plain if/else, literal masks, direct field access
V["if_lit"] = COMMON + """    palette = &actor->base.paletteOffset;
    if (*palette == 0) {
        if (actor->base.context->flags3D4 & 2)
            DEBUG_PRINT();
        Player_IncrementActionSpeedBonus(gPlayers[0], 0);
        actor->base.context->flags3D4 |= 2;
        Sound_PlaySong(0x2AD);
        return;
    }
    if (actor->base.context->flags3D4 & 2)
        DEBUG_PRINT();
    actor->base.context->flags3D4 |= 2;
""" + TAIL_Q
# test via the inline with the literal, the flag set via the inline
V["if_inl"] = COMMON + """    palette = &actor->base.paletteOffset;
    if (*palette == 0) {
        if (Lun_ReadContextFlags(actor, 2))
            DEBUG_PRINT();
        Player_IncrementActionSpeedBonus(gPlayers[0], 0);
        Lun_ApplyContactFlag(actor->base.context);
        Sound_PlaySong(0x2AD);
        return;
    }
    if (Lun_ReadContextFlags(actor, 2))
        DEBUG_PRINT();
    Lun_ApplyContactFlag(actor->base.context);
""" + TAIL_Q
# test-and-set: the flag was clear -> first contact
V["if_phase_inl"] = COMMON.replace("    Lun_SetState", "    phase = 2;\n    Lun_SetState") + """    palette = &actor->base.paletteOffset;
    if (*palette == 0) {
        if (Lun_ReadContextFlags(actor, phase))
            DEBUG_PRINT();
        Player_IncrementActionSpeedBonus(gPlayers[0], 0);
        Lun_ApplyContactFlag(actor->base.context);
        Sound_PlaySong(0x2AD);
        return;
    }
    if (Lun_ReadContextFlags(actor, phase))
        DEBUG_PRINT();
    Lun_ApplyContactFlag(actor->base.context);
""" + TAIL_Q
# phase passed to Lun_SetState too
V["phase_arg"] = COMMON.replace("    Lun_SetState(actor, 0, 2, 0);", "    phase = 2;\n    Lun_SetState(actor, 0, phase, 0);") + """    while (Lun_CapturePalette(actor, &palette) == 0) {
        if (Lun_ReadContextFlags(actor, phase))
            DEBUG_PRINT();
        Player_IncrementActionSpeedBonus(gPlayers[0], 0);
        Lun_ApplyContactFlag(actor->base.context);
        Sound_PlaySong(0x2AD);
        return;
    }
    if (Lun_ReadContextFlags(actor, phase))
        DEBUG_PRINT();
    Lun_ApplyContactFlag(actor->base.context);
""" + TAIL_Q
# the mask read back from the phase field the state change just stored
V["phase_field"] = COMMON + """    while (Lun_CapturePalette(actor, &palette) == 0) {
        if (Lun_ReadContextFlags(actor, actor->base.phase2A9))
            DEBUG_PRINT();
        Player_IncrementActionSpeedBonus(gPlayers[0], 0);
        Lun_ApplyContactFlag(actor->base.context);
        Sound_PlaySong(0x2AD);
        return;
    }
    if (Lun_ReadContextFlags(actor, actor->base.phase2A9))
        DEBUG_PRINT();
    Lun_ApplyContactFlag(actor->base.context);
""" + TAIL_Q
# u16 flag constant for the set
V["dbg_set16"] = V["dbg"].replace("Lun_ApplyContactFlag(actor->base.context);",
                                  "actor->base.context->flags3D4 |= (u16)2;")

# the mask variable reassigned in the skipped conditional block (skip_blocks invalidation)
V["assign_both"] = V["dbg"].replace("if (Lun_ReadContextFlags(actor, phase))\n            DEBUG_PRINT();",
                                    "phase = Lun_ReadContextFlags(actor, phase);").replace(
    "if (Lun_ReadContextFlags(actor, phase))\n        DEBUG_PRINT();", "phase = Lun_ReadContextFlags(actor, phase);")
V["assign_first"] = V["dbg"].replace("if (Lun_ReadContextFlags(actor, phase))\n            DEBUG_PRINT();",
                                     "phase = Lun_ReadContextFlags(actor, phase);")
V["if_set_both"] = V["dbg"].replace("DEBUG_PRINT();", "phase = 0;")
V["dbg_u32"] = V["dbg"]
V["if_assign_both"] = V["dbg"].replace("if (Lun_ReadContextFlags(actor, phase))", "if ((phase = Lun_ReadContextFlags(actor, phase)))")


def score(path):
    r = subprocess.run(["nice", "-n", "19", "python3", "tools/scope/scope.py", str(path),
                        "Lun_HandlePlayerContact"], capture_output=True, text=True)
    if "\nMATCH" in "\n" + r.stdout:
        return "MATCH"
    return next((l for l in r.stdout.splitlines() if "differ" in l), (r.stdout + r.stderr)[-300:])[:90]


def main():
    out = Path("build/l4/lun")
    out.mkdir(parents=True, exist_ok=True)
    a = SRC.index(START)
    b = SRC.index(END, a) + len(END)
    head = SRC[:a].replace('#include "monsters/lun.h"\n', '#include "monsters/lun.h"\n#include "debug.h"\n', 1)
    for name in sys.argv[1:] or V:
        p = out / f"{name}.c"
        p.write_text(head + V[name] + SRC[b:])
        print(f"{name:16s} {score(p)}")


if __name__ == "__main__":
    main()
