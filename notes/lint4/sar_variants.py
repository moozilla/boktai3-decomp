#!/usr/bin/env python3
"""lint4: SceneActorRegistry_UpdateActors variants around the flags868/region tests.

Run from the repo root: python3 notes/lint4/sar_variants.py [NAME...]
Each variant is a list of (old, new) replacements on the current source.
"""
import subprocess
import sys
from pathlib import Path

F = "src/scene/actor/registry/SceneActorRegistry_UpdateActors.c"
FUNC = "SceneActorRegistry_UpdateActors"
SRC = Path(F).read_text()
COND = "(RegistryCurrentGame()->flags868 & 2) &&\n            CurrentRegion(actor)"
MATCHES = """static inline u8 MatchesScene(s32 scene, struct GameState *state)
{
    if (state->region == scene)
        return 1;
    return 0;
}
"""
MARK = "// confidence=high"

V = {
    "plain": [("RegistryCurrentGame()", "gGameState")],
    # SceneActorControl_IsEnabledForScene's region inline: the state passed in
    "matches": [(COND, "(gGameState->flags868 & 2) &&\n            MatchesScene(actor->base.regionId, gGameState)"),
                (MARK, MATCHES + MARK)],
    "matches_u16": [(COND, "(gGameState->flags868 & 2) &&\n            MatchesScene((u16)actor->base.regionId, gGameState)"),
                    (MARK, MATCHES + MARK)],
    # the state passed to the region inline that also tests the world flag
    "inscene": [(COND, "ActorInScene(actor, gGameState)"),
                (MARK, """static inline u8 ActorInScene(struct ChaseActor *p, struct GameState *state)
{
    if ((state->flags868 & 2) && state->region == p->base.regionId)
        return 1;
    return 0;
}
""" + MARK)],
    "game_local": [(COND, "(game = gGameState, game->flags868 & 2) &&\n            CurrentRegionOf(actor, game)"),
                   ("    union RegistryFlagField *flagField;\n", "    union RegistryFlagField *flagField;\n    struct GameState *game;\n"),
                   (MARK, """static inline u8 CurrentRegionOf(struct ChaseActor *p, struct GameState *game)
{
    u16 region = p->base.regionId;
    if (game->region == region)
        return 1;
    return 0;
}
""" + MARK)],
}
# The registry walk as a real loop instead of `goto next` (refs inside get loop weight).
LOOP = [("    actor = node->actor;\nnext:\n    if (!actor)\n        return;\n",
         "    for (;;) {\n    actor = node->actor;\n    if (!actor)\n        return;\n"),
        ("        actor = node->actor;\n        goto next;\n", "        continue;\n"),
        ("        node = node->next;\n        actor = node->actor;\n    }\n    goto next;\n}",
         "        node = node->next;\n    }\n    }\n}")]
V["loop"] = LOOP + V["plain"]
V["loop_while"] = [(a, b.replace("for (;;)", "while (1)")) for a, b in LOOP] + V["plain"]
V["loop_keepdo"] = LOOP
V["loop_matches"] = LOOP + V["matches"]


def score(path):
    r = subprocess.run(["nice", "-n", "19", "python3", "tools/scope/scope.py", str(path), FUNC],
                       capture_output=True, text=True)
    if "\nMATCH" in "\n" + r.stdout:
        return "MATCH"
    return next((l for l in r.stdout.splitlines() if "differ" in l), (r.stdout + r.stderr)[-300:])[:90]


def main():
    out = Path("build/l4/sar")
    out.mkdir(parents=True, exist_ok=True)
    for name in sys.argv[1:] or V:
        s = SRC
        for old, new in V[name]:
            assert old in s, (name, old)
            s = s.replace(old, new)
        p = out / f"{name}.c"
        p.write_text(s)
        print(f"{name:14s} {score(p)}")


if __name__ == "__main__":
    main()
