"""A connected U33J episode on a temporary copy of the entrance 57 save.

With --path north, a guardian's pickup opens a path to the boss and Coach.
South takes the other gate directly to Coach. The route is a player choice,
not a preselected cartridge edit. The two recordings operate the same ROM.

Only use copies. The output includes game-derived scripts and belongs in build/.
"""
import argparse
from dataclasses import dataclass
import json

from . import cursor_scene, dialogue, intervention, letter, project
from .cursor_scene import _procedures, pose


def _check(value, limit, what):
    if type(value) is not int or not 0 <= value <= limit:
        raise ValueError(f"expected {what} in 0..{limit}")


@dataclass(frozen=True)
class Entrance:
    """Keep the destination procedure, appearance point and map number together."""

    scene: int
    entrance: int
    stage: int

    def __post_init__(self):
        _check(self.scene, project.summary()["slots"], "scene ID")
        if self.scene == 0:
            raise ValueError("main cannot be a destination")
        _check(self.entrance, 32767, "appearance point")
        _check(self.stage, 32767, "stage")

    def args(self):
        return f"ref({self.scene}), {self.entrance}, {self.stage}"

    def door(self, box):
        """A working exit trigger for a box already present on the current map."""
        _check(box, 0xffff, "box key")
        return f"@door(key({box:#x}), {self.args()});"

    def transfer(self):
        """A transfer from an event or movement-complete callback."""
        return f"@door_transition_default({self.args()});"


def follow_actor(actor, tag, *, offset=(0, 0, 0)):
    """Body of a tracking procedure. Returns one while the carrier exists.

    The three $point fields are the game's shared scratch outputs. Read and
    move within the same call. Frame locals cannot be passed by reference.
    """
    _check(actor, 0xffff, "carrier key")
    _check(tag, 0xffff, "sprite tag")
    if len(offset) != 3 or any(type(n) is not int or not -32767 <= n <= 32767 for n in offset):
        raise ValueError("expected three signed position offsets")
    coords = []
    for axis, n in zip("xyz", offset):
        op = "+" if n > 0 else "-"
        coords.append(f"$point_{axis}" + (f" {op} {abs(n)}" if n else ""))
    return f"""  if (SceneBody_ReadPosition(key({actor:#x}), $point_x, $point_y, $point_z) == 0) {{
    command ProjectedSprite_MoveTo() -tag(key({tag:#x})) -position({', '.join(coords)}) -frames(1);
    return(1);
  }}
  return(0);"""


def _change(source, old, new):
    if source.count(old) != 1:
        raise ValueError(f"expected exactly one binding for {old}")
    return source.replace(old, new)


def prologue(book, *, destination=None, lines=cursor_scene.Lines()):
    """The cursor, first choice and a walk across the real exit."""
    destination = destination or Entrance(2803, 57, 24)
    edits = cursor_scene.scripts(book, travel=True, arrival=False, lines=lines)
    edits.update(_procedures({16007: "  " + destination.transfer()}))
    return edits


def arena(*, north=None, south=None, retry=None, life=1):
    """Turn the guardian's death into a pickup. Only collection releases the gates."""
    north = north or Entrance(6165, 47, 512)
    south = south or Entrance(2201, 49, 533)
    retry = retry or Entrance(2799, 57, 23)
    _check(life, 32767, "guardian life")
    if life == 0:
        raise ValueError("a guardian must start alive")
    carrier = """  chara ProjectedSpriteManager(key(0x11c1)) -capacity(3);
  command ProjectedSprite_Add() -tag(key(0x7cd1)) -resource(key(0x7cd1)) -frame(4)
    -position(1408, 768, 1024) -priority(0);
  chara Script_ScheduleOnce(key(0xa972)) -delay(1) -block({
    if (@16073() == 1) {
      return(1);
    }
    return(0);
  });"""
    # Preserve the camera timing and message 2 to BF83 for the reveal.
    reveal = project.describe(2807)["source"]
    pan = "  command Camera_PanTo()"
    reveal = _change(reveal, pan, carrier + "\n" + pan)
    edits = _procedures({
        2804: f"""
  @enter_at_position_then(1408, 2688, 1, 16, 57, ref(start_defeat_count_event));
  {south.door(0xcd22)}
  {north.door(0xcd23)}
""",
        2805: f"""
  @arm_defeat_count_event(1, 48, 1, 0, ref(2807), 90, ref(2808), ref(2809), {retry.args()});
""",
        2806: f"""
  @begin_enemy_count(1);
  @register_enemy_count();
  command Terrain_GetFloorHeight(1408, 1024, $point_y);
  chara Armor(key(0xbf83)) -position(1408, $point_y, 1024) -direction(64) -variant(0)
    -on_defeat(ref(16071)) -on_contact(ref(no_callback)) -life({life})
    -guard_threshold(1) -guard_life(1) -attack(4) -defense(0) -experience(0);
""",
        2811: "",  # suppress the unrelated random chest
        16073: follow_actor(0xbf83, 0x7cd1, offset=(-24, 516, 24)),
        16071: """
  mesg(key(0xa972), key(0xffff));
  command Drop_Create() -item(6, 13) -position(arg1, arg2 + 96, arg3)
    -persistent(1) -movable(1) -on_pickup(ref(16072));
  command ProjectedSprite_SetFrame() -tag(key(0x7cd1)) -frame(5);
  command ProjectedSprite_MoveTo() -tag(key(0x7cd1))
    -position(arg1, arg2 + 144, arg3) -frames(12);
""",
        16072: """
  command ProjectedSprite_SetFrame() -tag(key(0x7cd1)) -frame(0);
  command ProjectedSprite_MoveTo() -tag(key(0x7cd1))
    -position($player_x - 128, $player_y + 72, $player_z + 128) -frames(14);
  @count_defeat_for_event(arg1, arg2, arg3);
""",
        2809: """
  command ProjectedSprite_SetFrame() -tag(key(0x7cd1)) -frame(2);
  command ProjectedSprite_MoveTo() -tag(key(0x7cd1)) -position(1408, 256, 640) -frames(108);
  @16074(0);
""",
        16074: """
  if (arg1 < 18) {
    command ProjectedSprite_SetFrame() -tag(key(0x7cd1)) -frame(2 + arg1 % 2);
    chara Script_ScheduleOnce(key(0x7321)) -delay(6) -arguments(arg1 + 1)
      -block({ @16074(arg1); });
  } else {
    command ProjectedSprite_SetFrame() -tag(key(0x7cd1)) -frame(1);
  }
""",
    })
    return {2807: reveal, **edits}


def battle(book, *, exit_to=None, hp=32, damage=15, life=80,
           offer=intervention.OFFER, repair=intervention.REPAIR):
    """Stage a short boss fight for the starting character, preserving player level."""
    exit_to = exit_to or Entrance(2201, 49, 533)
    _check(hp, 32767, "boss life")
    _check(damage, hp-1, "first phase damage")
    edits = intervention.scripts(book, fetch=True, damage=damage, life=life, offer=offer, repair=repair)
    edits[13052] = _change(edits[13052], "-health_limits(local.boss_hp, 0, 0)",
                           f"-health_limits({hp}, 0, 0)")
    edits[13052] = _change(edits[13052], "ref(finish_vanargand_defeat)", "ref(16082)")
    # Keep other loadouts out of the full story cutscene. This particular
    # episode allows the fight to continue without the suit offer.
    edits[16040] = _change(edits[16040], "@on_vanargand_phase_one();", "@resume_vanargand_phase_one();")
    edits.update(_procedures({
        6161: """
  if ($head_slot == -1 && $body_slot == -1 && $arms_slot == -1 && $feet_slot == -1) {
    if ($accessory_ids[0] == -1 && $accessory_ids[1] == -1 && $accessory_ids[2] == -1 && $accessory_ids[3] == -1) {
      $head_slot = 0;
      $body_slot = 1;
      $arms_slot = 2;
      $feet_slot = 3;
      $accessory_ids[0] = 9;
      $accessory_ids[1] = 25;
      $accessory_ids[2] = 36;
      $accessory_ids[3] = 46;
    }
  }
  $player_life = $player_max_life;
  @enter_at_position(1280, 1280, 0, 47);
""",
        16082: "  " + exit_to.transfer(),
    }))
    return edits


def home(book, *, greeting='Coach:\n"You found the missing n!\nCan it run?"'):
    """Keep the shop and its normal controls. Coach's talk action starts the ending."""
    hello = book.message(greeting)
    shop = project.describe(2178)["source"]
    shop = _change(shop, "ref(2179)", "ref(16091)")
    shop = _change(shop, "  @ensure_scene_actor_manager();", """  @ensure_scene_actor_manager();
  chara ProjectedSpriteManager(key(0x11c1)) -capacity(3);
  command ProjectedSprite_Add() -tag(key(0x7cd1)) -resource(key(0x7cd1)) -frame(0)
    -position(1304, 320, 824) -priority(0);
  command ProjectedSprite_Add() -tag(key(0x7cd0)) -resource(key(0x7cd0)) -frame(0)
    -position(1024, 384, 1220) -priority(0);""")
    return {2178: shop, **_procedures({
        16091: f"""
  @begin_event(0, 1);
  {pose("question")}
  command ProjectedSprite_SetFrame() -tag(key(0x7cd1)) -frame(5);
  command MessageWindow_SetMessageTable() -text(text({hello}));
  @message_then(ref(16092));
""",
        16092: """
  @end_dialogue();
  command ProjectedSprite_SetFrame() -tag(key(0x7cd1)) -frame(8);
""",
    })}


def scripts(book):
    """Editable call IDs sharing a single text allocator. No host-side triggers."""
    return prologue(book) | arena() | battle(book) | home(book)


def inputs(path="north"):
    """Controller polls from power-on through the shop conversation."""
    if path not in ("north", "south"):
        raise ValueError("path must be north or south")
    steps = cursor_scene.inputs()
    route = [("", 732), ("up+right", 21), ("b", 3), ("", 134),
             ("up+right", 32), ("", 88)]
    if path == "north":
        route.extend([("up+right", 156), ("", 60), ("up", 48), ("b", 3), ("", 384),
                      ("a", 5), ("", 155), ("right", 15), ("up", 9), ("b", 3), ("", 196),
                      ("a", 5), ("", 93), ("up", 6), ("b", 3), ("", 630)])
    else:
        route.extend([("down+left", 126), ("", 85)])
    route.extend([("up", 12), ("a", 4), ("", 215), ("a", 4)])
    route.extend([("", 75), ("down", 18), ("", 30)] if path == "north" else [("", 82)])
    return steps + [dict(keys=k, frames=n) for k, n in route]


def trial(path="north", *, save="0004.sav"):
    book = dialogue.Book()
    edits = scripts(book)
    return dict(version=1, sprites=["cursor", letter.preset()], texts=book.rows(),
                gear=intervention.gear_edit(),
                scripts=[dict(id=pid, source=src) for pid, src in edits.items()],
                save=save, stepsFrom="power-on", steps=inputs(path))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--path", choices=["north", "south"], default="north")
    print(json.dumps(trial(parser.parse_args().path), indent=2))
