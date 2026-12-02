# Tether ring conformance in scene 3107

Tags: #port #coverage #tether #verification #tooling

The [box-edge recipe](../tools/portcov/recipes/tether-ring-3107-box-edge.json)
continues bank checkpoint 0015, story 58. The bank derives the battery from
the Lifeless Town coffin checkpoint as documented in
[the ledger README](../tools/portcov/README.md). The recipe uses the pinned
battery digest, fixed UTC, a raw sensor value of 232 and controller input.
After Continue, walk toward the coffin with Down+Left, grab with A, and
turn Right while holding A. Both engines boot separately from that battery.

| Zero-based input poll | Observed ring outcome |
| --- | --- |
| 1536 | Offsets (38, 121). The circle test returns 1 and the ring is latched. |
| 1537 | Offsets (41, 126). Both axes are within 127, but the squared distance is 17,557. The query returns the live tether position and retains the latch. |
| 1538 | Offsets (44, 132). The box test returns zero and the ring requests palette blend 0. |
| 1539 | The next active update queries the ring with its latch cleared. |
| 1540 | The closing input poll still shows scene 3107. |

The [targeted observer](../tools/portcov/conformance/tether-ring.mjs)
compares actual controller bits and scene at every input poll, then compares
every observed active-ring query and palette request in its fixed window.
Port hooks read the ring origin, tether position and latch. ROM probes use the
axis comparisons and shared return at 08051B70, the two query call sites in
08051BD8 and the ring's two palette request call sites. Each engine must
observe a single ring throughout the window. Pointer returns are checked
against that engine's actual tether position. Poll 1540 closes the
observation window after the latch check.

The stock port and original ROM passed all five reviewed events. The
historical port build with a zero return on the diagonal first failed at
poll 1537. It requested palette blend 0 one poll too soon. Both port builds
also passed the branch's `portcov-v1` gameplay comparison through poll
1540. That projection omits the ring latch and palette cue. The coordinator
needs the targeted observer result alongside the ledger result for this
witness.

## Replay

```sh
build/venv/bin/python tools/assets/saves.py bank --make
build/venv/bin/python port/build_game.py -j2
make -f tools/emu/Makefile build/emu/harness
node tools/portcov/conformance/tether-ring.mjs \
  tools/portcov/recipes/tether-ring-3107-box-edge.json build/lane7/box-edge
```

To reproduce the control, build the generated wasm from the
[historical zero-return overlay](../tools/portcov/conformance/controls/tether-diagonal-zero/return.patch).
It changes only the diagonal return under `UBFIX`. The stock C unit passes
`tools/check.py` at 08051B70.

```sh
build/venv/bin/python port/build_game.py -j2 \
  --source-patches tools/portcov/conformance/controls/tether-diagonal-zero
node tools/portcov/conformance/tether-ring.mjs \
  tools/portcov/recipes/tether-ring-3107-box-edge.json build/lane7/box-edge-control
# Restore the stock port.
build/venv/bin/python port/build_game.py -j2
```
