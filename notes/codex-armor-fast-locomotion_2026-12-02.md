# Cloud Armor fast locomotion

Tags: #port #coverage #armor #verification

Checkpoint 0060 opens the native Cloud Armor arena in scene 5524.
The [stationary movie](../tools/portcov/recipes/armor-5524-fast-locomotion.json)
advances the intro with A and waits. The
[left approach](../tools/portcov/recipes/armor-5524-left-approach.json)
also holds Left for 60 polls starting at 2000. Both movies close at
2292 after the same Armor has used fast walking, both fast turns,
fast strafing and running.

The [observer](../tools/portcov/conformance/armor-locomotion.mjs)
compares the collider's X, Z and facing before and after each of those
updates and requires both turns to complete in place. It matches the
following first entries and the player's life sampled at the input poll.

| Outcome | Stationary | Left approach |
| --- | --- | --- |
| Fast walk | 1955 | 1955 |
| Fast negative turn (64 to 0) | 2028 | 2028 |
| Fast positive turn (0 to 64) | 2082 at (2051, 2704) | 2071 at (1958, 2704) |
| Fast strafe | 2099 | 2088 |
| Run | 2262 | 2279 |
| Player life | 380 → 365 at 2170 → 358 at 2291 | 380 → 365 at 2222 |

Changing the stationary movie to hold Left while retaining its expected
outcome fails the targeted check. The first phase difference is the fast
positive turn at poll 2071, 11 polls earlier than the stationary turn.
Each movie passes with its own expected outcome.

Run `node tools/portcov/conformance/verify.mjs '^armor-5524-'`.
