# Vanargand head shaking departure

Tags: #port #coverage #vanargand #verification

The [controller movie](../tools/portcov/recipes/vanargand-6587-shaking-departure.json)
continues checkpoint 0072 in scene 6323, advances the bike cutscene
messages with A, and reaches the final fight in scene 6587. Spaced
B presses bring the head to zero HP before the countdown expires. The
head spawned directly through each scene's ordinary script.

| Input poll | Observed outcome |
| ---: | --- |
| 6020–6021 | The slot-seven head goes from 100 to 0 HP. |
| 6441–6442 | Departure begins. The first measured shake is (-4, 2). |
| 6501–6502 | At departure frame 60 the shake stops and dispersal advances to 2. |
| 6530–6531 | Dispersal reaches 58, starts the burst, and caps at 60. |
| 6593–6594 | The head finishes the departure and leaves the shaking callback. |

Both engines call the shaking handler for departure frames 0–151 and
emit 46 particles on odd frames 61–151. The
[observer](../tools/portcov/conformance/vanargand-head.mjs) uses the
emission call's return address on ROM to isolate those particles and
compares the slot-seven actor's sampled fields through the closing poll.
Omitting the final B press leaves the head alive when the departure
should start and rejects the replay.

Run `node tools/portcov/conformance/verify.mjs '^vanargand-6587-'`.
