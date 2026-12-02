# The Count's four bat curtains

Tags: #port #coverage #count #palette #verification #08012D78 #0801310C

The [controller movie](../tools/portcov/recipes/count-3247-bat-curtains.json)
continues checkpoint 0013 through the native intro and into scene 3247.
Django breaks each northern curtain with five Short Sword swings from
the edge of the floor. He changes to the Sol gun for the western pair,
realigns after a counterattack, and uses an Earth Fruit during the
last exchange.

| Curtain | Break starts | Count's guard count falls at |
| ---: | ---: | ---: |
| 2 | 6789 | 6854 |
| 3 | 7066 | 7131 |
| 0 | 7566 | 7631 |
| 1 | 8313 | 8378 |

The [observer](../tools/portcov/conformance/count-curtains.mjs) links
contacts and 64 break updates per curtain to four initialized slots.
The palette slides advance by 16 for each break. The last break starts
the 48-to-64 slide and replaces the background's three palette resources
in the same poll. The guard reaches zero on the following poll. Django
still has 69 HP and the Count retains 503 HP at the cutoff.

Run `node tools/portcov/conformance/verify.mjs '^count-3247-'`.
