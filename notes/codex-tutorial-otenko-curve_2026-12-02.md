# Tutorial Otenko's scripted curve

Tags: #port #coverage #otenko #verification

The [controller movie](../tools/portcov/recipes/tutorial-1480-otenko-curve.json)
boots with checkpoint 0000 and selects **Solar Sensor & Place** in the
title Options menu. Scene 1480 runs lesson 6 and creates controller 8AAB.
The source of that creation is procedure 1482 under the ordinary tutorial
runner, procedure 1474.

| Input poll | Observed outcome |
| ---: | --- |
| 1522–1523 | The lesson creates Otenko at (60, 140). |
| 1858–1859 | The curve starts and moves to (63, 140), targeting (180, 140). |
| 1875 | The sprite reaches (123, 112) on its arc. |
| 1890–1891 | The curve lands at (180, 140), consumes callback 1485, and enters animation phase 3. |
| 2242–2244 | The lesson ends and destroys the same controller. |

The [observer](../tools/portcov/conformance/tutorial-otenko.mjs) compares
the sprite position, phase, and pending callback at every input poll and
checks 33 consecutive movement updates. Choosing **Solar Sensor
Effects** instead rejects the controller lifecycle. The curve uses the
native movement and animation path. The recorded procedures contain
no calls to the forward and reverse palette-fade keys 7F67 and 7F44.

Run `node tools/portcov/conformance/verify.mjs '^tutorial-1480-'`.
