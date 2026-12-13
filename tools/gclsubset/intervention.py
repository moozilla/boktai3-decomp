"""A U33J trial where Vanargand's first phase offers a risky suit.

Generate a temporary local Play project with -m tools.gclsubset.intervention.
The JSON includes source from the user's ROM and belongs in build/.
Only use on a copy of a save. A borrowed suit edits equipped inventory records
until the player accepts the repair. Its effect change applies to every copy.
"""
import argparse
import json
from textwrap import indent

from . import cursor_scene, dialogue, project
from .cursor_scene import after, pose
from ..assets import gear

PARTS = ("head", "body", "arms", "feet")
SLOTS = (0, 1, 2, 3)
WORN = (9, 25, 36, 46)
BLUE = (10, 26, 37, 47)
OFFER = ("Blue suit. More power.\nIt'll cost you life.", "Try it", "No thanks")
REPAIR = ("That was a terrible idea.\nWant your old gear back?", "Fix it", "Keep going")


def _positive(value, what):
    project._check(type(value) is int and 0 < value <= 32767, f"invalid {what}")
    return value


def _records(slots):
    project._check(len(slots) == 4 and all(type(n) is int and 0 <= n < 48 for n in slots)
                   and len(set(slots)) == 4, "expected four distinct accessory inventory slots")
    return [f"$accessory_ids[{n}]" for n in slots]


def _validate(pieces):
    records = gear.describe()["source"]["accessories"]
    project._check(len(pieces) == 4 and
                   all(type(n) is int and 0 <= n < len(records) and records[n]["slot"] == slot
                       for slot, n in enumerate(pieces)),
                   "expected accessory IDs for head, body, arms and feet in order")


def wearing(pieces, *, slots=SLOTS):
    """GCL condition checking mode, slot indices and contents before a swap.

    Use constant array indices even in the condition. The VM evaluates both
    operands of &&, including on saves with an empty slot (-1).
    """
    _validate(pieces)
    records = _records(slots)
    checks = ["$player_mode == 0"]
    checks.extend(f"${part}_slot == {n}" for part, n in zip(PARTS, slots))
    checks.extend(f"{record} == {n}" for record, n in zip(records, pieces))
    return " && ".join(checks)


def _swap(values, slots):
    # Motion 11 registers an exit callback. Interrupt it before the form
    # changes. Player_OnMotion11Exit then rebuilds effects and resistances.
    writes = [f"{field} = {n};" for field, n in zip(_records(slots), values)]
    return "\n".join(writes) + """
@ensure_scene_actor_manager();
command SceneActor_QueuePacket() -actor(key(0xf5eb)) -kind(2) -command(28);
chara Script_ScheduleOnce(key(0xba17)) -delay(2) -arguments($player_facing) -block({
  command Player_Stand() -direction(arg1);
});"""


def equip(pieces, *, slots=SLOTS):
    """Replace four currently worn records in an event and refresh the player.

    Test wearing() first. This deliberately leaves the rest of the inventory
    and collection flags alone. Allow several ticks before releasing control.
    """
    _validate(pieces)
    return _swap(pieces, slots)


def watch_life(limit, callback, *, capture=(), delay=36):
    """Schedule a one-shot callback at 0 < life <= limit in normal play.

    DelayedScript copies up to eight GCL arguments when scheduled. Its return
    value is the next wait or zero to destroy the task. No saved flags needed.
    """
    _positive(limit, "life threshold")
    _positive(callback, "callback")
    _positive(delay, "delay")
    project._check(isinstance(capture, (list, tuple)) and len(capture) <= 8
                   and all(isinstance(item, str) and item for item in capture),
                   "expected at most eight GCL expressions")
    args = f"\n  -arguments({', '.join(capture)})" if capture else ""
    params = ", ".join(f"arg{i+1}" for i in range(len(capture)))
    return f"""chara Script_ScheduleOnce(key(0xb177)) -delay({delay}){args}
  -block({{
    if ($player_life <= {limit} && $player_life > 0 && ScriptUtility_IsControlFlagSet() == 0 && Player_IsKindFour() == 0) {{
      @{callback}({params});
      return(0);
    }}
    return(3);
  }});"""


def vanargand(callback, *, damage=None, clear_sides=False, source=None):
    """Specialize the first stage callback of 13052, preserving all other phases.

    A body hit can trigger the phase only when neither side counter is
    positive. The fast trial starts both at zero. Their sprites still appear.
    """
    _positive(callback, "callback")
    code = project.describe(13052)["source"] if source is None else source
    edits = {"-phase_scripts(ref(on_vanargand_phase_one),": f"-phase_scripts(ref({callback}),"}
    if damage is not None:
        _positive(damage, "body damage threshold")
        edits["-phase_thresholds(local.phase_1_damage,"] = f"-phase_thresholds({damage},"
    if clear_sides:
        edits["-health_limits(local.boss_hp, local.half_1_hp, local.half_0_hp)"] = (
            "-health_limits(local.boss_hp, 0, 0)")
    for pattern, replacement in edits.items():
        project._check(code.count(pattern) == 1, f"expected one stock Vanargand binding {pattern}")
        code = code.replace(pattern, replacement)
    return code


def delivery(item=0, *, ticks=32):
    """Return four cursor scripts. Call @16049(x, y, z) to fetch a healing drop.

    The incoming cursor must already exist. Choose a point above the floor.
    A single moving pickup owns category six and this item number. Drop_Move
    addresses every enabled match, so avoid overlaps with the same pair.
    """
    items = gear.describe()["source"]["items"]
    project._check(type(item) is int and 0 <= item < len(items) and items[item]["action"] == 1,
                   "expected a healing item ID")
    project._check(type(ticks) is int and 1 <= ticks <= 120, "expected 1..120 homing ticks")
    procs = cursor_scene._procedures({
        16049: f"""
  command Drop_Create() -item(6, {item}) -position(arg1, arg2, arg3)
    -movable(1) -on_pickup(ref(16052));
  command ProjectedSprite_MoveTo() -tag(key(0x7cd0))
    -position(arg1 - 80, arg2 - 96, arg3 + 80) -frames(32);
  {after(6, pose("step"))}
  {after(12, pose("skip"))}
  {after(18, pose("reach"))}
  {after(24, pose("point"))}
  {after(30, pose("reach"))}
  @16050(0, arg1, arg2, arg3);
""",
        16050: f"""
  command Drop_Move() -category(6) -item({item}) -position(arg2, arg3, arg4);
  if (arg1 < 37) {{
    chara Script_ScheduleOnce(key(0x7940)) -delay(1)
      -arguments(arg1 + 1, arg2, arg3, arg4)
      -block({{ @16050(arg1, arg2, arg3, arg4); }});
  }} else {{
    {pose("pinch")}
    @16051(0, arg2, arg3, arg4);
  }}
""",
        16052: f"""
  if (arg4 == 6 && arg5 == {item} && arg9 == 0 && $player_life > 0) {{
    command Player_ApplyItem() -item(arg5);
    command Sound_StartSongDirect() -song(662);
    {pose("idle")}
  }}
""",
    })
    # Interpolate from the original grab point to the player's current
    # position. Trigger_UpdateFalling pulls the pickup down 32 every tick.
    # Keep it out of contact range until the last move, then let it fall.
    procs[16051] = f"""proc 16051 locals 3 {{
  local1 = arg2 + ($player_x - arg2) * arg1 / {ticks};
  local2 = arg3 + ($player_y + 160 - arg3) * arg1 / {ticks};
  local3 = arg4 + ($player_z - arg4) * arg1 / {ticks};
  command Drop_Move() -category(6) -item({item}) -position(local1, local2, local3);
  command ProjectedSprite_MoveTo() -tag(key(0x7cd0))
    -position(local1 - 80, local2 - 96, local3 + 80) -frames(1);
  if (arg1 < {ticks}) {{
    chara Script_ScheduleOnce(key(0x7941)) -delay(1)
      -arguments(arg1 + 1, arg2, arg3, arg4)
      -block({{ @16051(arg1, arg2, arg3, arg4); }});
  }} else {{
    {pose("reach")}
    {after(20, "command ProjectedSprite_Hide() -tag(key(0x7cd0));")}
  }}
}}"""
    return procs


def scripts(book, *, offer=OFFER, repair=REPAIR, pieces=BLUE, expected=WORN, slots=SLOTS,
            life=390, damage=86, clear_sides=True, source=None, fetch=False):
    """Build the phase and life scenes, adding two pages to a dialogue.Book.

    The first runs once at the native phase boundary. Its callback restores
    the usual battle HUD, advances stage state and resumes boss movement.
    """
    spawn = vanargand(16040, damage=damage, clear_sides=clear_sides, source=source)
    before = wearing(expected, slots=slots)
    borrowed = wearing(pieces, slots=slots)
    watch = watch_life(life, 16044, capture=_records(slots))
    change = equip(pieces, slots=slots)
    # ChoiceMenu prepends the selected option to four captured values.
    restore = _swap(("arg2", "arg3", "arg4", "arg5"), slots)
    project._check(len(offer) == 3 and len(repair) == 3, "expected a prompt and two options")
    ask, fix = book.choice(*offer), book.choice(*repair)
    finish = ("@close_message_window_if_open();\n    " + after(18, "@16048();") if fetch else
              "command Player_SetLife();\n    command Sound_StartSongDirect() -song(662);\n    "
              + after(36, "@16047();"))
    scene = cursor_scene._procedures({
        16040: f"""
  if ({before}) {{
    @begin_event(0, 1);
    command Camera_PanTo() -position($player_x + 32, $player_y, $player_z + 32) -frames(20);
    chara ProjectedSpriteManager(key(0x11c1)) -capacity(2);
    command ProjectedSprite_Add() -tag(key(0x7cd0)) -resource(key(0x7cd0)) -frame(1)
      -position($player_x - 768, $player_y + 192, $player_z + 384) -priority(0);
    command ProjectedSprite_MoveTo() -tag(key(0x7cd0))
      -position($player_x - 168, $player_y + 48, $player_z + 168) -frames(36);
    {after(12, pose("skip"))}
    {after(18, pose("step"))}
    {after(24, pose("skip"))}
    {after(30, pose("step"))}
    {after(36, pose("point"))}
    {after(22, "command Player_Face() -direction(6);")}
    {after(48, "@16041();")}
  }} else {{
    @on_vanargand_phase_one();
  }}
""",
        16041: f"""
  {pose("hold")}
  $message_pending = 1;
  @open_choice_menu_default(key(0x4bb5), ref(16042), 0, 0, 0);
  command ChoiceMenu_Reload() -text(text({ask}));
""",
        16042: f"""
  if (arg1 == 0) {{
    command MessageWindow_ClearFromScript();
    {pose("reach")}
{indent(watch, "    ")}
{indent(change, "    ")}
    {after(22, "@16043();")}
  }} else {{
    @16043();
  }}
""",
        16043: """
  command ProjectedSprite_Hide() -tag(key(0x7cd0));
  @close_message_window_if_open();
  command Camera_FollowPlayer() -frames(16);
  @resume_vanargand_phase_one();
""",
        16044: f"""
  if ({borrowed}) {{
    @begin_event(0, 1);
    command Camera_PanTo() -position($player_x + 32, $player_y, $player_z + 32) -frames(20);
    command ProjectedSprite_MoveTo() -tag(key(0x7cd0))
      -position($player_x - 168, $player_y + 48, $player_z + 168) -frames(1);
    command ProjectedSprite_Show() -tag(key(0x7cd0));
    {pose("question")}
    command Player_Face() -direction(6);
    chara Script_ScheduleOnce(key(0xbead)) -delay(24)
      -arguments(arg1, arg2, arg3, arg4)
      -block({{ @16045(arg1, arg2, arg3, arg4); }});
  }}
""",
        16045: f"""
  $message_pending = 1;
  command Hud_SetMode() -hud_mode(3);
  chara ChoiceMenu_Open(key(0x4bb5))
    -string_base(0)
    -initial(0)
    -script(ref(16046))
    -arguments(arg1, arg2, arg3, arg4)
    -allow_cancel(1)
    -bounds(1, 13, 28, 6);
  $message_window_open = 1;
  command ChoiceMenu_Reload() -text(text({fix}));
""",
        16046: f"""
  if (arg1 == 0) {{
{indent(restore, "    ")}
    {pose("hold")}
    {finish}
  }} else {{
    @16047();
  }}
""",
        16047: """
  command ProjectedSprite_Hide() -tag(key(0x7cd0));
  @end_dialogue();
  command Camera_FollowPlayer() -frames(16);
  command Hud_SetMode() -hud_mode(1);
""",
    })
    if fetch:
        scene[16048] = """proc 16048 {
  @end_dialogue();
  command Camera_FollowPlayer() -frames(16);
  command Hud_SetMode() -hud_mode(1);
  @16049($player_x + 408, $player_y + 336, $player_z - 408);
}"""
        scene.update(delivery())
    return {13052: spawn, **scene}


def inputs(*, accept=True, repair=True, fetch=False):
    """Input polls for 0070. B refuses an offer and leaves gameplay active."""
    opening = cursor_scene.inputs()[:6]
    route = [("", 60), ("up", 48), ("b", 3), ("", 384),
             ("a" if accept else "b", 5), ("", 155)]
    if accept:
        route.extend([("right", 15), ("up", 9), ("b", 3), ("", 303),
                      ("a" if repair else "b", 5)])
        if repair and fetch:
            route.extend([("", 45), ("down", 36), ("", 54)])
        else:
            route.append(("", 71))
    route.extend([("up", 18), ("b", 4), ("", 37)])
    return opening + [dict(keys=key, frames=n) for key, n in route]


def gear_edit():
    """The borrowed suit modifier as a sparse Studio edit."""
    # Preserve the first effect of item 10. Add the unused HP tradeoff.
    effects = [dict(kind=35, amount=0), dict(kind=86, amount=0)]
    return {"accessories": {"10": dict(effects=effects)}}


def trial(*, accept=True, repair=True, fetch=False, save="0070.sav"):
    book = dialogue.Book()
    edits = scripts(book, fetch=fetch)
    return dict(version=1, sprites=["cursor"], texts=book.rows(),
                gear=gear_edit(),
                scripts=[dict(id=pid, source=src) for pid, src in edits.items()],
                save=save, stepsFrom="power-on", steps=inputs(accept=accept, repair=repair, fetch=fetch))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--decline", action="store_true", help="refuse the suit")
    parser.add_argument("--keep", action="store_true", help="refuse the repair")
    parser.add_argument("--fetch", action="store_true", help="deliver life through a moving pickup")
    args = parser.parse_args()
    print(json.dumps(trial(accept=not args.decline, repair=not args.keep, fetch=args.fetch), indent=2))
