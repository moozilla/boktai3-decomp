# Source-quality review follow-up, 2026-12-10

Tags: #matching #phase3 #concessions #review

## Hand-off

The follow-up is complete for the rejection tables from PRs 1249
and 1254, using PR 1254 (`aae630b649`) as the source baseline. The
16 table rows cover 25 functions and callers, with one fix, eleven
partial cleanups, four rows resolved by accepted main source, and
nine residue-only outcomes. The findings are appended to their original
rows in `notes/review/residue/cxreview4.tsv` and
`notes/review/residue/cxreview5.tsv`.

`Vanargand_RequestAction` now clears the finished flag, timer and
counters with literal zeros. This follows the guarded-approach
sibling's stores and keeps the request checks. All 25 header
dependents match. `Vanargand_UpdatePartRecovery` has a different
instruction order in its request path and retains its original form.

The other four source changes retain the warning counts at their
sites. `HresvelgrEffectPool_UpdateEntry` uses the real collider and
its direction field. `Hresvelgr_UpdateAlternatingVolley` uses the
random-volley sibling's typed shot offsets and expresses its three
sample draws in ROM order. `Settings_LoadOrInitializeDefaults`
uses the real character-delay halfword and the correct word return
of `Save_ReadHeader`. `Sabata_SelectCombatAction` tests the action
and subaction bytes separately in C, which compiles to the original
halfword test.

Stock checks match all four changed C units and their data sections.
The unit and header lint comparison reports 24 to 20 warning uses,
all four removed uses from the parked Vanargand zero. Both Group B
counts stay at their baseline and no error appears in the changed
files. The subsequent Route_Start header check refreshed the stale ELF
and the combined ROM matched.

Across the base-command show, defaults and hide callbacks, direct
guards leave only the mask load late. In the two Hresvelgr bursts,
a single diagnostic inhibition of table hoisting gives an exact
match, with the ordinary C forms still missing. Both observations
narrow the remaining compiler decisions without requiring a new
flag-reading helper or an advanced sample pointer.

The three base-command callbacks match together when the first behavior
test calls the existing mask-first `Flags_MaskedWord` operation and the
remaining tests and stores use the field directly. The registry wake
path already calls that operation on the same field. A stock comparison
matches all 720 text and 24 data bytes. The draft adds three literal-param
warnings while removing four staged uses. These callbacks remain in residue.

`Route_Start` names the cursor's first two byte fields from the existing
registry reset callers. Both pass `routeId` and `parameterB` in the argument
slots that the ROM stores at offsets 0 and 1. All 166 header dependents
match after the ELF refresh, and the local-union warning remains. The
additional guarded-lookup drafts retain differences in the definition
copy and point-address calculation.

`SceneHud_LayoutActionGrid` now declares the origin as the widget's own
`ContactPosition` and copies it by direct assignment. The unit still matches
all 244 bytes with four warning uses. The first y write continues to use the
existing halfword view. Replacing that write with an ordinary member store
changes both stack addressing and loop allocation. This check ran after the
combined build for the route header change.

`SceneActorControl_ApplyRecoveryContact` uses the callback's real collider
inputs and a `ContactPosition` damage-number offset. The collision response
definition and the power-floor callback corroborate the collider type.
The recovery and callback-installation units match with unchanged lint.
The local union and the separate control-state view remain.

`Count_UpdatePresentation` uses the actual palette blend bytes and a signed
amount field. The three interpolation paths can address that field directly
and pass its signed value without conversion casts. All three header
dependents match. The staged zero and all 15 warning uses remain.

`Sabata_AdvanceStepFromScript` now uses the real slot lookup declaration.
The callback retains the same 176 bytes and has no linter findings. Using
direct increments or collapsing the actor views still changes the ROM's
store sequence.

The random and flagged Hresvelgr bursts now use the motion constructor's
canonical declaration. Both units and all nine motion-entry header
dependents match. The named RAM address and ordinary symbolic pointer
drafts still miss the loop, so both local unions remain in residue.
