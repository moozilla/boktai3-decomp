# nat2-monsters-b (2026-12-09)

Slice: second half of the `src/monsters/` rows of `done.py --list-target` (34 functions,
Centipede_Init .. Vorn_UpdateDescriptorPursuit).

Tally: fixed 0 / excused 1 / residue 0

| function | kind | outcome | note |
|---|---|---|---|
| Centipede_Init | const-local | excused | shared CpuSet fill word; ZeroFill8 at both sites gives two volatile slots (frame shifts by 8) |
