# Octopus capture and throw

Tags: #port #coverage #octopus #verification

The [movie](../tools/portcov/recipes/octopus-4855-capture-throw.json)
continues checkpoint 0044 in the third ship's helm room. It approaches
one of the three Octopuses and waits at (2630, 3224).

The [observer](../tools/portcov/conformance/octopus-capture.mjs) ties the
same initialized actor to the windup at 1585, the first player position
request at 1622, 182 hold updates, nine throw updates and the release.
It checks the cadence of the position requests and compares Django's
actual position and life on every observed poll. The hold lifts him from
Y 512 to Y 762 and deals 23 hits of seven. The release requests the floor
position (2432, 512, 3200), and the first post-release hit brings Django's
life to 143 at poll 1876. The movie closes at 1877.

Waiting at the entrance in place of the approach leaves Django
untouched. The observer rejects that control because no Octopus attacks.

The [retreat movie](../tools/portcov/recipes/octopus-4855-missed-grab.json)
uses the same approach and holds Up+Right for 55 polls starting at 1590,
just after windup. The same Octopus runs the missed-grab recovery for
19 updates beginning at 1626. Django keeps all 320 HP and reaches z 2564.
The two approaches first diverge in capture at 1622, when the stationary
player receives a position request and the retreating player continues
under controller input. Omitting this retreat fails the recovery outcome.

Run `node tools/portcov/conformance/verify.mjs '^octopus-4855-'`.
