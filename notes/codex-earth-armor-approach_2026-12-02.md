# Earth Armor approach conformance in scene 3466

Tags: #port #coverage #armor #verification

The [straight-approach recipe](../tools/portcov/recipes/armor-3466-straight-approach.json)
continues bank checkpoint 0021 into the Ancient Tree, scene 3466, story 75.
The initial room appears idle while the encounter introduction runs. The
message window opens at poll 1841. The three spaced A presses advance it
and restore control. Django then holds Up+Right to approach Earth Armor.

| Zero-based poll | Observed event |
| --- | --- |
| 1398 | Armor_InitFromScript (0818C0BC) initializes the encounter's Armor. |
| 2137 | Django's life reads 200. |
| 2138 | Life reads 192 and the Armor enters its action-6 facing handler (081854DC). |
| 2193 | The same Armor enters its action-9 facing handler (08185560). |
| 2244 | Life reads 160 as the second hit registers. |
| 2245 | Closing observation. Life remains 160. |

The [observer](../tools/portcov/conformance/armor-approach.mjs) checks the
two callback streams, their identity relative to the scene's Armor
initializer and the actual player-life samples in both engines. The
earlier 2803 route from checkpoint 0004 stopped at terrain in scene 2799.
The encounter could be approached directly from checkpoint 0021 once its
intro was fully advanced.

```sh
build/venv/bin/python tools/assets/saves.py bank --make
build/venv/bin/python port/build_game.py -j2
make -f tools/emu/Makefile build/emu/harness
node tools/portcov/conformance/armor-approach.mjs \
  tools/portcov/recipes/armor-3466-straight-approach.json build/lane7/armor-approach
```
