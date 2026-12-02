# Story actor dialogue conformance in scene 3254

Tags: #port #coverage #actors #scripts #dialogue #verification

The [dialogue-advance recipe](../tools/portcov/recipes/story-actor-3254-dialogue-advance.json)
continues checkpoint 0014 after the Count encounter into scene 3254,
story 55. It waits for the visible message and presses A once. This
start exercises message command 4E and its variant-27 animation path.

| Zero-based input poll | Observed event |
| --- | --- |
| 1398 | MessageActor_WaitForState4A (081CD024) starts waiting. StoryCharacter_StartAndMaybeFinishAnim (081C879C) selects animation 14, mode 2. |
| 1400 | The same actor selects animation 14, mode 0. |
| 1401 | Its message receiver acknowledges the completed command through 08020D68. |
| 1437 | The message window opens and looks up string 6028. |
| 1588 | A advances the window to string 6029. |
| 1589 | The closing input poll still shows scene 3254. |

The [observer](../tools/portcov/conformance/story-actor-dialogue.mjs)
binds the animation and acknowledgment to the waiting actor. ROM
probes restrict those calls to the animation handler and acknowledgment
call sites. Port hooks observe the same calls while the corresponding
handlers run. It then verifies the ordered window and string lookup
events. Replacing A with a neutral sample fails the page sequence.

```sh
build/venv/bin/python tools/assets/saves.py bank --make
build/venv/bin/python port/build_game.py -j2
make -f tools/emu/Makefile build/emu/harness
node tools/portcov/conformance/story-actor-dialogue.mjs \
  tools/portcov/recipes/story-actor-3254-dialogue-advance.json build/lane7/story-actor-dialogue
```
