# Targeted movie outcomes

Tags: #port #coverage #verification

Run the targeted observers alongside the coverage ledger replay. They bind
each reviewed outcome to actual events and state on both engines. In the
historical tether ring control, the base projection passes while the
targeted comparison detects an early palette fade.

From the checkout root, generate the private batteries, build the stock port
and build the ROM harness. Then verify the targeted outcomes in recipe order.

```sh
build/venv/bin/python tools/assets/saves.py bank --make
build/venv/bin/python port/build_game.py -j2
make -f tools/emu/Makefile build/emu/harness
node tools/portcov/conformance/verify.mjs
```

Pass a regular expression to select recipe filenames without the `.json`
suffix. For example, `node tools/portcov/conformance/verify.mjs '^tether-ring-'`
runs both ring cases. An observer failure exits the command at that recipe.
The command runs serially and checks `build/STOP` before each recipe. Raw
probe captures and outcome summaries stay in `build/portcov/conformance/`.

The individual observers accept the recipe and an output directory, and
optionally an alternate generated wasm for a control. See the
[tether ring control](../../../notes/codex-targeted-conformance_2026-12-02.md)
for the historical overlay and its expected failure.
