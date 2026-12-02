# Nidhoggr duel grid patterns

Tags: #port #coverage #nidhoggr #verification

Checkpoint 0046 goes directly to the native scene 4915 encounter. The
deep replay stands still after Continue. In the shallow replay, holding
Up for 85 video frames moves Django inside the grid's target depth
threshold of `0xc00`. Both movies end at input poll 1580.

| Replay | Django's depth at 1530 | Grid cells in spawn order | Cell striking Django at 1577 |
| --- | ---: | --- | ---: |
| [Deep](../tools/portcov/recipes/nidhoggr-4915-deep-grid.json) | 3712 | 3, 4, 5, 6, 11, 13 | 13 |
| [Shallow](../tools/portcov/recipes/nidhoggr-4915-shallow-grid.json) | 3032 | 0, 2, 3, 4, 5, 6, 11, 13 | 3 |

Both engines allocate a distinct minion for each grid cell and tie the
source collider on the indicated minion to Django's body response. Both
report 320 HP through poll 1578 and 305 HP at polls 1579 and 1580. The
first attack in the replay scene is enough to exercise both rows of
`NidhoggrDuel_SpawnGridPattern` across the two movies.

The [observer](../tools/portcov/conformance/nidhoggr-duel.mjs) reads the
ROM's returned minion slot at `08046700` and the corresponding port
function's return hook. Cell IDs and pool indices are compared across
engines and against each recipe. Without Up, the shallow expectation
rejects the deep pattern even though Django still takes 15 damage.

Run both with `node tools/portcov/conformance/verify.mjs '^nidhoggr-4915-'`.
