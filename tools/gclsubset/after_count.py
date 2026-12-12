"""Optional restoration of the residents' second dialogue in the first dungeon.

The stock operand is a key with literal value 10423. Story 55 is an inferred
cutoff from the boss and adjacent rooms, not a recovered original symbol.
"""
from . import cursor_scene, fixed as fixed_layout, project


def edits(*, threshold=55):
    """Switch all three speakers and the girl's facing at the same threshold."""
    project._check(type(threshold) is int and 1 <= threshold <= 194, "expected story value 1..194")
    out = {}
    for pid in (3004, 3120, 3121, 3122):
        source = project.describe(pid)["source"]
        old = "$story < key(0x28b7)"
        project._check(source.count(old) == 1, f"unexpected story comparison in {pid}")
        # Tag 6 reads a literal u16. Keeping it avoids changing instruction
        # widths, unlike the compact integer encoding for a bare 55.
        out[pid] = source.replace(old, f"$story < key({threshold:#x})")
    return out


def ips(*, threshold=55):
    """Only the four 16-bit operands on a U33J image."""
    return fixed_layout.ips(edits(threshold=threshold))


def trial(*, speaker="girl", fixed=False, save="0015.sav"):
    """Walk to the resident and speak from the original story 58 save.

    The title, room, story, inventory and texts all stay on the normal path.
    Stop on the first page. Further lines can be read at the player's pace.
    """
    project._check(speaker in ("girl", "woman"), "expected girl or woman")
    project._check(type(fixed) is bool, "expected a boolean fixed option")
    steps = cursor_scene.inputs()[:7]

    def walk(*pairs):
        steps.extend(dict(keys=key, frames=n) for key, n in pairs)
        return sum(step["frames"] for step in steps)

    # Back through 3107, past the mummies in 3112 and into house 3118.
    ready = walk(("up+right", 48), ("", 137), ("up+right", 21), ("up+left", 84),
                 ("up+right", 43), ("up+left", 53), ("", 120))
    walk(("up+left", 64))
    if speaker == "girl":
        contact = walk(("up+right", 43), ("up+left", 86))
        name = "Talk to the girl"
    else:
        contact = walk(("up+right", 47))
        name = "Talk to the caretaker"
    walk(("a", 5), ("", 120))
    changes = edits() if fixed else {}
    return dict(version=1, startAt="save", stepsFrom="power-on", save=save, steps=steps, ready=ready,
                chapters=[dict(at=contact, name=name)],
                scripts=[dict(id=pid, source=source) for pid, source in changes.items()])
