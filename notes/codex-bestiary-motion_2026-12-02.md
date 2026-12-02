# Monster Book chain and wobble displays

Tags: #port #coverage #bestiary #palette #verification

The [controller movie](../tools/portcov/recipes/bestiary-2294-chain-and-wobble.json)
continues checkpoint 0066 in San Miguel. Hub 8 leads to the record and
request room. Django approaches the southwest book, opens the native
Monster Book in scene 2294, then selects unlocked Centipede (entry 13)
and Nidhoggr (entry 65).

| Input poll | Observed outcome |
| ---: | --- |
| 1864–1865 | Entry 13 opens and initializes the Centipede chain. |
| 1883 | The chain's five initialized sprites have X coordinates 65, 73, 78, 72, 64. |
| 1957 | The book closes the entry and hides its display. |
| 2138–2139 | Entry 65 opens and initializes Nidhoggr's two-layer display. Both layers have Y 76. |
| 2180–2204 | Both layers reach Y 73 before the closing poll. |

The [observer](../tools/portcov/conformance/bestiary-motion.mjs) reads
the ROM's coordinate stores and the port's initialized sprite
positions. The chain routine iterates a sixth dormant slot whose
position pointer is zero in the ROM probe. The paired observation
covers the five initialized sprites and both visible wobble layers.
Omitting the category change before Centipede selects a different
entry and fails the expected display lifecycle.

Run `node tools/portcov/conformance/verify.mjs '^bestiary-2294-'`.
