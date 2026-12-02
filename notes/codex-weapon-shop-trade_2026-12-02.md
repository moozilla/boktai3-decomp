# San Miguel weapon shop purchase and sale

Tags: #port #coverage #menus #inventory #verification

The [controller movie](../tools/portcov/recipes/shop-1929-equipment-trade.json)
continues checkpoint 0017 in San Miguel. It selects the weapon shop on
the map, speaks to the merchant in scene 1928, and chooses Buy to enter
scene 1929. It buys the first catalog sword, moves left to its inventory
slot, and confirms a sale. Checkpoint 0017 also opens the accessory shop
through the same town map, with category 2 there. The weapon shop sets
category 0, which selects the equipment transition functions.

| Input poll | Observed outcome |
| ---: | --- |
| 1924 | The purchase starts the panel's catalog animation. |
| 1936 | The animation finishes and inventory receives the sword in slot 3. |
| 1937 | Slot 3 has equipment ID 0 at condition 500. Funds have fallen from 5,974 to 5,874 Soll. |
| 2028 | The sale starts another animation on the same panel. |
| 2040 | The animation finishes and removes slot 3. |
| 2041–2042 | Slot 3 is empty and funds have risen to 5,954 Soll. |

The [observer](../tools/portcov/conformance/shop-equipment.mjs) compares
the animations, inventory slot and funds on both engines. It observes
only the pair transitions called from the two equipment move handlers.
The funds and equipment entry are sampled on every input poll. Pressing
B instead of the sale's final A cancels the sale and fails the expected
trade sequence.

Run `node tools/portcov/conformance/verify.mjs '^shop-1929-'`.
