# Port coverage plan for December 1

Tags: #port #coverage #tooling #process

Measure how much of the game's C the port has executed, then show how much of that code both engines entered while producing the same observed gameplay. Use the 11,810 original function addresses in the C progress inventory throughout. A function can have one witnessed path and another with a portability fault.

The December 1 ledger found **57.98% entered on the port (6,847/11,810)**. Its earlier sampled-agreement rule credited 40.25% (4,753). Across 320 replays it recorded 121 matches, one difference and 198 cases with port-only operations. The long t77 movie already differs in story at input poll 1,632. Link and wireless had 179/622 entries and 11/622 under the earlier agreement rule. These observations set the work order. Establish a fresh baseline for strict agreement on the same corpus before reporting gains. See the ledger branch's `coverage/SUMMARY.md`.

## The morning table

| Measure on the combined revision | Unique addresses | Owner sees |
|---|---|---|
| Entered on the port | Union of observed original C body entries on independent replay of all three evidence kinds | Count / 11,810, percent, signed change in percentage points |
| Strict agreement in ordinary play | Union of paired entry sets for accepted ordinary intervals | Same |
| Additional strict agreement from staged play | Union of paired entry sets for accepted staged intervals, minus the ordinary set | Same |

The last two rows sum to total strict paired coverage. A staged witness later reached by ordinary play moves between rows with zero gain in the total. Report an unavailable baseline as pending. Count original bodies once by address. Mark shims, stubs and missing instrumentation explicitly. Keep block coverage as a targeting aid. The ledger found 322 entered functions below half of their pre-optimization LLVM IR blocks. Select concrete unobserved outcomes in those functions.

### Evidence kinds

* **Ordinary play.** Boot each engine independently from the same documented new game or digest-identified ordinary battery. Replay a flat stream of legal controller inputs, RTC policy and sensor changes. A model or tactic can author the stream. Record the provenance of checkpoint-derived batteries.
* **Staged on both.** Declare a synthetic battery edit or a bounded game operation. Both engines independently load the same checksummed fixture or apply the same operation at the same named scheduler boundary. Validate preconditions and effects. A scene created by a fixture keeps its staged label even when all later actions use the controller.
* **Port-only.** Testbench spawns, forced damage, raw state changes or experiments lacking a reproducible ROM counterpart can document port entry. A port-created RAM image cannot initialize the ROM for agreement credit. A command's presence in a recipe documents intent. Each engine must demonstrate execution.

### Acceptance and reproduction

Use the ledger worker's committed recipe format under `tools/portcov/recipes/` immediately. That worker owns compatible versioning and migrations. Keep compact key runs, tick alignment, sensor/clock settings, battery derivation and digest, interval boundaries, staging operations when present, and a reviewed expected outcome. Acquire private inputs locally by digest. Mark a missing input unavailable. Commit reproducible recipes and observer definitions. Keep ROM bytes, dumps, movies rendered from ROM assets and local snapshots outside version control.

On a coordinator-controlled rerun, start fresh processes on the combined revision. At every logical pad-read tick check the actual sampled keys and a fixed versioned observation of scene, story, saved life and player position, with explicit presence rules. Verify the initial state and intervening prefix leading to the interval. Require both engines to complete the declared interval, including a reviewed observation **after its last credited entry**. Examples are a particular Ghoul losing HP on the same tick or a menu selection changing equipment. Align actors by observed type and creation order. A missing actor, ambiguous identity, fault, early ending or differing observation fails the interval. An earlier independently complete interval with its own outcome retains its evidence.

For each passing interval intersect the port and ROM original-entry address sets **before** taking the union. Count common startup once under the same rules. Fixed projections and expected outcomes belong to the reviewed verifier. Workers can propose extensions. The coordinator replays yesterday's corpus under any changed rule before computing a delta. Cache results only when recipe, save/ROM digests, executables, instrumentation, observer and verifier fingerprints agree. Test the report with a duplicate movie, a deleted final tick, a wrong pad sample and a one-sided HP change. The duplicate must add zero and each damaged interval must fail. Use tickdiff's masked RAM windows to locate differences after detection.

## Overnight work order

Start the ledger upgrade immediately. Other lanes can record recipes against its existing format while the verifier is being upgraded. After 03:00 local, budget nine Sol coverage worktrees alongside the three separately assigned naturalization worktrees. The coordinator schedules heavy runs under the limits in the worker resource brief. Headcount is independent of simultaneous emulator or build capacity. Keep the final two hours for combined replay, deduplication and the morning report. If quota ends early, prioritize the ledger, one accepted ordinary witness, one staged witness and the pilot movie.

| Sol lane | First task, then next task | Measurement and early exit |
|---|---|---|
| 1. Ledger and comparator | Own inventory mapping, recipe migration and both traces. Certify a short menu interval first, then one actor outcome, then replay the existing corpus. | Report strict baseline, excluded mappings, observer failures and wall time. Withhold strict figures if any verifier control fails. |
| 2. Paired procedure staging | Choose an observed scalar-argument GCL procedure in its home scene. At TaskSystem_RunFrame on both engines dispatch the same ID and scalar values through each engine's own script machinery. Record scene, parent, procedure availability, scheduler occurrence, call count and visible effect. | Require exactly one dispatch on each side, repeatable equivalent effect and a control with the command omitted. If safe dispatch/return or equal preconditions cannot be demonstrated, keep port-only evidence and deliver the smallest failing case before attempting creators or pointer arguments. |
| 3. Existing movies | Supply reproducible inputs and outcome boundaries for the small menu/checkpoint movies, b40/b44, then t77. Pass the first differing poll to fault triage. | Report added paired addresses beyond lane 1's short controls, minutes per replay, unavailable saves and first split. Stop extending any movie at an unexplained split. |
| 4. Bank fan-out | Inventory battery digests and booted scene/entrance, story and equipment. Try one local interaction each in distinct clusters, then revisit high-yield clusters. | Measure distinct transitions, overlap and marginal entries per minute. Retire a cluster after two repeated transitions with zero new entries. Fall back to available scene fixtures for missing batteries. |
| 5. Real scene fixtures | Reproduce Solar Bank in scene 2147. Convert catalog cases by finding their actual parent, resource and script call. Prefer a normal battery when one reaches the scene. | Measure converted port-only cases and unique gains by evidence kind. Move on after two missing prerequisites on a target and name what is missing. |
| 6. Live Sol pilot | Play one Ghoul encounter and one switch or door objective. Sol reads the scene and chooses each unfamiliar action. Deliver a watchable full-speed clip, uncut replayable movie and first-attempt scorecard. | Apply the pilot checks below. If hit/miss, damage or blocked movement cannot be observed, repair that observation before collecting more attempts. |
| 7. Targeted conformance | Pick partially exercised functions with visible consequences. Start with the TetherRing inside-box/outside-circle case or Spider's missing target. Vary legal approach, equipment and input timing with recorded seeds. | Report distinct outcomes and the shortest repeatable difference. If known-bad code passes the control, improve the observer before expanding randomized inputs. |
| 8. Reachability sample | Freeze the uncovered list, draw randomly within subsystem using a committed seed, and fix a per-address search budget. Follow scheduler, script and scene evidence to a concrete trigger. | Record sample size and witnessed, known-dependency or unresolved counts per stratum. Weight each stratum's witnessed fraction by its share of uncovered addresses. Report discovery within budget. End each search at budget and keep unresolved addresses in the denominator. |
| 9. Link, wireless and hardware | Separate local display/menu callbacks from peer negotiation. Try one local objective against the ROM, then identify the first peer event needed by a blocked path. Check sensor/RTC edges with declared inputs. | Measure local menu outcomes, paired entries and distinct targets sharing a missing service. End at the first demonstrated peer dependency. Size the group before budgeting a peer simulator. |

**Astra 1, verifier review.** Independently audit body identity, interval alignment, observer sensitivity and the boundary between ordinary and staged evidence. Try the four negative controls and a staged fixture mislabeled ordinary. Deliver the smallest false credit found or a record of passing controls. End when the cases are resolved. The ledger worker owns implementation and publication.

**Astra 2, first difference.** Investigate t77 poll 1,632, or the earliest reproducible split if it moves on the combined revision. Determine whether sampling or game behavior differs. Reduce it to a short witness with named state and an independent ROM observation. Hand the result to the relevant implementer. If it fails to reproduce with matching digests and builds, document those conditions and release the slot.

For work allocation count marginal gains in a fixed recipe order. The owner sees deduplicated unions. Defer a bespoke dungeon until several named interactions share a missing prerequisite and a dual-engine room would cost less than separate recipes.

## Pilot acceptance

Expose tick-stamped typed state for the player, equipment, actor HP and attack phase, terrain, exits and dialog, plus a same-tick screenshot on demand. Mark unknowns. Offer pad hold/release, a bounded walk, face, single attack, interact, and wait for an event with a deadline. Return actual input samples, elapsed ticks, outcome and stop reason. Sol decides after each unfamiliar situation or interruption. Promote a tactic to local execution only after it succeeds on a second eligible start and its movie replays independently.

Lock each objective, equipment, time budget and simple baseline in advance. For the Ghoul require a weapon hit, defeat and survival without healing. On matched starts compare gross contact damage and attacks yielding no hit. Require improvement in one and no regression in the other. For the puzzle require the intended switch and exit within budget. Score first attempts on held-back starts, record every failure and retry, and label the clip's selected attempt. Allow exploration rewinds. The delivered movie replays from battery with controller inputs at normal playback speed. The owner judges whether the clip is worth watching separately from the coverage calculation.

## Still disagree

Both designers accept the four amendments. The first paired procedure is a feasibility test. Its ROM-side dispatch and return still need an observed demonstration before the lane can claim staged agreement.
