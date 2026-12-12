"""Optional U33J sun bridge fix, plus three distinct ways to exercise it.

See notes/sun_bridge_2026-12-12.md for real sensor input, calibration and the
one-poll controls. A second Studio control uses a timed weather charm.
"""
from . import cursor_scene, fixed as fixed_layout, project


def edits():
    """Read the tile state on contact instead of marking a hidden tile active."""
    source = project.describe(1074)["source"]
    test = "if ($sun_bridge_active = 1)"
    project._check(source.count(test) == 1, "expected one assignment in the sun bridge contact test")
    return {1074: source.replace(test, "if ($sun_bridge_active == 1)")}


def ips():
    """A single operator change, without a test setup or save changes."""
    return fixed_layout.ips(edits())


def _project(save, steps, ready, changes):
    contact = sum(s["frames"] for s in steps[:-1])
    return dict(version=1, startAt="save", stepsFrom="power-on", save=save,
                steps=steps, ready=ready, chapters=[dict(at=contact, name="At the edge")],
                scripts=[dict(id=pid, source=source) for pid, source in changes.items()])


def trial(*, fixed=False, offset=0, save="0004.sav"):
    """Studio control, independent of sensor interrupts. Use the original save.

    Redirect its arrival to the stage 100 room. Simulate using Mr. Rainnot
    by setting its weather flag near contact. Offset -1 is early light and
    +1 is late. Neither entry setup nor weather scheduling is in the IPS.
    """
    project._check(type(fixed) is bool, "expected a boolean fixed option")
    project._check(type(offset) is int and -1 <= offset <= 1, "expected offset -1, 0 or 1")
    entry = f"""proc 3511 {{
  @enter_at_position(3072, 2048, 5, 57);
  chara Script_ScheduleOnce(key(0x7239))
    -delay({376 + offset})
    -block({{ $rainnot_active = 1; }});
}}"""
    changes = {2799: "proc 2799 { @3510(); }", 3511: entry}
    if fixed:
        changes.update(edits())
    steps = cursor_scene.inputs()[:7]
    steps.extend([dict(keys="down+left", frames=31), dict(keys="", frames=120)])
    return _project(save, steps, 1619, changes)


def _calibrate_and_continue():
    # Selection, solar calibration, return to title and continue to the room.
    steps = [("NONE", 950), ("A", 6), ("NONE", 144), ("RIGHT", 4), ("NONE", 45),
             ("A", 6), ("NONE", 130), ("A", 5), ("NONE", 140), ("A", 4), ("NONE", 199),
             ("B", 4), ("NONE", 130), ("LEFT", 4), ("NONE", 45), ("START", 6),
             ("NONE", 144), ("A", 6), ("NONE", 363)]
    return [dict(keys="" if key == "NONE" else key.lower(), frames=n, solar=232)
            for key, n in steps]


def sensor_trial(*, fixed=False, offset=0, save="0004.sav"):
    """Studio trial using actual title calibration and a timed sensor change.

    Only the room and entrance are staged. Use a disposable copy of 0004.
    The title writes its calibration to the active battery. Input counts
    are polls, solar values are raw thresholds. Offset -1 steps too soon
    and +1 steps safely, without changing the instant the light changes.
    """
    project._check(type(fixed) is bool, "expected a boolean fixed option")
    project._check(type(offset) is int and -1 <= offset <= 1, "expected offset -1, 0 or 1")
    changes = {2799: "proc 2799 { @3510(); }",
               3511: "proc 3511 { @enter_at_position(3072, 2048, 5, 57); }"}
    if fixed:
        changes.update(edits())
    steps = _calibrate_and_continue()
    steps.extend([dict(keys="", frames=23 + offset, solar=210),
                  dict(keys="down+left", frames=31, solar=210),
                  dict(keys="", frames=120, solar=210)])
    return dict(_project(save, steps, 2335, changes), timing="cartridge")


def sensor_trace(*, offset=0):
    """Harness commands for stock or patched U33J at scene 3510 entrance 7.

    Requires a disposable battery. The in-game OPTIONS calibration writes
    to its EEPROM header. No scripted entry or weather event is involved.
    Offset moves contact by one poll while keeping the sensor change fixed.
    """
    project._check(type(offset) is int and -1 <= offset <= 1, "expected offset -1, 0 or 1")
    lines = ["trace off", "rtc 1735732800", "lux 232", "fasttick 08219B24"]
    for step in _calibrate_and_continue():
        lines.append(f"holdt {step['keys'].upper() or 'NONE'} {step['frames']}")
    lines.extend(["shot field", f"holdt NONE {18 + offset}", f"holdt DOWN+LEFT {12 - offset}",
                  "lux 210", f"holdt DOWN+LEFT {54 + offset}", "shot moved",
                  "holdt NONE 120", "shot result"])
    return "\n".join(lines) + "\n"
