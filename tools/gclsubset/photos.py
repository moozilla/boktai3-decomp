"""Kid's photo dialogue. Compare the stock count and an optional operator fix.

The trial injects a two-photo collection at the entrance for local save 0004.
The standalone IPS contains only the corrected count, with no trial setup.
"""
from . import cursor_scene, fixed as fixed_layout, project


def edits():
    """Change the logical test of two nonzero values into a test of one bit."""
    source = project.describe(2019)["source"]
    project._check(source.count("&&") == 1, "expected one logical AND in Kid's photo count")
    return {2019: source.replace("&&", "&")}


def ips():
    """A single-byte change in the script bank of a stock U33J image."""
    return fixed_layout.ips(edits())


def trial(mask=3, *, fixed=False, save="0004.sav"):
    """Start from save 0004 at entrance 57. The mask selects photos 0 through 26.

    Use 0 or 1 for Kid's initial response, 3 for the previously skipped
    partial collection response or (1 << 27) - 1 for the full collection.
    The invitation comes from 2692, replacing the Solar Station tutorial.
    """
    project._check(type(mask) is int and 0 <= mask < 1 << 27, "expected a 27-bit photo mask")
    project._check(type(fixed) is bool, "expected a boolean fixed option")
    opening = f"""proc 2692 {{
  @stop_weather_and_continue();
  gs.int[0x728] = {mask};
  @2017();
}}"""
    changes = {2692: opening}
    if fixed:
        changes.update(edits())
    steps = cursor_scene.inputs()[:6]
    for keys, frames in (("", 570), ("a", 5), ("", 210), ("a", 5), ("", 220)):
        steps.append(dict(keys=keys, frames=frames))
    return dict(version=1, startAt="save", stepsFrom="power-on", save=save, steps=steps,
                scripts=[dict(id=pid, source=source) for pid, source in changes.items()])
