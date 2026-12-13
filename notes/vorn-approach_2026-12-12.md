# How Vorn records an approach

Tags: #monsters #vorn #matching #compiler #scope 080AFD88 080B04F4

After a successful `SceneActorBehavior_AccelerateTowardDescriptor` both
callbacks put the actor in state 3, clear the counter and request state
entry. The descriptor path selects phase 0 and sets bit 1 on the controller.
The probe path selects phase 1 and sets bit 6. The latter also sets bit 5
earlier on entry, even if it never accelerates. These are descriptions of
the writes. They do not establish what the flags mean to every reader.

The old descriptor path assigned a zero event to three unrelated fields
and read a local constant through `*(&m)`. The probe accumulated the new
bit in a temporary and copied the result back. Both success paths now use
`Vorn_RecordApproach` to record the phase on the controller. Giving the
response the field's own `u16` width keeps the mask before the field load
at `080AFE78` and `080B06F4`. A direct `context->flags6D4 |= 2` on the
descriptor path prepared the mask after the halfword load. The unrelated
probe-entry bit still uses the older accumulation form.

## Why the two reset writes are visible in the caller

Copy `src/monsters/vorn/vorn_think.c` to
`build/scope/drafts/Vorn_UpdateDescriptorPursuit.c`. Replace just the two
entry stores after `SceneActorChase_SelectState` in the descriptor path
with `SceneActorChase_ResetStateEntry(actor)`. Keep the probe path as is.
Run from the project root with the instrumented compiler built.

```sh
build/venv/bin/python -m tools.scope.scope \
  build/scope/drafts/Vorn_UpdateDescriptorPursuit.c Vorn_UpdateDescriptorPursuit \
  inverse --against src/monsters/vorn/vorn_think.c
```

The instructions are all present. The two registers are exchanged in 32
places. The tempting culprit, the group pointer, has priority 289. Moving
it up 8,600 units in the diagnostic compiler also produces an exact result,
but the group has precisely the same priority in the matching source.

The useful contest is between the actor and the **address of the route
field**. In the helper version, the actor (p22) has 28 weighted uses over
126 instructions. The field address (p84) has four over nine. The compiler
adjusts for the number of references before ranking them, giving both
8,888. It awards r4 to the actor. Raising the field address priority by
one in the diagnostic replay gives the exact 360 bytes.

Read `u.i.flow` at the reset. In the helper, instructions 295 and 301 add
the constants 684 and 689 directly to p22. In the caller, instructions 290
and 299 first put those offsets into temporary registers. Instructions 291
and 300 then add the registers to p22. These are the addresses of
`counter2AC` and `field2B1`. Thus the actor stays live for **128** operations
with the same 28 uses. Its priority drops to 8,750. The route address wins
r4 and the actor takes r5. The extra operations in this compiler pass do
not require additional instructions in the ROM. The two reset spellings
mean the same thing to the game.

The production compiler matches the descriptor (360 bytes) and probe
(564 bytes) together. `tools/check.py src/monsters/vorn/vorn_think.c
--match-only` also checks all 7,560 bytes of text, the read-only data and
the initialized data. The file loses an address/dereference warning and
a constant-local warning. No compiler option or linter rule changed.
