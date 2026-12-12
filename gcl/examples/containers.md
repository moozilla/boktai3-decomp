# Bring a prison reward closer

Scene 2698 calls 2701. Before story step 4, its immediate item call places
a Solar Fruit in the far corner of the cell. Move that one reward to the
entrance side of the room and give it the delayed reveal seen after puzzles.

~~~python
from pathlib import Path
from tools.gclsubset import project, rooms

room = rooms.scene(2698)
item = next(site for site in room["sites"] if site["target"] == 1119)
assert item["id"] == 2701 and item["args"]["item"] == 13
delta = {"x": 512, "z": 2048, "spawn_mode": 1}
edit = rooms.edit(item["id"], item["address"], delta)
changes = {item["id"]: edit["source"]}
image, report = project.rebuild(changes, layout="redirect")
after = rooms.scene(2698, changes, report)
moved = next(site for site in after["sites"] if site["target"] == 1119)
assert moved["position"] == {"x": 640, "y": 256, "z": 2176, "flip": 0}
Path("build/prison-reward.gba").write_bytes(image)
~~~

Load an early save before entering the room. The other branch in 2701 uses
1118 after step 3. It still places the original reward. This edit leaves
both branches' collection flags, the callback to 2674 and the separate
mission statue unchanged.

## What the engine actually creates

Both 1118 and 1119 end up in 1120 and native command DDCF
(`Trigger_CreateContainerFromScript`, 08008820). The old parameter name
`chest` described a visible effect of one mode. Use `spawn_mode` in new
source. Regenerate an older private checkout before reapplying edits.

| Mode | Result once the script and flag tests allow creation |
|---|---|
| 0 | Create the container immediately. Pass `hidden` through to conditional visibility in the trigger manager. |
| 1 | Play sound 668 with particles and schedule a delayed block (430D). After 70 ticks create a bobbing container with hidden forced to zero. |
| 2 | For a tracked item, require its placed bit and a clear collected bit. Create immediately using the supplied `hidden`. |

Procedure 1127 samples the floor at the given X and Z. The starting
offset is 128 on both axes. A higher positive neighbor reduces the
corresponding offset to 64. A higher diagonal reduces both to 64. Facing
0 or 1 overrides the flip selected by the positive Z neighbor. The
diagonal alone never changes the flip. The container samples height again
at the resulting position. `rooms.item_position(hp, x, z, facing=2)`
accepts either a numeric HP key or a map from `hp.decode`. Supply modified
cells when testing a custom map. It cannot predict live terrain overrides.

A replay from an early prison save in mGBA gave the following results.
The probes were `Script_Call` (0821AD08), `Trigger_CreateContainer`
(080084F4) and the bobbing branch (0800854A). The final positions came
from the allocated `Trigger.position` in EWRAM.

| Script X, Z | Mode | World X, Y, Z | Flip | Creation frame |
|---|---:|---|---:|---:|
| 1280, 256 | 0 | 1344, 256, 320 | 0 | 1445 |
| 512, 2048 | 0 | 640, 256, 2176 | 0 | 1445 |
| 512, 2304 | 0 | 576, 256, 2368 | 1 | 1445 |
| 512, 2048 | 1 | 640, 256, 2176 | 0 | 1515 |
| 512, 2048 | 2 | No container on this save | | |

Absolute frame numbers depend on inputs. The regression suite also boots
a test script in mGBA without a save. It compares every tile in this HP
map with the game's 1127 and native floor samples.

## Repeat or reserve the reward

`flags` is a packed integer. `flag` is a separate index. The low byte
controls bookkeeping in 1120 and 1122.

| Low byte | Range of flag | Placed | Collected |
|---|---|---|---|
| 0 | no tracking | none | none |
| 1 | 0 to 47 | r708 + 13F | r708 + 139 |
| 2 | 0 to 245 | r708 + 41 | r708 + EC and current lap at 10C |

Offsets are hexadecimal. The persistent arrays each have 256 bits, but
these two procedures check against 246. An invalid index can allow a
container to appear without granting its contents. The second byte
selects native condition and palette. The third controls special rewards
such as maps, photos and bike parts. The high byte filters missions.
Value 1 skips regular missions, value 2 skips ordinary exploration.

For a restocking supply point keep the mission and reward bytes and
clear only the low byte, for example `flags & ~255`. Apply that change
only to supplies that can safely be collected repeatedly. In a separate
mGBA experiment, scene 5948 called 5950 on a save where all three
containers were absent. Setting flags to zero on those three calls
restored items 0, 12 and 16 at Z coordinates 2944, 3456 and 3968.
Zero also drops their mission filter. For an ordinary-play-only supply,
retain the original high byte.
