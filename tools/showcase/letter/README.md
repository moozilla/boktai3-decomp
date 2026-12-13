# The Missing Letter

In the old English translation, *Press SELECT+L Button* runs out of
room. The final **n** gets a line of its own. What happens if it likes
it there?

The first image comes from opening Sleep on the translated cartridge.
The letter you see at first is the actual glyph. The same picture plays
on both routes. You choose a gate by walking through it.

## Build it locally

Use the Japanese U33J image, the [English project](../../trans/README.md),
Node, the [mGBA harness](../../emu/harness_path.py) and a copy of the local
entrance 57 checkpoint `0004.sav` in `build/saves/`. The menu capture
uses the repository's `ShinBok2.sav`. Keep the patch, captures, recordings
and exported projects in the ignored build directory. Never overwrite
your own battery save.

```sh
. build/venv/bin/activate
make
python -m tools.trans extract ../boktai3trans/ips/latest_translation.ips
python -m tools.showcase.letter --check
python tools/studio/serve.py
```

* Open [Play and edit](http://localhost:8642/play) in Studio. Choose
  [North gate](http://localhost:8642/play?local=letter-north) or
  [Shortcut](http://localhost:8642/play?local=letter-south) under **Local projects**.
  The editable files are in `build/studio/projects/`. Turn on sound. **Play example** follows the recording.
  Select a **Chapter** and click **Jump here** to replay the buttons
  to that point. A movement key takes over. **Retry** starts again with applied edits.
* For mGBA, apply `build/showcase/letter/letter.ips` to a fresh **Japanese**
  cartridge image. The patch includes the revised translation. Or pass
  `--rom` to the builder to keep `letter.gba`. Put a copy of
  `0004.sav` next to it as `letter.sav`, start the game and choose Continue.
  The project changes existing rooms and equipment. Use a temporary save.
* `--check` runs both recordings against the same cartridge and checks
  calls in order, including the return to the shop. `--record` also
  saves two videos and needs a harness built with recording support.
  Reuse `--capture build/showcase/letter/capture.json` to skip recapturing
  the menus while working on a scene.

To open a moment from a film in the editor, use the
[Studio movie command](../../studio/play/README.md#take-over-from-a-movie).
It records a separate input index alongside the video.

## Take the controls

* In Studio the arrows move. Z and X are A and B. A and S are L and R.
  Use Space to pause and R to rewind.
* Answer the cursor. Face the crystal, swing with B and hold A.
  Walk up and right. Defeat the guard and pick up what it drops.
* The upper gate leads to a short fight with Vanargand. The lower
  gate is a shortcut to Coach. The boss encounter uses a staged loadout
  and reduced boss life. Both gates work in both projects.
* Talk to Coach and accept the ride. Hold L and R together. Start low,
  then follow the arrows, alternating lanes. Catch all six green lights.
  You can try again if you miss one.

## Change the story

The [blocking](scenes.py) uses ordinary [Studio motion cues](../../gclsubset/stage.py).
Open Motion during the chase. Select the long run, drag the dot over the
game, apply it and jump to the arrival. The editor reconstructs the cues
from the running GCL. Change the dialogue in Text or use
[the paired agent](../../studio/play/README.md). **Save project**
keeps the editable content. **Export IPS** includes story and assets.
**Assets only** leaves the scripts out.

[Story](story.py) connects the opening, rooms, battle and
[relay](../../gclsubset/relay.py). The recordings differ only in button
presses. If an edit changes timing, take over and play the new route.
The picture at the end is drawn in [sky.py](sky.py). Its colors are
packed into 8×8 tiles and palette banks. The three original music
cues live in [score.py](../../gclsubset/score.py).
