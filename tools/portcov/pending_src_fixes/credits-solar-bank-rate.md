# Credits replay saves a different solar bank rate

Tags: #port #coverage #clock #save #solar-bank

Replay [credits-new-cycle](../recipes/credits-new-cycle.json) from
bank 0086 with its fixed RTC and sensor. Through poll 15153 the v3
projection and the reviewed new-cycle fields agree. Each engine writes
a valid slot B with story 1, scene 6551, and clear count 1. Decoding
the 64-bit EEPROM blocks reveals one differing data byte and its two
checksum bytes. Game state offset 0x598 is the solar bank multiplier.
The port saves 66 and the ROM saves 65.

A shorter, controller-only replay of the same prefix isolates the
difference. Sample IWRAM address 0x03005436 for the software seconds
field and game state offsets 0x614 and 0x598 for the seed and rate
at the ordinary input polls.

| Poll | Port seconds | ROM seconds | Shared seed | Port rate | ROM rate |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1310 | 0 | 0 | 2652583 | 72 | 72 |
| 1369 | 1 | 1 | 2652583 | 72 | 72 |
| 1398 | 1 | 2 | 2652587 | 72 | 72 |
| 1399 | 1 | 3 | 2652588 | 66 | 65 |

A port entry/exit probe records seed 2652587 and second 1 inside
`SolarBank_ApplyInterestFromScript` between polls 1398 and 1399.
The rate formula gives 66 for that seed with second 1 and 65 with
second 2, the ROM value immediately before the update. The common
seed advances once during the interval.

`SunClock_TickFrame` advances from the VBlank handler. Both clocks
reset to zero at poll 1310. The ROM has enough extra VBlanks by
poll 1394 to reach its second increment early. This fits the port's
documented cooperative timing and omitted lag frames. The replay
isolates the missing elapsed-time agreement. A game C change or a
constant clock offset would be unsupported by this evidence.

[Candidate regression check](credits-solar-bank-rate-check.patch)
adds the reviewed native rate to the existing scene observer. It
should become a passing check once the two engines advance the
software clock equivalently through the scene load. Until then,
the active recipe verifies the new-cycle state and reports the
written-rate difference.
