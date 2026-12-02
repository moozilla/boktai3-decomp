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

Run `node tools/portcov/conformance/verify.mjs '^octopus-4855-capture'`.
