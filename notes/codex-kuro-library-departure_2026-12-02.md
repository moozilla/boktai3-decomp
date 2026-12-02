# Kuro's library departure

Tags: #port #coverage #kuro #verification

The [movie](../tools/portcov/recipes/kuro-2293-library-departure.json)
continues checkpoint 0007, selects the library from the San Miguel map,
and walks straight to Lady. The first conversation runs procedure 2235
and creates Kuro. Later checkpoints already have this introduction marked
as seen.

The [observer](../tools/portcov/conformance/kuro-library.mjs) follows the
same actor's queued commands, dispatched modes and drawable positions.
At poll 1793 the graph queues commands 40 and 3 together. The dispatch
uses mode 3 for that update. Pressing A during Kuro's meow advances the
conversation and sends walk command 4 at poll 2686. Kuro then enters mode
16 and reaches (1152, 2688) at 2784. Command 0 restores idle at 2804, and
Lady's next message 3517 opens at 2983.

The movie closes at 2984. Omitting A at poll 2682 keeps Kuro at his
initial position and fails the departure check. The two packets at
1793 explain why the command-40 animation handler stays unobserved on
this route.

Run `node tools/portcov/conformance/verify.mjs '^kuro-2293-'`.
